import {beltCenterX,mountedWheels} from './mount.js';
import {concat} from './binary.js';
export function readMesh(b){const d=new DataView(b.buffer,b.byteOffset,b.byteLength),n=d.getUint16(8,true),v=[];for(let i=0;i<n;i++){const p=14+i*28;v.push([d.getFloat32(p,true),d.getFloat32(p+4,true),d.getFloat32(p+8,true),...b.slice(p+12,p+16),d.getFloat32(p+16,true),d.getFloat32(p+20,true),d.getFloat32(p+24,true)]);}const at=14+n*28,count=d.getUint32(at,true),indices=Array.from({length:count},(_,i)=>d.getUint16(at+4+2*i,true));return {v,indices,header:b.slice(0,14)};}
export function mergeMeshes(parts){const vertices=[],indices=[];for(const {mesh,m} of parts){const base=vertices.length;for(const v of mesh.v){const p=v.slice(0,3),n=v.slice(7);const vec=q=>[0,1,2].map(i=>m[i]*q[0]+m[4+i]*q[1]+m[8+i]*q[2]);const normal=vec(n),l=Math.hypot(...normal)||1;vertices.push([...vec(p).map((v,i)=>v+m[12+i]),...v.slice(3,7),...normal.map(v=>v/l)]);}indices.push(...mesh.indices.map(i=>i+base));}
 if(vertices.length>65535)throw Error('エディタ用メッシュが頂点数上限を超えました。輪を減らすか履帯を短くしてください');
 const out=new Uint8Array(14+vertices.length*28+4+indices.length*2+60),d=new DataView(out.buffer);out.set(parts[0].mesh.header);d.setUint16(8,vertices.length,true);let at=14;
 for(const v of vertices){v.slice(0,3).forEach((x,i)=>d.setFloat32(at+i*4,x,true));out.set(v.slice(3,7),at+12);v.slice(7).forEach((x,i)=>d.setFloat32(at+16+i*4,x,true));at+=28;}
 d.setUint32(at,indices.length,true);at+=4;for(const i of indices){d.setUint16(at,i,true);at+=2;}
 d.setUint16(at,1,true);at+=2;d.setUint32(at,0,true);at+=4;d.setUint32(at,indices.length,true);at+=8;
 for(const fn of [Math.min,Math.max])for(let i=0;i<3;i++){let bound=vertices[0][i];for(const v of vertices)bound=fn(bound,v[i]);d.setFloat32(at,bound,true);at+=4;}
 d.setUint16(at,0,true);d.setUint16(at+2,4,true);at+=4;out.set(new TextEncoder().encode('ID18'),at);at+=4;for(let i=0;i<3;i++){d.setFloat32(at,1,true);at+=4;}d.setUint16(at,0,true);at+=2;return out.slice(0,at);
}
export const matrix=(x,y,z,sy=1,width=1)=>[0,0,sy,0,width,0,0,0,0,sy,0,0,x,y,z,1];
export function hullPath(wheels){const pts=[];for(const w of wheels)for(let i=0;i<64;i++){const a=i*Math.PI/32;pts.push({z:w.z+w.r*Math.cos(a),y:w.y+w.r*Math.sin(a)});}pts.sort((a,b)=>a.z-b.z||a.y-b.y);const cross=(a,b,c)=>(b.z-a.z)*(c.y-a.y)-(b.y-a.y)*(c.z-a.z);const half=ps=>{const h=[];for(const p of ps){while(h.length>1&&cross(h.at(-2),h.at(-1),p)<=0)h.pop();h.push(p);}return h;};return [...half(pts).slice(0,-1),...half([...pts].reverse()).slice(0,-1)];}
// Subtract the free parabola before fitting a taut upper envelope.
// Lift only at supporting points and interpolate between them (Lua twFit).
function drapePath(points,ws,depth,spacing){
 if(!(depth>0))return points;
 const zs=ws.map(w=>w.z),width=Math.max(.04,Math.max(...zs)-Math.min(...zs));
 const out=[];
 for(let i=0;i<points.length;i++){
  const a=points[i],b=points[(i+1)%points.length];out.push(a);
  const span=a.z-b.z;
  if(span<=.04)continue;
  const n=Math.min(160,Math.ceil(span/spacing)),h=Math.min(depth*Math.min(1,span/width)**2,span*.25);
  const knots=[0],rise=[0],start=out.length-1;
  for(let j=1;j<=n;j++){
   const t=j/n,z=a.z-span*t,flat=a.y+(b.y-a.y)*t,y=flat-4*h*t*(1-t);
   let lift=0;
   if(j<n){
    out.push({z,y});
    for(const w of ws){
     const x=z-w.z;
     if(Math.abs(x)<w.r&&w.y<=flat)lift=Math.max(lift,w.y+Math.sqrt(w.r*w.r-x*x)-y);
    }
    if(!lift)continue;
   }
   rise[j]=lift;
   while(knots.length>=2){
    const l=knots[knots.length-2],r=knots[knots.length-1];
    if((rise[r]-rise[l])*(j-r)>(lift-rise[r])*(r-l))break;
    knots.pop();
   }
   knots.push(j);
  }
  for(let k=1;k<knots.length;k++){
   const l=knots[k-1],r=knots[k],slope=(rise[r]-rise[l])/(r-l);
   for(let j=l+1;j<=r&&j<n;j++)out[start+j].y+=rise[l]+slope*(j-l);
  }
 }
 return out;
}
export function sagPath(wheels,sag=0){
 return drapePath(hullPath(wheels),wheels,sag,.04);
}
// Match the 96 support directions and tie order in twBuildPath.
function sampledRim(ws){
 return Array.from({length:96},(_,k)=>{
  const dz=Math.cos(k*Math.PI/48),dy=Math.sin(k*Math.PI/48);
  let best=-Infinity,w;
  for(const v of ws){
   const d=v.z*dz+v.y*dy+v.r;
   if(d>best){best=d;w=v;}
  }
  return {z:w.z+w.r*dz,y:w.y+w.r*dy};
 });
}
// Guide numbers increase along the belt. Normalize traversal to positive
// winding so a reversed user sequence retains the same drive direction.
export function wheelOrder(ws){
 const list=ws.map((w,i)=>i).filter(i=>ws[i].rank).sort((i,j)=>ws[i].rank-ws[j].rank);
 if(list.length<2||new Set(list.map(i=>ws[i].rank)).size!==list.length)return null;
 let area=0;
 for(let j=0;j<list.length;j++){
  const a=ws[list[j]],b=ws[list[(j+1)%list.length]];
  area+=a.z*b.y-b.z*a.y;
 }
 if(area<0)list.reverse();
 return list;
}
function tangentLoop(ws,order){
 const n=order.length,via=order.map(i=>ws[i]);
 const turns=via.map((b,i)=>{
  const a=via[(i+n-1)%n],c=via[(i+1)%n];
  return (b.z-a.z)*(c.y-b.y)-(b.y-a.y)*(c.z-b.z)<-1e-7?-1:1;
 });
 const edges=via.map((a,i)=>{
  const b=via[(i+1)%n],dz=b.z-a.z,dy=b.y-a.y,d=Math.hypot(dz,dy);
  const dr=a.r*turns[i]-b.r*turns[(i+1)%n];
  if(d<=Math.abs(dr)+1e-7)throw Error('接線を引けない輪があります');
  return Math.atan2(dy,dz)-Math.acos(dr/d);
 });
 const pts=[];
 for(let j=0;j<n;j++){
  const w=via[j],a=edges[(j+n-1)%n];
  let span=(edges[j]-a+Math.PI*4)%(Math.PI*2);
  if(n>2&&span>Math.PI+1e-7)span-=Math.PI*2;
  const m=Math.max(1,Math.ceil(Math.abs(span)*16));
  for(let k=0;k<=m;k++){
   const theta=a+span*k/m+(turns[j]<0?Math.PI:0);
   pts.push({z:w.z+w.r*Math.cos(theta),y:w.y+w.r*Math.sin(theta)});
  }
 }
 return pts;
}
export function routePath(plan,sag,strict=false){
 const ws=plan.axes;
 let points=null;
 if(plan.mode===2){
  const order=wheelOrder(ws);
  if(order){
   try{points=tangentLoop(ws,order);}catch(e){if(strict)throw e;}
  }
  if(strict&&!points)throw Error('経路番号を重複なく2点以上指定してください');
 }
 const depth=sag*(1-plan.tension/100);
 if(!points)points=depth>0?sampledRim(ws):hullPath(ws);
 return drapePath(points,ws,depth,.05);
}
// The 68 mm body excludes the inward guide tooth. Keep the inside face fixed.
export function plateFrames(plan,width,x,y,z,ty,tz){
 const h=plan.depth/.068,shift=.0293*(h-1),scale=plan.pitch/.28*(plan.link===1?.82:1);
 const parts=plan.link===2?2:1;
 return Array.from({length:parts},(_,k)=>[0,ty*scale,tz*scale,0,
   width/.25*(parts===2?.47:1),0,0,0,0,tz*h,-ty*h,0,
   x+(parts===2?(k-.5)*width*.53:0),y-tz*shift,z+ty*shift,1]);
}
// Stock roller: Y is the 190 mm axial dimension, X/Z form its round rim.
// Place the widest tube (110 mm) inside the vehicle-side face at X=125 mm.
export const armLane=.065;
export function armFrames(plan,side=1){
 const s=plan?.suspension;
 if(!s?.arms)return [];
 const frames=[],roads=plan.axes.filter(a=>!a.kind);
 for(const w of roads){
  const d=plan.packs[plan.axes.indexOf(w)].at(-1);
  const x=side*(beltCenterX(plan.beltWidth)+d.x),inner=side*armLane,length=Math.abs(inner-x);
  if(length>.001)frames.push(matrix((x+inner)*.5,w.y,w.z,.15,(length+.024)/.19));
 }
 function bar(z,y,b,a,t){
  const dz=b-z,dy=a-y,length=Math.hypot(dz,dy);
  if(length<.0001)return;
  const radial=t/.65,k=radial/length;
  // The stock end faces are at -95.355 mm and +94.645 mm.
  const center=.5+.000355/.19;
  frames.push([radial,0,0,0, 0,dy/.19,dz/.19,0, 0,-dz*k,dy*k,0,
    side*armLane,y+dy*center,z+dz*center,1]);
 }
 for(let j=0;j<roads.length;j++){
  const w=roads[j],v=roads[j+1];
  if(s.motion===2&&v&&w.group===v.group&&v.z-w.z>.001){
   const z=(v.z+w.z)*.5,y=(v.y+w.y)*.5;
   bar(w.z,w.y,v.z,v.y,.11);bar(z,y+s.radius*.65,z,y,.095);j++;
  }else if(s.motion===1){
   const theta=w.angle*Math.PI/180,sn=Math.sin(theta),cs=Math.cos(theta);
   const r=Math.max(s.radius,(w.travel+s.range+.001)/(1-Math.abs(sn)));
   bar(w.z-s.sign*r*cs,w.y+s.sign*r*sn,w.z,w.y,.086);
  }else bar(w.z-s.sign*s.radius*.8,w.y+s.radius*.6,w.z,w.y,.086);
 }
 return frames;
}
// The serialized placement ghost is a single uint16-indexed mesh. The
// workbench and driving Lua use the individual, full-resolution slots.
// For a large ghost use a beveled shoe and a central guide tooth per link.
function compactShoe(source){
 const v=[],indices=[];
 function face(points,c){
  const [a,b,d]=points;
  const [x,y,z]=b.map((t,i)=>t-a[i]),[u,h,w]=d.map((t,i)=>t-a[i]);
  const n=[y*w-z*h,z*u-x*w,x*h-y*u],l=Math.hypot(...n),start=v.length;
  for(const p of points)v.push([...p,c,c,c,255,...n.map(t=>t/l)]);
  for(let i=2;i<points.length;i++)indices.push(start,start+i,start+i-1);
 }
 // Counterclockwise in local X/Z as observed from -Y.
 function extrude(profile,width,c){
  const a=profile.map(([x,z])=>[x,-width,z]),b=profile.map(([x,z])=>[x,width,z]);
  face(a,c);face(b.slice().reverse(),c);
  for(let i=0;i<a.length;i++){
   const j=(i+1)%a.length;
   face([a[i],b[i],b[j],a[j]],c);
  }
 }
 extrude([[-.145,-.039],[.116,-.039],[.136,-.016],[.121,.029],[-.134,.029],[-.165,-.012]],.125,58);
 extrude([[-.056,.029],[.045,.029],[.022,.121],[-.029,.121]],.022,86);
 return {v,indices,header:source.header};
}
// A shaft or an extra disc can also consume a full roller in the preview.
// Use a closed dodecagonal rim only if the shoe substitution isn't enough.
function compactRim(source){
 const v=[],indices=[],n=12;
 for(let k=0;k<2;k++)for(let i=0;i<n;i++){
  const a=i*2*Math.PI/n,x=Math.cos(a),z=Math.sin(a);
  v.push([.297*x,k?.095:-.095,.297*z,86,86,86,255,x,0,z]);
 }
 for(let i=0;i<n;i++){
  const j=(i+1)%n;
  indices.push(i,j,n+i,n+i,j,n+j);
  if(i>=2)indices.push(0,i,i-1,n,n+i-1,n+i);
 }
 return {v,indices,header:source.header};
}
function fitPlacementGhost(parts,link,roller){
 // Leave headroom for Lua, named v1 envelope, sound and three stock meshes
 // inside the SWML 2 MB component budget. Never drop a wheel or shoe.
 const budget=1450000;
 const cost=()=>parts.reduce((sum,p)=>sum+p.mesh.v.length*28+p.mesh.indices.length*2,78);
 if(cost()<=budget)return;
 const shoe=compactShoe(link);
 for(const p of parts)if(p.mesh===link&&link.v.length>shoe.v.length)p.mesh=shoe;
 if(cost()<=budget)return;
 const rim=compactRim(roller);
 for(const p of parts)if(p.mesh===roller&&roller.v.length>rim.v.length)p.mesh=rim;
 if(cost()>budget)throw Error('placement size');
}
export function previewMesh(wheels,beltWidth,assets,sag=0,discs=wheels,pitch=.28,plan=null,fitGhost=false){const roller=readMesh(assets['stock_roller.mesh']),drive=readMesh(assets['stock_drive.mesh']),link=readMesh(assets['stock_link.mesh']);const parts=mountedWheels(plan?.advanced?discs.concat(plan.details):discs,beltWidth).map(w=>({mesh:w.role==='drive'?drive:roller,m:matrix(w.x,w.y,w.z,w.r/(w.role==='drive'?.338:.325),w.width/(w.role==='drive'?.21:.19))}));
 for(const m of armFrames(plan))parts.push({mesh:roller,m});
 const path=plan?.advanced?routePath(plan,sag,true):sagPath(wheels,sag),segments=path.map((a,i)=>{const b=path[(i+1)%path.length];return {a,b,l:Math.hypot(b.z-a.z,b.y-a.y)};}).filter(e=>e.l>1e-10),total=segments.reduce((v,s)=>v+s.l,0),count=Math.max(1,Math.round(total/pitch));
 for(let i=0;i<count;i++){let t=i*total/count;let s=segments[0];for(const a of segments){s=a;if(t<=a.l)break;t-=a.l;}const f=t/s.l,dy=(s.b.y-s.a.y)/s.l,dz=(s.b.z-s.a.z)/s.l;if(plan?.advanced){for(const m of plateFrames(plan,beltWidth,beltCenterX(beltWidth),s.a.y+(s.b.y-s.a.y)*f,s.a.z+(s.b.z-s.a.z)*f,dy,dz))parts.push({mesh:link,m});continue;}parts.push({mesh:link,m:[0,dy*(pitch/.28),dz*(pitch/.28),0,beltWidth/.25,0,0,0,0,dz,-dy,0,beltCenterX(beltWidth),s.a.y+(s.b.y-s.a.y)*f,s.a.z+(s.b.z-s.a.z)*f,1]});}
 if(fitGhost)fitPlacementGhost(parts,link,roller);
 return mergeMeshes(parts);
}
export function frameMesh(wheels,assets){const w=wheels.find(w=>w.role==='drive');return mergeMeshes([{mesh:readMesh(assets['stock_mount_x.mesh']),m:[1,0,0,0,0,1,0,0,0,0,1,0,0,Math.round(w.y*4)/4,Math.round(w.z*4)/4,1]}]);}

