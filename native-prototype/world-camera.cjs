'use strict';
const assert=require('assert');
// Original 0x4488f0/0x448930 -> 0x447bf0 setup, before player/script tracking.
function initialView(dimension,{highResolution=true,panel=true,margin=48}={}){
 assert(Number.isInteger(dimension)&&dimension>=1&&dimension<=128,'Invalid original map dimension');
 assert(Number.isInteger(margin)&&margin>=0&&margin<=2048,'Invalid raster margin');
 const width=highResolution?640:320,height=highResolution?480:240;
 const tileWidth=highResolution?48:24,tileHeight=highResolution?24:12,step=highResolution?6:3;
 const border=highResolution?8:4,sidebar=panel?(highResolution?160:80):0;
 const viewWidth=width-sidebar-2*border,viewHeight=height-2*border;
 const mapWidth=tileWidth*(dimension-1),mapHeight=tileHeight*(dimension-1)+step*31;
 const rangeWidth=Math.max(mapWidth+border,viewWidth),rangeHeight=Math.max(mapHeight+border,viewHeight);
 // Preserve the two integer divisions, including the low-resolution rounding.
 const scrollX=Math.trunc(rangeWidth/2)-Math.trunc(viewWidth/2);
 const scrollY=Math.trunc(rangeHeight/2)-Math.trunc(viewHeight/2);
 return {dimension,highResolution,panel,width,height,border,sidebar,viewX:sidebar+border,viewY:border,
  viewWidth,viewHeight,mapWidth,mapHeight,scrollX,scrollY,startX:scrollX+margin,startY:scrollY+margin,
  stage:'Original setup framing before simulation, player-follow and scripted camera updates'};
}
module.exports={initialView};
