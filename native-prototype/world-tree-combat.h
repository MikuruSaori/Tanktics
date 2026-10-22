#pragma once
// Training's flame weapon and grid-scenery lifecycle. See docs/PROGRESS.md for
// the original data behind the constants and the bounded projectile adapter.
struct TreeCombat {
 static constexpr int TreeHealth=0x400,FlameRange=7,BurnInterval=20,BurnDamage=20,BurningHitDamage=100;
 static constexpr int AimStep=0x155,AimTolerance=0x22,FirstShotTicks=5,FireCycleTicks=40;
 struct Tree {int obstacle=-1,staticSlot=-1,health=TreeHealth,burns=0,timer=0;bool burning=false,destroyed=false;};
 struct Flame {ContactVector point,direction;double distance=0;};
 ContactPhysics& physics;TankDrive& drive;Components& components;const Scenery& scenery;
 std::vector<Tree> trees;std::vector<Flame> flames;WorldSoundSink sound;
 int target=-1,weapon=-1,cooldown=0,shots=0,hits=0;std::string status="Ctrl-click a tree with a selected flamethrower tank";
 int flameSprite=-1;ScenerySprite flameImage;
 TreeCombat(ContactPhysics& p,TankDrive& d,const Scenery& source):physics(p),drive(d),components(p.c),scenery(source){
  size_t staticSlot=0;for(size_t i=0;i<p.world.obstacles.size();i++)if(p.world.obstacles[i].kind==4){
   while(staticSlot<components.artwork.instances.size()&&size_t(components.artwork.instances[staticSlot].sprite)>=scenery.sprites.size())staticSlot++;
   if(staticSlot>=components.artwork.instances.size()||trees.size()>=scenery.instances.size())throw std::runtime_error("Tree scene/contact alignment failed");
   const auto& actual=components.artwork.instances[staticSlot];const auto& expected=scenery.instances[trees.size()];
   if(actual.x!=expected.x||actual.y!=expected.y||actual.sprite!=expected.sprite)throw std::runtime_error("Tree scene/contact order mismatch");
   trees.push_back({int(i),int(staticSlot)});staticSlot++;
  }
  if(trees.size()!=scenery.instances.size())throw std::runtime_error("Tree scene/contact count mismatch");
 }
 void install(Scenery& scene,const std::vector<uint32_t>& palette){
  auto closest=[&](int red,int green,int blue){int best=0;uint32_t distance=UINT32_MAX;for(size_t i=0;i<palette.size();i++){const int r=int((palette[i]>>16)&255)-red,g=int((palette[i]>>8)&255)-green,b=int(palette[i]&255)-blue;const uint32_t q=uint32_t(r*r+g*g+b*b);if(q<distance){distance=q;best=int(i);}}return uint8_t(best);};
  const uint8_t yellow=closest(255,216,49),orange=closest(255,102,18),red=closest(210,40,15);
  flameImage={7,9,{0,0,0,yellow,0,0,0,0,0,yellow,yellow,yellow,0,0,0,orange,yellow,yellow,orange,0,0,0,orange,orange,yellow,orange,0,0,red,orange,orange,orange,orange,red,0,0,red,orange,orange,orange,red,0,0,0,red,red,red,0,0,0,0,red,red,red,0,0,0,0,0,red,0,0,0}, {}};
  flameImage.coverage.assign(flameImage.pixels.size(),0);for(size_t i=0;i<flameImage.pixels.size();i++)flameImage.coverage[i]=flameImage.pixels[i]!=0;
  flameSprite=int(scene.sprites.size());scene.sprites.push_back(flameImage);
 }
 void reset(){for(auto& tree:trees){tree.health=TreeHealth;tree.burns=tree.timer=0;tree.burning=tree.destroyed=false;physics.obstacleAlive[tree.obstacle]=1;components.staticVisible[tree.staticSlot]=1;}flames.clear();target=weapon=-1;cooldown=shots=hits=0;status="Ctrl-click a tree with a selected flamethrower tank";}
 const ContactObstacle& obstacle(int index)const{return physics.world.obstacles.at(trees.at(index).obstacle);}
 ContactVector position(int index)const{const auto& o=obstacle(index);return {o.position[0]/65536.0,o.position[1]/65536.0,o.position[2]/65536.0};}
 int pick(double px,double py)const{
  const int px0=int(std::floor(px)),py0=int(std::floor(py));
  // A few pixels of input tolerance make the same visible tree target usable
  // through small canopy gaps. This is a temporary native input adapter.
  for(int radius=0;radius<=4;radius++)for(int i=int(trees.size())-1;i>=0;i--){if(trees[i].destroyed)continue;const auto& instance=scenery.instances[i];const auto& sprite=scenery.sprites[instance.sprite];for(int dy=-radius;dy<=radius;dy++)for(int dx=-radius;dx<=radius;dx++){if(std::max(std::abs(dx),std::abs(dy))!=radius)continue;const int x=px0+dx-instance.x,y=py0+dy-instance.y;if(x<0||y<0||x>=sprite.width||y>=sprite.height)continue;const size_t at=size_t(y)*sprite.width+x;if(sprite.coverage.empty()?sprite.pixels[at]!=0:sprite.coverage[at]!=0)return i;}}
  return -1;
 }
 int flameWeapon(int group)const{if(group<0||group>=int(components.stacks.size())||!drive.stats(group).active)return -1;for(int id:components.stacks[group])if(components.pieces[id].kind==2&&components.pieces[id].variant==4&&id!=drive.crane.held)return id;return -1;}
 bool prepareDemo(){if(!components.demo())return false;const auto start=physics.position(0);if(!components.move(0,53-int(start.x),57-int(start.z)))return false;return drive.select(0);}
 bool command(double px,double py){
  if(!drive.enabled||!drive.controls()||drive.selected<0){status="Select a powered tank first";return false;}
  const int picked=pick(px,py);if(picked<0){status="Ctrl-click a visible tree";return false;}
  const int gun=flameWeapon(drive.selected);if(gun<0){status="Selected tank needs an active flamethrower";return false;}
  return commandTree(picked);
 }
 bool commandTree(int picked){if(!drive.enabled||!drive.controls()||drive.selected<0||picked<0||picked>=int(trees.size())||trees[picked].destroyed)return false;const int gun=flameWeapon(drive.selected);if(gun<0)return false;target=picked;weapon=gun;cooldown=FirstShotTicks;drive.orders[drive.selected]={};status="Flamethrower target acquired";return true;}

