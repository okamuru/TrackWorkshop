#include <stddef.h>
#include <stdint.h>
#include <string.h>
#define _USE_MATH_DEFINES
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include "third_party/quickjs-ng/quickjs.h"
extern const char *twScript(void);
extern const uint8_t *twMountMesh(size_t *size);
#define MIN(a,b) ((a)<(b)?(a):(b))
typedef struct {float x,y,z;} NativeVec3;
#include "shared.h"
// Single UI thread. Vehicle input is passed as data, never evaluated as code.
static JSRuntime *runtime;
static JSContext *ctx;
static JSValue run;
static char message[512];
static const char *tw_error(void){return message;}
static JSValue utf(JSContext *c,JSValueConst self,int argc,JSValueConst *args){
 (void)self;
 size_t offset,len,bpe,size;
 if(argc!=1)return JS_EXCEPTION;
 JSValue b=JS_GetTypedArrayBuffer(c,args[0],&offset,&len,&bpe);
 if(JS_IsException(b))return JS_EXCEPTION;
 uint8_t *ptr=JS_GetArrayBuffer(c,&size,b);
 JSValue s=ptr&&offset<=size&&len<=size-offset?JS_NewStringLen(c,(char*)ptr+offset,len):JS_EXCEPTION;
 JS_FreeValue(c,b);return s;
}
static int failed(void){
 JSValue e=JS_GetException(ctx);
 const char *s=JS_ToCString(ctx,e);
 snprintf(message,sizeof(message),"%s",s?s:"geometry error");
 if(s)JS_FreeCString(ctx,s);
 JS_FreeValue(ctx,e);return 0;
}
static int setup(void){
 if(ctx)return JS_IsFunction(ctx,run);
 const char *trackBundle=twScript();if(!trackBundle||!*trackBundle)return 0;
 runtime=JS_NewRuntime();if(!runtime)return 0;
 JS_SetMemoryLimit(runtime,320*1024*1024);
 JS_SetMaxStackSize(runtime,768*1024);
 // Install only the language features used by the bundled compiler.
 // QuickJS requires the Eval intrinsic to parse the verified source below.
 ctx=JS_NewContextRaw(runtime);
 if(!ctx)return 0;
 if(JS_AddIntrinsicBaseObjects(ctx)||JS_AddIntrinsicEval(ctx)||
    JS_AddIntrinsicRegExp(ctx)||JS_AddIntrinsicJSON(ctx)||
    JS_AddIntrinsicMapSet(ctx)||JS_AddIntrinsicTypedArrays(ctx))return failed();
 JSValue global=JS_GetGlobalObject(ctx);
 size_t mountSize=0;
 const uint8_t *mount=twMountMesh(&mountSize);
 JSValue meshBuffer=JS_NewArrayBufferCopy(ctx,mount,mountSize);
 if(JS_IsException(meshBuffer)||
    JS_SetPropertyStr(ctx,global,"mountMeshBuffer",meshBuffer)<0||
    JS_SetPropertyStr(ctx,global,"decodeUTF8",JS_NewCFunction(ctx,utf,"decodeUTF8",1))<0){
  JS_FreeValue(ctx,global);
  return failed();
 }
 JS_FreeValue(ctx,global);
 JSValue compiled=JS_Eval(ctx,trackBundle,strlen(trackBundle),"workshop.js",JS_EVAL_TYPE_GLOBAL);
 if(JS_IsException(compiled))return failed();
 JS_FreeValue(ctx,compiled);
 global=JS_GetGlobalObject(ctx);
 run=JS_GetPropertyStr(ctx,global,"compileTrack");
 JS_FreeValue(ctx,global);
 return JS_IsException(run)?failed():JS_IsFunction(ctx,run);
}
typedef struct {RowDesign row;Shape shape;} State;
static int tw_size(void){return sizeof(State);}
static int tw_get(State *s,int id,double *v){
 RowDesign *d=&s->row;Layout *l=&d->layout;
 switch(id){
 case ROUTE_AUTO:*v=l->opt.mode==1;break;
 case ROUTE_LEGACY:*v=l->opt.mode==0;break;
 case ROUTE_MANUAL:*v=l->opt.mode==2;break;
 case MOTION_LINEAR:case MOTION_ARC:case MOTION_BOGIE:*v=l->opt.motion==id-MOTION_LINEAR;break;
 case AS_ROAD:case AS_GUIDE:case AS_TOP:*v=l->opt.route[d->selected].role==id-AS_ROAD;break;
 case REVERSE_ARM:*v=l->opt.reverseArm;break;
 case HOLD_LENGTH:*v=l->opt.holdLength;break;
 case SHOW_ARMS:*v=l->opt.arms;break;
 case UPPER_ENABLE:*v=l->enabled;break;
 case HEIGHT_MODE:*v=l->heightMode;break;
 case STOCK_DRIVE:*v=l->stockDrive>0?1:l->stockDrive;break;
 default:*v=rowValue(d,id);
 }
 return 1;
}
static int tw_change(State *s,int id,double value){
 RowDesign tmp=s->row;
 if(!changeRow(&tmp,id,value,30-(tmp.layout.enabled?rollerCount(&tmp):0)))return 0;
 s->row=tmp;return 1;
}
static int tw_select(State *s,int index){
 if(index<0||index>=s->row.n)return 0;
 s->row.selected=index;return 1;
}
static void tw_summary(State *s,double *out){
 RowDesign *d=&s->row;Layout *l=&d->layout;
 Suspension sag=suspension(l,d->n);
 double info[]={d->n,s->shape.wheels,s->shape.count,d->selected,l->side,l->hub,l->driveZ,l->driveY,l->idlerZ,l->idlerY,
 l->ox,l->oy,l->oz,l->mass,l->autoCOM,driveBaseLoad(d)*l->loadScale,sag.warnings,s->shape.pending,l->ride[0],l->rolling,l->enabled};
 memcpy(out,info,sizeof(info));
 for(int i=0;i<s->shape.count;i++){
  Part p=s->shape.part[i];double *v=out+21+i*6;
  v[0]=p.mesh;v[1]=p.m[14];v[2]=p.m[13];v[3]=p.r;
  v[4]=i<d->n?l->road[i].travel:p.m[1];v[5]=i<d->n?sag.down[i]:p.m[2];
 }
}
static void tw_side(State *s,int right,int pending){
 Layout *l=&s->row.layout;
 if(l->hub)l->side=!!right;
 if(pending){s->row.automatic=1;l->ox=right?1:-1;}
 syncDriveCount(&s->row);
}
static void tw_mate(State *target,State *base,double dx){
 target->row=base->row;Layout *l=&target->row.layout;l->side=!l->side;
 if(l->mass>0)l->ox+=dx;
}
static void tw_span(State *s,double span){
 Layout *l=&s->row.layout;if(l->heightMode==1)l->pairWidth=span;
}
static int tw_measure(State *s,double *relative,double mass,int tracks){
 Measurement m={.mass=mass,.tracks=tracks,.valid=tracks>0&&mass/tracks>=30&&mass/tracks<=100000};
 for(int i=0;i<3;i++){
  if(!isfinite(relative[i])||fabs(relative[i])>100)return 0;
  m.xyz[i]=round(relative[i]*1e6)/1e6;
 }
 return syncMass(&s->row.layout,m);
}
static void tw_free(void *p){free(p);}
static int tw_run(State *s,const uint8_t *bytes,int size,int mode,void **out){
 snprintf(message,sizeof(message),"Invalid track layout");
 if(!bytes||size<8||size>33554432||!setup())return 0;
 RowDesign *d=&s->row;
 int n=mode?d->n:0;
 if(mode&&(n<2||n>30))return 0;
 Suspension sag=suspension(&d->layout,n);
 // Remove sub-picometre residuals before serialising static compression.
 for(int i=0;i<n;i++)if(fabs(sag.down[i])<1e-12)sag.down[i]=0;
 // Bake per-lane reactions as fractions of this hub's supported mass.
 // Keep the previous argument format when compensation is disabled.
 double contact[60];
 memcpy(contact,sag.down,n*sizeof(double));
 int count=n;
 if(mode==2&&d->layout.opt.holdHeight){
  double share=d->layout.opt.trackShare;
  double mass=d->layout.mass*(share?share*.01:1);
  if(!(mass>0))return 0;
  for(int i=0;i<n;i++)contact[count++]=sag.kg[i]/mass;
 }
 JSValue args[]={JS_NewArrayBufferCopy(ctx,bytes,size),JS_NewArrayBufferCopy(ctx,(uint8_t*)&d->layout,n?LAYOUT_BYTES(n):0),
 JS_NewBool(ctx,mode==2),JS_NewArrayBufferCopy(ctx,(uint8_t*)contact,count*sizeof(double))};
 // Preview, apply and reload enter from different depths on the game thread.
 JS_UpdateStackTop(runtime);
 JSValue val=JS_Call(ctx,run,JS_UNDEFINED,4,args);
 for(int i=0;i<4;i++)JS_FreeValue(ctx,args[i]);
 if(JS_IsException(val))return failed();
 size_t len=0;uint8_t *raw=JS_GetArrayBuffer(ctx,&len,val);int result=0;
 if(mode==2){
  if(raw&&len>=8&&len<=33554432&&(*out=malloc(len))){memcpy(*out,raw,len);result=(int)len;}
 }else if(raw&&decode(&s->shape,raw,len,n)){
  if(!mode)*d=designFor(&s->shape,0);
  result=1;
 }
 JS_FreeValue(ctx,val);return result;
}
