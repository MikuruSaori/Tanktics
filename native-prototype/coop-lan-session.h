#pragma once
#include <enet/enet.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <span>
#include <thread>
#include <vector>
#ifdef TANKTICS_COOP_DEFLATE
#include "coop-snapshot-deflate.h"
#endif

// Transport for one host and one guest. An ordinary world update depends only
// on a full, acknowledged reference. Dropped updates do not form a chain.
class CoopLanSession {
public:
    enum class State { Closed, Listening, Connecting, Handshake, Ready, Lost, Failed };
    enum class Message : uint8_t { Input = 3, Snapshot = 4, Crane = 5, LobbyReady = 6, LobbyState = 7, SceneReady = 9, LobbyReturn = 10, CraneAuthority = 18, FactoryIntake = 19, SpriteBurst = 20 };
    static constexpr size_t CraneAuthoritySize=54;
    static constexpr uint8_t ProtocolVersion=44;
    static constexpr size_t LobbyStateSize=21;
    using LobbyUpdate=std::array<uint8_t,LobbyStateSize>;
    struct LobbyRules {
        uint32_t wins=0,toughWins=0;
        bool tough=false;
        bool valid()const{return wins<(1u<<24)&&!(toughWins&~wins);}
        int completionColor(uint8_t level)const{
            if(level>=24)return 0;
            return (toughWins&(1u<<level))?2:(wins&(1u<<level))?1:0;
        }
    };
    static LobbyUpdate lobbyUpdate(std::array<uint8_t,3> status,uint8_t hostPlatform,uint8_t guestPlatform,
                                  uint8_t level,uint64_t epoch,LobbyRules rules){
        LobbyUpdate wire{status[0],status[1],status[2],hostPlatform,guestPlatform,level};
        for(size_t i=0;i<8;++i)wire[6+i]=uint8_t(epoch>>(8*i));
        for(size_t i=0;i<3;++i){
            wire[14+i]=uint8_t(rules.wins>>(8*i));
            wire[17+i]=uint8_t(rules.toughWins>>(8*i));
        }
        wire[20]=rules.tough;
        return wire;
    }
    using ContentId = std::array<uint8_t, 32>;
    static constexpr size_t MaxInput = 1024;
    static constexpr size_t MaxSnapshot = 268 * 1024;
    static constexpr size_t MaxControlPacket = MaxInput + 6;
    static constexpr size_t MaxWorldPacket = MaxSnapshot + 6;

    // A fully connected, authenticated peer link supplied by the online
    // lobby. Its three lanes must remain independent under packet loss.
    class ConnectedPeer {
    public:
        enum class Lane : uint8_t { Control, ReliableWorld, LatestWorld, LatestCrane };
        enum class Receive { Idle, Packet, Disconnected, Error };
        struct Packet { Lane lane=Lane::Control; std::vector<uint8_t> bytes; };
        virtual ~ConnectedPeer() = default;
        // The adapter copies the span before returning and bounds its queue.
        virtual bool send(Lane lane,std::span<const uint8_t> bytes)=0;
        virtual Receive poll(Packet& packet)=0;
        virtual void flush()=0;
        virtual bool supportsPresentationMetadata()const{return false;}
        virtual bool supportsBriefingArrows()const{return false;}
        virtual bool supportsAssumedLoops()const{return false;}
        virtual bool supportsMountedPickup()const{return false;}
        virtual bool supportsReleaseHistory()const{return false;}
        virtual bool supportsCraneAuthority()const{return false;}
        virtual bool supportsSnapshotDeflate()const{return false;}
        virtual bool supportsSnapshotColumns()const{return false;}
    };

    CoopLanSession() = default;
    ~CoopLanSession() { close(); }
    CoopLanSession(const CoopLanSession&) = delete;
    CoopLanSession& operator=(const CoopLanSession&) = delete;

    bool listen(uint16_t port, uint8_t level, uint64_t epoch, const ContentId& content,
                uint32_t bind = ENET_HOST_ANY) {
        close();
        const ENetAddress address{bind, port};
        if (!port || level >= 24 || !epoch || !open(&address)) return false;
        hosting_ = true;
        level_ = level;
        epoch_ = epoch;
        content_ = content;
        state_ = State::Listening;
        return true;
    }

