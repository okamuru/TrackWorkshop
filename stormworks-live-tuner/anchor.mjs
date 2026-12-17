import {setHubDrive,setHubSound,configureHubBrakes} from './native/current/drive.mjs';
import {readFileSync,writeFileSync} from 'node:fs';
import {generateLua,defaultDesign,buildBin} from '../stormworks-track-builder/generator.js';
import {drivePlacementMesh} from '../stormworks-track-builder/drive-placement.js';
import {driveHubFrame} from '../stormworks-track-builder/mesh.js';
import {parseTrack} from './overlay/geometry.mjs';
const read=n=>readFileSync('../stormworks-track-builder/assets/'+n);
const assets=Object.fromEntries(['stock_roller.mesh','stock_link.mesh','stock_drive.mesh','stock_mount_x.mesh','track_rattle.ogg'].map(n=>[n,new Uint8Array(read(n))]));
const wheels=defaultDesign().map(w=>({...w,z:w.z+2.5}));
const frame=driveHubFrame(assets['stock_mount_x.mesh'],.5,wheels);
const hub=drivePlacementMesh(assets['stock_drive.mesh']);
let lua=generateLua(read('suspension_track_v13.lua').toString(),wheels,[-1,-.5,-2.5],800,.5);
lua=lua.replace(/^-- .*/, '-- Track Workshop drive hub v1')
 .replace('local mass=800;','local mass=number(1,0);if mass<=0 then mass=800 end;')
 .replace('function onTick(tick_time)','local hubPending=true\nfunction onTick(tick_time)\n if hubPending then return end')
 .replace('function onRender()', 'function onRender()\n if hubPending then component.renderMesh2(matrixBasis(0,0,1,.22/.21,0,0,0,1,0,-.125,0,0));return end');
if(!lua.includes('local hubPending=true')||!lua.includes('then mass=800 end'))throw Error('template mismatch');
lua=setHubDrive(lua,1,[100,100,100,100]);
lua=setHubSound(lua,70);
lua=configureHubBrakes(lua);
// Keep the shaft limit and call sites expected by the legacy drive parser.
// This hub has no playback. The volume control stays available on older hubs.
if(process.argv[4]!=='--legacy-test'){
const loopStart=lua.indexOf('local TRACK_MAX_RPS,TRACK_VOLUME=60,70');
const loopEnd=lua.indexOf('local function cross(o,a,b)',loopStart);
if(loopStart<0||loopEnd<=loopStart)throw Error('unknown sound block');
lua=lua.slice(0,loopStart)+`local TRACK_MAX_RPS=60
local function stopTrackSound() end
local function updateTrackSound() end
`+lua.slice(loopEnd);
if(lua.includes('component.sfx'))throw Error('unexpected sound call');
}
const bin=buildBin(readFileSync(process.argv[2],'utf8'),lua,assets,frame,hub);
if(parseTrack(bin).wheels.find(w=>w.role==='drive').z!==0)throw Error('origin');
writeFileSync(process.argv[3],bin);
