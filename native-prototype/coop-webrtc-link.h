#pragma once
#include "coop-lan-session.h"
#include <rtc/rtc.h>
#include <atomic>
#include <bitset>
#include <deque>
#include <mutex>
#include <string>
#include <string_view>
#ifdef TANKTICS_COOP_MEDIA
#include <chrono>
#include <condition_variable>
#include <thread>
#include <utility>
#endif

// Snapshot reassembly is independent on the reliable and replaceable lanes.
// A newer replaceable snapshot invalidates any unfinished older snapshot.
template<size_t Limit=16*1024>
class CoopWebRtcFragmentStream {
public:
    static constexpr size_t WireLimit=Limit, Header=14, Payload=WireLimit-Header;
    static constexpr size_t MaxChunks=(CoopLanSession::MaxWorldPacket+Payload-1)/Payload;
    enum class Result { Waiting, Complete, Invalid };

    static size_t wireSize(size_t size){return size+chunkCount(size)*Header;}

    template<class Send>
    bool send(std::span<const uint8_t> bytes,Send&& write){
        if(bytes.empty()||bytes.size()>CoopLanSession::MaxWorldPacket)return false;
        ++sent_;
        std::array<uint8_t,WireLimit> fragment;
        put(fragment,0,sent_,8);
        put(fragment,8,bytes.size(),4);
        for(size_t index=0;index<chunkCount(bytes.size());++index){
            const size_t offset=index*Payload;
            const size_t size=std::min(Payload,bytes.size()-offset);
            put(fragment,12,index,2);
            std::copy_n(bytes.begin()+offset,size,fragment.begin()+Header);
            if(!write(std::span<const uint8_t>(fragment.data(),Header+size)))return false;
        }
        return true;
    }

    Result receive(std::span<const uint8_t> bytes,std::vector<uint8_t>& complete){
        if(bytes.size()<=Header||bytes.size()>WireLimit)return Result::Invalid;
        const uint64_t sequence=get(bytes,0,8);
        const size_t total=get(bytes,8,4),index=get(bytes,12,2);
        if(!sequence||!total||total>CoopLanSession::MaxWorldPacket||index>=chunkCount(total))return Result::Invalid;
        const size_t offset=index*Payload;
        if(bytes.size()!=Header+std::min(Payload,total-offset))return Result::Invalid;
        if(sequence<newest_||(sequence==newest_&&pending_.empty()))return Result::Waiting;
        if(sequence>newest_){
            newest_=sequence;
            pending_.resize(total);
            seen_.reset();
        }
        if(pending_.size()!=total)return Result::Invalid;
        if(seen_.test(index))return Result::Waiting;
        std::copy(bytes.begin()+Header,bytes.end(),pending_.begin()+offset);
        seen_.set(index);
        if(seen_.count()!=chunkCount(total))return Result::Waiting;
        complete.swap(pending_);
        pending_.clear();
        return Result::Complete;
    }

private:
    static size_t chunkCount(size_t size){return (size+Payload-1)/Payload;}
    static void put(std::span<uint8_t> bytes,size_t offset,uint64_t value,size_t count){
        for(size_t i=0;i<count;++i)bytes[offset+i]=uint8_t(value>>(8*i));
    }
    static uint64_t get(std::span<const uint8_t> bytes,size_t offset,size_t count){
        uint64_t value=0;
        for(size_t i=0;i<count;++i)value|=uint64_t(bytes[offset+i])<<(8*i);
        return value;
    }
    uint64_t sent_=0,newest_=0;
    std::vector<uint8_t> pending_;
    std::bitset<MaxChunks> seen_;
};

using CoopWebRtcFragments=CoopWebRtcFragmentStream<>;