    bool connect(const char* numericAddress, uint16_t port, const ContentId& content) {
        close();
        ENetAddress address{};
        if (!numericAddress || !port || !libraryReady() ||
            enet_address_set_host_ip(&address, numericAddress) != 0 || !open(nullptr)) return false;
        address.port = port;
        peer_ = enet_host_connect(host_, &address, ReleaseHistoryChannelCount, PresentationConnectData);
        if (!peer_) { fail(); return false; }
        // Bound a silent host loss, including Wi-Fi changes with no disconnect packet.
        enet_peer_timeout(peer_,16,3000,8000);
        content_ = content;
        state_ = State::Connecting;
        started_ = enet_time_get();
        return true;
    }

    bool hostConnected(std::unique_ptr<ConnectedPeer> peer,uint8_t level,uint64_t epoch,const ContentId& content){
        close();
        if(!peer||level>=24||!epoch)return false;
        hosting_=true;
        level_=level;
        epoch_=epoch;
        adoptConnected(std::move(peer),content);
        return true;
    }

    bool joinConnected(std::unique_ptr<ConnectedPeer> peer,const ContentId& content){
        close();
        if(!peer)return false;
        adoptConnected(std::move(peer),content);
        if(sendPacket(Hello,content_.data(),content_.size(),0))return true;
        fail();
        return false;
    }

    // A running internet host can receive another authenticated link for the
    // same campaign. The ordinary Hello exchange advances the guest generation.
    void recoverConnectedHost(std::function<std::unique_ptr<ConnectedPeer>()> recover){
        if(hosting_&&connected_&&state_==State::Ready)recoverConnected_=std::move(recover);
    }

    void close() {
        if (peer_) enet_peer_disconnect_now(peer_, 0);
        if (host_) enet_host_destroy(host_);
        if (snapshotCoder_) enet_range_coder_destroy(snapshotCoder_);
        snapshotCoder_ = nullptr;
        resetSnapshotReferences();
        connected_.reset();
        recoverConnected_={};
        peer_ = nullptr;
        host_ = nullptr;
        hosting_ = false;
        epoch_ = 0;
        returnToLobby_=false;
        lobbyRules_={};
        state_ = State::Closed;
    }

    static bool available(){return libraryReady();}

    State state() const { return state_; }
    uint8_t level() const { return level_; }
    uint64_t epoch() const { return epoch_; }
    uint64_t generation() const { return generation_; }
    bool returningToLobby() const { return returnToLobby_; }
    uint32_t lobbyWins() const { return lobbyRules_.wins; }
    LobbyRules lobbyRules() const { return lobbyRules_; }
    bool beginLobbyMatch(uint8_t level,uint64_t epoch,LobbyRules rules){
        if(state_!=State::Ready||level>=24||!epoch||!rules.valid())return false;
        if(epoch==epoch_&&(hosting_||returnToLobby_||level!=level_))return false;
        level_=level;
        epoch_=epoch;
        lobbyRules_=rules;
        returnToLobby_=false;
        return true;
    }
    bool returnCampaignToLobby(bool victory){
        if(!hosting_||state_!=State::Ready||level_>=24||returnToLobby_)return false;
        auto rules=lobbyRules_;
        if(victory){
            rules.wins|=1u<<level_;
            if(rules.tough)rules.toughWins|=1u<<level_;
        }
        std::array<uint8_t,14> data{};
        for(size_t i=0;i<8;++i)data[i]=uint8_t(epoch_>>(8*i));
        for(size_t i=0;i<3;++i){
            data[8+i]=uint8_t(rules.wins>>(8*i));
            data[11+i]=uint8_t(rules.toughWins>>(8*i));
        }
        if(!sendPacket(uint8_t(Message::LobbyReturn),data.data(),data.size(),0))return false;
        lobbyRules_=rules;
        returnToLobby_=true;
        flush();
        return true;
    }
    void flush(){if(connected_)connected_->flush();else if(host_)enet_host_flush(host_);}

