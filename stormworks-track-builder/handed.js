import {readMesh,mergeMeshes} from './mesh.js';
export function mirrorMeshX(bytes){const mesh=readMesh(bytes);for(let i=0;i<mesh.indices.length;i+=3)[mesh.indices[i+1],mesh.indices[i+2]]=[mesh.indices[i+2],mesh.indices[i+1]];return mergeMeshes([{mesh,m:[-1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1]}]);}
export function rightLua(lua){
 // Local coordinates are baked per side; COM is already in unmirrored body-local axes.
 return lua.replace(/\{x=([-\d.e+]+),width=/g,(_,x)=>`{x=${-Number(x)},width=`).replace(/(matrixBasis\(0,ty,tz,[^\n]+?,0,tz,-ty,)([-\d.e+]+)(,y,z\))/g,(_,a,x,b)=>a+(-Number(x))+b);
}
export function rightDefinition(xml){
 const doc=new DOMParser().parseFromString(xml,'text/xml');
 for(const p of doc.querySelectorAll('position'))if(p.hasAttribute('x'))p.setAttribute('x',-Number(p.getAttribute('x')));
 for(const p of doc.querySelectorAll('[orientation]')){const o=p.getAttribute('orientation');if(o==='0'||o==='1')p.setAttribute('orientation',o==='0'?'1':'0');}
 const a=doc.querySelector('voxel_min'),b=doc.querySelector('voxel_max');if(a&&b){const x=Number(a.getAttribute('x')||0);a.setAttribute('x',-Number(b.getAttribute('x')||0));b.setAttribute('x',-x);}
 const tip=doc.querySelector('tooltip_properties');if(tip)tip.setAttribute('description','Right-hand track. Power input: -X face. Place without editor mirror.');
 return new XMLSerializer().serializeToString(doc);
}
