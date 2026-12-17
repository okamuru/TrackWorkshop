import {beltCenterX} from './mount.js';
import {packComponent,componentId,utf8} from './binary.js';
export function defaultDesign(){return [...Array.from({length:6},(_,i)=>({role:'road',z:(i-2.5)*.7,y:-.5,r:.325,travel:.38})),{role:'drive',z:-2.5,y:0,r:.338,travel:0},{role:'idler',z:2.5,y:0,r:.338,travel:0},...[-1.4,0,1.4].map(z=>({role:'return',z,y:.208,r:.17,travel:0}))].map(w=>({...w,x:0,width:.22}));}
export function reverseDesign(wheels){return wheels.map(w=>({...w,z:-w.z}));}
export function ordered(wheels){return [...wheels.filter(w=>w.role==='road').sort((a,b)=>a.z-b.z),...wheels.filter(w=>w.role==='drive'||w.role==='idler').sort((a,b)=>a.z-b.z),...wheels.filter(w=>w.role==='return')];}
export function validate(wheels,discs=wheels,free=false){
 if(wheels.length>32)throw Error('描画負荷を抑えるため、この版は輪32個までです');
 const n=wheels.filter(w=>w.role==='road').length;if(n<2)throw Error('転輪を2個以上配置してください');
 for(const role of ['drive','idler'])if(wheels.filter(w=>w.role===role).length!==1)throw Error('駆動輪と誘導輪はそれぞれ1個必要です');
 for(const w of wheels)if(![w.z,w.y,w.r,w.travel,w.x,w.width].every(Number.isFinite)||w.r<.08||w.r>2||Math.abs(w.z)>15||Math.abs(w.y)>5||w.travel<0||w.travel>1.5||w.width<.05||w.width>2||Math.abs(w.x)>2)throw Error('位置・半径・ストロークが範囲外です');
 const ws=ordered(wheels),drive=ws[n],idler=ws[n+1];if(!free&&(drive.z>=ws[0].z||idler.z<=ws[n-1].z))throw Error('駆動輪と誘導輪の間に転輪列を配置してください（前後はどちらでも可）');
 wheels=discs;
 for(let i=0;i<wheels.length;i++)for(let j=i+1;j<wheels.length;j++)if(Math.abs(wheels[i].x-wheels[j].x)<(wheels[i].width+wheels[j].width)/2-.005&&Math.hypot(wheels[i].z-wheels[j].z,wheels[i].y-wheels[j].y)<wheels[i].r+wheels[j].r-.015)throw Error('輪が重なっています。間隔か半径を調整してください');
 return ws;
}
function once(s,a,b){if(!s.includes(a))throw Error('Lua template mismatch: '+a);return s.replace(a,b);}
export function generateLua(template,wheels,offset,mass,beltWidth=.3,sag=0,loadWheelCount=0,driveLoadScale=1,rolling=.975,fixedLoad=false){
 if(!Number.isFinite(rolling)||rolling<.9||rolling>1||typeof fixedLoad!=="boolean")throw Error('回転保持率は0.9〜1です');
 if(!Number.isFinite(driveLoadScale)||driveLoadScale<0||driveLoadScale>5)throw Error('駆動負荷倍率は0〜5です');
 if(!Number.isInteger(loadWheelCount)||loadWheelCount<0||loadWheelCount>100)throw Error('負荷用転輪数は0〜100の整数です（0は自動）');
 if(!Number.isFinite(sag)||sag<0||sag>1)throw Error('たるみ量は0〜1 mです');
 const ws=validate(wheels),n=ws.filter(w=>w.role==='road').length;
 let s=template;if(rolling!==.975)s=once(s,'local ROLLING=0.975','local ROLLING='+rolling);const start=s.indexOf('local wheels={}'),end=s.indexOf('local path,total',start);
 const rows=ws.map(w=>`{x=${w.x+beltCenterX(beltWidth)},width=${w.width},z=${w.z},y=${w.y},baseY=${w.y},r=${w.r},rest=${Math.max(.001,w.travel+.12)},min=.12,contact=${w.r+.015},scale=${w.role==='drive'?w.r/.338:w.r/.325},mesh=${w.role==='drive'?2:0}}`);
 s=s.slice(0,start)+`local N=${n}\nlocal wheels={${rows.join(',\n')}}\n`+s.slice(end);
 s=once(s,'local CIRC=8*PITCH',`local CIRC=${8*.28*wheels.find(w=>w.role==='drive').r/(.28/(2*Math.tan(Math.PI/8)))}`);
 s=once(s,'local ROTOR_MASS=103',`local ROTOR_MASS=${(loadWheelCount||(fixedLoad?0:n))*10.5+40}`);
 s=s.replaceAll('for i=1,6 do','for i=1,N do').replaceAll('for i=1,5 do','for i=1,N-1 do').replaceAll('for wi=1,5 do','for wi=1,N-1 do').replaceAll('for i=7,8 do','for i=N+1,N+2 do').replaceAll('for i=1,8 do','for i=1,N+2 do');
 s=s.replace('v==8','v==N+2').replace('v==7','v==N+1').replace('v>=9','v>=N+3').replace('owners={7,1,6,8}','owners={N+1,1,N,N+2}').replace('oi==6','oi==N');
 s=s.replaceAll('mass*9.81/(6*0.15)','mass*9.81/(N*0.15)').replaceAll('k*mass/6','k*mass/N').replaceAll('mass/6','mass/N').replaceAll('mass/18','mass/(3*N)').replaceAll('math.max(6,#points)','math.max(N,#points)');
 s=s.replace('wheels[i].y=-REST','wheels[i].y=wheels[i].baseY');
 s=s.replace('local w=wheels[i]\n  contact[i]', 'local w=wheels[i]\n  local REST,MIN_EXT,CONTACT_R=w.rest,w.min,w.contact\n  local anchor=w.baseY+REST\n  contact[i]');
 s=s.replace('w.y=-REST+0.18','w.y=w.baseY+0.18').replace('local start=-0.14','local start=anchor-0.14');
 s=s.replace('local reach=start+REST+drop+0.12','local reach=start-w.baseY+drop+0.12').replace('local candidate=-start+ray-drop','local candidate=anchor-start+ray-drop');
 s=s.replace('w.y=-clamp(ext,MIN_EXT,REST)','w.y=anchor-clamp(ext,MIN_EXT,REST)').replaceAll('w.y=-REST','w.y=w.baseY');
 s=s.replace('local w=wheels[i]\n   local px','local w=wheels[i]\n   local CONTACT_R=w.contact\n   local px');
 s=s.replace('local d,hit=component.physicsRaycast(0,-.14,z,0,-REST-CONTACT_R-.12,z)','local top=math.max(a.baseY+a.rest,b.baseY+b.rest)-.14\n    local bottom=math.min(a.baseY-a.contact,b.baseY-b.contact)-.12\n    local d,hit=component.physicsRaycast(0,top,z,0,bottom,z)').replace('g[j+1]=-.14-d+(CONTACT_R-PATH_R)','g[j+1]=top-d+.015');
 s=once(s,'local mass=number(1,300);if mass<=0 then mass=300 end;',`local mass=${mass};`);
 const old='offsetX=clamp(number(2,0),-100,100);offsetY=clamp(number(3,0),-100,100);offsetZ=clamp(number(4,0),-100,100)';
 s=once(s,old,`offsetX=${offset[0]};offsetY=${offset[1]};offsetZ=${offset[2]} -- generated body-local calibration`);
 s=s.replace('for i=1,3 do f[i]=comp[i];f[i+3]=dist[i];b[i]=contact[i] end','for i=1,3 do f[i]=comp[i] or 0;f[i+3]=dist[i] or -1;b[i]=contact[i] or false end').replace('f[i+8]=comp[i];f[i+11]=dist[i];b[i+2]=contact[i]','f[i+8]=comp[i] or 0;f[i+11]=dist[i] or -1;b[i+2]=contact[i] or false');
 s=s.replace('contact[7] or false;b[12]=contact[8]','contact[N+1] or false;b[12]=contact[N+2]');
 s=s.replace('component.setOutputLogicSlotBool(0,contact[1] or contact[2] or contact[3] or contact[4] or contact[5] or contact[6] or contact[7] or contact[8])','local any=false;for _,v in pairs(contact) do any=any or v end\n component.setOutputLogicSlotBool(0,any)');
 // All wheel raycasts and forces follow each wheel's lateral lane.
 s=s.replaceAll('component.physicsRaycast(', 'laneRaycast(');
 s=s.replace('local PI=math.pi', `local PI=math.pi
local rayX=0
local function laneRaycast(x,y,z,xx,yy,zz) return component.physicsRaycast(x+rayX,y,z,xx+rayX,yy,zz) end`);
 s=s.replaceAll('local w=wheels[i]', 'local w=wheels[i];rayX=w.x');
 s=s.replaceAll('physicsGetLinearVelocityAtPoint(offsetX,','physicsGetLinearVelocityAtPoint(offsetX+w.x,');
 s=s.replace('{id=i,x=px', '{id=i,wx=w.x,x=px').replace('points[#points+1]=best','best.wx=w.x;points[#points+1]=best');
 s=s.replace('best.nz*f,offsetX,','best.nz*f,offsetX+w.x,').replace('fy,fz,offsetX,','fy,fz,offsetX+(p.wx or 0),');
 s=s.replace('local a,b=wheels[i],wheels[i+1];local g=', 'local a,b=wheels[i],wheels[i+1];rayX=(a.x+b.x)/2;local g=');
 s=s.replace('c*scale,1,0,0,0,c*scale,s*scale,0,w.y,w.z','c*scale,w.width/(w.mesh==2 and .21 or .19),0,0,0,c*scale,s*scale,w.x,w.y,w.z');
 s=s.replace('matrixBasis(0,ty,tz,1,0,0,0,tz,-ty,0,y,z)',`matrixBasis(0,ty,tz,${beltWidth/.25},0,0,0,tz,-ty,${beltCenterX(beltWidth)},y,z)`);
 s=s.replace('for ri=wi,wi+1 do','for ri=1,N do');
 // Road-wheel boundary arcs can turn clockwise as suspension compresses.
 // Positive modulo used to turn a small clockwise arc into almost a full lap.
 s=once(s,'local sweep=(finish-start)%(2*PI)',`local sweep=(finish-start)%(2*PI)
  if i<=3 and oi<=N and sweep>PI then sweep=sweep-2*PI end`);
 s=once(s,'local units=sweep/(2*math.atan(PITCH/(2*w.r)))','local units=math.abs(sweep)/(2*math.atan(PITCH/(2*w.r)))');
 s=once(s,'total=total+w.r*sweep','total=total+w.r*math.abs(sweep)');
 s=once(s,'math.cos(a),-math.sin(a)','math.cos(a)*(p.sweep<0 and -1 or 1),-math.sin(a)*(p.sweep<0 and -1 or 1)');

 // Check geometry before computing the hull; resting tracks retain the cheap cache.
 const keyStart=s.indexOf(' -- Exact geometry cache:');
 const keyEnd=s.indexOf(' local normals={}',keyStart);
 const keyBlock=s.slice(keyStart,keyEnd);
 s=s.slice(0,keyStart)+s.slice(keyEnd);
 s=once(s,'local function rebuild()\n if not fixedOwners then','local function rebuild()\n'+keyBlock+' do');
 s=once(s,'if v>=N+3 then upper[#upper+1]=v end','upper[#upper+1]=v -- upper run includes raised road wheels');
 // A wheel can appear on both lower and upper runs: role is path position, not wheel ID.
 s=once(s,'local start=oi==N and -PI/2','local start=i==3 and -PI/2');
 s=once(s,'local finish=oi==1 and -PI/2','local finish=i==2 and -PI/2');
 s=once(s,'if oi==1 then','if i==2 then');
 if(sag>0)s=once(s,'   line(az,ay,bz,by)',sagLua(sag));
 if(driveLoadScale!==1)s=once(s,'component.slotTorqueApplyMomentum(0,ROTOR_MASS,rotorRPS)',`component.slotTorqueApplyMomentum(0,ROTOR_MASS*${driveLoadScale},rotorRPS)`);
 return optimizeRuntime(s);
}
// Same support envelope as drapePath for components without a custom route.
export function sagLua(sag){
 return `   if n.y>0 and bz<az then
    local depth=math.min(${sag},(az-bz)*.25)
    local steps=math.min(160,math.max(2,math.ceil((az-bz)/.04)))
    local left,right=math.huge,-math.huge
    for _,w in ipairs(wheels)do left=math.min(left,w.z);right=math.max(right,w.z)end
    depth=math.min(depth,${sag}*math.min(1,(az-bz)/math.max(.04,right-left))^2)
    local knots,rise={0},{[0]=0}
    local top=1
    for j=1,steps do
     local lift=0
     if j<steps then
      local t=j/steps;local z=az+(bz-az)*t;local flat=ay+(by-ay)*t
      local y=flat-4*depth*t*(1-t)
      for _,w in ipairs(wheels)do
       local x=z-w.z
       if math.abs(x)<w.r and w.y<=flat then lift=math.max(lift,w.y+math.sqrt(w.r*w.r-x*x)-y)end
      end
     end
     if j==steps or lift>0 then
      while top>=2 do
       local l,r=knots[top-1],knots[top]
       if (rise[r]-rise[l])*(j-r)>(lift-rise[r])*(r-l) then break end
       top=top-1
      end
      top=top+1;knots[top]=j;rise[j]=lift
     end
    end
    local pz,py=az,ay
    for k=2,top do
     local l,r=knots[k-1],knots[k];local slope=(rise[r]-rise[l])/(r-l)
     for j=l+1,r do
      local t=j/steps;local z=az+(bz-az)*t
      local y=ay+(by-ay)*t-4*depth*t*(1-t)+rise[l]+slope*(j-l)
      line(pz,py,z,y);pz,py=z,y
     end
    end
   else line(az,ay,bz,by) end`;
}
export function optimizeRuntime(s){
 // Reuse the upper contact chain while its exact circle tangents still support every wheel.
 // Suspension movement below the upper run must not sort 64 samples per wheel again.
 const upperCache=`local function upperOwnersValid()
 if not fixedOwners then return false end
 for i=4,#fixedOwners do
  local a=wheels[fixedOwners[i]]
  local b=wheels[fixedOwners[i==#fixedOwners and 1 or i+1]]
  local dz,dy=b.z-a.z,b.y-a.y;local d2=dz*dz+dy*dy
  local dr=a.r-b.r
  if d2<=dr*dr+1e-12 then return false end
  local d=math.sqrt(d2);local q=dr/d;local t=math.sqrt(1-q*q)
  local nz,ny=dz/d*q+dy/d*t,dy/d*q-dz/d*t
  local support=a.z*nz+a.y*ny+a.r
  for _,w in ipairs(wheels) do
   if w.z*nz+w.y*ny+w.r>support+1e-9 then return false end
  end
 end
 return true
end
`;
 s=once(s,'local function rebuild()',upperCache+'local function rebuild()');
 s=once(s,'lastGeometry=key\n do','lastGeometry=key\n if not upperOwnersValid() then');
 // Rigid-body point velocity is v_COM + omega cross r, in the same local axes.
 s=s.replaceAll('component.physicsGetLinearVelocityAtPoint(', 'pointVelocity(');
 s=once(s,'local function number(i,default)',`local velocityCache
local function pointVelocity(x,y,z)
 if velocityCache then
  local v=velocityCache
  return v[1]+v[5]*z-v[6]*y,v[2]+v[6]*x-v[4]*z,v[3]+v[4]*y-v[5]*x,true
 end
 return component.physicsGetLinearVelocityAtPoint(x,y,z)
end
local guideClock=0
local function number(i,default)`);
 s=once(s,'local vx,vy,vz,ok=component.physicsGetLinearVelocity()',`velocityCache=nil
 local vx,vy,vz,ok=component.physicsGetLinearVelocity()
 if ok and finite(vx) and finite(vy) and finite(vz) and component.physicsGetAngularVelocity then
  local wx,wy,wz,wok=component.physicsGetAngularVelocity()
  if wok and finite(wx) and finite(wy) and finite(wz) then velocityCache={vx,vy,vz,wx,wy,wz} end
 end`);
 // Only the inter-wheel visual guides run at 20 Hz. Contact and hard-stop rays stay every tick.
 s=once(s,' terrainGuides={}\n if not demo then',` guideClock=guideClock+dt
 if demo then terrainGuides={} end
 if not demo and (guideClock>=.05 or #terrainGuides==0) then
  guideClock=guideClock%.05
  terrainGuides={}`);
 return s;
}
export function generateDefinition(template,wheels,name){
 const doc=new DOMParser().parseFromString(template,'text/xml'),root=doc.documentElement;
 root.setAttribute('name',name);root.setAttribute('lua_filename','track.lua');
 const drive=wheels.find(w=>w.role==='drive'),pos=[0,Math.round(drive.y*4),Math.round(drive.z*4)];
 const setpos=(el,v)=>{const p=el.querySelector('position');['x','y','z'].forEach((k,i)=>p.setAttribute(k,v[i]));};
 for(const el of root.querySelectorAll('surfaces > surface'))if(el.querySelector('position').getAttribute('z')==='-10')setpos(el,pos);
 for(const el of root.querySelectorAll('logic_nodes > logic_node')){
  if(el.getAttribute('type')==='2')setpos(el,pos);
  if(/COM Offset|Supported Mass/.test(el.getAttribute('label')))el.setAttribute('description','生成時に設定済み。この版では入力値を使いません。');
 }
 const vox=root.querySelector('voxels');vox.innerHTML='<voxel flags="1" physics_shape="0"><position/></voxel>';
 const positions=new Map();for(const el of root.querySelectorAll('logic_nodes > logic_node, surfaces > surface')){const p=el.querySelector('position');const v=['x','y','z'].map(k=>Number(p.getAttribute(k)||0));if(v.some(Boolean))positions.set(v.join(','),v);}
 for(const v of positions.values()){const e=doc.createElement('voxel');e.setAttribute('flags','2');const p=doc.createElement('position');['x','y','z'].forEach((k,i)=>p.setAttribute(k,v[i]));e.append(p);vox.append(e);}
 // Reserve separate logic-node cells even when the drive port crosses the fixed logic strip.
 for(const [tag,fn] of [['voxel_min',Math.min],['voxel_max',Math.max]]){const e=root.querySelector(tag);['x','y','z'].forEach((k,i)=>e.setAttribute(k,fn(0,...[...positions.values()].map(v=>v[i]))));}
 const tip=root.querySelector('tooltip_properties');tip.setAttribute('short_description','Custom suspension track');tip.setAttribute('description','Power pipe: '+pos.join(',')+' (+X face). Generated COM calibration.');
 const port=root.querySelector('logic_nodes > logic_node[type="2"]');for(const e of root.querySelectorAll('logic_nodes > logic_node'))if(e!==port){const p=e.querySelector('position');if(['x','y','z'].every((k,i)=>Number(p.getAttribute(k)||0)===pos[i]))throw Error('駆動入力がロジック端子と重なっています。駆動輪を0.25 m移動してください');}
 return '<?xml version="1.0" encoding="utf-8"?>\n'+new XMLSerializer().serializeToString(root);
}
export function buildBin(xml,lua,assets,frame,preview,metadata=null){return packComponent(xml,{'track_frame.mesh':frame,'stock_roller.mesh':assets['stock_roller.mesh'],'stock_link.mesh':assets['stock_link.mesh'],'stock_drive.mesh':assets['stock_drive.mesh'],'editor_preview.mesh':preview,'track.lua':utf8.encode(lua),'track_rattle.ogg':assets['track_rattle.ogg'],...(metadata?{'workshop-design.json':utf8.encode(metadata)}:{})});}