// The three render slots have independent dimensions. Keep these in mesh-local
// order (travel/width/depth for links, radial/width/radial for wheels).
const fitNames=['stock_roller.mesh','stock_link.mesh','stock_drive.mesh'];
const fitTag=/^-- TW-fit-v1 (\[[^\r\n]+\])\n/m;
export function trackFit(lua){
 const tag=lua.match(fitTag);
 if(!tag){
  if(lua.includes('-- TW-fit-'))throw Error('unsupported mesh fit');
  return null;
 }
 const fit=JSON.parse(tag[1]);
 if(!Array.isArray(fit)||fit.length!==3||fit.some(item=>!Array.isArray(item)||item.length!==2||
   !Array.isArray(item[0])||item[0].length!==3||item[0].some(x=>!Number.isFinite(x)||x<.01||x>32)||
   typeof item[1]!=='string'||!/^[a-f0-9]*$/.test(item[1])||item[1].length%2))throw Error('invalid mesh fit');
 return fit;
}
function resizeAsset(bytes,dim,undo=false){
 if(dim.every(v=>v===1))return bytes.slice();
 const out=bytes.slice(),d=new DataView(out.buffer,out.byteOffset,out.length);
 const n=d.getUint16(8,true),idx=14+n*28,tail=idx+4+d.getUint32(idx,true)*2;
 if(!n||d.getUint16(tail,true)!==1||tail+38>out.length)throw Error('invalid workshop mesh');
 const read=i=>d.getFloat32(i,true),put=(i,v)=>d.setFloat32(i,v,true);
 const mul=(x,k)=>undo?x/dim[k]:x*dim[k];
 for(let p=14;p<idx;p+=28){
  for(let k=0;k<3;k++)put(p+k*4,mul(read(p+k*4),k));
  // Normals use the inverse transpose, with the original unit length restored.
  const nx=read(p+16)* (undo?dim[0]:1/dim[0]);
  const ny=read(p+20)* (undo?dim[1]:1/dim[1]);
  const nz=read(p+24)* (undo?dim[2]:1/dim[2]);
  const mag=Math.sqrt(nx*nx+ny*ny+nz*nz)||1;
  put(p+16,nx/mag);put(p+20,ny/mag);put(p+24,nz/mag);
 }
 for(let k=0;k<6;k++)put(tail+14+4*k,mul(read(tail+14+4*k),k%3));
 return out;
}
// Store only lost float bytes. Repeated changes of width or diameter always
// start from the exact input asset, without another mesh slot or sidecar.
export function sourceMeshes(assets,fit){
 if(!fit)return assets;
 const original={...assets};
 for(const [i,name] of fitNames.entries()){
  const [dim,patch]=fit[i],bytes=resizeAsset(assets[name],dim,true);
  const d=new DataView(bytes.buffer,bytes.byteOffset,bytes.length);
  const end=14+28*d.getUint16(8,true),bounds=end+18+2*d.getUint32(end,true);
  let offset=0;
  for(let j=0;j<patch.length;){
   const delta=parseInt(patch.slice(j,j+2),16);j+=2;
   offset+=delta;
   if(delta===255)continue;
   const word=(offset-14)%28;
   if(j+2>patch.length||offset>=bytes.length||
      !(offset>=14&&offset<end&&(word<12||word>=16)||offset>=bounds&&offset<bounds+24))
    throw Error('mesh restore offset');
   bytes[offset]=parseInt(patch.slice(j,j+2),16);j+=2;
  }
  original[name]=bytes;
 }
 return original;
}
export function fitTrackMeshes(assets,plan){
 // Only actual wheels in slot 0 participate. plan.discs includes the other
 // discs on each axle and active returns, but no caps or suspension parts.
 // For q = radius / width, the worst axis ratio is max(qMax / q0, q0 / qMin).
 // Taking geometric means of both dimensions gives q0 = sqrt(qMin * qMax).
 const discs=plan.discs.filter(w=>w.role!=='drive');
 let low=discs[0],high=discs[0];
 for(const w of discs){
  const q=w.r/w.width,lo=low.r/low.width,hi=high.r/high.width;
  if(q<lo||(q===lo&&w.r<low.r))low=w;
  if(q>hi||(q===hi&&w.r>high.r))high=w;
 }
 const roller={r:Math.sqrt(low.r*high.r),width:Math.sqrt(low.width*high.width)};
 const drive=plan.discs.find(w=>w.role==='drive');
 const plate=plateFrames(plan,plan.beltWidth,0,0,0,0,1)[0];
 const dims=[[roller.r/.325,roller.width/.19,roller.r/.325],
  [plate[2],plate[4],plate[9]],[drive.r/.338,drive.width/.21,drive.r/.338]];
 return fitNames.map((name,i)=>{
  const original=assets[name],dim=dims[i];
  const scaled=resizeAsset(original,dim),reverse=resizeAsset(scaled,dim,true);
  let patch='',last=0;
  for(let j=0;j<original.length;j++)if(original[j]!==reverse[j]){
   while(j-last>=255){patch+='ff';last+=255;}
   patch+=(j-last).toString(16).padStart(2,'0')+original[j].toString(16).padStart(2,'0');
   last=j;
  }
  assets[name]=scaled;
  return [dim,patch];
 });
}

