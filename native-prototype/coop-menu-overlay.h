#pragma once
#include "coop-lan-lobby.h"
#include <array>
#include <filesystem>
#include <fstream>
#include <map>
#include "frame-presentation.h"
#include "menu-button-art.h"
#ifdef TANKTICS_COOP_INVITES
#include "coop-invite-client.h"
#endif

class CoopMenuOverlay {
public:
    enum class Action { None, Host, Join, SplitScreen };
    static constexpr uint16_t Port=CoopLanDiscovery::CampaignPort;
    bool active()const{return page_!=Page::Closed;}
    bool online()const{return online_;}
    uint16_t joinPort()const{return joinPort_;}
    std::string lobbyName()const{return displayName();}
    const std::string& inviteCode()const{return roomInvite_;}
    std::shared_ptr<CoopLanSession> takeSession(){return std::exchange(session_,{});}
    bool sessionEnded(const std::shared_ptr<CoopLanSession>& session,bool host){
        if(page_==Page::Launching&&
           lobby_.resume(session,host,online_?0:Port,content(),displayName())){
            level_=lobby_.level();
            pickingLobbyLevel_=false;
            show(host?Page::HostLobby:Page::GuestLobby);
            return true;
        }
        cancelInvite();
        if(page_==Page::Launching)show(Page::Closed);
        return false;
    }
    void scan(){
        if(page_==Page::Join)discovery_.scan();
#ifdef TANKTICS_COOP_INVITES
        if(page_==Page::Join&&!lostNotice_){
            if(!onlineBrowser_&&!onlineGames_.loaded&&inviteOrigin()){
                try{onlineBrowser_=std::make_unique<CoopInviteBrowser>(inviteClient(),CoopLanSession::ProtocolVersion);}
                catch(const std::exception& error){onlineGames_.error=error.what();onlineGames_.loaded=true;}
            }
            if(onlineBrowser_&&pressed_<0){
                onlineGames_=onlineBrowser_->snapshot();
            }
        }
#endif
        if(page_==Page::Join&&pressed_<0)refreshJoinRooms();
        if(page_!=Page::HostLobby&&page_!=Page::GuestLobby&&!pickingLobbyLevel_)return;
        lobby_.poll(SDL_GetTicks());
        if(lobby_.localHost()&&lobby_.occupied()&&inviteConnecting_){
            cancelInvite();
            lobby_.publicInvite({});
            reopenPublicInvite_=true;
        }
#ifdef TANKTICS_COOP_INVITES
        if(page_==Page::HostLobby&&reopenPublicInvite_&&lobby_.localSeatAvailable()&&
           inviteConnection_&&inviteConnection_->finished()){
            reopenPublicInvite_=false;
            beginInvite(true);
        }
#endif
        if(page_==Page::GuestLobby&&lobby_.occupied())fallbackInvite_.clear();
        if(inviteConnecting_&&!pollInvite()&&!lobby_.localHost())return;
        if(lobby_.ended()){
            const bool host=page_==Page::HostLobby||pickingLobbyLevel_;
#ifdef TANKTICS_COOP_INVITES
            if(!host&&!fallbackInvite_.empty()){
                enteredInvite_=std::exchange(fallbackInvite_,{});
                lobby_.close();
                beginInvite(false);
                return;
            }
#endif
            pickingLobbyLevel_=false;
            cancelInvite();
            if(host)show(Page::Name);
            else showJoin();
            error_="The lobby closed";
            return;
        }
        if(auto started=lobby_.takeStarted()){
            action_=page_==Page::HostLobby?Action::Host:Action::Join;
            level_=started->level();
#ifdef TANKTICS_COOP_INVITES
            if(online_&&action_==Action::Host)
                started->recoverConnectedHost([invite=inviteConnection_]{return invite->replaceGuest();});
#endif
            session_=std::move(started);
            close();
            show(Page::Launching);
        }
    }
    const CoopLanSession::ContentId& content(){
        if(!content_)content_=contentId(std::filesystem::path(SDL_GetBasePath())/"world-assets");
        return *content_;
    }
    Action takeAction(){return std::exchange(action_,Action::None);}
    int level()const{return level_;}
    const std::string& address()const{return address_;}

    // Compatibility fingerprint over shared gameplay tables. Stable ordering
    // and filename delimiters make the packaged and desktop layouts comparable.
    static std::array<uint8_t,32> contentId(const std::filesystem::path& directory){
        std::vector<std::filesystem::path> files;
        for(const auto& entry:std::filesystem::directory_iterator(directory)){
            const auto name=entry.path().filename().string();
            if(entry.is_regular_file()&&entry.path().extension()==".bin"&&
               (name.find("-content-")!=std::string::npos||name.rfind("shared-",0)==0||
                name.find("-structure-poses.bin")!=std::string::npos))files.push_back(entry.path());
        }
        if(files.empty())throw std::runtime_error("Campaign data was not found");
        std::sort(files.begin(),files.end());
        uint64_t hash=14695981039346656037ULL;
        const auto add=[&](uint8_t byte){hash=(hash^byte)*1099511628211ULL;};
        for(const auto& file:files){
            std::ifstream input(file,std::ios::binary);
            if(!input)throw std::runtime_error("Could not read campaign data");
            for(char c:file.filename().string())add(uint8_t(c));
            add(0);
            const auto size=std::filesystem::file_size(file);
            for(unsigned i=0;i<8;i++)add(uint8_t(uint64_t(size)>>(i*8)));
            std::array<char,16384> buffer{};
            while(input.read(buffer.data(),buffer.size())||input.gcount()){
                for(std::streamsize i=0;i<input.gcount();++i)add(uint8_t(buffer[size_t(i)]));
            }
            if(!input.eof()||input.bad())throw std::runtime_error("Could not read campaign data");
        }
        std::array<uint8_t,32> out{};
        for(unsigned i=0;i<8;i++)out[i]=uint8_t(hash>>(i*8));
        return out;
    }

