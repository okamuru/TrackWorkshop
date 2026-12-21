typedef struct {double mesh,r,m[16];} Part;
typedef struct {double z,y,r,width,travel,x;} Road;
// Wire format after the legacy 194 doubles. A zero count means a single disc.
// Zero stiffness/damping inherit. Damping -1 explicitly selects zero.
typedef struct {double count,gap;} DiscSet;
typedef struct {double count,gap,spring,damp,locked;} RoadOptions;
// Extended records follow the original 218 numbers, keeping existing BIN tags readable.
typedef struct {double diameter,width;} DiscSize;
typedef struct {double side[2];} HeldTravel;
typedef struct {double role,angle,group,order;DiscSize disc[4];} AxisRoute;
typedef struct {
 double driveR,driveWidth,driveX,ratio,idlerR,idlerWidth,idlerX,idlerCount,idlerGap,pitch,freeRoad,freeUpper;
 DiscSet upper[28];
 RoadOptions axle[30];
 double mode,thickness,tension,dynamic,linkStyle,wheelStyle,driveOrder,idlerOrder;
 double upperOrder[28];
 AxisRoute route[30];
 double motion,arms,armLength,reverseArm,bogieLimit,holdLength,actuator,hasPort,takeUp,rate;
 // Extension at offset 624. Zero values reproduce older designs.
 double trackShare,loadCenter,antiPitch,springHeight,droop[30]; // manual metres + 1, zero inherits
 // Snapshot both lanes so a linked edit never copies left sag to the right.
 double holdHeight;
 HeldTravel held[30];
} AxleOptions;
typedef char AxleProtocolSizeCheck[sizeof(AxleOptions)==719*sizeof(double)?1:-1];
typedef struct {double width,sag,enabled,saved;Road roller[28];
 double driveZ,driveY,idlerZ,idlerY,side,ox,oy,oz,mass,hub,autoCOM;
 double ride[4]; // spring, damping ratio, longitudinal and lateral grip (%)
 double heightMode,pairWidth; // -1 unsupported, 0 full extension, 1 design height
 double stockDrive; // -1 unavailable, 0 original Hub, 1 stock-style, 2 stock-style with Small grip
 double volume; // -1 unsupported, 0 muted, 100 previous peak gain
 double rolling,loadWheels,loadScale; // -1 for unsupported scripts
 AxleOptions opt; Road road[32];} Layout;
#include "suspension.h"
#define LAYOUT_BYTES(n) (offsetof(Layout,road)+(n)*sizeof(Road))
typedef char RowProtocolSizeCheck[offsetof(Layout,road)==913*sizeof(double)?1:-1];
typedef struct {int roads,wheels,count,right,pending,legacy,protectedVersion,currentVersion;Layout layout;Part part[512];} Shape;
typedef struct {void *vehicle,*body,*component,*definition; int xyz[3],rot[9];} PlacedKey;
#include "layout.h"
typedef struct {int valid,tracks,bodies;double mass,xyz[3];} Measurement;
typedef struct {PlacedKey key;Measurement measure;RowDesign design;int right,total,links,pending,pair,linked,mirror;double clip[16];int n; struct {double x,y,z,r;} hubs[32];} HitPlane;
// Same mass source and body transforms used by the build-pinned vehicle COM.
// Accumulate in vehicle coordinates, avoiding the world-space float round trip.
typedef struct {void *vehicle;unsigned long long stamp;int bodies,tracks;double mass,center[3];} Whole;
static int bodyMatrix(const float *m){
 for(int i=0;i<16;i++)if(!isfinite(m[i]))return 0;
 for(int i=0;i<3;i++)for(int j=0;j<=i;j++){
  double dot=0;
  for(int k=0;k<3;k++)dot+=m[4*i+k]*m[4*j+k];
  if(fabs(dot-(i==j))>.001)return 0;
 }
 return fabs(m[15]-1)<.001;
}
static int addMass(Whole *sum,const float *m,NativeVec3 c,double kg){
 if(!isfinite(kg)||kg<0||!bodyMatrix(m))return 0;
 if(kg>0){
  for(int k=0;k<3;k++){
   double v=m[12+k]+m[k]*(double)c.x+m[4+k]*(double)c.y+m[8+k]*(double)c.z;
   if(!isfinite(v))return 0;
   sum->center[k]+=v*kg;
  }
  sum->mass+=kg;
 }
 sum->bodies++;return 1;
}
static Measurement relativeMeasure(Whole w,const PlacedKey *k,const float *m){
 Measurement a={0};
 if(!w.vehicle||w.vehicle!=k->vehicle||!bodyMatrix(m)||!w.tracks)return a;
 double local[3]={0};
 for(int i=0;i<3;i++){
  for(int j=0;j<3;j++)local[i]+=m[i*4+j]*(w.center[j]-m[12+j]);
  local[i]-=.25*k->xyz[i];
 }
 for(int i=0;i<3;i++){
  for(int j=0;j<3;j++)a.xyz[i]+=k->rot[i*3+j]*local[j];
  if(!isfinite(a.xyz[i])||fabs(a.xyz[i])>100)return (Measurement){0};
  a.xyz[i]=round(a.xyz[i]*1e6)/1e6;
 }
 a.mass=w.mass;a.tracks=w.tracks;a.bodies=w.bodies;
 a.valid=w.mass/w.tracks>=30&&w.mass/w.tracks<=100000;
 return a;
}
static int syncMass(Layout *l,Measurement a){
 if(!l->autoCOM)return 1;
 if(!a.valid||l->mass<=0)return 0;
 l->ox=-a.xyz[0];l->oy=-a.xyz[1];l->oz=-a.xyz[2];l->mass=a.mass/a.tracks;
 return 1;
}