    bool supportsPresentationMetadata()const{
        return connected_?connected_->supportsPresentationMetadata():peer_&&lanPresentationMetadata_;
    }
    bool supportsBriefingArrows()const{
        return connected_?connected_->supportsBriefingArrows():
            supportsPresentationMetadata()&&peer_->channelCount>=BriefingChannelCount;
    }
    bool supportsAssumedLoops()const{
        return connected_?connected_->supportsAssumedLoops():
            peer_&&peer_->channelCount>=AssumedLoopChannelCount&&(!hosting_||lanPresentationMetadata_);
    }

    bool supportsMountedPickup()const{
        return connected_?connected_->supportsMountedPickup():
            peer_&&peer_->channelCount>=MountedPickupChannelCount&&(!hosting_||lanPresentationMetadata_);
    }

    bool supportsReleaseHistory()const{
        return connected_?connected_->supportsReleaseHistory():
            peer_&&peer_->channelCount>=ReleaseHistoryChannelCount&&(!hosting_||lanPresentationMetadata_);
    }
    bool supportsCraneAuthority()const{
        return connected_&&connected_->supportsCraneAuthority();
    }

    bool send(Message kind, const uint8_t* bytes, size_t size,bool reliableSnapshot=false) {
        if (state_ != State::Ready || !bytes || !size) return false;
        if(hosting_&&kind==Message::CraneAuthority&&size==CraneAuthoritySize&&supportsCraneAuthority()){
            std::array<uint8_t,Header+CraneAuthoritySize> packet{};
            encodePacket(packet.data(),uint8_t(kind),bytes,size);
            return connected_->send(ConnectedPeer::Lane::LatestCrane,packet);
        }
        if(hosting_&&kind==Message::FactoryIntake&&size<=MaxInput&&supportsPresentationMetadata())
            return sendPacket(uint8_t(kind),bytes,size,0);
        if(hosting_&&kind==Message::SpriteBurst&&size<=MaxInput&&supportsAssumedLoops())
            return connected_?sendPacket(uint8_t(kind),bytes,size,0):
                sendPacket(uint8_t(kind),bytes,size,SpriteBurstChannel,true);
        if (hosting_ && kind == Message::Snapshot && size <= MaxSnapshot)
            return sendSnapshot(bytes,size,reliableSnapshot);
        if(hosting_&&kind==Message::LobbyState&&size==LobbyStateSize)return sendPacket(uint8_t(kind),bytes,size,0);
        if(!hosting_&&kind==Message::LobbyReady&&size==2)return sendPacket(uint8_t(kind),bytes,size,0);
        if(!hosting_&&kind==Message::SceneReady&&size==1&&bytes[0]==1)return sendPacket(uint8_t(kind),bytes,size,0);
        if (!hosting_ && (kind == Message::Input || kind == Message::Crane) && size <= MaxInput)
            return sendPacket(uint8_t(kind), bytes, size, 0);
        return false;
    }

