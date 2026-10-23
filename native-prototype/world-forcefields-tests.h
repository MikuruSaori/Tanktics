#pragma once
void forcefieldTests(Forcefields& fields,Crane& crane,TankDrive& drive){
 int checks=0;auto check=[&](bool value,const char* label){checks++;if(!value)throw std::runtime_error(label);};auto& p=fields.physics;auto& c=p.c;auto& training=p.training;Scenery scene=c.artwork;fields.install(scene);fields.enabled=true;crane.physics=&p;crane.tutorial=true;training.reset();training.step();fields.sync();
 check(p.protectionShells.size()==5,"Training creates five original protection wrappers");for(int ref:{3,4,5,6,10})check(fields.fields[ref].active,"Original boot protected reference creates its wrapper");
 check(fields.fields[10].obstacle>=0&&p.protectedObstacles.at(fields.fields[10].obstacle),"First switch child loses solidity while wrapped");
 const auto shell=p.box(p.protectionShells.back());check(shell.half.x>1&&shell.half.y>0,"First switch wrapper has solid recovered radius");
 fields.update(scene);bool rendered=true;for(int ref:{3,4,5,6,10}){const auto& sprite=scene.sprites.at(fields.slots[ref]);rendered=rendered&&sprite.width>1&&sprite.height>1&&std::count(sprite.coverage.begin(),sprite.coverage.end(),1)>0;}check(fields.instances().size()==5&&rendered,"All active wrappers render original mesh");
 // Actual post-reveal raster motion, without advancing the protected body.
 const auto origin=fields.fields[3].origin;const auto bounds=p.protectionShells[0].bounds;
 check(fields.yaw[3]==0&&fields.phase[3]==-1,"New shell starts at zero orientation before its first actor update");
 for(int tick=0;tick<9;tick++)fields.step();fields.update(scene);
 check(fields.phase[3]==8&&fields.yaw[3]==((9*193)&4095),"Shell reveal and native yaw advance together");
 const auto first=scene.sprites.at(fields.slots[3]);const int firstKey=fields.cached[3];fields.update(scene);
 check(fields.cached[3]==firstKey&&scene.sprites.at(fields.slots[3]).pixels==first.pixels,"Repeated render without an actor tick retains the cached pose");
 fields.step();fields.update(scene);const auto second=scene.sprites.at(fields.slots[3]);
 check(fields.phase[3]==8&&fields.yaw[3]==1930&&fields.cached[3]!=firstKey,"Shell keeps rotating after its reveal completes");
 check(first.width!=second.width||first.height!=second.height||first.pixels!=second.pixels||first.coverage!=second.coverage,"Post-reveal rotation changes actual shell artwork");
 bool chromeTurns=false;for(int vertex=0;vertex<int(fields.normals.size());vertex++)chromeTurns|=fields.chromeUV(vertex,fields.fields[3].scale,0)!=fields.chromeUV(vertex,fields.fields[3].scale,1024);
 check(chromeTurns,"Chrome normal bearings rotate with the shell geometry");
 check(fields.fields[3].origin.x==origin.x&&fields.fields[3].origin.y==origin.y&&fields.fields[3].origin.z==origin.z&&p.protectionShells[0].bounds==bounds,"Animation retains protection origin and collision bounds");
 const int savedYaw=fields.yaw[3];for(int tick=0;tick<4096;tick++)fields.step();check(fields.yaw[3]==savedYaw,"Native yaw wraps through a full4096-update cycle without drift");
 const auto protectedPosition=p.position(3);p.states[3].moving=true;p.states[3].velocity={1,1,1};p.step();check((p.position(3)-protectedPosition).dot(p.position(3)-protectedPosition)==0,"Protected child does not independently simulate");
 // Exercise the real grab/attraction/drop/contact path rather than debug assembly.
 training.control=true;
 for(int id:{1,2}){
  c.updateMeshImages(scene);auto source=cranePixel(c,id);crane.pointer(source[0],source[1]);check(crane.grab(id),"Initial unprotected part is grabbable during Training");for(int tick=0;tick<16;tick++)crane.step();c.updateMeshImages(scene);auto target=cranePixel(c,0);crane.pointer(target[0],target[1]);check(crane.release(),"Training mouse-path release succeeds");for(int tick=0;tick<200&&crane.falling>=0;tick++)crane.step();
 }
 check(c.stacks[0]==std::vector<int>({0,1,2}),"Crane contact assembly builds first Training tank");check(!drive.freeAt(0,3,49),"Active first-button forcefield blocks tank navigation");training.step();fields.sync();check(training.vm.flags[1]&&!fields.fields[10].active&&p.protectionShells.size()==4,"Actual construction releases first switch wrapper");check(drive.freeAt(0,3,49),"Released first button is reachable by the completed tank");
 const auto& sw=training.interactions.switches[0];const auto root=c.pieces[0];check(c.move(0,sw.x-root.x,sw.z-root.z),"First switch progression placement fixture");training.step();check(training.vm.flags[2]&&training.interactions.switches[0].on,"Released first switch advances tutorial scheduler");
 training.protectedObjects[3]=false;fields.sync();check(!fields.fields[3].active&&!p.protectedParts[3],"Part release restores child collision");training.reset();training.step();fields.sync();check(p.protectionShells.size()==5&&fields.fields[3].active,"Reset restores boot forcefields");
 check(fields.yaw[3]==0&&fields.phase[3]==-1,"Recreated shell resets orientation and reveal state");
 fields.enabled=false;fields.sync();check(p.protectionShells.empty()&&p.protectedObstacles.empty()&&fields.instances().empty(),"Isolated modes leave protection disabled");
 fields.clear();check(std::all_of(fields.yaw.begin(),fields.yaw.end(),[](int angle){return angle==0;}),"Clearing protection clears shell animation state");training.reset();crane.reset();crane.physics=nullptr;crane.tutorial=false;
 // Verify the actual ARGB scenery compositor against every original palette
 // blend pair, including duplicate RGB indices and covered source black.
 Scenery blendScene;ScenerySprite sprite{256,256,std::vector<uint8_t>(65536),std::vector<uint8_t>(65536,1),&fields.blend};std::vector<uint32_t> pixels(W*H,0);std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/training1.bin",std::ios::binary);const auto world=decode(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{}));for(int fg=0;fg<256;fg++)for(int bg=0;bg<256;bg++){sprite.pixels[fg*256+bg]=fields.shade[24*256+fg];pixels[fg*W+bg]=world.palette[bg];}blendScene.sprites.push_back(sprite);blendScene.instances.push_back({0,0,0});sceneryFrame(blendScene,world.palette,0,0,pixels.data(),W*4);for(int fg=0;fg<256;fg++)for(int bg=0;bg<256;bg++)check(pixels[fg*W+bg]==world.palette[fields.blend[(fields.shade[24*256+fg]<<8)|bg]],"Original forcefield palette blend pair");
 std::cout<<checks<<" native forcefield checks passed\n";
}
