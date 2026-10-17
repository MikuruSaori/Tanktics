#pragma once
// Original part statistics and steering; bounded navigation/contact adapter.
struct DriveTrack {uint32_t flags;int speed;std::array<int,5> surfaces;};
struct DriveData {std::array<DriveTrack,25> tracks;std::array<uint8_t,14> engines;std::array<uint8_t,80> weapons;};
DriveData decodeDrive(const std::vector<uint8_t>& b){
 if(b.size()!=1114||std::memcmp(b.data(),"TNDV",4)||le32(b.data()+4)!=1||le32(b.data()+8)!=25||le32(b.data()+12)!=14||le32(b.data()+16)!=80)throw std::runtime_error("Invalid driving cache");
 DriveData d{};for(int i=0;i<25;i++){auto p=b.data()+20+i*40;auto& t=d.tracks[i];t.flags=le32(p);t.speed=int32_t(le32(p+4));if(t.flags>3||t.speed<=0||t.speed>65536)throw std::runtime_error("Invalid track speed");for(int j=0;j<5;j++){t.surfaces[j]=int32_t(le32(p+8+j*4));if(t.surfaces[j]<0||t.surfaces[j]>2*65536)throw std::runtime_error("Invalid track surface speed");}}
 std::copy_n(b.data()+1020,14,d.engines.begin());std::copy_n(b.data()+1034,80,d.weapons.begin());return d;
}
DriveData loadDrive(){std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/training1-drive.bin",std::ios::binary);if(!f)throw std::runtime_error("Missing driving cache; run build-world.ps1");return decodeDrive(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{}));}
struct DriveStats {int tracks=-1,radar=-1,power=0,load=0,weapons=0;double engineWeight=0;bool active=false;};
struct DriveOrder {std::vector<std::array<double,2>> route;size_t next=0;double x=0,z=0,speed=0;int blocked=0;std::vector<int> members;};
struct TankDrive {
 std::function<void(int,int)> response;ContactPhysics& physics;Crane& crane;Components& c;DriveData data;std::array<DriveOrder,7> orders{};int selected=-1;bool enabled=false;std::string status="Assemble tracks, engine and radar to activate a tank";
 TankDrive(ContactPhysics& p,Crane& k,DriveData d):physics(p),crane(k),c(p.c),data(std::move(d)){}
 DriveStats stats(int group)const{
  DriveStats s;if(group<0||group>=int(c.stacks.size())||c.stacks[group].empty())return s;
  for(int id:c.stacks[group]){const auto& p=c.pieces[id];if(!p.active||id==crane.held)return s;if(p.kind==0&&id==c.stacks[group].front())s.tracks=id;if(p.kind==3)s.radar=id;
   if(p.kind==1){s.power+=data.engines.at(p.variant);const std::array<int,3> weights{{0xe000,0x183fa,0x1c000}};s.engineWeight+=(p.variant<12?weights[p.variant%3]:0x15ba5)/65536.0;}
   if(p.kind==2){s.load+=data.weapons.at(p.variant);s.weapons++;}}
  s.active=s.tracks>=0&&s.radar>=0&&c.pieces[s.radar].variant==0&&s.power>0&&s.power>=s.load;return s;
 }
 void reset(){orders={};selected=-1;physics.driven={};physics.driveVelocity={};status="Assemble tracks, engine and radar to activate a tank";}
 bool controls()const{return !crane.tutorial||crane.training.control;}
 bool select(int id){if(!enabled||!controls()||id<0||id>=int(c.pieces.size())||!c.pieces[id].active)return false;int g=c.pieces[id].group;if(!stats(g).active){status="This assembly needs tracks, engine power and radar";return false;}const bool changed=selected!=g;selected=g;if(changed&&response)response(g,0);status="Tank selected - left-click terrain to move";return true;}
 double maxSpeed(int group,double x,double z)const{
  const auto s=stats(group);if(!s.active)return 0;const auto& t=data.tracks.at(c.pieces[s.tracks].variant);int material=physics.world.material(x,z);if(material<0||material>=5)return 0;
  // 4b23c0 at full throttle; 4b2570/25d0 count weapon and engine load.
  return ContactPhysics::quant(t.speed/65536.0*(t.surfaces[material]/65536.0)*std::sqrt(2.0*s.power/(s.engineWeight+s.weapons+2)));
 }
 bool freeAt(int group,double x,double z)const{
  if(x<1||z<1||x>=c.dimension-2||z>=c.dimension-2||maxSpeed(group,x,z)<=0)return false;
  const auto& cell=physics.world.cells.at(physics.world.cell(x,z));const double h=physics.world.height(x,z)/65536.0;
  // Water driving/drowning is outside this first land-driving slice.
  if(cell.type!=7&&cell.water&&cell.water/65536.0>h+.125)return false;
  int root=c.stacks[group].front();const auto origin=physics.position(root);ContactVector delta{x-origin.x,h-physics.world.parts[root].bounds[2]/65536.0-origin.y,z-origin.z};
  if(physics.treeContact(group,delta))return false;
  for(const auto* obstacle:physics.collisionObstacles(group))for(int id:c.stacks[group])if(contactOverlap(physics.box(id,delta),physics.box(*obstacle)))return false;
  for(size_t other=0;other<c.stacks.size();other++){if(int(other)==group)continue;for(int a:c.stacks[group])for(int b:c.stacks[other])if(c.pieces[b].active&&!physics.protectedParts[b]&&b!=crane.held&&contactOverlap(physics.box(a,delta),physics.box(b)))return false;}
  return true;
 }
 bool segment(int group,double ax,double az,double bx,double bz)const{int n=std::max(1,int(std::ceil(std::hypot(bx-ax,bz-az)*4)));for(int i=1;i<=n;i++)if(!freeAt(group,ax+(bx-ax)*i/n,az+(bz-az)*i/n))return false;return true;}
 bool plan(int group,double x,double z){
  if(!std::isfinite(x)||!std::isfinite(z)||!freeAt(group,x,z))return false;const auto origin=physics.position(c.stacks[group].front());auto& o=orders[group];
  std::vector<std::array<double,2>> route;
  if(segment(group,origin.x,origin.z,x,z))route.push_back({x,z});
  else{
   const int n=c.dimension,count=n*n,sx=int(std::lround(origin.x)),sz=int(std::lround(origin.z)),tx=int(std::lround(x)),tz=int(std::lround(z));if(tx<1||tz<1||tx>=n-2||tz>=n-2)return false;
   const int start=sx*n+sz,goal=tx*n+tz;std::vector<double> cost(count,1e20);std::vector<int> parent(count,-1);std::vector<int8_t> clear(count,-1);
   auto open=[&](int xx,int zz){if(xx<1||zz<1||xx>=n-2||zz>=n-2)return false;int id=xx*n+zz;if(clear[id]<0)clear[id]=freeAt(group,xx,zz);return clear[id]!=0;};
   using Node=std::pair<double,int>;std::priority_queue<Node,std::vector<Node>,std::greater<Node>> queue;cost[start]=0;queue.push({0,start});
   while(!queue.empty()){auto entry=queue.top();queue.pop();int at=entry.second,ax=at/n,az=at%n;if(at==goal)break;if(entry.first>cost[at]+std::hypot(tx-ax,tz-az)+.0001)continue;
    for(int dx=-1;dx<=1;dx++)for(int dz=-1;dz<=1;dz++){if((!dx&&!dz)||!open(ax+dx,az+dz)||(dx&&dz&&(!open(ax+dx,az)||!open(ax,az+dz))))continue;int next=(ax+dx)*n+az+dz;double trial=cost[at]+std::hypot(dx,dz);if(trial>=cost[next])continue;if(!segment(group,ax,az,ax+dx,az+dz))continue;cost[next]=trial;parent[next]=at;queue.push({trial+std::hypot(tx-ax-dx,tz-az-dz),next});}}
   if(goal!=start&&parent[goal]<0)return false;for(int at=goal;at!=start;at=parent[at])route.push_back({double(at/n),double(at%n)});std::reverse(route.begin(),route.end());
   if(route.empty())route.push_back({double(sx),double(sz)});if(!segment(group,origin.x,origin.z,route.front()[0],route.front()[1])||!segment(group,tx,tz,x,z))return false;route.push_back({x,z});
   // Remove unnecessary intermediate cells while retaining swept clearance.
   std::vector<std::array<double,2>> smooth;double ax=origin.x,az=origin.z;for(size_t i=0;i<route.size();){size_t j=route.size()-1;while(j>i&&!segment(group,ax,az,route[j][0],route[j][1]))j--;smooth.push_back(route[j]);ax=route[j][0];az=route[j][1];i=j+1;}route=std::move(smooth);
  }
  o.route=std::move(route);o.next=0;o.x=x;o.z=z;o.blocked=0;o.members=c.stacks[group];return true;
 }
 bool destination(double x,double z){if(!enabled||!controls()||selected<0||!stats(selected).active)return false;if(!plan(selected,x,z)){status="Destination blocked or no land route - previous order retained";return false;}if(response)response(selected,3);status="Moving to destination";return true;}
 bool terrain(double px,double py,double& x,double& z)const{
  if(!std::isfinite(px)||!std::isfinite(py))return false;const double scale=6*7.9289566e-05*65536,difference=(px-((c.dimension-1)*24+48))/24;double best=1e20;
  // Intersect the screen ray with the retained terrain, checking reprojection.
  for(int sample=-1024;sample<=1024;sample++){double height=sample/32.0,sum=(py-234+height*scale)/12,xx=(sum+difference)/2,zz=(sum-difference)/2;if(xx<0||zz<0||xx>=c.dimension-1||zz>=c.dimension-1)continue;double sy=(xx+zz)*12+234-physics.world.height(xx,zz)/65536.0*scale,error=std::abs(sy-py);if(error<=best){best=error;x=xx;z=zz;}}
  return best<=1.0;
 }
 bool click(double px,double py){if(!enabled||!controls())return false;int id=crane.pick(px,py);if(id>=0){if(stats(c.pieces[id].group).active)return select(id);status="Loose parts are handled with right-click";return false;}double x=0,z=0;return terrain(px,py,x,z)&&destination(x,z);}
 void step(){
  const auto previously=physics.driven;physics.driven={};physics.driveVelocity={};if(!enabled)return;
  for(size_t g=0;g<c.stacks.size();g++){auto s=stats(int(g));auto& o=orders[g];if(!s.active){if(previously[g]&&!c.stacks[g].empty()){auto& v=physics.states[g].velocity;v.x=v.z=0;}o={};if(selected==int(g)){selected=-1;status="Tank inactive - reassemble before selecting";}continue;}
   if(!o.members.empty()&&o.members!=c.stacks[g])o={};if(o.members.empty()&&selected<0)status="Tank active - left-click to select";o.members=c.stacks[g];auto& radar=c.pieces[s.radar];radar.localYaw=(radar.localYaw+(s.power-s.load>=4?0x177:0x38))&4095;const auto pos=physics.position(s.tracks);auto& state=physics.states[g];
   if(pos.y+physics.world.parts[s.tracks].bounds[2]/65536.0>physics.world.height(pos.x,pos.z)/65536.0+.25){o.route.clear();o.speed=0;continue;}
   physics.driven[g]=true;state.grounded=true;state.moving=true;
   if(o.next>=o.route.size()){o.speed=0;continue;}
   if(!controls()){o.speed=0;continue;}
   auto point=o.route[o.next];double dx=point[0]-pos.x,dz=point[1]-pos.z,distance=std::hypot(dx,dz);
   if(distance<=.125){o.next++;if(o.next>=o.route.size()){o.speed=0;if(selected==int(g))status="Destination reached";continue;}point=o.route[o.next];dx=point[0]-pos.x;dz=point[1]-pos.z;distance=std::hypot(dx,dz);}
   auto& root=c.pieces[s.tracks];int yaw=(root.yaw+root.turn*256+root.spinYaw)&4095;int target=int(std::lround(std::atan2(dx,dz)*2048/3.14159265358979323846))&4095;int error=((target-yaw+6144)&4095)-2048;
   const int turn=std::clamp(error,-341,341);int nextYaw=(yaw+turn)&4095;const auto saved=root.spinYaw;for(int id:c.stacks[g])c.pieces[id].spinYaw=(nextYaw-c.pieces[id].yaw-c.pieces[id].turn*256)&4095;
   if(!freeAt(int(g),pos.x,pos.z)){for(int id:c.stacks[g])c.pieces[id].spinYaw=saved;o.speed=0;if(++o.blocked>=10)o.route.clear();if(selected==int(g))status="Tank turning blocked - choose another destination";continue;}
   // Turn in place for large errors. Acceleration derives from recovered force/mass cancellation.
   double speed=std::min(maxSpeed(int(g),pos.x,pos.z),distance);o.speed=std::min(speed,o.speed+.125);if(std::abs(error)>341)o.speed=0;
   double angle=nextYaw*3.14159265358979323846/2048;ContactVector v{std::sin(angle)*o.speed,0,std::cos(angle)*o.speed};
   if(!segment(int(g),pos.x,pos.z,pos.x+v.x,pos.z+v.z)){o.speed=0;if(++o.blocked>=10){double x=o.x,z=o.z;if(!plan(int(g),x,z)){o.route.clear();if(selected==int(g))status="Route blocked - choose another destination";}}continue;}
   o.blocked=0;physics.driveVelocity[g]=v;
  }
 }
 std::array<double,2> screen(double x,double z)const{return {(x-z)*24+(c.dimension-1)*24+48,(x+z)*12+234-physics.world.height(x,z)/65536.0*(6*7.9289566e-05*65536)};}
 void overlay(SDL_Renderer* renderer,double cameraX,double cameraY,int messageTop)const{
  if(!enabled)return;SDL_Rect clip{0,102,W,std::max(0,messageTop-102)};SDL_SetRenderClipRect(renderer,&clip);
  if(selected>=0&&stats(selected).active){auto p=physics.position(c.stacks[selected].front());auto center=screen(p.x,p.z);SDL_SetRenderDrawColor(renderer,80,255,80,255);for(int i=0;i<32;i++){double a=i*3.14159265358979323846/16,b=(i+1)*3.14159265358979323846/16;SDL_RenderLine(renderer,float(center[0]+std::cos(a)*27-cameraX),float(center[1]+std::sin(a)*13-cameraY),float(center[0]+std::cos(b)*27-cameraX),float(center[1]+std::sin(b)*13-cameraY));}const auto& o=orders[selected];if(o.next<o.route.size()){auto goal=screen(o.x,o.z);SDL_SetRenderDrawColor(renderer,255,210,40,255);SDL_RenderLine(renderer,float(goal[0]-7-cameraX),float(goal[1]-cameraY),float(goal[0]+7-cameraX),float(goal[1]-cameraY));SDL_RenderLine(renderer,float(goal[0]-cameraX),float(goal[1]-4-cameraY),float(goal[0]-cameraX),float(goal[1]+4-cameraY));}}
  SDL_SetRenderClipRect(renderer,nullptr);
 }
};
bool driveMouseEvent(TankDrive& drive,const SDL_Event& event,double cameraX,double cameraY,int messageTop,float mouseX,float mouseY){
 // craneMouseEvent already converted this event into logical coordinates.
 return event.type==SDL_EVENT_MOUSE_BUTTON_DOWN&&event.button.button==SDL_BUTTON_LEFT&&mouseX>=0&&mouseX<W&&mouseY>=102&&mouseY<messageTop&&drive.click(mouseX+cameraX,mouseY+cameraY);
}
