#pragma once
#include "coop-webrtc-link.h"
#include <SDL3/SDL_log.h>
#include <curl/curl.h>
#include <mbedtls/base64.h>
#include <mbedtls/entropy.h>
#include <nlohmann/json.hpp>
#include <chrono>
#include <condition_variable>
#include <stdexcept>
#include <atomic>
#include <thread>
#include <utility>

struct CoopInviteLease {
    std::string roomId, key, invite;
    uint32_t generation=0;
    bool host=false;
};

class CoopInviteClient {
    // Hosted invite services can sleep between lobbies. Only entry requests wait for wakeup.
    static constexpr long EntryTimeoutMs=65000L;
    // The room can remain valid when a hosted status response arrives late.
    static constexpr long RoomStatusTimeoutMs=9000L;
    static constexpr long RequestTimeoutMs=3000L;
public:
    using Cancellation=const std::atomic_bool*;
    using Json=nlohmann::json;
    explicit CoopInviteClient(const std::string& endpoint,bool loopbackDevelopment=false){
        static const CurlRuntime runtime;
        if(!runtime.ready)throw std::runtime_error("The invite network library could not start");
        const std::unique_ptr<CURLU,decltype(&curl_url_cleanup)> url(curl_url(),curl_url_cleanup);
        if(!url||curl_url_set(url.get(),CURLUPART_URL,endpoint.c_str(),CURLU_DISALLOW_USER)!=CURLUE_OK)
            throw std::runtime_error("The invite service address is invalid");
        const auto part=[&](CURLUPart field){
            char* value=nullptr;
            if(curl_url_get(url.get(),field,&value,0)!=CURLUE_OK)return std::string{};
            const std::unique_ptr<char,decltype(&curl_free)> owned(value,curl_free);
            return std::string(value);
        };
        const auto scheme=part(CURLUPART_SCHEME);
        const auto host=part(CURLUPART_HOST);
        loopback_=loopbackDevelopment&&scheme=="http"&&host=="127.0.0.1";
        if(host.empty()||(scheme!="https"&&!loopback_)||part(CURLUPART_PATH)!="/"||
           !part(CURLUPART_QUERY).empty()||!part(CURLUPART_FRAGMENT).empty())
            throw std::runtime_error("The invite service requires an HTTPS origin");
        origin_=scheme+"://"+host;
        const auto port=part(CURLUPART_PORT);
        if(!port.empty())origin_+=':'+port;
    }

    struct RoomSetup { std::string name,code; uint8_t level=0,protocol=0; bool tough=false; };
    struct PublicRoom { std::string name,invite; uint8_t level=0; bool tough=false; };

    std::vector<PublicRoom> publicRooms(uint8_t protocol,Cancellation stop)const{
        const auto response=request("GET","/v1/rooms",{}, {},stop,EntryTimeoutMs);
        const auto& listed=response.at("rooms");
        if(!listed.is_array()||listed.size()>48)throw std::runtime_error("Invalid online lobby list");
        std::vector<PublicRoom> rooms;
        for(const auto& entry:listed){
            const int level=entry.at("level").get<int>();
            if(level<0||level>=24||entry.at("protocol").get<int>()!=protocol)continue;
            const auto name=entry.at("name").get<std::string>(),invite=entry.at("invite").get<std::string>();
            if(name.empty()||name.size()>24||invite.size()!=4)continue;
            rooms.push_back({name,invite,uint8_t(level),entry.at("tough").get<bool>()});
        }
        return rooms;
    }

    CoopInviteLease create(Cancellation stop,std::optional<RoomSetup> setup={})const{
        CoopInviteLease room;
        room.host=true;
        room.key=localKey();
        Json payload{{"key",room.key}};
        if(setup)payload["lobby"]={{"name",setup->name},{"code",setup->code},{"level",setup->level},
                                  {"protocol",setup->protocol},{"tough",setup->tough}};
        const auto result=request("POST","/v1/rooms",{},payload,stop,EntryTimeoutMs);
        room.roomId=roomId(result);
        room.invite=result.at("invite").get<std::string>();
        if(room.invite.empty()||room.invite.size()>24)throw std::runtime_error("The service returned an invalid invite");
        return room;
    }