    // A callback can queue game work. It must not close or reopen the session,
    // and its byte span expires when the callback returns.
    template<class Receive>
    void poll(Receive&& receive) {
        if(recoverConnected_&&(state_==State::Lost||state_==State::Failed)){
            if(auto peer=recoverConnected_())adoptConnected(std::move(peer),content_);
        }
        if(connected_){pollConnected(receive);return;}
        if (!host_ || state_ == State::Failed || state_ == State::Lost) return;
        ENetEvent event{};
        for (int serviced = 0; serviced < 32; ++serviced) {
            const int result = enet_host_service(host_, &event, 0);
            if (!result) break;
            if (result < 0) { close(); state_ = State::Failed; return; }
            if (event.type == ENET_EVENT_TYPE_CONNECT) {
                if (hosting_ && state_ == State::Listening){
                    peer_=event.peer;
                    lanPresentationMetadata_=event.data==PresentationConnectData;
                }
                if (event.peer != peer_) {
                    enet_peer_disconnect_now(event.peer, 0);
                    continue;
                }
                state_ = State::Handshake;
                started_ = enet_time_get();
                if (!hosting_ && !sendPacket(Hello, content_.data(), content_.size(), 0)) fail();
            } else if (event.type == ENET_EVENT_TYPE_DISCONNECT && event.peer == peer_) {
                peer_ = nullptr;
                state_ = hosting_ ? State::Listening : State::Lost;
            } else if (event.type == ENET_EVENT_TYPE_RECEIVE) {
                if (event.peer == peer_)
                    consume(event.channelID, event.packet->data, event.packet->dataLength, receive);
                enet_packet_destroy(event.packet);
            }
            if (state_ == State::Failed || state_ == State::Lost) return;
        }
        if ((state_ == State::Connecting || state_ == State::Handshake) &&
            uint32_t(enet_time_get() - started_) >= 5000) fail();
    }

private:
    static constexpr std::array<uint8_t, 5> Prefix{'T', 'K', 'L', 'N', ProtocolVersion};
    static constexpr size_t Header = Prefix.size() + 1;
    static_assert(MaxWorldPacket == MaxSnapshot + Header && MaxControlPacket == MaxInput + Header);
    static constexpr uint32_t PresentationConnectData=0x544b5031; // TKP1
    // ENet clamps this count to the older peer's limit of three. The
    // fourth channel only advertises the extension and carries no traffic.
    static constexpr size_t BriefingChannelCount=4;
    static constexpr size_t AssumedLoopChannelCount=5;
    static constexpr size_t MountedPickupChannelCount=6,ReleaseHistoryChannelCount=7;
    static constexpr uint8_t SpriteBurstChannel=4;
    bool lanPresentationMetadata_=false;
    static constexpr uint8_t Hello = 1, Welcome = 2, CompressedSnapshot = 8;
    static constexpr uint8_t ReferenceRaw=11, ReferencePacked=12, SnapshotDelta=13, ReferenceAck=14;
    static constexpr uint8_t DeflateSnapshot=15, DeflateReference=16, DeflateDelta=17;
    static constexpr uint8_t ReferenceChannel=2;
    static constexpr size_t ReferenceIdSize=4, ReferenceInterval=12;

    void adoptConnected(std::unique_ptr<ConnectedPeer> peer,const ContentId& content){
        connected_=std::move(peer);
        content_=content;
        state_=State::Handshake;
        started_=enet_time_get();
    }

    template<class Receive>
    void pollConnected(Receive& receive){
        for(int serviced=0;serviced<32&&connected_;++serviced){
            ConnectedPeer::Packet packet;
            using Result=ConnectedPeer::Receive;
            const auto result=connected_->poll(packet);
            if(result==Result::Idle)break;
            if(result==Result::Disconnected){connected_.reset();state_=State::Lost;return;}
            if(result!=Result::Packet||packet.bytes.size()>Header+MaxSnapshot){fail();return;}
            using Lane=ConnectedPeer::Lane;
            switch(packet.lane){
            case Lane::Control:consume(0,packet.bytes.data(),packet.bytes.size(),receive);break;
            case Lane::ReliableWorld:
                consume(packet.bytes.size()>=Header&&
                        (packet.bytes[Header-1]==ReferenceRaw||packet.bytes[Header-1]==ReferencePacked||
                         packet.bytes[Header-1]==DeflateReference)
                            ?ReferenceChannel:1,packet.bytes.data(),packet.bytes.size(),receive);
                break;
            case Lane::LatestWorld:consume(1,packet.bytes.data(),packet.bytes.size(),receive);break;
            case Lane::LatestCrane:
                if(!hosting_&&state_==State::Ready&&packet.bytes.size()==Header+CraneAuthoritySize&&
                   std::equal(Prefix.begin(),Prefix.end(),packet.bytes.begin())&&
                   packet.bytes[Prefix.size()]==uint8_t(Message::CraneAuthority))
                    receive(Message::CraneAuthority,packet.bytes.data()+Header,CraneAuthoritySize,generation_);
                break;
            default:fail();return;
            }
        }
        if(state_==State::Handshake&&uint32_t(enet_time_get()-started_)>=5000)fail();
    }

    static bool libraryReady() {
        struct Library {
            bool ready = enet_initialize() == 0;
            ~Library() { if (ready) enet_deinitialize(); }
        };
        static Library library;
        return library.ready;
    }

