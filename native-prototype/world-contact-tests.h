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
 auto impulse=contactImpulse(65536,-65536,65536,0,65536);check(impulse[0]==0&&impulse[1]==-65536,"Equal-mass elastic momentum transfer");
 impulse=contactImpulse(65536,-65536,65536,65536,0);check(impulse[0]==0&&impulse[1]==0,"Inelastic opposite momentum cancels");
 p.reset();check(p.random()==0&&p.random()==21467&&p.random()==22420,"Original LCG reference sequence");
 reset();place(0,20,20);place(2,20,20,3);p.launch(2);settle();
 check(c.stacks[0].size()==1&&c.stacks[2].size()==1,"Radar on bare tracks stays unattached");check(p.contacts>0,"Invalid landing invokes physical contact");check(!contactOverlap(p.box(0),p.box(2)),"Invalid landing separates overlapping parts");check(!p.moving(2),"Separated radar settles on terrain");
 reset();place(0,20,20);place(1,20,20,3);p.launch(1);settle();check(c.stacks[0]==std::vector<int>({0,1}),"Engine contact attaches to tracks");
 place(2,20,20,5);p.launch(2);settle();check(c.stacks[0]==std::vector<int>({0,1,2}),"Radar contact completes tank");
 reset();place(1,20.375,20.625,4);p.launch(1);settle();check(!p.moving(1)&&!c.pieces[1].airborne,"Terrain drop settles");check(std::abs(p.position(1).x-20.375)<0.0001&&std::abs(p.position(1).z-20.625)<0.0001,"Fractional release coordinates survive landing");
 for(int id:{1,3}){reset(false);p.world.obstacles.clear();int chosen=-1;for(size_t i=0;i<p.world.cells.size();i++){int x=int(i)/63,z=int(i)%63;if(x<2||z<2||x>59||z>59)continue;const auto& cell=p.world.cells[i];if(cell.water-p.world.height(x+.5,z+.5)>4096){chosen=int(i);break;}}check(chosen>=0,"Training has a deep-water fixture");double x=chosen/63+.5,z=chosen%63+.5;place(id,x,z,5);p.launch(id);settle();check(c.pieces[id].active&&p.states[id].submerged,"Fresh loose part sinks and remains active");check(!p.moving(id),"Submerged loose part settles on bed");check(p.entries==1,"Water entry recorded once");crane.physics=&p;crane.tutorial=false;check(crane.grab(id),"Submerged part can be recovered by crane");crane.physics=nullptr;}
 reset();place(1,20,20);ContactObstacle wall{};wall.kind=0;wall.gate=-1;wall.position={21*65536,0,20*65536};wall.bounds={-16384,16384,0,4*65536,-2*65536,2*65536};wall.mass=65536;p.world.obstacles={wall};check(!p.move(1,1,0),"Anchored wooden prop blocks inspection movement");
 place(1,21,20,7);p.launch(1);settle();check(!p.moving(1)&&std::abs(p.box(1).center.y-p.box(1).half.y-4)<0.001,"Part dropped onto anchored prop settles on its top");
 place(1,20,20);wall.kind=2;wall.gate=0;p.world.obstacles={wall};p.interactions.reset();check(!p.move(1,1,0),"Closed gate blocks movement");for(int i=0;i<10;i++)p.interactions.gates[0].step(i==0,false);check(!p.interactions.gates[0].solid&&p.move(1,1,0),"Recovered gate threshold permits passage");
 reset();place(1,20,20);wall.kind=4;wall.gate=-1;wall.position={21*65536,0,20*65536};wall.bounds={-32768,32768,0,4*65536,-32768,32768};p.world.obstacles={wall};check(!p.move(1,1,0),"Tree volume blocks inspection movement");
 std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/training1-contact.bin",std::ios::binary);std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(f)),{});for(int mode=0;mode<8;mode++){auto b=bytes;if(mode==0)b.pop_back();if(mode==1)b.push_back(0);if(mode==2)b[4]=2;if(mode==3)b[8]=64;if(mode==4)b[28]=1;if(mode==5)b[36]=47;if(mode==6)b[40]=7;if(mode==7)b.back()=127;bool rejected=false;try{decodeContact(b);}catch(const std::exception&){rejected=true;}check(rejected,"Malformed contact cache rejected");}
 p.world=original;crane.training.reset();crane.reset();p.reset();crane.physics=nullptr;std::cout<<checks<<" native contact physics checks passed\n";
}
