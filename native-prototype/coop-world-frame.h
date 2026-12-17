#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <limits>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// Camera-independent handoff for guest presentation. A complete frame replaces
// the previous frame, so an absent graphic retires without a separate message.
struct CoopWorldFrame {
    static constexpr size_t MaxGraphics = 1424;
    static constexpr size_t MaxMarkers = 2048;
    static constexpr size_t MaxNarration = 4096, MaxHoverName = 127;
    static constexpr size_t OpeningCameraSize=8;
    static constexpr size_t MaxBriefingArrows=32,BriefingArrowSize=11;
    static constexpr size_t MaxAssumedLoops=60,AssumedLoopSize=6;
    static constexpr size_t HeaderSize = 296, GraphicSize = 111, MarkerSize = 9, MaxFactoryOrders=10, MaxSounds=48,SoundSize=37;
    static constexpr size_t MaxAimTargets=64,AimTargetSize=37,MaxPickupTargets=32,PickupTargetSize=23;
    static constexpr size_t MaxLiquidGroups = 255;
    static constexpr uint8_t MountedPickupFlag=0x80,ReleaseHistoryFlag=0x40;
    static constexpr size_t MaxPriorReleases=7,ReleasedCargoSize=19;
    static constexpr size_t MaxInspectionModels=127,MaxInspectionSpans=254,InspectionModelSize=4,InspectionSpanSize=9;
    static constexpr size_t MaxMagnetStrips=64,MagnetStripSize=37;
    static constexpr size_t MaxDevices=512+912,MaxEngines=512,DeviceSize=48,EngineSize=26;
    static constexpr size_t MaxBytes = HeaderSize + MaxGraphics * GraphicSize + MaxMarkers * MarkerSize + MaxNarration + MaxHoverName + 4*MaxFactoryOrders+MaxSounds*SoundSize+MaxDevices*DeviceSize+MaxEngines*EngineSize+MaxMagnetStrips*MagnetStripSize+
        MaxInspectionModels*InspectionModelSize+MaxInspectionSpans*InspectionSpanSize+MaxLiquidGroups+MaxAimTargets*AimTargetSize+2+2*MaxPickupTargets*PickupTargetSize+1+MaxPriorReleases*ReleasedCargoSize+
        std::max(OpeningCameraSize+1+MaxBriefingArrows*BriefingArrowSize,1+MaxAssumedLoops*AssumedLoopSize);
    static constexpr std::array<uint8_t, 4> Magic{'T','K','F',36};

    struct Shadow {
        uint8_t style=255;
        int32_t scaleX=0,scaleZ=0,spanX=0,spanZ=0;
        int16_t yaw=0;
    };
    struct Graphic {
        static constexpr uint8_t GuestFlight=64,GuestMagnetTarget=128;
        static constexpr uint8_t HostFlight=0x10, GuestSelected=0x40, GuestHover=0x80, NativeNodeFlags=0x2f;
        uint16_t slot = 0, ownerSlot = 0, model = 0;
        uint64_t generation = 0, ownerGeneration = 0;
        uint8_t kind = 0, flags = 0, flagMask = 0, knownMaterial = 0;
        uint16_t palette = 0, spriteImage = 65535;
        int32_t liquidPlane = 0;
        int16_t chromeFaces = 0;
        uint8_t nodeFlags = 0;
        uint8_t mode = 0, shade = 0, faceColor = 0;
        uint8_t selectionMarker = 123, pickupShade = 0;
        uint16_t selectionRoot=65535; // Ready friendly tank root slot, with bit15 set on its root graphic.
        Shadow shadow;
        std::array<int32_t, 12> matrix{};
    };
    struct AssumedLoop { uint16_t slot=0,selector=0;uint8_t frame=0,control=0; };
    std::vector<AssumedLoop> assumedLoops;

    struct Crane {
        uint8_t flags = 0; // Present, accepting commands, magnet armed, bubble proximity.
        std::array<int32_t, 3> position{};
        uint16_t yaw=0;
    };
    std::array<Crane, 2> cranes{};
    struct Cursor {
        uint8_t mode=255,swatch=255,flash=255;
        uint16_t hoverRadar=65535;
        uint64_t hoverRadarGeneration=0;
        uint8_t hoverMarker=123;
        uint16_t rangeOwner=65535;
        uint64_t rangeGeneration=0;
        std::array<int32_t,3> rangeOrigin{};
        std::array<int32_t,2> range{};
        bool selected=false,ground=false,armed=false;
        std::array<int32_t,3> point{};
    } cursor;
    struct MagnetStrip {
        uint8_t player=0;
        std::array<int32_t,3> previous{},from{},to{};
    };
    std::vector<MagnetStrip> magnetStrips;
    uint64_t epoch = 0, sequence = 0;
    uint8_t level = 0;
    uint64_t craneInputAck = 0;
    uint64_t magnetInputAck = 0;
    std::array<int32_t,3> magnetPickupStep{};
    // A complete square around the guest crane. Zero means the snapshot
    // cannot classify its immediate surroundings.
    uint8_t aimRadius=0;
    struct AimTarget {
        int32_t x=0,z=0,radius=0;
        uint8_t kind=0;
        uint16_t radar=65535;
        uint8_t marker=123;
        std::array<int32_t,2> range{};
        uint8_t command=255;
        std::array<int32_t,3> commandPoint{};
    };
    std::vector<AimTarget> aimTargets;
    uint8_t pickupRadius=0;
    std::array<int32_t,3> pickupCenter{},pickupAttraction{};
    struct PickupTarget {
        uint16_t actor=0;
        uint64_t generation=0;
        std::array<int32_t,3> position{};
        bool preview=false;
    };
    std::vector<PickupTarget> pickupTargets;
    // Ordinary stack/obstacle scoring points, with the detachable top's
    // identity carried separately. A row without a preview blocks selection.
    uint8_t mountedPickupRadius=0;
    std::vector<PickupTarget> mountedPickupTargets;
    int32_t magnetCargoFloorOffset=0;
    struct ReleasedCargo {
        uint64_t sequence=0,generation=0;
        uint16_t actor=65535;
        bool contacted=false;
        bool valid()const{
            return sequence?(generation&&actor<512):(!generation&&actor==65535&&!contacted);
        }
    } releasedCargo;
    std::vector<ReleasedCargo> priorReleases;
    uint16_t shieldYaw = 0;
    uint32_t simulationTick = 0;
    int32_t liquidTick = 0;
    std::vector<uint8_t> liquidStyles; // Packed native wave profile and texture band, in level group order.
    struct Weather {
        uint32_t seed=0,time=0,travel=0,phase=0,impactOrigin=0,flashAt=0,thunderSerial=0;
        uint16_t intensity=0,exitWet=0;
        bool departing=false;
    } weather; // Time and rainfall travel are in thousandths of their source units.
    double presentationTick=-1; // Derived locally when sampling adjacent simulation frames.
    std::string hoverName;
    struct Mission {
        struct Arrow {
            int16_t left=0,top=0,centerX=0;
            uint16_t width=0,height=0;
            uint8_t image=0;
            bool operator==(const Arrow&)const=default;
        };
        enum class Phase : uint8_t {Playing, Briefing, Paused, Won, Lost, Loading};
        uint32_t clock=0,score=0;
        Phase phase=Phase::Playing;
        uint16_t shown=0;
        std::string narration;
        std::optional<std::array<int32_t,2>> openingCamera; // World-view center in 1/256 pixel units.
        std::vector<Arrow> arrows;
        bool terminal()const{return phase==Phase::Won||phase==Phase::Lost;}
        bool operator==(const Mission& other)const{
            return clock==other.clock&&score==other.score&&phase==other.phase&&
                   shown==other.shown&&narration==other.narration&&openingCamera==other.openingCamera&&arrows==other.arrows;
        }
    } mission;
    struct Factory {
        bool present=false;
        uint16_t stock=0,meter=0,health=65535;
        std::vector<std::array<uint8_t,4>> orders;
    } factory;
    struct Inspection {
        struct Model {uint16_t id=0,color=65535;};
        struct Span {uint16_t left=0,top=0,right=0,bottom=0;uint8_t color=0;};
        uint8_t actorClass=255,members=0;
        bool background=false;
        std::vector<Model> models;
        std::vector<Span> spans;
    } inspection;
    struct Sound {
        uint64_t serial=0;
        std::array<int32_t,3> position{};
        uint8_t bank=0,sample=0,level=0,sheepMix=0;
        uint16_t gain=256;
        uint8_t controller=255;
        uint64_t inputSequence=0;
        uint16_t responseRate=0;
        bool guestMagnetToggle()const{return controller==1&&bank==4&&sample==18&&inputSequence&&!responseRate;}
    };
    std::vector<Sound> sounds;
    struct AmbientDevice {
        uint16_t slot=0,speed=0;
        uint64_t generation=0;
        uint8_t kind=0,era=0,effect=0,flags=0;
        int32_t state=0,radius=0;
        std::array<int32_t,3> position{},reference{};
    };
    struct AmbientEngine {
        uint16_t slot=0,pitch=0;
        uint64_t generation=0;
        uint8_t bank=0,sample=0;
        std::array<int32_t,3> position{};
    };
    std::vector<AmbientDevice> devices;
    std::vector<AmbientEngine> engines;
    std::vector<Graphic> graphics;
    struct Marker {
        uint8_t icon=0;
        int32_t x=0,z=0;
        int style()const{return icon&63;}
        int carrier()const{return (icon>>6)-1;}
    };
    std::vector<Marker> markers;
    struct Ping {
        static constexpr uint16_t RingMs=6000, WorldMs=8500;
        static constexpr int SoundBank=4,SoundSample=49,SoundRate=8751;
        static constexpr float SoundGain=.78f;
        uint32_t serial=0;
        int32_t x=0,z=0;
        uint16_t age=0;
        bool valid()const{
            return serial?(x>=0&&z>=0&&x<128*65536&&z<128*65536&&age<WorldMs):(!x&&!z&&!age);
        }
    };
    std::array<Ping,2> pings{};