// The room client exchanges complete SDP after ICE gathering. Only hand this
// peer to CoopLanLobby once the invite is authenticated and all lanes are open.
class CoopWebRtcLink final : public CoopLanSession::ConnectedPeer {
public:
    static std::unique_ptr<CoopWebRtcLink> create(rtcConfiguration config){
        config.disableAutoNegotiation=true;
        config.maxMessageSize=int(CoopWebRtcFragments::WireLimit);
        auto link=std::unique_ptr<CoopWebRtcLink>(new CoopWebRtcLink);
        link->peer_=rtcCreatePeerConnection(&config);
        if(link->peer_<0)return {};
        rtcSetUserPointer(link->peer_,link.get());
        if(rtcSetGatheringStateChangeCallback(link->peer_,gatheringChanged)<0||
           rtcSetStateChangeCallback(link->peer_,stateChanged)<0)return {};
#ifdef TANKTICS_COOP_MEDIA
        if(rtcSetTrackCallback(link->peer_,trackReceived)<0)return {};
#endif
        constexpr std::array labels{"control","initial-world","latest-world"};
        for(size_t lane=0;lane<labels.size();++lane){
            rtcDataChannelInit init{};
            init.negotiated=true;
            init.manualStream=true;
            init.stream=uint16_t(lane);
            init.protocol="tanktics-coop-1";
            init.reliability.unreliable=lane==size_t(Lane::LatestWorld);
            init.reliability.unordered=init.reliability.unreliable;
            const int channel=rtcCreateDataChannelEx(link->peer_,labels[lane],&init);
            if(channel<0)return {};
            link->channels_[lane]=channel;
        }
        for(const auto channel:link->channels_){
            rtcSetUserPointer(channel,link.get());
            if(rtcSetMessageCallback(channel,messageReceived)<0||rtcSetErrorCallback(channel,channelError)<0)return {};
        }
        return link;
    }

    ~CoopWebRtcLink() override {
#ifdef TANKTICS_COOP_MEDIA
        if(sceneSender_.joinable()){
            {
                const std::lock_guard guard(sceneQueueMutex_);
                stopSceneSender_=true;
            }
            sceneWake_.notify_one();
            sceneSender_.join();
        }
        if(mediaTrack_>=0)rtcDeleteTrack(mediaTrack_);
#endif
        for(const auto channel:channels_)if(channel>=0)rtcDeleteDataChannel(channel);
        if(peer_>=0)rtcDeletePeerConnection(peer_);
    }

    bool offer(){
        advertisePresentation_=advertiseBriefingArrows_=advertiseAssumedLoops_=advertiseMountedPickup_=advertiseReleaseHistory_=true;
#ifdef TANKTICS_COOP_MEDIA
        rtcTrackInit init{};
        init.direction=RTC_DIRECTION_SENDONLY;
        init.codec=RTC_CODEC_OPUS;
        init.payloadType=MediaPayloadType;
        init.ssrc=MediaSource;
        init.mid="crane-media";
        mediaTrack_=rtcAddTrackEx(peer_,&init);
        advertiseMedia_=advertiseSceneMedia_=mediaTrack_>=0;
#endif
#ifdef TANKTICS_COOP_DEFLATE
        advertiseDeflate_=advertiseColumns_=true;
#endif
        return rtcSetLocalDescription(peer_,"offer")==RTC_ERR_SUCCESS;
    }
    bool answer(const std::string& remote){
        supportsPresentation_=advertisePresentation_=hasAttribute(remote,PresentationAttribute);
        supportsBriefingArrows_=advertiseBriefingArrows_=supportsPresentation_&&hasAttribute(remote,BriefingArrowAttribute);
        supportsAssumedLoops_=advertiseAssumedLoops_=supportsPresentation_&&hasAttribute(remote,AssumedLoopAttribute);
        supportsMountedPickup_=advertiseMountedPickup_=supportsPresentation_&&hasAttribute(remote,MountedPickupAttribute);
        supportsReleaseHistory_=advertiseReleaseHistory_=supportsPresentation_&&hasAttribute(remote,ReleaseHistoryAttribute);
#ifdef TANKTICS_COOP_MEDIA
        negotiatedMedia_=advertiseMedia_=hasAttribute(remote,MediaAttribute);
        negotiatedSceneMedia_=advertiseSceneMedia_=advertiseMedia_&&hasAttribute(remote,SceneAttribute);
#endif
#ifdef TANKTICS_COOP_DEFLATE
        supportsDeflate_=advertiseDeflate_=hasAttribute(remote,DeflateAttribute);
        supportsColumns_=advertiseColumns_=supportsDeflate_&&hasAttribute(remote,ColumnsAttribute);
#endif
        return rtcSetRemoteDescription(peer_,remote.c_str(),"offer")==RTC_ERR_SUCCESS&&
               rtcSetLocalDescription(peer_,"answer")==RTC_ERR_SUCCESS;
    }
    bool acceptAnswer(const std::string& remote){
        supportsPresentation_=advertisePresentation_&&hasAttribute(remote,PresentationAttribute);
        supportsBriefingArrows_=advertiseBriefingArrows_&&supportsPresentation_&&hasAttribute(remote,BriefingArrowAttribute);
        supportsAssumedLoops_=advertiseAssumedLoops_&&supportsPresentation_&&hasAttribute(remote,AssumedLoopAttribute);
        supportsMountedPickup_=advertiseMountedPickup_&&supportsPresentation_&&hasAttribute(remote,MountedPickupAttribute);
        supportsReleaseHistory_=advertiseReleaseHistory_&&supportsPresentation_&&hasAttribute(remote,ReleaseHistoryAttribute);
#ifdef TANKTICS_COOP_MEDIA
        negotiatedMedia_=advertiseMedia_&&hasAttribute(remote,MediaAttribute);
        negotiatedSceneMedia_=advertiseSceneMedia_&&negotiatedMedia_&&hasAttribute(remote,SceneAttribute);
#endif
#ifdef TANKTICS_COOP_DEFLATE
        supportsDeflate_=advertiseDeflate_&&hasAttribute(remote,DeflateAttribute);
        supportsColumns_=supportsDeflate_&&advertiseColumns_&&hasAttribute(remote,ColumnsAttribute);
#endif
        return rtcSetRemoteDescription(peer_,remote.c_str(),"answer")==RTC_ERR_SUCCESS;
    }

