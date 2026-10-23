#pragma once
struct SwitchArtwork {int offTicks=3;Scenery art;};
SwitchArtwork decodeSwitchArtwork(const std::vector<uint8_t>& bytes,bool socket=false){
 if(bytes.size()<20||std::memcmp(bytes.data(),"TNSW",4)||le32(bytes.data()+4)!=1||le32(bytes.data()+8)!=3||le32(bytes.data()+12)!=2||le32(bytes.data()+16)!=bytes.size()-20)throw std::runtime_error("Invalid shared original switch art");SwitchArtwork out;out.art=decodeScenery(std::vector<uint8_t>(bytes.begin()+20,bytes.end()),8192,8192);if(out.art.sprites.size()!=3||!out.art.instances.empty())throw std::runtime_error("Mixed original switch frames");for(const auto& sprite:out.art.sprites)if(sprite.width!=(socket?66:63)||sprite.height!=(socket?37:33))throw std::runtime_error("Mixed original switch sprite size");return out;
}
struct SourceSwitchRuntime {int source=-1,spriteBase=-1,offTicks=3;FloorSwitch state{};bool pending=false;SceneryInstance pose{};};
