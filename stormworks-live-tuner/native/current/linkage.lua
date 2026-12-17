-- In the Z/Y plane choose a fixed pivot whose tangent at design height
-- has the configured compression slope. Reserve travel on each side of it.
local twPairs={}
local function twLinkage()
 twPairs={}
 local pending
 for _,i in ipairs(twRoad)do
  local w,a=wheels[i],twAxes[i]
  a.pair=nil
  local c=1/math.sqrt(1+a.slope*a.slope)
  a.radius=math.max(twArm,(w.rest-w.min+twReach+.001)/(1-math.abs(c*a.slope)))
  a.pz=a.z-twDir*a.radius*c
  a.py=a.y+twDir*a.radius*c*a.slope
  if twMode==2 then
   if pending and twAxes[pending].group==a.group and a.z-twAxes[pending].z>.001 then
    local b=twAxes[pending]
    local dz,dy=a.z-b.z,a.y-b.y
    local pair={pending,i,z=(a.z+b.z)*.5,len=math.sqrt(dz*dz+dy*dy),angle=math.atan(dy,dz),
                mount=(a.y+b.y)*.5+twArm*.65}
    twPairs[#twPairs+1]=pair
    b.pair=pair;a.pair=pair;pending=nil
   else pending=i end
  end
 end
end
local function twKinematics(points,comp,contact)
 for _,i in ipairs(twRoad)do
  local w,a=wheels[i],twAxes[i]
  if not a.pair then
   if twMode==1 then
    local dy=w.y-a.py
    w.z=a.pz+twDir*math.sqrt(math.max(0,a.radius*a.radius-dy*dy))
   else w.z=a.z+(w.y-a.y)*a.slope end
  end
 end
 if #twPairs==0 then return end
 local patches={}
 for _,p in ipairs(points)do patches[p.id]=p end
 for _,pair in ipairs(twPairs)do
  local i,j=pair[1],pair[2]
  local u,v=wheels[i],wheels[j]
  -- Bound rocking by angular stops, never displace a contact into the ground.
  local tilt=math.asin(clamp((v.y-u.y)/pair.len,-1,1))
  tilt=clamp(tilt,math.max(-PI*.5,pair.angle-twMax),math.min(PI*.5,pair.angle+twMax))
  local dy,dz=pair.len*math.sin(tilt),pair.len*math.cos(tilt)
  local leftY,rightY=u.y,v.y
  local base=math.max(leftY,rightY-dy)
  u.y=base;v.y=base+dy
  u.z=pair.z-dz*.5;v.z=pair.z+dz*.5
  pair.tilt=tilt-pair.angle
  local p,q=patches[i],patches[j]
  -- When the rocker reaches its stop, only the supported side may
  -- transmit force. Preserve total support and remove the lifted patch.
  if u.y>leftY+.00001 then contact[i]=false end
  if v.y>rightY+.00001 then contact[j]=false end
  if p and q then
   local force=p.fn+q.fn
   local share=not contact[i] and 0 or not contact[j] and 1 or .5
   p.fn=force*share;q.fn=force-p.fn
   p.fy=p.fn*p.ny;q.fy=q.fn*q.ny
  end
  comp[i]=u.y-u.baseY;comp[j]=v.y-v.baseY
 end
 for k=#points,1,-1 do
  local i=points[k].id
  if twAxes[i].pair and not contact[i] then table.remove(points,k) end
 end
end
-- All arm pieces share the roller mesh. Counter its baked basis locally.
local function drawArm(m)
 local radial,width=twRadial or 1,twWidth or 1
 m[1]=m[1]/radial;m[3]=m[3]/radial
 m[5]=m[5]/width;m[6]=m[6]/width;m[7]=m[7]/width
 m[10]=m[10]/radial;m[11]=m[11]/radial
 if component.renderMesh0(m)==false then renderFailures=renderFailures+1 end
end
local function twArms()
 local function bar(z,y,z2,y2,thickness)
  local dz,dy=z2-z,y2-y
  local length=math.sqrt(dz*dz+dy*dy)
  if length<.0001 then return end
  -- Align the roller axle (local Y) with the arm. Keep X/Z circular.
  -- Offset the midpoint by the stock mesh's axial centre, as in armFrames.
  local radial=thickness/.65
  local scale,center=radial/length,.5+.000355/.19
  local m=matrixBasis(radial,0,0, 0,dy/.19,dz/.19, 0,-dz*scale,dy*scale,
                      twLane,y+dy*center,z+dz*center)
  drawArm(m)
 end
 for _,i in ipairs(twRoad)do
  local a,w=twAxes[i],wheels[i]
  -- Bridge the gap to the inner face, including staggered and narrow discs.
  local disc=a.parts[a.wheelCount]
  local x=disc[1];local length=math.abs(twLane-x)
  if length>.001 then
   local pin=matrixBasis(0,0,.15,(length+.024)/.19,0,0,0,.15,0,(x+twLane)*.5,w.y,w.z)
   drawArm(pin)
  end
  if not a.pair then
   if twMode==1 then bar(a.pz,a.py,w.z,w.y,.086)
   else bar(a.z-twArm*twDir*.8,a.y+twArm*.6,w.z,w.y,.086) end
  elseif a.pair[1]==i then
   local pair=a.pair
   local v=wheels[pair[2]]
   local cy=(w.y+v.y)*.5
   -- Keep the rocker rigid, including the first frame before a contact tick.
   local dy=clamp((v.y-w.y)/pair.len,-1,1)
   local dz=math.sqrt(math.max(0,1-dy*dy))
   local along=pair.len/.19
   local offset=along*.000355
   local r=.11/.65
   local rocker=matrixBasis(r,0,0, 0,dy*along,dz*along, 0,-dz*r,dy*r,
                            twLane,cy+dy*offset,pair.z+dz*offset)
   drawArm(rocker)
   -- Always draw the post on the same local axis and in the same slot.
   -- At full compression let it slide through its upper mount. Keep the
   -- lower end at the rocker and a short stub inside the pivot radius.
   local height=math.max(.04,pair.mount-cy)
   local s=.095/.65
   local post=matrixBasis(s,0,0, 0,-height/.19,0, 0,0,-s,
                          twLane,cy+height*(.5-.000355/.19),pair.z)
   drawArm(post)
  end
 end
end
