// Only replace the exact Workshop Drive Hub contact section. User scripts,
// non-Hub components and other physics variants are never converted.
const originalContact=` -- Same native slip/anchor law in both tangent directions. Implicit contact response
 -- is coupled to ONE shared rotor; the old independent longitudinal traction law is removed.
 local coefficientSum,freeImpulse=0,0
 for _,p in ipairs(points) do
  p.fn=p.fn or p.fy
  p.tangent=p.vy*(-p.nz)+p.z*p.ny
  local sx,sz=p.x,p.tangent-(brake and 0 or rotorRPS*CIRC)
  local norm=math.sqrt(sx*sx+sz*sz)
  if norm>5 then sx=sx*5/norm;sz=sz*5/norm end
  lateralSlip=lateralSlip+math.abs(p.x)/math.max(1,#points)
  longitudinalSlip=longitudinalSlip+math.abs(p.tangent-rotorRPS*CIRC)/math.max(1,#points)
  local a=anchors[p.id];local stiffness=brake and 50/p.r*2000 or 0
  if brake then
   a.x=a.x+sx*dt;a.z=a.z+sz*dt
   local len=math.sqrt(a.x*a.x+a.z*a.z);local bound=p.r*.1
   if len>bound then a.x=a.x*bound/len;a.z=a.z*bound/len end
  end
  local c=50/p.r*100;local m=mass/(3*math.max(N,#points))
  local denominator=1+(c*dt+stiffness*dt*dt)/m
  p.jx=-(c*sx+stiffness*a.x)*dt/denominator
  p.jz=-(c*sz+stiffness*a.z)*dt/denominator
  p.coefficient=c*dt/denominator
  if p.fn<=0 or dt<=0 then p.jx=0;p.jz=0;p.coefficient=0 end
  coefficientSum=coefficientSum+p.coefficient;freeImpulse=freeImpulse+p.jz
 end
 local rotorCorrection=brake and 0 or freeImpulse/(ROTOR_MASS+coefficientSum)
 for _,p in ipairs(points) do
  if dt>0 and p.fn>0 then
   local jx,jz=p.jx,p.jz-p.coefficient*rotorCorrection
   local limit=4*(2*mass)*dt;local mag=math.sqrt(jx*jx+jz*jz)
   if mag>limit then
    jx=jx*limit/mag;jz=jz*limit/mag;anchors[p.id]={x=0,z=0}
    saturatedContacts=saturatedContacts+1
   end
   -- Tangent is (0,-nz,ny); normal is (0,ny,nz).
   local fy=p.fn*p.ny-jz/dt*p.nz
   local fz=p.fn*p.nz+jz/dt*p.ny
   if component.physicsImpulse(jx/dt,fy,fz,offsetX+(p.wx or 0),offsetY+p.y,offsetZ+p.wz,true)==false then
    physicsFailures=physicsFailures+1
   else loadImpulse=loadImpulse+jz;supportForce=supportForce+p.fn*p.ny end
  end
 end
 if brake then rotorRPS=0
 else rotorRPS=(rotorRPS-loadImpulse/(ROTOR_MASS*CIRC))*ROLLING^(dt*60) end
`;
const stockContact=` -- TW-drive-v1
 -- The small track uses one angular speed and a 0.4 m running radius.
 -- The 8-link sprocket pitch belongs to the renderer only.
 local runningRadius=.4
 local circumference=2*PI*runningRadius
 local slipSum,loaded=0,0
 local step=dt*60
 local forwardGrip,sideGrip=1,1
 for _,p in ipairs(points) do
  p.fn=p.fn or p.fy
  if p.fn>0 then loaded=loaded+1 end
 end
 local pointMass=mass/math.max(loaded,1)
 local totalX,budgetX,absX=0,0,0
 -- Give translation its own allowance. Pure roll gets no extra leverage.
 local slide=ok and finite(vx) and vx or 0
 for _,p in ipairs(points) do
  local a=anchors[p.id]
  if dt<=0 or p.fn<=0 then
   a.x=0;a.z=0
  else
   local sx=p.x
   local tangent=p.z*p.ny-p.vy*p.nz
   local sz=tangent-(brake and 0 or rotorRPS*circumference)
   lateralSlip=lateralSlip+math.abs(sx)/loaded
   longitudinalSlip=longitudinalSlip+math.abs(sz)/loaded
   -- Limit the relative velocity before dropping its normal component.
   local normal=p.vy*p.ny+p.z*p.nz
   local norm=math.sqrt(sx*sx+sz*sz+normal*normal)
   if norm>5 then sx=sx*5/norm;sz=sz*5/norm end
   if brake then
    a.x=a.x+sx*dt;a.z=a.z+sz*dt
    local len=math.sqrt(a.x*a.x+a.z*a.z);local bound=runningRadius*.1
    if len>bound then a.x=a.x*bound/len;a.z=a.z*bound/len end
   end
   local scale=50*dt/runningRadius
   local jx=-scale*(100*sx+2000*a.x)
   local jz=-scale*(100*sz+2000*a.z)
   local limit=4*(2*mass)*dt
   local mag=math.sqrt(jx*jx+jz*jz)
   local slipX,slipZ=math.abs(sx+20*a.x),math.abs(sz+20*a.z)
   if mag>limit then
    jx=jx*limit/mag;jz=jz*limit/mag
    a.x=0;a.z=0;saturatedContacts=saturatedContacts+1
   end
   -- Per-axis budgets limit the response to a common pre-tick velocity.
   local ax,ay=offsetX+(p.wx or 0),offsetY+p.y
   local rollRadius2=math.max(.01,(ax*ax+ay*ay)/4)
   local lateralMass=pointMass/(1+ay*ay/rollRadius2)
   local bx=pointMass*.6*slipX
   local bz=pointMass*.6*slipZ
   p.jx=clamp(jx,-bx,bx)
   p.jz=clamp(jz,-bz,bz)
   p.slip=sz
   totalX=totalX+p.jx;absX=absX+math.abs(p.jx)
   local translation=sx*slide>0 and math.min(math.abs(slide),slipX) or 0
   budgetX=budgetX+lateralMass*.2*slipX+pointMass*.22*translation
  end
 end
 -- Remove excess net side impulse proportionally from the dominant
 -- direction only. Opposing impulses in a pivot keep their full couple.
 -- At elevated grip, keep brake hold within the same net roll budget.
 if brake then budgetX=budgetX/math.max(1,sideGrip) end
 local excess=math.abs(totalX)-budgetX
 local reduction=excess>0 and 2*excess/(absX+math.abs(totalX)) or 0
 for _,p in ipairs(points) do
  if p.jx then
   local jx,jz=p.jx*sideGrip,p.jz*forwardGrip
   if p.jx*totalX>0 then jx=jx*(1-reduction) end
   local ax,ay=offsetX+(p.wx or 0),offsetY+p.y
   local fy=p.fn*p.ny-jz/dt*p.nz
   local fz=p.fn*p.nz+jz/dt*p.ny
   if component.physicsImpulse(jx/dt,fy,fz,ax,ay,offsetZ+p.wz,true)==false then
    physicsFailures=physicsFailures+1
   else
    slipSum=slipSum+p.slip
    loadImpulse=loadImpulse+jz;supportForce=supportForce+p.fn*p.ny
   end
  end
 end
 -- All road and end wheels take part in the mean. Unloaded wheels
 -- contribute their current RPS, return rollers are visual only.
 if brake then rotorRPS=0
 elseif dt>0 then
  local blend=1-(1-.5*forwardGrip)^step
  rotorRPS=(rotorRPS+blend*slipSum/((N+2)*circumference))*ROLLING^step
 end
`;
const driveDiag='f[19]=rotorRPS*CIRC';
const stockDiag='f[19]=rotorRPS*(2*PI*.4)';
const gripLine=' local forwardGrip,sideGrip=1,1';
// Only new hubs have the numeric input. The old slot zero controls demo speed.
const brakeTag=' -- TW-variable-brake-v1\n';
function hasVariableBrake(lua){return lua.includes(brakeTag)}
const wheelTag=' -- TW-wheel-brake-v2\n';
function wheelBrake(lua){return lua.includes(wheelTag)}
// Use the previous tick's braked speed at the patch. A rolling wheel still
// transfers contact momentum to the pipe while the brake is being applied.
function wheelContact(section){
  return section
    .replace('tangent-(brake and 0 or rotorRPS*circumference)','tangent-rotorRPS*circumference')
    .replace('a.x=a.x+sx*dt;a.z=a.z+sz*dt','a.x=a.x+p.x*dt;a.z=a.z+tangent*dt')
    .replace('local bound=runningRadius*.1','local bound=runningRadius*.1/pedal')
    .replace('   local scale=50*dt/runningRadius','   local holdX,holdZ=a.x*pedal,a.z*pedal\n   local scale=50*dt/runningRadius')
    .replace('2000*a.x','2000*holdX').replace('2000*a.z','2000*holdZ')
    .replace('20*a.x','20*holdX').replace('20*a.z','20*holdZ')
    .replace(' if brake then rotorRPS=0\n elseif dt>0 then',' if dt>0 then')
    .replace('rotorRPS=(rotorRPS+blend*slipSum/((N+2)*circumference))*ROLLING^step',
             'rotorRPS=rotorRPS+blend*slipSum/((N+2)*circumference)');
}
function driveSection(mode,ride,lua=''){
  const section=baseDriveSection(mode,ride);
  if(!hasVariableBrake(lua))return section;
  if(mode===1&&wheelBrake(lua))return wheelContact(section);
  // Mix after saturation, so a small pedal input does not lock a fast belt.
  // The virtual rotor only receives the rolling share of the contact response.
  if(mode===1)return section.replace('   p.slip=sz',`   if partial then
    local stop=clamp(tangent,-5,5)
    local cap=math.min(limit,pointMass*.6*math.abs(stop)*(1+20*dt))
    local stopping=clamp(-scale*100*stop*(1+20*dt),-cap,cap)
    p.jz=p.jz*(1-pedal)+stopping*pedal
   end
   p.slip=sz`);
  return section.replace(' local rotorCorrection=', ' local rollingLoad=0\n local rotorCorrection=')
    .replace('   local fy=p.fn*p.ny',`   local rollingJz=jz
   if partial then
    local c=50/p.r*100
    local m=mass/(3*math.max(N,#points))
    local response=c*dt*(1+20*dt)
    local stopping=clamp(-response*clamp(p.tangent,-5,5)/(1+response/m),-limit,limit)
    jz=jz*(1-pedal)+stopping*pedal*${ride[2]/100}
   end
   local fy=p.fn*p.ny`)
    .replace('else loadImpulse=loadImpulse+jz;', 'else rollingLoad=rollingLoad+rollingJz;loadImpulse=loadImpulse+jz;')
    .replace('rotorRPS-loadImpulse/', 'rotorRPS-rollingLoad/');
}
function baseDriveSection(mode,ride){
  const [,,front,side]=ride;
  if(mode===1)return stockContact.replace(gripLine,' local forwardGrip,sideGrip='+front/100+','+side/100);
  const grip=(side===100?'':'   jx=jx*'+side/100+'\n')+(front===100?'':'   jz=jz*'+front/100+'\n');
  return originalContact.replace('   local fy=p.fn*p.ny',grip+'   local fy=p.fn*p.ny');
}
export function hubDriveMode(lua,ride){
  if(!ride[0]||!lua.includes('-- Track Workshop drive hub v1'))return -1;
  const mode=+lua.includes(' -- TW-drive-v1\n');
  if(wheelBrake(lua)&&(!mode||!hasVariableBrake(lua)||!matchesWheelIO(lua)))return -1;
  if(lua.split(mode?stockDiag:driveDiag).length!==2||lua.split(driveSection(mode,ride,lua)).length!==2)return -1;
  return mode;
}
export function setHubDrive(lua,mode,ride){
  const previous=hubDriveMode(lua,ride);
  const useWheel=mode===1&&hasVariableBrake(lua);
  if(previous===mode&&(mode===-1||wheelBrake(lua)===useWheel))return lua;
  if(previous<0||![0,1].includes(mode))throw Error('unknown drive');
  const before=driveSection(previous,ride,lua);
  if(useWheel!==wheelBrake(lua))lua=switchWheelIO(lua,useWheel);
  lua=lua.replace(before,driveSection(mode,ride,lua))
         .replace(previous?stockDiag:driveDiag,mode?stockDiag:driveDiag);
  if(hubDriveMode(lua,ride)!==mode)throw Error('drive conversion');
  return lua;
}

