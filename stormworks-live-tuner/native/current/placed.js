// Draft headers include the optional upper row. Wheel records use z/y/radius/width/travel/lane
// for each road wheel. Keep XML and slots identical. Only known calibration expressions are editable.
const driveLane=/matrixBasis\(0,ty,tz,[-\d.e+]+,0,0,0,tz,-ty,[-\d.e+]+,y,z\)/;
function setSag(lua,sag) {
  const prev=/^   if n\.y>0 and bz<az then\n    local depth=math\.min\([^\n]*\n[^]*?^   else line\(az,ay,bz,by\) end$/m;
  if(prev.test(lua))return lua.replace(prev,()=>sagLua(sag));
  if(!sag)return lua;
  const run='\n   line(az,ay,bz,by)\n';
  if(lua.split(run).length!==2)throw Error('unsupported sag');
  return lua.replace(run,()=>'\n'+sagLua(sag)+'\n');
}
// Older BINs need no metadata. Keep disabled rollers in a data-only Lua
// comment, outside the physics table, so removing the upper row is reversible.
const storedRow=/^-- TW-return-v1 (\[[^\r\n]*\])\r?$/m;
const asValues=w=>[w.z,w.y,w.r,w.width,w.travel,w.x];
function fromValues(values,role){
  const [z,y,r,width,travel,x]=values;
  return {role,z,y,r,width,travel,x};
}
function returnData(src){
  const active=src.wheels.slice(src.n+2);
  if(active.length)return active;
  const m=src.lua.match(storedRow);
  if(!m||m[1].length>12288)return [];
  try{
    const rows=JSON.parse(m[1]);
    if(!Array.isArray(rows)||rows.length>28)return [];
    const saved=rows.map(a=>fromValues(a,'return'));
    if(saved.some(w=>!asValues(w).every(Number.isFinite)||w.r<.08||w.r>2||w.width<.05||w.width>2||Math.abs(w.x)>2||Math.abs(w.z)>15||Math.abs(w.y)>5||w.travel<0||w.travel>1.5))return [];
    return saved;
  }catch{return []}
}
// Match complete, known expressions only. Restore the exact baseline at 100%.
// The grip factors stretch the axes of the original capped friction circle.
// Scaling before conversion to world forces leaves the normal load untouched.
const rideLimits=[[50,200],[25,200],[0,150],[0,150]];
const rideDefaults=[100,100,100,100];
const rideK='local k=mass*9.81/(N*0.15)';
const rideD='local damping=1.6*math.sqrt(k*mass/N)';
const rideContact='   local fy=p.fn*p.ny-jz/dt*p.nz';
const rideTag=/^ -- TW-ride-v1 (\d{1,3}) (\d{1,3}) (\d{1,3}) (\d{1,3})$/m;
function validRide(v){
  return v.length===4&&v.every((x,i)=>Number.isInteger(x)&&x>=rideLimits[i][0]&&x<=rideLimits[i][1]);
}
function rideLines(v){
  const [spring,damping,forward,side]=v;
  const scaled=(expr,p)=>p===100?expr:expr+'*'+(p/100);
  const tag=v.every(x=>x===100)?'':'-- TW-ride-v1 '+v.join(' ')+'\n ';
  const grip=(side===100?'':'   '+scaled('jx=jx',side)+'\n')+
             (forward===100?'':'   '+scaled('jz=jz',forward)+'\n');
  return [tag+scaled(rideK,spring)+'\n '+scaled(rideD,damping),grip+rideContact];
}
function readRide(lua){
  const m=lua.match(rideTag);
  const v=m?m.slice(1).map(Number):rideDefaults;
  const unsupported=[0,0,0,0];
  if(!validRide(v)||(!m&&lua.includes('TW-ride-'))||lua.split('TW-ride-').length>(m?2:1))return unsupported;
  const [vertical,contact]=rideLines(v);
  if(lua.includes(' -- TW-drive-v1\n')||hasVariableBrake(lua)){
    return hubDriveMode(lua,v)>=0&&lua.split(' '+vertical+'\n').length===2?v:unsupported;
  }
  for(const part of [' '+vertical+'\n','   -- Tangent is (0,-nz,ny); normal is (0,ny,nz).\n'+contact+'\n','   local jx,jz=p.jx,p.jz-p.coefficient*rotorCorrection\n']){
    if(lua.split(part).length!==2)return unsupported;
  }
  return v;
}
function writeRide(lua,v){
  const before=readRide(lua);
  if(before.every((x,i)=>x===v[i]))return lua;
  if(!before[0]||!validRide(v))throw Error('unsupported ride');
  const [k,g]=rideLines(before),[k2,g2]=rideLines(v);
  lua=lua.replace(' '+k+'\n',' '+k2+'\n');
  const mode=hubDriveMode(lua,before);
  if(mode>=0)lua=lua.replace(driveSection(mode,before,lua),driveSection(mode,v,lua));
  else lua=lua.replace('   -- Tangent is (0,-nz,ny); normal is (0,ny,nz).\n'+g+'\n','   -- Tangent is (0,-nz,ny); normal is (0,ny,nz).\n'+g2+'\n');
  if(!readRide(lua).every((x,i)=>x===v[i]))throw Error('ride mismatch');
  return lua;
}
// Keep the editable wheel table and the preview in design coordinates.
// Shift the spring origin once when Lua loads, before any contact queries.
const heightStart='local path,total,phase,spin,elapsed={},1,0,0,0\n';
const heightDemo='w.y=w.baseY+0.18+0.14*math.sin(elapsed*2+(i-1)*1.6)';
const loadedDemo='w.y=w.baseY+(w.rest-w.min)*(.5+.5*math.sin(elapsed*2+(i-1)*1.6))';
const heightLoop='for i=1,N do local w=wheels[i]; w.baseY=w.baseY-twSag[i]; w.y=w.baseY end';
const heightBlock=/^-- TW-height-v1 ([0-9.e+-]+)\nlocal twSag=\{([0-9.e+,\-]+)\}\n[^\n]+\n/m;
function heightInfo(src,enabled,pending){
  const lua=src.lua,m=lua.match(heightBlock);
  if(m||lua.includes('TW-height-')||lua.includes('twSag')){
    if(!m||!enabled||!lua.includes(heightStart+m[0])||!m[0].endsWith(heightLoop+'\n')||
       lua.split('TW-height-').length!==2||lua.split('twSag').length!==3||(!hasVariableBrake(lua)&&!lua.includes(loadedDemo)))throw Error('height version');
    const span=Number(m[1]),distances=m[2].split(',').map(Number);
    if(!Number.isFinite(span)||span<0||span>1024||distances.length!==src.n||
       distances.some((d,i)=>!Number.isFinite(d)||d<0||d>src.wheels[i].travel+1e-7))throw Error('height data');
    return [1,span];
  }
  if(!enabled||[heightStart,hasVariableBrake(lua)?'  do -- road contact':heightDemo,'local anchor=w.baseY+REST','local bump=4*k*math.max(0,comp[i]-0.26)',
     'w.y=anchor-clamp(ext,MIN_EXT,REST)'].some(line=>lua.split(line).length!==2))return [-1,0];
  return [+pending,0];
}
function writeHeight(lua,mode,span,drop,roads){
  if(lua.includes('TW-height-'))lua=lua.replace(heightBlock,'').replace(loadedDemo,heightDemo);
  if(mode!==1)return lua;
  if(!drop||drop.length!==roads.length||drop.some((d,i)=>!Number.isFinite(d)||d<0||d>Math.max(0,roads[i].travel-.02)+1e-7))throw Error('height bounds');
  const block='-- TW-height-v1 '+span+'\nlocal twSag={'+Array.from(drop).join(',')+'}\n'+heightLoop+'\n';
  return lua.replace(heightStart,heightStart+block).replace(heightDemo,loadedDemo);
}
// Preserve exact literals on unrelated edits, including custom retention and load scales.
const hubRollingLine=/^local ROLLING=([\d.eE+-]+)(?=[ \t]*(?:--|$))/m;
const hubMassLine=/^local ROTOR_MASS=([\d.eE+-]+)(?=[ \t]*(?:--|$))/m;
const hubPipeCall=/component\.slotTorqueApplyMomentum\(0,ROTOR_MASS(?:\*([\d.eE+-]+))?,rotorRPS\)/;
function validDrivetrain([rolling,count,scale]){
  return Number.isFinite(rolling)&&rolling>=.9&&rolling<=1&&
    Number.isFinite(count)&&count>=0&&count<=100&&Number.isFinite(scale)&&scale>=0&&scale<=5;
}
function drivetrain(lua,mode){
  const unsupported=[-1,-1,-1];
  if(mode<0||lua.split('local ROLLING=').length!==2||lua.split('local ROTOR_MASS=').length!==2||
     lua.split('component.slotTorqueApplyMomentum(0,ROTOR_MASS').length!==2)return unsupported;
  const call=lua.match(hubPipeCall);
  if(!call)return unsupported;
  const result=[Number(lua.match(hubRollingLine)?.[1]),(Number(lua.match(hubMassLine)?.[1])-40)/10.5,Number(call[1]??1)];
  return validDrivetrain(result)?result:unsupported;
}
function writeDrivetrain(lua,mode,values){
  const old=drivetrain(lua,mode);
  if(old.every((x,i)=>x===values[i]))return lua;
  if(old[0]<0||!validDrivetrain(values))throw Error('unsupported drivetrain');
  const [rolling,roads,scale]=values;
  // Drive and idler each contribute 20. Only road wheels add suspended mass.
  if(Math.abs(roads-old[1])>1e-8)lua=lua.replace(hubMassLine,'local ROTOR_MASS='+(Math.round(80+21*roads)/2));
  if(rolling!==old[0])lua=lua.replace(hubRollingLine,'local ROLLING='+rolling);
  if(scale!==old[2])lua=lua.replace(hubPipeCall,'component.slotTorqueApplyMomentum(0,ROTOR_MASS'+(scale===1?'':'*'+scale)+',rotorRPS)');
  return lua;
}
function writeAxles(lua,opts,plan,ride){
  const fields=[];
  for(let i=3;i<opts.length;i++)if(i!==621&&(i===3||i>=7)&&opts[i]!== (i===9?.28:0))fields.push([i,opts[i]]);
  lua=lua.replace(axleTag,'');
  if(fields.length)lua='-- TW-axles-v1 '+JSON.stringify(fields)+'\n'+lua;
  const {counts,gaps,springs,damping,pitch}=plan;
  function exchange(old,next){
    if(lua.split(old).length!==2)throw Error('unsupported track template');
    lua=lua.replace(old,()=>next);
  }
  const render=/^  -- TW-discs-begin\n[^]*?^  -- TW-discs-end\n/m;
  const wheel=/^  local m=matrixBasis\(0,-s\*scale,c\*scale,w.width\/[^\n]*\n  local ok\n  if w.mesh==2 then [^\n]*\n  if ok==false then [^\n]*\n/m;
  if(render.test(lua)){
    const original=lua.match(render)[0].replace(/^  m\[13\]=w.x\+\(disc-.*\n/m,'').match(wheel);
    if(!original)throw Error('disc block');
    lua=lua.replace(render,original[0]).replace(/^local twCopies=.*\n/m,'').replace('for twIndex,w in ipairs(wheels) do','for _,w in ipairs(wheels) do');
  }
  if(counts.some(n=>n>1)){
    const original=lua.match(wheel);
    if(!original)throw Error('wheel render');
    const loop=' for _,w in ipairs(wheels) do\n  local angle=spin';
    exchange(loop,' for twIndex,w in ipairs(wheels) do\n  local angle=spin');
    exchange('function onRender()', 'local twCopies={'+counts.join(',')+'};local twGaps={'+gaps.join(',')+'}\nfunction onRender()');
    exchange(original[0],`  -- TW-discs-begin
  local copies=twCopies[twIndex]
  for disc=1,copies do
${original[0].replace('  local ok\n','  m[13]=w.x+(disc-(copies+1)/2)*(w.width+twGaps[twIndex])\n  local ok\n')}  end
  -- TW-discs-end
`);
  }
  lua=lua.replace(/^local twSpring=.*\n/m,'').replace(/^      local k=k\*twSpring\[i\].*\n/m,'');
  if(springs.some(Boolean)||damping.some(Boolean)){
    if(!ride[0])throw Error('independent springs unavailable');
    const k=springs.map(v=>(v||ride[0])/ride[0]);
    const d=damping.map((v,i)=>Math.sqrt(k[i])*(v||ride[1])/ride[1]);
    const bump='      local bump=4*k*math.max(0,comp[i]-0.26)';
    exchange(bump,'      local k=k*twSpring[i];local damping=damping*twDamp[i]\n'+bump);
    lua='local twSpring={'+k.join(',')+'};local twDamp={'+d.join(',')+'}\n'+lua;
  }
  if(pitch!==.28||lua.includes('-- TW-pitch')){
    lua=lua.replace(/^  m\[2\]=ty\*PITCH.*-- TW-pitch\n/m,'');
    if(!/^local PITCH=[\d.e+-]+$/m.test(lua))throw Error('pitch');
    lua=lua.replace(/^local PITCH=[\d.e+-]+$/m,'local PITCH='+pitch);
    lua=lua.replace('spin=(-phase*PITCH/.28*2*PI/8)','spin=(-phase*2*PI/8)');
    if(pitch!==.28)lua=lua.replace('spin=(-phase*2*PI/8)','spin=(-phase*PITCH/.28*2*PI/8)');
    if(pitch!==.28)exchange('  if component.renderMesh1(m)==false','  m[2]=ty*PITCH/.28;m[3]=tz*PITCH/.28 -- TW-pitch\n  if component.renderMesh1(m)==false');
  }
  return lua;
}

function bakeLayout(src,wheels,n,width,sag,enabled,rollers,settings,drop,opts,plan) {
  const right=!!settings[4],sign=right?-1:1,center=beltCenterX(width);
  const lines=wheels.map((w,i)=>{
    const j=i<n?i:i-n+src.n,original=src.wheels[j];
    if(right===src.right&&original&&original.role===w.role&&(i>=n||i<src.n)&&width===src.width&&['r','width','x','travel'].every(k=>w[k]===original[k])){
      if(w.y===original.y&&w.z===original.z)return src.lines[j];
      return src.lines[j].replace(/,z=[^,]+,y=[^,]+,baseY=[^,]+/,',z='+w.z+',y='+w.y+',baseY='+w.y);
    }
    const drive=w.role==='drive';
    return `{x=${sign*(center+w.x)},width=${w.width},z=${w.z},y=${w.y},baseY=${w.y},r=${w.r},rest=${w.travel+.12},min=.12,contact=${w.r+.015},scale=${w.r/(drive?.338:.325)},mesh=${drive?2:0}}`;
  });
  let lua=src.lua.replace(table,(_,old,body)=>_.replace('local N='+old,'local N='+n).replace(body,lines.join(',\n')));
  if(!enabled&&rollers.length){
    const comment='-- TW-return-v1 '+JSON.stringify(rollers.map(asValues));
    if(storedRow.test(lua))lua=lua.replace(storedRow,comment);
    else lua=lua.replace(table,m=>comment+'\n'+m);
  }else if(storedRow.test(lua))lua=lua.replace(/^-- TW-return-v1 \[[^\r\n]*\]\r?\n/m,'');
  const [ox,oy,oz,mass,hub,auto]=settings.slice(5);
  if(mass>0){
    if(![ox,oy,oz].every(v=>Number.isFinite(v)&&Math.abs(v)<=100)||!(mass>=30&&mass<=100000))throw Error('calibration');
    const [x,y,z,m]=calibration(src.lua,hub);
    const key='offsetX='+ox+';offsetY='+oy+';offsetZ='+oz+' -- generated';
    if(!m)throw Error('unsupported calibration');
    if(ox!==x||oy!==y||oz!==z)lua=lua.replace(calibrationPattern,key);
    if(mass!==m)lua=lua.replace(hub?hubMass:legacyMass,hub?'then mass='+mass+' end;mass=clamp':'local mass='+mass+';mass=clamp');
    lua=lua.replace(/^-- TW-COM manual\n/m,'');
    if(!auto)lua='-- TW-COM manual\n'+lua;
    if(calibration(lua,hub).some((v,i)=>v!==settings[i+5]))throw Error('calibration mismatch');
  }
  if(hub){
    lua=lua.replace('local hubPending=true','local hubPending=false').replace(/^-- TW-side right\n/m,'');
    if(right)lua='-- TW-side right\n'+lua;
    if(!lua.includes('local hubPending=false'))throw Error('hub layout');
  }
  if(width!==src.width||right!==src.right)lua=lua.replace(driveLane,`matrixBasis(0,ty,tz,${width/.25},0,0,0,tz,-ty,${sign*center},y,z)`);
  if(sag!==src.sag||sag>0)lua=setSag(lua,sag);
  lua=writeRide(lua,settings.slice(11,15));
  if(hub)lua=setHubDrive(lua,settings[17],settings.slice(11,15));
  if(hub)lua=setHubSound(lua,settings[18]);
  const train=settings.slice(19,22);
  if(hub)lua=writeDrivetrain(lua,settings[17],train);
  lua=writeHeight(lua,settings[15],settings[16],drop,wheels.slice(0,n));
  lua=writeAxles(lua,opts,plan,settings.slice(11,15));
  const assets={...sourceMeshes(src.b.assets,src.fit)};
  if(hub)assets['track_frame.mesh']=driveHubFrame(twMountTemplate,width,plan.discs,assets['track_frame.mesh']);
  const preview=previewMesh(wheels,width,assets,sag,plan.discs,plan.pitch,plan,hub);
  assets['editor_preview.mesh']=right&&!hub?mirrorMeshX(preview):preview;
  const fit=hub?fitTrackMeshes(assets,plan):null;
  lua=writeRoute(lua,plan,sign,width,sag,fit);
  if(fit)lua=writeFit(lua,fit,plan);
  assets['track.lua']=utf8.encode(lua);
  if(src.metadata){
    const m=structuredClone(src.metadata),orig=ordered(m.wheels);
    if(orig.length!==src.wheels.length||orig.some((w,i)=>w.role!==src.wheels[i].role||w.z!==src.wheels[i].z||w.y!==src.wheels[i].y))throw Error('design mismatch');
    m.wheels=wheels.map((w,i)=>({...orig[i<n?Math.min(i,src.n-1):i-n+src.n],...w}));
    if(mass>0){
      m.fields.mass=mass;
      (right?['rcx','rcy','rcz']:['cx','cy','cz']).forEach((key,i)=>m.fields[key]=-settings[i+5]);
    }
    if(settings[11]&&(!settings.slice(11,15).every(x=>x===100)||m.fields.ridePercent)){
      const [spring,damping,forward,side]=settings.slice(11,15);
      m.fields.ridePercent={spring,damping,forward,side};
    }
    if(settings[15]===1)m.fields.rideHeight={mode:'static',span:settings[16],sag:Array.from(drop)};
    else if(settings[15]===0)delete m.fields.rideHeight;
    if(hub&&train[0]>=0){
      const old=drivetrain(src.lua,settings[17]);
      m.fields.fixedLoad=false;m.fields.loadWheelCount=0; // Workshop auto-count
      if(train[0]!==old[0])m.fields.rolling=train[0];
      if(train[2]!==old[2])m.fields.driveLoadScale=train[2];
    }
    m.fields.beltWidth=width;m.fields.sag=sag;
    assets['workshop-design.json']=utf8.encode(JSON.stringify(m));
  }
  // Migrate only a recognized stock mount at explicit Apply. Retain all
  // original nodes, attachment face, voxel and buoyancy data verbatim.
  let xml=src.b.xml;
  const upgrade=hub&&twHubUpgrades.find(([before])=>before===xml);
  if(upgrade){
    const fitted=driveHubFrame(twMountTemplate,width,plan.discs);
    if(fitted.length===assets['track_frame.mesh'].length&&fitted.every((v,i)=>v===assets['track_frame.mesh'][i]))xml=upgrade[1];
  }
  const output=packComponent(xml,assets),check=parseTrack(output);
  check.lua=stripRoute(check.lua);
  if(hub&&drivetrain(check.lua,settings[17]).some((v,i)=>Math.abs(v-train[i])>1e-8))throw Error('drivetrain round trip');
  if(hub&&hubSoundVolume(check.lua)!==settings[18])throw Error('sound round trip');
  if(hub&&hubDriveMode(check.lua,readRide(check.lua))!==settings[17])throw Error('drive round trip');
  if(heightInfo(check,!!(readRide(check.lua)[0]&&mass),false)[0]!==settings[15])throw Error('height round trip');
  if(check.b.xml!==xml||check.n!==n||check.width!==width||check.sag!==sag||check.right!==right||check.wheels.length!==wheels.length||
    check.wheels.some((w,i)=>w.role!==wheels[i].role||['z','y','r','width','travel','x'].some(k=>Math.abs(w[k]-wheels[i][k])>1e-9)))throw Error('round trip');
  const roundTrip=originalOptions(check,check.wheels.find(w=>w.role==='drive'),check.wheels.find(w=>w.role==='idler'));
  if(roundTrip.some((v,i)=>Math.abs(opts[i]-v)>1e-9))throw Error('axle round trip');
  return output;
}
const calibrationPattern=/offsetX=([-+.0-9e]+);offsetY=([-+.0-9e]+);offsetZ=([-+.0-9e]+) -- generated/;
const hubMass=/then mass=([-+.0-9e]+) end;mass=clamp/;
const legacyMass=/local mass=([-+.0-9e]+);mass=clamp/;
function calibration(lua,hub){
  const offset=lua.match(calibrationPattern),mass=lua.match(hub?hubMass:legacyMass);
  if(!offset||!mass)return [0,0,0,0];
  const values=[...offset.slice(1),mass[1]].map(Number);
  if(!values.every(Number.isFinite)||values[3]<30||values[3]>100000||values.slice(0,3).some(v=>Math.abs(v)>100))return [0,0,0,0];
  return values;
}
function trackGeometry(bytes, edits, bake, drop) {
  const src=parseTrack(bytes);
  src.fit=trackFit(src.lua);
  src.lua=stripRoute(src.lua.replace(fitTag,'').replace(/^.* -- TW-fit-step\n/gm,''));
  if (!['mesh_0_name="stock_roller.mesh"','mesh_1_name="stock_link.mesh"',
        'mesh_2_name="stock_drive.mesh"','lua_filename="track.lua"','type="66"']
      .every(tag=>src.b.xml.includes(tag)))throw Error('definition');
  const assets=src.b.assets;
  if(assets['track_frame.mesh'].length===assets['editor_preview.mesh'].length)throw Error('alignment copy');
  const hub=src.lua.includes('-- Track Workshop drive hub v1');
  const pending=hub&&src.lua.includes('local hubPending=true');
  const drive=src.wheels.find(w=>w.role==='drive'),idler=src.wheels.find(w=>w.role==='idler');
  const cal=calibration(src.lua,hub);
  const ride=readRide(src.lua);
  const height=heightInfo(src,!!(ride[0]&&cal[3]),pending);
  const driveMode=hubDriveMode(src.lua,ride);
  const volume=hub?hubSoundVolume(src.lua):-1;
  const train=drivetrain(src.lua,driveMode);
  const settings=edits.length?Array.from(edits.slice(172,194)):[drive.z,drive.y,idler.z,idler.y,+src.right,...cal,+hub,+(cal[3]>0&&!/^-- TW-COM manual$/m.test(src.lua)),...ride,...height,driveMode,volume,...train];
  const requestedTrain=settings.slice(19,22);
  if(train[0]<0?train.some((v,i)=>v!==requestedTrain[i]):!validDrivetrain(requestedTrain))throw Error('drivetrain settings');
  if(volume<0?settings[18]!==-1:!Number.isInteger(settings[18])||settings[18]<0||settings[18]>100)throw Error('track volume');
  if(driveMode<0?settings[17]!==-1:![0,1].includes(settings[17]))throw Error('drive mode');
  const mode=settings[15],span=settings[16];
  if((height[0]===-1?mode!==-1:![0,1].includes(mode))||!Number.isFinite(span)||span<0||span>1024||(mode!==1&&span))throw Error('height mode');
  const requested=settings.slice(11,15);
  if(ride[0]?!validRide(requested):requested.length!==4||requested.some(x=>x!==0))throw Error('ride settings');
  if(![0,1].includes(settings[10])||!Number.isFinite(settings[8])||((settings[8]>0)!==(cal[3]>0)))throw Error('calibration flags');
  if(settings[0]!==drive.z||settings[1]!==drive.y||settings[9]!==+hub||(!hub&&settings[4]!==+src.right)||![0,1].includes(settings[4]))throw Error('fixed hub');
  const header=edits.length>412+6*30?rowStart:edits.length>194+6*30?412:194;
  const n=edits.length?(edits.length-header)/6:src.n;
  const opts=header===rowStart?Array.from(edits.subarray(194,rowStart)):originalOptions(src,drive,idler);
  opts[621]=Number(src.b.xml.includes('label="Suspension Control"'));
  if(header===412)opts.splice(0,218,...edits.slice(194,412));
  const width=edits.length?edits[0]:src.width,sag=edits.length?edits[1]:src.sag;
  if(!Number.isInteger(n)||n<2||n>30||!(width>=.1&&width<=3&&sag>=0&&sag<=1))throw Error('range');
  // Retain the original count on read so an old Hub can be marked for re-apply.
  // Always derive it from the edited geometry on preview and bake.

  if(n!==src.n&&!src.lua.includes('owners={N+1,1,N,N+2}'))throw Error('fixed count');
  const enabled=edits.length?!!edits[2]:src.wheels.length>src.n+2;
  if(edits.length&&(!Number.isInteger(edits[3])||edits[3]<0||edits[3]>28))throw Error('roller count');
  const read=(i,role)=>fromValues(edits.subarray(i,i+6),role);
  const rollers=edits.length?Array.from({length:edits[3]},(_,i)=>read(4+i*6,'return')):returnData(src);
  const roads=edits.length?Array.from({length:n},(_,i)=>read(header+i*6,'road')):src.wheels.slice(0,n);
  if(enabled&&!rollers.length)throw Error('missing rollers');
  if(roads.some((w,i)=>i&&(w.z<roads[i-1].z||(!opts[218]&&w.z===roads[i-1].z))))throw Error('order');
  const ends=[{...drive,r:opts[0],width:opts[1],x:opts[2]},{...idler,r:opts[4],width:opts[5],x:opts[6],z:settings[2],y:settings[3]}].sort((a,b)=>a.z-b.z);
  if(!opts[218]&&enabled&&edits.length&&rollers.some((w,i)=>{
    const old=src.wheels[src.n+2+i];
    return old?.z!==w.z&&(w.z<=ends[0].z||w.z>=ends[1].z);
  }))throw Error('upper row outside endpoints');
  const wheels=[...roads,...ends,...(enabled?rollers:[])];
  const plan=axleLayout(wheels,n,opts,width);
  validate(wheels,plan.discs,plan.mode>0);
  if(hub&&train[0]>=0&&(edits.length||bake))settings[20]=(plan.sprung*10.5+(plan.fixed-2)*20)/10.5;
  if(bake)return bakeLayout(src,wheels,n,width,sag,enabled,rollers,settings,drop,opts,plan);
  const sign=settings[4]?-1:1,center=sign*beltCenterX(width);
  const data=[n,wheels.length,width,sag,settings[4],Number(enabled),rollers.length,...settings,+pending];
  for(const w of rollers)data.push(...asValues(w));
  for(const w of roads)data.push(w.z,w.y,w.r,w.width,w.travel,w.x);
  data.push(...opts);
  for(const w of plan.discs.concat(plan.details)) {
    const x=center+sign*w.x;
    data.push(w.role==='drive'?2:0,w.r,...matrix(x,w.y,w.z,w.r/(w.role==='drive'?.338:.325),w.width/(w.role==='drive'?.21:.19)));
  }
  const struts=armFrames(plan,sign);
  for(const m of struts)data.push(0,0,...m);
  const path=plan.advanced?routePath(plan,sag):sagPath(wheels,sag);
  const edges=path.map((a,i)=>{
    const b=path[(i+1)%path.length];return {a,b,len:Math.hypot(b.y-a.y,b.z-a.z)};
  }).filter(e=>e.len>1e-9);
  const length=edges.reduce((s,e)=>s+e.len,0),count=Math.round(length/plan.pitch);
  const links=count*(plan.link===2?2:1),discTotal=plan.discs.length+plan.details.length+struts.length;
  if(count<1||links+discTotal>512)throw Error('part count limit');
  // Legacy parts still bake a single full-detail preview. Hubs fit the ghost at Apply.
  if(edits.length&&!hub){
    const vertices=name=>assets[name][8]+256*assets[name][9];
    const size=vertices('stock_drive.mesh')+(discTotal-1)*vertices('stock_roller.mesh')+links*vertices('stock_link.mesh');
    if(size>65535)throw Error('preview mesh limit');
  }
  let start=0,j=0;
  for(let i=0;i<count;i++) {
    const s=i*length/count;
    while(j<edges.length-1 && start+edges[j].len<s) start+=edges[j++].len;
    const {a,b,len}=edges[j],dy=(b.y-a.y)/len,dz=(b.z-a.z)/len;
    if(plan.advanced){
      for(const m of plateFrames(plan,width,beltCenterX(width),a.y+dy*(s-start),a.z+dz*(s-start),dy,dz)){
        m[12]*=sign;data.push(1,0,...m);
      }
      continue;
    }
    data.push(1,0,0,dy*(plan.pitch/.28),dz*(plan.pitch/.28),0,width/.25,0,0,0,0,dz,-dy,0,center,a.y+dy*(s-start),a.z+dz*(s-start),1);
  }
  // The workbench draws the currently loaded BIN even during an edit.
  // Divide by its dimensions, not those of the draft being previewed.
  if(src.fit){
    for(let p=30+6*(n+rollers.length)+optSize;p<data.length;p+=18){
      const dim=src.fit[data[p]][0];
      for(let k=0;k<3;k++)for(let j=0;j<3;j++)data[p+2+4*k+j]/=dim[k];
    }
  }
  return Float64Array.from(data);
}