// Drive Hub v1. Keep the +X pipe face at 125 mm. Only move the visual
// housing and shaft. X mirroring of this static asset is handled by the game.
function mountAtDepth(template,depth){
 const stock=readMesh(template);
 // Retain the original housing proportions until the shaft needs the space.
 const housing=Math.min(1,depth/.215);
 for(const v of stock.v){
  const distance=.125-v[0];
  v[0]=distance>.3?.125-depth:.125-distance*housing;
  v[7]/=housing; // inverse transpose, normalized by mergeMeshes
 }
 return mergeMeshes([{mesh:stock,m:[1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1]}]);
}
export function driveHubFrame(template,width,discs,existing=null){
 const drive=discs.filter(w=>w.role==='drive');
 if(!drive.length||!(width>0))throw Error('Missing drive geometry');
 // Terminate inside the outside disc, including per-disc offsets.
 const depth=Math.max(.005,...drive.map(w=>width/2-w.x));
 if(!Number.isFinite(depth))throw Error('Invalid drive depth');
 const next=mountAtDepth(template,depth);
 if(!existing)return next;
 if(existing.length!==next.length)return existing;
 if(existing.every((b,i)=>b===next[i]))return existing;
 // Accept only the original v1 mount or a previous fit of that mount.
 // Preserve user replacements, even those with the same number of vertices.
 const original=mountAtDepth(template,.125-readMesh(template).v.reduce((m,v)=>Math.min(m,v[0]),0));
 if(existing.every((b,i)=>b===original[i]))return next;
 const priorDepth=.125-new DataView(existing.buffer,existing.byteOffset).getFloat32(existing.length-46,true);
 if(!(priorDepth>.004&&priorDepth<4))return existing;
 const prev=mountAtDepth(template,priorDepth);
 // Recovered depth has been rounded to float32. Compare only mesh floats
 // with tolerance, and check topology, colors and metadata byte for byte.
 const a=new DataView(existing.buffer,existing.byteOffset),b=new DataView(prev.buffer,prev.byteOffset);
 const end=14+b.getUint16(8,true)*28;
 for(let i=0;i<prev.length;){
  if(i>=14&&i<end&&(i-14)%28!==12&&((i-14)%28<12||(i-14)%28>=16)){
   if(!(Math.abs(a.getFloat32(i,true)-b.getFloat32(i,true))<1e-6))return existing;
   i+=4;
  }else if(existing[i]!==prev[i])return existing;
  else i++;
 }
 return next;
}
