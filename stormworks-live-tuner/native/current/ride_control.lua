-- The offsets are absolute commands in metres. Retain an immutable spring datum.
local twLift={}
local function twZeroControl()
 for i=1,N do
  local w=wheels[i]
  w.neutral=w.neutral or w.baseY
  w.baseY=w.neutral;twLift[i]=0
 end
end
local function twControl(dt)
 local input,ok
 if component.getInputLogicSlotComposite then input,ok=component.getInputLogicSlotComposite(0) end
 local fields=ok and input and input.float_values or {}
 local function value(j)return finite(fields[j]) and clamp(fields[j],-twRange,twRange) or 0 end
 local height,pitch,roll=value(1),value(2),value(3)*twSide
 for i=1,N do
  local t=twSpan[i]
  if t then
   local target=clamp(height+pitch*t+roll,-twRange,twRange)
   local w=wheels[i]
   twLift[i]=twLift[i]+clamp(target-twLift[i],-dt*.30,dt*.30)
   w.baseY=w.neutral-twLift[i]
  end
 end
end
