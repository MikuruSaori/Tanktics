'use strict';
const fs=require('fs'),assert=require('assert'),path=require('path');
const {prepareOutcomes}=require('./prepare-outcomes.cjs');
const p=prepareOutcomes({write:false,quiet:true}),art={sprites:[0,1].map(i=>{const at=16+i*16,width=p.bytes.readUInt32LE(at),height=p.bytes.readUInt32LE(at+4),offset=p.bytes.readUInt32LE(at+8),length=p.bytes.readUInt32LE(at+12);assert.equal(length,width*height);return {width,height,pixels:p.bytes.subarray(48+offset,48+offset+length)};})};let checks=0;
for(let index=0;index<2;index++){const sprite=art.sprites[index],text=p.strings[index+1].text;let left=0;for(const c of text){const code=c.charCodeAt(0),glyph=p.font.glyphs[code];for(let y=0;y<glyph.height;y++)for(let x=0;x<glyph.width;x++){assert.equal(sprite.pixels[y*sprite.width+left+x],p.font.pixels[glyph.offset+y*glyph.width+x]);++checks;}left+=glyph.width;}assert.equal(left,sprite.width);++checks;}
for(const clip of p.audio){const original=fs.readFileSync(path.join(__dirname,'../game/data/audio',clip.name)),installed=fs.readFileSync(path.join(__dirname,'bin/world-assets/outcomes',clip.name));assert(original.equals(installed));++checks;}
assert(p.bytes.equals(fs.readFileSync(path.join(__dirname,'bin/world-assets/shared-outcomes.bin'))));++checks;
console.log(checks+' original outcome font pixels and unchanged audio checks passed');