    bool open(const ENetAddress* address) {
        if (!libraryReady()) return false;
        host_ = enet_host_create(address, 1, ReleaseHistoryChannelCount, 0, 0);
        if (!host_) { state_ = State::Failed; return false; }
        host_->maximumPacketSize = Header + MaxSnapshot;
        host_->maximumWaitingData = 2 * host_->maximumPacketSize;
        return true;
    }

    void fail() {
        if(connected_){connected_.reset();state_=State::Failed;return;}
        if (peer_) enet_peer_disconnect_now(peer_, 0);
        peer_ = nullptr;
        state_ = hosting_ ? State::Listening : State::Failed;
    }

    struct SnapshotReference {
        uint32_t id=0;
        std::vector<uint8_t> bytes;
    };
    void resetSnapshotReferences(){
        reference_={};
        pendingReference_={};
        referenceId_=lastReferenceSend_=0;
        snapshotsSinceReference_=0;
    }
    static void writeReferenceId(uint8_t* out,uint32_t id){
        for(size_t byte=0;byte<ReferenceIdSize;++byte)out[byte]=uint8_t(id>>(8*byte));
    }
    static uint32_t readReferenceId(const uint8_t* in){
        uint32_t id=0;
        for(size_t byte=0;byte<ReferenceIdSize;++byte)id|=uint32_t(in[byte])<<(8*byte);
        return id;
    }
    static void applyReference(uint8_t* bytes,size_t size,const SnapshotReference& reference){
        for(size_t i=0;i<std::min(size,reference.bytes.size());++i)bytes[i]^=reference.bytes[i];
    }
    bool prepareSnapshotCoder(){
        if(!snapshotCoder_)snapshotCoder_=enet_range_coder_create();
        return snapshotCoder_!=nullptr;
    }
    size_t packSnapshot(const uint8_t* bytes,size_t size,uint8_t* out,size_t capacity){
        if(!prepareSnapshotCoder())return 0;
        ENetBuffer input{};
        input.data=const_cast<uint8_t*>(bytes);
        input.dataLength=size;
        return enet_range_coder_compress(snapshotCoder_,&input,1,size,out,capacity);
    }
    bool useSnapshotDeflate()const{
#ifdef TANKTICS_COOP_DEFLATE
        return connected_&&connected_->supportsSnapshotDeflate();
#else
        return false;
#endif
    }
    size_t packWorld(const uint8_t* bytes,size_t size,uint8_t* out,size_t capacity,bool deflate){
#ifdef TANKTICS_COOP_DEFLATE
        if(deflate)return CoopSnapshotDeflate::compress({bytes,size},{out,capacity},snapshotColumns());
#endif
        return packSnapshot(bytes,size,out,capacity);
    }
#ifdef TANKTICS_COOP_DEFLATE
    std::vector<uint8_t>* snapshotColumns(){
        return connected_&&connected_->supportsSnapshotColumns()?&columnScratch_:nullptr;
    }
#endif
    bool sendReference(uint32_t id,const uint8_t* bytes,size_t size,const uint8_t* packed,size_t packedSize,
                       bool deflate){
        const auto* data=packedSize?packed:bytes;
        const size_t length=packedSize?packedSize:size;
        if(length>MaxSnapshot-ReferenceIdSize)return false;
        referencePacket_.resize(length+ReferenceIdSize);
        writeReferenceId(referencePacket_.data(),id);
        std::copy_n(data,length,referencePacket_.data()+ReferenceIdSize);
        const auto kind=!packedSize?ReferenceRaw:deflate?DeflateReference:ReferencePacked;
        return sendPacket(kind,referencePacket_.data(),
                          referencePacket_.size(),ReferenceChannel,true);
    }
    bool sendSnapshot(const uint8_t* bytes,size_t size,bool reliable) {
        if(size<4096)return sendPacket(uint8_t(Message::Snapshot),bytes,size,1,reliable);
        const bool deflate=!reliable&&useSnapshotDeflate();
        snapshotScratch_.resize(size);
        const size_t packed=packWorld(bytes,size,snapshotScratch_.data(),size-512,deflate);
        // Reference frames use their own reliable lane. Keep the ordinary
        // reliable world updates independent of compression state.
        if(!reliable&&!pendingReference_.id&&snapshotsSinceReference_>=ReferenceInterval){
            const uint32_t id=referenceId_+1;
            if(sendReference(id,bytes,size,snapshotScratch_.data(),packed,deflate)){
                pendingReference_={id,std::vector<uint8_t>(bytes,bytes+size)};
                referenceId_=id;
                lastReferenceSend_=enet_time_get();
                snapshotsSinceReference_=0;
                return true;
            }
        }else if(!reliable&&pendingReference_.id&&uint32_t(enet_time_get()-lastReferenceSend_)>=2000){
            // A welcome and the first world frame can cross on separate lanes.
            // Retry the same reference if it arrived before the guest was ready.
            referenceDelta_.resize(pendingReference_.bytes.size());
            const auto keyPacked=packWorld(pendingReference_.bytes.data(),pendingReference_.bytes.size(),
                                           referenceDelta_.data(),referenceDelta_.size()-512,deflate);
            if(sendReference(pendingReference_.id,pendingReference_.bytes.data(),pendingReference_.bytes.size(),
                             referenceDelta_.data(),keyPacked,deflate))lastReferenceSend_=enet_time_get();
        }
        bool sent=false;
        if(!reliable&&reference_.id){
            const size_t completeSize=packed?packed:size;
            referenceDelta_.assign(bytes,bytes+size);
            bool validDelta=true;
#ifdef TANKTICS_COOP_DEFLATE
            if(deflate)validDelta=CoopSnapshotDeflate::apply(referenceDelta_,reference_.bytes);
            else
#endif
                applyReference(referenceDelta_.data(),size,reference_);
            referencePacket_.resize(completeSize);
            const auto length=validDelta&&completeSize>ReferenceIdSize+1?
                packWorld(referenceDelta_.data(),size,referencePacket_.data()+ReferenceIdSize,
                          completeSize-ReferenceIdSize-1,deflate):0;
            if(length){
                writeReferenceId(referencePacket_.data(),reference_.id);
                sent=sendPacket(deflate?DeflateDelta:SnapshotDelta,referencePacket_.data(),ReferenceIdSize+length,1);
                if(!sent)return false;
            }
        }
        if(!sent)sent=sendPacket(packed?(deflate?DeflateSnapshot:CompressedSnapshot):uint8_t(Message::Snapshot),
                                 packed?snapshotScratch_.data():bytes,packed?packed:size,1,reliable);
        if(sent&&!reliable&&snapshotsSinceReference_<ReferenceInterval)++snapshotsSinceReference_;
        return sent;
    }

