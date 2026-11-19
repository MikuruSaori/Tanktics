#pragma once
//Prepared order is ON, OFF0, OFF1; native image identities differ by style.
int nativeSwitchStyle(int model){return model==70?0:model==223?1:model==347?2:model==485?3:model==895?4:-1;}
int nativeSwitchImageFrame(int style,int image){const int first=style==0?606:style==1?609:style==2?612:style==3?615:style==4?618:-1;if(first<0)return -1;if(image==first+2)return 0;return image>=first&&image<first+2?1+image-first:-1;}
struct SwitchArtwork {int offTicks=3;Scenery art;};
SwitchArtwork decodeSwitchArtwork(const std::vector<uint8_t>& bytes,bool socket=false,int style=0){
 if((style<0||style>3)||(socket&&style)||bytes.size()<20||std::memcmp(bytes.data(),"TNSW",4)||le32(bytes.data()+4)!=1||le32(bytes.data()+8)!=3||le32(bytes.data()+12)!=2||le32(bytes.data()+16)!=bytes.size()-20)throw std::runtime_error("Invalid shared original switch art");SwitchArtwork out;out.art=decodeScenery(std::vector<uint8_t>(bytes.begin()+20,bytes.end()),8192,8192);if(out.art.sprites.size()!=3||!out.art.instances.empty())throw std::runtime_error("Mixed original switch frames");for(const auto& sprite:out.art.sprites)if(sprite.width!=(socket?66:style?62:63)||sprite.height!=(socket?37:style==1?32:33))throw std::runtime_error("Mixed original switch sprite size");return out;
}
struct SourceSwitchRuntime {int source=-1,spriteBase=-1,offTicks=3;FloorSwitch state{};bool pending=false;SceneryInstance pose{};NativeSpriteImageView nativeImage;int feedbackSprite=-1,feedbackImage=-1,feedbackMode=-1,feedbackShade=-1;};