 void destroy(int index){auto& tree=trees.at(index);if(tree.destroyed)return;tree.destroyed=true;tree.burning=false;physics.obstacleAlive[tree.obstacle]=0;components.staticVisible[tree.staticSlot]=0;if(target==index){target=weapon=-1;status="Tree destroyed; route is clear";}}
 void impact(int index){auto& tree=trees.at(index);if(tree.destroyed)return;hits++;
  if(!tree.burning){tree.burning=true;tree.burns=tree.health/BurnDamage+1;tree.timer=BurnInterval;status="Tree burning";}
  else{tree.health-=BurningHitDamage;if(tree.health<1)destroy(index);}
 }
 bool advance(Flame& flame){
  for(int sub=1;sub<=4;sub++){const double distance=flame.distance+sub*0.25;if(distance>FlameRange)return true;const auto point=flame.point+flame.direction*distance;
   if(point.x<0||point.z<0||point.x>=physics.world.dimension-1||point.z>=physics.world.dimension-1||physics.world.height(point.x,point.z)/65536.0>point.y)return true;
   ContactBox shot{point,{0.08,0.08,0.08},{1,0,0},{0,0,1}};
   for(size_t i=0;i<physics.world.obstacles.size();i++){const auto& o=physics.world.obstacles[i];if(o.kind==4||!physics.obstacleAlive[i]||!physics.solid(o))continue;shot.center.y=physics.box(o).center.y;if(contactOverlap(shot,physics.box(o)))return true;}
   for(size_t i=0;i<trees.size();i++){if(trees[i].destroyed)continue;const auto tree=position(int(i));if(std::hypot(tree.x-point.x,tree.z-point.z)<0.45){impact(int(i));return true;}}
  }flame.distance+=1;return false;
 }
 void step(){
  for(auto& tree:trees)if(tree.burning&&!tree.destroyed){if(tree.timer>0){tree.timer--;continue;}tree.health-=BurnDamage;tree.burns--;if(tree.health<1){destroy(int(&tree-trees.data()));continue;}if(tree.burns>0)tree.timer=BurnInterval;else tree.burning=false;}
  flames.erase(std::remove_if(flames.begin(),flames.end(),[&](Flame& flame){return advance(flame);}),flames.end());
  if(target<0)return;if(target>=int(trees.size())||trees[target].destroyed||drive.selected<0||weapon<0||!drive.controls()||flameWeapon(drive.selected)!=weapon||components.pieces[weapon].group!=drive.selected||!drive.orders[drive.selected].route.empty()){target=weapon=-1;status="Attack order cancelled";return;}
  const auto from=physics.position(weapon),to=position(target);const double dx=to.x-from.x,dz=to.z-from.z,distance=std::hypot(dx,dz);
  if(distance>FlameRange||distance<0.01){status="Move within flamethrower range";return;}
  auto& gun=components.pieces[weapon];const int facing=(gun.yaw+gun.turn*256+gun.spinYaw+gun.localYaw)&4095,desired=int(std::lround(std::atan2(dx,dz)*2048/3.14159265358979323846))&4095,error=((desired-facing+6144)&4095)-2048;
  gun.localYaw=(gun.localYaw+std::clamp(error,-AimStep,AimStep))&4095;if(std::abs(error)>AimTolerance)return;
  if(cooldown>0){cooldown--;return;}
  flames.push_back({{from.x,from.y+0.5,from.z},{dx/distance,0,dz/distance},0});shots++;cooldown=FireCycleTicks-1;worldSound(sound,4,12,from.x,from.y,from.z);status="Flamethrower firing";
 }
 std::vector<std::pair<double,SceneryInstance>> instances()const{
  std::vector<std::pair<double,SceneryInstance>> result;if(flameSprite<0)return result;
  auto add=[&](ContactVector point){const int x=int(std::lround((point.x-point.z)*24+(components.dimension-1)*24+48))-3,y=int(std::lround((point.x+point.z)*12+234-point.y*(6*7.9289566e-05*65536)))-8;result.push_back({(point.x+point.z)*156+point.y*128+5000,{x,y,flameSprite}});};
  for(const auto& flame:flames)for(double along=0;along<=flame.distance+.001;along+=.25)add(flame.point+flame.direction*along);
  for(size_t i=0;i<trees.size();i++)if(trees[i].burning&&!trees[i].destroyed){auto p=position(int(i));for(int n=0;n<6;n++){auto ember=p;ember.x+=(n%3-1)*.22;ember.z+=(n/3?.14:-.14);ember.y+=.6+(n%3)*.48;add(ember);}}
  return result;
 }
};
bool treeCombatMouseEvent(TreeCombat& combat,const SDL_Event& event,bool ctrl,double cameraX,double cameraY,int messageTop,float mouseX,float mouseY,int viewLeft,int viewTop,int viewRight){
 return event.type==SDL_EVENT_MOUSE_BUTTON_DOWN&&event.button.button==SDL_BUTTON_LEFT&&ctrl&&mouseX>=viewLeft&&mouseX<viewRight&&mouseY>=viewTop&&mouseY<messageTop&&combat.command(mouseX+cameraX,mouseY+cameraY);
}
void treeCombatTests(TreeCombat& combat,Scenery& scene,const std::vector<uint32_t>& palette){
 int checks=0;auto check=[&](bool ok,const char* why){checks++;if(!ok)throw std::runtime_error(why);};auto& p=combat.physics;auto& c=combat.components;auto& d=combat.drive;auto& crane=d.crane;
 check(combat.trees.size()==200,"Training has 200 linked tree visuals and obstacles");check(combat.obstacle(195).kind==4,"Original tree obstacle kind retained");
 combat.install(scene,palette);check(combat.flameSprite>=0&&combat.flameImage.pixels.size()==63,"Flame feedback sprite installed");
 auto click=[&](int index){const auto& o=combat.scenery.instances.at(index);const auto& sprite=combat.scenery.sprites[o.sprite];for(int y=0;y<sprite.height;y++)for(int x=0;x<sprite.width;x++)if(combat.pick(o.x+x+.5,o.y+y+.5)==index)return std::array<double,2>{o.x+x+.5,o.y+y+.5};throw std::runtime_error("Tree has no selectable visible pixel");};
 const auto point=click(195);SDL_Event event{};event.type=SDL_EVENT_MOUSE_BUTTON_DOWN;event.button.button=SDL_BUTTON_LEFT;
 crane.physics=&p;crane.tutorial=false;p.tutorial=false;d.enabled=true;check(d.data.weapons[4]==1,"Training flame weapon has original load one");
 check(combat.command(point[0],point[1])==false,"An unselected tank cannot attack");
 check(combat.components.pieces.size()==7&&combat.components.pieces[5].kind==2&&combat.components.pieces[5].variant==4,"Protected Training weapon is flame subtype four");
 check(combat.physics.training.assemble(),"Real three-part Training assembly fixture");check(d.select(0),"Unarmed Training tank selected");
 check(!combat.command(point[0],point[1]),"Unarmed tank cannot target trees");
 check(c.demo(),"Four-part weapon assembly fixture");d.reset();p.reset();combat.reset();check(d.select(0),"Armed tank selected");
 const auto start=p.position(0);check(c.move(0,53-int(start.x),57-int(start.z)),"Position assembled tank within source weapon range");check(d.freeAt(0,53,57),"Unobstructed firing site is traversable");
 const auto tree=combat.position(195);const auto here=p.position(0);ContactVector delta{tree.x-here.x,p.world.height(tree.x,tree.z)/65536.0-here.y,tree.z-here.z};check(p.treeContact(0,delta),"Tree blocks the original route before fire");
 check(!treeCombatMouseEvent(combat,event,false,point[0]-300,point[1]-200,472,300,200,168,8,632),"Ordinary click does not issue attack");
 check(treeCombatMouseEvent(combat,event,true,point[0]-300,point[1]-200,472,300,200,168,8,632),"Ctrl-click issues the tree attack order");
 check(combat.target==195&&combat.weapon==5,"Target uses selected tank's original weapon");
 int fireSounds=0;combat.sound=[&](const WorldSoundEvent& e){if(e.bank==4&&e.sample==12)fireSounds++;};
 for(int tick=0;tick<20&&(combat.flames.empty()||combat.flames.front().distance<1);tick++){d.step();crane.step();combat.step();}
 check(!combat.flames.empty()&&combat.instances().size()>=5,"Moving projectile renders a connected visible flame trail");
 for(int tick=0;tick<30&&!combat.trees[195].burning;tick++){d.step();crane.step();combat.step();}
 check(combat.shots>0&&fireSounds>0,"Original bank four sample twelve fires with weapon");check(combat.trees[195].burning,"Unobstructed projectile ignites selected tree");check(combat.trees[195].health==1024,"First flame impact ignites without fabricated direct damage");
 check(combat.instances().size()>=6,"Burning tree has multi-height flame feedback");check(c.pieces[5].localYaw!=0,"Weapon turns toward the attack target");
 for(int tick=0;tick<1100&&!combat.trees[195].destroyed;tick++){d.step();crane.step();combat.step();}
 check(combat.trees[195].destroyed&&combat.trees[195].health<1,"Fire and burning destroy tree through actual damage");
 check(!p.obstacleAlive[combat.trees[195].obstacle]&&!c.staticVisible[combat.trees[195].staticSlot],"Destroyed tree leaves collision and renderer together");
 check(!p.treeContact(0,delta),"Destroyed tree clears physical contact");check(d.freeAt(0,tree.x,tree.z),"Tank navigation can enter cleared tree cell");
 const auto beforeDrive=p.position(0);check(d.destination(54,57),"Normal powered movement still accepts a clear destination");for(int tick=0;tick<22;tick++){d.step();crane.step();combat.step();}check(std::hypot(p.position(0).x-beforeDrive.x,p.position(0).z-beforeDrive.z)>.25,"Powered tank still drives after combat");
 combat.reset();check(p.obstacleAlive[combat.trees[195].obstacle]&&c.staticVisible[combat.trees[195].staticSlot],"Reset restores tree visual and contact");
 c.pieces[5].variant=3;check(!combat.command(point[0],point[1]),"Wrong weapon configuration rejected");c.pieces[5].variant=4;
 crane.tutorial=true;p.training.control=false;check(!combat.command(point[0],point[1]),"Tutorial control lock rejects attack");p.training.control=true;crane.tutorial=false;
 d.reset();const auto moved=p.position(0);check(c.move(0,31-int(moved.x),49-int(moved.z)),"Position tank behind an existing tree line");check(d.select(0),"Armed tank reselected for obstacle test");check(d.freeAt(0,31,49),"Obstructed firing site is navigable");
 const auto far=click(195);check(combat.command(far[0],far[1]),"Distant tree can receive a pending attack order");for(int tick=0;tick<30;tick++){d.step();crane.step();combat.step();}check(combat.shots==0&&!combat.trees[195].burning,"Weapon does not fire outside original range");
 const auto behind=click(131);check(combat.command(behind[0],behind[1]),"Ctrl target behind tree accepted");for(int tick=0;tick<50&&!combat.trees[102].burning;tick++){d.step();crane.step();combat.step();}
 check(combat.trees[102].burning,"Near tree intercepts flame projectile");check(!combat.trees[131].burning&&combat.trees[131].health==1024,"Target behind solid tree receives no damage");
 check(d.destination(31,48),"Movement order replaces attack after ignition");for(int tick=0;tick<1150&&!combat.trees[102].destroyed;tick++){d.step();crane.step();combat.step();}
 check(combat.target<0&&combat.trees[102].destroyed,"Burn damage alone destroys a tree after attack cancellation");check(!p.obstacleAlive[combat.trees[102].obstacle],"Burn-only destruction clears collision");
 c.reset();p.reset();d.reset();combat.reset();check(combat.prepareDemo()&&d.selected==0&&combat.flameWeapon(0)==5,"Direct demo starts with selected armed tank");const auto demo=p.position(0);check(int(demo.x)==53&&int(demo.z)==57&&combat.command(point[0],point[1]),"Direct demo can target original tree without switch progression");
 for(int tick=0;tick<1150&&!combat.trees[195].destroyed;tick++){d.step();crane.step();combat.step();}check(combat.trees[195].destroyed,"Direct demo fire removes its first corridor tree through normal combat");check(d.destination(45,57),"Cleared first tree permits a tank route toward the final corridor");for(int tick=0;tick<800&&std::hypot(p.position(0).x-45,p.position(0).z-57)>.75;tick++){d.step();crane.step();combat.step();}check(std::hypot(p.position(0).x-45,p.position(0).z-57)<=.75,"Tank actually drives through the first cleared tree corridor");
 std::cout<<checks<<" native flamethrower/tree checks passed\n";
}