#include "pairing.h"
static int decode(Shape *shape,void *raw,size_t size, int n){
  if(size<30*sizeof(double)||size%8)return 0;
  const double *v=raw;
  for(size_t i=0;i<size/8;i++)if(!isfinite(v[i])||fabs(v[i])>(i==15?100000:1024))return 0;
  int roads=(int)v[0],wheels=(int)v[1];
  if(roads!=v[0]||wheels!=v[1])return 0;
  if(roads<2||roads>30)return 0;
  int saved=(int)v[6],enabled=(int)v[5];
  if(saved<0||saved>28||saved!=v[6]||(enabled!=0&&enabled!=1)||wheels!=roads+2+enabled*saved)return 0;
  size_t header=30*sizeof(double)+(roads+saved)*sizeof(Road)+sizeof(AxleOptions);
  if(size<header||(size-header)%sizeof(Part)||size>header+sizeof(shape->part))return 0;
  int parts=(int)((size-header)/sizeof(Part));
  if(roads<2||roads+2>wheels||wheels>32||parts<=wheels||(n&&n!=roads))return 0;
  shape->roads=roads;shape->wheels=wheels;shape->count=parts;
  shape->right=(int)v[4];shape->layout.width=v[2];shape->layout.sag=v[3];
  shape->layout.enabled=enabled;shape->layout.saved=saved;
  memset(shape->layout.roller,0,sizeof(shape->layout.roller));
  memcpy(&shape->layout.driveZ,v+7,11*sizeof(double));
  memcpy(shape->layout.ride,v+18,sizeof(shape->layout.ride));
  shape->layout.heightMode=v[22];shape->layout.pairWidth=v[23];
  shape->layout.stockDrive=v[24];shape->layout.volume=v[25];
  if(v[29]!=0&&v[29]!=1&&v[29]!=2&&v[29]!=4&&v[29]!=8)return 0;
  shape->pending=v[29]==1;shape->legacy=v[29]==2;shape->protectedVersion=v[29]==4;shape->currentVersion=v[29]==8;
  shape->layout.rolling=v[26];shape->layout.loadWheels=v[27];shape->layout.loadScale=v[28];
  memcpy(shape->layout.roller,v+30,saved*sizeof(Road));
  memcpy(shape->layout.road,v+30+saved*6,roads*sizeof(Road));
  memcpy(&shape->layout.opt,v+30+(saved+roads)*6,sizeof(AxleOptions));
  memcpy(shape->part,(const char*)raw+header,size-header);
  return 1;
}