// Match the complete original sound loop and the three boundaries around
// contact integration. Leave unrelated scripts and custom sound loops alone.
const oldHubLoop=`local soundActive,soundClock=false,0
local SOUND_BASE_RPS=1 -- original recording speed at one shaft revolution/second
local function stopTrackSound()
 if soundActive and component.sfxStop then component.sfxStop(0) end
 soundActive=false;soundClock=0
end
local function updateTrackSound(rps,dt,enabled)
 if not component.sfxPlayLoop or not component.sfxUpdate then return end
 local speed=math.abs(rps)
 if not enabled or speed<0.01 then stopTrackSound();return end
 local pitch=clamp(speed/SOUND_BASE_RPS,0.25,3)
 local volume=0.4*math.sqrt(clamp(speed/SOUND_BASE_RPS,0,1))
 if not soundActive then
  soundActive=component.sfxPlayLoop(0,0,0,0,0,2,60,volume,pitch,2)~=false
  soundClock=0
 else
  soundClock=soundClock+dt
  if soundClock>=0.1 then
   soundClock=soundClock%0.1
   if component.sfxUpdate(0,0,0,0,2,60,volume,pitch)==false then stopTrackSound() end
  end
 end
end`;
function hubLoop(volume){
  return `local TRACK_MAX_RPS,TRACK_VOLUME=60,${volume}
local soundActive,soundClock,soundAtMax=false,0,false
local function stopTrackSound()
 if soundActive and component.sfxStop then component.sfxStop(0) end
 soundActive=false;soundClock=0;soundAtMax=false
end
local function updateTrackSound(rps,dt,enabled)
 if not component.sfxPlayLoop or not component.sfxUpdate then return end
 local speed=math.min(math.abs(rps),TRACK_MAX_RPS)
 if not enabled or TRACK_VOLUME==0 or speed<0.01 then stopTrackSound();return end
 local atMax=speed>=TRACK_MAX_RPS
 soundClock=soundClock+dt
 if soundActive and soundClock<0.1 and atMax==soundAtMax then return end
 local pitch=speed<1 and math.max(.25,speed) or 1+2*(speed-1)/(TRACK_MAX_RPS-1)
 local volume=.4*(TRACK_VOLUME/100)*math.sqrt(math.min(1,speed))*(.55+.45*speed/TRACK_MAX_RPS)
 soundAtMax=atMax
 if not soundActive then
  soundActive=component.sfxPlayLoop(0,0,0,0,0,2,60,volume,pitch,2)~=false
  soundClock=0
 else
  soundClock=soundClock%0.1
  if component.sfxUpdate(0,0,0,0,2,60,volume,pitch)==false then stopTrackSound() end
 end
end`;
}
const hubSoundParts=[
 ['   if enabled then rotorRPS=rpm end','   if enabled then rotorRPS=clamp(rpm,-TRACK_MAX_RPS,TRACK_MAX_RPS) end'],
 [' if connected and enabled then\n  local _,rok=component.slotTorqueApplyMomentum',
  ` rotorRPS=clamp(rotorRPS,-TRACK_MAX_RPS,TRACK_MAX_RPS)
 -- Shaft speed drives the belt. The rolling loss is feedback to the pipe.
 local beltRPS=rotorRPS
 if connected and enabled and not brake then beltRPS=clamp(shaftRPS,-TRACK_MAX_RPS,TRACK_MAX_RPS) end
 if connected and enabled then
  local _,rok=component.slotTorqueApplyMomentum`],
 [' or rotorRPS*CIRC\n updateTrackSound(rotorRPS,dt,enabled)',' or beltRPS*CIRC\n updateTrackSound(beltRPS,dt,enabled)']
];
// Use one torque exchange to submit wheel momentum and read resolved RPS.
// Keep the earlier 8-port layout reversible, including a custom pipe multiplier.
const wheelIO=[
 [` local brake=boolean(0) or pedal>=1
 local partial=not brake and pedal>0`,wheelTag+` if boolean(0) then pedal=1 end
 local brake=pedal>0`],
 [` if connected then
  local rpm,rok=component.slotTorqueApplyMomentum(0,0,0)
  if rok and finite(rpm) and math.abs(rpm)<10000 then
   shaftRPS=rpm
   if enabled then rotorRPS=clamp(rpm,-TRACK_MAX_RPS,TRACK_MAX_RPS) end
  else connected=false;rotorRPS=0;torqueFailures=torqueFailures+1 end
 end`,` if connected and not enabled then
  local rpm,rok=component.slotTorqueApplyMomentum(0,0,0)
  if rok and finite(rpm) and math.abs(rpm)<10000 then shaftRPS=rpm
  else connected=false;torqueFailures=torqueFailures+1 end
 end`],
 [` if partial then rotorRPS=rotorRPS*(1-pedal) end
 rotorRPS=clamp(rotorRPS,-TRACK_MAX_RPS,TRACK_MAX_RPS)
 -- Shaft speed drives the belt. The rolling loss is feedback to the pipe.
 local beltRPS=rotorRPS
 if connected and enabled and not brake then beltRPS=clamp(shaftRPS,-TRACK_MAX_RPS,TRACK_MAX_RPS) end
 if connected and enabled then
  local _,rok=component.slotTorqueApplyMomentum(0,ROTOR_MASS@scale,rotorRPS)
  if not rok then torqueFailures=torqueFailures+1 end
 end`,` -- Resolve the pipe BEFORE applying rolling loss and the brake for the next tick.
 rotorRPS=clamp(rotorRPS,-TRACK_MAX_RPS,TRACK_MAX_RPS)
 if connected and enabled then
  local rpm,rok=component.slotTorqueApplyMomentum(0,ROTOR_MASS@scale,rotorRPS)
  if rok and finite(rpm) and math.abs(rpm)<10000 then
   shaftRPS=rpm
   rotorRPS=clamp(rpm,-TRACK_MAX_RPS,TRACK_MAX_RPS)
  else connected=false;rotorRPS=0;torqueFailures=torqueFailures+1 end
 end
 -- Preserve the 60 RPS sound and animation calibration at the shaft.
 local beltRPS=rotorRPS*(1-pedal)
 rotorRPS=rotorRPS*ROLLING^step*(1-pedal)`],
 [' if partial and connected then beltRPS=beltRPS*(1-pedal) end\n local beltSpeed=beltRPS*CIRC',
  ' local beltSpeed=beltRPS*CIRC']
];
function wheelParts(lua){
  const scale=lua.match(/component\.slotTorqueApplyMomentum\(0,ROTOR_MASS(\*[\d.eE+-]+)?,rotorRPS\)/)?.[1]||'';
  return wheelIO.map(pair=>pair.map(s=>s.replace('@scale',scale)));
}
function matchesWheelIO(lua){
  return wheelParts(lua).every(pair=>lua.split(pair[1]).length===2);
}
function switchWheelIO(lua,on){
  for(const pair of wheelParts(lua)){
    const from=pair[+!on],to=pair[+on];
    if(lua.split(from).length!==2)throw Error('unsupported brake layout');
    lua=lua.replace(from,to);
  }
  return lua;
}
function hubSoundVolume(lua){
  if(!lua.includes('-- Track Workshop drive hub v1'))return -1;
  const match=lua.match(/^local TRACK_MAX_RPS,TRACK_VOLUME=60,(\d{1,3})$/m);
  const volume=match?Number(match[1]):100;
  if(volume>100||(!match&&lua.includes('TRACK_MAX_RPS'))||
     lua.split(match?hubLoop(volume):oldHubLoop).length!==2||
     (wheelBrake(lua)?!matchesWheelIO(lua):hubSoundParts.some((p,i)=>lua.split(i===2&&hasVariableBrake(lua)?'local beltSpeed=beltRPS*CIRC\n updateTrackSound(beltRPS,dt,enabled)':p[+!!match]).length!==2)))return -1;
  return volume;
}
export function setHubSound(lua,volume){
  const before=hubSoundVolume(lua);
  if(before<0&&volume===-1)return lua;
  if(before<0||!Number.isInteger(volume)||volume<0||volume>100)throw Error('track volume');
  const old=!lua.includes('TRACK_MAX_RPS');
  lua=lua.replace(old?oldHubLoop:hubLoop(before),hubLoop(volume));
  if(old)for(const [from,to] of hubSoundParts)lua=lua.replace(from,to);
  if(hubSoundVolume(lua)!==volume)throw Error('sound conversion');
  return lua;
}

