import {unpackComponent,packComponent,componentId,utf8} from '../../stormworks-track-builder/binary.js';
import {beltCenterX} from '../../stormworks-track-builder/mount.js';
import {validate,ordered} from '../../stormworks-track-builder/generator.js';
import {previewMesh,sourceMeshes,trackFit} from '../../stormworks-track-builder/mesh.js';
import {mirrorMeshX} from '../../stormworks-track-builder/handed.js';

// The first 194 doubles and the initial output tables remain compatible with
// legacy callers. A separate block stores per-axle settings, never extra contacts.
const optSize=624, axlesAt=68, rowStart=194+optSize;
const axleTag=/^-- TW-axles-v1 (\[[^\r\n]*\])\r?\n/m;
function originalOptions(src,drive,idler){
  const a=Array(optSize).fill(0);
  a.splice(0,10,drive.r,drive.width,drive.x,0,idler.r,idler.width,idler.x,0,0,.28);
  const tag=src.lua.match(axleTag);
  if(tag){
    if(tag[1].length>24000)throw Error('axle data');
    const records=JSON.parse(tag[1]);
    if(!Array.isArray(records)||records.length>optSize)throw Error('axle data');
    for(const item of records){
      if(!Array.isArray(item)||item.length!==2)throw Error('axle field');
      const [i,v]=item;
      if(!Number.isInteger(i)||i<0||i>=optSize||(i<7&&i!==3)||!Number.isFinite(v))throw Error('axle field');
      a[i]=v;
    }
  }else if(src.lua.includes('-- TW-axles-'))throw Error('unrecognized axles');
  // Derived from the original definition, never from user metadata.
  a[621]=Number(!!src.b?.xml?.includes('label="Suspension Control"'));
  return a;
}
function axleLayout(wheels,n,opts,width){
  if(opts.length!==optSize||!opts.every(Number.isFinite)||opts[3]<0||opts[3]>20||
     (opts[3]&&Math.abs(opts[1]-width*opts[3])>1e-8)||opts[9]<.10||opts[9]>.6||
     ![0,1].includes(opts[10])||![0,1].includes(opts[11]))throw Error('axle options');
  const [mode,depth,tension,dynamic,link,rim]=opts.slice(218,224);
  const boundedInt=(v,max)=>Number.isInteger(v)&&v>=0&&v<=max;
  if(![mode,link,rim].every(v=>boundedInt(v,2))||(depth&&(depth<.02||depth>.16))||
     tension<0||tension>100||dynamic<0||dynamic>100)throw Error('route options');
  const first=[],extra=[],counts=[],gaps=[],springs=[],damping=[],axes=[],packs=[];
  const [motion,arms,radius,reverse,limit,hold,range,port,takeUp,rate]=opts.slice(614);
  if(!boundedInt(motion,2)||![arms,reverse,hold,port].every(v=>boundedInt(v,1))||
    (radius&&(radius<.1||radius>3))||(limit&&!boundedInt(limit,60))||
    (range&&(range<.01||range>.5))||takeUp<0||takeUp>.25||rate<0||rate>1000)throw Error('suspension options');
  const suspension={motion,arms,takeUp:takeUp||.08,rate:rate||100,radius:radius||.55,sign:reverse?-1:1,limit:limit||22,hold,range:port?(range||.15):0};
  const advanced=opts.slice(218,616).some(Boolean)||!!hold;
  for(let i=0;i<wheels.length;i++){
    const w=wheels[i],j=i<n?axlesAt+i*5:i<n+2?7:12+(i-n-2)*2;
    const copies=w.role==='drive'?1:(opts[j]||1),gap=w.role==='drive'?0:opts[j+1];
    if(!Number.isInteger(copies)||copies<1||copies>4||gap<0||gap>2)throw Error('disc count or gap');
    if(i<n){
      const k=opts[j+2],d=opts[j+3];
      if((k&&(k<50||k>200))||(d&&(d<25||d>200))||![0,1].includes(opts[j+4]))throw Error('axle ride');
      springs.push(k);damping.push(d);
    }
    counts.push(copies);gaps.push(gap);
    const base=254+i*12;
    const [kind,angle,group,rank]=i<n?opts.slice(base,base+4):
      [i<n+2?1:2,0,0,opts[w.role==='drive'?224:w.role==='idler'?225:226+i-n-2]];
    if(!boundedInt(kind,2)||!boundedInt(group,8)||Math.abs(angle)>60||!boundedInt(rank,99))throw Error('axis role');
    const pack=[];
    for(let t=0;t<copies;t++){
      const r=(i<n?opts[base+4+t*2]/2:0)||w.r;
      const width=(i<n?opts[base+5+t*2]:0)||w.width;
      if(r<.08||r>2||width<.05||width>2)throw Error('disc size');
      pack.push({...w,r,width});
    }
    let edge=w.x-(pack.reduce((s,d)=>s+d.width,0)+(copies-1)*gap)/2;
    for(const [t,d] of pack.entries()){
      d.x=advanced?edge+d.width/2:w.x+(t-(copies-1)/2)*(w.width+gap);
      edge+=d.width+gap;
      if(Math.abs(d.x)>2)throw Error('disc outside limits');
      (t?extra:first).push(d);
    }
    packs.push(pack);
    axes.push({...w,r:Math.max(...pack.map(d=>d.r)),kind,angle,group,rank});
  }
  const sprung=axes.filter(w=>w.kind===0).length, fixed=axes.filter(w=>w.kind===1).length;

  const discs=first.concat(extra);
  // The snap target and belt follow the largest disc. Decorative hubs never add a contact.
  const details=[];
  if(rim)for(let i=0;i<n;i++){
    const w=axes[i],d=rim===1?packs[i][0]:packs[i].at(-1);
    const cap=Math.min(.035,d.width*.24);
    details.push({...w,x:d.x+(rim===1?-1:1)*(d.width+cap)/2,width:cap,r:d.r*(rim===1?.46:.67)});
  }
  return {discs,details,axes,packs,beltWidth:width,counts,gaps,springs,damping,pitch:opts[9],mode,depth:depth||.068,
          tension,dynamic,link,rim,sprung,fixed,advanced,suspension};

}
function wheelPlan(lua,wheels,n,width){
 const drive=wheels.find(w=>w.role==='drive'),idler=wheels.find(w=>w.role==='idler');
 if(!drive||!idler)throw Error('駆動輪と誘導輪が必要です。');
 return axleLayout(wheels,n,originalOptions({lua},drive,idler),width);
}

