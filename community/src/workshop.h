#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
// All calls are made on one editor thread. Values are in metres and kilograms.
// The document owns copies of its input BINs. Views expire on apply or close.
typedef struct Workshop Workshop;
#include "workshop_fields.h"
typedef struct {
 uint64_t id;
 int body,position[3],rotation[9],mirror;
 const uint8_t *bin;
 int size;
} TrackInput;
typedef struct {
 float pose[16],localCOM[3];
 double mass;
} BodyInput;
typedef struct {
 int mesh;
 double radius,transform[16];
} PreviewMesh;
typedef struct {
 double x,y;
} ScreenPoint;
typedef struct {
 ScreenPoint used,actual,limit[2][40];
 int showUsed,showActual,showLimit[2],warnings;
 double load,drop;
} ScreenGuides;
typedef enum { TW_IDLE, TW_OPENED, TW_DRAGGING, TW_LOCKED } PointerResult;
typedef struct {
 int index,linked,mate,selected,roads,rollers,links,pending,undo,dragging;
 double shaftLoad,mass;
} TrackStatus;
typedef struct {
 uint64_t id;
 const uint8_t *bytes;
 int size;
} CompiledTrack;
// All changes must be accepted together. The callback receives borrowed
// immutable buffers for this call only. It must not reenter the workshop.
typedef int (*AcceptTracks)(void *user,const CompiledTrack *tracks,int count);
// Send original placements to the owner on edit entry only. The owner
// must reload on success, as with a normal workbench commit.
int workshopUpgrade(Workshop *w,AcceptTracks accept,void *user);
int workshopCommit(Workshop *w,AcceptTracks accept,void *user);
int workshopOpen(Workshop *w,int index,int link);
int workshopStatus(Workshop *w,int index,TrackStatus *status);
int workshopLink(Workshop *w,int link);
int workshopSelect(Workshop *w,int wheel);
int workshopBeginDial(Workshop *w,int field);
int workshopDragDial(Workshop *w,double value);
int workshopRestoreDial(Workshop *w);
int workshopGestureChanged(Workshop *w);
int workshopEndDial(Workshop *w,int cancel);
Workshop *workshopCreate(const TrackInput *inputs,int count);
void workshopClose(Workshop *w);
int workshopMeasure(Workshop *w,const BodyInput *bodies,int count);
// Local-to-clip matrix in column-major order. Viewport origin is top left.
int workshopView(Workshop *w,int index,const double matrix[16],double x,double y,double width,double height);
int workshopMesh(Workshop *w,int index,int part,PreviewMesh *out);
int workshopGuides(Workshop *w,int index,ScreenGuides *out);
// link = -1 for matching pairs, 0 for one side, 1 for explicit mirroring.
int workshopPickable(Workshop *w,double x,double y,int allowSwitch);
int workshopHit(Workshop *w,double x,double y);
PointerResult workshopPress(Workshop *w,double x,double y,int link,int moveRow);
int workshopDraggingIdler(Workshop *w);
int workshopMove(Workshop *w,double x,double y,int shift);
int workshopRelease(Workshop *w,int cancel);
enum TwControlKind { Number, Pick, Toggle, Choice, Once, Cycle };
int workshopKind(int field);
typedef struct {double z,y,r;int role,order;double kg;} PanelWheel;
// Computed only when drawing the inspector. TrackStatus is part of the public ABI.
typedef struct {
 int roads,idlers,upper,warning,overrides,discs,movable,locked;
 double load,drop,compression,radius,span,offset,width[4],gap,actual[3];
} PanelInfo;
int workshopActualCOM(Workshop *w,int side,double xyz[3]);
int workshopPanelInfo(Workshop *w,int side,PanelInfo *out);
int workshopProfile(Workshop *w,PanelWheel wheels[32]);
int workshopMixed(Workshop *w,int id);
int workshopPort(Workshop *w);
int workshopPageSupported(Workshop *w,int page);
// 0 ready, -1 COM missing, -2 missing drive order, -3 incomplete path, positive duplicate rank.
int workshopIssue(Workshop *w);
void workshopClearError(void);
int workshopSwap(Workshop *w,int next);
int workshopCollision(int *first,int *second);
int workshopLimitError(void);
int workshopSetting(Workshop *w,int field,double value);
int workshopValue(Workshop *w,int field,double *value);
int workshopUndo(Workshop *w);
int workshopHistoryTruncated(Workshop *w);
void workshopCancel(Workshop *w);
int workshopApply(Workshop *w);
const uint8_t *workshopBin(Workshop *w,int index,int *size);
#ifdef __cplusplus
}
#endif
