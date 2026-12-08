#pragma once
#include <string>

// Independent modernization preferences shared by New Stuff in both menus.
struct ModernizationSettings {
 bool highlight=true,smoothMotion=true,skyboxes=true,zoom=true,tankPartPushing=true,groupSelection=true,smartTanks=true,menuBackdrop=true,thunderstorms=false;
 bool activeThunderstorms()const{return thunderstorms;}
 bool activeMenuBackdrop()const{return menuBackdrop;}
 bool activeHighlight()const{return highlight;}
 bool activeSmoothMotion()const{return smoothMotion;}
 bool activeSkyboxes()const{return skyboxes;}
 bool activeZoom()const{return zoom;}
 bool activeTankPartPushing()const{return tankPartPushing;}
 bool activeGroupSelection()const{return groupSelection;}
 bool activeSmartTanks()const{return smartTanks;}
 bool readModernization(const std::string& line){
  if(line=="MODERN=0"||line=="MODERN=1")return true; // Obsolete mode never masks saved choices.
  struct Entry{const char* key;bool* value;};
  for(auto entry:{Entry{"PARTHIGHLIGHT",&highlight},Entry{"SMOOTHMOTION",&smoothMotion},Entry{"SKYBOXES",&skyboxes},Entry{"CAMERAZOOM",&zoom},Entry{"TANKPARTPUSH",&tankPartPushing},Entry{"FRIENDLYPARTPUSH",&tankPartPushing},Entry{"GROUPSELECTION",&groupSelection},Entry{"SMARTTANKS",&smartTanks},Entry{"MENUBACKDROP",&menuBackdrop},Entry{"THUNDERSTORMS",&thunderstorms}}){
   const std::string prefix=std::string(entry.key)+"=";
   if(line==prefix+"0"||line==prefix+"1"){*entry.value=line.back()=='1';return true;}
  }
  return false;
 }
 std::string serializeModernizations()const{
  return std::string("[MODERNIZATIONS]\nPARTHIGHLIGHT=")+(highlight?"1":"0")+"\nSMOOTHMOTION="+(smoothMotion?"1":"0")+"\nSKYBOXES="+(skyboxes?"1":"0")+"\nCAMERAZOOM="+(zoom?"1":"0")+"\nTANKPARTPUSH="+(tankPartPushing?"1":"0")+"\nGROUPSELECTION="+(groupSelection?"1":"0")+"\nSMARTTANKS="+(smartTanks?"1":"0")+"\nMENUBACKDROP="+(menuBackdrop?"1":"0")+"\nTHUNDERSTORMS="+(thunderstorms?"1":"0")+"\n";
 }
 unsigned bits()const{return (unsigned(highlight)<<1)|(unsigned(smoothMotion)<<2)|(unsigned(skyboxes)<<3)|(unsigned(zoom)<<4)|(unsigned(tankPartPushing)<<5)|(unsigned(groupSelection)<<6)|(unsigned(smartTanks)<<7)|(unsigned(menuBackdrop)<<8)|(unsigned(thunderstorms)<<9);}
};