    bool sendPacket(uint8_t kind, const uint8_t* bytes, size_t size,uint8_t channel,bool reliableSnapshot=false) {
        if(connected_){
            using Lane=ConnectedPeer::Lane;
            const auto lane=!channel?Lane::Control:reliableSnapshot?Lane::ReliableWorld:Lane::LatestWorld;
            std::vector<uint8_t> packet(Header+size);
            encodePacket(packet.data(),kind,bytes,size);
            return connected_->send(lane,packet);
        }
        if (!peer_) return false;
        // Fragmented snapshots contribute one outgoing command per fragment.
        // Bound the queued command count, including sent inputs awaiting ACK.
        const auto pending = enet_list_size(&peer_->outgoingCommands) +
                             enet_list_size(&peer_->outgoingSendReliableCommands) +
                             enet_list_size(&peer_->sentReliableCommands);
        if (pending >= 512) return false;
        const auto flags=channel&&!reliableSnapshot?ENET_PACKET_FLAG_UNRELIABLE_FRAGMENT:ENET_PACKET_FLAG_RELIABLE;
        auto* packet = enet_packet_create(nullptr, Header + size, flags);
        if (!packet) return false;
        encodePacket(packet->data,kind,bytes,size);
        if (enet_peer_send(peer_, channel, packet) == 0) return true;
        enet_packet_destroy(packet);
        return false;
    }

    static void encodePacket(uint8_t* packet,uint8_t kind,const uint8_t* bytes,size_t size){
        std::copy(Prefix.begin(),Prefix.end(),packet);
        packet[Prefix.size()]=kind;
        std::copy_n(bytes,size,packet+Header);
    }

