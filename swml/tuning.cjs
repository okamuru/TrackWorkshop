// Run from a temporary output directory with Node 22+ and Lua 5.4.
// Load the repository's workshop.js in this module without evaluating vehicle code.
const path=require('node:path')
globalThis.mountMeshBuffer=Uint8Array.from(require('node:fs').readFileSync(
 path.join(__dirname,'../community/assets/stock_mount_x.mesh'))).buffer
const code=require('node:fs').readFileSync(path.join(__dirname,'../community/assets/workshop.js'),'utf8')
const {trackGeometry,parseTrack,rowStart,optSize}=require('node:vm').runInThisContext(
 '(function(){'+code+'\nreturn {trackGeometry,parseTrack,rowStart,optSize}})()')
globalThis.decodeUTF8=b=>new globalThis.TextDecoder().decode(b)
const fs=require("fs")
function readHub(f) {
 const b=fs.readFileSync(f);const h=b.indexOf(0,8)+1;
 if(b.readUInt32LE(4)!==1)return new Uint8Array(b);
 const o=Buffer.concat([Buffer.alloc(4),b.subarray(h),Buffer.alloc(1)]);o.writeUInt32LE(o.length-4);return new Uint8Array(o)
}
function layout(b) {
 const t=trackGeometry(b,[],false,[]);const n=t[0],m=t[6],p=30+6*(m+n);
 const x=new Float64Array(rowStart+6*n);
 x.set([t[2],t[3],t[5],m]);x.set(t.slice(30,30+6*m),4);x.set(t.slice(7,29),172);x.set(t.slice(p,p+optSize),194);x.set(t.slice(30+6*m,p),rowStart);return x
}
const assert=require("assert/strict")
const hub=readHub(process.argv[2]);
const x=layout(hub),n=(x.length-rowStart)/6
const defaults=x.slice()
const zero=Array(n).fill(.15)
function build(name,v=x,b=hub){
 const result=trackGeometry(b,v,true,zero)
 const second=layout(result)
 for(const i of [183,184,189,190,193,264,265,818,819,820,821,822])assert.ok(Math.abs(second[i]-v[i])<1e-9,i+' '+second[i]+' '+v[i])
 const lua=parseTrack(result).lua
 fs.writeFileSync(name+'.lua',lua)
 return result
}
assert.equal(x[821],1)
x[193]=.0001;x[818]=64;x[819]=.25;x[820]=75;x[822]=1.15
x[183]=500;x[184]=0;x[264]=10;x[265]=500
const first=build("mixed")
x[189]=0;x[184]=500;x[265]=-1
const next=build("alt",x,first)
build("reset",defaults,next)
x.set(defaults);x[193]=.0001;x[818]=64
for(const [label,k,d,p] of [['base',100,100,0],['pitch',100,100,100],['soft',10,0,0],['hard',500,0,0],['damped',100,500,0],['free',100,0,0]]){
 x[183]=k;x[184]=d;x[820]=p
 build(label)
}
console.log('PASS tuning modes, low load, two drive templates, reset, rebake')

// CoM of six equally spaced wheels under a linearly increasing reaction.
x.set(defaults)
const held=[0,.08,.15,.17,.23,.28], reactions=held.map((_,i)=>(i+1)/21)
x[179]=-held.reduce((t,_,i)=>t+reactions[i]*x[rowStart+6*i],0)
x[852]=1
held.forEach((v,i)=>{x[853+2*i]=x[854+2*i]=v})
x[264]=220 // retained but suspended while hold is active
const bakeHeld=(name,b=hub)=>{
 const out=trackGeometry(b,x,true,held.concat(reactions)), r=layout(out),lua=parseTrack(out).lua
 assert.deepEqual(r.slice(852,rowStart),x.slice(852,rowStart))
 assert.equal(r[264],220)
 assert.equal(lua.split('local twReaction=').length,2)
 assert.ok(!lua.includes('local twSpring='))
 fs.writeFileSync(name+'.lua',lua)
 return out
}
const original=bakeHeld('hold')
x[183]=10;bakeHeld('holdSoft',original)
x[183]=500;const hard=bakeHeld('holdHard',original)
x[183]=100
x[194+254+2]=1;x[194+254+12+2]=1
bakeHeld('holdLinked')
x[194+614]=2;bakeHeld('holdBogie')
x.set(defaults);x[264]=220
const restored=parseTrack(trackGeometry(hard,x,true,zero)).lua
assert.ok(!restored.includes('twReaction')&&!restored.includes('TW-hold-contact')&&restored.includes('local twSpring={2.2,'))
console.log('PASS height hold settings, rebake, original per-axle override restored')
// Preserve the original stock model until explicitly selected. These are
// full workshop exports, including axle calibration and wheel brake IO.
x.set(defaults)
assert.equal(x[189],1)
const originalStock=build('oldGrip')
const bakedLua=b=>parseTrack(b).lua
x[189]=2
const small=build('smallGrip',x,originalStock)
assert.match(bakedLua(small),/TW-grip-small-v1/)
assert.ok(bakedLua(small).includes('sx+20*holdX,sz+20*holdZ'))
assert.ok(bakedLua(small).includes('safe=safe/(1+20*dt*pedal)'))
assert.equal(bakedLua(build('smallAgain',x,small)),bakedLua(small))
for (const [file,front,side] of [['noFwd',0,100],['noSide',100,0],['noGrip',0,0],['highGrip',150,150],['mixedGrip',50,125]]) {
 x[185]=front;x[186]=side
 const b=build(file,x,small),y=layout(b)
 assert.equal(y[185],front);assert.equal(y[186],side)
 assert.equal(y[189],2)
}
x.set(defaults)
const revert=build('backGrip',x,small)
assert.equal(bakedLua(revert),bakedLua(originalStock))
x[189]=0
const classic=build('classicGrip',x,small)
x[189]=2
assert.equal(bakedLua(build('fromClassic',x,classic)),bakedLua(small))
x[818]=64;x[820]=75;x[193]=.0001
const tuned=build('withSupport',x,small)
assert.equal(bakedLua(build('supportAgain',x,tuned)),bakedLua(tuned))
x.set(defaults);x[189]=2;x[852]=1;x[264]=220
held.forEach((v,i)=>{x[853+2*i]=x[854+2*i]=v})
const gb=bakeHeld('holdGrip',small)
assert.equal(layout(gb)[189],2)
console.log('PASS Stock Small grip, 3 drive modes, 0/150%, restored Lua, pitch, share and height hold')
