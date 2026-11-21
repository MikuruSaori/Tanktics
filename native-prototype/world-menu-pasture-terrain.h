// Members of the ambient menu scene. Original terrain fragments/edge rules and
// scenery sprites; only this authored menu's material placement is changed.
std::vector<uint32_t> dressedTerrain;
std::vector<uint8_t> pastureKind;
Scenery pastureScenery;
struct Plant {double x,z,radius;int sprite;};
std::vector<Plant> plants;
int sandCells=0,rockCells=0;
bool clearPlant(double x,double z)const{for(const auto& p:plants)if(std::hypot(x-p.x,z-p.z)<p.radius+.7)return false;return true;}
void dressTerrain(){
 const int n=ground.dimension;pastureKind.assign(size_t(n)*n,1);sandCells=rockCells=0;
 const auto& source=sharedNativeTerrainStartup().levels[25];const auto& limits=sharedNativeTerrainThresholds().levels[25];NativeTerrainMaterials materials(true);
 if(source.rows!=n||source.columns!=n||!materials.initializeBase(limits,[&](int x,int z,uint8_t& value){value=source.packed[x*n+z];return true;}))throw std::runtime_error("Unresolved original pasture material grid");
 int rockX=-1,rockZ=-1;double best=-1e9;const int side=(width-640)/2;
 for(int x=2;x<n-2;x++)for(int z=2;z<n-2;z++){
  const int cell=ground.cell(x+.5,z+.5);if(ground.material(x+.5,z+.5)!=1||ground.cells[cell].water){pastureKind[cell]=3;continue;}
  bool shore=false;for(int dx=-2;dx<=2;dx++)for(int dz=-2;dz<=2;dz++)if(dx*dx+dz*dz<=5){const auto& water=ground.cells[ground.cell(x+dx+.5,z+dz+.5)];if(water.water){const auto at=project({x+dx+.5,water.water/65536.0,z+dz+.5});if(at[0]>=0&&at[0]<width&&at[1]>=70&&at[1]<470&&(at[0]<side||at[0]>=width-side))shore=true;}}
  if(shore){pastureKind[cell]=0;++sandCells;auto& m=materials.cells[x*128+z];m.material.fill(0);m.edge.fill(0x22);continue;}
  const double h=ground.height(x+.5,z+.5)/65536.0;const auto at=project({x+.5,h,z+.5});if(at[0]<85||at[0]>width-85||at[1]<100||at[1]>390||(at[0]>side-20&&at[0]<width-side+20))continue;
  double slope=0;for(int dx=-1;dx<=1;dx++)for(int dz=-1;dz<=1;dz++)slope=std::max(slope,h-ground.height(x+dx+.5,z+dz+.5)/65536.0);
  const double score=h*100+slope*35-std::abs(at[1]-260)*.03;if(score>best){best=score;rockX=x;rockZ=z;}
 }
 if(rockX<0)throw std::runtime_error("No visible raised pasture for original rock texture");
 for(int x=2;x<n-2;x++)for(int z=2;z<n-2;z++){const int cell=ground.cell(x+.5,z+.5);const double dx=(x-rockX)/2.8,dz=(z-rockZ)/2.1;if(pastureKind[cell]==1&&dx*dx+dz*dz<1){pastureKind[cell]=2;++rockCells;auto& m=materials.cells[x*128+z];m.material.fill(8);m.edge.fill(0x22);}}
 uint32_t seed=0;NativeRandomCounter counter(true);if(!NativeTerrainTransitions::apply(materials,limits,seed,counter))throw std::runtime_error("Unresolved original pasture material transitions");
 dressedTerrain.resize(size_t(width)*480);for(int y=0;y<480;y++)std::copy_n(world.rgb.begin()+size_t(int(camera.y)+y)*world.w+int(camera.x),width,dressedTerrain.begin()+size_t(y)*width);
 const auto& art=sharedNativeTerrainPixels();const int era=sharedNativeModelBankStartup().era[25];
 for(int sum=0;sum<n+n-2;sum++)for(int x=0;x<n-1;x++){const int z=sum-x;if(z<0||z>=n-1)continue;const int raw=source.packed[x*n+z]&63,h=(raw&32)?raw-64:raw;const int px=(x-z-1)*24+(n-1)*24+48-int(camera.x),py=sum*12+(31-h)*6+48-int(camera.y);if(px < -48||px>=width||py < -36||py>=480)continue;const auto& m=materials.cells[x*128+z];const int shape=ground.cells[ground.cell(x+.5,z+.5)].shape;
  for(int q=0;q<4;q++){const auto tile=NativeTerrainTileSelection::select(m.material[q],uint8_t((m.edge[q/2]>>((q%2)*4))&15),true);if(tile.tile<0)throw std::runtime_error("Missing original pasture terrain tile");const auto quadrant=art.shapes[shape][q];const auto fragment=art.fragments[quadrant.fragment];const auto& pixels=art.tiles[era*13+tile.tile];for(unsigned i=0;i<fragment.count;i++){const int point=art.points[fragment.start+i],sx=px+point%736,sy=py+quadrant.dy+point/736;if(sx>=0&&sx<width&&sy>=0&&sy<480)dressedTerrain[size_t(sy)*width+sx]=world.palette[pixels[tile.offset+fragment.source+i]];}}
 }
}
void plantPasture(){
 pastureScenery=loadScenery(world,"training2");pastureScenery.instances.clear();plants.clear();const int side=(width-640)/2;
 for(int i=0;i<8;i++)for(int attempt=0;attempt<3000;attempt++){
  const double x=2+flockUnit()*(ground.dimension-4),z=2+flockUnit()*(ground.dimension-4);const int cell=ground.cell(x,z);if(pastureKind[cell]!=1||ground.material(x,z)!=1||ground.cells[cell].water)continue;const auto at=project({x,ground.height(x,z)/65536.0,z});if(at[0]<28||at[0]>width-28||at[1]<75||at[1]>450||(at[0]>side-28&&at[0]<width-side+28)||(at[1]>105&&at[1]<235))continue;
  bool close=false;for(const auto& other:plants){const auto p=project({other.x,ground.height(other.x,other.z)/65536.0,other.z});if(std::hypot(double(at[0]-p[0]),double(at[1]-p[1]))<78)close=true;}if(close)continue;
  const int sprite=i<3?(i&1?9:0):1+int(flockRoll()%5);plants.push_back({x,z,i<3?1.2:.5,sprite});break;
 }
 std::sort(plants.begin(),plants.end(),[](const auto& a,const auto& b){return a.x+a.z<b.x+b.z;});
}
void renderPlant(const Plant& p){const auto& image=pastureScenery.sprites.at(p.sprite);const auto at=project({p.x,ground.height(p.x,p.z)/65536.0,p.z});Scenery scene;scene.sprites.push_back(image);scene.instances.push_back({at[0]-image.width/2,at[1]-image.height,0});sceneryFrame(scene,world.palette,0,0,pixels.data(),width*4);}
