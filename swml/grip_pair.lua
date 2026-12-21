-- Offline planar response of a symmetric test pair. Only read locally
-- exported test scripts. The shaft is prescribed, Y/roll/pitch are fixed.
-- Arguments: baseline prefix, candidate prefix, total mass, ground height,
-- approximate yaw inertia / mass (m^2), and half gauge (m).
local m,ground,j2,half=tonumber(arg[3]),tonumber(arg[4]),tonumber(arg[5]),tonumber(arg[6])
assert(m>0 and j2>0 and half>0)
local function trial(prefix,kind,speed)
 local x,z,w,brake,forceX,forceZ,torque=0,0,0,0,0,0,0
 local function side(name,sign)
  local env={math=math,table=table,pairs=pairs,ipairs=ipairs,type=type,tonumber=tonumber,
   next=next,select=select,component={
   getInputLogicSlotFloat=function(i)return i==0 and brake or 0,true end,
   getInputLogicSlotBool=function()return false,true end,
   getInputLogicSlotComposite=function()return {},false end,
   physicsGetLinearVelocity=function()return x,0,z,true end,
   physicsGetAngularVelocity=function()return 0,w,0,true end,
   physicsRaycast=function(px,py,pz,xx,yy,zz)
    if yy<ground and ground<=py then return (py-ground)*math.sqrt((yy-py)^2+(zz-pz)^2)/(py-yy),true end
    return 0,false
   end,
   physicsImpulse=function(fx,fy,fz,ax,ay,az)
    forceX=forceX+fx;forceZ=forceZ+fz;torque=torque+az*fx-ax*fz
    return true
   end,
   slotTorqueIsConnected=function()return true,true end,
   slotTorqueApplyMomentum=function(i,mass,rps)
    -- Rearranged from v_patch = v + omega cross r.
    local speed=kind=='drive' and 4 or kind=='turn' and sign*half or 0
    return speed/(.8*math.pi*.975),true
   end,
   setOutputLogicSlotBool=function()end,setOutputLogicSlotFloat=function()end,
   setOutputLogicSlotComposite=function(_,v)
    assert(v.float_values[11]==0 and v.float_values[21]==0)
   end}}
  assert(loadfile(prefix..name..'.lua','t',env))()
  env.onAddToSimulation()
  return env.onTick
 end
 local left,right=side('L',1),side('R',-1)
 local z10,w60,x1,peak,back=0,0,0,0,0
 for t=0,180 do
  if t==1 then
   if kind=='slide' then x=1 elseif kind=='brake' then z=speed or 4;brake=1 end
  end
  if t==91 then brake=1;kind='stop' end
  forceX,forceZ,torque=0,0,0
  left(1);right(1)
  local dx,dz=forceX/(60*m)-w*z/60,forceZ/(60*m)+w*x/60
  -- Rotate velocity into the new body frame for positive yaw about Y.
  x,z=x+dx,z+dz
  w=w+torque/(60*m*j2)
  if t==1 then x1=x end
  if t==10 then z10=z end
  if t==60 then w60=w end
  peak=math.max(peak,math.abs(x),math.abs(z),math.abs(w))
  if kind=='brake' then back=math.max(back,-z) end
  assert(peak<80)
 end
 return z10,w60,x1,math.sqrt(x*x+z*z+w*w),back
end
for _,prefix in ipairs({arg[1],arg[2]}) do
 for _,kind in ipairs({'drive','brake','slide','turn'})do
  local z,w,x,residual=trial(prefix,kind)
  print(('%s %s: forward after 10 ticks %.5f m/s, yaw after 60 ticks %.5f rad/s, lateral after one tick %.5f m/s, stop residual %.8f'):format(prefix,kind,z,w,x,residual))
  assert(residual<.005)
  if kind=='drive' then assert(z>3) elseif kind=='turn' then assert(w>.05)
  elseif kind=='brake' then assert(math.abs(z)<.4) else assert(x>=0 and x<1) end
 end
end
print('PASS paired planar response with prescribed shaft, turn and stop')

local worst=0
for _,speed in ipairs({.01,.03,.07,.1,.15,.24,.35,.49,.5,.51,.56,.71,.82,.96,1,1.6,1.81,2.7,4,4.3,5.7,8,12,27.78}) do
 local _,_,_,rest,rebound=trial(arg[2],'brake',speed)
 worst=math.max(worst,rebound)
 assert(rest<.005)
end
print(('Brake sweep: maximum reverse speed %.6f m/s'):format(worst))
assert(worst<.04)
