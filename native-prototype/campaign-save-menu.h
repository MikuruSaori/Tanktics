#pragma once
// Original English frontend font mapping40fb30; unknown glyphs are skipped.
inline int nativeSaveGlyph(char16_t c){
 if(c<128)return int(c);switch(c){
 case 0x80:case 0x81:case 0x8d:case 0x8e:case 0x90:case 0x9a:case 0xa0:case 0xa1:case 0xa2:case 0xa3:case 0xb5:case 0xb6:case 0xb7:case 0xd2:case 0xd3:case 0xd4:case 0xd6:case 0xd7:case 0xd8:case 0xe0:case 0xe1:case 0xe2:case 0xe3:case 0xea:case 0xeb:case 0xf5:return int(c);
 case 0xe9:case 0x201a:return 0x82;case 0x160:return 0x8a;case 0x152:return 0x8c;case 0x17d:return 0x8e;case 0x161:return 0x9a;case 0x2c6:return 0x88;case 0x192:return 0x83;case 0x2026:return 0x85;case 0x2013:return 0x96;case 0x2014:return 0x97;case 0x2018:return 0x91;case 0x2019:return 0x92;case 0x201c:return 0x93;case 0x201d:return 0x94;case 0x201e:return 0x84;case 0x2021:return 0x87;case 0x2022:return 0x95;case 0x2030:return 0x89;case 0x2039:return 0x8b;case 0x2122:return 0x99;default:return -1;}
}
inline void Menu::refreshSaveSlots(){NativeCampaignSaveStore store(saveDirectory);for(size_t i=0;i<saveSlots.size();i++){saveSlots[i]=NativeCampaignSave{};slotPresent[i]=store.read(int(i),saveSlots[i]);}}
inline void Menu::openSaveSlots(int next){slotReturnScreen=screen;loadScreen(next);}
inline void Menu::leaveSaveSlots(){loadScreen(slotReturnScreen);}
inline int Menu::saveTextWidth(const std::u16string& text,int font)const{int width=0;for(char16_t c:text){const int glyph=nativeSaveGlyph(c);if(glyph>=0)width+=creditGlyphs.at(font).at(glyph).width;}return width;}
inline void Menu::beginSaveName(int slot){editingSaveSlot=slot;saveEdit=slotPresent.at(slot)?saveSlots.at(slot).label():std::u16string{};if(saveEdit.size()>19)saveEdit.resize(19);editControllerHeld=false;notice.clear();}
inline void Menu::finishSaveName(bool commit){
 if(editingSaveSlot<0)return;if(commit){const auto record=campaignSave(saveEdit.empty()?u"?????":saveEdit);if(!NativeCampaignSaveStore(saveDirectory).write(editingSaveSlot,record)){notice="Could not save this slot.";return;}refreshSaveSlots();}
 editingSaveSlot=-1;saveEdit.clear();editControllerHeld=false;notice.clear();updateHelp();
}
inline bool Menu::saveEditKey(SDL_Keycode key){if(editingHighScore>=0)return highScoreEditKey(key);if(editingSaveSlot<0)return false;if(key==SDLK_RETURN||key==SDLK_KP_ENTER)finishSaveName(true);else if(key==SDLK_ESCAPE)finishSaveName(false);else if(key==SDLK_BACKSPACE&&!saveEdit.empty())saveEdit.pop_back();return true;}
inline void Menu::saveEditText(const char* text){
 if(editingHighScore>=0){highScoreEditText(text);return;}if(editingSaveSlot<0||!text)return;
 const auto append=[&](char16_t c){if(c<32||c==127||saveEdit.size()>=19)return;const auto next=saveEdit+std::u16string(1,c);if(saveTextWidth(next+u"*",1)<256)saveEdit=next;};
 size_t remaining=SDL_strlen(text);while(remaining&&saveEdit.size()<19){const Uint32 code=SDL_StepUTF8(&text,&remaining);if(!code)break;if(code==SDL_INVALID_UNICODE_CODEPOINT)continue;if(code<=0xffff)append(char16_t(code));else{append(char16_t(0xd800+((code-0x10000)>>10)));append(char16_t(0xdc00+((code-0x10000)&0x3ff)));}}
}
// A dismissed Android IME stops SDL text input without closing our editor.
// Keep its logical session separate from the keyboard, and reopen only on a
// deliberate tap of the active name field (not every frame after dismissal).
struct MenuNameInput {
 int editor=-1;
 static int active(const Menu& menu){return menu.editingHighScore>=0?100+menu.editingHighScore:menu.editingSaveSlot;}
 static SDL_Rect field(Menu& menu){const auto d=menu.widget(menu.editingHighScore>=0?151+menu.editingHighScore*3:131+menu.editingSaveSlot).d;return {d.x,d.y,d.w,d.h};}
 static bool open(Menu& menu,SDL_Window* window){
  if(active(menu)<0)return false;const auto area=field(menu);SDL_SetTextInputArea(window,&area,area.w);
  const auto properties=SDL_CreateProperties();if(!properties)return false;
  SDL_SetNumberProperty(properties,SDL_PROP_TEXTINPUT_TYPE_NUMBER,SDL_TEXTINPUT_TYPE_TEXT_NAME);
  SDL_SetNumberProperty(properties,SDL_PROP_TEXTINPUT_CAPITALIZATION_NUMBER,SDL_CAPITALIZE_NONE);
  SDL_SetBooleanProperty(properties,SDL_PROP_TEXTINPUT_AUTOCORRECT_BOOLEAN,false);
  SDL_SetBooleanProperty(properties,SDL_PROP_TEXTINPUT_MULTILINE_BOOLEAN,false);
  const bool ok=SDL_StartTextInputWithProperties(window,properties);SDL_DestroyProperties(properties);return ok;
 }
 void sync(Menu& menu,SDL_Window* window){const int next=active(menu);if(next==editor)return;editor=next;if(next>=0)open(menu,window);else SDL_StopTextInput(window);}
 bool event(Menu& menu,SDL_Window* window,const SDL_Event& event){
  if(active(menu)<0)return false;
  if(event.type==SDL_EVENT_TEXT_INPUT){menu.saveEditText(event.text.text);return true;}
  if(event.type==SDL_EVENT_KEY_DOWN){
   if(tankticsMobilePresentationText()&&event.key.key==SDLK_ESCAPE){SDL_StopTextInput(window);return true;}
   return menu.saveEditKey(event.key.key);
  }
  return false;
 }
 bool tap(Menu& menu,SDL_Window* window,const SDL_Event& event){
  if(active(menu)<0||event.type!=SDL_EVENT_MOUSE_BUTTON_DOWN||event.button.button!=SDL_BUTTON_LEFT)return false;
  const auto area=field(menu);if(event.button.x<area.x||event.button.x>=area.x+area.w||event.button.y<area.y||event.button.y>=area.y+area.h)return false;
  open(menu,window);return true;
 }
};
inline void Menu::loadCampaignSlot(int slot){NativeCampaignSave record;if(!NativeCampaignSaveStore(saveDirectory).read(slot,record))return;if(!restoreCampaignSave(record)){notice="This save could not be loaded.";return;}loadScreen(selectedCampaign==4?2:selectedCampaign==5?24:selectedCampaign+3);}
inline void Menu::drawSaveLabel(std::vector<unsigned char>& target,const std::u16string& text,int font,SDL_Rect box)const{
 int left=box.x+box.w/2-saveTextWidth(text,font)/2;
 const int top=box.y+box.h/2-(creditPitch-1)/2;
 for(char16_t c:text){
  const int code=nativeSaveGlyph(c);
  if(code<0)continue;
  const auto& glyph=creditGlyphs[font][code];
  for(int y=0;y<glyph.height;y++)for(int x=0;x<glyph.width;x++){
   const int dx=left+x,dy=top+y;
   const auto color=creditPixels[font][glyph.offset+size_t(y)*glyph.width+x];
   if(color&&dx>=box.x&&dx<box.x+box.w&&dy>=box.y&&dy<box.y+box.h)
    target[size_t(dy)*640+dx]=color;
  }
  left+=glyph.width;
 }
}
inline void Menu::drawSaveSlots(std::vector<unsigned char>& target)const{
 for(size_t index=0;index<widgets.size();index++){const auto& w=widgets[index];if(w.d.type!=14&&w.d.type!=15)continue;const int slot=w.d.id-(w.d.type==14?111:131);if(slot<0||slot>=10)continue;const bool editing=slot==editingSaveSlot;auto text=editing?saveEdit:(slotPresent[slot]?saveSlots[slot].label():std::u16string{});if(editing)text+=u"*";const int font=editing||hover==int(index)?1:0;
  drawSaveLabel(target,text,font,{w.d.x,w.d.y,w.d.w,w.d.h});
 }
}