    CoopInviteLease join(const std::string& invite,Cancellation stop)const{
        CoopInviteLease room;
        room.key=localKey();
        room.invite=invite;
        const auto result=request("POST","/v1/join",{},Json{{"invite",invite},{"key",room.key}},stop,EntryTimeoutMs);
        room.roomId=roomId(result);
        room.generation=generation(result);
        if(!room.generation)throw std::runtime_error("The service returned an invalid guest seat");
        return room;
    }

    struct Status { uint32_t generation; bool guestPresent; std::string description; };
    Status status(const CoopInviteLease& room,Cancellation stop)const{
        const auto reply=request("GET",path(room),room.key,{},stop,RoomStatusTimeoutMs);
        Status result{generation(reply),reply.at("guestPresent").get<bool>(),{}};
        const auto& remote=reply.at("remote");
        if(!remote.is_null()){
            if(remote.at("type")!=(room.host?"answer":"offer"))throw std::runtime_error("Unexpected peer description");
            result.description=remote.at("sdp").get<std::string>();
            if(result.description.empty()||result.description.size()>64*1024||result.description.find('\0')!=std::string::npos)
                throw std::runtime_error("Invalid peer description");
        }
        return result;
    }

    std::optional<std::string> turnServer(const CoopInviteLease& room,Cancellation stop)const{
        const auto reply=request("GET",path(room)+"/ice",room.key,{},stop);
        if(generation(reply)!=room.generation)throw std::runtime_error("The guest seat changed during connection");
        const auto& turn=reply.at("turn");
        if(turn.is_null())return std::nullopt;
        auto url=turn.at("url").get<std::string>();
        const auto username=turn.at("username").get<std::string>();
        const auto credential=turn.at("credential").get<std::string>();
        if(url.ends_with("?transport=udp"))url.resize(url.size()-14);
        if(!url.starts_with("turn:")||url.size()<=5||url.size()>261||
           url.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789.-:[]",5)!=std::string::npos||
           username.empty()||username.size()>128||credential.empty()||credential.size()>128)
            throw std::runtime_error("Invalid relay configuration");
        const auto escape=[](const std::string& value){
            const std::unique_ptr<char,decltype(&curl_free)> encoded(
                curl_easy_escape(nullptr,value.data(),int(value.size())),curl_free);
            if(!encoded)throw std::runtime_error("Could not encode relay credentials");
            return std::string(encoded.get());
        };
        return "turn:"+escape(username)+":"+escape(credential)+"@"+url.substr(5);
    }

    void describe(const CoopInviteLease& room,const std::string& sdp,Cancellation stop)const{
        request("PUT",path(room)+"/description",room.key,
                Json{{"generation",room.generation},{"type",room.host?"offer":"answer"},{"sdp",sdp}},stop);
    }

    void refreshLobby(const CoopInviteLease& room,uint8_t level,bool tough,Cancellation stop)const{
        request("PUT",path(room)+"/lobby",room.key,Json{{"level",level},{"tough",tough}},stop);
    }

    void release(const CoopInviteLease& room,Cancellation stop={})const{
        if(room.host)request("DELETE",path(room),room.key,{},stop);
        else releaseGuest(room,stop);
    }

    void releaseGuest(const CoopInviteLease& room,Cancellation stop)const{
        request("DELETE",path(room)+"/guest",room.key,Json{{"generation",room.generation}},stop);
    }

private:
    static bool canceled(Cancellation stop){return stop&&stop->load();}
    struct CurlRuntime {
        bool ready=curl_global_init(CURL_GLOBAL_DEFAULT)==CURLE_OK;
        ~CurlRuntime(){if(ready)curl_global_cleanup();}
    };
    struct Headers {
        curl_slist* values=nullptr;
        ~Headers(){curl_slist_free_all(values);}
        void add(const std::string& header){
            auto* next=curl_slist_append(values,header.c_str());
            if(!next)throw std::bad_alloc();
            values=next;
        }
    };

