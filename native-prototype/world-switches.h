#pragma once
//Prepared order is ON, OFF0, OFF1; native image identities differ by style.
int nativeSwitchImageFrame(int style,int image){const int first=style==0?606:style==4?618:-1;if(first<0)return -1;if(image==first+2)return 0;return image>=first&&image<first+2?1+image-first:-1;}
struct SwitchArtwork {int offTicks=3;Scenery art;};
SwitchArtwork decodeSwitchArtwork(const std::vector<uint8_t>& bytes,bool socket=false){
 if(bytes.size()<20||std::memcmp(bytes.data(),"TNSW",4)||le32(bytes.data()+4)!=1||le32(bytes.data()+8)!=3||le32(bytes.data()+12)!=2||le32(bytes.data()+16)!=bytes.size()-20)throw std::runtime_error("Invalid shared original switch art");SwitchArtwork out;out.art=decodeScenery(std::vector<uint8_t>(bytes.begin()+20,bytes.end()),8192,8192);if(out.art.sprites.size()!=3||!out.art.instances.empty())throw std::runtime_error("Mixed original switch frames");for(const auto& sprite:out.art.sprites)if(sprite.width!=(socket?66:63)||sprite.height!=(socket?37:33))throw std::runtime_error("Mixed original switch sprite size");return out;
}
struct SourceSwitchRuntime {int source=-1,spriteBase=-1,offTicks=3;FloorSwitch state{};bool pending=false;SceneryInstance pose{};NativeSpriteImageView nativeImage;WorldActorLedger::Handle nativeActor;bool nativePrivateKnown=false;uint8_t nativeExtraFlags=0,nativeStyle=0;
 //One authoritative private byte2: ON/pulse reuse their existing real fields.
 uint8_t nativeFlags()const{return uint8_t((nativeExtraFlags&0xfcu)|unsigned(state.on)|(unsigned(pending)<<1));}
 void nativeFlags(uint8_t value){nativeExtraFlags=uint8_t(value&0xfcu);state.on=(value&1u)!=0;pending=(value&2u)!=0;}
};
