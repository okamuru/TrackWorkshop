// Placement-only geometry. In track.lua positive shaft speed advances
// the top of the sprocket towards local +Z. Opposite faces have the same
// physical tangent, so it appears reversed when viewed from the other side.
import {readMesh,mergeMeshes,matrix} from './mesh.js';
export function drivePlacementMesh(driveBytes){
 const wheel=readMesh(driveBytes);
 const mark={header:wheel.header,indices:[],v:[]};
 const blue=[39,173,255,255];
 function triangle(a,b,c){
  const [x,y,z]=b.map((n,i)=>n-a[i]),[u,v,w]=c.map((n,i)=>n-a[i]);
  const n=[y*w-z*v,z*u-x*w,x*v-y*u],length=Math.hypot(...n);
  if(length<1e-10)throw Error('degenerate arrow');
  const base=mark.v.length;
  for(const p of [a,b,c])mark.v.push([...p,...blue,...n.map(t=>t/length)]);
  mark.indices.push(base,base+2,base+1);
 }
 // Closed triangular prisms remain visible from either side in the editor.
 function prism(a,b,c,delta){
  const [d,e,f]=[a,b,c].map(p=>p.map((t,i)=>t+delta[i]));
  triangle(a,c,b);triangle(d,e,f);
  for(const [p,q,r,s] of [[a,b,e,d],[b,c,f,e],[c,a,d,f]]){
   triangle(p,q,r);triangle(p,r,s);
  }
 }
 for(const x of [-.263,.139]){
  const point=(t,r)=>[x,r*Math.cos(t),r*Math.sin(t)];
  const delta=[.012,0,0];
  // Curved body sweeps from near the bottom, over the rear, to the top.
  for(let k=0;k<20;k++){
   const a=-2.65+k*.14,b=a+.14;
   prism(point(a,.209),point(a,.270),point(b,.270),delta);
   prism(point(a,.209),point(b,.270),point(b,.209),delta);
  }
  prism(point(.13,.139),point(.13,.335),point(.69,.235),delta);
 }
 // Flat directional arrow visible when looking down the placement grid.
 const up=[0,.014,0],a=[-.18,.402,-.225],b=[-.18,.402,.065],c=[-.07,.402,.065],d=[-.07,.402,-.225];
 prism(a,b,c,up);prism(a,c,d,up);
 prism([-.26,.402,.065],[-.125,.402,.275],[.01,.402,.065],up);
 return mergeMeshes([{mesh:wheel,m:matrix(-.125,0,0,1,.22/.21)},
   {mesh:mark,m:[1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1]}]);
}
