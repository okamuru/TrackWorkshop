#include "workshop.h"
#include "engine.inc"
#include "session.h"
#include "guides.h"
struct Workshop {
 Scene scene;
 Edit draft;
 TrackBlob owned[32];
 const uint8_t *input[32];
 int length[32],body[32];
 uint64_t id[32];
 State *state;
 Viewport viewport;
 int dial,changed;
 RowDesign start;
};
// Errors only describe the most recent input, not a prior failed preview.
void workshopClearError(void){message[0]=0;}
int workshopCollision(int *first,int *second){
 const char *p=strstr(message,"overlap ");
 return p&&sscanf(p,"overlap %d %d",first,second)==2;
}
int workshopLimitError(void){
 if(strstr(message,"outside ends"))return 3;
 if(strstr(message,"Error: order"))return 4;
 if(strstr(message,"part count limit"))return 1;
 if(strstr(message,"placement size")||strstr(message,"preview mesh limit"))return 2;
 return 0;
}
static int validIndex(Workshop *w,int i){return w&&i>=0&&i<w->scene.count;}
static int validRotation(const int *r){
 for(int i=0;i<9;i++)if(r[i]<-1||r[i]>1)return 0;
 for(int i=0;i<3;i++)for(int j=0;j<=i;j++){
  int sum=0;for(int k=0;k<3;k++)sum+=r[i*3+k]*r[j*3+k];
  if(sum!=(i==j))return 0;
 }
 return 1;
}
void workshopClose(Workshop *w){
 if(!w)return;
 for(int i=0;i<w->scene.count;i++)free(w->owned[i].bytes);
 free(w->state);free(w);
}
Workshop *workshopCreate(const TrackInput *inputs,int count){
 if(!inputs||count<1||count>32)return NULL;
 Workshop *w=calloc(1,sizeof(*w));if(!w)return NULL;
 w->state=calloc(count,sizeof(State));if(!w->state)goto fail;
 w->scene.count=count;w->scene.revision=1;
 for(int i=0;i<count;i++){
  const TrackInput *t=inputs+i;
  if(!t->id||!t->bin||t->size<8||t->size>33554432||t->body<0||t->body>=8192||
     t->mirror<0||t->mirror>1||!validRotation(t->rotation))goto fail;
  int body=i;
  for(int j=0;j<i;j++){
   if(w->id[j]==t->id)goto fail;
   if(w->body[j]==t->body){body=j;}
  }
  w->body[i]=t->body;w->id[i]=t->id;
  uint8_t *copy=malloc(t->size);if(!copy)goto fail;
  memcpy(copy,t->bin,t->size);
  w->owned[i]=(TrackBlob){copy,t->size};w->input[i]=copy;w->length[i]=t->size;
  HitPlane *p=w->scene.plane+i;State *st=w->state+i;
  p->key.vehicle=w;p->key.component=&w->id[i];
  p->key.body=body==i?(void*)&w->body[i]:w->scene.plane[body].key.body;
  memcpy(p->key.rot,t->rotation,sizeof(p->key.rot));
  memcpy(p->key.xyz,t->position,sizeof(p->key.xyz));
  void *unused=NULL;if(!tw_run(st,copy,t->size,0,&unused))goto fail;
  p->pending=st->shape.pending;
  tw_side(st,t->mirror,p->pending);
  if(!tw_run(st,copy,t->size,1,&unused)||!previewPlane(p,st))goto fail;
 }
 return w;
fail:
 workshopClose(w);return NULL;
}
int workshopMeasure(Workshop *w,const BodyInput *bodies,int count){
 if(!w)return 0;
 // An invalid new measurement must not silently reuse an earlier frame.
 for(int i=0;i<w->scene.count;i++)w->scene.plane[i].measure.valid=0;
 if(!bodies||count<=0||count>8192)return 0;
 Whole all={.vehicle=w,.tracks=w->scene.count};
 for(int i=0;i<count;i++){
  const float *c=bodies[i].localCOM;
  if(!addMass(&all,bodies[i].pose,(NativeVec3){c[0],c[1],c[2]},bodies[i].mass))return 0;
 }
 if(!isfinite(all.mass)||all.mass<=0)return 0;
 for(int j=0;j<3;j++)all.center[j]/=all.mass;
 Measurement m[32];
 for(int i=0;i<w->scene.count;i++){
  if(w->body[i]>=count)return 0;
  m[i]=relativeMeasure(all,&w->scene.plane[i].key,bodies[w->body[i]].pose);
  if(!m[i].valid)return 0;
 }
 for(int i=0;i<w->scene.count;i++){
  HitPlane *p=w->scene.plane+i;
  p->measure=m[i];
  syncMass(&w->state[i].row.layout,m[i]);
  p->design=w->state[i].row;
 }
 return 1;
}
int workshopView(Workshop *w,int i,const double matrix[16],double x,double y,double width,double height){
 if(!validIndex(w,i))return 0;
 memset(w->scene.plane[i].clip,0,sizeof(w->scene.plane[i].clip));
 if(!matrix||!(width>0&&height>0)||!isfinite(width+height)||!isfinite(x+y))return 0;
 for(int k=0;k<16;k++)if(!isfinite(matrix[k]))return 0;
 w->viewport=(Viewport){x,y,width,height};
 memcpy(w->scene.plane[i].clip,matrix,16*sizeof(double));return 1;
}
int workshopMesh(Workshop *w,int i,int part,PreviewMesh *out){
 if(!validIndex(w,i)||!out||part<0)return 0;
 Shape *s=&w->state[i].shape;
 if(w->scene.plane[i].pending){
  if(part)return 0;
  part=s->roads+(s->part[s->roads].mesh!=2);
 }
 if(part>=s->count)return 0;
 Part *p=s->part+part;out->mesh=(int)p->mesh;out->radius=p->r;
 memcpy(out->transform,p->m,sizeof(p->m));return 1;
}
int workshopGuides(Workshop *w,int i,ScreenGuides *out){
 if(!validIndex(w,i)||!out||!w->viewport.width)return 0;
 *out=makeGuides(w->scene.plane+i,w->viewport);return 1;
}
int workshopPickable(Workshop *w,double x,double y,int allowSwitch){
 double u,v;Gesture g;
 if(!w||w->dial||!normalisedPointer(w->viewport,(Pixel){x,y},&u,&v)||!beginGesture(&w->scene,&g,u,v))return 0;
 int i=sceneIndex(&w->scene,&g.key);Edit *e=&w->draft;
 return i>=0&&(!e->sides||allowSwitch||e->index[0]==i||(e->sides==2&&e->index[1]==i));
}
int workshopHit(Workshop *w,double x,double y){
 return workshopPickable(w,x,y,0);
}
PointerResult workshopPress(Workshop *w,double x,double y,int link,int moveRow){
 double u,v;
 if(!w||w->dial||w->draft.gesture.revision||link< -1||link>1||!normalisedPointer(w->viewport,(Pixel){x,y},&u,&v))return TW_IDLE;
 Edit *e=&w->draft;Gesture g;
 int action=beginGesture(&w->scene,&g,u,v);if(!action)return TW_IDLE;
 int i=sceneIndex(&w->scene,&g.key);if(i<0)return TW_IDLE;
 if(!e->sides&&!openEdit(e,&w->scene,i,link,w->state,w->input,w->length))return TW_IDLE;
 if(i!=e->index[0]&&(e->sides!=2||i!=e->index[1]))return TW_IDLE;
 if(action==OPEN_DRIVE)return TW_OPENED;
 if(g.wheel<g.start.n&&g.start.layout.opt.axle[g.wheel].locked){
  workshopSelect(w,g.wheel);return TW_LOCKED;
 }
 if(moveRow&&(g.wheel>=g.start.n||!movableRoad(&g.start.layout,g.wheel)))return TW_IDLE;
 if(!pressWheel(e,u,v))return TW_IDLE;
 e->gesture.rowMove=moveRow;return TW_DRAGGING;
}
int workshopDraggingIdler(Workshop *w){
 if(!w||!w->draft.gesture.revision)return 0;
 Gesture *g=&w->draft.gesture;return g->wheel==g->start.n;
}
int workshopMove(Workshop *w,double x,double y,int shift){
 double u,v;
 return w&&normalisedPointer(w->viewport,(Pixel){x,y},&u,&v)&&movePointer(&w->draft,u,v,shift);
}
int workshopRelease(Workshop *w,int cancel){return w&&releasePointer(&w->draft,cancel);}
int workshopKind(int id){
 switch(id){
 #define TW_CONTROL(field,kind,...) case TW_##field:return kind;
 #include "controls.inc"
 #undef TW_CONTROL
 default:return -1;
 }
}
static RowDesign *currentRow(Workshop *w){
 return w&&activeEdit(&w->draft)?&w->state[w->draft.index[0]].row:NULL;
}
int workshopMixed(Workshop *w,int id){
 RowDesign *r=currentRow(w);return r&&mixedField(r,id);
}
// Mirror the calibration/ride/drive predicates of native/current/panel.h.
int workshopPageSupported(Workshop *w,int page){
 RowDesign *r=currentRow(w);if(!r)return 0;
 const Layout *l=&r->layout;
 if(page==6)return l->hub||l->mass>0;
 if(page==7||page==26)return l->ride[0]>0;
 if(page==8)return l->hub&&l->rolling>=.9;
 if(page==30)return l->heightMode>=0&&l->ride[0]>0;
 if(page==31||page==32)return l->hub&&l->stockDrive>=0;
 return page>=0&&page<=29;
}
int workshopPort(Workshop *w){
 RowDesign *r=currentRow(w);return r&&r->layout.opt.hasPort;
}
int workshopIssue(Workshop *w){
 RowDesign *r=currentRow(w);if(!r)return 0;
 for(int k=0;k<w->draft.sides;k++){
  int i=w->draft.index[k];
  if(w->state[i].row.layout.autoCOM&&!w->scene.plane[i].measure.valid)return -1;
 }
 AxleOptions *a=&r->layout.opt;
 if(a->mode!=2||routeReady(r))return 0;
 if(!a->driveOrder)return -2;
 int used[100]={0};
 for(int i=-2;i<r->n+(r->layout.enabled?rollerCount(r):0);i++){
  int n=(int)(i==-2?a->driveOrder:i==-1?a->idlerOrder:i<r->n?a->route[i].order:a->upperOrder[i-r->n]);
  if(n<0||n>99)return -3;
  if(n&&used[n]++)return n;
 }
 return -3;
}
int workshopSetting(Workshop *w,int id,double v){
 RowDesign *r=currentRow(w);
 if(!r||w->dial||w->draft.gesture.revision||!isfinite(v))return 0;
 if(workshopKind(id)==Pick){
  RowDesign next=*r;
  if(!changeRow(&next,id,v,30))return 0;
  for(int k=0;k<w->draft.sides;k++){
   int i=w->draft.index[k];RowDesign *side=&w->state[i].row;
   side->upperIndex=next.upperIndex;side->discIndex=next.discIndex;
   w->scene.plane[i].design=*side;
  }
  return 1;
 }
 return editSetting(&w->draft,id,v);
}
int workshopValue(Workshop *w,int id,double *v){
 if(!w||!v||id<WHEEL_Z||id>SMALL_GRIP||!activeEdit(&w->draft))return 0;
 return tw_get(w->state+w->draft.index[0],id,v);
}
// A paired draft has one history relative to the primary mount. Move that
// history too so undo and cancel still address their original components.
int workshopSwap(Workshop *w,int next){
 if(!w||w->dial)return 0;
 Edit *e=&w->draft;
 if(!activeEdit(e)||e->sides!=2||e->gesture.revision||e->index[1]!=next)return 0;
 for(int i=0;i<e->history;i++)e->undo[i].layout=mateLayout(e->undo[i].layout,e->key,e->key+1);
 State tmp=e->original[0];e->original[0]=e->original[1];e->original[1]=tmp;
 PlacedKey k=e->key[0];e->key[0]=e->key[1];e->key[1]=k;
 int i=e->index[0];e->index[0]=next;e->index[1]=i;
 i=e->pending[0];e->pending[0]=e->pending[1];e->pending[1]=i;
 return 1;
}
int workshopHistoryTruncated(Workshop *w){return w&&w->draft.historyTruncated;}
int workshopUndo(Workshop *w){return w&&!w->dial&&undoEdit(&w->draft);}
void workshopCancel(Workshop *w){
 if(!w)return;
 w->dial=0;cancelEdit(&w->draft);
 for(int i=0;i<w->scene.count;i++){
  HitPlane *p=w->scene.plane+i;
  if(p->measure.valid)syncMass(&w->state[i].row.layout,p->measure);
  p->design=w->state[i].row;
 }
}
// Rebuild each outdated member from its OWN immutable entry snapshot.
// Never publish a draft, propagate the first lane's settings or rewrite
// a current member of a mixed-version pair. A just-started drag is safe.
int workshopUpgrade(Workshop *w,AcceptTracks accept,void *user){
 if(!w||!accept||w->dial||!activeEdit(&w->draft))return 0;
 Edit *e=&w->draft;
 if(e->history||e->dragged)return 0;
 int n=0,ok=0;
 CompiledTrack batch[2]={0};
 void *buffers[2]={0};
 for(int k=0;k<e->sides;k++){
  State *src=&e->original[k];
  if(src->shape.protectedVersion)return -2;
  n+=src->shape.legacy;
 }
 if(!n)return 0;
 n=0;
 for(int k=0;k<e->sides;k++){
  State *src=&e->original[k];if(!src->shape.legacy)continue;
  int i=e->index[k];
  State st=*src,check={0};void *unused=NULL;
  if(e->pending[k]||!syncMass(&st.row.layout,w->scene.plane[i].measure)||
     (st.row.layout.opt.mode==2&&!routeReady(&st.row)))goto done;
  int size=tw_run(&st,w->input[i],w->length[i],2,&buffers[n]);
  if(!size||!tw_run(&check,buffers[n],size,0,&unused)||!check.shape.currentVersion||
     check.row.n!=st.row.n||check.shape.wheels!=st.shape.wheels)goto done;
  const double *a=(const double*)&st.row.layout,*b=(const double*)&check.row.layout;
  for(size_t j=0;j<LAYOUT_BYTES(st.row.n)/sizeof(double);j++)
   if(!isfinite(a[j])||!isfinite(b[j])||fabs(a[j]-b[j])>1e-8)goto done;
  batch[n]=(CompiledTrack){w->id[i],buffers[n],size};n++;
 }
 ok=accept(user,batch,n);
done:
 free(buffers[0]);free(buffers[1]);return ok?n:-1;
}
int workshopCommit(Workshop *w,AcceptTracks accept,void *user){
 Edits b={0};
 if(!w||w->dial||!prepareEdits(&w->draft,&b))return 0;
 int ok=publishEdits(&w->draft,&b,w->owned,accept,user,w->id);releaseEdits(&b);return ok;
}
const uint8_t *workshopBin(Workshop *w,int i,int *size){
 if(!validIndex(w,i)||!size)return NULL;
 *size=w->length[i];return w->input[i];
}
int workshopApply(Workshop *w){return workshopCommit(w,NULL,NULL);}
int workshopOpen(Workshop *w,int i,int link){
 if(!validIndex(w,i)||w->dial||link< -1||link>1)return 0;
 return openEdit(&w->draft,&w->scene,i,link,w->state,w->input,w->length);
}
int workshopStatus(Workshop *w,int i,TrackStatus *status){
 if(!w||!status)return 0;
 Edit *e=&w->draft;
 if(i<0&&activeEdit(e))i=e->index[0];
 if(!validIndex(w,i))return 0;
 State *s=w->state+i;RowDesign *r=&s->row;
 HitPlane *p=w->scene.plane+i;
 int j=mateOf(w->scene.plane,w->scene.count,i);
 // Count the actual shoe mesh, ignoring arms, axle shafts and rim details.
 int shoes=0;
 for(int k=0;k<s->shape.count;k++)shoes+=s->shape.part[k].mesh==1;
 *status=(TrackStatus){.index=i,.linked=e->sides==2&&(i==e->index[0]||i==e->index[1]),
  .mate=j,.selected=r->selected,.roads=r->n,.rollers=r->layout.enabled?rollerCount(r):0,
  .links=shoes/(r->layout.opt.linkStyle==2?2:1),.pending=p->pending,.undo=e->history,
  .dragging=!!e->gesture.revision||!!w->dial,.shaftLoad=driveBaseLoad(r)*r->layout.loadScale,
  .mass=p->measure.valid?p->measure.mass:0};
 return 1;
}
int workshopSelect(Workshop *w,int wheel){
 if(!w||w->dial||!activeEdit(&w->draft)||w->draft.gesture.revision)return 0;
 Edit *e=&w->draft;
 if(wheel<0||wheel>=e->states[e->index[0]].row.n)return 0;
 for(int k=0;k<e->sides;k++){
  int i=e->index[k];e->states[i].row.selected=wheel;
  e->scene->plane[i].design.selected=wheel;
 }
 return 1;
}
int workshopLink(Workshop *w,int link){
 if(!w||w->dial||!activeEdit(&w->draft)||w->draft.gesture.revision)return 0;
 Edit *e=&w->draft;
 if((e->sides==2)==!!link)return 1;
 int i=e->index[0],j=mateOf(w->scene.plane,w->scene.count,i);
 if(j<0)return 0;
 HitPlane *peer=w->scene.plane+j;
 if(link){
  e->index[1]=j;e->original[1]=w->state[j];e->pending[1]=peer->pending;e->key[1]=peer->key;
 }
 int old=e->sides;e->sides=link?2:1;
 if(!stageEdit(e,w->state[i].row)){e->sides=old;return 0;}
 if(link)peer->pending=0;
 else{
  peer->pending=e->pending[1];w->state[j]=e->original[1];
  syncMass(&w->state[j].row.layout,peer->measure);
 }
 return previewPlane(peer,w->state+j);
}
int workshopBeginDial(Workshop *w,int id){
 if(!w||w->dial||!activeEdit(&w->draft)||w->draft.gesture.revision||
    workshopKind(id)!=Number)return 0;
 w->start=w->state[w->draft.index[0]].row;w->dial=id;w->changed=0;return 1;
}
int workshopDragDial(Workshop *w,double value){
 if(!w||!w->dial||!activeEdit(&w->draft)||!isfinite(value))return 0;
 RowDesign r=w->start;int limit=30-(r.layout.enabled?rollerCount(&r):0);
 if(!changeRow(&r,w->dial,value,limit)||!stageEdit(&w->draft,r))return 0;
 w->changed=memcmp(&r,&w->start,sizeof(r))!=0;return 1;
}
// Return to the precise state the pointer grabbed, including overrides and mixed values.
int workshopRestoreDial(Workshop *w){
 if(!w||!w->dial||!activeEdit(&w->draft))return 0;
 if(w->changed&&!stageEdit(&w->draft,w->start))return 0;
 w->changed=0;return 1;
}
int workshopGestureChanged(Workshop *w){
 if(!w||!activeEdit(&w->draft))return 0;
 if(w->dial)return w->changed;
 Edit *e=&w->draft;
 if(!e->dragged)return 0;
 RowDesign before=e->before;
 if(e->gesture.wheel<before.n)before.selected=e->gesture.wheel;
 return memcmp(&before,&e->states[e->index[0]].row,sizeof(before))!=0;
}
int workshopEndDial(Workshop *w,int cancel){
 if(!w||!w->dial||!activeEdit(&w->draft))return 0;
 if(w->changed){
  if(cancel){if(!stageEdit(&w->draft,w->start))return 0;}
  else remember(&w->draft,w->start);
 }
 w->changed=0;w->dial=0;return 1;
}