    bool valid() const {
        if (!epoch || !sequence || level >= 24 || graphics.size() > MaxGraphics ||
            markers.size() > MaxMarkers || mission.narration.size()>MaxNarration || hoverName.size()>MaxHoverName ||
            mission.shown>mission.narration.size() || uint8_t(mission.phase)>uint8_t(Mission::Phase::Loading)||
            factory.orders.size()>MaxFactoryOrders||(!factory.present&&!factory.orders.empty())||sounds.size()>MaxSounds||
            devices.size()>MaxDevices||engines.size()>MaxEngines||magnetStrips.size()>MaxMagnetStrips||
            (cursor.mode>7&&cursor.mode!=255)||(cursor.swatch>=6&&cursor.swatch!=255)||
            (cursor.flash>=12&&cursor.flash!=255)||
            (cursor.hoverRadar!=65535&&(cursor.hoverRadar>=512||!cursor.hoverRadarGeneration||
                                       cursor.hoverMarker<75||cursor.hoverMarker>=123))||
            (cursor.hoverRadar==65535&&(cursor.hoverRadarGeneration||cursor.hoverMarker!=123))||
            (cursor.rangeOwner!=65535&&(cursor.rangeOwner>=512||!cursor.rangeGeneration||!cursor.range[1]))||
            (cursor.rangeOwner==65535&&(cursor.rangeGeneration||cursor.range[0]||cursor.range[1]))||
            cursor.range[0]<0||cursor.range[1]<cursor.range[0]||cursor.range[1]>128*65536||
            inspection.models.size()>MaxInspectionModels||inspection.spans.size()>MaxInspectionSpans||
            inspection.members>MaxInspectionModels)return false;
        if(liquidTick<0||liquidStyles.size()>MaxLiquidGroups)return false;
        if(weather.travel>weather.time||weather.impactOrigin>weather.travel||weather.flashAt>weather.time||
           (!weather.seed&&(weather.intensity||weather.phase||weather.departing)))return false;
        for(const auto style:liquidStyles){
            const int band=style&15;
            if((style>>4)>11||band<2||band==8||band==9)return false;
        }
        const auto modelCount=inspection.models.size();
        switch(inspection.actorClass){
        case 0: case 9: if(modelCount!=1)return false;break;
        case 2: if(modelCount!=inspection.members)return false;break;
        case 30: if(modelCount!=3)return false;break;
        case 34: if(modelCount>1)return false;break;
        case 255: if(modelCount||inspection.background||inspection.members||!inspection.spans.empty())return false;break;
        default: return false;
        }
        for(const auto& model:inspection.models)if(model.color>255&&model.color!=65535)return false;
        for(const auto& span:inspection.spans)
            if(span.left>=span.right||span.top>=span.bottom||span.right>168||span.bottom>480)return false;
        std::array<size_t,2> ownedStrips{};
        for(const auto& strip:magnetStrips){
            if(strip.player>=cranes.size()||!(cranes[strip.player].flags&1u))return false;
            if(++ownedStrips[strip.player]>MaxMagnetStrips/2)return false;
            for(const auto* point:{&strip.previous,&strip.from,&strip.to})
                for(const int32_t axis:*point)if(axis< -1024*65536||axis>1024*65536)return false;
        }
        for(const auto& device:devices)
            if(device.slot>=MaxDevices||!device.generation||device.flags>7||
               ((device.slot<512)!=(device.effect==0)))return false;
        for(const auto& engine:engines)
            if(engine.slot>=MaxEngines||!engine.generation||engine.bank>=5||engine.pitch<1500||engine.pitch>28400)return false;
        uint64_t soundSerial=0;
        for(const auto& sound:sounds){
            if(sound.serial<=soundSerial||sound.bank>=5||sound.sheepMix>3||sound.gain>512||(sound.inputSequence&&sound.controller!=1)||
               (sound.responseRate&&(sound.controller!=1||sound.responseRate<1000||sound.responseRate>48000))||
               (sound.controller!=255&&!sound.guestMagnetToggle()&&(sound.controller>1||sound.bank!=4||sound.level>5||
                (sound.sample!=48&&sound.sample!=67&&sound.sample!=68&&
                 (sound.sample<70||sound.sample>77)))))return false;
            soundSerial=sound.serial;
        }
        for(const auto& marker:markers){
            const int style=marker.style(),carrier=marker.carrier();
            if(style>=38||style==32||carrier>1||(carrier>=0&&style!=36&&style!=37))return false;
        }
        if(mission.openingCamera){
            if(mission.phase!=Mission::Phase::Briefing)return false;
            for(int32_t coordinate:*mission.openingCamera)if(std::abs(int64_t(coordinate))>(1<<24))return false;
        }
        if(mission.arrows.size()>MaxBriefingArrows||(!mission.arrows.empty()&&!mission.openingCamera))return false;
        for(const auto& arrow:mission.arrows)
            if(!arrow.width||!arrow.height||arrow.image>=6)return false;
        for(const auto& ping:pings)if(!ping.valid())return false;
        if(!releasedCargo.valid()||priorReleases.size()>MaxPriorReleases)return false;
        uint64_t priorSequence=0;
        for(const auto& receipt:priorReleases){
            if(!receipt.valid()||receipt.sequence<=priorSequence||receipt.sequence>=releasedCargo.sequence)return false;
            priorSequence=receipt.sequence;
        }
        if(aimRadius>12||aimTargets.size()>MaxAimTargets||(!aimRadius&&!aimTargets.empty()))return false;
        for(const auto& target:aimTargets)
            if((target.kind!=1&&target.kind!=2)||target.radius<0||target.radius>128*65536||
               std::abs(int64_t(target.x))>256*65536||std::abs(int64_t(target.z))>256*65536||
               (target.command!=255&&(target.kind!=1||(target.command!=5&&target.command!=7)))||
               std::any_of(target.commandPoint.begin(),target.commandPoint.end(),[](int32_t v){return std::abs(int64_t(v))>256*65536;})||
               (target.radar==65535?(target.marker!=123||target.range[0]||target.range[1]):
                (target.kind!=1||target.radar>=512||target.marker>=123||
                 target.range[0]<0||target.range[1]<target.range[0]||target.range[1]>128*65536)))return false;
        if(pickupRadius>12||pickupTargets.size()>MaxPickupTargets||(!pickupRadius&&!pickupTargets.empty()))return false;
        const auto validPickupPoint=[](const auto& point){
            return std::all_of(point.begin(),point.end(),[](int32_t axis){return std::abs(int64_t(axis))<=256*65536;});
        };
        if(!validPickupPoint(pickupCenter)||!validPickupPoint(pickupAttraction))return false;
        int lastPickup=-1;
        for(const auto& row:pickupTargets){
            if(row.actor>=512||row.actor<=lastPickup||!row.generation||!validPickupPoint(row.position))return false;
            lastPickup=row.actor;
        }
        if(mountedPickupRadius>12||mountedPickupTargets.size()>MaxPickupTargets||
           (bool(mountedPickupRadius)!=!mountedPickupTargets.empty()))return false;
        std::array<bool,512> mountedSeen{};
        bool mount=false;
        for(const auto& row:mountedPickupTargets){
            if(!validPickupPoint(row.position))return false;
            if(!row.preview){
                if(row.actor!=65535||row.generation)return false;
                continue;
            }
            if(row.actor>=mountedSeen.size()||!row.generation||mountedSeen[row.actor])return false;
            mountedSeen[row.actor]=true;
            mount=true;
        }
        if(mountedPickupRadius&&!mount)return false;
        if(shieldYaw>=4096)return false;
        for(const auto& crane:cranes)if((crane.flags&~31u)||crane.yaw>4095||(!(crane.flags&1u)&&(crane.flags||crane.yaw)))return false;
        std::array<bool, MaxGraphics> seen{};
        for (const auto& graphic : graphics) {
            const size_t ownerLimit = graphic.kind == 0 ? 512 : 912;
            if (graphic.kind > 1 || graphic.slot >= MaxGraphics || seen[graphic.slot] ||
                graphic.ownerSlot >= ownerLimit || !graphic.generation || !graphic.ownerGeneration ||
                graphic.model >= 982 || (graphic.kind&&(graphic.knownMaterial&(Graphic::GuestFlight|Graphic::GuestMagnetTarget))) ||
                (graphic.spriteImage != 65535 && graphic.spriteImage >= 631) ||
                (graphic.nodeFlags & ~(Graphic::NativeNodeFlags|Graphic::HostFlight|Graphic::GuestSelected|Graphic::GuestHover)) != 0 ||
                ((graphic.nodeFlags&Graphic::HostFlight)&&(graphic.kind||(graphic.knownMaterial&Graphic::GuestFlight))) ||
                (graphic.flags & graphic.flagMask & 2u) == 0 ||
                (graphic.selectionMarker!=123&&(graphic.kind||graphic.selectionMarker<75||graphic.selectionMarker>=123)) ||
                ((graphic.nodeFlags&Graphic::GuestSelected)&&graphic.selectionMarker==123)||
                (graphic.selectionRoot!=65535&&(graphic.kind||(graphic.selectionRoot&0x7fffu)>=512||
                 ((graphic.selectionRoot&0x8000u)&&(graphic.selectionRoot&0x7fffu)!=graphic.ownerSlot)))||
                graphic.pickupShade>6 || (graphic.kind&&graphic.pickupShade))
                return false;
            seen[graphic.slot] = true;
        }
        return true;
    }