    std::string description()const{
        if(!gathered_)return {};
        const int length=rtcGetLocalDescription(peer_,nullptr,0);
        if(length<=1||length>64*1024)return {};
        std::string out(size_t(length),'\0');
        if(rtcGetLocalDescription(peer_,out.data(),length)<0)return {};
        out.resize(length-1);
#ifdef TANKTICS_COOP_DEFLATE
        if(advertiseDeflate_){
            const auto needed=DeflateAttribute.size()+(advertiseColumns_?ColumnsAttribute.size():0);
            if(out.size()+needed>64*1024)return {};
            out+=DeflateAttribute;
            if(advertiseColumns_)out+=ColumnsAttribute;
        }
#endif
#ifdef TANKTICS_COOP_MEDIA
        if(advertiseMedia_&&out.size()+MediaAttribute.size()<=64*1024)out+=MediaAttribute;
        if(advertiseSceneMedia_&&out.size()+SceneAttribute.size()<=64*1024)out+=SceneAttribute;
#endif
        if(advertisePresentation_&&out.size()+PresentationAttribute.size()<=64*1024)out+=PresentationAttribute;
        if(advertiseBriefingArrows_&&out.size()+BriefingArrowAttribute.size()<=64*1024)out+=BriefingArrowAttribute;
        if(advertiseAssumedLoops_&&out.size()+AssumedLoopAttribute.size()<=64*1024)out+=AssumedLoopAttribute;
        if(advertiseMountedPickup_&&out.size()+MountedPickupAttribute.size()<=64*1024)out+=MountedPickupAttribute;
        if(advertiseReleaseHistory_&&out.size()+ReleaseHistoryAttribute.size()<=64*1024)out+=ReleaseHistoryAttribute;
        return out;
    }

    bool ready()const{
        return !error_&&std::all_of(channels_.begin(),channels_.end(),[](int channel){return rtcIsOpen(channel);});
    }
    bool failed()const{return error_.load();}
    bool supportsSnapshotDeflate()const override{
#ifdef TANKTICS_COOP_DEFLATE
        return supportsDeflate_;
#else
        return false;
#endif
    }
    bool supportsSnapshotColumns()const override{
#ifdef TANKTICS_COOP_DEFLATE
        return supportsColumns_;
#else
        return false;
#endif
    }

    bool supportsPresentationMetadata()const override{return supportsPresentation_;}
    bool supportsBriefingArrows()const override{return supportsBriefingArrows_;}
    bool supportsAssumedLoops()const override{return supportsAssumedLoops_;}
    bool supportsMountedPickup()const override{return supportsMountedPickup_;}
    bool supportsReleaseHistory()const override{return supportsReleaseHistory_;}
    bool supportsCraneAuthority()const override{
#ifdef TANKTICS_COOP_MEDIA
        return negotiatedMedia_&&mediaTrack_>=0&&rtcIsOpen(mediaTrack_);
#else
        return false;
#endif
    }

