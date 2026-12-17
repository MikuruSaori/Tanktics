#pragma once
#include <algorithm>
#include <array>
#include <vector>
#include <cstddef>
#include <cstdint>
#include <optional>

struct CoopCraneInput {
    enum class Kind : uint8_t { Relative = 1, Analog, Magnet, Home, TankClick, SetPause, TankGroup, TankBox, DropAt, PickAt, StopAt, MoveAt, Ping, SelectAt, ContextAt };
    static constexpr size_t WireSize = 25;
    static constexpr size_t MaxPendingMagnet = 16;
    static constexpr size_t MaxAimRows = 64;
    Kind kind = Kind::Relative;
    uint64_t epoch = 0, sequence = 0;
    int32_t x = 0, y = 0;
    using TankMask=std::array<uint8_t,64>;
    TankMask tanks{};
    uint32_t snapshot=0;
    uint8_t aimRow=255,modifiers=0;
    static constexpr size_t ContextSize=6;
    static bool includes(const TankMask& mask,unsigned slot){return slot<512&&(mask[slot/8]&(1u<<(slot%8)));}
    static void include(TankMask& mask,unsigned slot){if(slot<512)mask[slot/8]|=uint8_t(1u<<(slot%8));}
    static bool hasTankMask(Kind kind){return kind==Kind::TankBox||kind==Kind::MoveAt||kind==Kind::ContextAt;}

    bool valid() const {
        if (!epoch || !sequence) return false;
        switch (kind) {
        case Kind::Relative: return x >= -32768 && x <= 32767 && y >= -32768 && y <= 32767;
        case Kind::Analog: return x >= -4194304 && x <= 4194304 && y >= -4194304 && y <= 4194304;
        case Kind::TankClick: return x>=0&&x<=3; // Ctrl and Shift bits, plus the guest's displayed snapshot sequence.
        case Kind::SelectAt: return x>=0&&x<int32_t(MaxAimRows*4)&&y; // Snapshot aim row and Ctrl/Shift bits.
        case Kind::SetPause: return (x==0||x==1)&&!y;
        case Kind::TankGroup: return x>=1&&x<=3&&(x==3?y==-1:y>=0&&y<6);
        case Kind::TankBox: return !x&&y&&std::any_of(tanks.begin(),tanks.end(),[](uint8_t byte){return byte!=0;});
        case Kind::MoveAt: return x>=0&&y>=0&&x<128*65536&&y<128*65536&&
            std::any_of(tanks.begin(),tanks.end(),[](uint8_t byte){return byte!=0;});
        case Kind::ContextAt: return x>=0&&y>=0&&x<128*65536&&y<128*65536&&modifiers<=3&&
            (snapshot?aimRow<MaxAimRows:aimRow==255);
        case Kind::DropAt:
        case Kind::StopAt:
        case Kind::Ping:
        case Kind::PickAt: return x>=0&&y>=0&&x<128*65536&&y<128*65536;
        case Kind::Magnet:
        case Kind::Home: return !x && !y;
        }
        return false;
    }

    std::vector<uint8_t> encode() const {
        const size_t tail=WireSize+(hasTankMask(kind)?tanks.size():0);
        std::vector<uint8_t> out(tail+(kind==Kind::ContextAt?ContextSize:0));
        out[0] = uint8_t(kind);
        const auto put = [&](size_t offset, uint64_t value, size_t width) {
            for (size_t i = 0; i < width; ++i) out[offset + i] = uint8_t(value >> (8 * i));
        };
        put(1, epoch, 8);
        put(9, sequence, 8);
        put(17, uint32_t(x), 4);
        put(21, uint32_t(y), 4);
        if(hasTankMask(kind))std::copy(tanks.begin(),tanks.end(),out.begin()+WireSize);
        if(kind==Kind::ContextAt){
            put(tail,snapshot,4);put(tail+4,aimRow,1);put(tail+5,modifiers,1);
        }
        return out;
    }

    static std::optional<CoopCraneInput> decode(const uint8_t* bytes, size_t size) {
        if(!bytes||size<WireSize)return {};
        const auto kind=Kind(bytes[0]);
        const bool mask=hasTankMask(kind);
        const size_t tail=WireSize+(mask?TankMask{}.size():0);
        if(size!=tail+(kind==Kind::ContextAt?ContextSize:0))return {};
        const auto get = [&](size_t offset, size_t width) {
            uint64_t value = 0;
            for (size_t i = 0; i < width; ++i) value |= uint64_t(bytes[offset + i]) << (8 * i);
            return value;
        };
        const auto axis = [&](size_t offset) {
            const int64_t word = int64_t(get(offset, 4));
            return int32_t(word < 0x80000000LL ? word : word - 0x100000000LL);
        };
        CoopCraneInput input{Kind(bytes[0]), get(1, 8), get(9, 8), axis(17), axis(21)};
        if(mask)std::copy_n(bytes+WireSize,input.tanks.size(),input.tanks.begin());
        if(kind==Kind::ContextAt){
            input.snapshot=uint32_t(get(tail,4));input.aimRow=uint8_t(get(tail+4,1));
            input.modifiers=uint8_t(get(tail+5,1));
        }
        if (!input.valid()) return {};
        return input;
    }
};
