#pragma once
// Original weapon20 catalog. Runtime readiness remains in SourceWeaponRecipe.
struct Weapon20Artwork {
 PartMeshes meshes;ModelEffectProgram firing;std::vector<int> firingMeshes;
 std::array<int,6> bounds{};std::array<SpriteEffectProgram,2> programs;
 Scenery art;std::array<std::vector<uint8_t>,8> shade;
};
Weapon20Artwork decodeWeapon20(const std::vector<uint8_t>& bytes){
 constexpr size_t metadata=1028;const uint32_t expected[]={2,20,15,195,0x1010,60,30,5,2,19};
 if(bytes.size()<metadata+20||bytes.size()>2*1024*1024||std::memcmp(bytes.data(),"TN20",4))throw std::runtime_error("Invalid original weapon20 catalog");
 for(int i=0;i<10;i++)if(le32(bytes.data()+4+i*4)!=expected[i])throw std::runtime_error("Mixed original weapon20 identity");
 const size_t meshSize=le32(bytes.data()+44),artSize=le32(bytes.data()+48);if(le32(bytes.data()+52)!=7*8192||le32(bytes.data()+56)!=metadata||le32(bytes.data()+60)!=173||meshSize>bytes.size()-metadata||artSize>bytes.size()-metadata-meshSize||metadata+meshSize+artSize+7*8192!=bytes.size())throw std::runtime_error("Invalid weapon20 catalog spans");
 Weapon20Artwork out;out.meshes=decodePartMeshes({bytes.begin()+metadata,bytes.begin()+metadata+meshSize},5);const int models[]={195,159,160,161,162};for(int i=0;i<5;i++)if(out.meshes.parts[i].model!=models[i])throw std::runtime_error("Mixed weapon20 model bank");
 size_t at=64;for(auto& b:out.bounds){b=int32_t(le32(bytes.data()+at));at+=4;}if(out.bounds!=std::array<int,6>{-6656,6656,-3840,7936,-20480,20480})throw std::runtime_error("Mixed type15 constructor bounds");
 out.firing.selector=0x1010;out.firing.flags=60;for(int i=0;i<30;i++,at+=12){const auto p=bytes.data()+at;if(le32(p)!=uint32_t(159+i%4)||le32(p+4)!=1||le32(p+8)!=uint32_t(1+i%4))throw std::runtime_error("Mixed weapon20 firing sequence");out.firing.frames.push_back({159+i%4,1});out.firingMeshes.push_back(1+i%4);}
 for(int i=0;i<2;i++,at+=24){const uint32_t words[]={uint32_t(i?54:37),uint32_t(i?386:225),uint32_t(i?11:8),1,1,uint32_t(i?8:0)};for(int k=0;k<6;k++)if(le32(bytes.data()+at+k*4)!=words[k])throw std::runtime_error("Mixed weapon20 sprite sequence");out.programs[i]={int(words[0]),int(words[1]),int(words[2]),1,int(words[5]),false};}
 out.art=decodeScenery({bytes.begin()+metadata+meshSize,bytes.begin()+metadata+meshSize+artSize},1,1);if(out.art.sprites.size()!=20||!out.art.instances.empty())throw std::runtime_error("Invalid weapon20 sprite count");
 for(int i=0;i<19;i++,at+=28){const int frame=i<8?i:i-8;const uint32_t words[]={uint32_t(i<8?225+frame:386+frame),uint32_t(i<8?'H':'O'),uint32_t(i<8?14:9),uint32_t(i<8?frame*16:16+(frame%3)*6),uint32_t(i<8?32:230+(frame/3)*6),uint32_t(i<8?16:5),uint32_t(i<8?16:5)};for(int k=0;k<7;k++)if(le32(bytes.data()+at+k*4)!=words[k])throw std::runtime_error("Mixed weapon20 atlas frame");if(out.art.sprites[i].width!=int(words[5])||out.art.sprites[i].height!=int(words[6]))throw std::runtime_error("Mixed weapon20 image size");}
 if(at!=metadata||out.art.sprites[19].width!=16||out.art.sprites[19].height!=16)throw std::runtime_error("Invalid original aura fallback");for(auto& image:out.art.sprites)if(image.coverage.empty()){image.coverage.resize(image.pixels.size());for(size_t i=0;i<image.pixels.size();i++)image.coverage[i]=image.pixels[i]!=0;}
 at=metadata+meshSize+artSize;for(int bank=0;bank<7;bank++){out.shade[bank].assign(bytes.begin()+at,bytes.begin()+at+8192);at+=8192;}out.shade[7].assign(8192,0);return out;
}
std::vector<uint8_t> weapon20Bytes(){std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/shared-source-combat-weapon20.bin",std::ios::binary);if(!f)throw std::runtime_error("Missing original weapon20 catalog; run prepare-source-combat.cjs --weapon20");return std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{});}
const Weapon20Artwork& sharedWeapon20Artwork(){static const auto art=decodeWeapon20(weapon20Bytes());return art;}