    template<class Receive>
    void consume(uint8_t channel, const uint8_t* bytes, size_t size, Receive& receive) {
        // A snapshot may arrive before the reliable welcome on another channel.
        if (channel && !hosting_ && state_ == State::Handshake) return;
        if (size < Header || !std::equal(Prefix.begin(), Prefix.end(), bytes)) { fail(); return; }
        const auto kind = bytes[Prefix.size()];
        const auto* data = bytes + Header;
        size -= Header;
        if(!hosting_&&state_==State::Ready&&channel==0&&kind==uint8_t(Message::LobbyReturn)&&size==14){
            uint64_t epoch=0;
            for(size_t i=0;i<8;++i)epoch|=uint64_t(data[i])<<(8*i);
            if(epoch==epoch_){
                auto rules=lobbyRules_;
                rules.wins=uint32_t(data[8])|(uint32_t(data[9])<<8)|(uint32_t(data[10])<<16);
                rules.toughWins=uint32_t(data[11])|(uint32_t(data[12])<<8)|(uint32_t(data[13])<<16);
                if(rules.valid()){lobbyRules_=rules;returnToLobby_=true;}
            }
            return;
        }
        if (state_ == State::Handshake && channel == 0) {
            if (hosting_ && kind == Hello && size == content_.size() &&
                std::equal(content_.begin(), content_.end(), data)) {
                std::array<uint8_t, 9> welcome{level_};
                for (size_t i = 0; i < 8; ++i) welcome[i + 1] = uint8_t(epoch_ >> (8 * i));
                if (!sendPacket(Welcome, welcome.data(), welcome.size(), 0)) { fail(); return; }
            } else if (!hosting_ && kind == Welcome && size == 9 && data[0] < 24) {
                uint64_t epoch = 0;
                for (size_t i = 0; i < 8; ++i) epoch |= uint64_t(data[i + 1]) << (8 * i);
                if (!epoch) { fail(); return; }
                epoch_ = epoch;
                level_ = data[0];
            } else { fail(); return; }
            resetSnapshotReferences();
            ++generation_;
            state_ = State::Ready;
            return;
        }
        if(hosting_&&state_==State::Ready&&!channel&&kind==ReferenceAck&&size==ReferenceIdSize){
            if(pendingReference_.id&&pendingReference_.id==readReferenceId(data)){
                reference_=std::move(pendingReference_);
                pendingReference_={};
            }
            return;
        }
        const bool deflate=kind==DeflateSnapshot||kind==DeflateReference||kind==DeflateDelta;
        if(deflate&&!useSnapshotDeflate())return;
        const bool newReference=channel==ReferenceChannel&&(kind==ReferenceRaw||kind==ReferencePacked||kind==DeflateReference);
        const bool delta=channel==1&&(kind==SnapshotDelta||kind==DeflateDelta);
        const bool packed=kind==CompressedSnapshot||kind==DeflateSnapshot||kind==ReferencePacked||kind==DeflateReference||delta;
        if(!hosting_&&state_==State::Ready&&size<=MaxSnapshot&&
           (newReference||delta||(channel==1&&(kind==CompressedSnapshot||kind==DeflateSnapshot)))){
            uint32_t id=0;
            if(newReference||delta){
                if(size<=ReferenceIdSize)return;
                id=readReferenceId(data);
                if(!id)return;
                data+=ReferenceIdSize;
                size-=ReferenceIdSize;
            }
            if(packed){
                snapshotScratch_.resize(MaxSnapshot);
#ifdef TANKTICS_COOP_DEFLATE
                if(deflate)size=CoopSnapshotDeflate::decompress({data,size},snapshotScratch_,snapshotColumns());
                else
#endif
                {
                    if(!prepareSnapshotCoder())return;
                    size=enet_range_coder_decompress(snapshotCoder_,data,size,snapshotScratch_.data(),MaxSnapshot);
                }
                if(!size)return;
                data=snapshotScratch_.data();
            }
            if(newReference){
                // Keep the prior reference for latest-world frames that cross
                // the new reference on the network before its ACK gets back.
                if(id<reference_.id)return;
                const bool fresh=id>reference_.id;
                if(fresh){
                    pendingReference_=std::move(reference_);
                    reference_={id,std::vector<uint8_t>(data,data+size)};
                }
                std::array<uint8_t,ReferenceIdSize> ack{};
                writeReferenceId(ack.data(),id);
                sendPacket(ReferenceAck,ack.data(),ack.size(),0);
                if(!fresh)return;
                data=reference_.bytes.data();
                size=reference_.bytes.size();
            }else if(delta){
                const auto& reference=id==reference_.id?reference_:pendingReference_;
                if(id!=reference.id)return;
#ifdef TANKTICS_COOP_DEFLATE
                if(deflate){
                    if(!CoopSnapshotDeflate::apply({snapshotScratch_.data(),size},reference.bytes))return;
                }else
#endif
                    applyReference(snapshotScratch_.data(),size,reference);
            }
            if(size)receive(Message::Snapshot,data,size,generation_);
            return;
        }
        const bool allowed = hosting_ ?
            channel == 0 && (kind == uint8_t(Message::Input) || kind == uint8_t(Message::Crane)) && size <= MaxInput :
            channel == 1 && kind == uint8_t(Message::Snapshot) && size <= MaxSnapshot;
        const bool lobby=channel==0&&(hosting_?kind==uint8_t(Message::LobbyReady)&&size==2:
                                              kind==uint8_t(Message::LobbyState)&&size==LobbyStateSize);
        const bool intake=!hosting_&&channel==0&&kind==uint8_t(Message::FactoryIntake)&&size<=MaxInput;
        const bool sprite=!hosting_&&channel==(connected_?0:SpriteBurstChannel)&&
            kind==uint8_t(Message::SpriteBurst)&&size<=MaxInput&&supportsAssumedLoops();
        const bool scene=hosting_&&channel==0&&kind==uint8_t(Message::SceneReady)&&size==1&&data[0]==1;
        if (state_ == State::Ready && size && (allowed||lobby||scene||intake||sprite))
            receive(Message(kind), data, size, generation_);
        else fail();
    }

