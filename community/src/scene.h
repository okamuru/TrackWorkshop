// Editor math only. The scene owner supplies the latest clip transforms and
// a revision that changes on model replacement, never on camera movement.
#include "projection.h"
typedef struct {
 uint64_t revision;
 HitPlane plane[32];
 int count;
} Scene;
typedef struct {
 uint64_t revision;
 PlacedKey key;
 PointZY grab,origin;
 double lane;
 int wheel,rowMove;
 RowDesign start;
} Gesture;
static int sceneIndex(const Scene *s,const PlacedKey *key){
 if(!s->revision||s->count<1||s->count>32)return -1;
 for(int i=0;i<s->count;i++){
  const PlacedKey *p=&s->plane[i].key;
  if(p->vehicle==key->vehicle&&p->body==key->body&&p->component==key->component&&
     p->definition==key->definition&&!memcmp(p->rot,key->rot,sizeof(p->rot))&&
     !memcmp(p->xyz,key->xyz,sizeof(p->xyz)))return i;
 }
 return -1;
}
static int previewPlane(HitPlane *h,const State *st){
 const Shape *shape=&st->shape;
 if(st->row.n!=shape->roads||shape->roads<2||shape->roads>30)return 0;
 h->design=st->row;h->n=shape->roads+2;h->right=!!st->row.layout.side;
 for(int i=0;i<h->n;i++){
  const Part *p=shape->part+i;
  int k=i<shape->roads?i:shape->roads+(p->mesh==2);
  h->hubs[k].x=p->m[12];h->hubs[k].y=p->m[13];h->hubs[k].z=p->m[14];
  h->hubs[k].r=h->pending&&p->mesh!=2?0:p->r;
 }
 return 1;
}
enum {MISS,DRAG,OPEN_DRIVE};
static int beginGesture(Scene *s,Gesture *g,double u,double v){
 *g=(Gesture){0};
 if(s->count<1||s->count>32||!s->revision||!isfinite(u)||!isfinite(v)||fabs(u)>1||fabs(v)>1)return MISS;
 HitPlane p;PointZY off;
 for(int i=0;i<s->count;i++)if(s->plane[i].n<4||s->plane[i].n>32)return MISS;
 int k=pickHub(s->plane,s->count,u,v,&p,&off);
 if(k<0)return MISS;
 g->key=p.key;
 if(k==p.n-1)return OPEN_DRIVE;
 g->revision=s->revision;g->wheel=k;g->start=p.design;g->grab=off;
 g->lane=p.hubs[k].x;g->origin=(PointZY){p.hubs[k].z,p.hubs[k].y};
 return DRAG;
}
// Stage both previews before publishing either one. The scene owner supplies
// measurements for the same revision as the camera and component keys.
static int stageRow(Scene *s,int i,int link,RowDesign next,
 State *states,const uint8_t **inputs,const int *length){
 if(i<0||i>=s->count||s->count>32||!s->revision||next.n<2||next.n>30)return 0;
 HitPlane *h=s->plane+i;
 int j=link?mateOf(s->plane,s->count,i):-1;
 if(link&&j<0)return 0;
 syncDriveCount(&next);
 State preview[2]={0};preview[0].row=next;
 double width=link?fabs(axleDistance(&h->key,&s->plane[j].key)):0;
 for(int side=0;side<=!!link;side++){
  int idx=side?j:i;State *st=preview+side;HitPlane *p=s->plane+idx;
  if(side){st->row=next;st->row.layout=mateLayout(next.layout,&h->key,&p->key);}
  // Allow editing while COM is unavailable. Both commit paths still require it.
  if(p->measure.valid&&!syncMass(&st->row.layout,p->measure))return 0;
  tw_span(st,width);
  void *unused=NULL;
  if(!tw_run(st,inputs[idx],length[idx],1,&unused))return 0;
 }
 for(int side=0;side<=!!link;side++){
  int idx=side?j:i;states[idx]=preview[side];previewPlane(s->plane+idx,states+idx);
 }
 return 1;
}
// On failure keep the previous valid preview. Both sides are staged together.
static int dragPreview(Scene *s,Gesture *g,double u,double v,int shift,int link,
 State *states,const uint8_t **inputs,const int *length){
 if(!g->revision||g->revision!=s->revision||g->wheel<0||g->wheel>g->start.n||g->start.n>30)return 0;
 int i=sceneIndex(s,&g->key);if(i<0)return 0;
 HitPlane *h=s->plane+i;
 PointZY point;
 if(!unproject(h->clip,g->lane,u,v,&point))return 0;
 double dz=point.z-g->grab.z-g->origin.z,dy=point.y-g->grab.y-g->origin.y;
 if(shift){if(fabs(dz)>fabs(dy))dy=0;else dz=0;}
 double z=fabs(dz)<.0005?g->origin.z:round((g->origin.z+dz)*1000)/1000;
 double y=fabs(dy)<.0005?g->origin.y:round((g->origin.y+dy)*1000)/1000;
 RowDesign next=g->start;
 if(g->rowMove){
  next.selected=g->wheel;
  if(!translateRoads(&next,round(dz*1000)/1000,round(dy*1000)/1000))return 0;
 }else if(g->wheel==next.n){
  if(!moveIdler(&next,z,y,30-(next.layout.enabled?rollerCount(&next):0)))return 0;
 }else{
  if(next.layout.opt.axle[g->wheel].locked)return 0;
  next.selected=g->wheel;next.layout.road[g->wheel].z=z;next.layout.road[g->wheel].y=y;sortMovedAxis(&next);
 }
 return stageRow(s,i,link,next,states,inputs,length);
}
