-- Optional per-unit route. Generated constants refer to the ordered wheel table.
local twFixed,twRoad,twLast,twDepth,twBase,twFilter={},{},{},0,0,0
local twDirs={}
local twCount,twError=0,0
for j=0,95 do
 local a=j*PI/48
 twDirs[j+1]={math.cos(a),math.sin(a)}
end
-- LINKAGE
local twRebuild,twTension,twShift=nil,0,0
local function twReset()
 twLast={};twDepth=twSlack;twBase=0;twFilter=twSlack;twCount=0;twError=0
 twFixed={};twRoad={};twShift=0;twTension=0
 for i,w in ipairs(wheels) do
  local axis=twAxes[i]
  axis.turn=1
  if axis.kind==0 then twRoad[#twRoad+1]=i elseif axis.kind==1 then twFixed[#twFixed+1]=i end
  if not axis.z then axis.z=w.z;axis.y=axis.design;axis.drop=axis.design-w.baseY end
  w.z=axis.z-axis.drop*axis.slope
  w.y=w.baseY;w.r=axis.r;w.contact=w.r+.015+twExtra
 end
 twLinkage()
 if twHold then
  -- Measure on the design line, before unloading the suspension for spawning.
  for _,i in ipairs(twRoad)do local w=wheels[i];w.z=twAxes[i].z;w.y=twAxes[i].y end
  terrainGuides={}
  twRebuild()
  for _,i in ipairs(twRoad)do wheels[i].y=wheels[i].baseY end
  twLast={}
 end
 twKinematics({},{},{})
 for j,i in ipairs(twOrder)do twAxes[i].turn=twTurns[j] end
end
-- Couple the spring forces only between loaded contacts in a group.
-- Preserve their total normal force; never create support in the air.
local function twBalance(points)
 if twMode==2 then return end
 local groups={}
 for _,p in ipairs(points) do
  local id=twAxes[p.id].group
  if id>0 then
   local g=groups[id] or {0,0}
   g[1]=g[1]+p.fn;g[2]=g[2]+1;groups[id]=g
  end
 end
 for _,p in ipairs(points) do
  local g=groups[twAxes[p.id].group]
  if g then p.fn=g[1]/g[2];p.fy=p.fn*p.ny end
 end
end
-- Reuse high-water buffers for support samples and path segments.
-- Only the fitted route is published to sample(); trial positions are private.
local twPts,twSegments,twUpper,twNormals={},{},{},{}
local twN,twS,twU=0,0,0
local function add(z,y)
 twN=twN+1
 local p=twPts[twN]
 if not p then p={};twPts[twN]=p end
 p.z=z;p.y=y
end
local function segment(z,y,u,v)
 local dz,dy=u-z,v-y;local len=math.sqrt(dz*dz+dy*dy)
 if len<1e-8 then return end
 twS=twS+1
 local p=twSegments[twS]
 if not p then p={};twSegments[twS]=p end
 p.z=z;p.y=y;p.dz=dz;p.dy=dy;p.len=len
 total=total+len
end
local twNearby={}
-- A hanging span has constant curvature between supports. Subtract the
-- free parabola, then take the least concave majorant of the rim heights.
-- Its straight sections become tangent free spans after adding sag back.
-- The same result is used to measure length and to draw the final links.
local twKnots,twRise={},{}
local function twFit(r,h)
 if h<=r.clear then
  twKnots[1]=0;twKnots[2]=r.count;twRise[1]=0;twRise[2]=0
  return 2
 end
 local n=r.count
 local top=1;twKnots[1]=0;twRise[1]=0
 for k=1,r.nfloor+1 do
  local j=k<=r.nfloor and r.floors[k] or n
  local q=r[j]
  local lift=j==n and 0 or q[3]-q[1]+h*q[2]
  if j==n or lift>0 then
   while top>=2 do
    local d=twKnots[top]
    if (twRise[top]-twRise[top-1])*(j-d)>(lift-twRise[top])*(d-twKnots[top-1]) then break end
    top=top-1
   end
   top=top+1;twKnots[top]=j;twRise[top]=lift
  end
 end
 return top
end
-- The finite differences of a parabola form an arithmetic progression.
-- Trial lengths need only the slope at each knot and one increment per step.
local function twSlackLength(depth,apply)
 local delta=0
 local min,sqrt=math.min,math.sqrt
 for i=1,twU do
  local r=twUpper[i]
  local y=r.y;local h=min(depth*r.factor,r.limit);local dz2=r.dz*r.dz
  local top=twFit(r,h)
  local step=4*h/(r.count*r.count)
  local start=delta-r.length;delta=start
  for k=2,top do
   local l,u=twKnots[k-1],twKnots[k]
   local dy=r.dy+step*(2*l+1-r.count)+(twRise[k]-twRise[k-1])/(u-l)
   if apply then
    for j=l+1,u do
     local p=twSegments[r.first+j-1]
     local len=sqrt(dz2+dy*dy)
     p.y=y;p.dy=dy;p.len=len
     delta=delta+len;y=y+dy;dy=dy+step*2
    end
   else
    for j=l+1,u do delta=delta+sqrt(dz2+dy*dy);dy=dy+step*2 end
   end
  end
  if apply then r.length=delta-start end
 end
 return total+delta
end
local function twBuildPath()
 twN=0;twS=0;twU=0;total=0
 if #twOrder>1 then
  local normals=twNormals;local n=#twOrder
  for j,i in ipairs(twOrder)do
   local a,b=wheels[i],wheels[twOrder[j%n+1]]
   local dz,dy=b.z-a.z,b.y-a.y
   local d=math.sqrt(dz*dz+dy*dy)
   local dr=a.r*twTurns[j]-b.r*twTurns[j%n+1]
   if d<=math.abs(dr)+1e-7 then normals=nil;break end
   normals[j]=math.atan(dy,dz)-math.acos(clamp(dr/d,-1,1))
  end
  if normals then
   for j,i in ipairs(twOrder)do
    local w=wheels[i];local a=normals[(j-2)%n+1];local span=(normals[j]-a)%(2*PI)
    if twTurns[j]<0 then a=a+PI end
    if n>2 and span>PI+1e-7 then span=span-2*PI end
    local steps=math.max(1,math.ceil(math.abs(span)*16))
    for k=0,steps do
     local t=a+span*k/steps
     add(w.z+w.r*math.cos(t),w.y+w.r*math.sin(t))
    end
   end
  end
 end
 if twN==0 then
  -- Fixed-wheel support values survive suspension movement. Only the
  -- idler and sprung wheels need to compete with them on later ticks.
  local idler=wheels[twId]
  for i=1,96 do
   local dir=twDirs[i]
   local dz,dy=dir[1],dir[2]
   if not dir.fixed then
    local best=-math.huge
    for k=1,#wheels do
     if k~=twId and twAxes[k].kind~=0 then
      local w=wheels[k];local d=w.z*dz+w.y*dy+w.r
      if d>best then best=d;dir.fixed=k end
     end
    end
    dir.score=best
   end
   local score,owner=dir.score,dir.fixed
   for k=1,#twRoad do
    local j=twRoad[k];local w=wheels[j]
    local d=w.z*dz+w.y*dy+w.r
    if d>score or d==score and j<owner then score=d;owner=j end
   end
   local d=idler.z*dz+idler.y*dy+idler.r
   local winner=(d>score or d==score and twId<owner) and twId or owner
   local w=wheels[winner]
   add(w.z+w.r*dz,w.y+w.r*dy)
   dir.owner=winner;dir.margin=d-score
  end
 end
 -- Define sag over the whole upper run. Splitting a span at a rising
 -- wheel must not assign the full sag to both of the shorter spans.
 local left,right=math.huge,-math.huge
 for i=1,#wheels do
  local z=wheels[i].z
  if z<left then left=z end
  if z>right then right=z end
 end
 local width=math.max(.04,right-left)
 local solve=twHold and twBase>0
 local abs,sqrt,max,min=math.abs,math.sqrt,math.max,math.min
 for i=1,twN do
  local a,b=twPts[i],twPts[i%twN+1];local span=a.z-b.z
  a.first=twS+1
  local upper=span>.04 and (twDepth>0 or twHold)
  local bottom=span<-.06 and #twRoad>1 and #twOrder==0
  if upper or bottom then
   local steps=math.min(160,math.ceil(math.abs(span)/.05))
   local z0,y0=a.z,a.y
   local nearby=0
   local lo,hi=min(a.z,b.z),max(a.z,b.z)
   for k=1,#wheels do
    local w=wheels[k]
    if w.z+w.r>lo and w.z-w.r<hi then
     nearby=nearby+1;twNearby[nearby]=w
    end
   end
   local road=1
   local curve
   if upper then
    twU=twU+1;curve=twUpper[twU]
    if not curve then curve={floors={}};twUpper[twU]=curve end
    curve.first=twS+1;curve.count=steps;curve.y=a.y
    curve.dz=-span/steps;curve.dy=(b.y-a.y)/steps;curve.limit=span*.25;curve.at=total
    curve.factor=math.min(1,span/width)^2;curve.nfloor=0;curve.clear=math.huge
   end
   for j=1,steps do
    local t=j/steps;local z,y=a.z-span*t,a.y+(b.y-a.y)*t
    if j<steps then
     if upper then
      y=-math.huge
     else
      for k=road,#twRoad-1 do
       local wi=twRoad[k];local l,r=wheels[wi],wheels[twRoad[k+1]]
       if z>=l.z and z<=r.z and r.z-l.z>1e-6 then
        road=k;local u=(z-l.z)/(r.z-l.z);local g=terrainGuides[wi]
        local v=l.y-l.r+(r.y-r.r-l.y+l.r)*u*u*(3-2*u)
        if g and twRoad[k+1]==wi+1 then
         local h=math.min(3,math.floor(u*4))
         if g[h+1] and g[h+2] then v=math.max(v,g[h+1]+(g[h+2]-g[h+1])*(4*u-h)) end
        end
        y=math.max(y,v);break
       end
      end
     end
     for wi=1,nearby do
      local w=twNearby[wi]
      local x=z-w.z
      if abs(x)<w.r then
       local arc=sqrt(max(0,w.r*w.r-x*x))
       if upper and w.y<=a.y+(b.y-a.y)*t then y=math.max(y,w.y+arc)
       elseif bottom then y=math.min(y,w.y-arc)end
      end
     end
    end
    if curve then
     local flat=a.y+(b.y-a.y)*t
     local q=curve[j]
     if not q then q={};curve[j]=q end
     q[1]=flat;q[2]=4*t*(1-t);q[3]=y
     if j<steps and y>flat-curve.limit*q[2] then
      curve.nfloor=curve.nfloor+1;curve.floors[curve.nfloor]=j
      curve.clear=min(curve.clear,(flat-y)/q[2])
     end
     y=max(y,flat)
    end
    segment(z0,y0,z,y);z0=z;y0=y
   end
   if curve then curve.length=total-curve.at end
  else segment(a.z,a.y,b.z,b.y)end
  a.last=twS
 end
 -- The design length and non-locked rendering must use the same fit.
 if not solve and twDepth>0 then total=twSlackLength(twDepth,true)
 elseif twHold then
  -- The straight line between sampled support points can cross a third
  -- wheel. Use the same tangent fit at zero sag as the length baseline.
  for i=1,twU do
   if twUpper[i].clear<0 then total=twSlackLength(0,true);break end
  end
 end
end

-- Two straight tangent spans change length when an end idler moves.
-- Keep the rest of the path and translate its end arc in place. If an
-- owner changes or the terrain crosses either span, use full geometry.
local function twSlide(sign,limit)
 if #twOrder~=0 or twN~=96 then return false end
 local idler=wheels[twId]
 local first,last,travel=nil,nil,limit
 for i=1,96 do
  local d=twDirs[i]
  local speed=sign*d[1]
  if d.margin==0 and speed~=0 then return false end
  if d.margin*speed<0 then travel=math.min(travel,-d.margin/speed) end
  if d.owner~=twDirs[i%96+1].owner and (d.owner==twId or twDirs[i%96+1].owner==twId) then
   if last then return false end
   if first then last=i else first=i end
  end
 end
 if not last or travel<1e-6 then return false end
 local function span(i)
  local a,b=twPts[i],twPts[i%96+1]
  local dz,dy=b.z-a.z,b.y-a.y
  local s=(twDirs[i].owner==twId and -1 or 1)*sign
  if dz*s>=0 or math.abs(dz)<=travel then return end
  if dz>0 and #twRoad>1 then
   for k=1,#twRoad-1 do
    local l,r=wheels[twRoad[k]],wheels[twRoad[k+1]]
    if l.z<b.z and r.z>a.z and r.z>l.z then return end
   end
  end
  local actual=0
  for j=a.first,a.last do actual=actual+twSegments[j].len end
  local len=math.sqrt(dz*dz+dy*dy)
  if math.abs(actual-len)>.00005 then return end
  return dz,dy,s,len
 end
 local x,y,s,l=span(first)
 if not x then return false end
 local u,v,t,m=span(last)
 if not u then return false end
 local target=total-twBase
 local gain=-(x*s/l+u*t/m)
 if gain<.05 then return false end
 local shift=math.min(limit,target/gain)
 for j=1,3 do
  local a,b=x+s*shift,u+t*shift
  local err=target+math.sqrt(a*a+y*y)+math.sqrt(b*b+v*v)-l-m
  if math.abs(err)<.00001 or shift==limit then break end
  shift=math.min(limit,shift+err/gain)
 end
 if shift>travel or shift<=0 then return false end
 if math.sqrt((x+s*shift)^2+y*y)+math.sqrt((u+t*shift)^2+v*v)-l-m+target<-.0001 then return false end
 local function clear(i,dx,dy)
  local a=twPts[i];local z=a.z+(twDirs[i].owner==twId and sign*shift or 0)
  local d=dx*dx+dy*dy
  for _,w in ipairs(wheels)do
   local wz=w.z+(w==idler and sign*shift or 0)
   local f=clamp(((wz-z)*dx+(w.y-a.y)*dy)/d,0,1)
   local q,r=z+f*dx-wz,a.y+f*dy-w.y
   -- A chord of the 96-sample envelope is inside its analytical
   -- circle by at most the angular sampling tolerance.
   if q*q+r*r<(w.r*.99785)^2 then return false end
  end
  return true
 end
 if not clear(first,x+s*shift,y) or not clear(last,u+t*shift,v) then return false end
 idler.z=idler.z+sign*shift
 twShift=shift
 for i=1,96 do
  local a=twPts[i]
  if i==first or i==last then
   local b=twPts[i%96+1]
   local z=a.z+(twDirs[i].owner==twId and sign*shift or 0)
   local dz=b.z+(twDirs[i%96+1].owner==twId and sign*shift or 0)-z
   local n=a.last-a.first+1
   local dy=(b.y-a.y)/n
   dz=dz/n
   local len=math.sqrt(dz*dz+dy*dy)
   for j=a.first,a.last do
    local p=twSegments[j]
    total=total+len-p.len
    p.z=z+(j-a.first)*dz;p.y=a.y+(j-a.first)*dy
    p.dz=dz;p.dy=dy;p.len=len
   end
  elseif twDirs[i].owner==twId then
   for j=a.first,a.last do local p=twSegments[j];p.z=p.z+sign*shift end
  end
 end
 twError=total-twBase
 twTension=twRate*shift*shift/math.max(1e-9,target-twError)
 return true
end

local function twPublish()
 if twHold and twBase>0 then
  if twError<-.0001 and twU>0 then
   -- For a shallow parabolic return, extra length is approximately
   -- proportional to depth squared. Bracket it for clipped/sloping runs.
   local lo,hi=0,0
   for i=1,twU do
    local r=twUpper[i];hi=math.max(hi,r.limit/r.factor)
   end
   local h=math.min(hi,twDepth>0 and twDepth or .1)
   for j=1,19 do
    local extra=twSlackLength(h,false)-total
    local e=extra+twError
    if math.abs(e)<.0001 or h==hi and e<0 then break end
    if e<0 then lo=h else hi=h end
    local nextH=j<5 and extra>1e-10 and h*math.sqrt(-twError/extra) or 0
    h=nextH>lo and nextH<hi and nextH or (lo+hi)*.5
   end
   twDepth=h;total=twSlackLength(h,true)
  else twDepth=0 end
  twLast.depth=twDepth;twError=total-twBase
 end
 COUNT=math.max(1,math.floor(total/PITCH+.5))
 if twHold then
  if twCount==0 then twCount=COUNT end
  COUNT=twCount
 end
 local scale=COUNT/math.max(total,1e-9)
 local start=0
 for j=1,twS do
  local p=twSegments[j]
  p.start=start*scale;p.units=p.len*scale;start=start+p.len
  path[j]=p
 end
 for j=#path,twS+1,-1 do path[j]=nil end
 if twBase==0 then twBase=total end
end
-- Solve the idler travel against the remaining length error. Translation
-- is in the belt plane along the approach to the opposite end of the row.
twRebuild=function()
 local same=twLast.depth==twDepth
 local tol=twHold and .00025 or 0
 if #twOrder==0 and twLast.guides~=terrainGuides then
  for i=1,N-1 do
   local a,b=twLast.guides and twLast.guides[i],terrainGuides[i]
   if not a or not b then same=false;break end
   -- End samples follow the wheels. Compare interior terrain probes
   -- against the last *published* geometry, not just the previous tick.
   for j=1,5 do
    if a[j]~=b[j] and (not a[j] or not b[j] or math.abs(a[j]-b[j])>tol) then same=false;break end
   end
  end
 end
 for _,i in ipairs(twRoad) do
  if not twLast[i] or math.abs(twLast[i]-wheels[i].y)>tol or math.abs(twLast[-i]-wheels[i].z)>tol then same=false;break end
 end
 if same then return end
 for _,i in ipairs(twRoad)do twLast[i]=wheels[i].y;twLast[-i]=wheels[i].z end
 twLast.depth=twDepth;twLast.guides=terrainGuides
 if not twHold or twBase==0 then twBuildPath();twPublish();return end
 local w,a=wheels[twId],twAxes[twId]
 local inward=0
 for _,i in ipairs(twRoad)do inward=inward+twAxes[i].z-a.z end
 if math.abs(inward)<1e-6 then
  for _,v in ipairs(wheels)do if v.mesh==2 then inward=v.z-a.z end end
 end
 local sign=inward<0 and -1 or 1
 local limit=twStroke
 -- Do not pull the main idler through a nearby wheel.
 for _,v in ipairs(wheels)do
  if v~=w then
   local dz=(v.z-a.z)*sign
   local d=(w.r+v.r+.005)^2-(v.y-w.y)^2
   if dz>0 and d>0 then limit=math.min(limit,math.max(0,dz-math.sqrt(d))) end
  end
 end
 local function at(x)
  w.z=a.z+sign*x;twShift=x;twBuildPath();twError=total-twBase
 end
 at(0);twTension=0
 if twError<=.0005 or limit<=0 or twSlide(sign,limit) then twPublish();return end
 local initial=twError
 local function slope()return (initial-twError)/twShift end
 -- Start from the last measured leverage on difficult geometries.
 at(math.min(limit,initial/(twLast.gain or 2)))
 for k=1,3 do
  if math.abs(twError)<.0005 or (twShift>=limit and twError>0) or twError<0 then break end
  local gain=slope()
  if gain<=.02 then break end
  at(math.min(limit,twShift+twError/gain))
 end
 if twError>=initial or slope()<=.02 then at(0);twPublish();return end
 -- dL/dx converts idler spring force to longitudinal belt tension.
 twLast.gain=clamp(slope(),1,2)
 twTension=twRate*twShift/math.max(.02,slope())
 twPublish()
end
local function twUpdate(dt)
 if twHold then return end
 local slack=twSlack
 -- A short run frees some belt length. Shaft speed pulls slack out.
 local freed=math.max(-.35,math.min(.35,(twBase-total)*.45))
 local aim=math.min(.6,math.max(0,slack+twMotion*(freed-math.abs(rotorRPS)*slack/60)))
 twFilter=twFilter+(aim-twFilter)*math.min(1,dt*8)
 twDepth=twMotion>0 and math.floor(twFilter*1000+.5)/1000 or slack
end
local function twDraw()
 for i,w in ipairs(wheels)do
  local angle=(w.mesh==2 and spin or -phase*PITCH/(R*(w.r/.325)))*(twAxes[i].turn or 1)
  local c0,s0=math.cos(angle),math.sin(angle)
  for j,d in ipairs(twAxes[i].parts)do
   local scale=twScales[i][j]
   local c,s=c0*scale[1],s0*scale[1]
   local m=matrixBasis(0,-s,c,scale[2],0,0,0,c,s,d[1],w.y,w.z)
   local ok
   if w.mesh==2 then ok=component.renderMesh2(m)else ok=component.renderMesh0(m)end
   if ok==false then renderFailures=renderFailures+1 end
  end
 end
 if twShow and twRoad[1] then twArms() end
 for i=0,COUNT-1 do
  local y,z,ty,tz=sample(i+phase)
  for _,d in ipairs(twPlates)do
   local m=matrixBasis(0,ty*d[1],tz*d[1],d[2],0,0,0,tz*d[3],-ty*d[3],d[4],y-tz*d[5],z+ty*d[5])
   if component.renderMesh1(m)==false then renderFailures=renderFailures+1 end
  end
 end
end
