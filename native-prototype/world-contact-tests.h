#pragma once
void contactTests(ContactPhysics& p,Crane& crane){
 int checks=0;auto check=[&](bool ok,const char* label){if(!ok)throw std::runtime_error(label);checks++;};
 auto& c=p.c;const auto original=p.world;
 auto reset=[&](bool flat=true){crane.physics=nullptr;crane.training.reset();crane.reset();p.reset();p.tutorial=false;p.world=original;if(flat){p.world.obstacles.clear();for(auto& cell:p.world.cells){cell.base=cell.shape=cell.water=0;cell.material={0,0,0,0};}std::fill(p.world.samples.begin(),p.world.samples.end(),0);}for(int i=0;i<7;i++)c.remove(i);};
 auto place=[&](int id,double x,double z,double lift=0){auto& v=c.pieces[id];v.active=true;v.group=id;v.airborne=false;c.stacks[id]={id};v.x=int(x);v.z=int(z);v.offsetX=x-v.x;v.offsetZ=z-v.z;v.y=p.world.height(x,z)/65536.0-p.world.parts[id].bounds[2]/65536.0+lift;};
 auto settle=[&](){for(int i=0;i<400;i++)p.step();};
 check(original.obstacles.size()==227&&original.parts.size()==7,"Contact cache population");
 check(original.parts[0].mass==5*65536&&original.parts[1].mass==2*65536&&original.parts[2].mass==65536,"Recovered mass table");
 check(original.surfaces[1]==0x1999,"Recovered flat-terrain restitution");
 check(original.slopeK==18059,"Slope basis constant comes from original trig resource");
 check(p.forces({0.3,0,0},false,false,0).length()<p.forces({0.3,0,0},false,false).length()*0.6,"Ground friction is stronger than air drag");
 auto impulse=contactImpulse(65536,-65536,65536,0,65536);check(impulse[0]==0&&impulse[1]==-65536,"Equal-mass elastic momentum transfer");
 impulse=contactImpulse(65536,-65536,65536,65536,0);check(impulse[0]==0&&impulse[1]==0,"Inelastic opposite momentum cancels");
 p.reset();check(p.random()==0&&p.random()==21467&&p.random()==22420,"Original LCG reference sequence");
 reset();place(0,20,20);place(2,20,20,3);p.launch(2);settle();
 check(c.stacks[0].size()==1&&c.stacks[2].size()==1,"Radar on bare tracks stays unattached");check(p.contacts>0,"Invalid landing invokes physical contact");check(!contactOverlap(p.box(0),p.box(2)),"Invalid landing separates overlapping parts");check(!p.moving(2),"Separated radar settles on terrain");
 const double radarTravel=std::hypot(p.position(2).x-20,p.position(2).z-20);std::cout<<"Radar separation travel: "<<radarTravel<<" world units\n";check(radarTravel<4,"Rejected radar settles near the original landing");
 reset();place(0,20,20);place(1,20,20,3);p.launch(1);settle();check(c.stacks[0]==std::vector<int>({0,1}),"Engine contact attaches to tracks");
 place(2,20,20,5);p.launch(2);settle();check(c.stacks[0]==std::vector<int>({0,1,2}),"Radar contact completes tank");
 reset();place(1,20.375,20.625,4);p.launch(1);settle();check(!p.moving(1)&&!c.pieces[1].airborne,"Terrain drop settles");check(std::abs(p.position(1).x-20.375)<0.0001&&std::abs(p.position(1).z-20.625)<0.0001,"Fractional release coordinates survive landing");
 for(int id:{1,3}){reset(false);p.world.obstacles.clear();int chosen=-1;for(size_t i=0;i<p.world.cells.size();i++){int x=int(i)/63,z=int(i)%63;if(x<2||z<2||x>59||z>59)continue;const auto& cell=p.world.cells[i];if(cell.water-p.world.height(x+.5,z+.5)>4096){chosen=int(i);break;}}check(chosen>=0,"Training has a deep-water fixture");double x=chosen/63+.5,z=chosen%63+.5;place(id,x,z,5);p.launch(id);settle();check(c.pieces[id].active&&p.states[id].submerged,"Fresh loose part sinks and remains active");check(!p.moving(id),"Submerged loose part settles on bed");check(p.entries==1,"Water entry recorded once");crane.physics=&p;crane.tutorial=false;check(crane.grab(id),"Submerged part can be recovered by crane");crane.physics=nullptr;}
 reset();place(1,20,20);ContactObstacle wall{};wall.kind=0;wall.gate=-1;wall.position={21*65536,0,20*65536};wall.bounds={-16384,16384,0,4*65536,-2*65536,2*65536};wall.mass=65536;wall.flags=4;p.world.obstacles={wall};check(!p.move(1,1,0),"Anchored wooden prop blocks inspection movement");
 place(1,21,20,7);p.launch(1);settle();check(!p.moving(1)&&std::abs(p.box(1).center.y-p.box(1).half.y-4)<0.001,"Part dropped onto anchored prop settles on its top");
 place(1,20,20);wall.kind=2;wall.gate=0;p.world.obstacles={wall};p.interactions.reset();check(!p.move(1,1,0),"Closed gate blocks movement");for(int i=0;i<10;i++)p.interactions.gates[0].step(i==0,false);check(!p.interactions.gates[0].solid&&p.move(1,1,0),"Recovered gate threshold permits passage");
 reset(false);p.world.obstacles.erase(std::remove_if(p.world.obstacles.begin(),p.world.obstacles.end(),[](const auto& o){return o.kind!=3;}),p.world.obstacles.end());
 for(const auto& sw:p.world.obstacles)check(!p.solid(sw),"Original switch collision flag makes it sensor-only");
 const auto sw=p.world.obstacles.front();double sx=sw.position[0]/65536.0+0.08,sz=sw.position[2]/65536.0+0.08;place(0,sx,sz,3.2);p.launch(0);settle();
 check(!p.moving(0)&&std::hypot(p.position(0).x-sx,p.position(0).z-sz)<0.01,"Dropped treads stay centered over the button");check(!p.interactions.occupied(c,0),"Loose treads do not activate the button");
 reset();const std::array<std::array<double,2>,4> sectors{{{20.75,20.125},{20.75,20.625},{20.125,20.875},{20.125,20.375}}};
 for(int shape=0;shape<47;shape++){p.world.cells[p.world.cell(20,20)].shape=shape;for(const auto& q:sectors){auto n=p.groundNormal(q[0],q[1]);check(n.y>0.9&&n.y<=1&&std::abs(n.dot(p.downhill(q[0],q[1])))<0.0001,"Slope basis stays bounded and tangent across all shapes/sectors");}}
 reset(false);p.world.obstacles.clear();for(auto& cell:p.world.cells)cell.water=0;bool slopeFound=false;for(int x=3;x<59&&!slopeFound;x++)for(int z=3;z<59;z++){if(p.world.slope(x+.4,z+.6)&&p.world.material(x+.4,z+.6)==0&&!p.world.cells[p.world.cell(x,z)].water){place(1,x+.4,z+.6,3.2);p.launch(1);settle();double travel=std::hypot(p.position(1).x-x-.4,p.position(1).z-z-.6);std::cout<<"Slope drop travel: "<<travel<<" world units from "<<x<<","<<z<<" to "<<p.position(1).x<<","<<p.position(1).z<<" moving="<<p.moving(1)<<"\n";check(!p.moving(1)&&travel<3,"Slope drop settles without an extreme slide");slopeFound=true;break;}}check(slopeFound,"Original Training contains a slope fixture");
 reset(false);crane.training.reset();crane.physics=&p;crane.tutorial=false;check(crane.grab(1),"Raised crane fixture pickup");auto aim=cranePixel(c,0);crane.pointer(aim[0],aim[1]);check(std::abs(c.pieces[1].y+c.pieces[1].minY/65536.0-crane.target.top-3.2)<0.0001,"Inspection crane carries parts above the former low sightline");crane.physics=nullptr;
 reset();place(1,20,20);wall.kind=4;wall.gate=-1;wall.position={21*65536,0,20*65536};wall.bounds={-32768,32768,0,4*65536,-32768,32768};p.world.obstacles={wall};check(!p.move(1,1,0),"Tree volume blocks inspection movement");
 std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/training1-contact.bin",std::ios::binary);std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(f)),{});for(int mode=0;mode<8;mode++){auto b=bytes;if(mode==0)b.pop_back();if(mode==1)b.push_back(0);if(mode==2)b[4]=3;if(mode==3)b[8]=64;if(mode==4)b[28]=1;if(mode==5)b[36]=47;if(mode==6)b[40]=7;if(mode==7)b.back()=127;bool rejected=false;try{decodeContact(b);}catch(const std::exception&){rejected=true;}check(rejected,"Malformed contact cache rejected");}
 p.world=original;crane.training.reset();crane.reset();p.reset();crane.physics=nullptr;std::cout<<checks<<" native contact physics checks passed\n";
}