    bool validAssumedLoops()const{
        if(assumedLoops.empty())return true;
        if(assumedLoops.size()>MaxAssumedLoops||(!assumedLoops.empty()&&
           (mission.phase!=Mission::Phase::Playing||mission.openingCamera||!mission.arrows.empty())))return false;
        std::array<bool,MaxGraphics> modelActors{};
        for(const auto& graphic:graphics)modelActors[graphic.slot]=!graphic.kind&&graphic.spriteImage==65535;
        for(const auto& loop:assumedLoops){
            if(loop.slot>=MaxGraphics||!modelActors[loop.slot]||!(loop.control>>6)||
               !loop.selector||loop.selector==255)return false;
            modelActors[loop.slot]=false;
        }
        return true;
    }

    std::vector<uint8_t> encode() const {
        if (!valid()||!validAssumedLoops()) return {};
        std::vector<uint8_t> bytes(Magic.begin(), Magic.end());
        bytes.reserve(HeaderSize + GraphicSize * graphics.size() + MarkerSize * markers.size() + mission.narration.size()+hoverName.size()+4*factory.orders.size()+MagnetStripSize*magnetStrips.size());
        const auto put = [&](uint64_t value, size_t count) {
            for (size_t i = 0; i < count; ++i) bytes.push_back(uint8_t(value >> (i * 8)));
        };
        put(epoch, 8); put(sequence, 8); put(level, 1); put(hoverName.size(), 1); put(graphics.size(), 2);
        put(markers.size(),2);
        put(mission.clock,4);put(mission.score,4);put(uint8_t(mission.phase),1);
        put(mission.shown,2);put(mission.narration.size(),2);
        put(factory.present,1);put(factory.orders.size(),1);
        put(factory.stock,2);put(factory.meter,2);put(factory.health,2);
        put(sounds.size(),1);
        put(devices.size(),2);put(engines.size(),2);put(craneInputAck,8);put(magnetInputAck,8);put(shieldYaw,2);put(simulationTick,4);put(magnetStrips.size(),1);
        for(const auto axis:magnetPickupStep)put(uint32_t(axis),4);
        put(aimRadius,1);put(aimTargets.size(),1);
        put(pickupRadius|(mountedPickupRadius?MountedPickupFlag:0)|
            (!priorReleases.empty()?ReleaseHistoryFlag:0),1);put(pickupTargets.size(),1);
        for(auto axis:pickupCenter)put(uint32_t(axis),4);
        for(auto axis:pickupAttraction)put(uint32_t(axis),4);
        put(uint32_t(magnetCargoFloorOffset),4);
        put(releasedCargo.sequence,8);put(releasedCargo.generation,8);
        put(releasedCargo.actor,2);put(releasedCargo.contacted,1);
        for(const auto& ping:pings){put(ping.serial,4);put(uint32_t(ping.x),4);put(uint32_t(ping.z),4);put(ping.age,2);}
        put(cursor.mode,1);put((cursor.selected?1u:0u)|(cursor.ground?2u:0u)|(cursor.armed?4u:0u)|
            (!assumedLoops.empty()?8u:0u),1);put(cursor.swatch,1);
        put(inspection.actorClass,1);put(inspection.members,1);put(inspection.background,1);
        put(inspection.models.size(),1);put(inspection.spans.size(),1);
        put(uint32_t(liquidTick),4);put(liquidStyles.size(),1);
        for(const auto field:{weather.seed,weather.time,weather.travel,weather.phase,weather.impactOrigin,weather.flashAt,weather.thunderSerial})
            put(field,4);
        put(weather.intensity,2);put(weather.exitWet,2);put(weather.departing,1);
        for(int32_t axis:cursor.point)put(uint32_t(axis),4);
        put(cursor.flash,1);put(cursor.rangeOwner,2);put(cursor.rangeGeneration,8);
        put(cursor.hoverRadar,2);put(cursor.hoverRadarGeneration,8);put(cursor.hoverMarker,1);
        for(int32_t axis:cursor.rangeOrigin)put(uint32_t(axis),4);
        for(int32_t axis:cursor.range)put(uint32_t(axis),4);
        for(const auto& crane:cranes){
            put(crane.flags,1);
            for(const auto value:crane.position)put(uint32_t(value),4);
            put(crane.yaw,2);
        }
        bytes.insert(bytes.end(),liquidStyles.begin(),liquidStyles.end());
        for (const auto& graphic : graphics) {
            put(graphic.slot, 2); put(graphic.generation, 8);
            put(graphic.ownerSlot, 2); put(graphic.ownerGeneration, 8);
            put(graphic.model, 2); put(graphic.kind, 1); put(graphic.flags, 1);
            put(graphic.flagMask, 1); put(graphic.knownMaterial, 1);
            put(graphic.palette, 2); put(graphic.mode, 1); put(graphic.shade, 1);
            put(graphic.faceColor, 1);
            put(graphic.selectionMarker,1);put(graphic.pickupShade,1);put(graphic.selectionRoot,2);
            put(graphic.shadow.style,1);
            put(uint32_t(graphic.shadow.scaleX),4);put(uint32_t(graphic.shadow.scaleZ),4);
            put(uint32_t(graphic.shadow.spanX),4);put(uint32_t(graphic.shadow.spanZ),4);
            put(uint16_t(graphic.shadow.yaw),2);
            put(graphic.spriteImage, 2); put(uint32_t(graphic.liquidPlane), 4); put(graphic.nodeFlags, 1); put(uint16_t(graphic.chromeFaces),2);
            for (const auto value : graphic.matrix) put(uint32_t(value), 4);
        }
        for(const auto& marker:markers){
            put(marker.icon,1);
            put(uint32_t(marker.x),4);
            put(uint32_t(marker.z),4);
        }
        bytes.insert(bytes.end(),mission.narration.begin(),mission.narration.end());
        bytes.insert(bytes.end(),hoverName.begin(),hoverName.end());
        for(const auto& order:factory.orders)bytes.insert(bytes.end(),order.begin(),order.end());
        for(const auto& model:inspection.models){put(model.id,2);put(model.color,2);}
        for(const auto& span:inspection.spans){
            put(span.left,2);put(span.top,2);put(span.right,2);put(span.bottom,2);put(span.color,1);
        }
        for(const auto& sound:sounds){
            put(sound.serial,8);
            for(auto axis:sound.position)put(uint32_t(axis),4);
            put(sound.bank,1);put(sound.sample,1);put(sound.level,1);put(sound.sheepMix,1);put(sound.gain,2);put(sound.controller,1);put(sound.inputSequence,8);put(sound.responseRate,2);
        }
        for(const auto& device:devices){
            put(device.slot,2);put(device.generation,8);put(device.kind,1);put(device.era,1);
            put(uint32_t(device.state),4);put(device.speed,2);put(device.effect,1);
            put(uint32_t(device.radius),4);put(device.flags,1);
            for(const auto p:device.position)put(uint32_t(p),4);
            for(const auto p:device.reference)put(uint32_t(p),4);
        }
        for(const auto& engine:engines){
            put(engine.slot,2);put(engine.generation,8);put(engine.bank,1);put(engine.sample,1);put(engine.pitch,2);
            for(const auto p:engine.position)put(uint32_t(p),4);
        }
        for(const auto& strip:magnetStrips){
            put(strip.player,1);
            for(const auto* point:{&strip.previous,&strip.from,&strip.to})
                for(const int32_t axis:*point)put(uint32_t(axis),4);
        }
        for(const auto& target:aimTargets){
            put(uint32_t(target.x),4);put(uint32_t(target.z),4);
            put(uint32_t(target.radius),4);put(target.kind,1);
            put(target.radar,2);put(target.marker,1);
            for(const int32_t range:target.range)put(uint32_t(range),4);
            put(target.command,1);
            for(const auto axis:target.commandPoint)put(uint32_t(axis),4);
        }
        for(const auto& row:pickupTargets){
            put(row.actor,2);put(row.generation,8);
            for(auto axis:row.position)put(uint32_t(axis),4);
            put(row.preview,1);
        }
        if(mountedPickupRadius){
            put(mountedPickupRadius,1);put(mountedPickupTargets.size(),1);
            for(const auto& row:mountedPickupTargets){
                put(row.actor,2);put(row.generation,8);
                for(auto axis:row.position)put(uint32_t(axis),4);
                put(row.preview,1);
            }
        }
        if(!priorReleases.empty()){
            put(priorReleases.size(),1);
            for(const auto& receipt:priorReleases){
                put(receipt.sequence,8);put(receipt.generation,8);put(receipt.actor,2);put(receipt.contacted,1);
            }
        }
        if(mission.openingCamera)for(const auto coordinate:*mission.openingCamera)put(uint32_t(coordinate),4);
        if(!mission.arrows.empty()){
            put(mission.arrows.size(),1);
            for(const auto& arrow:mission.arrows){
                put(uint16_t(arrow.left),2);put(uint16_t(arrow.top),2);put(uint16_t(arrow.centerX),2);
                put(arrow.width,2);put(arrow.height,2);put(arrow.image,1);
            }
        }
        if(!assumedLoops.empty()){
            put(assumedLoops.size(),1);
            for(const auto& loop:assumedLoops){
                put(loop.slot,2);put(loop.selector,2);put(loop.frame,1);put(loop.control,1);
            }
        }
        return bytes;
    }

