// Members of the ambient menu scene. Original terrain fragments/edge rules and
// scenery sprites; only this authored menu's material placement is changed.
std::vector<uint32_t> dressedTerrain;
std::vector<uint8_t> pastureKind;
const std::vector<ContactCell> originalPastureGround=ground.cells;
std::vector<uint8_t> reliefProtected;
int valleyCells=0,riseCells=0;
void shapePastureRelief(NativeTerrainStartupCatalog::Entry& terrain){
 const int n=ground.dimension;ground.cells=originalPastureGround;reliefProtected.assign(size_t(n)*n,0);valleyCells=riseCells=0;
 // Protect the pond, shoreline and all slope vertices that could affect them.
 for(int x=0;x<n;x++)for(int z=0;z<n;z++)if(originalPastureGround[x*n+z].water)for(int dx=-5;dx<=5;dx++)for(int dz=-5;dz<=5;dz++)if(x+dx>=0&&z+dz>=0&&x+dx<n&&z+dz<n)reliefProtected[(x+dx)*n+z+dz]=1;
 std::vector<int> before(size_t(n)*n),heights(size_t(n)*n);
 for(int x=0;x<n;x++)for(int z=0;z<n;z++){const int q=x*n+z,raw=terrain.packed[q]&63;before[q]=heights[q]=raw&32?raw-64:raw;}
 const double side=(width-640)/2.0;
 for(int x=2;x<n-2;x++)for(int z=2;z<n-2;z++){
  const int q=x*n+z;if(reliefProtected[q]||before[q]<0)continue;
  const auto at=project({x+.5,ground.height(x+.5,z+.5)/65536.0,z+.5});const double sx=at[0],sy=at[1];
  // A continuous curved channel enters above the crop and leaves to the left.
  // Both endpoints and their falloff lie outside the visible field.
  double distanceSquared=1e12;
  for(int step=0;step<=64;step++){const double t=step/64.0,u=1-t,cx=u*u*side*.48+2*u*t*side*.90-t*t*96,cy=-96*u*u+2*u*t*160+190*t*t;distanceSquared=std::min(distanceSquared,(sx-cx)*(sx-cx)+(sy-cy)*(sy-cy));}
  double delta=-2.2*std::exp(-distanceSquared/(42*42));
  const double dx=(sx-(width-side*.55))/85.0,dy=(sy-315)/70.0;delta+=1.35*std::exp(-dx*dx-dy*dy);
  heights[q]=std::clamp(before[q]+int(std::lround(delta)),0,31);
 }
 // Stay within the original gentle slope vocabulary; soften authored offsets
 // toward the source height if an existing incline would make an abrupt step.
 for(int pass=0;pass<n*2;pass++){bool changed=false;for(int x=2;x<n-2;x++)for(int z=2;z<n-2;z++){
  const int q=x*n+z;if(heights[q]==before[q])continue;
  const int neighbors[]{q-n,q+n,q-1,q+1};bool steep=false;for(int neighbor:neighbors)steep|=std::abs(heights[q]-heights[neighbor])>1;
  if(steep){heights[q]+=heights[q]<before[q]?1:-1;changed=true;}
 }if(!changed)break;}
 NativeTerrainShapes shapes(true);for(int x=0;x<n;x++)for(int z=0;z<n;z++)shapes.cells[x*128+z].value=uint8_t(originalPastureGround[x*n+z].shape);
 for(size_t q=0;q<heights.size();q++){terrain.packed[q]=uint8_t((terrain.packed[q]&192)|(heights[q]&63));valleyCells+=heights[q]<before[q];riseCells+=heights[q]>before[q];}
 if(!shapes.apply(n,n,[&](int x,int z,uint8_t& out){out=terrain.packed[x*n+z];return true;}))throw std::runtime_error("Unresolved original menu relief shapes");
 for(int x=0;x<n-1;x++)for(int z=0;z<n-1;z++){const int q=x*n+z;if(reliefProtected[q])continue;const bool touched=heights[q]!=before[q]||heights[q+n]!=before[q+n]||heights[q+1]!=before[q+1]||heights[q+n+1]!=before[q+n+1];if(touched){ground.cells[q].base=heights[q];ground.cells[q].shape=shapes.cells[x*128+z].value&63;}}
}
Scenery pastureScenery;
struct Plant {double x,z,radius;int sprite;};
std::vector<Plant> plants;
int sandCells=0,rockCells=0;
std::string layoutFile=std::string(SDL_GetBasePath())+"world-assets/menu-pasture-layout.txt";
struct PlacedPlant {char side;double fraction,y;int sprite;};
std::vector<PlacedPlant> placedPlants;
double rockFraction=0,rockY=0,rockRadiusX=0,rockRadiusZ=0;int incidentalPlants=0;
void loadPastureLayout(){
 std::ifstream in(layoutFile);std::string magic,tag;int version=0;
 if(!(in>>magic>>version)||magic!="TANKTICS_PASTURE_LAYOUT"||version!=3)throw std::runtime_error("Invalid pasture layout header");
 if(!(in>>tag>>rockFraction>>rockY>>rockRadiusX>>rockRadiusZ)||tag!="ROCK"||rockFraction<.2||rockFraction>.8||rockY<35||rockY>400||rockRadiusX<1||rockRadiusX>8||rockRadiusZ<1||rockRadiusZ>8)throw std::runtime_error("Invalid pasture rock placement");
 placedPlants.clear();while(in>>tag&&tag!="EXTRAS"){PlacedPlant p{};if(placedPlants.size()>=24||tag.size()!=1||(tag[0]!='L'&&tag[0]!='R'))throw std::runtime_error("Invalid pasture scenery record");p.side=tag[0];if(!(in>>p.fraction>>p.y>>p.sprite)||p.fraction<.1||p.fraction>.9||p.y<60||p.y>450||!(p.sprite==0||p.sprite==9||(p.sprite>=1&&p.sprite<=6)))throw std::runtime_error("Invalid pasture vegetation placement");placedPlants.push_back(p);}
 if(tag!="EXTRAS"||!(in>>incidentalPlants)||incidentalPlants<0||incidentalPlants>2||(in>>tag))throw std::runtime_error("Invalid incidental pasture vegetation");
}
bool clearPlant(double x,double z)const{for(const auto& p:plants)if(std::hypot(x-p.x,z-p.z)<p.radius+.7)return false;return true;}
void dressTerrain(){
 const int n=ground.dimension;pastureKind.assign(size_t(n)*n,1);sandCells=rockCells=0;
 const auto& original=sharedNativeTerrainStartup().levels[25];auto source=original;shapePastureRelief(source);const auto& limits=sharedNativeTerrainThresholds().levels[25];NativeTerrainMaterials materials(true);
 if(source.rows!=n||source.columns!=n||!materials.initializeBase(limits,[&](int x,int z,uint8_t& value){value=original.packed[x*n+z];return true;}))throw std::runtime_error("Unresolved original pasture material grid");
 int rockX=-1,rockZ=-1;double best=-1e9;const int side=(width-640)/2;
 for(int x=2;x<n-2;x++)for(int z=2;z<n-2;z++){
  const int cell=ground.cell(x+.5,z+.5);if(ground.cells[cell].water){pastureKind[cell]=3;const auto at=project({x+.5,ground.cells[cell].water/65536.0,z+.5});if(at[0]>=-80&&at[0]<width+80&&at[1]>=20&&at[1]<540&&(at[0]<side+40||at[0]>=width-side-40)){auto& m=materials.cells[x*128+z];m.material.fill(0);m.edge.fill(0x22);}continue;}if(ground.material(x+.5,z+.5)!=1){pastureKind[cell]=3;continue;}
  bool shore=false;for(int dx=-2;dx<=2;dx++)for(int dz=-2;dz<=2;dz++)if(dx*dx+dz*dz<=5){const auto& water=ground.cells[ground.cell(x+dx+.5,z+dz+.5)];if(water.water){const auto at=project({x+dx+.5,water.water/65536.0,z+dz+.5});if(at[0]>=0&&at[0]<width&&at[1]>=70&&at[1]<470&&(at[0]<side||at[0]>=width-side))shore=true;}}
  if(shore){pastureKind[cell]=0;++sandCells;auto& m=materials.cells[x*128+z];m.material.fill(0);m.edge.fill(0x22);continue;}
  const double h=ground.height(x+.5,z+.5)/65536.0;const auto at=project({x+.5,h,z+.5});if(at[0]<width-side+30||at[0]>width||at[1]<35||at[1]>130)continue;
  const double score=-std::hypot(at[0]-(width-side*rockFraction),(at[1]-rockY)*1.1);if(score>best){best=score;rockX=x;rockZ=z;}
 }
 if(rockX<0)throw std::runtime_error("No visible raised pasture for original rock texture");
 for(int x=2;x<n-2;x++)for(int z=2;z<n-2;z++){const int cell=ground.cell(x+.5,z+.5);const double dx=(x-rockX)/rockRadiusX,dz=(z-rockZ)/rockRadiusZ;if(pastureKind[cell]==1&&dx*dx+dz*dz<1){pastureKind[cell]=2;++rockCells;auto& m=materials.cells[x*128+z];m.material.fill(8);m.edge.fill(0x22);}}
 uint32_t seed=0;NativeRandomCounter counter(true);if(!NativeTerrainTransitions::apply(materials,limits,seed,counter))throw std::runtime_error("Unresolved original pasture material transitions");
 dressedTerrain.resize(size_t(width)*480);for(int y=0;y<480;y++)std::copy_n(world.rgb.begin()+size_t(int(camera.y)+y)*world.w+int(camera.x),width,dressedTerrain.begin()+size_t(y)*width);
 const auto& art=sharedNativeTerrainPixels();const int era=sharedNativeModelBankStartup().era[25];
 for(int sum=0;sum<n+n-2;sum++)for(int x=0;x<n-1;x++){const int z=sum-x;if(z<0||z>=n-1)continue;const int raw=source.packed[x*n+z]&63,h=(raw&32)?raw-64:raw;const int px=(x-z-1)*24+(n-1)*24+48-int(camera.x),py=sum*12+(31-h)*6+48-int(camera.y);if(px < -48||px>=width||py < -36||py>=480)continue;const auto& m=materials.cells[x*128+z];const int shape=ground.cells[ground.cell(x+.5,z+.5)].shape;
  for(int q=0;q<4;q++){const auto tile=NativeTerrainTileSelection::select(m.material[q],uint8_t((m.edge[q/2]>>((q%2)*4))&15),true);if(tile.tile<0)throw std::runtime_error("Missing original pasture terrain tile");const auto quadrant=art.shapes[shape][q];const auto fragment=art.fragments[quadrant.fragment];const auto& pixels=art.tiles[era*13+tile.tile];for(unsigned i=0;i<fragment.count;i++){const int point=art.points[fragment.start+i],sx=px+point%736,sy=py+quadrant.dy+point/736;if(sx>=0&&sx<width&&sy>=0&&sy<480)dressedTerrain[size_t(sy)*width+sx]=world.palette[pixels[tile.offset+fragment.source+i]];}}
 }
}
// Project only the requested decoration positions back onto the unchanged
// native terrain. Placement is authored against the user's annotated menu.
bool pasturePoint(double sx,double sy,double& x,double& z,bool stone=false)const{
 const double difference=(sx+camera.x-(ground.dimension-1)*24-48)/24.0;double sum=(sy+camera.y-234)/12.0;
 for(int i=0;i<6;i++){x=(sum+difference)/2;z=(sum-difference)/2;if(x<2||z<2||x>=ground.dimension-2||z>=ground.dimension-2)return false;sum=(sy+camera.y-234+ground.height(x,z)/65536.0*(6*7.9289566e-05*65536))/12.0;}
 return pastureKind[ground.cell(x,z)]==(stone?2:1)&&!ground.cells[ground.cell(x,z)].water&&ground.material(x,z)==1;
}
void plantPasture(){
 pastureScenery=loadScenery(world,"training2");pastureScenery.instances.clear();plants.clear();const int side=(width-640)/2;
 auto addAt=[&](double sx,double sy,int sprite){double x=0,z=0;if(!pasturePoint(sx,sy,x,z,sprite==6))return false;plants.push_back({x,z,sprite==0||sprite==9?1.2:sprite==6?.7:.5,sprite});return true;};
 for(const auto& p:placedPlants)if(!addAt(p.side=='L'?side*p.fraction:width-side*p.fraction,p.y,p.sprite))throw std::runtime_error("Configured pasture scenery lost its terrain material");
 // Only two incidental accents, outside the three explicitly arranged areas.
 for(int i=0;i<incidentalPlants;i++)for(int attempt=0;attempt<3000;attempt++){
  const double sx=(flockUnit()<.5?side*.5:width-side*.5)+(flockUnit()-.5)*std::max(0,side-80),sy=245+flockUnit()*100;double x=0,z=0;if(!pasturePoint(sx,sy,x,z))continue;
  bool close=false;for(const auto& other:plants){const auto at=project({other.x,ground.height(other.x,other.z)/65536.0,other.z});if(std::hypot(sx-at[0],sy-at[1])<95)close=true;}if(close)continue;
  const int sprite=i?9:5;plants.push_back({x,z,i?1.2:.5,sprite});break;
 }
 std::sort(plants.begin(),plants.end(),[](const auto& a,const auto& b){return a.x+a.z<b.x+b.z;});
}
void renderPlant(const Plant& p){const auto& image=pastureScenery.sprites.at(p.sprite);const auto at=project({p.x,ground.height(p.x,p.z)/65536.0,p.z});Scenery scene;scene.sprites.push_back(image);scene.instances.push_back({at[0]-image.width/2,at[1]-image.height,0});sceneryFrame(scene,world.palette,0,0,pixels.data(),width*4);}