    static constexpr int EntryId=900;
    static constexpr SDL_Rect entry(){return {44,361,118,43};}
    template<class Menu>
    static auto buttonArt(Menu& menu,int id,const SDL_Rect& box){
        auto widget=menu.makeOptionButton(id,box.x,box.y,box.w,box.h);
        // Palette-matched with the solid blue face of the original Campaign buttons.
        const auto face=menu.optionColor(0,64,112);
        for(auto& frame:widget.frames)
            for(int y=10;y<box.h-10;++y)
                std::fill_n(frame.begin()+y*box.w+10,box.w-20,face);
        return widget;
    }
    void open(bool controller=false){controllerFocus_=controller;online_=false;splitScreen_=false;show(Page::Choose);}
    int focusedCommand()const{const auto controls=buttons();return focus_>=0&&focus_<int(controls.size())?controls[focus_].command:-1;}
    void connectionLost(){
        showJoin();
        lostNotice_=true;
    }

    template<class Menu>
    bool event(const SDL_Event& event,SDL_Window* window,SDL_Renderer* renderer,Menu& menu,bool available){
        if(!available&&active())close(window);
        if(!available||!active()||event.type==SDL_EVENT_QUIT)return false;
        auto controls=buttons();
        if(controls.empty())return true;
        const auto changeFocus=[&](int next){
            if(next!=focus_&&next>=0&&menu.sound)menu.sound(3);
            focus_=next;
        };
        const auto press=[&](int index){
            if(index<0||index>=int(controls.size())||pressed_>=0)return;
            pressed_=index;
            if(menu.sound)menu.sound(0);
        };
        const auto release=[&](int index){
            const int started=std::exchange(pressed_,-1);
            if(started<0)return;
            if(menu.sound)menu.sound(1);
            if(started==index&&index<int(controls.size())){
                menu.coopButtonFeedback();
                activate(controls[index].command,window);
            }
        };
        if(editing_&&event.type==SDL_EVENT_TEXT_INPUT){
            appendField(event.text.text);
            return true;
        }
        if(event.type==SDL_EVENT_KEY_DOWN&&editing_){
            auto& value=fieldValue(editingField_);
            if(event.key.key==SDLK_BACKSPACE&&!value.empty())value.pop_back();
            else if(event.key.key==SDLK_V&&(event.key.mod&SDL_KMOD_CTRL)){
                const std::unique_ptr<char,decltype(&SDL_free)> copied(SDL_GetClipboardText(),SDL_free);
                if(copied)appendField(copied.get());
            }
            else if(event.key.key==SDLK_RETURN||event.key.key==SDLK_KP_ENTER||event.key.key==SDLK_ESCAPE)stopEditing(window);
            return true;
        }
        if(event.type==SDL_EVENT_WINDOW_FOCUS_LOST){pressed_=-1;return true;}
        if(event.type==SDL_EVENT_MOUSE_MOTION||event.type==SDL_EVENT_MOUSE_BUTTON_DOWN||event.type==SDL_EVENT_MOUSE_BUTTON_UP){
            const bool motion=event.type==SDL_EVENT_MOUSE_MOTION;
            if(!motion&&event.button.button!=SDL_BUTTON_LEFT)return true;
            controllerFocus_=false;
            float x=0,y=0;
            if(!SDL_RenderCoordinatesFromWindow(renderer,motion?event.motion.x:event.button.x,
                 motion?event.motion.y:event.button.y,&x,&y))return true;
            menu.mx=int(x);menu.my=int(y);
            int index=-1;
            for(size_t i=0;i<controls.size();++i){
                const auto& d=controls[i].box;
                if(x>=d.x&&x<d.x+d.w&&y>=d.y&&y<d.y+d.h){index=int(i);break;}
            }
            changeFocus(index);
            if(event.type==SDL_EVENT_MOUSE_BUTTON_DOWN)press(index);
            else if(event.type==SDL_EVENT_MOUSE_BUTTON_UP)release(index);
            return true;
        }
        const bool key=event.type==SDL_EVENT_KEY_DOWN||event.type==SDL_EVENT_KEY_UP;
        const bool pad=event.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN||event.type==SDL_EVENT_GAMEPAD_BUTTON_UP;
        const bool stick=event.type==SDL_EVENT_GAMEPAD_AXIS_MOTION&&std::abs(int(event.gaxis.value))>8192;
        const bool focusStarted=(pad||stick)&&!controllerFocus_;
        if(focusStarted){controllerFocus_=true;pressed_=-1;changeFocus(0);}
        if(!key&&!pad)return true;
        const bool down=event.type==SDL_EVENT_KEY_DOWN||event.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN;
        const int input=key?int(event.key.key):int(event.gbutton.button);
        const bool cancel=key?input==SDLK_ESCAPE:input==SDL_GAMEPAD_BUTTON_EAST;
        const bool confirm=key?(input==SDLK_RETURN||input==SDLK_KP_ENTER):input==SDL_GAMEPAD_BUTTON_SOUTH;
        if(cancel||confirm){
            if(cancel)changeFocus(int(controls.size())-1);
            else if(focus_<0)changeFocus(0);
            if(down)press(focus_);else release(focus_);
            return true;
        }
        if(down){
            const bool left=key?input==SDLK_LEFT:input==SDL_GAMEPAD_BUTTON_DPAD_LEFT;
            const bool right=key?input==SDLK_RIGHT:input==SDL_GAMEPAD_BUTTON_DPAD_RIGHT;
            const bool up=key?input==SDLK_UP:input==SDL_GAMEPAD_BUTTON_DPAD_UP;
            const bool down=key?input==SDLK_DOWN:input==SDL_GAMEPAD_BUTTON_DPAD_DOWN;
            if((left||right||up||down)&&!focusStarted){
                pressed_=-1;
                changeFocus(direction(controls,int(right)-int(left),int(down)-int(up)));
            }
        }
        return true;
    }