    static std::optional<CoopWorldFrame> decode(const uint8_t* bytes, size_t size) {
        if (!bytes || size < HeaderSize || size > MaxBytes) return {};
        for (size_t i = 0; i < Magic.size(); ++i)
            if (bytes[i] != Magic[i]) return {};
        size_t cursor = Magic.size();
        const auto get = [&](size_t count) {
            uint64_t value = 0;
            for (size_t i = 0; i < count; ++i) value |= uint64_t(bytes[cursor++]) << (8 * i);
            return value;
        };
        CoopWorldFrame frame;
        frame.epoch = get(8); frame.sequence = get(8); frame.level = uint8_t(get(1));
        const size_t hoverNameSize=get(1);
        const size_t count = size_t(get(2));
        const size_t markerCount=get(2);
        frame.mission.clock=uint32_t(get(4));frame.mission.score=uint32_t(get(4));
        frame.mission.phase=Mission::Phase(get(1));frame.mission.shown=uint16_t(get(2));
        const size_t narrationSize=get(2);
        const auto factoryPresent=get(1),factoryCount=get(1);
        frame.factory.present=factoryPresent!=0;
        frame.factory.stock=uint16_t(get(2));frame.factory.meter=uint16_t(get(2));frame.factory.health=uint16_t(get(2));
        const size_t soundCount=get(1);
        const size_t deviceCount=get(2),engineCount=get(2);
        frame.craneInputAck=get(8);frame.magnetInputAck=get(8);frame.shieldYaw=uint16_t(get(2));frame.simulationTick=uint32_t(get(4));
        const size_t stripCount=get(1);
        for(auto& axis:frame.magnetPickupStep)axis=int32_t(uint32_t(get(4)));
        frame.aimRadius=uint8_t(get(1));const size_t aimTargetCount=get(1);
        const auto pickupFlags=uint8_t(get(1));
        frame.pickupRadius=pickupFlags&~(MountedPickupFlag|ReleaseHistoryFlag);
        const size_t pickupCount=get(1);
        for(auto& axis:frame.pickupCenter)axis=int32_t(uint32_t(get(4)));
        for(auto& axis:frame.pickupAttraction)axis=int32_t(uint32_t(get(4)));
        frame.magnetCargoFloorOffset=int32_t(uint32_t(get(4)));
        frame.releasedCargo.sequence=get(8);frame.releasedCargo.generation=get(8);
        frame.releasedCargo.actor=uint16_t(get(2));const auto contacted=get(1);
        if(contacted>1)return {};
        frame.releasedCargo.contacted=contacted!=0;
        for(auto& ping:frame.pings){
            ping.serial=uint32_t(get(4));ping.x=int32_t(uint32_t(get(4)));
            ping.z=int32_t(uint32_t(get(4)));ping.age=uint16_t(get(2));
        }
        frame.cursor.mode=uint8_t(get(1));const auto selected=get(1);frame.cursor.swatch=uint8_t(get(1));
        frame.inspection.actorClass=uint8_t(get(1));frame.inspection.members=uint8_t(get(1));
        const auto inspectionBackground=get(1);frame.inspection.background=inspectionBackground!=0;
        const auto inspectionModels=get(1),inspectionSpans=get(1);
        const auto liquidTime=get(4),liquidCount=get(1);
        if(liquidTime>uint64_t(std::numeric_limits<int32_t>::max()))return {};
        frame.liquidTick=int32_t(liquidTime);
        for(auto* field:{&frame.weather.seed,&frame.weather.time,&frame.weather.travel,&frame.weather.phase,
                         &frame.weather.impactOrigin,&frame.weather.flashAt,&frame.weather.thunderSerial})
            *field=uint32_t(get(4));
        frame.weather.intensity=uint16_t(get(2));frame.weather.exitWet=uint16_t(get(2));
        const auto departing=get(1);
        if(departing>1)return {};
        frame.weather.departing=departing!=0;
        if(count>MaxGraphics||markerCount>MaxMarkers||narrationSize>MaxNarration||hoverNameSize>MaxHoverName||
           factoryPresent>1||factoryCount>MaxFactoryOrders||soundCount>MaxSounds||
           deviceCount>MaxDevices||engineCount>MaxEngines||stripCount>MaxMagnetStrips||selected>15||
           inspectionBackground>1||inspectionModels>MaxInspectionModels||inspectionSpans>MaxInspectionSpans||
           aimTargetCount>MaxAimTargets||pickupCount>MaxPickupTargets)return {};
        size_t frameSize=HeaderSize+count*GraphicSize+markerCount*MarkerSize+narrationSize+hoverNameSize+4*factoryCount+soundCount*SoundSize+
                 deviceCount*DeviceSize+engineCount*EngineSize+stripCount*MagnetStripSize+
                 inspectionModels*InspectionModelSize+inspectionSpans*InspectionSpanSize+liquidCount+
                 aimTargetCount*AimTargetSize+pickupCount*PickupTargetSize;
        size_t mountedCount=0;
        if(pickupFlags&MountedPickupFlag){
            if(size<frameSize+2)return {};
            frame.mountedPickupRadius=bytes[frameSize];
            mountedCount=bytes[frameSize+1];
            if(!frame.mountedPickupRadius||!mountedCount||mountedCount>MaxPickupTargets)return {};
            frameSize+=2+mountedCount*PickupTargetSize;
        }
        size_t priorReleaseCount=0;
        if(pickupFlags&ReleaseHistoryFlag){
            if(size<=frameSize)return {};
            priorReleaseCount=bytes[frameSize];
            if(!priorReleaseCount||priorReleaseCount>MaxPriorReleases)return {};
            frameSize+=1+priorReleaseCount*ReleasedCargoSize;
        }
        const bool hasAssumedLoops=(selected&8u)!=0;
        if(hasAssumedLoops?size<frameSize+1+AssumedLoopSize:
                          (size!=frameSize&&size<frameSize+OpeningCameraSize))return {};
        const bool hasOpeningCamera=!hasAssumedLoops&&size>=frameSize+OpeningCameraSize;
        const auto signedWord = [&] {
            const auto word = int64_t(get(4));
            return int32_t(word <= std::numeric_limits<int32_t>::max() ? word : word - 0x100000000LL);
        };
        frame.cursor.selected=(selected&1u)!=0;
        frame.cursor.ground=(selected&2u)!=0;
        frame.cursor.armed=(selected&4u)!=0;
        for(int32_t& axis:frame.cursor.point)axis=signedWord();
        frame.cursor.flash=uint8_t(get(1));frame.cursor.rangeOwner=uint16_t(get(2));frame.cursor.rangeGeneration=get(8);
        frame.cursor.hoverRadar=uint16_t(get(2));frame.cursor.hoverRadarGeneration=get(8);frame.cursor.hoverMarker=uint8_t(get(1));
        for(auto& axis:frame.cursor.rangeOrigin)axis=signedWord();
        for(auto& axis:frame.cursor.range)axis=signedWord();
        for(auto& crane:frame.cranes){
            crane.flags=uint8_t(get(1));
            for(auto& value:crane.position)value=signedWord();
            crane.yaw=uint16_t(get(2));
        }
        frame.liquidStyles.assign(bytes+cursor,bytes+cursor+liquidCount);
        cursor+=liquidCount;
        frame.graphics.resize(count);
        for (auto& graphic : frame.graphics) {
            graphic.slot = uint16_t(get(2)); graphic.generation = get(8);
            graphic.ownerSlot = uint16_t(get(2)); graphic.ownerGeneration = get(8);
            graphic.model = uint16_t(get(2)); graphic.kind = uint8_t(get(1));
            graphic.flags = uint8_t(get(1)); graphic.flagMask = uint8_t(get(1));
            graphic.knownMaterial = uint8_t(get(1)); graphic.palette = uint16_t(get(2));
            graphic.mode = uint8_t(get(1)); graphic.shade = uint8_t(get(1));
            graphic.faceColor = uint8_t(get(1));
            graphic.selectionMarker=uint8_t(get(1));graphic.pickupShade=uint8_t(get(1));graphic.selectionRoot=uint16_t(get(2));
            graphic.shadow.style=uint8_t(get(1));
            graphic.shadow.scaleX=signedWord();graphic.shadow.scaleZ=signedWord();
            graphic.shadow.spanX=signedWord();graphic.shadow.spanZ=signedWord();
            const int yaw=int(get(2));graphic.shadow.yaw=int16_t(yaw<32768?yaw:yaw-65536);
            graphic.spriteImage = uint16_t(get(2));
            graphic.liquidPlane = signedWord();
            graphic.nodeFlags = uint8_t(get(1));
            const int chrome=int(get(2));
            graphic.chromeFaces=int16_t(chrome<32768?chrome:chrome-65536);
            for (auto& value : graphic.matrix) value = signedWord();
        }
        frame.markers.resize(markerCount);
        for(auto& marker:frame.markers){
            marker.icon=uint8_t(get(1));
            marker.x=signedWord();
            marker.z=signedWord();
        }
        frame.mission.narration.assign(reinterpret_cast<const char*>(bytes+cursor),narrationSize);
        cursor+=narrationSize;
        frame.hoverName.assign(reinterpret_cast<const char*>(bytes+cursor),hoverNameSize);
        cursor+=hoverNameSize;
        frame.factory.orders.resize(factoryCount);
        for(auto& order:frame.factory.orders)for(auto& value:order)value=uint8_t(get(1));
        frame.inspection.models.resize(inspectionModels);
        for(auto& model:frame.inspection.models){model.id=uint16_t(get(2));model.color=uint16_t(get(2));}
        frame.inspection.spans.resize(inspectionSpans);
        for(auto& span:frame.inspection.spans){
            span.left=uint16_t(get(2));span.top=uint16_t(get(2));span.right=uint16_t(get(2));
            span.bottom=uint16_t(get(2));span.color=uint8_t(get(1));
        }
        frame.sounds.resize(soundCount);
        for(auto& sound:frame.sounds){
            sound.serial=get(8);
            for(auto& axis:sound.position)axis=signedWord();
            sound.bank=uint8_t(get(1));sound.sample=uint8_t(get(1));sound.level=uint8_t(get(1));
            sound.sheepMix=uint8_t(get(1));sound.gain=uint16_t(get(2));sound.controller=uint8_t(get(1));sound.inputSequence=get(8);sound.responseRate=uint16_t(get(2));
        }
        frame.devices.resize(deviceCount);
        for(auto& device:frame.devices){
            device.slot=uint16_t(get(2));device.generation=get(8);device.kind=uint8_t(get(1));device.era=uint8_t(get(1));
            device.state=signedWord();device.speed=uint16_t(get(2));device.effect=uint8_t(get(1));
            device.radius=signedWord();device.flags=uint8_t(get(1));
            for(auto& p:device.position)p=signedWord();
            for(auto& p:device.reference)p=signedWord();
        }
        frame.engines.resize(engineCount);
        for(auto& engine:frame.engines){
            engine.slot=uint16_t(get(2));engine.generation=get(8);engine.bank=uint8_t(get(1));
            engine.sample=uint8_t(get(1));engine.pitch=uint16_t(get(2));
            for(auto& p:engine.position)p=signedWord();
        }
        frame.magnetStrips.resize(stripCount);
        for(auto& strip:frame.magnetStrips){
            strip.player=uint8_t(get(1));
            for(auto* point:{&strip.previous,&strip.from,&strip.to})
                for(int32_t& axis:*point)axis=signedWord();
        }
        frame.aimTargets.resize(aimTargetCount);
        for(auto& target:frame.aimTargets){
            target.x=signedWord();target.z=signedWord();target.radius=signedWord();target.kind=uint8_t(get(1));
            target.radar=uint16_t(get(2));target.marker=uint8_t(get(1));
            for(int32_t& range:target.range)range=signedWord();
            target.command=uint8_t(get(1));
            for(int32_t& axis:target.commandPoint)axis=signedWord();
        }
        frame.pickupTargets.resize(pickupCount);
        for(auto& row:frame.pickupTargets){
            row.actor=uint16_t(get(2));row.generation=get(8);
            for(auto& axis:row.position)axis=signedWord();
            const auto preview=get(1);
            if(preview>1)return {};
            row.preview=preview!=0;
        }
        if(mountedCount){
            get(2);
            frame.mountedPickupTargets.resize(mountedCount);
            for(auto& row:frame.mountedPickupTargets){
                row.actor=uint16_t(get(2));row.generation=get(8);
                for(auto& axis:row.position)axis=signedWord();
                const auto preview=get(1);
                if(preview>1)return {};
                row.preview=preview!=0;
            }
        }
        if(priorReleaseCount){
            get(1);
            frame.priorReleases.resize(priorReleaseCount);
            for(auto& receipt:frame.priorReleases){
                receipt.sequence=get(8);receipt.generation=get(8);receipt.actor=uint16_t(get(2));
                const auto contact=get(1);
                if(contact>1)return {};
                receipt.contacted=contact!=0;
            }
        }
        if(hasOpeningCamera)frame.mission.openingCamera=std::array<int32_t,2>{signedWord(),signedWord()};
        if(!hasAssumedLoops&&cursor<size){
            const auto arrowCount=get(1);
            if(!arrowCount||arrowCount>MaxBriefingArrows||size-cursor!=arrowCount*BriefingArrowSize)return {};
            frame.mission.arrows.reserve(arrowCount);
            for(size_t i=0;i<arrowCount;++i){
                Mission::Arrow arrow;
                arrow.left=int16_t(get(2));arrow.top=int16_t(get(2));arrow.centerX=int16_t(get(2));
                arrow.width=uint16_t(get(2));arrow.height=uint16_t(get(2));arrow.image=uint8_t(get(1));
                frame.mission.arrows.push_back(arrow);
            }
        }
        if(hasAssumedLoops){
            const auto count=get(1);
            if(!count||count>MaxAssumedLoops||size-cursor!=count*AssumedLoopSize)return {};
            frame.assumedLoops.reserve(count);
            for(size_t i=0;i<count;++i){
                AssumedLoop loop;
                loop.slot=uint16_t(get(2));loop.selector=uint16_t(get(2));
                loop.frame=uint8_t(get(1));loop.control=uint8_t(get(1));
                frame.assumedLoops.push_back(loop);
            }
        }
        if (!frame.valid()||!frame.validAssumedLoops()) return {};
        return frame;
    }
};