    void* snapshotCoder_ = nullptr;
    LobbyRules lobbyRules_;
    bool returnToLobby_=false;
    std::vector<uint8_t> snapshotScratch_;
#ifdef TANKTICS_COOP_DEFLATE
    std::vector<uint8_t> columnScratch_;
#endif
    SnapshotReference reference_,pendingReference_;
    uint32_t referenceId_=0,lastReferenceSend_=0;
    size_t snapshotsSinceReference_=0;
    std::vector<uint8_t> referenceDelta_,referencePacket_;
    std::unique_ptr<ConnectedPeer> connected_;
    std::function<std::unique_ptr<ConnectedPeer>()> recoverConnected_;
    ENetHost* host_ = nullptr;
    ENetPeer* peer_ = nullptr;
    State state_ = State::Closed;
    ContentId content_{};
    bool hosting_ = false;
    uint8_t level_ = 0;
    uint32_t started_ = 0;
    uint64_t generation_ = 0;
    uint64_t epoch_ = 0;
};

// Service a session during an SDL render suspension. The caller keeps the
// same guard around foreground operations on that session.
class CoopSocketPump {
public:
    ~CoopSocketPump(){
        {auto lock=guard();stopping_=true;}
        wake_.notify_all();
        if(worker_.joinable())worker_.join();
    }

    std::unique_lock<std::mutex> guard()const{return std::unique_lock(mutex_);}
    bool active()const{return bool(service_);} // Read with the guard held.

    void suspend(std::function<void()> service={}){
        auto lock=guard();
        service_=std::move(service);
        if(service_&&!worker_.joinable()){
            worker_=std::thread([this]{
                auto lock=guard();
                while(!stopping_){
                    wake_.wait(lock,[this]{return stopping_||service_;});
                    if(stopping_)break;
                    service_();
                    wake_.wait_for(lock,std::chrono::milliseconds(16),[this]{return stopping_||!service_;});
                }
            });
        }
        wake_.notify_all();
    }

private:
    mutable std::mutex mutex_;
    std::condition_variable wake_;
    std::function<void()> service_;
    bool stopping_=false;
    std::thread worker_;
};
