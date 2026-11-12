#pragma once
#include <string>

// Presentation preferences remain saved while Vintage temporarily bypasses them.
struct ModernizationSettings {
 bool modern=true,highlight=true,smoothMotion=true,skyboxes=false,zoom=true;
 bool activeHighlight()const{return modern&&highlight;}
 bool activeSmoothMotion()const{return modern&&smoothMotion;}
 bool activeSkyboxes()const{return modern&&skyboxes;}
 bool activeZoom()const{return modern&&zoom;}
 bool readModernization(const std::string& line){
  struct Entry{const char* key;bool* value;};
  for(auto entry:{Entry{"MODERN",&modern},Entry{"PARTHIGHLIGHT",&highlight},Entry{"SMOOTHMOTION",&smoothMotion},Entry{"SKYBOXES",&skyboxes},Entry{"CAMERAZOOM",&zoom}}){
   const std::string prefix=std::string(entry.key)+"=";
   if(line==prefix+"0"||line==prefix+"1"){*entry.value=line.back()=='1';return true;}
  }
  return false;
 }
 std::string serializeModernizations()const{
  return std::string("[MODERNIZATIONS]\nMODERN=")+(modern?"1":"0")+"\nPARTHIGHLIGHT="+(highlight?"1":"0")+"\nSMOOTHMOTION="+(smoothMotion?"1":"0")+"\nSKYBOXES="+(skyboxes?"1":"0")+"\nCAMERAZOOM="+(zoom?"1":"0")+"\n";
 }
 unsigned bits()const{return unsigned(modern)|(unsigned(highlight)<<1)|(unsigned(smoothMotion)<<2)|(unsigned(skyboxes)<<3)|(unsigned(zoom)<<4);}
};