class CoopWorldReplica {
    struct LocalGraphic {
        uint64_t generation=0,ownerGeneration=0;
        uint32_t tick=0;
        uint16_t ownerSlot=0;
    };
    using LocalHistory=std::array<LocalGraphic,CoopWorldFrame::MaxGraphics>;
public:
    static constexpr uint64_t StepNs=49000000, PlaybackDelayNs=2*StepNs;
    void reset(uint64_t epoch, uint8_t level) {
        epoch_ = epoch;
        level_ = level;
        frame_.reset();
        history_.clear();
        frameAt_=0;
        resetPlaybackDelay();
        localHistory_={};
    }

    bool receive(const uint8_t* bytes, size_t size, uint64_t arrival=0) {
        auto next = CoopWorldFrame::decode(bytes, size);
        if (!next || next->epoch != epoch_ || next->level != level_ ||
            (frame_ && next->sequence <= frame_->sequence))
            return false;
        constexpr auto cargo=CoopWorldFrame::Graphic::GuestFlight|CoopWorldFrame::Graphic::GuestMagnetTarget;
        for(const auto& graphic:next->graphics)if((graphic.knownMaterial&cargo)==cargo)
            localHistory_[graphic.slot]={graphic.generation,graphic.ownerGeneration,next->simulationTick,graphic.ownerSlot};
        using Phase=CoopWorldFrame::Mission::Phase;
        const bool timed=arrival&&frame_&&frameAt_&&
            frame_->mission.phase==Phase::Playing&&next->mission.phase==Phase::Playing;
        const uint32_t ticks=timed?next->simulationTick-frame_->simulationTick:0;
        if(timed&&!ticks){
            // A score, narration or audio packet can update the current
            // authoritative state without adding a new movement sample.
            frame_=std::move(next);
            return true;
        }
        if(arrival&&(!timed||ticks>3||arrival>frameAt_+5*StepNs)){
            history_.clear();
            frameAt_=arrival;
            resetPlaybackDelay();
            movementArrival_=arrival;
            frame_=std::move(next);
            return true;
        }
        if(frame_){
            if(history_.size()==5)history_.pop_front();
            history_.push_back({std::move(*frame_),frameAt_});
        }
        if(timed){
            adjustPlaybackDelay(arrival,ticks);
            // Animation duration comes from the host simulation. A limited
            // clock correction tracks drift without rescaling each packet.
            const int64_t predicted=int64_t(frameAt_+ticks*StepNs);
            frameAt_=uint64_t(predicted+std::clamp<int64_t>(int64_t(arrival)-predicted,-2000000,2000000));
        }else frameAt_=arrival;
        frame_=std::move(next);
        return true;
    }

