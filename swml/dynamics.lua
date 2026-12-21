local function run(name,vertical,pedal,compression)
 local pitchY=0
 local ground=-.84+(compression or 0)
 local fy,fz,moment,weight,load=0,0,0,nil,nil
 component={
  getInputLogicSlotFloat=function(i)return i==0 and pedal or 0,true end,
  getInputLogicSlotBool=function()return false,true end,
  getInputLogicSlotComposite=function()return {},false end,
  physicsGetLinearVelocity=function()return 0,vertical,0,true end,
  physicsGetAngularVelocity=function()return 0,0,0,true end,
  physicsRaycast=function(x,y,z,xx,yy,zz)
   if yy<y and yy<ground and y>=ground then return y-ground,true end
   return 0,false
  end,
  physicsImpulse=function(x,y,z,ax,ay,az)
   fy=fy+y;fz=fz+z;pitchY=pitchY+az*y;moment=moment+ay*z;return true
  end,
  slotTorqueIsConnected=function()return true,true end,
  slotTorqueApplyMomentum=function(slot,mass,rps)weight=mass;return compression and 0 or 2,true end,
  setOutputLogicSlotBool=function()end,setOutputLogicSlotFloat=function()end,
  setOutputLogicSlotComposite=function(i,s)load=s.float_values[22] end
 }
 dofile(name..".lua")
 onAddToSimulation()
 onTick(1)
 fy,fz,moment,pitchY=0,0,0,0
 onTick(1)
 print(name,vertical,pedal,fy,fz,moment,weight,load)
 if compression then return fy,pitchY end
 assert(math.abs(weight-.0103)<1e-7 and load==512)
 return {fy=fy,fz=fz,pitch=moment}
end
local b=run('base',0,0)
local p=run('pitch',0,0)
assert(math.abs(b.fz-p.fz)<1e-6 and math.abs(b.pitch)>1 and math.abs(p.pitch)<1e-6)
assert(run('base',0,1).pitch==run('pitch',0,1).pitch)
assert(run('soft',0,0).fy<run('hard',0,0).fy)
assert(run('free',-.2,0).fy<run('damped',-.2,0).fy)
print("PASS support, spring, damping, pitch, fixed thrust, brake and drive weight")

for _,name in ipairs({'hold','holdSoft','holdHard','holdLinked','holdBogie'}) do
 local fy,m=run(name,0,0,0)
 print(name,'reaction N',fy,'moment Nm',m)
 assert(math.abs(fy-800*9.81)<1e-6 and math.abs(m)<1e-5)
 assert(run(name,0,0,-1)==0)
end
assert(run('holdHard',0,0,.005)>run('holdSoft',0,0,.005))
print('PASS front-heavy static equilibrium, zero droop, progressive stop, linked group, bogie and stiffness response')
