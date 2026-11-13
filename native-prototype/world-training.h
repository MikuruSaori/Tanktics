#pragma once
// Shared original mission script ordering; level adapters supply world observations.
// The Training cache schema and teaching effects remain specific adapters.
struct MissionCommand {int opcode=0;bool inverted=false;std::vector<int> args;};
using TrainingCommand=MissionCommand;
struct MissionRecord {int mode=1;std::vector<TrainingCommand> conditions,yes,no;};
using TrainingRecord=MissionRecord;
struct MissionProgram {std::vector<TrainingRecord> records;std::vector<std::string> text;};
using TrainingProgram=MissionProgram;
//41ea10: unsigned bounds and null entries return no mission text; 4bb620 still clears the old message.
const std::string& missionMessageText(const MissionProgram& program,int id){static const std::string empty;return uint32_t(id)<program.text.size()?program.text[size_t(uint32_t(id))]:empty;}
int trainingArity(int op,bool condition){
 if(condition){switch(op){case 90:return 4;case 65:return 5;case 0:case 1:case 4:case 45:case 46:case 78:case 79:case 88:return 1;case 2:case 6:return 3;case 33:case 34:case 35:case 85:return 2;case 3:case 36:case 83:return 0;default:return -1;}}
 switch(op){case 21:case 24:case 39:case 42:case 43:case 82:return 0;case 12:case 13:case 40:case 41:case 53:case 54:case 59:case 63:return 2;case 26:case 67:return 2;case 84:return 5;
 case 10:case 14:case 15:case 16:case 17:case 18:case 19:case 20:case 22:case 23:case 25:case 27:case 37:case 38:case 48:case 49:case 50:case 51:case 52:case 55:case 56:case 64:case 73:case 75:case 80:case 81:return 1;default:return -1;}
}
void validateTrainingOperands(const TrainingCommand& c,bool condition){
 const auto& a=c.args;auto below=[&](size_t i,int bound){if(a.at(i)>=bound)throw std::runtime_error("Training operand out of range");};
 if(condition){switch(c.opcode){case 0:below(0,19);break;case 1:below(0,32);break;case 2:below(0,2);below(1,32);below(2,32);break;case 6:below(0,19);below(1,256);below(2,256);break;case 33:case 34:case 35:below(0,64);below(1,64);break;case 45:if(a[0]<7)throw std::runtime_error("Invalid gate reference");below(0,9);break;case 46:if(a[0]<10)throw std::runtime_error("Invalid switch reference");below(0,19);break;case 85:below(0,15);break;}return;}
 switch(c.opcode){case 12:case 13:below(0,64);break;case 14:case 15:case 75:below(0,32);break;case 17:case 18:case 19:case 20:below(0,356);break;case 40:case 41:below(0,356);below(1,356);if(a[0]>a[1])throw std::runtime_error("Invalid trigger range");break;
 case 48:case 49:if(a[0]<7)throw std::runtime_error("Invalid gate reference");below(0,9);break;case 50:if(a[0]<10)throw std::runtime_error("Invalid switch reference");below(0,19);break;
 case 10:case 25:case 51:case 52:case 63:case 64:below(0,19);break;case 53:case 55:case 56:below(0,15);break;case 54:below(0,15);below(1,64);break;case 59:below(0,2);below(1,64);break;case 26:below(0,63);below(1,63);break;case 27:case 38:below(0,2);break;
 }
}
TrainingProgram decodeTraining(const std::vector<uint8_t>& b){
 if(b.size()<16||b.size()>1024*1024||std::memcmp(b.data(),"TNTR",4))throw std::runtime_error("Invalid Training cache");
 size_t p=4;auto read=[&](){if(p+4>b.size())throw std::runtime_error("Truncated Training cache");int v=int32_t(le32(b.data()+p));p+=4;return v;};
 if(read()!=1||read()!=356||read()!=66)throw std::runtime_error("Invalid Training counts");TrainingProgram out;
 for(int i=0;i<356;i++){TrainingRecord r;r.mode=read();if(r.mode!=1&&r.mode!=2)throw std::runtime_error("Invalid Training mode");
  for(auto* list:{&r.conditions,&r.yes,&r.no}){int count=read();if(count<0||count>64)throw std::runtime_error("Invalid Training command count");for(int j=0;j<count;j++){TrainingCommand c;c.opcode=read();int inverted=read(),n=read();const bool condition=list==&r.conditions;if(inverted<0||inverted>1||(!condition&&inverted)||n!=trainingArity(c.opcode,condition)||n<0)throw std::runtime_error("Invalid Training instruction");c.inverted=inverted;for(int k=0;k<n;k++){int v=read();if(v<0||v>65535)throw std::runtime_error("Invalid Training operand");c.args.push_back(v);}validateTrainingOperands(c,condition);list->push_back(c);}}
  out.records.push_back(r);
 }
 for(int i=0;i<66;i++){int n=read();if(n<0||n>16384||size_t(n)>b.size()-p)throw std::runtime_error("Invalid Training text");out.text.emplace_back(reinterpret_cast<const char*>(b.data()+p),n);p+=n;}
 if(p!=b.size())throw std::runtime_error("Trailing Training bytes");return out;
}
TrainingProgram loadTraining(){std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/training1-triggers.bin",std::ios::binary);if(!f)throw std::runtime_error("Missing Training cache; run build-world.ps1");return decodeTraining(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{}));}
// 4bbdc0 preserves the original32-bit shift before float seconds conversion.
int32_t missionTimerSeconds(int32_t ticks){const int32_t wrapped=int32_t(uint32_t(ticks)<<16);const int32_t fixed=int32_t(float(double(wrapped)*double(.05f)));return fixed/65536;}
struct MissionVM {
 const TrainingProgram& program;std::array<int,32> flags{};std::array<int32_t,64> integers{};std::array<int32_t,15> timers{};std::array<bool,15> running{};std::vector<bool> enabled;
 int32_t clock=0;bool clockRunning=false;int tick=0,pc=0,returnCount=0,pendingTarget=0;std::array<int,32> returnStack{};bool jumpPending=false,halted=false;
 std::function<bool(int)> gone,gateNotClosed,switchActive,playerBirdGone,namedNotFree;std::function<bool()> finaleTopArrived;std::function<bool(int,int,int)> occupied;std::function<int(int)> tankCount;
 //4bb270 can refuse an absent player without overwriting its destination.
 std::function<bool(int,int&)> observeTankCount;
 std::function<void(int,const std::vector<int>&,int)> effect;
 // 4bafd0 observations contain ranks of owned live type2 tanks in this bucket.
 std::function<std::vector<uint8_t>(int,int)> tankRanksInBucket;std::function<bool(int,int)> namedInBucket;std::function<bool(int)> namedTankUnowned,namedInTankCargo;std::function<bool(int,int,int,int,int)> namedInRectangle;std::function<bool(int,int,int,int)> namedWithinPercentRadius;
 explicit MissionVM(const MissionProgram& p):program(p){reset();}
 void reset(){flags={};integers={};timers={};running={};enabled.assign(program.records.size(),true);clock=0;clockRunning=false;tick=pc=returnCount=pendingTarget=0;returnStack={};jumpPending=halted=false;}
 bool condition(const TrainingCommand& c,int input){const auto& a=c.args;bool v=false;switch(c.opcode){
 //4ba5e0 registers predicate3 ->4bab30: TEST clock, SETZ; no running-state gate.
 case 3:v=clock==0;break;
 case 83:if(!finaleTopArrived)throw std::runtime_error("Missing original finale arrival observation");v=finaleTopArrived();break;case 0:v=gone(a.at(0));break;case 4:if(!playerBirdGone)throw std::runtime_error("Missing player bird lifecycle observation");v=playerBirdGone(a.at(0));break;case 88:if(!namedNotFree)throw std::runtime_error("Missing named actor free-mode observation");v=namedNotFree(a.at(0));break;//4bb140: unsigned seconds*double20, __ftol low32, exact level-clock equality.
 case 8:v=clock==int32_t(uint32_t(a.at(0))*20u);break;case 1:v=flags.at(a.at(0));break;case 2:v=occupied(a.at(0),a.at(1),a.at(2));break;case 6:{const int bucket=(uint8_t(a.at(2))<<6)|uint8_t(a.at(1));if(bucket<4096){if(!namedInBucket)throw std::runtime_error("Missing live named-object bucket observations");v=namedInBucket(uint16_t(a.at(0)),bucket);}break;}case 33:v=integers.at(a.at(0))>integers.at(a.at(1));break;case 34:v=integers.at(a.at(0))<integers.at(a.at(1));break;case 35:v=integers.at(a.at(0))==integers.at(a.at(1));break;
 case 71:{const int player=a.at(0)&255,bucket=uint16_t((uint32_t(a.at(2))<<6)|uint16_t(a.at(1)));if(player<4&&bucket<4096){if(!tankRanksInBucket)throw std::runtime_error("Missing mission tank-rank observations");for(uint8_t rank:tankRanksInBucket(player,bucket))if(uint32_t(rank)>uint32_t(a.at(3))){v=true;break;}}break;}
 case 90:if(!namedWithinPercentRadius)throw std::runtime_error("Missing original named proximity observation");v=namedWithinPercentRadius(uint16_t(a.at(0)),a.at(1),a.at(2),a.at(3));break;
 case 65:if(!namedInRectangle)throw std::runtime_error("Missing named actor rectangle observation");v=namedInRectangle(uint16_t(a.at(0)),a.at(1),a.at(2),a.at(3),a.at(4));break;
 case 78:if(!namedTankUnowned)throw std::runtime_error("Missing named tank ownership observation");v=namedTankUnowned(a.at(0));break;case 79:if(!namedInTankCargo)throw std::runtime_error("Missing named tank cargo observation");v=namedInTankCargo(a.at(0));break;case 36:v=input&6;break;case 45:v=gateNotClosed(a.at(0));break;case 46:v=switchActive(a.at(0));break;case 85:v=timers.at(a.at(0))==a.at(1)*20;break;default:throw std::runtime_error("Unknown Training condition");}return c.inverted?!v:v;}
 void action(const TrainingCommand& c,int trigger){const auto& a=c.args;switch(c.opcode){
 //4bba40: raw DWORD subtraction of immediate operand, without clock gate or clamp.
 case 12:{auto& value=integers.at(a.at(0));value=int32_t(uint32_t(value)-uint32_t(a.at(1)));break;}
 case 13:integers.at(a.at(0))=a.at(1);break;case 14:flags.at(a.at(0))=1;break;case 15:flags.at(a.at(0))=0;break;case 75:{auto& flag=flags.at(uint8_t(a.at(0)));flag=flag?0:1;break;}case 17:enabled.at(a.at(0))=true;break;case 18:enabled.at(a.at(0))=false;break;case 19:pendingTarget=a.at(0);jumpPending=true;break;case 20:if(returnCount<32)returnStack[returnCount++]=trigger+1;pendingTarget=a.at(0);jumpPending=true;break;case 21:pendingTarget=returnCount?returnStack[--returnCount]:-1;jumpPending=true;break;case 39:halted=true;break;
 //4ba766 registers opcode22 ->4bb580: gated DWORD subtraction, signed-negative clamp.
 case 22:if(clockRunning){const auto value=int32_t(uint32_t(clock)-uint32_t(a.at(0)));clock=value<0?0:value;}break;
 case 23:if(clockRunning)clock=int32_t(uint32_t(clock)+uint32_t(a.at(0)));break;case 37:clock=a.at(0)*20;break;
 case 40:case 41:for(int i=a.at(0);i<=a.at(1);i++)enabled.at(i)=c.opcode==40;break;case 42:clockRunning=false;break;case 43:clockRunning=true;break;
 case 53:timers.at(a.at(0))=a.at(1)*20;break;case 54:integers.at(a.at(1))=missionTimerSeconds(timers.at(uint8_t(a.at(0))));break;case 55:running.at(a.at(0))=true;break;case 56:running.at(a.at(0))=false;break;
 case 59:if(observeTankCount){const auto index=uint8_t(a.at(1));int count=0;if(index<64&&observeTankCount(uint8_t(a.at(0)),count))integers[index]=count;}else integers.at(a.at(1))=tankCount(a.at(0));break;default:effect(c.opcode,a,trigger);break;
 }}
 void step(int input=0){pc=0;halted=false;for(size_t attempts=0;attempts<program.records.size()&&!halted;attempts++){if(pc<0||pc>=int(program.records.size()))break;const int i=pc;if(enabled[i]){const auto& r=program.records[i];bool yes=true;if(!r.conditions.empty()){yes=r.mode!=2;for(const auto& c:r.conditions){bool v=condition(c,input);if(r.mode==2){if(v){yes=true;break;}}else if(!v){yes=false;break;}}}for(const auto& c:yes?r.yes:r.no)action(c,i);}pc=jumpPending?pendingTarget:i+1;jumpPending=false;}for(int i=0;i<15;i++)if(running[i]&&timers[i])timers[i]--;tick++;}
};
using TrainingVM=MissionVM;
void missionClockSubtractTests(){
 int checks=0;const auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};MissionProgram program;program.records.resize(1);program.records[0].yes={{22,false,{1}}};MissionVM vm(program);vm.clock=700;vm.step();check(vm.clock==700,"Stopped native clock ignores original TimeTrial subtract command");vm.clockRunning=true;vm.step();check(vm.clock==699,"Actual mission sweep subtracts one native tick");vm.clock=1;vm.step();check(vm.clock==0,"Native countdown reaches exact zero");vm.step();check(vm.clock==0,"Original negative clamp prevents countdown underflow");
 for(const auto& row:std::array<std::array<int32_t,3>,6>{{{{10,20,0}},{{10,-2,12}},{{INT32_MAX,-1,0}},{{INT32_MIN,1,INT32_MAX}},{{-1,-1,0}},{{0,INT32_MIN,0}}}}){vm.clock=row[0];vm.action({22,false,{row[1]}},0);check(vm.clock==row[2],"Native SUB and JNS preserve low-word wrap and signed-negative clamp");}for(int32_t value:{int32_t(0),int32_t(1),int32_t(-1),INT32_MIN,INT32_MAX})for(bool running:{false,true}){vm.clock=value;vm.clockRunning=running;check(vm.condition({3,false,{}},0)==(value==0),"Original timeout tests exact clock zero regardless of running or sign");check(vm.condition({3,true,{}},0)==(value!=0),"Original generic inversion applies to timeout");}check(trainingArity(3,true)==0&&trainingArity(3,false)<0,"Original timeout is a zero-argument predicate only");check(trainingArity(22,false)==1&&trainingArity(22,true)<0,"Original opcode22 is a one-word action, not a predicate");std::cout<<checks<<" original TimeTrial countdown command and DWORD boundary checks passed\n";
}
void missionRankPredicateTests(){
 int checks=0;auto check=[&](bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);};MissionProgram program;MissionVM vm(program);MissionCommand command{71,false,{0,4,60,0}};int owner=-1,bucket=-1;std::vector<uint8_t> ranks;vm.tankRanksInBucket=[&](int p,int b){owner=p;bucket=b;return ranks;};
 check(!vm.condition(command,0)&&owner==0&&bucket==3844,"Mission rank predicate queries the original player/bucket");ranks={0};check(!vm.condition(command,0),"Rank equal to threshold cannot release item protection");ranks={1};check(vm.condition(command,0),"Rank above threshold can release item protection");command.args[3]=4;ranks={4};check(!vm.condition(command,0),"Original rank threshold remains strict above zero");ranks={0,5};check(vm.condition(command,0),"Any qualifying owned live tank can satisfy a bucket");command.inverted=true;check(!vm.condition(command,0),"Shared mission inversion applies after rank evaluation");command.inverted=false;vm.tankRanksInBucket={};command.args[0]=4;check(!vm.condition(command,0),"Invalid player refuses before requiring observations");command.args={0,0,64,0};check(!vm.condition(command,0),"Out-of-map bucket refuses before requiring observations");command.args={0,4,60,0};bool missing=false;try{vm.condition(command,0);}catch(const std::runtime_error&){missing=true;}check(missing,"Missing source observations cannot silently pass a mission condition");
 std::cout<<checks<<" shared native mission ranked-bucket checks passed\n";
}
void missionControlFlowTests(){
 int checks=0;auto check=[&](bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);};MissionProgram program;program.records.resize(7);program.records[0].yes={{20,false,{4}},{14,false,{0}}};program.records[1].yes={{39,false,{}},{14,false,{1}}};program.records[2].yes={{14,false,{2}}};program.records[4].conditions={{1,false,{0}}};program.records[4].yes={{20,false,{6}}};program.records[5].yes={{21,false,{}}};program.records[6].yes={{21,false,{}},{14,false,{3}}};MissionVM vm(program);vm.step();check(vm.flags[0]&&vm.flags[3],"Call and return wait until the current action list completes");check(vm.flags[1]&&!vm.flags[2]&&vm.halted,"Halt finishes its action list and stops before the next trigger");check(!vm.returnCount&&vm.pc==2,"Nested calls return in LIFO order to the caller successor");
 MissionProgram cyclic;cyclic.records.resize(3);cyclic.records[0].yes={{23,false,{1}},{19,false,{0}}};MissionVM loop(cyclic);loop.clockRunning=true;loop.running[0]=true;loop.timers[0]=2;loop.step();check(loop.clock==3&&loop.pc==0,"Jump loops consume exactly the original trigger-count sweep budget");check(loop.timers[0]==1&&loop.tick==1,"Looping does not multiply the timer phase");loop.step();check(loop.clock==6&&!loop.timers[0]&&loop.tick==2,"Each new sweep restarts the PC and advances timers once");
 // Independent low-word goldens include unsigned input and wrapped products.
 for(const auto& example:std::array<std::array<int32_t,2>,9>{{{0,0},{1,20},{90,1800},{1200,24000},{214748364,-16},{214748365,4},{2147483647,-20},{-1,-20},{INT32_MIN,0}}}){
  const MissionCommand clockEquals{8,false,{example[0]}};vm.clock=example[1];check(vm.condition(clockEquals,0),"Original clock predicate admits its exact unsigned-seconds product");vm.clock=int32_t(uint32_t(example[1])-1u);check(!vm.condition(clockEquals,0),"Original clock predicate rejects one visit before its exact time");vm.clock=int32_t(uint32_t(example[1])+1u);check(!vm.condition(clockEquals,0),"Original clock predicate rejects one visit after its exact time");auto inverted=clockEquals;inverted.inverted=true;check(vm.condition(inverted,0),"Original clock predicate applies inversion after exact comparison");
 }
 MissionProgram enabled;enabled.records.resize(2);enabled.records[0].yes={{17,false,{1}}};enabled.records[1].yes={{14,false,{0}}};MissionVM enabling(enabled);enabling.enabled[1]=false;enabling.step();check(enabling.flags[0],"Single-trigger enable takes effect later in the same sweep");
 MissionProgram calls;calls.records.resize(2);calls.records[0].yes={{20,false,{0}}};MissionVM overflow(calls);for(int tick=0;tick<17;tick++)overflow.step();check(overflow.returnCount==32,"Original return stack ignores pushes beyond32 entries");overflow.reset();check(!overflow.returnCount&&!overflow.jumpPending&&!overflow.halted,"Mission reset clears pending control flow");MissionProgram returns;returns.records.resize(1);returns.records[0].yes={{21,false,{}}};MissionVM empty(returns);empty.step();check(empty.pc==-1&&!empty.returnCount&&empty.tick==1,"Empty return stops at the original minus-one sentinel without indexing invalid memory");std::cout<<checks<<" shared native mission call, jump and halt checks passed\n";
}
void missionPresentationTests();
void missionObservationPredicateTests(){
 missionPresentationTests();
 int checks=0;auto check=[&](bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);};MissionProgram program;MissionVM vm(program);vm.integers[0]=int32_t(0x80000000u);vm.integers[1]=1;check(vm.condition({34,false,{0,1}},0)&&!vm.condition({33,false,{0,1}},0),"Original less/greater comparisons use signed integer registers");check(vm.condition({33,false,{1,0}},0),"Greater comparison retains operand order");vm.integers[0]=1;check(!vm.condition({33,false,{0,1}},0)&&!vm.condition({34,false,{0,1}},0),"Equal registers satisfy neither strict comparison");check(vm.condition({33,true,{0,1}},0),"Comparison inversion applies after evaluation");int ref=-1,bucket=-1;vm.namedInBucket=[&](int r,int b){ref=r;bucket=b;return true;};check(vm.condition({6,false,{7,1,10}},0)&&ref==7&&bucket==641,"Named actor condition queries exact original bucket membership");check(!vm.condition({6,true,{7,1,10}},0),"Named actor result supports original inversion");vm.namedInBucket={};check(!vm.condition({6,false,{7,0,64}},0),"Invalid named-object bucket refuses before observation lookup");bool refused=false;try{vm.condition({6,false,{7,1,10}},0);}catch(const std::runtime_error&){refused=true;}check(refused,"Missing live named actor observations cannot silently pass");vm.namedTankUnowned=[&](int r){ref=r;return r==7;};check(vm.condition({78,false,{7}},0)&&ref==7&&!vm.condition({78,false,{8}},0),"Native condition78 delegates named tank owner sentinel observation");check(!vm.condition({78,true,{7}},0)&&vm.condition({78,true,{8}},0),"Named tank ownership inversion follows the shared predicate path");vm.namedTankUnowned={};refused=false;try{vm.condition({78,false,{7}},0);}catch(const std::runtime_error&){refused=true;}check(refused,"Missing ownership adapter cannot silently complete a mission objective");check(trainingArity(79,true)==1,"Recovered cargo observation has one named-actor operand");refused=false;try{vm.condition({79,false,{30}},0);}catch(const std::runtime_error&){refused=true;}check(refused,"Missing cargo observation cannot silently complete an objective");vm.namedInTankCargo=[&](int r){ref=r;return r==30;};check(vm.condition({79,false,{30}},0)&&ref==30&&!vm.condition({79,false,{31}},0),"Cargo condition observes the exact named actor identity");check(!vm.condition({79,true,{30}},0)&&vm.condition({79,true,{31}},0),"Cargo condition applies normal original inversion");std::cout<<checks<<" shared native campaign observation predicate checks passed\n";
}
// Original presentation commands are shared; world adapters retain typed actor effects.
// messageRevision is portable event bookkeeping, not an original simulation field.
struct MissionPresentation {
 int movie=-1,message=-1,winner=-1,cameraObject=-1,cameraX=0,cameraZ=0,cameraMode=0,controlMask=1;bool control=true;uint64_t messageRevision=0;
 std::function<void(int)> showMessage;
 bool presentationEffect(int op,const std::vector<int>& a){switch(op){
  case 16:case 73:message=a.at(0);++messageRevision;if(showMessage)showMessage(message);break;
  case 24:cameraMode=1;break;case 25:cameraMode=2;cameraObject=a.at(0);break;case 26:cameraMode=3;cameraX=a.at(0);cameraZ=a.at(1);break;
  case 81:movie=uint8_t(a.at(0));break;
  case 27:controlMask=a.at(0);control=controlMask!=0;break;case 38:winner=a.at(0);break;default:return false;
 }return true;}
 void resetPresentation(){movie=message=winner=cameraObject=-1;cameraX=cameraZ=cameraMode=0;controlMask=1;control=true;messageRevision=0;}
};
void missionPresentationTests(){int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};MissionPresentation p;int events=0,last=-1;p.showMessage=[&](int id){++events;last=id;};check(p.control&&p.controlMask==1&&p.message==-1&&p.winner==-1&&!p.cameraMode,"Shared mission presentation starts with the existing Training defaults");check(p.presentationEffect(73,{7})&&p.message==7&&p.messageRevision==1&&events==1&&last==7,"Original reset/show message command emits one presentation event");p.presentationEffect(16,{7});check(p.messageRevision==2&&events==2,"Repeated same-message commands remain distinct original dialogue events");check(p.presentationEffect(25,{30})&&p.cameraMode==2&&p.cameraObject==30,"Shared named camera focus retains the original reference");check(p.presentationEffect(26,{107,112})&&p.cameraMode==3&&p.cameraX==107&&p.cameraZ==112,"Shared ground camera focus retains literal source coordinates");check(p.presentationEffect(24,{})&&p.cameraMode==1,"Player camera follow remains its own native mode");check(p.presentationEffect(27,{0})&&!p.control&&!p.controlMask,"Original zero control mask blocks mission input");check(p.presentationEffect(27,{1})&&p.control&&p.controlMask==1,"Original control restoration uses the same shared state");check(p.presentationEffect(38,{1})&&p.winner==1,"Mission winner presentation retains the original player id");const auto revision=p.messageRevision;check(!p.presentationEffect(51,{4})&&!p.presentationEffect(99,{})&&p.messageRevision==revision&&events==2,"World-specific and unknown effects remain owned by the level adapter");p.resetPresentation();check(p.message==-1&&p.winner==-1&&p.cameraObject==-1&&!p.cameraX&&!p.cameraZ&&!p.cameraMode&&p.control&&p.controlMask==1&&!p.messageRevision,"Reset clears all prior level presentation state");p.presentationEffect(73,{2});check(events==3&&last==2&&p.messageRevision==1,"Reset preserves the installed narration callback");std::cout<<checks<<" shared original mission camera, message and control checks passed\n";}
struct TrainingSession : MissionPresentation {
 Components& components;Interactions& interactions;TrainingVM vm;std::array<bool,19> protectedObjects{},highlighted{};std::array<int,19> highlightSequence{};std::array<uint32_t,19> highlightRevision{};
 std::array<bool,9> pulses{};std::array<bool,2> open{},close{};int soundEvents=0;
 WorldSoundSink sound;std::function<std::array<double,3>()> soundPoint;
 TrainingSession(const TrainingProgram& p,Components& c,Interactions& i):components(c),interactions(i),vm(p){
  vm.gone=[&](int ref){return ref<7?!components.pieces.at(ref).active:false;};
  vm.gateNotClosed=[&](int ref){return !(interactions.gates.at(ref-7).flags&16);};vm.switchActive=[&](int ref){return interactions.switches.at(ref-10).on;};
  vm.occupied=[&](int player,int x,int z){if(player!=0)return false;for(size_t i=0;i<interactions.switches.size();i++){const auto& sw=interactions.switches[i];if(sw.x/2==x&&sw.z/2==z)return interactions.occupied(components,int(i));}return interactions.occupiedBucket(components,x,z);};
  vm.tankCount=[&](int player){int n=0;if(player==0)for(const auto& group:components.stacks)if(group.size()>=2&&std::any_of(group.begin(),group.end(),[&](int id){return components.pieces[id].active&&components.pieces[id].kind==3;}))n++;return n;};
  vm.effect=[&](int op,const std::vector<int>& a,int){if(presentationEffect(op,a))return;switch(op){
   case 10:if(a.at(0)<7)components.remove(a[0]);break;
   case 48:open.at(a.at(0)-7)=true;break;case 49:close.at(a.at(0)-7)=true;break;case 50:pulses.at(a.at(0)-10)=true;break;
   case 51:protectedObjects.at(a.at(0))=true;break;case 52:protectedObjects.at(a.at(0))=false;break;case 63:highlighted.at(a.at(0))=true;highlightSequence.at(a.at(0))=a.at(1);highlightRevision.at(a.at(0))++;break;case 64:highlighted.at(a.at(0))=false;break;case 84:{soundEvents++;if(sound&&soundPoint){const auto point=soundPoint();worldSound(sound,a.at(3),a.at(4),point[0],point[1],point[2]);}break;}default:throw std::runtime_error("Unhandled Training effect");}
  };
 }
 void reset(){components.reset();interactions.reset();vm.reset();protectedObjects={};highlighted={};highlightSequence={};highlightRevision={};pulses={};open={};close={};resetPresentation();soundEvents=0;}
 bool editable(int id)const{if(!components.pieces.at(id).active)return false;for(int part:components.stacks.at(components.pieces.at(id).group))if(protectedObjects.at(part))return false;return true;}
 bool stack(int id,int targetGroup=-1){if(!editable(id))return false;const auto& p=components.pieces.at(id);for(size_t i=0;i<components.pieces.size();i++){const auto& target=components.pieces[i];if(target.active&&target.x==p.x&&target.z==p.z&&protectedObjects[i])return false;}return components.stack(id,targetGroup);}
 bool stackContact(int id,int group){if(!editable(id)||group<0||size_t(group)>=components.stacks.size()||components.stacks[group].empty()||!editable(components.stacks[group].back()))return false;return components.stack(id,group,true);}
 void step(int input=0){pulses={};open={};close={};vm.step(input);for(size_t i=0;i<pulses.size();i++)interactions.stepSwitch(int(i),pulses[i]);for(int i=0;i<2;i++)interactions.stepGate(i,open[i],close[i]);}
 // Explicit modernization: advance the normal scheduler silently until it
 // returns control. Keep player observations real; never satisfy objectives.
 int skipCutscene(int limit=20000){
  if(limit<=0||(control&&vm.tick>0)||winner>=0)return 0;
  struct Restore {TrainingSession& s;std::function<void(int)> message;WorldSoundSink sound,interactionSound;~Restore(){s.showMessage=std::move(message);s.sound=std::move(sound);s.interactions.sound=std::move(interactionSound);}} restore{*this,std::move(showMessage),std::move(sound),std::move(interactions.sound)};
  showMessage={};sound={};interactions.sound={};int ticks=0;
  do{step(2);ticks++;}while(!control&&winner<0&&ticks<limit);
  return ticks;
 }
 bool assemble(){reset();for(int id:{1,2}){const auto base=components.pieces[0],part=components.pieces[id];if(!components.move(id,base.x-part.x,base.z-part.z)||!components.stack(id))return false;}return true;}
};
bool missionSkipEvent(const SDL_Event& event,bool active=true){return active&&event.type==SDL_EVENT_KEY_DOWN&&!event.key.repeat&&(event.key.key==SDLK_RETURN||event.key.key==SDLK_KP_ENTER);}
bool trainingSkipEvent(const SDL_Event& event,bool tutorial){return missionSkipEvent(event,tutorial);}
// Requested alternate gesture for a single campaign dialogue advance.
bool missionDialogueAdvanceEvent(const SDL_Event& event,SDL_WindowID window){return (event.type==SDL_EVENT_KEY_DOWN&&!event.key.repeat&&event.key.key==SDLK_SPACE)||(event.type==SDL_EVENT_MOUSE_BUTTON_DOWN&&event.button.button==SDL_BUTTON_LEFT&&event.button.windowID==window);}
void trainingTests(const TrainingProgram& program,Components& components,Interactions& interactions){
 int checks=0;auto check=[&](bool ok,const char* name){checks++;if(!ok)throw std::runtime_error(name);};TrainingSession s(program,components,interactions);
 s.step();check(s.vm.timers[1]==1599&&!s.vm.enabled[83],"Training boot and timer order");check(s.protectedObjects[6]&&s.protectedObjects[10],"Training protected objects");
 const auto sw=interactions.switches[0];components.move(0,sw.x-components.pieces[0].x,sw.z-components.pieces[0].z);s.step();check(!interactions.switches[0].on&&!s.vm.flags[2],"Treads cannot advance Training");
 check(s.assemble(),"Three-part Training assembly");s.step();check(s.vm.flags[1]&&!s.protectedObjects[10]&&s.vm.enabled[83],"Construction enables first switch");
 auto move=[&](int x,int z){check(components.move(0,x-components.pieces[0].x,z-components.pieces[0].z),"Training route placement");s.step();};
 move(3,49);check(s.vm.flags[2]&&interactions.switches[0].on&&s.vm.enabled[101],"First switch advances actual scheduler");
 move(5,29);check(s.vm.flags[3]&&!s.protectedObjects[3],"Second switch releases halftracks");
 move(31,33);check(!s.vm.flags[5],"Sand approach cannot be bypassed");move(23,31);move(31,33);check(s.vm.flags[5]&&interactions.switches[2].on&&!s.protectedObjects[4],"Sand prerequisite advances");
 move(9,7);move(3,3);check(s.vm.flags[8]&&interactions.switches[3].on,"Snow prerequisite advances");
 move(51,3);check(s.vm.flags[10]&&!s.protectedObjects[6]&&interactions.switches[5].on,"Amphibious lesson unlock");
 move(59,19);check(s.vm.flags[11]&&interactions.switches[8].on,"Timed lesson entry");
 for(int i=0;i<740;i++)s.step();check(s.vm.flags[12]&&s.vm.enabled[250]&&interactions.gates[0].position==18,"Timed lesson enables repeatable gate");
 move(59,33);check(s.vm.flags[21],"Gate corridor observed");move(59,37);check(s.vm.flags[13],"Corridor permits second gate action");for(int i=0;i<20;i++)s.step();check(interactions.gates[1].position==18&&interactions.gates[0].position<18,"Gate2 opens and gate1 closes by original actions");
 move(57,57);check(s.vm.flags[14]&&!s.protectedObjects[5]&&interactions.switches[4].on,"Weapon lesson unlock");for(int i=0;i<2141;i++)s.step();check(s.vm.enabled[335],"Final route enabled after narration");
 for(int z:{51,53,55,57})move(35,z);move(35,59);check(s.winner==0&&interactions.switches[7].on,"Full route produces original winner action");
 s.reset();check(s.winner==-1&&components.pieces[0].active&&!interactions.switches[0].on,"Training reset");
 s.step();check(!s.editable(3)&&!s.editable(6),"Protected tracks reject inspection edits");check(s.assemble(),"Timed handoff fixture");s.vm.enabled.assign(356,false);for(int i=250;i<=252;i++)s.vm.enabled[i]=true;
 move(59,19);for(int i=0;i<20;i++)s.step();check(interactions.gates[0].position==18,"Script pulses open occupied timed gate");move(55,19);for(int i=0;i<261;i++)s.step();check(!interactions.switches[8].on&&interactions.gates[0].position==0&&interactions.gates[0].solid,"Scripted timer expiry closes gate");
 components.demo();components.unstack(0);check(components.stacks[0].size()==1&&components.stacks[1].size()==1&&components.stacks[2].size()==1,"Inspection disassembly");components.remove(0);check(!components.pieces[0].active&&components.stacks[0].empty(),"Named component removal");
 std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/training1-triggers.bin",std::ios::binary);std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(f)),{});
 for(int mode=0;mode<7;mode++){auto b=bytes;auto set=[&](int p,int n){for(int j=0;j<4;j++)b[p+j]=uint8_t(uint32_t(n)>>(8*j));};if(mode==0)b.pop_back();if(mode==1)set(4,2);if(mode==2)set(8,357);if(mode==3)set(16,3);if(mode==4)set(20,1000000);if(mode==5)b.push_back(0);if(mode==6)set(28,999);bool rejected=false;try{decodeTraining(b);}catch(const std::exception&){rejected=true;}check(rejected,"Reject malformed Training cache");}
 s.reset();std::cout<<checks<<" native Training progression checks passed\n";
}
void trainingTrace(const TrainingProgram& program,const char* source,const char* target){
 std::ifstream input(source);std::ofstream output(target);if(!input||!output)throw std::runtime_error("Cannot open Training trace paths");TrainingVM vm(program);int count=0,x=0,z=0,keys=0,gate=0,sw=0,goneMask=0;
 vm.tankCount=[&](int player){return player==0?count:0;};vm.occupied=[&](int player,int bx,int bz){return player==0&&count>0&&bx==x&&bz==z;};vm.gateNotClosed=[&](int){return bool(gate);};vm.switchActive=[&](int){return bool(sw);};vm.gone=[&](int ref){return bool(goneMask&(1<<ref));};
 std::vector<std::vector<int>> effects;vm.effect=[&](int op,const std::vector<int>& a,int trigger){std::vector<int> e{trigger,op};e.insert(e.end(),a.begin(),a.end());effects.push_back(e);};
 auto array=[&](const auto& values){output<<'[';bool first=true;for(auto v:values){if(!first)output<<',';first=false;output<<int(v);}output<<']';};
 while(input>>count>>x>>z>>keys>>gate>>sw>>goneMask){effects.clear();vm.step(keys);output<<"{\"flags\":";array(vm.flags);output<<",\"integers\":";array(vm.integers);output<<",\"timers\":";array(vm.timers);output<<",\"running\":";array(vm.running);output<<",\"enabled\":";array(vm.enabled);output<<",\"clock\":"<<vm.clock<<",\"clockRunning\":"<<int(vm.clockRunning)<<",\"effects\":[";bool first=true;for(const auto& e:effects){if(!first)output<<',';first=false;array(e);}output<<"]}\n";}
 if(!input.eof())throw std::runtime_error("Malformed Training trace input");
}

void missionTimerRegisterTests(){
 int checks=0;auto check=[&](bool ok,const char* why){if(!ok)throw std::runtime_error(why);++checks;};const int32_t ticks[]={0,1,19,20,21,-1,-19,-20,-21,32767,32768,65535,65536,INT32_MAX,INT32_MIN},expected[]={0,0,0,1,1,0,0,-1,-1,1638,-1638,0,0,0,0};MissionProgram program;MissionVM vm(program);for(size_t i=0;i<15;i++){check(missionTimerSeconds(ticks[i])==expected[i],"Original timer conversion retains signed truncation and shift wrapping");vm.timers[2]=ticks[i];vm.action({54,false,{2,5}},0);check(vm.integers[5]==expected[i],"Shared opcode54 writes the destination integer register");}vm.timers[2]=40;vm.action({54,false,{258,5}},0);check(vm.integers[5]==2,"Original timer operand uses its low byte");std::cout<<checks<<" shared original timer-register checks passed\n";
}