    const CoopWorldFrame* frame() const { return frame_ ? &*frame_ : nullptr; }
    const CoopWorldFrame* previousFrame() const { return history_.empty() ? nullptr : &history_.back().frame; }
    std::optional<CoopWorldFrame> interpolate(double alpha)const{
        const auto* previous=previousFrame();
        return previous&&frame_&&frame_->sequence==previous->sequence+1?
               blendFrames(*previous,*frame_,alpha):std::nullopt;
    }

    bool playingBackAt(uint64_t now)const{return frameAt_&&now<frameAt_+playbackDelay(now);}
    uint64_t assumedPresentationNs(uint64_t now,bool smooth)const{
        if(!frame_||!frameAt_||frame_->mission.phase!=CoopWorldFrame::Mission::Phase::Playing)return 0;
        const auto settled=frameAt_+(smooth?playbackDelay(now):0);
        return now>settled?std::min(now-settled,2*StepNs):0;
    }
    bool assumedLoopPending(uint64_t now)const{
        return frame_&&frameAt_&&frame_->mission.phase==CoopWorldFrame::Mission::Phase::Playing&&
               (!frame_->assumedLoops.empty()||!frame_->liquidStyles.empty()||frame_->weather.seed)&&
               now<frameAt_+playbackDelay(now)+3*StepNs;
    }
    std::optional<CoopWorldFrame> atPresentationTime(uint64_t now,bool remoteOnly=false)const{
        const uint64_t delay=remoteOnly?playbackDelay(now):PlaybackDelayNs;
        if(!frame_||history_.empty()||now<delay)return {};
        const uint64_t target=now-delay;
        const CoopWorldFrame* after=&*frame_;
        uint64_t end=frameAt_;
        for(auto before=history_.rbegin();before!=history_.rend();++before){
            if(target>=before->at||before==history_.rend()-1){
                if(!before->at||target>=end||end<=before->at)return {};
                const double elapsed=target>before->at?double(target-before->at):0.0;
                return blendFrames(before->frame,*after,elapsed/double(end-before->at),
                                   remoteOnly?&*frame_:nullptr,remoteOnly?&localHistory_:nullptr);
            }
            after=&before->frame;
            end=before->at;
        }
        return {};
    }

private:
    void resetPlaybackDelay(){
        movementArrival_=0;
        delayAt_=0;
        delayFrom_=delayGoal_=PlaybackDelayNs;
        stableFrames_=0;
    }
    uint64_t playbackDelay(uint64_t now)const{
        const uint64_t elapsed=now>delayAt_?now-delayAt_:0;
        // Grow by at most half the elapsed time so playback never runs backward.
        if(delayFrom_<=delayGoal_)return delayFrom_+std::min(delayGoal_-delayFrom_,elapsed/2);
        return delayFrom_-std::min(delayFrom_-delayGoal_,elapsed/8);
    }
    void adjustPlaybackDelay(uint64_t arrival,uint32_t ticks){
        const uint64_t gap=movementArrival_&&arrival>movementArrival_?arrival-movementArrival_:0;
        movementArrival_=arrival;
        // An in-order snapshot can still arrive after playback ran out.
        const bool burst=gap>2*StepNs;
        delayFrom_=playbackDelay(arrival);
        delayAt_=arrival;
        if(ticks==3||burst){
            const uint64_t reserve=std::clamp(gap+StepNs/2,PlaybackDelayNs+StepNs,4*StepNs);
            delayGoal_=std::max(delayGoal_,reserve);
        }
        if(ticks!=1||burst)stableFrames_=0;
        else if(delayGoal_!=PlaybackDelayNs&&++stableFrames_>=24)delayGoal_=PlaybackDelayNs;
    }