    template<class Menu>
    void compose(Menu& menu,std::vector<uint8_t>& pixels){
        if(!active()){
            const auto d=entry();
            menu.optionButtonText(pixels,EntryId,"Co-op",d.x+d.w/2,d.y+(d.h-14)/2,d.w-12,14);
            return;
        }
        if(backdrop_.empty())backdrop_=menu.makeOptionsBackdrop();
        const auto blue=backdrop_[200*640+40];
        pixels=backdrop_;
        if(page_==Page::Levels){
            auto& art=campaignBackdrops_[era_];
            if(art.empty()){
                const auto& title=levelLayout(era_)[0];
                const auto folder=menu.assetRoot/("screen-"+std::to_string(era_+3));
                art=menu.read(folder/"base.idx",640*480);
                // Clear the unused side recesses, including the lower Save and Load bevels.
                const auto blue=art[240*640+320];
                for(int y=235;y<=413;++y){
                    const int leftEnd=y<324?203:250;
                    const int rightStart=y<324?436:388;
                    std::fill(art.begin()+y*640+42,art.begin()+y*640+leftEnd,blue);
                    std::fill(art.begin()+y*640+rightStart,art.begin()+y*640+601,blue);
                }
                const auto icon=menu.read(folder/("widget_"+std::to_string(title.id)+"_0.idx"),
                                          title.w*title.h);
                menu.blit(art,icon,title.x,title.y,title.w,title.h,false);
            }
            pixels=art;
        }else{
            const auto& emblem=menu.widget(20);
            menu.blit(pixels,emblem.frames[menu.emblem],emblem.d.x,emblem.d.y,emblem.d.w,emblem.d.h,false);
        }
        const auto& footer=menu.widget(332);
        menu.blit(pixels,footer.frames[0],footer.d.x,footer.d.y,footer.d.w,footer.d.h,true);
        const auto status=lobby_.status();
        const auto controls=buttons();
        const auto progress=menu.campaignSave(u"");
        for(size_t i=0;i<controls.size();++i){
            const auto& control=controls[i];const auto& d=control.box;
            const bool pressed=int(i)==pressed_&&int(i)==focus_;
            const bool hovered=int(i)==focus_&&!pressed;
            const int frame=pressed?2:hovered?1:0;
            if(control.command==NameField||control.command==InviteField||control.command==HostCodeField){
                // Keep the native save field's inset and focus art while widening the text well.
                constexpr int sourceWidth=256,sourceHeight=20,edge=8;
                auto& art=assets_[10000000+d.w*512+d.h];
                if(art[0].empty()){
                    for(int f=0;f<3;++f){
                        const auto source=menu.read(menu.assetRoot/"screen-9"/
                            ("widget_131_"+std::to_string(f)+".idx"),sourceWidth*sourceHeight);
                        art[f].resize(size_t(d.w)*d.h);
                        const auto sourcePixel=[](int offset,int length,int sourceLength){
                            if(offset<edge)return offset;
                            if(offset>=length-edge)return sourceLength-(length-offset);
                            return edge+(offset-edge)*(sourceLength-2*edge)/(length-2*edge);
                        };
                        for(int y=0;y<d.h;++y)for(int x=0;x<d.w;++x)
                            art[f][size_t(y)*d.w+x]=source[size_t(sourcePixel(y,d.h,sourceHeight))*sourceWidth+
                                sourcePixel(x,d.w,sourceWidth)];
                    }
                    trimUpperCorners(art,menu.palette,d,blue);
                }
                const bool editing=editing_&&editingField_==control.command;
                menu.blit(pixels,art[editing?2:0],d.x,d.y,d.w,d.h,true);
                if(hovered&&!editing)menu.blit(pixels,art[1],d.x,d.y,d.w,d.h,false);
                const auto& value=fieldValue(control.command);
                const auto name=editing?value+"*":control.command==NameField?displayName():
                    value.empty()?control.command==HostCodeField?"Public (no code)":"Invite code":value;
                auto label=std::u16string(name.begin(),name.end());
                const int font=editing||hovered?1:0;
                const SDL_Rect textBox{d.x+12,d.y,d.w-24,d.h};
                while(menu.saveTextWidth(label,font)>textBox.w){
                    if(editing)label.erase(label.begin());
                    else label.pop_back();
                }
                menu.drawSaveLabel(pixels,label,font,textBox);
            }else if(control.asset){
                const bool level=page_==Page::Levels&&control.command!=Back;
                const bool era=page_==Page::Eras&&control.command!=Back;
                const int lobbyCompletion=level&&pickingLobbyLevel_?
                    lobby_.rules().completionColor(uint8_t(era_*6+control.command)):0;
                const int completion=level?(lobbyCompletion?lobbyCompletion:progress.completionColor(era_,control.command)):
                    era?progress.completionColor(control.command):0;
                const int key=control.screen*100+control.asset+completion*10000;
                auto& art=assets_[key];
                if(art[0].empty()){
                    const auto folder=menu.assetRoot/("screen-"+std::to_string(control.screen));
                    for(int f=0;f<3;++f){
                        const std::array<int,3> availableLevelFrames{completion?0:4,1,5};
                        const int sourceFrame=level?availableLevelFrames[f]:f;
                        art[f]=menu.read(folder/("widget_"+std::to_string(control.asset)+"_"+
                             std::to_string(sourceFrame)+".idx"),size_t(d.w)*d.h);
                    }
                    if(control.asset==302){
                        std::vector<std::vector<uint8_t>> frames(art.begin(),art.end());
                        MenuButtonArt::normalizeX(frames,menu.palette,blue);
                        std::move(frames.begin(),frames.end(),art.begin());
                    }
                    if(control.command==Back&&control.screen==1)
                        trimUpperCorners(art,menu.palette,d,0,false);
                    if(completion==2&&level){
                        std::vector<std::vector<uint8_t>> frames(art.begin(),art.end());
                        MenuButtonArt::toughCompletion(frames,menu.palette);
                        art[0]=std::move(frames[0]);
                    }else if(completion&&era){
                        std::vector<std::vector<uint8_t>> frames(art.begin(),art.end());
                        MenuButtonArt::completedOutline(frames,menu.palette,
                            completion==2?MenuButtonArt::nearest(menu.palette,255,144,0):209);
                        art[0]=std::move(frames[0]);
                    }
                }
                menu.blit(pixels,art[pressed?2:0],d.x,d.y,d.w,d.h,false);
                if(hovered)menu.blit(pixels,art[1],d.x,d.y,d.w,d.h,false);
                if(control.command!=Back&&page_==Page::Eras)
                    menu.optionText(pixels,control.label,d.x+d.w/2,d.y+d.h+4,d.w+14,15);
            }else{
                auto& art=buttons_[d.w*512+d.h];
                if(art[0].empty()){
                    const auto native=buttonArt(menu,0,d);
                    for(int f=0;f<3;f++)art[f]=native.frames[f];
                    trimUpperCorners(art,menu.palette,d,blue);
                }
                menu.blit(pixels,art[frame],d.x,d.y,d.w,d.h,false);
                const int labelX=d.x+d.w/2+(pressed?1:0);
                const int labelY=d.y+(pressed?1:0);
                if(control.detail.empty())
                    menu.optionText(pixels,control.label,labelX,labelY+(d.h-19)/2,d.w-14,19);
                else{
                    const int textTop=labelY+(d.h-36)/2;
                    menu.optionText(pixels,control.label,labelX,textTop,d.w-24,17);
                    menu.optionText(pixels,control.detail,labelX,textTop+22,d.w-24,14);
                }
            }
        }
        std::string footerText="Co-op";
        if(page_==Page::Launching)menu.optionText(pixels,"Launching",320,225,400,23);
        if(focus_>=0&&focus_<int(controls.size())&&!controls[focus_].label.empty())footerText=controls[focus_].label;
        if(page_==Page::Eras&&focus_<0)footerText="Choose an era";
        if(page_==Page::Levels&&focus_<0)footerText=eraName(era_);
        if(page_==Page::Name&&focus_<0)footerText="Host co-op";
        if(page_==Page::Join&&lostNotice_)
            menu.optionText(pixels,"Connection lost",320,210,405,20);
        else if(page_==Page::Join&&joinRooms_.empty()){
#ifdef TANKTICS_COOP_INVITES
            if(inviteOrigin())
                menu.optionText(pixels,onlineGames_.loaded?"No lobbies found":"Finding lobbies",320,216,370,19);
            else
#endif
                menu.optionText(pixels,"Finding local lobbies",320,216,370,19);
        }
        if(page_==Page::HostLobby||page_==Page::GuestLobby){
            const bool host=page_==Page::HostLobby;
            if(focus_<0)footerText=host?displayName():joinedName_;
            if(lobby_.occupied()){
                const int otherPlayer=host?1:0;
                menu.optionText(pixels,"Player "+std::to_string(otherPlayer+1)+
                    platformCaption(lobby_.playerPlatform(otherPlayer)),320,208,450,20);
            }else{
                const bool connecting=!host||(!lobby_.localHost()&&inviteConnecting_&&roomInvite_.empty());
                menu.optionText(pixels,connecting?"Connecting":"Waiting for Player Two",320,208,450,20);
            }
            if(host&&lobby_.occupied())
                menu.optionText(pixels,status.guestReady?"Ready":"Waiting for Player 2 to ready up",320,240,420,15);
            else if(host&&!hostCode_.empty()&&!roomInvite_.empty())
                menu.optionText(pixels,"Invite code "+roomInvite_,320,237,300,16);
            if(status.counting)menu.optionText(pixels,"Starting in "+std::to_string((status.remainingMs+999)/1000),320,282,300,18);
            else if(!host&&lobby_.occupied()){
                menu.optionText(pixels,levelName(lobby_.level()),232,276,250,18);
                menu.optionText(pixels,lobby_.rules().tough?"Tough Game":"Normal Game",454,276,190,18);
            }
        }
        if(!error_.empty())menu.optionText(pixels,error_,320,358,405,14);
        menu.optionText(pixels,footerText,323,435,395,22);
    }

