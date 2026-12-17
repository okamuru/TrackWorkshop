-- Codex Suspension Track V13: stock meshes, six suspended road wheels, raised ends, three return rollers.
-- Local axes: +Y up, +Z forward, X axle. Logic slots are zero based.
-- Experimental raycast suspension. Rendered links are NOT collision bodies.
local PI=math.pi
-- Stock roller flat radius ~=0.297 m, link running face ~=+0.0293 m inward.
-- Separate visual fitting from V1 contact physics to retain working suspension.
local R,PATH_R,CONTACT_R,REST,MIN_EXT=0.30,0.325,0.34,0.50,0.12
local PITCH=0.28
-- Stock-inspired contact law: velocity damping + brake contact displacement.
-- Native uses 50/r * (100*slip + 2000*anchor), a 5 m/s slip cap and 0.1*r anchor cap.
local anchors={}
local lateralSlip,longitudinalSlip,saturatedContacts=0,0,0
local CIRC=8*PITCH
-- Virtual native suspension wheels: 6 * (15 * 0.7); fixed ends: 2 * 20.
-- Torque-network weight is separate from the unchanged 30 mass component definition.
local ROTOR_MASS=103
local ROLLING=0.975 -- native connected track island (not pipe connection status)
local endContacts,hardStops=0,0
local rotorRPS,shaftRPS,connected,loadImpulse,torqueFailures=0,0,false,0,0
local terrainGuides={}
local wheels={}
for i=1,6 do wheels[i]={z=(i-3.5)*0.70,y=-REST,r=PATH_R,scale=1,mesh=0} end
-- Raised end wheels and three upper return rollers. Same stock mesh resources.
wheels[7]={z=-2.50,y=0.00,r=PITCH/(2*math.tan(math.pi/8)),scale=1,mesh=2}
wheels[8]={z=2.48,y=0.04,r=PITCH/(2*math.tan(math.pi/8)),scale=1,mesh=0}
for i=1,3 do wheels[8+i]={z=(i-2)*1.40,y=0.208,r=0.17,scale=0.45,mesh=0} end
local path,total,phase,spin,elapsed={},1,0,0,0
local COUNT=48
local renderFailures,physicsFailures=0,0
local supportMass,supportForce,offsetX,offsetY,offsetZ=300,0,0,0,0
local function clamp(x,a,b) return math.max(a,math.min(b,x)) end
local function finite(x) return type(x)=='number' and x==x and math.abs(x)<1e12 end
local function number(i,default)
 local v,ok=component.getInputLogicSlotFloat(i)
 if ok and finite(v) then return v end
 return default
end
local function boolean(i)
 local v,ok=component.getInputLogicSlotBool(i)
 return ok and v==true
end
-- Estimate a Y/Z terrain normal from two parallel neighboring rays. The API itself
-- returns distance only. At an edge/missing neighbor, retain the radial normal.
local function contactNormal(y,z,dy,dz,reach,d)
 local ny,nz=-dy,-dz
 local e=0.025;local ty,tz=-dz,dy;local probeReach=reach+0.1
 local a,ha=component.physicsRaycast(0,y+ty*e,z+tz*e,0,y+ty*e+dy*probeReach,z+tz*e+dz*probeReach)
 local b,hb=component.physicsRaycast(0,y-ty*e,z-tz*e,0,y-ty*e+dy*probeReach,z-tz*e+dz*probeReach)
 if ha and hb and finite(a) and finite(b) and a>=0 and b>=0 and a<=probeReach and b<=probeReach then
  local ay,az=2*ty*e+dy*(a-b),2*tz*e+dz*(a-b)
  local len=math.sqrt(ay*ay+az*az)
  if len>1e-6 then
   ny,nz=az/len,-ay/len
   if ny*dy+nz*dz>0 then ny,nz=-ny,-nz end
  end
 end
 return d,ny,nz
