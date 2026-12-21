// A draft is local to the editor. Input BINs remain owned by the document,
// immutable until the revision changes. No vehicle files are written here.
#pragma once
#include "workshop.h"
#include "scene.h"
enum { HISTORY_LIMIT=40 };
typedef struct {
 Scene *scene;
 State *states;
 const uint8_t **inputs;
 int *length;
 uint64_t revision;
 PlacedKey key[2];
 int index[2],pending[2],sides,history,dragged,historyTruncated;
 State original[2];
 RowDesign undo[HISTORY_LIMIT],before;
 Gesture gesture;
} Edit;
typedef struct {
 uint64_t revision;
 int sides;
 struct {PlacedKey key;RowDesign row;uint8_t *bytes;int size;} item[2];
} Edits;
static void releaseEdits(Edits *a){
 for(int i=0;i<2;i++)free(a->item[i].bytes);
 *a=(Edits){0};
}
static int activeEdit(const Edit *e){
 if(!e->sides||!e->revision||e->scene->revision!=e->revision)return 0;
 for(int k=0;k<e->sides;k++)
  if(sceneIndex(e->scene,e->key+k)!=e->index[k])return 0;
 return e->sides==1||mateOf(e->scene->plane,e->scene->count,e->index[0])==e->index[1];
}
static int stageEdit(Edit *e,RowDesign row){
 return activeEdit(e)&&stageRow(e->scene,e->index[0],e->sides==2,row,e->states,e->inputs,e->length);
}
// link=-1 enables automatic pairing only for matching, reciprocal layouts.
static int openEdit(Edit *e,Scene *s,int i,int link,State *states,const uint8_t **inputs,int *length){
 if(e->sides||!s||!s->revision||i<0||i>=s->count||s->count>32)return 0;
 int j=mateOf(s->plane,s->count,i);
 if(link<0)link=j>=0&&matchingRows(s->plane+i,s->plane+j);
 if(link&&j<0)return 0;
 e->scene=s;e->revision=s->revision;e->states=states;e->inputs=inputs;e->length=length;
 e->index[0]=i;e->index[1]=j;e->sides=link?2:1;
 for(int k=0;k<e->sides;k++){
  int pos=e->index[k];e->key[k]=s->plane[pos].key;e->pending[k]=s->plane[pos].pending;e->original[k]=states[pos];
 }
 if(!stageEdit(e,states[i].row)){memset(e,0,sizeof(*e));return 0;}
 for(int k=0;k<e->sides;k++){
  int pos=e->index[k];HitPlane *p=s->plane+pos;
  p->pending=0;previewPlane(p,states+pos);
 }
 return 1;
}
static void remember(Edit *e,RowDesign prev){
 if(e->history==HISTORY_LIMIT){
  e->historyTruncated=1;
  memmove(e->undo,e->undo+1,sizeof(RowDesign)*(HISTORY_LIMIT-1));
  e->history--;
 }
 e->undo[e->history++]=prev;
}
static int editSetting(Edit *e,int id,double value){
 if(!activeEdit(e)||e->gesture.revision||id<WHEEL_Z||id>SMALL_GRIP)return 0;
 RowDesign prev=e->states[e->index[0]].row,next=prev;
 int limit=30-(next.layout.enabled?rollerCount(&next):0);
 if(!changeRow(&next,id,value,limit))return 0;
 if(!memcmp(&prev,&next,sizeof(prev)))return 2; // valid, no change and no undo entry
 if(id==HOLD_HEIGHT&&next.layout.opt.holdHeight&&e->sides==2){
  const Layout *peer=&e->states[e->index[1]].row.layout;
  Suspension neutral=suspension(peer,next.n);
  for(int j=0;j<next.n;j++)next.layout.opt.held[j].side[peer->side!=0]=neutral.down[j];
 }
 if(!stageEdit(e,next))return 0;
 remember(e,prev);return 1;
}
static int pressWheel(Edit *e,double u,double v){
 if(!activeEdit(e)||e->gesture.revision)return 0;
 Gesture g;
 if(beginGesture(e->scene,&g,u,v)!=DRAG)return 0;
 int i=sceneIndex(e->scene,&g.key);
 if(i!=e->index[0]&&(e->sides!=2||i!=e->index[1]))return 0;
 e->gesture=g;e->before=e->states[e->index[0]].row;e->dragged=0;
 if(g.wheel<g.start.n){
  for(int k=0;k<e->sides;k++){
   int idx=e->index[k];
   e->states[idx].row.selected=g.wheel;
   e->scene->plane[idx].design.selected=g.wheel;
  }
 }
 return 1;
}
static int movePointer(Edit *e,double u,double v,int shift){
 if(!activeEdit(e)||!e->gesture.revision)return 0;
 if(!dragPreview(e->scene,&e->gesture,u,v,shift,e->sides==2,e->states,e->inputs,e->length))return 0;
 e->dragged=1;return 1;
}
static int releasePointer(Edit *e,int cancel){
 if(!activeEdit(e)||!e->gesture.revision)return 0;
 if(e->dragged){
  if(cancel){if(!stageEdit(e,e->before))return 0;}
  else{
   RowDesign current=e->states[e->index[0]].row;
   if(e->gesture.wheel<e->before.n)e->before.selected=e->gesture.wheel;
   if(memcmp(&e->before,&current,sizeof(current)))remember(e,e->before);
  }
 }
 e->gesture=(Gesture){0};e->dragged=0;return 1;
}
static int undoEdit(Edit *e){
 if(!activeEdit(e)||e->gesture.revision||!e->history||!stageEdit(e,e->undo[e->history-1]))return 0;
 e->history--;return 1;
}
static void cancelEdit(Edit *e){
 // Camera pose and mass measurements may have changed while editing.
 // Never copy an old plane, or a previous vehicle's design, over a new frame.
 if(activeEdit(e))for(int k=0;k<e->sides;k++){
  int idx=e->index[k];HitPlane *h=e->scene->plane+idx;
  e->states[idx]=e->original[k];h->pending=e->pending[k];
  previewPlane(h,e->states+idx);
 }
 memset(e,0,sizeof(*e));
}
// Write a new batch only after both BINs compile and parse successfully.
// The owning document accepts the batch as a unit or rejects it as a unit.
static int prepareEdits(Edit *e,Edits *out){
 if(!activeEdit(e)||e->gesture.revision||out->sides||out->item[0].bytes||out->item[1].bytes)return 0;
 for(int k=0;k<e->sides;k++){
  int i=e->index[k];RowDesign *r=&e->states[i].row;
  if((r->layout.autoCOM&&!e->scene->plane[i].measure.valid)||
     (r->layout.opt.mode==2&&!routeReady(r)))return 0;
 }
 if(!stageEdit(e,e->states[e->index[0]].row))return 0;
 Edits tmp={.revision=e->revision,.sides=e->sides};
 for(int k=0;k<e->sides;k++){
  int i=e->index[k];State *st=e->states+i;void *bytes=NULL;
  int n=tw_run(st,e->inputs[i],e->length[i],2,&bytes);
  tmp.item[k].key=e->key[k];tmp.item[k].row=st->row;tmp.item[k].bytes=bytes;tmp.item[k].size=n;
  State read={0};void *ignored=NULL;
  if(!n||!tw_run(&read,bytes,n,0,&ignored)||read.shape.pending||
     read.row.n!=st->row.n||read.row.layout.side!=st->row.layout.side||
     read.shape.wheels!=st->shape.wheels){releaseEdits(&tmp);return 0;}
 }
 *out=tmp;return 1;
}
// The document owns one output slot per placed track. Prepare all replacements
// off to the side and swap them only when the document still matches.
typedef struct {uint8_t *bytes;int size;} TrackBlob;
static int publishEdits(Edit *e,Edits *batch,TrackBlob *slots,AcceptTracks accept,void *user,const uint64_t *ids){
 if(!activeEdit(e)||!slots||batch->revision!=e->revision||batch->sides!=e->sides||
    e->gesture.revision||e->revision==UINT64_MAX)return 0;
 State ready[2]={0};
 for(int k=0;k<batch->sides;k++){
  int idx=e->index[k];void *ignored=NULL;
  RowDesign current=e->states[idx].row;
  if(!syncMass(&current.layout,e->scene->plane[idx].measure)||
     memcmp(&current,&batch->item[k].row,sizeof(current))||
     sceneIndex(e->scene,&batch->item[k].key)!=idx||
     !tw_run(ready+k,batch->item[k].bytes,batch->item[k].size,0,&ignored)||
     ready[k].shape.pending||ready[k].row.layout.side!=e->states[idx].row.layout.side)return 0;
 }
 // This is the final fallible operation. Nothing in the document changes
 // until the owner has accepted the complete set.
 if(accept){
  CompiledTrack replacement[2];
  for(int k=0;k<batch->sides;k++)replacement[k]=(CompiledTrack){
   ids[e->index[k]],batch->item[k].bytes,batch->item[k].size};
  if(!accept(user,replacement,batch->sides))return 0;
 }
 for(int k=0;k<batch->sides;k++){
  int idx=e->index[k];
  TrackBlob old=slots[idx];
  slots[idx]=(TrackBlob){batch->item[k].bytes,batch->item[k].size};
  batch->item[k].bytes=old.bytes;batch->item[k].size=old.size;
  e->inputs[idx]=slots[idx].bytes;e->length[idx]=slots[idx].size;
  e->states[idx]=ready[k];
  HitPlane *h=e->scene->plane+idx;h->pending=0;previewPlane(h,ready+k);
 }
 e->scene->revision++;memset(e,0,sizeof(*e));releaseEdits(batch);return 1;
}
#ifdef TW_SCENE_TEST
static int acceptEdits(Edit *e,Edits *batch,TrackBlob *slots){
 return publishEdits(e,batch,slots,NULL,NULL,NULL);
}
#endif