    template<class Menu>
    void drawLaunch(Menu& menu, SDL_Renderer* renderer, SDL_Texture* texture, std::vector<uint8_t>& rgba){
        if(!launchReady_){
            std::vector<uint8_t> indexed;
            compose(menu,indexed);
            for(size_t i=0;i<indexed.size();++i){
                for(size_t c=0;c<3;++c)rgba[i*4+c]=menu.palette[indexed[i]*3+c];
                rgba[i*4+3]=255;
            }
            if(!SDL_UpdateTexture(texture,nullptr,rgba.data(),640*4))throw std::runtime_error(SDL_GetError());
            launchReady_=true;
        }
        int width=0,height=0;
        SDL_RendererLogicalPresentation presentation{};
        if(!SDL_GetRenderLogicalPresentation(renderer,&width,&height,&presentation)||
           !SDL_SetRenderLogicalPresentation(renderer,640,480,SDL_LOGICAL_PRESENTATION_LETTERBOX))
            throw std::runtime_error(SDL_GetError());
        SDL_SetRenderDrawColor(renderer,0,0,0,255);
        const bool shown=SDL_RenderClear(renderer)&&SDL_RenderTexture(renderer,texture,nullptr,nullptr)&&
                         tanktics::present60(renderer);
        const bool restored=SDL_SetRenderLogicalPresentation(renderer,width,height,presentation);
        if(!shown||!restored)throw std::runtime_error(SDL_GetError());
    }

private:
    enum class Page {Closed,Choose,Eras,Levels,Name,Join,HostLobby,GuestLobby,Launching};
    struct Button {SDL_Rect box;int command;std::string label;int screen=0,asset=0;std::string detail;};
    static void trimUpperCorners(std::array<std::vector<uint8_t>,3>& frames,
                                 const std::vector<uint8_t>& palette,SDL_Rect box,
                                 uint8_t fill,bool right=true){
        for(int y=0;y<std::min(14,box.h/2);++y){
            const auto row=static_cast<size_t>(y)*box.w;
            int first=box.w,last=-1;
            for(int x=0;x<box.w;++x){
                const int color=frames[0][row+x]*3;
                if(palette[color]>16&&palette[color]>2*palette[color+1]&&palette[color]>2*palette[color+2]){
                    first=std::min(first,x);
                    last=x;
                }
            }
            if(last<0)continue;
            for(auto& frame:frames){
                std::fill_n(frame.begin()+row,first,fill);
                if(right)std::fill(frame.begin()+row+last+1,frame.begin()+row+box.w,fill);
            }
        }
    }
    static constexpr int Back=99,LobbyAction=98,NameField=97,MakeRoom=96,ChooseLevel=95,Dismiss=94,Difficulty=90,
                         InviteField=93,UseInvite=92,HostCodeField=89,PreviousPage=88,NextPage=87;
    static decltype(screen3Defs)& levelLayout(int era){
        constexpr decltype(screen3Defs)* layouts[]{&screen3Defs,&screen4Defs,&screen5Defs,&screen6Defs};
        return *layouts[era];
    }
    static std::string eraName(int era){
        constexpr const char* names[]{"Stone Age","Medieval","Industrial","Future"};
        return names[era];
    }
    static std::string levelName(int level){return eraName(level/6)+" "+std::to_string(level%6+1);}
    static const char* platformCaption(uint8_t platform){return platform==1?" - PC":platform==2?" - Mobile":"";}
    std::string displayName()const{return name_.empty()?"Tanktics Lobby":name_;}
    std::vector<Button> buttons()const{
        std::vector<Button> out;
        if(page_==Page::Closed||page_==Page::Launching)return out;
        if(page_==Page::Choose){
#ifndef __ANDROID__
            out.push_back({{221,171,198,40},2,"Split-Screen"});
#endif
            out.push_back({{105,221,198,50},0,"Host"});
            out.push_back({{337,221,198,50},1,"Join"});
        }else if(page_==Page::Eras){
            for(int i=0;i<4;++i)out.push_back({{72+i*132,183,100,101},i,eraName(i),1,11+i});
        }else if(page_==Page::Levels){
            const auto& layout=levelLayout(era_);
            const int first=41+era_*10,screen=era_+3;
            for(int i=0;i<6;++i){
                const auto& d=*std::find_if(std::begin(layout),std::end(layout),[&](const Def& entry){return entry.id==first+i;});
                out.push_back({{d.x,d.y,d.w,d.h},i,levelName(era_*6+i),screen,d.id});
            }
            const auto& back=*std::find_if(std::begin(layout),std::end(layout),[&](const Def& entry){return entry.id==first+6;});
            out.push_back({{back.x,back.y,back.w,back.h},Back,"Back",screen,back.id});
            return out;
        }else if(page_==Page::Name){
            const bool codes=inviteOrigin()!=nullptr;
            const int firstRow=codes?184:190,rowHeight=codes?32:40,rowStep=codes?38:54;
            out.push_back({{139,firstRow,362,rowHeight},NameField,"Edit lobby name"});
            out.push_back({{139,firstRow+rowStep,192,rowHeight},ChooseLevel,level_<0?"Select level":levelName(level_)});
            out.push_back({{343,firstRow+rowStep,158,rowHeight},Difficulty,setupTough_?"Tough Game":"Normal Game"});
            if(codes)out.push_back({{139,firstRow+2*rowStep,362,rowHeight},HostCodeField,"Invite code (optional)"});
            if(level_>=0)out.push_back({{205,firstRow+(codes?3:2)*rowStep,230,rowHeight},MakeRoom,"Create lobby"});
        }else if(page_==Page::Join){
            if(lostNotice_){
                out.push_back({{224,268,192,42},Dismiss,"Dismiss"});
                return out;
            }
            const auto first=joinPage_*JoinPageSize;
            for(size_t i=first;i<std::min(first+JoinPageSize,joinRooms_.size());++i){
                    const auto& game=joinRooms_[i];
                    out.push_back({{104,174+int(i-first)*61,432,54},int(i),game.name,0,0,
                        levelName(game.level)+(game.tough?"  -  Tough Game":"  -  Normal Game")});
            }
            if(joinPage_>0)out.push_back({{133,294,128,22},PreviousPage,"Previous"});
            if(first+JoinPageSize<joinRooms_.size())out.push_back({{379,294,128,22},NextPage,"Next"});
            if(inviteOrigin()){
                out.push_back({{104,321,233,29},InviteField,"Enter invite code"});
                out.push_back({{351,321,185,29},UseInvite,"Join by code"});
            }
        }else if(page_==Page::HostLobby||page_==Page::GuestLobby){
            const auto status=lobby_.status();
            if(page_==Page::HostLobby&&!status.counting){
                out.push_back({{106,261,248,34},ChooseLevel,levelName(lobby_.level())});
                out.push_back({{366,261,168,34},Difficulty,lobby_.rules().tough?"Tough Game":"Normal Game"});
            }
            if(page_==Page::HostLobby&&status.guestReady)
                out.push_back({{206,307,228,44},LobbyAction,status.counting?"Cancel start":"Start game"});
            if(page_==Page::GuestLobby&&lobby_.occupied())
                out.push_back({{206,307,228,44},LobbyAction,status.guestReady?"Unready":"Ready"});
        }
        constexpr int backTop=356;
        const bool crowded=!error_.empty()||std::any_of(out.begin(),out.end(),[](const Button& button){
            return button.box.y+button.box.h+5>backTop;
        });
        if(crowded){
            out.push_back({{300,error_.empty()?370:374,40,40},Back,"Back",21,302});
        }else{
            const auto& back=*std::find_if(std::begin(screen1Defs),std::end(screen1Defs),
                [](const Def& entry){return entry.id==18;});
            out.push_back({{(640-back.w)/2,backTop,back.w,back.h},Back,"Back",1,back.id});
        }
        return out;
    }
    int direction(const std::vector<Button>& controls,int dx,int dy)const{
        if(focus_<0||focus_>=int(controls.size()))return 0;
        if(page_==Page::Choose&&controls[focus_].command==Back&&dy<0){
            const auto join=std::find_if(controls.begin(),controls.end(),[](const Button& button){return button.command==1;});
            if(join!=controls.end())return int(join-controls.begin());
        }
        const auto& origin=controls[focus_].box;
        int best=focus_;
        std::pair<int,int> bestDistance{INT_MAX,INT_MAX};
        for(int index=0;index<int(controls.size());++index){
            const auto& box=controls[index].box;
            const int x=box.x+box.w/2-origin.x-origin.w/2;
            const int y=box.y+box.h/2-origin.y-origin.h/2;
            const int forward=x*dx+y*dy;
            if(forward<=0)continue;
            const int side=dx?std::abs(y):std::abs(x);
            const bool sameRow=dx&&side==0;
            const auto distance=page_==Page::Choose&&dy?std::pair{forward,side}:std::pair{dx&&!sameRow?1:0,forward*forward+4*side*side};
            if(distance<bestDistance){best=index;bestDistance=distance;}
        }
        return best;
    }
    void startEditing(SDL_Window* window,int field){editingField_=field;editing_=true;SDL_StartTextInput(window);}
    void stopEditing(SDL_Window* window){if(editing_&&window)SDL_StopTextInput(window);editing_=false;editingField_=-1;}
    std::string& fieldValue(int field){
        if(field==HostCodeField)return hostCode_;
        return field==InviteField?enteredInvite_:name_;
    }
    void appendField(const char* input){
        const bool invite=editingField_!=NameField;
        auto& value=fieldValue(editingField_);
        for(const char* p=input;*p&&value.size()<size_t(invite?4:24);++p){
            const auto c=*p;
            if(invite){
                if(c>='a'&&c<='z')value+=char(c-'a'+'A');
                else if((c>='A'&&c<='Z')||(c>='0'&&c<='9'))value+=c;
            }else if(c>=32&&c<=126)value+=c;
        }
    }
    void show(Page page){
#ifdef TANKTICS_COOP_INVITES
        if(page!=Page::Join){onlineBrowser_.reset();onlineGames_={};}
#endif
        if(page!=Page::Join){joinRooms_.clear();joinPage_=0;}
        page_=page;pressed_=-1;error_.clear();lostNotice_=false;launchReady_=false;
        focus_=controllerFocus_&&!buttons().empty()?0:-1;
    }
    void showJoin(){
        show(Page::Join);
        online_=false;
        fallbackInvite_.clear();
        try{if(!discovery_.start(content(),false))error_="Could not search the LAN";}
        catch(const std::exception& error){error_=error.what();}
    }
    void refreshJoinRooms(){
        joinRooms_.clear();
        for(const auto& game:discovery_.games()){
            if(!game.publicInvite.empty()&&std::any_of(joinRooms_.begin(),joinRooms_.end(),
               [&](const JoinRoom& row){return row.invite==game.publicInvite;}))continue;
            joinRooms_.push_back({game.name,game.publicInvite,game.level,game.tough,game});
        }
#ifdef TANKTICS_COOP_INVITES
        for(const auto& game:onlineGames_.rooms){
            if(std::any_of(joinRooms_.begin(),joinRooms_.end(),
               [&](const JoinRoom& row){return row.invite==game.invite;}))continue;
            joinRooms_.push_back({game.name,game.invite,game.level,game.tough,{}});
        }
#endif
        joinPage_=std::min(joinPage_,(std::max(size_t(1),joinRooms_.size())-1)/JoinPageSize);
    }
    static const char* inviteOrigin(){
#ifdef TANKTICS_COOP_INVITES
        const auto* origin=SDL_GetEnvironmentVariable(SDL_GetEnvironment(),"TANKTICS_COOP_INVITE_ORIGIN");
        if(origin&&*origin)return origin;
#ifdef TANKTICS_COOP_DEFAULT_INVITE_ORIGIN
        if(std::string_view(TANKTICS_COOP_DEFAULT_INVITE_ORIGIN)!="https://coop-build.invalid")
            return TANKTICS_COOP_DEFAULT_INVITE_ORIGIN;
#endif
#endif
        return nullptr;
    }
    void cancelInvite(){
#ifdef TANKTICS_COOP_INVITES
        if(inviteConnection_)inviteConnection_->cancel();
#endif
        inviteConnecting_=false;
        roomInvite_.clear();
    }
#ifdef TANKTICS_COOP_INVITES
    static CoopInviteClient inviteClient(){
        const auto* origin=inviteOrigin();
        if(!origin)throw std::runtime_error("Online co-op is unavailable");
#ifdef TANKTICS_COOP_INVITE_LOOPBACK
        return CoopInviteClient(origin,true);
#else
        return CoopInviteClient(origin);
#endif
    }
    void beginInvite(bool host){
        if(inviteConnection_&&!inviteConnection_->finished()){
            error_="Closing the previous invite. Try again in a moment.";
            return;
        }
        try{
            if(!host&&enteredInvite_.empty())throw std::runtime_error("Enter an invite code");
            content();
            std::vector<std::string> servers;
            const auto* stun=SDL_GetEnvironmentVariable(SDL_GetEnvironment(),"TANKTICS_COOP_STUN");
            const auto* origin=inviteOrigin();
            if(stun&&*stun)servers.emplace_back(stun);
            else if(origin&&std::string_view(origin).starts_with("https://"))
                servers.emplace_back("stun:stun.cloudflare.com:3478");
            const auto* turn=SDL_GetEnvironmentVariable(SDL_GetEnvironment(),"TANKTICS_COOP_TURN");
            if(turn&&*turn)servers.emplace_back(turn);
            std::optional<CoopInviteClient::RoomSetup> setup;
            if(host)setup=CoopInviteClient::RoomSetup{displayName(),hostCode_,uint8_t(level_),
                                                   CoopLanSession::ProtocolVersion,setupTough_};
            inviteConnection_=std::make_shared<CoopInviteConnection>(
                inviteClient(),host?std::nullopt:std::optional(enteredInvite_),std::move(servers),false,std::move(setup));
            inviteConnecting_=true;
            online_=!host||!lobby_.localHost();
            roomInvite_.clear();
            show(host?Page::HostLobby:Page::GuestLobby);
        }catch(const std::exception& error){error_=error.what();}
    }
#endif
    bool pollInvite(){
#ifdef TANKTICS_COOP_INVITES
        if(!inviteConnection_)return false;
        const bool host=page_==Page::HostLobby||pickingLobbyLevel_;
        const auto status=inviteConnection_->status();
        if(status.state==CoopInviteConnection::State::Failed){
            cancelInvite();
            if(host&&lobby_.localHost()){lobby_.publicInvite({});return true;}
            if(host)show(Page::Name);
            else showJoin();
            error_=status.error;
            return false;
        }
        roomInvite_=status.invite;
        if(host&&lobby_.localHost()){
            if(!lobby_.localSeatAvailable())return false;
            if(hostCode_.empty())lobby_.publicInvite(roomInvite_);
        }
        auto peer=inviteConnection_->takePeer(true);
        if(!peer)return false;
        const bool admitted=host?
            lobby_.hostConnected(std::move(peer->link),uint8_t(level_),SDL_GetTicksNS()|1u,content(),setupTough_):
            lobby_.joinConnected(std::move(peer->link),content());
        if(admitted){inviteConnecting_=false;online_=true;return true;}
        cancelInvite();
        if(host)show(Page::Name);
        else showJoin();
        error_="Could not open the online lobby";
#endif
        return false;
    }
    void activate(int command,SDL_Window* window){
        if(page_==Page::Join&&lostNotice_&&(command==Dismiss||command==Back)){
            lostNotice_=false;focus_=-1;return;
        }
        if(command==Back){
            stopEditing(window);
            if(page_==Page::Levels)show(Page::Eras);
            else if(page_==Page::Eras){
                const auto back=splitScreen_?Page::Choose:pickingLobbyLevel_?Page::HostLobby:Page::Name;
                splitScreen_=false;
                pickingLobbyLevel_=false;
                show(back);
            }
            else if(page_==Page::Name)show(Page::Choose);
            else if(page_==Page::Choose)close(window);
            else {lobby_.close();discovery_.close();cancelInvite();reopenPublicInvite_=false;show(Page::Choose);}
            return;
        }
        if(page_==Page::Choose){
            online_=false;
            reopenPublicInvite_=false;
            splitScreen_=command==2;
            if(splitScreen_)show(Page::Eras);
            else if(command==0){level_=0;setupTough_=false;hostCode_.clear();show(Page::Name);}
            else {enteredInvite_.clear();showJoin();}
        }else if(page_==Page::Eras){era_=command;show(Page::Levels);}
        else if(page_==Page::Levels){
            const int selected=era_*6+command;
            if(splitScreen_){
                level_=selected;
                action_=Action::SplitScreen;
                splitScreen_=false;
                close(window);
                show(Page::Launching);
            }else if(pickingLobbyLevel_){
                if(lobby_.chooseLevel(uint8_t(selected))){
                    level_=selected;
                    refreshOnlineLobby();
                }
                pickingLobbyLevel_=false;
                show(Page::HostLobby);
            }else{
                level_=selected;
                show(Page::Name);
            }
        }
        else if(page_==Page::Name){
            if(command==NameField||command==HostCodeField)startEditing(window,command);
            else if(command==ChooseLevel){stopEditing(window);show(Page::Eras);}
            else if(command==Difficulty){stopEditing(window);setupTough_=!setupTough_;}
            else if(command==MakeRoom&&level_>=0){
                stopEditing(window);
                lobby_.close();
                bool local=false;
                if(hostCode_.empty()){
                    try{local=lobby_.host(Port,uint8_t(level_),SDL_GetTicksNS()|1u,content(),ENET_HOST_ANY,displayName(),setupTough_);}
                    catch(const std::exception& error){error_=error.what();}
                }
                if(local)show(Page::HostLobby);
#ifdef TANKTICS_COOP_INVITES
                if(inviteOrigin()){beginInvite(true);return;}
#endif
                if(!local)error_="Could not open the lobby";
            }
        }else if(page_==Page::Join){
            if(command==PreviousPage&&joinPage_>0){stopEditing(window);--joinPage_;return;}
            if(command==NextPage&&(joinPage_+1)*JoinPageSize<joinRooms_.size()){stopEditing(window);++joinPage_;return;}
#ifdef TANKTICS_COOP_INVITES
            if(command==InviteField){startEditing(window,command);return;}
            if(command==UseInvite){stopEditing(window);joinedName_="Online co-op";beginInvite(false);return;}
#endif
            if(command<0||size_t(command)>=joinRooms_.size())return;
            stopEditing(window);
            const auto game=joinRooms_[command];
            joinedName_=game.name;
            if(game.local){
                address_=game.local->ip;
                joinPort_=game.local->address.port;
                if(lobby_.join(address_,joinPort_,content())){
                    online_=false;
                    fallbackInvite_=inviteOrigin()?game.invite:std::string{};
                    discovery_.close();
                    show(Page::GuestLobby);
                    return;
                }
            }
#ifdef TANKTICS_COOP_INVITES
            if(inviteOrigin()&&!game.invite.empty()){enteredInvite_=game.invite;beginInvite(false);return;}
#endif
            error_="Could not connect to that lobby";
        }else if(command==ChooseLevel&&page_==Page::HostLobby){
            pickingLobbyLevel_=true;
            show(Page::Eras);
        }else if(command==Difficulty&&page_==Page::HostLobby){
            if(lobby_.chooseDifficulty(!lobby_.rules().tough))refreshOnlineLobby();
        }else if(command==LobbyAction){
            if(page_==Page::HostLobby)lobby_.hostToggle(SDL_GetTicks());
            else if(page_==Page::GuestLobby)lobby_.setReady(!lobby_.status().guestReady);
        }
    }
    void refreshOnlineLobby(){
#ifdef TANKTICS_COOP_INVITES
        if((inviteConnecting_||online_)&&inviteConnection_)inviteConnection_->refreshLobby(lobby_.level(),lobby_.rules().tough);
#endif
    }
    void close(SDL_Window* window=nullptr){
        if(action_==Action::None){cancelInvite();reopenPublicInvite_=false;}
        stopEditing(window);discovery_.close();lobby_.close();show(Page::Closed);
    }
    std::vector<uint8_t> backdrop_;
    std::array<std::vector<uint8_t>,4> campaignBackdrops_;
    std::map<int,std::array<std::vector<uint8_t>,3>> assets_,buttons_;
    int era_=0,focus_=-1,pressed_=-1;
    Action action_=Action::None;
    Page page_=Page::Closed;
    CoopLanDiscovery discovery_;
    CoopLanLobby lobby_;
    std::shared_ptr<CoopLanSession> session_;
    std::optional<CoopLanSession::ContentId> content_;
    uint16_t joinPort_=0;
    std::string error_;
    int level_=-1;
    std::string address_,name_,joinedName_;
    std::string enteredInvite_,roomInvite_,hostCode_;
    int editingField_=-1;
    bool online_=false,inviteConnecting_=false,reopenPublicInvite_=false;
    struct JoinRoom {std::string name,invite;uint8_t level;bool tough;std::optional<CoopLanDiscovery::Game> local;};
    std::vector<JoinRoom> joinRooms_;
    std::string fallbackInvite_;
    static constexpr size_t JoinPageSize=2;
    size_t joinPage_=0;
    bool launchReady_=false;
#ifdef TANKTICS_COOP_INVITES
    std::shared_ptr<CoopInviteConnection> inviteConnection_;
    std::unique_ptr<CoopInviteBrowser> onlineBrowser_;
    CoopInviteBrowser::Snapshot onlineGames_;
#endif
    bool editing_=false;
    bool lostNotice_=false;
    bool pickingLobbyLevel_=false,splitScreen_=false,controllerFocus_=false;
    bool setupTough_=false;
};
