// Keep the stock template reversible. Each added line is scoped to one
// versioned region. Restoring legacy mode recovers the original render loop.
function stripRoute(lua){
 if(!lua.includes('-- TW-route-v1\n'))return lua;
 const clean=lua.replace(/^-- TW-route-v1\n[^]*?^-- TW-route-end\n/m,'')
  .replace(/^.* -- TW-route-step\n/gm,'')
  .replace(' for _,i in ipairs(twFixed) do -- TW-guide-loop',' for i=N+1,N+2 do')
  .replace('w.r+0.02+twExtra+math.min','w.r+0.02+math.min')
  .replace('w.r+0.02+twExtra+d*','w.r+0.02+d*')
  .replace('if #twOrder==0 and (guideClock>=.05 or #terrainGuides==0) then','if guideClock>=.05 or #terrainGuides==0 then')
  .replace('top-d+.015+twExtra','top-d+.015')
  .replace('((twDriven)*circumference)','((N+2)*circumference)');
 if(clean.includes('TW-route-'))throw Error('invalid route block');
 return clean;
}
function writeRoute(lua,plan,sign,width,sag,fit){
 const s=plan.suspension;
 if(!plan.advanced&&!s.range)return lua;
 const roads=plan.axes.filter(w=>!w.kind);
 const start=roads[0]?.z||0,end=roads.at(-1)?.z||0;
 const span=plan.axes.map(w=>w.kind?'false':end-start>1e-6?(2*w.z-end-start)/(end-start):0);
 const control=s.range?'local twRange,twSide,twSpan='+s.range+','+(-sign)+',{'+span.join(',')+'}\n'+rideControl:'';
 const step=t=>t+' -- TW-route-step\n';
 if(s.range){
  lua=lua.replace('function onAddToSimulation()\n','function onAddToSimulation()\n'+step(' twZeroControl()'));
  lua=lua.replace(' elapsed=elapsed+dt\n',' elapsed=elapsed+dt\n'+step(' twControl(dt)'));
  if(!lua.includes(' twControl(dt) -- TW-route-step'))throw Error('control template');
 }
 if(!plan.advanced)return lua.replace('function onAddToSimulation()',()=> '-- TW-route-v1\n'+control+'-- TW-route-end\nfunction onAddToSimulation()');
 const center=beltCenterX(width);
 const order=plan.mode===2?wheelOrder(plan.axes):[];
 if(!order||(plan.mode===2&&!order.some(i=>plan.axes[i].role==='drive')))throw Error('経路番号を2点以上、重複なく指定してください');
 const extra=(plan.depth-.068)*.0683/.068;
 const numList=data=>'{'+data.join(',')+'}';
 const [roller,,drive]=fit?fit.map(d=>d[0]):[[1,1],null,[1,1]];
 const scales=[];
 const config=plan.axes.map((w,i)=>{
   const pieces=plan.packs[i].slice();
   if(i<plan.details.length)pieces.push(plan.details[i]);
   const dim=w.role==='drive'?drive:roller;
   scales.push(numList(pieces.map(d=>numList([d.r/(w.role==='drive'?.338:.325)/dim[0],d.width/(w.role==='drive'?.21:.19)/dim[1]]))));
   const parts=pieces.map(d=>numList([sign*(center+d.x),d.r/(w.role==='drive'?.338:.325),d.width/(w.role==='drive'?.21:.19)]));
   return '{wheelCount='+plan.packs[i].length+',design='+w.y+',kind='+w.kind+',group='+(w.kind?0:w.group)+',slope='+Math.tan(w.angle*Math.PI/180)+',r='+w.r+',parts='+numList(parts)+'}';
 });
 const plates=plateFrames(plan,width,center,0,0,0,1).map(m=>numList([m[2],m[4],m[9],sign*m[12],-m[13]]));
 const turns=order.map((i,k)=>{
   if(order.length<3)return 1;
   const a=plan.axes[order[(k+order.length-1)%order.length]],b=plan.axes[i],c=plan.axes[order[(k+1)%order.length]];
   return (b.z-a.z)*(c.y-b.y)-(b.y-a.y)*(c.z-b.z)<-1e-7?-1:1;
 });
 const defs=['-- TW-route-v1',control,
   'local twId,twStroke,twRate='+[1+plan.axes.findIndex(w=>w.role==='idler'),s.takeUp,s.rate*1000].join(','),'local twReach='+s.range,'local twMode,twShow,twArm,twDir,twMax,twHold,twLane='+[s.motion,!!s.arms,s.radius,s.sign,s.limit*Math.PI/180,!!s.hold,sign*armLane].join(','),
   'local twRadial,twWidth='+roller[0]+','+roller[1],'local twScales='+numList(scales),
   'local twTurns='+numList(turns),'local twAxes='+numList(config),'local twOrder='+numList(order.map(i=>i+1)),
   'local twPlates='+numList(plates),'local twExtra,twSlack,twMotion,twDriven='+[extra,sag*(1-plan.tension/100),plan.dynamic/100*(1-plan.tension/100),plan.sprung+plan.fixed].join(','),
   (fit?routeRuntime.replace('0,ty*d[1],tz*d[1],d[2],0,0,0,tz*d[3],-ty*d[3],','0,ty,tz,1,0,0,0,tz,-ty,'):routeRuntime).trimEnd(),'-- TW-route-end',''].join('\n');
 function sub(pattern,replacement){
  if(lua.split(pattern).length!==2)throw Error('非対応の履帯テンプレート '+pattern.slice(0,40));
  lua=lua.replace(pattern,()=>replacement);
 }

 const before=(a,b)=>sub(a,step(b)+a);
 const after=(a,b)=>sub(a+'\n',a+'\n'+step(b));
 sub('function onAddToSimulation()',defs+'function onAddToSimulation()');
 after(s.range?' twZeroControl() -- TW-route-step':'function onAddToSimulation()',' twReset();twDepth=twSlack;twFilter=twSlack;rebuild=twRebuild');
 before(' local speed,vok=0,false',' k=k*N/math.max(1,#twRoad);damping=damping*N/math.max(1,#twRoad)');
 after(' for i=1,N do local w=wheels[i];rayX=w.x','  if twAxes[i].kind==0 then');
 before(' -- Fixed end wheels:', ' end');
 sub(' for i=N+1,N+2 do\n',' for _,i in ipairs(twFixed) do -- TW-guide-loop\n');
 before(' -- Sweep the road wheels',' twBalance(points)');
 after('   local CONTACT_R=w.contact','   if twAxes[i].kind==0 then');
 before(' for i=1,N+2 do\n',' end');
 before(' -- Sweep the road wheels',' twKinematics(points,comp,contact)');
 if(s.hold){
  before('local function outputs(', 'local twForce,twTaut=0,false');
  before(' component.setOutputLogicSlotComposite(0,',' f[32]=twForce;b[13]=twTaut');
  sub('\n rebuild()\n','\n rebuild()\n'+step(' twForce=twTension;twTaut=twError>.001'));
 }

 sub('\n rebuild()\n','\n'+step(' twUpdate(dt)')+' rebuild()\n');
 before(' if #path==0 then rebuild() end',' if twAxes then if #path==0 then twRebuild() end;twDraw();return end');
 lua=lua.replace('w.r+0.02+math.min','w.r+0.02+twExtra+math.min').replace('w.r+0.02+d*','w.r+0.02+twExtra+d*');
 lua=lua.replace('if guideClock>=.05 or #terrainGuides==0 then','if #twOrder==0 and (guideClock>=.05 or #terrainGuides==0) then');
 lua=lua.replace('top-d+.015','top-d+.015+twExtra');
 lua=lua.replace('((N+2)*circumference)','((twDriven)*circumference)');
 return lua;
}

// Preserve the original design constants used for rotation, contact and
// reopening the BIN. Only the draw transforms consume the fitted dimensions.
function writeFit(lua,fit,plan){
 const [roller,,drive]=fit.map(d=>d[0]);
 const step=line=>'  '+line+' -- TW-fit-step\n';
 const insert=(needle,line)=>{
  const at=lua.lastIndexOf(needle);
  if(at<0)throw Error('missing mesh draw');
  lua=lua.slice(0,at)+step(line)+lua.slice(at);
 };
 if(!plan.advanced){
  insert('  if w.mesh==2 then ok=component.renderMesh2(m)else ok=component.renderMesh0(m)end',
    'local fitR,fitW='+roller[0]+','+roller[1]+';if w.mesh==2 then fitR,fitW='+drive[0]+','+drive[1]+' end;m[2]=m[2]/fitR;m[3]=m[3]/fitR;m[5]=m[5]/fitW;m[10]=m[10]/fitR;m[11]=m[11]/fitR');
  insert('  if component.renderMesh1(m)==false','m[2]=ty;m[3]=tz;m[5]=1');
 }
 return '-- TW-fit-v1 '+JSON.stringify(fit)+'\n'+lua;
}