end
local function contactRay(y,z,dy,dz,reach)
 local d,hit=component.physicsRaycast(0,y,z,0,y+dy*reach,z+dz*reach)
 if not hit or not finite(d) or d<0 or d>reach then return nil end
 return contactNormal(y,z,dy,dz,reach,d)
end
-- One persistent loop per track; update at 10 Hz rather than restart each tick.
local soundActive,soundClock=false,0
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
end
local function cross(o,a,b) return (a.z-o.z)*(b.y-o.y)-(a.y-o.y)*(b.z-o.z) end
-- Find exposed circles, then replace sampled edges with exact external tangents/arcs.
local fixedOwners,lastGeometry
local function rebuild()
 if not fixedOwners then
 local pts={}
 for wi,w in ipairs(wheels) do
  for j=0,63 do local a=j*2*PI/64
   pts[#pts+1]={z=w.z+w.r*math.cos(a),y=w.y+w.r*math.sin(a),owner=wi}
  end
 end
 table.sort(pts,function(a,b)return a.z<b.z or (a.z==b.z and a.y<b.y)end)
 local lo,hi={},{}
 for _,p in ipairs(pts)do
  while #lo>=2 and cross(lo[#lo-1],lo[#lo],p)<=0 do table.remove(lo)end
  lo[#lo+1]=p
 end
 for i=#pts,1,-1 do local p=pts[i]
  while #hi>=2 and cross(hi[#hi-1],hi[#hi],p)<=0 do table.remove(hi)end
  hi[#hi+1]=p
 end
 table.remove(lo);table.remove(hi);for _,p in ipairs(hi)do lo[#lo+1]=p end
 local owners={}
 for _,p in ipairs(lo)do if owners[#owners]~=p.owner then owners[#owners+1]=p.owner end end
 if owners[1]==owners[#owners]then table.remove(owners)end
 -- Keep the stock-style upper envelope, but explicitly route the lower run through
 -- every road wheel. A convex hull alone discards locally compressed middle wheels.
 local upper={};local rearIndex
 for i,v in ipairs(owners) do if v==8 then rearIndex=i end end
 if rearIndex then
  for j=1,#owners-1 do local v=owners[(rearIndex+j-1)%#owners+1]
   if v==7 then break end
   if v>=9 then upper[#upper+1]=v end
  end
 end
 owners={7,1,6,8};for _,v in ipairs(upper) do owners[#owners+1]=v end
 fixedOwners=owners
 end
 local owners=fixedOwners
 -- Exact geometry cache: physics and all terrain queries still run every tick.
 local key={}
 for i=1,6 do key[#key+1]=wheels[i].y end
 for i=1,5 do for j=1,5 do key[#key+1]=terrainGuides[i] and terrainGuides[i][j] or false end end
 local same=lastGeometry~=nil
 if same then for i=1,#key do if key[i]~=lastGeometry[i] then same=false;break end end end
 if same then return end
 lastGeometry=key
 local normals={}
 for i,oi in ipairs(owners)do
  local a,b=wheels[oi],wheels[owners[i%#owners+1]]
  local z,y=b.z-a.z,b.y-a.y;local d=math.sqrt(z*z+y*y)
  local q=clamp((a.r-b.r)/d,-1,1);local t=math.sqrt(1-q*q)
  normals[i]={z=z/d*q+y/d*t,y=y/d*q-z/d*t}
 end
 path={};total=0;local arcs,lines=0,0
 for i,oi in ipairs(owners)do
  local w,n=wheels[oi],normals[i];local prev=normals[(i-2)%#owners+1]
  local start=oi==6 and -PI/2 or math.atan(prev.y,prev.z)
  local finish=oi==1 and -PI/2 or math.atan(n.y,n.z)
  local sweep=(finish-start)%(2*PI)
  local units=sweep/(2*math.atan(PITCH/(2*w.r)))
  path[#path+1]={arc=true,w=w,a=start,sweep=sweep,units=units};arcs=arcs+units
  local function line(az,ay,bz,by)
   local len=math.sqrt((bz-az)^2+(by-ay)^2)
   if len>1e-9 then
    path[#path+1]={z=az,y=ay,dz=bz-az,dy=by-ay,len=len,units=len/PITCH}
    lines=lines+len/PITCH;total=total+len
   end
  end
  total=total+w.r*sweep
  if oi==1 then
   local az,ay=w.z,w.y-w.r
   for wi=1,5 do
    local a,b=wheels[wi],wheels[wi+1]
    for j=1,28 do
     local t=j/28;local z=a.z+(b.z-a.z)*t
     local y=a.y-a.r+((b.y-b.r)-(a.y-a.r))*(t*t*(3-2*t))
     -- Ground guides lift the unsupported run over crests between road wheels.
     local guides=terrainGuides[wi]
     if guides then
      local u=t*4;local k=math.min(3,math.floor(u));local f=u-k
      local ga,gb=guides[k+1],guides[k+2]
      if ga and gb then y=math.max(y,ga+(gb-ga)*f) end
     end
     -- Never route through a wheel to satisfy an incompatible terrain sample.
     for ri=wi,wi+1 do local rw=wheels[ri];local dz=z-rw.z
      if math.abs(dz)<rw.r then y=math.min(y,rw.y-math.sqrt(rw.r^2-dz^2)) end
     end
     line(az,ay,z,y);az,ay=z,y
    end
   end
  else
   local v=wheels[owners[i%#owners+1]]
   local az,ay=w.z+w.r*n.z,w.y+w.r*n.y
   local bz,by=v.z+v.r*n.z,v.y+v.r*n.y
   line(az,ay,bz,by)
  end
 end
 COUNT=math.max(1,math.floor(arcs+lines+0.5))
 local correction=(COUNT-arcs)/lines;local cursor=0
 for _,p in ipairs(path)do
  if not p.arc then p.units=p.units*correction end
  p.start=cursor;cursor=cursor+p.units
 end
end
local function sample(d)
 d=d%COUNT
 local lo,hi=1,#path
 while lo<hi do
  local mid=math.floor((lo+hi)/2);local p=path[mid]
  if d<p.start+p.units then hi=mid else lo=mid+1 end
 end
 local p=path[lo]
 do
  do
   local t=clamp((d-p.start)/p.units,0,1)
   if p.arc then local a=p.a+p.sweep*t
    return p.w.y+p.w.r*math.sin(a),p.w.z+p.w.r*math.cos(a),math.cos(a),-math.sin(a)
   end
   return p.y+p.dy*t,p.z+p.dz*t,p.dy/p.len,p.dz/p.len
  end
 end
end
local function matrixBasis(ax,ay,az,bx,by,bz,cx,cy,cz,x,y,z)
 return {ax,ay,az,0,bx,by,bz,0,cx,cy,cz,0,x,y,z,1}
end
local function outputs(contact,comp,dist,speed,enabled,demo)
 local f,b={},{}
 for i=1,32 do f[i]=0;b[i]=false end
 for i=1,3 do f[i]=comp[i];f[i+3]=dist[i];b[i]=contact[i] end
 for i=4,6 do f[i+8]=comp[i];f[i+11]=dist[i];b[i+2]=contact[i] end
 f[7]=total;f[8]=COUNT;f[9]=speed;f[10]=renderFailures;f[11]=physicsFailures
 f[18]=shaftRPS;f[19]=rotorRPS*CIRC;f[20]=loadImpulse;f[21]=torqueFailures
 f[22]=supportMass;f[23]=supportForce;f[24]=offsetX;f[25]=offsetY;f[26]=offsetZ
 f[27]=lateralSlip;f[28]=longitudinalSlip;f[29]=saturatedContacts
 f[30]=endContacts;f[31]=hardStops
 b[11]=contact[7] or false;b[12]=contact[8] or false
 b[10]=offsetX~=0 or offsetY~=0 or offsetZ~=0
 b[9]=connected
 b[4]=enabled;b[5]=demo
 component.setOutputLogicSlotComposite(0,{float_values=f,bool_values=b})
 component.setOutputLogicSlotFloat(0,speed)
 component.setOutputLogicSlotBool(0,contact[1] or contact[2] or contact[3] or contact[4] or contact[5] or contact[6] or contact[7] or contact[8])
end
function onAddToSimulation()
 stopTrackSound()
 for i=1,6 do wheels[i].y=-REST;anchors[i]={x=0,z=0} end
 for i=7,8 do anchors[i]={x=0,z=0} end
 terrainGuides={};fixedOwners=nil;lastGeometry=nil
 elapsed=0;renderFailures=0;physicsFailures=0;rotorRPS=0;shaftRPS=0;torqueFailures=0;rebuild()
end
function onRemoveFromSimulation() stopTrackSound() end
function onParse()
 local v,ok=parser.parseNumber('track_phase_v1',phase)
 if ok and finite(v) then phase=v end
 v,ok=parser.parseNumber('wheel_angle_v1',spin)
 if ok and finite(v) then spin=v%(2*PI) end
end
function onTick(tick_time)
 local dt=clamp(finite(tick_time) and tick_time or 1,0,4)/60
 elapsed=elapsed+dt
 local target=clamp(number(0,0),-6,6)
 local mass=number(1,300);if mass<=0 then mass=300 end;mass=clamp(mass,30,100000)
 supportMass=mass;supportForce=0
 -- Native force/point-velocity offsets are COM-relative, while raycasts are component-relative.
 offsetX=clamp(number(2,0),-100,100);offsetY=clamp(number(3,0),-100,100);offsetZ=clamp(number(4,0),-100,100)
 local brake,demo,disabled=boolean(0),boolean(1),boolean(2)
 local enabled=not(demo or disabled)
 local k=mass*9.81/(6*0.15)
 local damping=1.6*math.sqrt(k*mass/6)
 local speed,vok=0,false
 local vx,vy,vz,ok=component.physicsGetLinearVelocity()
 if ok and finite(vz) then speed=vz;vok=true end
 local c,cok=component.slotTorqueIsConnected(0)
 connected=cok and c==true
 shaftRPS=0;loadImpulse=0
 if connected then
  local rpm,rok=component.slotTorqueApplyMomentum(0,0,0)
  if rok and finite(rpm) and math.abs(rpm)<10000 then
   shaftRPS=rpm
   if enabled then rotorRPS=rpm end
  else connected=false;rotorRPS=0;torqueFailures=torqueFailures+1 end
 end
 if not enabled then rotorRPS=0 end
 local contact,comp,dist={},{},{}
 local points={}
 lateralSlip=0;longitudinalSlip=0;saturatedContacts=0;endContacts=0;hardStops=0
 for i=1,6 do local w=wheels[i]
  contact[i]=false;comp[i]=0;dist[i]=-1
  if demo then
   w.y=-REST+0.18+0.14*math.sin(elapsed*2+(i-1)*1.6)
  else
   -- Start below anchor collision voxel; keep the entire ray lane clear of vehicle blocks.
   local start=-0.14
   local ext,d,hit=REST+1,0,false
   local normalY,normalZ,contactZ,selectedReach=1,0,w.z,0
   -- Sample the lower wheel arc instead of treating the wheel as a single vertical point.
   for j=-2,2 do
    local dz=CONTACT_R*j*0.45;local drop=math.sqrt(CONTACT_R^2-dz^2)
    local reach=start+REST+drop+0.12
    local ray,found=component.physicsRaycast(0,start,w.z+dz,0,start-reach,w.z+dz)
    if found and finite(ray) and ray>=0 and ray<=reach then
     local candidate=-start+ray-drop
     if candidate<ext then ext=candidate;d=ray;hit=true;selectedReach=reach;contactZ=w.z+dz end
    end
   end
   if hit then
    dist[i]=d
    if ext<REST then
     contact[i]=true;comp[i]=clamp(REST-ext,0,REST-MIN_EXT)
     w.y=-clamp(ext,MIN_EXT,REST)
     local px,py,pz,pok=component.physicsGetLinearVelocityAtPoint(offsetX,offsetY+start-d,offsetZ+contactZ)
     if enabled and pok and finite(px) and finite(py) and finite(pz) then
      local ignored;ignored,normalY,normalZ=contactNormal(start,contactZ,-1,0,selectedReach,d)
      -- Progressive bump stop beyond 26 cm compression, preserving nominal 15 cm sag.
      local bump=4*k*math.max(0,comp[i]-0.26)
      local fy=clamp(k*comp[i]+bump-damping*py,0,7.5*(2*mass))
      -- Unclamped extension retains penetration after visible suspension bottoms out.
      -- Predict one step before reaching the rigid travel limit; do not add a second spring.
      if dt>0 and ext+py*dt<MIN_EXT+0.02 then
       local stop=mass/6*math.max(0,-py/dt+(MIN_EXT+0.02-ext)*0.2/(dt*dt))
       fy=math.max(fy,math.min(stop,7.5*(2*mass)));hardStops=hardStops+1
      end
      points[#points+1]={id=i,x=px,z=pz,y=start-d,wz=contactZ,fy=fy,fn=math.min(fy/math.max(normalY,.25),15*mass),ny=normalY,nz=normalZ,vy=py,r=CONTACT_R}
     end
    else w.y=-REST end
   else w.y=-REST end
  end
 end
 -- Fixed end wheels: a lower semicircle, including horizontal leading/trailing rays.
 -- Select one deepest/predicted contact per end, avoiding force multiplication by ray count.
 for i=7,8 do
  local w=wheels[i];contact[i]=false
  if enabled and dt>0 then
   local px,py,pz,pok=component.physicsGetLinearVelocityAtPoint(offsetX,offsetY+w.y,offsetZ+w.z)
   if pok and finite(px) and finite(py) and finite(pz) then
    local best
    for j=-3,3 do
     local angle=j*PI/6;local dy,dz=-math.cos(angle),math.sin(angle)
     local closing=math.max(0,py*dy+pz*dz)
     local reach=w.r+0.02+math.min(closing*dt,1.5)
     local d,ny,nz=contactRay(w.y,w.z,dy,dz,reach)
     local penetration=d and w.r+0.02+d*(dy*ny+dz*nz) or -1e9
     closing=d and -(py*ny+pz*nz) or 0
     if d and penetration+closing*dt>0 then
      local force=mass/6*math.max(0,closing/dt+penetration*0.2/(dt*dt))
      if penetration<0 then force=mass/6*math.max(0,closing/dt+penetration/(dt*dt)) end
      force=math.min(force,7.5*(2*mass))
      if force>0 and (not best or force>best.fn) then
       best={id=i,x=px,z=pz,y=w.y+dy*math.min(d,w.r),wz=w.z+dz*math.min(d,w.r),
        fy=force*ny,fn=force,ny=ny,nz=nz,vy=py,r=w.r}
      end
     end
    end
    if best then
     contact[i]=true;endContacts=endContacts+1;points[#points+1]=best
    end
   end
  end
 end
 -- Sweep the road wheels towards their next position. These are rigid contact guards,
 -- not extra suspension springs; they can catch a ramp before the downward ray does.
 if enabled and dt>0 then
  for i=1,6 do
   local w=wheels[i]
   local px,py,pz,pok=component.physicsGetLinearVelocityAtPoint(offsetX,offsetY+w.y,offsetZ+w.z)
   if pok and finite(py) and finite(pz) then
    local best
    for j=-3,3 do
     if j~=0 then
      local angle=j*PI/6;local dy,dz=-math.cos(angle),math.sin(angle)
      local closing=py*dy+pz*dz
      if closing>0 then
       local reach=CONTACT_R+math.min(closing*dt,1.5)
       local d,ny,nz=contactRay(w.y,w.z,dy,dz,reach)
       local penetration=d and CONTACT_R+d*(dy*ny+dz*nz) or -1e9
       closing=d and -(py*ny+pz*nz) or 0
       if d and closing>0.001 and penetration+closing*dt>0.001 then
        local force=mass/18*math.max(0,closing/dt+penetration/(dt*dt))
        force=math.min(force,7.5*(2*mass))
        if force>0 and (not best or force>best.force) then best={force=force,ny=ny,nz=nz,d=d} end
       end
      end
     end
    end
    if best then
     local f=best.force
     if component.physicsImpulse(0,best.ny*f,best.nz*f,offsetX,offsetY+w.y,offsetZ+w.z,true)==false then
      physicsFailures=physicsFailures+1
     else supportForce=supportForce+best.ny*f;hardStops=hardStops+1;contact[i]=true end
    end
   end
  end
 end
 for i=1,8 do
  if not enabled or not contact[i] or not brake then anchors[i]={x=0,z=0} end
 end
 -- Same native slip/anchor law in both tangent directions. Implicit contact response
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
  local c=50/p.r*100;local m=mass/(3*math.max(6,#points))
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
   if component.physicsImpulse(jx/dt,fy,fz,offsetX,offsetY+p.y,offsetZ+p.wz,true)==false then
    physicsFailures=physicsFailures+1
   else loadImpulse=loadImpulse+jz;supportForce=supportForce+p.fn*p.ny end
  end
 end
 if brake then rotorRPS=0
 else rotorRPS=(rotorRPS-loadImpulse/(ROTOR_MASS*CIRC))*ROLLING^(dt*60) end
 if connected and enabled then
  local _,rok=component.slotTorqueApplyMomentum(0,ROTOR_MASS,rotorRPS)
  if not rok then torqueFailures=torqueFailures+1 end
 end
 terrainGuides={}
 if not demo then
  for i=1,5 do
   local a,b=wheels[i],wheels[i+1];local g={a.y-a.r,false,false,false,b.y-b.r}
   for j=1,3 do
    local z=a.z+(b.z-a.z)*j/4
    local d,hit=component.physicsRaycast(0,-.14,z,0,-REST-CONTACT_R-.12,z)
    if hit and finite(d) and d>=0 then g[j+1]=-.14-d+(CONTACT_R-PATH_R) end
   end
   terrainGuides[i]=g
  end
 end
 rebuild()
 local beltSpeed=demo and (math.abs(target)>0.001 and target or 0.7) or rotorRPS*CIRC
 updateTrackSound(rotorRPS,dt,enabled)
 -- Clockwise world motion at the bottom opposes +Z vehicle motion.
 phase=phase-beltSpeed*dt/PITCH;spin=(-phase*2*PI/8)%(2*PI)
 outputs(contact,comp,dist,speed,enabled and vok,demo)
end
function onRender()
 if #path==0 then rebuild() end
 for _,w in ipairs(wheels) do
  local angle=spin
  if w.mesh~=2 then angle=-phase*PITCH/(R*w.scale) end
  local c,s=math.cos(angle),math.sin(angle);local scale=w.scale
  local m=matrixBasis(0,-s*scale,c*scale,1,0,0,0,c*scale,s*scale,0,w.y,w.z)
  local ok
  if w.mesh==2 then ok=component.renderMesh2(m)else ok=component.renderMesh0(m)end
  if ok==false then renderFailures=renderFailures+1 end
 end
 for i=0,COUNT-1 do
  local y,z,ty,tz=sample(i+phase)
  -- Link X is travel, Y width, +Z points INWARD (stock guide tooth).
  local m=matrixBasis(0,ty,tz,1,0,0,0,tz,-ty,0,y,z)
  if component.renderMesh1(m)==false then renderFailures=renderFailures+1 end
 end
end