    bool send(Lane lane,std::span<const uint8_t> bytes)override{
#ifdef TANKTICS_COOP_MEDIA
        if(lane==Lane::LatestCrane)
            return bytes.size()==MediaBody&&supportsCraneAuthority()&&sendMedia(PoseProfile,bytes);
        if(lane==Lane::LatestWorld&&negotiatedSceneMedia_&&supportsCraneAuthority()){
            if(bytes.empty()||bytes.size()>CoopLanSession::MaxWorldPacket)return false;
            {
                const std::lock_guard guard(sceneQueueMutex_);
                scenePending_.assign(bytes.begin(),bytes.end());
                if(!sceneSender_.joinable())sceneSender_=std::thread([this]{paceScenes();});
            }
            sceneWake_.notify_one();
            return true;
        }
#endif
        const size_t index=size_t(lane);
        if(index>=channels_.size()||bytes.empty()||!ready())return false;
        const bool control=lane==Lane::Control;
        const size_t limit=control?CoopLanSession::MaxControlPacket:CoopLanSession::MaxWorldPacket;
        if(bytes.size()>limit)return false;
        const auto channel=channels_[index];
        const int amount=rtcGetBufferedAmount(channel);
        if(amount<0){error_=true;return false;}
        if(lane==Lane::LatestWorld&&amount>0)return false;
        const size_t budget=control?64*1024:CoopWebRtcFragments::wireSize(limit);
        const size_t incoming=control?bytes.size():CoopWebRtcFragments::wireSize(bytes.size());
        if(size_t(amount)+incoming>budget)return false;
        const auto write=[&](std::span<const uint8_t> data){
            return rtcSendMessage(channel,reinterpret_cast<const char*>(data.data()),int(data.size()))==RTC_ERR_SUCCESS;
        };
        const bool sent=control?write(bytes):world_[index-1].send(bytes,write);
        if(!sent)error_=true;
        return sent;
    }

    Receive poll(Packet& packet)override{
#ifdef TANKTICS_COOP_MEDIA
        sendSceneFeedback();
#endif
        for(size_t index=0;index<channels_.size();++index){
            while(!error_){
                std::vector<uint8_t> bytes;
                {
                    std::lock_guard lock(mutex_);
#ifdef TANKTICS_COOP_MEDIA
                    if(index==size_t(Lane::LatestWorld)){
                        if(!latestPose_.empty()){
                            packet.lane=Lane::LatestCrane;
                            packet.bytes=std::exchange(latestPose_,{});
                            return Receive::Packet;
                        }
                        if(!latestMediaWorld_.empty()){
                            packet.lane=Lane::LatestWorld;
                            packet.bytes=std::exchange(latestMediaWorld_,{});
                            return Receive::Packet;
                        }
                    }
#endif
                    auto& queue=incoming_[index];
                    if(queue.empty())break;
                    bytes=std::move(queue.front());
                    queue.pop_front();
                }
                packet.lane=Lane(index);
                if(!index){
#ifdef TANKTICS_COOP_MEDIA
                    if(acceptSceneFeedback(bytes))continue;
#endif
                    packet.bytes=std::move(bytes);
                    return Receive::Packet;
                }
                const auto result=world_[index-1].receive(bytes,packet.bytes);
                if(result==CoopWebRtcFragments::Result::Complete)return Receive::Packet;
                if(result==CoopWebRtcFragments::Result::Invalid)error_=true;
            }
        }
        if(error_)return Receive::Error;
        if(std::any_of(channels_.begin(),channels_.end(),[](int channel){return rtcIsClosed(channel);}))
            return Receive::Disconnected;
        return Receive::Idle;
    }

