-- Run after tuning.cjs, with the generated hubs in the current folder.
-- Force samples are single-step responses. This is not a vehicle simulation.
local function sample(name,args)
 local m=args.mass or 800
 local pedal=args.brake or 0
 local x,z=args.x or 0,args.z or 0
 local ground=args.air and -3 or -.84
 local sum,diag
 local belt=args.belt or 0
 local function fresh()
  sum={x=0,y=0,z=0,yaw=0,contacts=0,peak=0,load=0}
 end
 local env=setmetatable({component={
  getInputLogicSlotFloat=function(i)return i==0 and pedal or i==1 and m or 0,true end,
  getInputLogicSlotBool=function()return false,true end,
  getInputLogicSlotComposite=function()return {},false end,
  physicsGetLinearVelocity=function()return x,0,z,true end,
  physicsGetAngularVelocity=function()return 0,args.yaw or 0,0,true end,
  physicsRaycast=function(px,py,pz,xx,yy,zz)
   if yy<ground and ground<=py and (not args.edge or pz<args.edge) then
    return (py-ground)*math.sqrt((yy-py)^2+(zz-pz)^2)/(py-yy),true
   end
   return 0,false
  end,
  physicsImpulse=function(fx,fy,fz,ax,ay,az)
   assert(fx==fx and fy==fy and fz==fz)
   sum.x=sum.x+fx;sum.y=sum.y+fy;sum.z=sum.z+fz
   sum.yaw=sum.yaw+az*fx-ax*fz
   if fy>0 then sum.contacts=sum.contacts+1 end
   sum.peak=math.max(sum.peak,math.sqrt(fx*fx+fz*fz))
   return true
  end,
  slotTorqueIsConnected=function()return true,true end,
  slotTorqueApplyMomentum=function(i,mass,rps)
   sum.load=mass
   return belt/(.8*math.pi*.975),true
  end,
  setOutputLogicSlotBool=function()end,setOutputLogicSlotFloat=function()end,
  setOutputLogicSlotComposite=function(_,values)diag=values.float_values end
 }},{__index=_G})
 assert(loadfile(name..'.lua','t',env))()
 env.onAddToSimulation()
 fresh();env.onTick(1);fresh();env.onTick(args.step or 1)
 if args.release then pedal=0;x=0;z=0;fresh();env.onTick(1) end
 assert(diag[11]==0 and diag[21]==0)
 sum.rps=diag[19];sum.slip=diag[28]
 return sum
end
local function near(x,z)assert(math.abs(x-z)<.00001,x..' vs '..z)end
local function test(a)return sample('smallGrip',a)end
local function compare(label,a)
 local b=sample('oldGrip',a)
 local g=test(a)
 near(g.load,b.load);near(g.y,b.y)
 print(('%s: %.2f, %.2f -> %.2f, %.2f N (%d contacts)'):format(label,b.x,b.z,g.x,g.z,g.contacts))
 return g,b
end
-- Benchmark on the same 6 wheel setup, with a per-side mass of 800 kg.
local drive,old=compare('shaft 1 m/s',{belt=1})
near(drive.y,800*9.81);assert(drive.contacts==6 and drive.z>old.z)
local lateral,prev=compare('lateral 1 m/s',{x=1})
assert(lateral.x<prev.x)
local lock=compare('brake 1 m/s',{z=1,brake=1})
assert(lock.z<0)
local curve=compare('mixed slip 3/4 m/s',{x=3,z=4})
near(curve.x/curve.z,3/4);near(curve.peak,6400)
local pivot=compare('yaw 1 rad/s',{yaw=1})
assert(pivot.yaw<0)
for _,a in ipairs({{x=0,z=0},{belt=5,z=5},{brake=1,x=4,z=2,release=true},{air=true,x=3,z=6}}) do
 local q=test(a);near(q.x,0);near(q.z,0)
end
near(test({air=true,x=1}).y,0)
for _,name in ipairs({'noFwd','noSide','noGrip','highGrip','mixedGrip','smallGrip'}) do
 for _,m in ipairs({30,200,800,4500,100000}) do
  for _,step in ipairs({0,.5,1,4}) do
   for _,b in ipairs({0,.25,1}) do
    local a={mass=m,step=step,brake=b,x=-3,z=4}
    local q=sample(name,a)
    assert(q.peak<=8*m+1e-6 and q.x>=-1e-6 and q.z<=1e-6)
    if name=='noFwd' or name=='noGrip' then near(q.z,0) end
    if name=='noSide' or name=='noGrip' then near(q.x,0) end
   end
  end
 end
end
for _,v in ipairs({.001,.1,.5,1,3,6,27.78,60}) do
 local a=test({x=v,z=-v})
 local b=test({x=-v,z=v})
 near(a.x,-b.x);near(a.z,-b.z)
 -- Reference law for a heavy rig where the shared-tick guard is inactive.
 local q=test({x=v,z=-v,mass=100000})
 local ref=6*12500*math.min(5/math.sqrt(2),v)
 near(q.x,-ref);near(q.z,ref)
end
local h=test({edge=2,x=1,z=0})
assert(h.contacts>0 and h.contacts<6 and h.x<0)
print('PASS 360 mass/step/pedal/grip cases, combined saturation, signs, release, partial support, air, free roll and raw-law baseline')
