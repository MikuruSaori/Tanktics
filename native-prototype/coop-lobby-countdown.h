#pragma once
#include <array>
#include <cstdint>
#include <optional>

struct CoopLobbyStatus {
    static constexpr uint16_t CountdownMs=5000;
    bool guestReady=false;
    bool counting=false;
    bool starting=false;
    uint16_t remainingMs=0;

    std::array<uint8_t,3> encode() const {
        return {uint8_t((guestReady?1:0)|(counting?2:0)|(starting?4:0)),
                uint8_t(remainingMs),uint8_t(remainingMs>>8)};
    }
    static std::optional<CoopLobbyStatus> decode(const uint8_t* data,size_t size){
        if(!data||size!=3||data[0]>7)return {};
        CoopLobbyStatus status{bool(data[0]&1),bool(data[0]&2),bool(data[0]&4),
                               uint16_t(data[1]|(uint16_t(data[2])<<8))};
        if(status.remainingMs>CountdownMs||
           (status.counting!=(status.remainingMs>0))||
           ((status.counting||status.starting)&&!status.guestReady)||
           (status.counting&&status.starting))return {};
        return status;
    }
};

// The host is the sole clock owner. The same timer is used for presentation
// and admission into the campaign. Neither remote packet can start the game.
class CoopLobbyCountdown {
public:
    void guest(uint64_t generation){
        if(generation==guest_)return;
        guest_=generation;
        ready_=false;
        deadline_.reset();
        started_=false;
    }
    void ready(bool value){
        if(!guest_||started_)return;
        ready_=value;
        if(!value)deadline_.reset();
    }
    bool hostToggle(uint64_t now){
        if(!guest_||!ready_||started_)return false;
        if(deadline_){deadline_.reset();return true;}
        deadline_=now+CoopLobbyStatus::CountdownMs;
        return true;
    }
    CoopLobbyStatus advance(uint64_t now){
        if(deadline_&&now>=*deadline_){
            deadline_.reset();
            started_=true;
        }
        return {ready_,bool(deadline_),started_,
                uint16_t(deadline_?*deadline_-now:0)};
    }
    bool occupied()const{return guest_!=0;}

private:
    uint64_t guest_=0;
    bool ready_=false,started_=false;
    std::optional<uint64_t> deadline_;
};