// Generate this layout only for the matching eight-port definition.
// Existing vehicle-local BINs keep their own port contract.
export function configureHubBrakes(lua){
  const ride=[100,100,100,100];
  if(hubDriveMode(lua,ride)!==1||hasVariableBrake(lua))throw Error('brake template');
  const replace=(from,to)=>{
    if(lua.split(from).length!==2)throw Error('hub template mismatch: '+from);
    lua=lua.replace(from,to);
  };
  replace(' local target=clamp(number(0,0),-6,6)',brakeTag+' local pedal=clamp(number(0,0),0,1)');
  replace(` local brake,demo,disabled=boolean(0),boolean(1),boolean(2)
 local enabled=not(demo or disabled)`,` local brake=boolean(0) or pedal>=1
 local partial=not brake and pedal>0
 local enabled=not boolean(1)`);
  replace(`  if demo then
   w.y=w.baseY+0.18+0.14*math.sin(elapsed*2+(i-1)*1.6)
  else`,'  do -- road contact');
  replace(' if demo then terrainGuides={} end\n if not demo and (guideClock>=.05 or #terrainGuides==0) then',
          ' if guideClock>=.05 or #terrainGuides==0 then');
  replace('speed,enabled,demo)','speed,enabled)');
  replace('b[5]=demo','b[5]=false');
  replace('speed,enabled and vok,demo)','speed,enabled and vok)');
  replace(stockContact,driveSection(1,ride,lua));
  replace(' rotorRPS=clamp(rotorRPS,',' if partial then rotorRPS=rotorRPS*(1-pedal) end\n rotorRPS=clamp(rotorRPS,');
  replace(' local beltSpeed=demo and (math.abs(target)>0.001 and target or 0.7) or beltRPS*CIRC',
          ' if partial and connected then beltRPS=beltRPS*(1-pedal) end\n local beltSpeed=beltRPS*CIRC');
  lua=setHubDrive(lua,1,ride);
  if(/\bdemo\b/i.test(lua)||hubDriveMode(lua,ride)!==1||hubSoundVolume(lua)!==70)throw Error('hub brake conversion');
  return lua;
}