int workshopActualCOM(Workshop *w,int side,double xyz[3]){
 if(!w||!xyz||!validIndex(w,side))return 0;
 const Measurement *m=&w->scene.plane[side].measure;
 if(!m->valid)return 0;
 for(int k=0;k<3;k++)xyz[k]=m->xyz[k];
 return 1;
}
int workshopPanelInfo(Workshop *w,int side,PanelInfo *out){
 if(!w||!out||!validIndex(w,side))return 0;
 RowDesign *r=&w->state[side].row;
 Layout *l=&r->layout;
 HitPlane *h=w->scene.plane+side;
 int j=r->selected;
 if(j<0||j>=r->n)return 0;
 Suspension s=suspension(l,r->n);
 *out=(PanelInfo){.roads=roleCount(r,0),.idlers=1+roleCount(r,1),
   .upper=roleCount(r,2)+(l->enabled?rollerCount(r):0),
   .load=s.kg[j],.drop=s.down[j],.compression=l->road[j].travel-s.down[j],
   .radius=armRadius(l,j),.span=packWidth(l,j),.offset=l->road[j].x,
   .discs=discCount(l->opt.axle[j].count),.gap=l->opt.axle[j].gap};
 for(int i=0;i<out->discs;i++)out->width[i]=axisWidth(l,j,i);
 for(int a=0;a<r->n;a++){
  out->movable+=movableRoad(l,a);
  out->locked+=!!l->opt.axle[a].locked;
 }
 workshopActualCOM(w,side,out->actual);
 double ground=INFINITY,lo=INFINITY,hi=-INFINITY;
 for(int i=0;i<r->n;i++)if(!l->opt.route[i].role){
  if(l->opt.axle[i].spring||l->opt.axle[i].damp)out->overrides++;
  ground=fmin(ground,l->road[i].y-axisRadius(l,i)-.015);
  lo=fmin(lo,l->road[i].z);hi=fmax(hi,l->road[i].z);
 }
 if(l->heightMode==1){
  out->warning=s.warnings;
  if(!out->warning&&isfinite(ground))for(int i=r->n;i<h->n;i++)
   if(h->hubs[i].r>0&&h->hubs[i].y-h->hubs[i].r-.02<ground-1e-5)out->warning=16;
 }
 if(!out->warning&&l->mass>0&&hi>lo&&(-l->oz<lo||-l->oz>hi))out->warning=32;
 return 1;
}
int workshopProfile(Workshop *w,PanelWheel wheels[32]){
 RowDesign *r=currentRow(w);if(!r||!wheels)return 0;
 Layout *l=&r->layout;AxleOptions *a=&l->opt;
 Suspension loads=suspension(l,r->n);
 int n=r->n+(l->enabled?rollerCount(r):0);
 for(int j=0;j<n;j++){
  int road=j<r->n,k=road?j:j-r->n;Road v=road?l->road[k]:l->roller[k];
  wheels[j]=(PanelWheel){v.z,v.y,road?axisRadius(l,k):v.r,road?(int)a->route[k].role:2,
   (int)(road?a->route[k].order:a->upperOrder[k]),road?loads.kg[k]:0};
 }
 wheels[n]=(PanelWheel){l->driveZ,l->driveY,a->driveR,3,(int)a->driveOrder};
 wheels[n+1]=(PanelWheel){l->idlerZ,l->idlerY,a->idlerR,4,(int)a->idlerOrder};
 return n+2;
}