    static std::optional<CoopWorldFrame> blendFrames(const CoopWorldFrame& before,
                                                    const CoopWorldFrame& after,double alpha,
                                                    const CoopWorldFrame* local=nullptr,const LocalHistory* localHistory=nullptr){
        using Phase=CoopWorldFrame::Mission::Phase;
        if(!std::isfinite(alpha)||alpha<0||alpha>=1||
           after.mission.phase!=Phase::Playing||before.mission.phase!=Phase::Playing)return {};
        auto sample=local?*local:after;
        sample.liquidTick=before.liquidTick;
        sample.liquidStyles=before.liquidStyles;
        auto& weather=sample.weather;
        weather=before.weather;
        if(weather.seed&&weather.seed==after.weather.seed&&weather.departing==after.weather.departing){
            const auto step=[alpha](auto a,auto b){return std::lround(double(a)+(double(b)-a)*alpha);};
            weather.time=uint32_t(step(weather.time,after.weather.time));
            weather.travel=uint32_t(step(weather.travel,after.weather.travel));
            weather.phase=uint32_t(step(weather.phase,after.weather.phase));
            weather.intensity=uint16_t(step(weather.intensity,after.weather.intensity));
            if(after.weather.flashAt<=weather.time)weather.flashAt=after.weather.flashAt;
        }
        if(local){
            std::erase_if(sample.magnetStrips,[](const auto& strip){return strip.player==0;});
            for(const auto& strip:after.magnetStrips)
                if(strip.player==0)sample.magnetStrips.push_back(strip);
        }
        const int turn=(int(after.shieldYaw)-int(before.shieldYaw)+6144)%4096-2048;
        sample.shieldYaw=uint16_t((int(before.shieldYaw)+int(std::lround(turn*alpha)))&4095);
        const auto blendAt=[](auto& to,const auto& from,int first,int step,double fraction){
            constexpr double maxTravel=8*65536.0;
            double distance=0;
            for(int i=0;i<3;++i){
                const auto at=first+i*step;
                const double dx=double(to[at])-from[at];
                distance+=dx*dx;
            }
            if(distance>maxTravel*maxTravel)return;
            for(int i=0;i<3;++i){
                const auto at=first+i*step;
                to[at]=int32_t(std::lround(from[at]+(double(to[at])-from[at])*fraction));
            }
        };
        const auto blend=[&](auto& to,const auto& from,int first,int step){blendAt(to,from,first,step,alpha);};
        sample.presentationTick=double(before.simulationTick)+uint32_t(after.simulationTick-before.simulationTick)*alpha;
        if(before.cursor.rangeOwner==after.cursor.rangeOwner&&
           before.cursor.rangeGeneration==after.cursor.rangeGeneration&&
           before.cursor.rangeOwner!=65535&&sample.cursor.rangeOwner==after.cursor.rangeOwner&&
           sample.cursor.rangeGeneration==after.cursor.rangeGeneration){
            sample.cursor.rangeOrigin=after.cursor.rangeOrigin;
            blend(sample.cursor.rangeOrigin,before.cursor.rangeOrigin,0,1);
        }
        if((!local||local->sequence==after.sequence)&&before.cursor.mode==after.cursor.mode&&
           before.cursor.flash==255&&after.cursor.flash==255&&
           sample.cursor.mode!=255)blend(sample.cursor.point,before.cursor.point,0,1);
        for(size_t i=0;i<(local?1:sample.cranes.size());++i)
            if((sample.cranes[i].flags&after.cranes[i].flags&before.cranes[i].flags&1u)!=0){
                sample.cranes[i].position=after.cranes[i].position;
                blend(sample.cranes[i].position,before.cranes[i].position,0,1);
            }
        using Graphic=CoopWorldFrame::Graphic;
        std::array<const Graphic*,CoopWorldFrame::MaxGraphics> old{},next{};
        for(const auto& row:before.graphics)old[row.slot]=&row;
        if(local)for(const auto& row:after.graphics)next[row.slot]=&row;
        const auto same=[](const Graphic& row,const Graphic* other){
            return other&&other->generation==row.generation&&other->ownerSlot==row.ownerSlot&&
                   other->ownerGeneration==row.ownerGeneration;
        };
        for(auto& row:sample.graphics){
            const auto* prior=old[row.slot];
            const auto* endpoint=local?next[row.slot]:nullptr;
            if(local){
                // Remote cargo uses ownership at the buffered endpoint.
                row.nodeFlags&=uint8_t(~Graphic::HostFlight);
                if(!(row.knownMaterial&Graphic::GuestFlight)&&same(row,endpoint))
                    row.nodeFlags|=endpoint->nodeFlags&Graphic::HostFlight;
            }
            if(!same(row,prior))continue;
            if(row.kind==0&&row.model==680&&prior->model==row.model){
                // Sample native ground-shell rotation and material on the
                // same presentation tick, including one-tick contact flashes.
                for(int axis=0;axis<3;++axis)
                    std::copy_n(prior->matrix.begin()+axis*4,3,row.matrix.begin()+axis*4);
                row.palette=prior->palette;
                row.chromeFaces=prior->chromeFaces;
                row.flags=uint8_t((row.flags&~4u)|(prior->flags&4u));
                row.knownMaterial=uint8_t((row.knownMaterial&~17u)|(prior->knownMaterial&17u));
            }
            if(local){

                // Keep the local crane and any cargo, including a just-released part,
                // on the newest confirmed pose through pickup and drop transitions.
                if(!same(row,endpoint)||
                   ((row.knownMaterial|endpoint->knownMaterial|prior->knownMaterial)&Graphic::GuestFlight))continue;
                const auto& recent=(*localHistory)[row.slot];
                const bool sameCargo=recent.generation==row.generation&&recent.ownerSlot==row.ownerSlot&&
                    recent.ownerGeneration==row.ownerGeneration;
                const double sinceHeld=int32_t(before.simulationTick-recent.tick)+
                    uint32_t(after.simulationTick-before.simulationTick)*alpha;
                const double buffered=sameCargo?std::clamp((sinceHeld-1.0)/2.0,0.0,1.0):1.0;
                if(buffered==0)continue;
                const auto latest=row.matrix;
                for(int at:{3,7,11})row.matrix[at]=endpoint->matrix[at];
                if(!((prior->nodeFlags^endpoint->nodeFlags)&Graphic::HostFlight))
                    blend(row.matrix,prior->matrix,3,4);
                // Easing onto the buffered scene avoids rewinding a just-dropped
                // part, including a pickup and drop entirely ahead of the sample.
                if(buffered<1)blendAt(row.matrix,latest,3,4,buffered);
                continue;
            }
            blend(row.matrix,prior->matrix,3,4);
        }
        return sample;
    }


    LocalHistory localHistory_{};
    uint64_t epoch_ = 0;
    uint8_t level_ = 0;
    std::optional<CoopWorldFrame> frame_;
    // Four ticks of reserve need more than the last interpolation pair.
    struct TimedFrame { CoopWorldFrame frame; uint64_t at=0; };
    std::deque<TimedFrame> history_;
    uint64_t frameAt_=0;
    uint64_t movementArrival_=0,delayAt_=0,delayFrom_=PlaybackDelayNs,delayGoal_=PlaybackDelayNs;
    unsigned stableFrames_=0;
};