    void flush()override{} // libdatachannel services outgoing work on its own threads.

private:
    static constexpr std::string_view PresentationAttribute="a=x-tanktics-presentation:1\r\n";
    static constexpr std::string_view BriefingArrowAttribute="a=x-tanktics-briefing-arrows:1\r\n";
    static constexpr std::string_view AssumedLoopAttribute="a=x-tanktics-assumed-loops:1\r\n";
    bool advertisePresentation_=false,supportsPresentation_=false;
    bool advertiseBriefingArrows_=false,supportsBriefingArrows_=false;
    bool advertiseAssumedLoops_=false,supportsAssumedLoops_=false;
    static constexpr std::string_view MountedPickupAttribute="a=x-tanktics-mounted-pickup:1\r\n";
    bool advertiseMountedPickup_=false,supportsMountedPickup_=false;
    static constexpr std::string_view ReleaseHistoryAttribute="a=x-tanktics-release-history:1\r\n";
    bool advertiseReleaseHistory_=false,supportsReleaseHistory_=false;
    static bool hasAttribute(const std::string& sdp,std::string_view attribute){
        for(size_t line=0;line<sdp.size();){
            if(std::string_view(sdp).substr(line).starts_with(attribute))return true;
            const auto end=sdp.find('\n',line);
            if(end==std::string::npos)return false;
            line=end+1;
        }
        return false;
    }
#ifdef TANKTICS_COOP_MEDIA
    // Authenticated RTP extensions carry replaceable game packets. The silent
    // framing payload never reaches the game's audio output.
    static constexpr uint8_t MediaPayloadType=111;
    static constexpr uint32_t MediaSource=0x544b5431;
    static constexpr size_t MediaBody=CoopLanSession::CraneAuthoritySize+6;
    static constexpr size_t MediaHeader=16;
    static constexpr uint8_t PoseProfile=0x4b,SceneProfile=0x4c;
    using SceneFragments=CoopWebRtcFragmentStream<1088>;
    static_assert(MediaBody%4==0);
    void paceScenes(){
        using Clock=std::chrono::steady_clock;
        auto nextDue=Clock::now();
        std::unique_lock queueLock(sceneQueueMutex_);
        while(!stopSceneSender_){
            sceneWake_.wait(queueLock,[&]{return stopSceneSender_||!scenePending_.empty();});
            if(stopSceneSender_)return;
            if(sceneWake_.wait_until(queueLock,nextDue,[&]{return stopSceneSender_;}))return;
            auto snapshot=std::exchange(scenePending_,{});
            queueLock.unlock();
            mediaWorld_.send(snapshot,[&](std::span<const uint8_t> part){
                queueLock.lock();
                const bool stopped=sceneWake_.wait_until(queueLock,nextDue,[&]{return stopSceneSender_;});
                queueLock.unlock();
                if(stopped||error_)return false;
                const auto sentAt=Clock::now();
                sendMedia(SceneProfile,part);
                const uint64_t bytesOnPath=part.size()+80;
                const uint64_t rate=sceneRate_.load();
                nextDue=sentAt+std::chrono::nanoseconds((bytesOnPath*8000000+rate-1)/rate);
                return true;
            });
            queueLock.lock();
        }
    }
    static uint32_t read32(const uint8_t* bytes){
        return uint32_t(bytes[0])|(uint32_t(bytes[1])<<8)|(uint32_t(bytes[2])<<16)|(uint32_t(bytes[3])<<24);
    }
    static void write32(uint8_t* bytes,uint32_t value){
        for(int i=0;i<4;++i)bytes[i]=uint8_t(value>>(8*i));
    }
    static constexpr size_t ScenePrefix=6;
    static constexpr size_t SceneReportSize=11;
    static uint64_t mediaTicks(){
        using namespace std::chrono;
        return uint64_t(duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
    }
    void sendSceneFeedback(){
        if(!negotiatedSceneMedia_||error_)return;
        const uint64_t now=mediaTicks();
        if(now<sceneNextReport_)return;
        sceneNextReport_=now+250;
        std::array<uint8_t,SceneReportSize> feedback{'S','F'};
        {
            const std::lock_guard guard(mutex_);
            if(!sceneRecvHighest_)return;
            write32(feedback.data()+2,sceneRecvHighest_);
            write32(feedback.data()+6,sceneRecvCount_);
            if(sceneWindowCount_){
                feedback[10]=uint8_t(sceneQueuedCount_*100/sceneWindowCount_);
                sceneWindowCount_=0;
                sceneQueuedCount_=0;
            }
        }
        send(Lane::Control,feedback);
    }
    bool acceptSceneFeedback(std::span<const uint8_t> data){
        if(data.size()!=SceneReportSize||data[0]!='S'||data[1]!='F')return false;
        if(!negotiatedSceneMedia_)return false;
        const uint32_t highest=read32(data.data()+2), received=read32(data.data()+6);
        if(highest<sceneReportHigh_||highest>scenePacketNonce_.load()||received<sceneReportCount_||received>highest)
            return true;
        const unsigned expected=highest-sceneReportHigh_;
        if(expected<28)return true;
        const unsigned delivered=std::min(expected,received-sceneReportCount_);
        sceneReportHigh_=highest;
        sceneReportCount_=received;
        const unsigned missingPercent=(expected-delivered)*100/expected;
        const auto queuedPercent=data[10];
        if(queuedPercent>100)return true;
        const unsigned rate=sceneRate_.load();
        unsigned next=rate;
        if(missingPercent>=19||queuedPercent>=60)next=std::max(360U,rate*83/100);
        else if(missingPercent<=7&&queuedPercent<=20)next=std::min(1000U,rate+130);
        sceneRate_=next;
        return true;
    }
    bool sendMedia(uint8_t profile,std::span<const uint8_t> data){
        const size_t prefix=profile==SceneProfile?ScenePrefix:0;
        const size_t extension=(data.size()+prefix+3)&~size_t(3);
        const size_t packetSize=MediaHeader+extension+3;
        std::array<uint8_t,MediaHeader+SceneFragments::WireLimit+8+3> packet{};
        if(packetSize>packet.size())return false;
        packet[0]=0x90;
        packet[1]=MediaPayloadType;
        const std::lock_guard sendGuard(mediaSendMutex_);
        ++mediaSequence_;
        packet[2]=uint8_t(mediaSequence_>>8);
        packet[3]=uint8_t(mediaSequence_);
        const auto time=uint32_t(mediaTicks()*48);
        for(unsigned i=0;i<4;++i){
            packet[4+i]=uint8_t(time>>(24-8*i));
            packet[8+i]=uint8_t(MediaSource>>(24-8*i));
        }
        packet[12]=0x54;
        packet[13]=profile;
        packet[14]=uint8_t((extension/4)>>8);
        packet[15]=uint8_t(extension/4);
        if(prefix){
            packet[MediaHeader]=uint8_t(data.size()>>8);
            packet[MediaHeader+1]=uint8_t(data.size());
            write32(packet.data()+MediaHeader+2,++scenePacketNonce_);
        }
        std::copy(data.begin(),data.end(),packet.begin()+MediaHeader+prefix);
        packet[packetSize-3]=0xf8;
        packet[packetSize-2]=0xff;
        packet[packetSize-1]=0xfe;
        return rtcSendMessage(mediaTrack_,reinterpret_cast<const char*>(packet.data()),int(packetSize))==
               RTC_ERR_SUCCESS;
    }
    static void RTC_API mediaReceived(int,const char* bytes,int size,void* opaque){
        auto& link=*static_cast<CoopWebRtcLink*>(opaque);
        if(size<int(MediaHeader+3)||link.error_||!link.negotiatedMedia_)return;
        const auto* data=reinterpret_cast<const uint8_t*>(bytes);
        const size_t extension=4*(size_t(data[14])*256+data[15]);
        if(data[0]!=0x90||(data[1]&0x7f)!=MediaPayloadType||data[12]!=0x54||
           size_t(size)!=MediaHeader+extension+3)return;
        try{
            const std::lock_guard guard(link.mutex_);
            if(data[13]==SceneProfile&&link.negotiatedSceneMedia_){
                if(extension<ScenePrefix)return;
                const size_t length=size_t(data[MediaHeader])*256+data[MediaHeader+1];
                if(((length+ScenePrefix+3)&~size_t(3))!=extension)return;
                const uint32_t nonce=read32(data+MediaHeader+2);
                if(!nonce)return;
                const auto senderTicks=(uint32_t(data[4])<<24)|(uint32_t(data[5])<<16)|
                                       (uint32_t(data[6])<<8)|uint32_t(data[7]);
                const int32_t transit=int32_t(uint32_t(mediaTicks()*48)-senderTicks);
                // Refresh the floor so a lasting route change does not hold
                // the sender at the minimum rate.
                const auto now=mediaTicks();
                if(!link.sceneRecvCount_){
                    link.scenePreviousFloor_=link.sceneWindowFloor_=transit;
                    link.sceneFloorAt_=now;
                }else if(now-link.sceneFloorAt_>=12000){
                    link.scenePreviousFloor_=link.sceneWindowFloor_;
                    link.sceneWindowFloor_=transit;
                    link.sceneFloorAt_=now;
                }
                link.sceneWindowFloor_=std::min(link.sceneWindowFloor_,transit);
                const int32_t floor=std::min(link.scenePreviousFloor_,link.sceneWindowFloor_);
                ++link.sceneWindowCount_;
                if(int64_t(transit)-floor>18*48)++link.sceneQueuedCount_;
                link.sceneRecvHighest_=std::max(link.sceneRecvHighest_,nonce);
                ++link.sceneRecvCount_;
                link.mediaWorld_.receive({data+MediaHeader+ScenePrefix,length},link.latestMediaWorld_);
                return;
            }
            if(data[13]!=PoseProfile||extension!=MediaBody)return;
            link.latestPose_.assign(data+MediaHeader,data+MediaHeader+MediaBody);
        }catch(...){link.error_=true;}
    }
    static void RTC_API trackReceived(int,int track,void* opaque){
        auto& link=*static_cast<CoopWebRtcLink*>(opaque);
        rtcSetUserPointer(track,opaque);
        if(!link.negotiatedMedia_)return;
        std::array<char,32> mid{};
        if(rtcGetTrackMid(track,mid.data(),int(mid.size()))<0||std::string_view(mid.data())!="crane-media")return;
        if(rtcSetMessageCallback(track,mediaReceived)<0){link.error_=true;return;}
        link.mediaTrack_=track;
    }

    static constexpr std::string_view MediaAttribute="a=x-tanktics-crane-pose:rtp-1\r\n";
    static constexpr std::string_view SceneAttribute="a=x-tanktics-live-scene:rtp-2\r\n";
    std::atomic_bool negotiatedMedia_=false,negotiatedSceneMedia_=false;
    bool advertiseMedia_=false,advertiseSceneMedia_=false;
    std::atomic_int mediaTrack_=-1;
    std::mutex mediaSendMutex_,sceneQueueMutex_;
    std::condition_variable sceneWake_;
    std::thread sceneSender_;
    bool stopSceneSender_=false;
    std::atomic_uint sceneRate_=700;
    std::atomic_uint32_t scenePacketNonce_=0;
    uint16_t mediaSequence_=0;
    uint64_t sceneNextReport_=0,sceneFloorAt_=0;
    uint32_t sceneRecvHighest_=0,sceneRecvCount_=0,sceneReportHigh_=0,sceneReportCount_=0;
    uint32_t sceneWindowCount_=0,sceneQueuedCount_=0;
    int32_t scenePreviousFloor_=0,sceneWindowFloor_=0;
    SceneFragments mediaWorld_;
    std::vector<uint8_t> latestPose_,latestMediaWorld_,scenePending_;
#endif
#ifdef TANKTICS_COOP_DEFLATE
    static constexpr std::string_view DeflateAttribute="a=x-tanktics-snapshot:slot-deflate-1\r\n";
    static constexpr std::string_view ColumnsAttribute="a=x-tanktics-snapshot-layout:graphic-byte-columns-1\r\n";
    bool advertiseDeflate_=false,supportsDeflate_=false,advertiseColumns_=false,supportsColumns_=false;
#endif
    CoopWebRtcLink()=default;
    static void gatheringChanged(int,rtcGatheringState state,void* data){
        static_cast<CoopWebRtcLink*>(data)->gathered_=state==RTC_GATHERING_COMPLETE;
    }
    static void stateChanged(int,rtcState state,void* data){
        if(state==RTC_FAILED)static_cast<CoopWebRtcLink*>(data)->error_=true;
    }
    static void channelError(int,const char*,void* data){static_cast<CoopWebRtcLink*>(data)->error_=true;}
    static void messageReceived(int channel,const char* bytes,int size,void* data){
        auto& link=*static_cast<CoopWebRtcLink*>(data);
        if(link.error_)return;
        const auto found=std::find(link.channels_.begin(),link.channels_.end(),channel);
        const size_t index=size_t(found-link.channels_.begin());
        const size_t limit=index?CoopWebRtcFragments::WireLimit:CoopLanSession::MaxControlPacket;
        if(index==link.channels_.size()||size<=0||size_t(size)>limit){link.error_=true;return;}
        try{
            std::lock_guard lock(link.mutex_);
            auto& queue=link.incoming_[index];
            const size_t capacity=index?2*CoopWebRtcFragments::MaxChunks:64;
            if(queue.size()==capacity){
                if(index!=size_t(Lane::LatestWorld)){link.error_=true;return;}
                queue.pop_front();
            }
            queue.emplace_back(bytes,bytes+size);
        }catch(...){link.error_=true;}
    }

    int peer_=-1;
    std::array<int,3> channels_{-1,-1,-1};
    std::atomic_bool gathered_=false,error_=false;
    std::mutex mutex_;
    std::array<std::deque<std::vector<uint8_t>>,3> incoming_;
    std::array<CoopWebRtcFragments,2> world_;
};