const table=/local N=(\d+)\r?\nlocal wheels=\{(\{[^]*?\})\}\s*(?=local path,total)/;
const row=/^\{x=([-\d.e+]+),width=([-\d.e+]+),z=([-\d.e+]+),y=([-\d.e+]+),baseY=([-\d.e+]+),r=([-\d.e+]+),rest=([-\d.e+]+),min=\.12,contact=([-\d.e+]+),scale=([-\d.e+]+),mesh=([02])\}$/;
export function parseTrack(bytes){
 const b=unpackComponent(bytes),dec=new TextDecoder('utf-8',{fatal:true});
 const lua=dec.decode(b.assets['track.lua']),m=lua.match(table);
 const lane=lua.match(/matrixBasis\(0,ty,tz,([-\d.e+]+),0,0,0,tz,-ty,([-\d.e+]+),y,z\)/);
 if(!m||!lane)throw Error('転輪表を持つ Workshop 版の履帯を選んでください。');
 const n=+m[1],width=+lane[1]*.25,center=beltCenterX(width);
 const right=/^-- TW-side right$/m.test(lua)||b.xml.includes('Right-hand track.')||/\bRight\b/.test(b.xml.match(/<definition name="([^"]*)"/)?.[1]||'')&&Math.abs(center)<1e-7;
 if(!Number.isFinite(width)||width<.1||width>3||Math.abs((right?-center:center)-Number(lane[2]))>1e-6)throw Error('履帯の左右方向を確認できません。');
 const lines=m[2].split(/,\s*(?=\{)/);
 const wheels=lines.map((line,i)=>{
   const match=line.match(row);
   if(!match)throw Error('未対応の転輪データです。');
   const [x,w,z,y,base,r,rest,_,__,mesh]=match.slice(1).map(Number);
   const role=i<n?'road':i<n+2?(mesh===2?'drive':'idler'):'return';
   if(y!==base)throw Error('転輪の基準高さが不明です。');
   return {role,x:(right?-x:x)-center,width:w,z,y,r,travel:rest-.12};
 });
 if(lua.includes('-- TW-axles-')){
   const plan=wheelPlan(lua,wheels,n,width);
   validate(wheels,plan.discs,plan.mode>0);
 }
 else validate(wheels);
 if(ordered(wheels).some((w,i)=>w!==wheels[i]))throw Error('転輪表の順序が不正です。');
 const metadata=b.assets['workshop-design.json']?JSON.parse(dec.decode(b.assets['workshop-design.json'])):null;
 const sag=metadata?.fields?.sag??Number(lua.match(/local depth=math.min\(([\d.e+-]+),\(az-bz\)/)?.[1]||0);
 if(!Number.isFinite(sag)||sag<0||sag>1)throw Error('たるみ量が不正です。');
 return {bytes,b,lua,wheels,width,right,n,lines,metadata,sag};
}

export function checkEdit(source,points){
 if(!Array.isArray(points)||points.length!==source.wheels.length)throw Error('元の輪数と一致しません。');
 const wheels=source.wheels.map((w,i)=>{
   const p=points[i];
   if(!p||![p.z,p.y].every(Number.isFinite))throw Error('座標が不正です。');
   if(w.role!=='road'&&(p.z!==w.z||p.y!==w.y))throw Error('動かせるのは転輪だけです。');
   if(i>0&&i<source.n&&p.z<=points[i-1].z)throw Error('隣の転輪を追い越せません。');
   return {...w,z:p.z,y:p.y};
 });
 const plan=wheelPlan(source.lua,wheels,source.n,source.width);
 validate(wheels,plan.discs,plan.mode>0);
 return wheels;
}

export function editTrack(source,points){
 const wheels=checkEdit(source,points);
 const changed=(w,i)=>source.wheels[i].y!==w.y||source.wheels[i].z!==w.z;
 if(!wheels.some(changed))return source.bytes;
 const newRows=source.lines.map((l,i)=>changed(wheels[i],i)?
   l.replace(/,z=[^,]+,y=[^,]+,baseY=[^,]+/,',z='+wheels[i].z+',y='+wheels[i].y+',baseY='+wheels[i].y):l);
 const lua=source.lua.replace(table,(all,n,body)=>all.replace(body,newRows.join(',\n')));
 const assets={...source.b.assets,'track.lua':utf8.encode(lua)};
 const plan=wheelPlan(lua,wheels,source.n,source.width);
 const preview=previewMesh(wheels,source.width,sourceMeshes(assets,trackFit(lua)),source.sag,plan.discs,plan.pitch,plan);
 assets['editor_preview.mesh']=source.right&&!lua.includes('-- Track Workshop drive hub v1')?mirrorMeshX(preview):preview;
 if(source.metadata){
   const meta=structuredClone(source.metadata);
   const roads=meta.wheels.filter(w=>w.role==='road').sort((a,b)=>a.z-b.z);
   if(roads.length!==source.n)throw Error('設計の輪数が一致しません。');
   roads.forEach((w,i)=>{
     if(w.z!==source.wheels[i].z||w.y!==source.wheels[i].y)throw Error('設計と Lua の位置が一致しません。');
     w.z=wheels[i].z;w.y=wheels[i].y;
   });
   assets['workshop-design.json']=utf8.encode(JSON.stringify(meta));
 }
 return packComponent(source.b.xml,assets);
}

export function alignedView(a,b,A,B){
 const projection=mapping(a,b,A,B);
 const expected=Math.atan2(b.y-a.y,Math.abs(b.z-a.z));
 const observed=Math.atan2(A.y-B.y,Math.abs(B.x-A.x));
 if(Math.abs(expected-observed)>Math.PI/9)
  throw Error('傾きが大きすぎます。真横から駆動輪と誘導輪の中心を指定し直してください。');
 return projection;
}
// Two anchors in a perpendicular side view determine scale, rotation and translation.
// Looking from the other side reverses horizontal orientation, while Y stays up.
export function mapping(a,b,A,B){
 const dz=b.z-a.z,dy=b.y-a.y,dx=B.x-A.x,v=B.y-A.y,flip=Math.sign(dx*dz)||1;
 const den=dz*dz+dy*dy;
 if(!den||Math.abs(dx)<40||!Number.isFinite(den))throw Error('駆動輪と誘導輪を離して指定してください。');
 const scale=Math.hypot(dx,v)/Math.sqrt(den);
 const c=(flip*dz*dx-dy*v)/den,s=(flip*dz*v+dy*dx)/den;
 return {scale,project(w){const z=flip*(w.z-a.z),y=a.y-w.y;return {x:A.x+c*z-s*y,y:A.y+s*z+c*y};},
   delta(x,y){return {z:flip*(c*x+s*y)/scale**2,y:(s*x-c*y)/scale**2};}};
}