    static std::string localKey(){
        std::array<unsigned char,32> entropy{};
        mbedtls_entropy_context context;
        mbedtls_entropy_init(&context);
        const int result=mbedtls_entropy_func(&context,entropy.data(),entropy.size());
        mbedtls_entropy_free(&context);
        if(result!=0)throw std::runtime_error("Could not generate the room key");
        std::array<unsigned char,45> base64{};
        size_t length=0;
        if(mbedtls_base64_encode(base64.data(),base64.size(),&length,entropy.data(),entropy.size())!=0||length!=44)
            throw std::runtime_error("Could not encode the room key");
        std::string key(base64.begin(),base64.begin()+43);
        std::replace(key.begin(),key.end(),'+','-');
        std::replace(key.begin(),key.end(),'/','_');
        return key;
    }

    static std::string roomId(const Json& reply){
        const auto id=reply.at("roomId").get<std::string>();
        if(id.size()!=32||id.find_first_not_of("0123456789abcdef")!=std::string::npos)
            throw std::runtime_error("The service returned an invalid room ID");
        return id;
    }
    static uint32_t generation(const Json& reply){
        const auto& value=reply.at("generation");
        if(!value.is_number_unsigned()||value.get<uint64_t>()>UINT32_MAX)
            throw std::runtime_error("The service returned an invalid seat generation");
        return value.get<uint32_t>();
    }
    static std::string path(const CoopInviteLease& room){return "/v1/rooms/"+room.roomId;}

    static size_t append(char* data,size_t size,size_t count,void* context) noexcept {
        auto& output=*static_cast<std::string*>(context);
        constexpr size_t maxReply=96*1024;
        if(size&&count>(maxReply-output.size())/size)return 0;
        try{output.append(data,size*count);}catch(...){return 0;}
        return size*count;
    }
    static int cancel(void* data,curl_off_t,curl_off_t,curl_off_t,curl_off_t){
        return canceled(static_cast<Cancellation>(data))?1:0;
    }

    Json request(const char* method,const std::string& route,const std::string& key,const Json& body,Cancellation stop,
                 long timeoutMs=RequestTimeoutMs)const{
        if(canceled(stop))throw std::runtime_error("Invite canceled");
        const std::unique_ptr<CURL,decltype(&curl_easy_cleanup)> curl(curl_easy_init(),curl_easy_cleanup);
        if(!curl)throw std::runtime_error("Could not open an invite request");
        Headers headers;
        headers.add("Accept: application/json");
        if(!key.empty())headers.add("Authorization: Bearer "+key);
        const auto encoded=body.is_null()?std::string{}:body.dump();
        if(encoded.size()>64*1024)throw std::runtime_error("The invite message is too large");
        std::string output;
        const auto url=origin_+route;
        const auto opt=[&](CURLoption option,auto value){
            if(curl_easy_setopt(curl.get(),option,value)!=CURLE_OK)throw std::runtime_error("Could not configure an invite request");
        };
        opt(CURLOPT_URL,url.c_str());
        opt(CURLOPT_PROTOCOLS_STR,loopback_?"http":"https");
        opt(CURLOPT_FOLLOWLOCATION,0L);
        opt(CURLOPT_SSL_VERIFYPEER,1L);
        opt(CURLOPT_SSL_VERIFYHOST,2L);
        if(loopback_)opt(CURLOPT_PROXY,"");
        opt(CURLOPT_CONNECTTIMEOUT_MS,1800L);
        opt(CURLOPT_TIMEOUT_MS,timeoutMs);
        opt(CURLOPT_NOSIGNAL,1L);
        opt(CURLOPT_CUSTOMREQUEST,method);
        opt(CURLOPT_WRITEFUNCTION,append);
        opt(CURLOPT_WRITEDATA,&output);
        opt(CURLOPT_NOPROGRESS,0L);
        opt(CURLOPT_XFERINFOFUNCTION,cancel);
        opt(CURLOPT_XFERINFODATA,stop);
        if(!encoded.empty()){
            headers.add("Content-Type: application/json");
            opt(CURLOPT_POSTFIELDS,encoded.data());
            opt(CURLOPT_POSTFIELDSIZE_LARGE,curl_off_t(encoded.size()));
        }
        opt(CURLOPT_HTTPHEADER,headers.values);
        auto result=curl_easy_perform(curl.get());
        // Room creation, claiming, publishing and releasing the same seat are
        // retry-safe. Don't retry server refusals or certificate errors.
        if(!canceled(stop)&&(result==CURLE_COULDNT_CONNECT||result==CURLE_OPERATION_TIMEDOUT||
           result==CURLE_RECV_ERROR||result==CURLE_SEND_ERROR||result==CURLE_GOT_NOTHING)){
            output.clear();
            opt(CURLOPT_TIMEOUT_MS,RequestTimeoutMs);
            result=curl_easy_perform(curl.get());
        }
        if(result!=CURLE_OK)throw std::runtime_error(canceled(stop)?"Invite canceled":
            std::string("Invite service connection failed: ")+curl_easy_strerror(result));
        long status=0;
        if(curl_easy_getinfo(curl.get(),CURLINFO_RESPONSE_CODE,&status)!=CURLE_OK||status<200||status>=300)
            throw std::runtime_error("Invite service rejected the request ("+std::to_string(status)+")");
        auto reply=Json::parse(output,nullptr,false);
        if(!reply.is_object())throw std::runtime_error("Invalid response from the invite service");
        return reply;
    }

