// Cross-check the Windows DLL output against the handoff's JS reader and reversible meshes.
import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import {unpackComponent} from './stormworks-track-builder/binary.js';
import {trackFit,sourceMeshes} from './stormworks-track-builder/mesh.js';
import {parseTrack} from './stormworks-live-tuner/overlay/geometry.mjs';
const base=path.resolve(process.argv[2]);
function read(file){
 let b=fs.readFileSync(file);
 assert.equal(b.readUInt32LE(0),b.length-4);
 if(b.readUInt32LE(4)===1){
  const start=b.indexOf(0,8)+1;
  assert.ok(start>9 && b[start]===60);
  b=Buffer.concat([Buffer.alloc(4),b.subarray(start),Buffer.alloc(1)]);
  b.writeUInt32LE(b.length-4);
 }
 return new Uint8Array(b);
}
const original=unpackComponent(read(path.join(base,'integration/peer.bin')));
const header=fs.readFileSync(new URL('stormworks-live-tuner/windows/obj/track_bundle.h',import.meta.url),'utf8').trim();
const js=JSON.parse(header.slice(header.indexOf('=')+1,-1));
const geom=Function('decodeUTF8',js+'\nreturn trackGeometry;')(x=>new TextDecoder().decode(x));
for(const prefix of ['integration/','practice/practice-','practice/drag-']){
 for(const side of ['left','right']){
  const bin=read(path.join(base,prefix+side+'.bin'));
  const obj=unpackComponent(bin);
  assert.equal(obj.xml,original.xml);
  assert.equal(parseTrack(bin).right,side==='right');
  const lua=new TextDecoder().decode(obj.assets['track.lua']);
  const meshes=sourceMeshes(obj.assets,trackFit(lua));
  for(const asset of ['stock_drive.mesh','stock_link.mesh','stock_roller.mesh','track_rattle.ogg','track_frame.mesh'])
   assert.ok(Buffer.from(meshes[asset]).equals(Buffer.from(original.assets[asset])),prefix+side+' '+asset);
  const d=geom(bin,new Float64Array(),false,[]);
  const opt=30+6*(d[0]+d[6]);
  assert.equal(d[29],0);
  assert.equal(d[opt+621],1);
  if(prefix==='integration/'){
   assert.equal(d[opt+614],2);
   assert.equal(d[opt+620],.245);
   assert.equal(d[opt+623],1000);
  }else{
   assert.ok(lua.includes('then mass=100 end'));
   assert.equal(d[30+6*d[6]+2*6+1],prefix==='practice/drag-'?-.4:-.5);
  }
 }
}
console.log('PASS DLL outputs x6: XML, side, source meshes, OGG, 245 mm, bogie, 1000 kN/m, 100 kg and 100 mm drag');
