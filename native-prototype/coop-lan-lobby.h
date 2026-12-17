#pragma once
#include "coop-lan-discovery.h"
#include "coop-lobby-countdown.h"
#include <memory>

class CoopLanLobby {
public:
    bool host(uint16_t port,uint8_t level,uint64_t epoch,const CoopLanSession::ContentId& content,
              uint32_t bind=ENET_HOST_ANY,const std::string& name="Tanktics Lobby",bool tough=false){
        close();
        if(!session_->listen(port,level,epoch,content,bind))return false;
        if(!discovery_.start(content,true,bind)){close();return false;}
        hosting_=true;
        level_=level;
        rules_.tough=tough;
        port_=port;
        name_=name.empty()?"Tanktics Lobby":name.substr(0,24);
        return true;
    }
    bool join(const std::string& ip,uint16_t port,const CoopLanSession::ContentId& content){
        close();
        return session_->connect(ip.c_str(),port,content);
    }
    bool hostConnected(std::unique_ptr<CoopLanSession::ConnectedPeer> peer,uint8_t level,uint64_t epoch,
                       const CoopLanSession::ContentId& content,bool tough=false){
        close();
        hosting_=session_->hostConnected(std::move(peer),level,epoch,content);
        level_=level;
        rules_.tough=tough;
        return hosting_;
    }
    bool joinConnected(std::unique_ptr<CoopLanSession::ConnectedPeer> peer,const CoopLanSession::ContentId& content){
        close();
        return session_->joinConnected(std::move(peer),content);
    }
    void close(){
        session_=std::make_shared<CoopLanSession>();
        discovery_.close();
        clock_={};
        status_={};
        hosting_=false;
        port_=0;
        sent_.reset();
        guestPlatform_=hostPlatform_=0;
        sentPlatform_=false;
        level_=0;
        nextEpoch_=0;
        rules_={};
        publicInvite_.clear();
    }
    bool resume(const std::shared_ptr<CoopLanSession>& session,bool hosting,uint16_t port,
                const CoopLanSession::ContentId& content,const std::string& name){
        if(!session||!session->returningToLobby()||session->state()!=CoopLanSession::State::Ready)return false;
        close();
        session_=session;
        hosting_=hosting;
        level_=session->level();
        rules_=session->lobbyRules();
        name_=name;
        // Continue with the current peer even if LAN discovery cannot bind.
        if(hosting&&port&&discovery_.start(content,true,ENET_HOST_ANY))port_=port;
        return true;
    }
    void poll(uint64_t now){
        if(!session_)return;
        session_->poll([&](CoopLanSession::Message type,const uint8_t* data,size_t size,uint64_t generation){
            if(hosting_&&type==CoopLanSession::Message::LobbyReady&&size==2&&data[0]<=1&&data[1]>=1&&data[1]<=2){
                clock_.guest(generation);
                guestPlatform_=data[1];
                clock_.ready(data[0]!=0);
            }else if(!hosting_&&type==CoopLanSession::Message::LobbyState){
                const auto next=CoopLobbyStatus::decode(data,3);
                if(size==CoopLanSession::LobbyStateSize&&next&&data[3]>=1&&data[3]<=2&&data[4]<=2&&data[5]<24&&data[20]<=1){
                    uint64_t epoch=0;
                    for(size_t i=0;i<8;++i)epoch|=uint64_t(data[6+i])<<(8*i);
                    if(!epoch||(epoch==session_->epoch()&&(!next->starting||session_->returningToLobby())))return;
                    CoopLanSession::LobbyRules rules{
                        uint32_t(data[14])|(uint32_t(data[15])<<8)|(uint32_t(data[16])<<16),
                        uint32_t(data[17])|(uint32_t(data[18])<<8)|(uint32_t(data[19])<<16),data[20]!=0};
                    if(!rules.valid())return;
                    status_=*next;
                    hostPlatform_=data[3];
                    guestPlatform_=data[4];
                    level_=data[5];
                    nextEpoch_=epoch;
                    rules_=rules;
                }
            }
        });
        if(!hosting_){
            if(!sentPlatform_&&occupied())sentPlatform_=setReady(false);
            return;
        }
        const auto state=session_->state();
        clock_.guest(state==CoopLanSession::State::Ready?session_->generation():0);
        status_=clock_.advance(now);
        if(port_)discovery_.advertise(level_,port_,state==CoopLanSession::State::Listening,name_,rules_.tough,publicInvite_);
        if(state!=CoopLanSession::State::Ready){guestPlatform_=0;sent_.reset();return;}
        // Round up only the display interval. The host clock keeps its exact deadline.
        auto display=status_;
        display.remainingMs=uint16_t(((display.remainingMs+999)/1000)*1000);
        nextEpoch_=session_->epoch()+1;
        if(!nextEpoch_)nextEpoch_=1;
        const auto wire=CoopLanSession::lobbyUpdate(display.encode(),platform(),guestPlatform_,level_,nextEpoch_,rules_);
        if((!sent_||*sent_!=wire)&&session_->send(CoopLanSession::Message::LobbyState,wire.data(),wire.size()))
            sent_=wire;
    }
    bool hostToggle(uint64_t now){return session_&&hosting_&&clock_.hostToggle(now);}
    bool chooseLevel(uint8_t level){
        if(!hosting_||level>=24||status_.starting)return false;
        if(level!=level_){
            level_=level;
            clock_.ready(false);
            status_={};
        }
        return true;
    }
    bool chooseDifficulty(bool tough){
        if(!hosting_||status_.starting)return false;
        if(rules_.tough!=tough){
            rules_.tough=tough;
            clock_.ready(false);
            status_={};
        }
        return true;
    }
    uint8_t level()const{return nextEpoch_||hosting_||!session_?level_:session_->level();}
    uint32_t wins()const{return rules_.wins;}
    CoopLanSession::LobbyRules rules()const{return rules_;}
    bool setReady(bool ready){
        if(!session_||hosting_)return false;
        const std::array<uint8_t,2> value{uint8_t(ready?1:0),platform()};
        return session_->send(CoopLanSession::Message::LobbyReady,value.data(),value.size());
    }
    bool occupied()const{return session_&&session_->state()==CoopLanSession::State::Ready;}
    bool localHost()const{return hosting_&&port_!=0;}
    bool localSeatAvailable()const{return localHost()&&session_->state()==CoopLanSession::State::Listening;}
    void publicInvite(std::string code){publicInvite_=std::move(code);}
    bool ended()const{
        return !session_||session_->state()==CoopLanSession::State::Lost||
               session_->state()==CoopLanSession::State::Failed;
    }
    const CoopLobbyStatus& status()const{return status_;}
    static constexpr uint8_t platform(){
#ifdef __ANDROID__
        return 2;
#else
        return 1;
#endif
    }
    uint8_t playerPlatform(int index)const{
        return index==0?(hosting_?platform():hostPlatform_):(hosting_?guestPlatform_:platform());
    }
    std::shared_ptr<CoopLanSession> takeStarted(){
        if(!session_||!status_.starting||(hosting_&&(!sent_||!((*sent_)[0]&4u))))return {};
        if(!session_->beginLobbyMatch(level_,nextEpoch_,rules_))return {};
        if(hosting_)session_->flush();
        discovery_.close();
        return std::move(session_);
    }

private:
    std::shared_ptr<CoopLanSession> session_=std::make_shared<CoopLanSession>();
    CoopLanDiscovery discovery_;
    CoopLobbyCountdown clock_;
    CoopLobbyStatus status_;
    std::optional<CoopLanSession::LobbyUpdate> sent_;
    uint8_t level_=0;
    uint64_t nextEpoch_=0;
    CoopLanSession::LobbyRules rules_;
    std::string name_,publicInvite_;
    uint8_t hostPlatform_=0,guestPlatform_=0;
    bool sentPlatform_=false;
    bool hosting_=false;
    uint16_t port_=0;
};