    std::string origin_;
    bool loopback_=false;
};

// Discovery uses the same cancellable requests as joining and never blocks a draw.
class CoopInviteBrowser {
public:
    using Rooms=std::vector<CoopInviteClient::PublicRoom>;
    struct Snapshot {Rooms rooms;std::string error;bool loaded=false;};
    CoopInviteBrowser(CoopInviteClient client,uint8_t protocol)
        : worker_([this,client=std::move(client),protocol]{
            while(!canceled_){
                Snapshot next;
                try{next.rooms=client.publicRooms(protocol,&canceled_);}
                catch(const std::exception& error){next.error=error.what();}
                std::unique_lock lock(mutex_);
                if(canceled_)return;
                next.loaded=true;
                snapshot_=std::move(next);
                wake_.wait_for(lock,std::chrono::seconds(3),[&]{return canceled_.load();});
            }
        }){}
    ~CoopInviteBrowser(){
        canceled_=true;
        wake_.notify_all();
        worker_.join();
    }
    Snapshot snapshot()const{std::lock_guard lock(mutex_);return snapshot_;}
private:
    std::atomic_bool canceled_=false;
    mutable std::mutex mutex_;
    std::condition_variable wake_;
    Snapshot snapshot_;
    std::thread worker_;
};

// HTTP and ICE negotiation run away from the menu and render thread. Once
// ready, the already authenticated peer is handed to the ordinary co-op lobby.
class CoopInviteConnection {
public:
    enum class State { Opening, WaitingForGuest, Negotiating, Ready, Failed };
    struct Status { State state=State::Opening; std::string invite,error; };
    struct Peer { CoopInviteLease lease; std::unique_ptr<CoopWebRtcLink> link; };

    CoopInviteConnection(CoopInviteClient client,std::optional<std::string> invite,
                         std::vector<std::string> iceServers={},bool relayOnly=false,
                         std::optional<CoopInviteClient::RoomSetup> setup={})
        : worker_([this,client=std::move(client),invite=std::move(invite),
                   iceServers=std::move(iceServers),relayOnly,setup=std::move(setup)]{
            connect(client,invite,iceServers,relayOnly,setup);
        }){}

    ~CoopInviteConnection(){cancel();worker_.join();}
    Status status()const{std::lock_guard lock(mutex_);return status_;}
    void cancel(){
        {std::lock_guard lock(mutex_);canceled_=true;}
        wake_.notify_all();
    }
    bool finished()const{return finished_.load();}
    void refreshLobby(uint8_t level,bool tough){
        std::lock_guard lock(mutex_);
        lobbyRefresh_=std::pair{level,tough};
        wake_.notify_all();
    }
    std::optional<Peer> takePeer(bool keepRoom=false){
        std::lock_guard lock(mutex_);
        if(canceled_)return {};
        if(peer_)keepRoom_=keepRoom;
        auto result=std::exchange(peer_,std::nullopt);
        wake_.notify_all();
        return result;
    }
    std::unique_ptr<CoopLanSession::ConnectedPeer> replaceGuest(){
        std::lock_guard lock(mutex_);
        if(canceled_||finished_||!keepRoom_||status_.state==State::Failed)return {};
        if(!peer_){
            if(!replacementRequested_){
                replacementRequested_=true;
                wake_.notify_all();
            }
            return {};
        }
        auto link=std::move(peer_->link);
        peer_.reset();
        replacementRequested_=false;
        return link;
    }

private:
    using Clock=std::chrono::steady_clock;
    template<class Check>
    void waitUntil(Clock::time_point deadline,std::chrono::milliseconds cadence,const char* timeout,Check check){
        while(!canceled_&&Clock::now()<deadline){
            if(check())return;
            std::unique_lock lock(mutex_);
            wake_.wait_for(lock,cadence,[this]{return canceled_.load();});
        }
        throw std::runtime_error(canceled_?"Invite canceled":timeout);
    }
    void clearPreviousGuest(const CoopInviteClient& client,const CoopInviteLease& room){
        const auto status=client.status(room,&canceled_);
        if(!status.guestPresent||status.generation!=room.generation)return;
        try{client.releaseGuest(room,&canceled_);}
        catch(const std::exception&){
            const auto current=client.status(room,&canceled_);
            if(current.guestPresent&&current.generation==room.generation)throw;
        }
    }
    std::unique_ptr<CoopWebRtcLink> negotiate(const CoopInviteClient& client,const CoopInviteLease& room,
                                             const std::vector<std::string>& iceServers,bool relayOnly){
        const auto deadline=Clock::now()+std::chrono::seconds(40);
        const auto wait=[&](const char* timeout,auto check){
            waitUntil(deadline,std::chrono::milliseconds(150),timeout,std::move(check));
        };
        const auto trace=[&](const char* phase){
            SDL_Log("Tanktics co-op %s handshake: %s",room.host?"host":"guest",phase);
        };
        trace("requesting relay configuration");
        const auto turn=client.turnServer(room,&canceled_);
        trace(turn?"relay configuration available":"relay configuration unavailable");
        std::vector<const char*> servers;
        servers.reserve(iceServers.size()+size_t(bool(turn)));
        for(const auto& url:iceServers)servers.push_back(url.c_str());
        if(turn)servers.push_back(turn->c_str());
        rtcConfiguration config{};
        config.iceServers=servers.data();
        config.iceServersCount=int(servers.size());
        config.iceTransportPolicy=relayOnly?RTC_TRANSPORT_POLICY_RELAY:RTC_TRANSPORT_POLICY_ALL;
        auto peer=CoopWebRtcLink::create(config);
        if(!peer)throw std::runtime_error("Could not create the co-op peer connection");
        const auto remoteDescription=[&]{
            std::string remote;
            trace(room.host?"waiting for guest answer":"waiting for host offer");
            wait(room.host?"Timed out waiting for the guest to answer":"Timed out waiting for the host to send an offer",[&]{
                auto current=client.status(room,&canceled_);
                if(!current.guestPresent||current.generation!=room.generation)
                    throw std::runtime_error("The guest seat changed during connection");
                remote=std::move(current.description);
                return !remote.empty();
            });
            trace(room.host?"received guest answer":"received host offer");
            return remote;
        };
        const bool negotiated=room.host?peer->offer():peer->answer(remoteDescription());
        if(!negotiated)throw std::runtime_error("Could not prepare the co-op connection");
        std::string description;
        trace("gathering local connection candidates");
        wait("Timed out gathering connection candidates",[&]{
            description=peer->description();
            return !description.empty();
        });
        trace("publishing connection description");
        client.describe(room,description,&canceled_);
        if(room.host&&!peer->acceptAnswer(remoteDescription()))
            throw std::runtime_error("Could not accept the guest connection");
        trace("opening peer channels");
        wait("Timed out opening the peer connection",[&]{
            if(peer->failed())throw std::runtime_error("Could not connect to the other player");
            return peer->ready();
        });
        trace("peer channels connected");
        return peer;
    }
    void connect(const CoopInviteClient& client,const std::optional<std::string>& invite,
                 const std::vector<std::string>& iceServers,bool relayOnly,
                 const std::optional<CoopInviteClient::RoomSetup>& setup){
        struct Finish {
            std::atomic_bool& done;
            ~Finish(){done=true;}
        } finish{finished_};
        const auto stop=&canceled_;
        std::optional<CoopInviteLease> room;
        try{
            room=invite?client.join(*invite,stop):client.create(stop,setup);
            {
                std::lock_guard lock(mutex_);
                status_.invite=room->invite;
                status_.state=room->host?State::WaitingForGuest:State::Negotiating;
            }
            bool rejoining=false;
            for(;;){
                if(room->host){
                    if(room->generation){
                        clearPreviousGuest(client,*room);
                        std::lock_guard lock(mutex_);
                        status_.state=State::WaitingForGuest;
                    }
                    const auto deadline=rejoining?Clock::time_point::max():Clock::now()+std::chrono::minutes(2);
                    waitUntil(deadline,std::chrono::milliseconds(rejoining?500:150),"Timed out waiting for a guest to join",[&]{
                        const auto current=client.status(*room,stop);
                        if(!current.guestPresent)return false;
                        room->generation=current.generation;
                        return true;
                    });
                    std::lock_guard lock(mutex_);
                    status_.state=State::Negotiating;
                }
                std::unique_ptr<CoopWebRtcLink> peer;
                try{peer=negotiate(client,*room,iceServers,relayOnly);}
                catch(const std::exception&){
                    // A failed guest must give up their seat, just like a
                    // disconnected guest. The host still owns the invite.
                    if(!room->host||canceled_)throw;
                    // Report known local phase errors without printing remote metadata or credentials.
                    SDL_Log("Tanktics co-op host handshake: negotiation ended; waiting for another guest");
                    continue;
                }
                std::unique_lock lock(mutex_);
                if(canceled_)throw std::runtime_error("Invite canceled");
                peer_.emplace(Peer{*room,std::move(peer)});
                status_.state=State::Ready;
                for(;;){
                    wake_.wait(lock,[&]{
                        return canceled_||(!peer_&&(!keepRoom_||(room->host&&replacementRequested_)))||
                               (room->host&&lobbyRefresh_.has_value());
                    });
                    if(!canceled_&&room->host&&lobbyRefresh_){
                        const auto [level,tough]=*std::exchange(lobbyRefresh_,std::nullopt);
                        lock.unlock();
                        try{client.refreshLobby(*room,level,tough,stop);}
                        catch(const std::exception&){}
                        lock.lock();
                        continue;
                    }
                    break;
                }
                if(canceled_){peer_.reset();throw std::runtime_error("Invite canceled");}
                if(!keepRoom_)return;
                rejoining=true;
            }
        }catch(const std::exception& error){
            if(room)try{client.release(*room);}catch(const std::exception&){}
            std::lock_guard lock(mutex_);
            status_.state=State::Failed;
            status_.error=error.what();
        }
    }

    mutable std::mutex mutex_;
    std::atomic_bool canceled_=false;
    std::condition_variable wake_;
    Status status_;
    std::optional<Peer> peer_;
    std::optional<std::pair<uint8_t,bool>> lobbyRefresh_;
    bool keepRoom_=false;
    bool replacementRequested_=false;
    std::atomic_bool finished_=false;
    std::thread worker_;
};
