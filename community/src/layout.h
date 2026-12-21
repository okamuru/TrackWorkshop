// The drive axle is fixed to its pipe. Edits to either wheel row are atomic.
typedef struct {
 Layout layout;
 int n,selected,upperIndex,discIndex,automatic,interleaved,group;
 double spacing,extra,overlap;
} RowDesign;
enum {WHEEL_Z=1,WHEEL_Y,DIAMETER,WIDTH,TRAVEL,LANE,BELT,SAG,ROW_COUNT,SPAN,
      GAP,GROUP,EXTRA,SYNC,STAGGER,EVEN,ROW_DIAM,ROW_WIDTH,ROW_TRAVEL,ROW_Y,OVERLAP,
      UPPER_ENABLE,UPPER_N,UPPER_SPAN,UPPER_Z,UPPER_Y,UPPER_D,UPPER_W,AXLE_Z,AXLE_Y,FLIP_Z,HUB_MASS,HUB_X,HUB_Y,HUB_Z,AUTO_COM,
      RIDE_SPRING,RIDE_DAMP,RIDE_FORWARD,RIDE_SIDE,RIDE_RESET,HEIGHT_MODE,STOCK_DRIVE,TRACK_VOLUME,ROLL_LOSS,DRIVE_LOAD_SCALE,DRIVE_RESET,
      DRIVE_D,DRIVE_W,DRIVE_X,DRIVE_SYNC,DRIVE_RATIO,IDLER_D,IDLER_W,IDLER_X,IDLER_COUNT,IDLER_GAP,
      EXTEND_FRONT,EXTEND_REAR,TRACK_PITCH,ROAD_FOLLOW,UPPER_FOLLOW,
      DISC_COUNT,DISC_GAP,AXLE_SPRING,AXLE_DAMP,AXLE_CLEAR,AXLE_LOCK,AXLE_REMOVE,AXLE_COPY,ALIGN_BASE,
      ROW_DISCS,ROW_GAP,ROW_X,ODD_DISCS,ODD_GAP,ODD_WIDTH,ODD_X,EVEN_DISCS,EVEN_GAP,EVEN_WIDTH,EVEN_X,
      UPPER_X,UPPER_DISCS,UPPER_GAP,RETURN_INDEX,RETURN_Z,RETURN_Y,RETURN_D,RETURN_W,RETURN_X,RETURN_DISCS,RETURN_GAP,
      ROUTE_AUTO,ROUTE_MANUAL,ROUTE_LEGACY,TRIANGLE,DRIVE_REL_Z,DRIVE_REL_Y,ADD_GUIDE,
      AS_ROAD,AS_GUIDE,AS_TOP,AXIS_ANGLE,LINK_GROUP,PATH_NUMBER,DRIVE_NUMBER,IDLER_NUMBER,UPPER_NUMBER,
      PICK_DISC,DISC_DIA,DISC_WIDTH,DISC_RESET,PLATE_DEPTH,TIGHTNESS,MOTION_SAG,PLATE_STYLE,RIM_STYLE,RESET_ORDER,
      MOTION_LINEAR,MOTION_ARC,MOTION_BOGIE,SHOW_ARMS,ARM_LENGTH,REVERSE_ARM,BOGIE_LIMIT,HOLD_LENGTH,ACTUATOR,TAKE_UP,TAKE_RATE,SPRING_RESET,GRIP_RESET,
      ROW_CENTER_Z,ROW_CENTER_Y,ROW_SHIFT_Z,ROW_SHIFT_Y,SPRING_HEIGHT,DROOP,BUMP,TRAVEL_AUTO,TRACK_SHARE,LOAD_CENTER,ANTI_PITCH,HOLD_HEIGHT,SMALL_GRIP};
#include "route_model.h"
static int rideField(int id){return id>=RIDE_SPRING&&id<=RIDE_SIDE;}
static void syncDriveCount(RowDesign *x){
 if(x->layout.hub&&x->layout.rolling>=.9)x->layout.loadWheels=(roleCount(x,0)*10.5+roleCount(x,1)*20)/10.5;
}
static double driveBaseLoad(const RowDesign *x){return 40+10.5*roleCount(x,0)+20*roleCount(x,1);}
static double rowSpan(const RowDesign *x){return x->layout.road[x->n-1].z-x->layout.road[0].z;}
static int rollerCount(const RowDesign *x){return (int)x->layout.saved;}
static double rollerSpan(const RowDesign *x){
 int n=rollerCount(x);double lo=INFINITY,hi=-INFINITY;
 for(int i=0;i<n;i++){double z=x->layout.roller[i].z;lo=fmin(lo,z);hi=fmax(hi,z);}
 return n>1?hi-lo:0;
}
static double rollerCenter(const RowDesign *x){
 int n=rollerCount(x);double lo=INFINITY;
 for(int i=0;i<n;i++)lo=fmin(lo,x->layout.roller[i].z);
 return n?lo+rollerSpan(x)*.5:0;
}
static int discCount(double n){return n>1?(int)n:1;}
static int extraDiscs(const RowDesign *x){
 const AxleOptions *a=&x->layout.opt;int k=discCount(a->idlerCount)-1;
 for(int i=0;i<x->n;i++)k+=discCount(a->axle[i].count)-1;
 if(x->layout.enabled)for(int i=0;i<rollerCount(x);i++)k+=discCount(a->upper[i].count)-1;
 return k;
}
static int upperIndex(const RowDesign *x){return x->upperIndex>=0&&x->upperIndex<rollerCount(x)?x->upperIndex:0;}
static int editRollers(RowDesign *x,int id,double value){
 Layout *l=&x->layout;Road *r=l->roller;
 int count=rollerCount(x),limit=30-x->n;
 if(id==UPPER_ENABLE){
  if(l->enabled){l->enabled=0;return 1;}
  if(!limit||count>limit)return 0;
  l->enabled=1;
  if(!count){
   double high=-10,rad=fmin(.14,fmax(.08,l->road[0].r*.48));
   for(int i=0;i<x->n;i++)high=fmax(high,l->road[i].y+l->road[i].r);
   double span=rowSpan(x)*.8,mid=(l->road[0].z+l->road[x->n-1].z)*.5;
   count=MIN(limit,MIN(3,1+(int)floor(span/(2*rad+.05))));
   l->saved=count;
   for(int i=0;i<count;i++)r[i]=(Road){mid+(count==1?0:span*(i/(count-1.)-.5)),high+rad+.06,rad,fmin(.20,.8*l->width),0,0};
  }
  return 1;
 }
 if(!l->enabled||!count)return 0;
 if(id==UPPER_N||id==UPPER_SPAN){
  int wanted=id==UPPER_N?(int)round(value):count;
  if(wanted<1||wanted>limit||wanted>28)return 0;
  double mid=rollerCenter(x);
  double span=id==UPPER_SPAN?value:count==1?.8*rowSpan(x):rollerSpan(x);
  if(wanted>1&&span<.05)return 0;
  double ranks[28];memcpy(ranks,l->opt.upperOrder,sizeof(ranks));memset(l->opt.upperOrder,0,sizeof(ranks));
  DiscSet sets[28];memcpy(sets,l->opt.upper,sizeof(sets));memset(l->opt.upper,0,sizeof(sets));
  Road src[28];memcpy(src,r,sizeof(src));memset(r,0,sizeof(src));
  for(int i=1;i<count;i++){
   double rank=ranks[i];DiscSet set=sets[i];Road temp=src[i];int j=i;
   while(j&&src[j-1].z>temp.z){ranks[j]=ranks[j-1];sets[j]=sets[j-1];src[j]=src[j-1];j--;}
   src[j]=temp;sets[j]=set;ranks[j]=rank;
  }
  for(int i=0;i<wanted;i++){
   double t=wanted==1?.5:i/(wanted-1.);
   if(wanted==count)l->opt.upperOrder[i]=ranks[i];
   l->opt.upper[i]=sets[(int)round(t*(count-1))];r[i]=src[(int)round(t*(count-1))];r[i].z=mid+span*(t-.5);
  }
  l->saved=wanted;x->upperIndex=upperIndex(x);return 1;
 }
 double delta=value-rollerCenter(x),dy=value-r[0].y;
 for(int i=0;i<count;i++){
  if(id==UPPER_Z)r[i].z+=delta;
  else if(id==UPPER_Y)r[i].y+=dy;
  else if(id==UPPER_D)r[i].r=value*.5;
  else if(id==UPPER_W)r[i].width=value;
  else return 0;
 }
 return 1;
}

static RowDesign designFor(const Shape *s,int index){
 RowDesign x={.layout=s->layout,.n=s->roads,.selected=index,.group=1,.overlap=.45};
 const Road *r=x.layout.road;
 x.interleaved=1;
 for(int i=0;i<x.n;i++)if(fabs(r[i].x-(i%2?1:-1)*s->layout.width*.25)>1e-6)x.interleaved=0;
 x.spacing=fmax(0,(r[x.n-1].z-r[0].z)/(x.n-1)-2*r[0].r);
 return x;
}

#include "row_tools.h"
static double rowValue(const RowDesign *x,int fieldID){
 Road w=x->layout.road[x->selected];
 if(fieldID>=ROW_CENTER_Z)return toolValue(x,fieldID);
 if(fieldID>=ROUTE_AUTO)return routeValue(x,fieldID);
 if(rideField(fieldID))return x->layout.ride[fieldID-RIDE_SPRING];
 const AxleOptions *a=&x->layout.opt;
 int i=x->selected,j=upperIndex(x);
 const RoadOptions *o=a->axle+i;
 const Road *u=x->layout.roller+j;
 if(fieldID>=ODD_DISCS&&fieldID<=EVEN_X){
  int k=fieldID>=EVEN_DISCS;
  switch((fieldID-ODD_DISCS)%4){
   case 0:return discCount(a->axle[k].count);
   case 1:return a->axle[k].gap;
   case 2:return x->layout.road[k].width;
   default:return x->layout.road[k].x;
  }
 }
 switch(fieldID){
  case DRIVE_D:return 2*a->driveR;case DRIVE_W:return a->driveWidth;case DRIVE_X:return a->driveX;
  case DRIVE_SYNC:return a->ratio>0;case DRIVE_RATIO:return a->ratio;
  case IDLER_D:return 2*a->idlerR;case IDLER_W:return a->idlerWidth;case IDLER_X:return a->idlerX;
  case IDLER_COUNT:return discCount(a->idlerCount);case IDLER_GAP:return a->idlerGap;
  case EXTEND_FRONT:return x->layout.idlerZ>x->layout.driveZ;
  case EXTEND_REAR:return x->layout.idlerZ<x->layout.driveZ;
  case ROAD_FOLLOW:return !a->freeRoad;case UPPER_FOLLOW:return !a->freeUpper;
  case TRACK_PITCH:return a->pitch;
  case DISC_COUNT:case ROW_DISCS:return discCount(o->count);
  case DISC_GAP:case ROW_GAP:return o->gap;case ROW_X:return w.x;
  case AXLE_SPRING:return !a->holdHeight&&o->spring?o->spring:x->layout.ride[0];
  case AXLE_DAMP:return o->damp<0?0:o->damp?o->damp:x->layout.ride[1];
  case AXLE_LOCK:return o->locked;
  case UPPER_X:return x->layout.roller[0].x;
  case UPPER_DISCS:return discCount(a->upper[0].count);case UPPER_GAP:return a->upper[0].gap;
  case RETURN_INDEX:return j+1;case RETURN_Z:return u->z;case RETURN_Y:return u->y;
  case RETURN_D:return u->r*2;case RETURN_W:return u->width;case RETURN_X:return u->x;
  case RETURN_DISCS:return discCount(a->upper[j].count);case RETURN_GAP:return a->upper[j].gap;
  case ROLL_LOSS:return (1-x->layout.rolling)*100;
  case DRIVE_LOAD_SCALE:return x->layout.loadScale;
  case TRACK_VOLUME:return x->layout.volume;
  case AXLE_Z:return x->layout.idlerZ;case AXLE_Y:return x->layout.idlerY;
  case AUTO_COM:return x->layout.autoCOM;case HUB_MASS:return x->layout.mass;case HUB_X:return -x->layout.ox;
  case HUB_Y:return -x->layout.oy;case HUB_Z:return -x->layout.oz;
  case UPPER_N:return x->layout.saved;
  case UPPER_SPAN:return rollerSpan(x);case UPPER_Z:return rollerCenter(x);
  case UPPER_Y:return x->layout.roller[0].y;case UPPER_D:return x->layout.roller[0].r*2;
  case UPPER_W:return x->layout.roller[0].width;
  case OVERLAP:return x->overlap*100;
  case WHEEL_Z:return w.z;case WHEEL_Y:case ROW_Y:return w.y;
  case DIAMETER:case ROW_DIAM:return 2*w.r;
  case WIDTH:case ROW_WIDTH:return w.width;
  case TRAVEL:case ROW_TRAVEL:return w.travel;
  case LANE:return w.x;case BELT:return x->layout.width;case SAG:return x->layout.sag;
  case ROW_COUNT:return x->n;case SPAN:return rowSpan(x);
  case GAP:return x->spacing;case GROUP:return x->group;case EXTRA:return x->extra;
  case SYNC:return x->automatic;case STAGGER:return x->interleaved;
  default:return 0;
 }
}
// Mixed columns have no single numeric value until the player edits one.
static int mixedField(const RowDesign *x,int id){
 int from=0,step=1,count=x->n;
 const Road *w=x->layout.road;
 if(id>=ODD_DISCS&&id<=EVEN_X){
  from=id>=EVEN_DISCS;step=2;
  id=(int[]){ROW_DISCS,ROW_GAP,ROW_WIDTH,ROW_X}[(id-ODD_DISCS)%4];
 }
 if(id==UPPER_W||id==UPPER_D||id==UPPER_X||id==UPPER_DISCS||id==UPPER_GAP){
  w=x->layout.roller;count=rollerCount(x);
 }
 for(int i=from+step;i<count;i+=step){
  double a,b;
  const AxleOptions *o=&x->layout.opt;
  switch(id){
   case ROW_WIDTH:case UPPER_W:a=w[from].width;b=w[i].width;break;
   case ROW_DIAM:case UPPER_D:a=w[from].r;b=w[i].r;break;
   case ROW_TRAVEL:a=w[from].travel;b=w[i].travel;break;
   case ROW_X:case UPPER_X:a=w[from].x;b=w[i].x;break;
   case ROW_Y:a=w[from].y;b=w[i].y;break;
   case ROW_DISCS:a=discCount(o->axle[from].count);b=discCount(o->axle[i].count);break;
   case ROW_GAP:a=o->axle[from].gap;b=o->axle[i].gap;break;
   case UPPER_DISCS:a=discCount(o->upper[from].count);b=discCount(o->upper[i].count);break;
   case UPPER_GAP:a=o->upper[from].gap;b=o->upper[i].gap;break;
   default:return 0;
  }
  if(fabs(a-b)>1e-8)return 1;
 }
 return 0;
}
static void alternate(RowDesign *x){
 const double width=x->layout.width;
 for(int i=0;i<x->n;i++){
  Road *w=&x->layout.road[i];
  if(x->layout.opt.axle[i].locked)continue;
  w->x=x->interleaved?(i%2?1:-1)*width*.25:0;
  if(x->interleaved){
   RoadOptions o=x->layout.opt.axle[i];int n=discCount(o.count);
   w->width=fmin(w->width,(width*.48-(n-1)*o.gap)/n);
  }
 }
}
static int arrange(RowDesign *x,int desired,double span,int limit){
 Road *r=x->layout.road;
 double centre=(r[0].z+r[x->n-1].z)*.5;
 if(!isfinite(span)||span<.05||span>30||x->group<1||limit>30)return 0;
 if(x->automatic){
  // The maximum diameter gives a conservative pitch for mixed wheel sizes.
  double d=0;for(int i=0;i<x->n;i++)d=fmax(d,r[i].r*2);
  // Every second wheel shares the same lateral lane.
  double pitch=x->interleaved?fmax(d*.5,d*(1-x->overlap)+x->spacing):d+x->spacing;
  desired=1;
  while(desired<limit&&desired*pitch+(desired/x->group)*x->extra<=span+1e-8)desired++;
 }
 if(desired<2||desired>limit)return 0;
 double step=(span-((desired-1)/x->group)*x->extra)/(desired-1);
 if(step<=0)return 0;
 Road old[32];memcpy(old,r,sizeof(old));int count=x->n;
 AxisRoute oldRoute[30];memcpy(oldRoute,x->layout.opt.route,sizeof(oldRoute));
 HeldTravel held[30];memcpy(held,x->layout.opt.held,sizeof(held));
 double oldDown[30];memcpy(oldDown,x->layout.opt.droop,sizeof(oldDown));
 RoadOptions *opts=x->layout.opt.axle,previous[30];memcpy(previous,opts,sizeof(previous));
 for(int i=0;i<count;i++)if(opts[i].locked&&desired!=count)return 0;
 int selection=(int)round((double)x->selected*(desired-1)/(count-1));
 for(int i=0;i<desired;i++){
  int j=(int)round((double)i*(count-1)/(desired-1));
  if(previous[j].locked)continue;
  x->layout.opt.route[i]=oldRoute[j];if(desired!=count)x->layout.opt.route[i].order=0;
  x->layout.opt.held[i]=held[j];
  x->layout.opt.droop[i]=oldDown[j];opts[i]=previous[j];r[i]=old[j];
  r[i].z=centre-span*.5+step*i+(i/x->group)*x->extra;
 }
 for(int i=desired;i<30;i++){x->layout.opt.held[i]=(HeldTravel){0};x->layout.opt.droop[i]=0;opts[i]=(RoadOptions){0};x->layout.opt.route[i]=(AxisRoute){0};}
 x->selected=selection;x->n=desired;syncDriveCount(x);
 if(x->interleaved)alternate(x);
 return 1;
}
// Anchor the near end and retain end clearances. Derive a drag from its
// initial geometry to avoid cumulative rounding and loss of mixed wheel sizes.
static int moveIdler(RowDesign *x,double z,double y,int limit){
 Layout *l=&x->layout;double prev=l->idlerZ-l->driveZ,span=z-l->driveZ;
 if(!isfinite(z)||!isfinite(y)||fabs(z)>15||fabs(y)>5)return 0;
 if(l->opt.mode){l->idlerZ=z;l->idlerY=y;return 1;}
 if(span*prev<=0)return 0;
 if(fabs(z-l->idlerZ)>1e-8){
  double delta=fabs(span)-fabs(prev);
  double length=rowSpan(x)+delta;
  if(!l->opt.freeRoad&&length<.05)return 0;
  if(!l->opt.freeUpper)for(int i=0;i<rollerCount(x);i++)l->roller[i].z=l->driveZ+(l->roller[i].z-l->driveZ)*span/prev;
  if(!l->opt.freeRoad){
   Road prior[32];memcpy(prior,l->road,sizeof(prior));
   for(int i=0;i<x->n;i++)l->road[i].z+=(z-l->idlerZ)*.5;
   if(!arrange(x,x->n,length,limit))return 0;
   for(int i=0;i<x->n;i++)if(l->opt.axle[i].locked)l->road[i]=prior[i];
  }
 }
 l->idlerZ=z;l->idlerY=y;
 return 1;
}
static int setDisc(double *dst,double n){
 if(n!=round(n)||n<1||n>4)return 0;
 *dst=n==1?0:n;return 1;
}
static int editAxle(RowDesign *x,int id,double v,int limit){
 Layout *l=&x->layout;AxleOptions *a=&l->opt;int i=x->selected;
 RoadOptions *o=a->axle+i;
 if(id>=ODD_DISCS&&id<=EVEN_X){
  for(int j=id>=EVEN_DISCS;j<x->n;j+=2){
   switch((id-ODD_DISCS)%4){
    case 0:if(!setDisc(&a->axle[j].count,v))return 0;break;
    case 1:a->axle[j].gap=v;break;
    case 2:l->road[j].width=v;break;
    case 3:if(!a->axle[j].locked){l->road[j].x=v;x->interleaved=0;}break;
   }
  }
  return 1;
 }
 if(id>=UPPER_X&&(!l->enabled||!rollerCount(x)))return 0;
 if(id>=RETURN_INDEX){
  int j=upperIndex(x);Road *u=l->roller+j;
  switch(id){
   case RETURN_INDEX:if(v!=round(v)||v<1||v>rollerCount(x))return 0;x->upperIndex=(int)v-1;break;
   case RETURN_Z:u->z=v;break;case RETURN_Y:u->y=v;break;case RETURN_D:u->r=v/2;break;
   case RETURN_W:u->width=v;break;case RETURN_X:u->x=v;break;
   case RETURN_DISCS:return setDisc(&a->upper[j].count,v);
   case RETURN_GAP:a->upper[j].gap=v;break;default:return 0;
  }
  return 1;
 }
 switch(id){
  case DRIVE_D:a->driveR=v*.5;break;
  case DRIVE_W:a->driveWidth=v;if(a->ratio)a->ratio=v/l->width;break;
  case DRIVE_X:a->driveX=v;break;
  case DRIVE_SYNC:a->ratio=a->ratio?0:a->driveWidth/l->width;break;
  case DRIVE_RATIO:if(v<=0||v>20)return 0;a->ratio=v;a->driveWidth=l->width*v;break;
  case IDLER_D:a->idlerR=v*.5;break;case IDLER_W:a->idlerWidth=v;break;
  case IDLER_X:a->idlerX=v;break;case IDLER_COUNT:return setDisc(&a->idlerCount,v);
  case IDLER_GAP:a->idlerGap=v;break;
  case TRACK_PITCH:if(v<.10||v>.6)return 0;a->pitch=v;break;
  case ROAD_FOLLOW:a->freeRoad=!a->freeRoad;break;
  case UPPER_FOLLOW:a->freeUpper=!a->freeUpper;break;
  case DISC_COUNT:return setDisc(&o->count,v);case DISC_GAP:o->gap=v;break;
  case AXLE_SPRING:if(a->holdHeight||v!=round(v)||!l->ride[0]||v<10||v>500)return 0;o->spring=v;break;
  case AXLE_DAMP:if(v!=round(v)||!l->ride[0]||v<0||v>500)return 0;o->damp=v?v:-1;break;
  case AXLE_CLEAR:if(!a->holdHeight)o->spring=0;o->damp=0;break;
  case AXLE_LOCK:o->locked=!o->locked;break;
  case AXLE_REMOVE:{
   if(x->n<=2||o->locked)return 0;
   int n=--x->n;
   memmove(a->route+i,a->route+i+1,(n-i)*sizeof(AxisRoute));a->route[n]=(AxisRoute){0};
   memmove(a->held+i,a->held+i+1,(n-i)*sizeof(HeldTravel));a->held[n]=(HeldTravel){0};
   memmove(a->droop+i,a->droop+i+1,(n-i)*sizeof(double));a->droop[n]=0;
   memmove(o,o+1,(n-i)*sizeof(*o));
   memmove(l->road+i,l->road+i+1,(n-i)*sizeof(Road));
   a->axle[n]=(RoadOptions){0};l->road[n]=(Road){0};
   x->selected=MIN(i,n-1);x->automatic=0;x->interleaved=0;syncDriveCount(x);break;
  }
  case AXLE_COPY:{
   if(x->n>=limit||x->n>=30)return 0;
   // Find the closest free interval, preserving other axles and their overrides.
   int slot=-1;double pos=0,best=INFINITY;
   for(int k=0;k<=x->n;k++){
    double lo=k?l->road[k-1].z+l->road[k-1].r:fmin(l->driveZ,l->idlerZ);
    double hi=k<x->n?l->road[k].z-l->road[k].r:fmax(l->driveZ,l->idlerZ);
    double z=(lo+hi)/2,dist=fabs(z-l->road[i].z);
    if(hi-lo>=2*l->road[i].r&&dist<best){best=dist;slot=k;pos=z;}
   }
   if(slot<0)return 0;
   HeldTravel h=a->held[i];memmove(a->held+slot+1,a->held+slot,(x->n-slot)*sizeof(h));a->held[slot]=h;
   double down=a->droop[i];memmove(a->droop+slot+1,a->droop+slot,(x->n-slot)*sizeof(double));a->droop[slot]=down;
   AxisRoute detail=a->route[i];detail.order=0;
   memmove(a->route+slot+1,a->route+slot,(x->n-slot)*sizeof(AxisRoute));a->route[slot]=detail;
   Road wheel=l->road[i];RoadOptions copy=*o;copy.locked=0;
   memmove(l->road+slot+1,l->road+slot,(x->n-slot)*sizeof(Road));
   memmove(a->axle+slot+1,a->axle+slot,(x->n-slot)*sizeof(*o));
   l->road[slot]=wheel;l->road[slot].z=pos;a->axle[slot]=copy;
   x->n++;x->selected=slot;x->automatic=0;x->interleaved=0;syncDriveCount(x);break;
  }
  case ALIGN_BASE:{
   double base=l->road[i].y-axisRadius(l,i);
   for(int j=0;j<x->n;j++)if(!a->axle[j].locked&&!a->route[j].role)l->road[j].y=base+axisRadius(l,j);
   break;
  }
  case ROW_DISCS:case ROW_GAP:case ROW_X:
   for(int j=0;j<x->n;j++){
    if(id==ROW_DISCS){if(!setDisc(&a->axle[j].count,v))return 0;}
    else if(id==ROW_GAP)a->axle[j].gap=v;
    else if(!a->axle[j].locked){l->road[j].x=v;x->interleaved=0;}
   }break;
  case UPPER_X:case UPPER_DISCS:case UPPER_GAP:
   for(int j=0;j<rollerCount(x);j++){
    if(id==UPPER_DISCS){if(!setDisc(&a->upper[j].count,v))return 0;}
    else if(id==UPPER_GAP)a->upper[j].gap=v;
    else l->roller[j].x=v;
   }break;
  default:return 0;
 }
 return 1;
}
static int changeRow(RowDesign *x,int id,double value,int limit){
 if(!isfinite(value)||fabs(value)>(id==HUB_MASS?100000:id==TAKE_RATE?1000:(rideField(id)||id==AXLE_DAMP||id==AXLE_SPRING)?500:100)||x->selected<0||x->selected>=x->n)return 0;
 Layout *l=&x->layout;
 // Reject transformations which cannot preserve a locked mount. Local
 // row operations instead omit the locked axes, keeping their XYZ intact.
 if((id==WHEEL_Y||id==WHEEL_Z||id==LANE)&&l->opt.axle[x->selected].locked)return 0;
 if(id==FLIP_Z||id==DRIVE_REL_Z||id==DRIVE_REL_Y||id==TRIANGLE||
    (id==EVEN&&value==1)){
  for(int j=0;j<x->n;j++)if(l->opt.axle[j].locked)return 0;
 }
 if(id>=ROW_CENTER_Z)return editTools(x,id,value);
 if(id==SPRING_RESET||id==GRIP_RESET){
  if(!l->ride[0])return 0;
  int first=id==SPRING_RESET?0:2;
  l->ride[first]=l->ride[first+1]=100;return 1;
 }
 if(id>=ROUTE_AUTO){
  if(!routeEdit(x,id,value,limit))return 0;
  syncDriveCount(x);return 1;
 }
 if(id==EXTEND_FRONT||id==EXTEND_REAR){
  if((l->idlerZ>l->driveZ)==(id==EXTEND_FRONT))return 1;
  // The direction selector changes geometry around the installed point.
  // Even a manual COM remains relative to the same physical mount.
  double saved=l->oz;
  int ok=changeRow(x,FLIP_Z,0,limit);
  l->oz=saved;return ok;
 }
 if(id>=DRIVE_D)return editAxle(x,id,value,limit);
 if(id>=ROLL_LOSS&&id<=DRIVE_RESET){
  if(!l->hub||l->rolling<0||value<0)return 0;
  if(id==DRIVE_RESET){l->rolling=.975;l->loadScale=1;syncDriveCount(x);return 1;}
  if(value>(id==ROLL_LOSS?10:5))return 0;
  double hundredths=round(value*100);
  if(id==ROLL_LOSS)l->rolling=(10000-hundredths)/10000;
  else l->loadScale=round(value*10000)/10000;
  return 1;
 }
 if(id==TRACK_VOLUME){
  if(!l->hub||l->volume<0||value!=round(value)||value<0||value>100)return 0;
  l->volume=value;return 1;
 }
 if(id==STOCK_DRIVE){
  if(!l->hub||l->stockDrive<0)return 0;
  l->stockDrive=!l->stockDrive;return 1;
 }
 if(id==HEIGHT_MODE){
  if(l->opt.holdHeight||l->heightMode<0||l->mass<=0||!l->ride[0])return 0;
  l->heightMode=!l->heightMode;
  if(!l->heightMode)l->pairWidth=0;
  return 1;
 }
 if(rideField(id)||id==RIDE_RESET){
  if(!l->ride[0])return 0;
  if(id==RIDE_RESET){for(int i=0;i<4;i++)l->ride[i]=100;return 1;}
  double min=id==RIDE_SPRING?10:0;
  if(value!=round(value)||value<min||value>(id>=RIDE_FORWARD?150:500))return 0;
  l->ride[id-RIDE_SPRING]=value;return 1;
 }
 if(id==AXLE_Z||id==AXLE_Y)return moveIdler(x,id==AXLE_Z?value:l->idlerZ,id==AXLE_Y?value:l->idlerY,limit);
 if(id==FLIP_Z){
  l->opt.loadCenter=-l->opt.loadCenter;
  if(l->opt.motion||l->opt.arms)l->opt.reverseArm=!l->opt.reverseArm;
  l->idlerZ=2*l->driveZ-l->idlerZ;
  for(int i=0;i<rollerCount(x);i++)l->roller[i].z=2*l->driveZ-l->roller[i].z;
  for(int i=0;i<x->n;i++)l->road[i].z=2*l->driveZ-l->road[i].z;
  for(int i=0;i<x->n;i++)l->opt.route[i].angle*=-1;
  for(int i=0;i<x->n/2;i++){
   int j=x->n-1-i;
   HeldTravel h=l->opt.held[i];l->opt.held[i]=l->opt.held[j];l->opt.held[j]=h;
   double down=l->opt.droop[i];l->opt.droop[i]=l->opt.droop[j];l->opt.droop[j]=down;
   AxisRoute d=l->opt.route[i];l->opt.route[i]=l->opt.route[j];l->opt.route[j]=d;
   RoadOptions a=l->opt.axle[i];l->opt.axle[i]=l->opt.axle[j];l->opt.axle[j]=a;
   Road t=l->road[i];l->road[i]=l->road[j];l->road[j]=t;
  }
  x->selected=x->n-1-x->selected;
  if(l->hub&&!l->autoCOM)l->oz=-l->oz;
  return 1;
 }
 if(id==AUTO_COM){if(l->mass<=0)return 0;l->autoCOM=!l->autoCOM;return 1;}
 if(id>=HUB_MASS){
  if(l->mass<=0)return 0;
  l->autoCOM=0;
  if(id==HUB_MASS){if(value<30||value>100000)return 0;l->mass=value;}
  else if(id==HUB_X)l->ox=-value;
  else if(id==HUB_Y)l->oy=-value;
  else if(id==HUB_Z)l->oz=-value;
  else return 0;
  return 1;
 }
 if(id>=UPPER_ENABLE)return editRollers(x,id,value);
 Road *r=x->layout.road,*w=r+x->selected;double span=rowSpan(x);
 switch(id){
  case OVERLAP:if(!x->automatic||!x->interleaved||value<0||value>75)return 0;x->overlap=value/100;break;
  case WHEEL_Z:w->z=value;sortMovedAxis(x);return 1;
  case WHEEL_Y:w->y=value;return 1;
  case DIAMETER:w->r=value*.5;return 1;
  case WIDTH:w->width=value;return 1;
  case TRAVEL:w->travel=value;return 1;
  case LANE:w->x=value;x->interleaved=0;return 1;
  case BELT:if(l->opt.ratio)l->opt.driveWidth=l->opt.ratio*value;x->layout.width=value;if(x->interleaved)alternate(x);return 1;
  case SAG:x->layout.sag=value;return 1;
  case ROW_COUNT:x->automatic=0;return arrange(x,(int)round(value),span,limit);
  case SPAN:span=value;break;
  case GAP:x->spacing=value;break;
  case GROUP:x->group=(int)round(value);break;
  case EXTRA:x->extra=value;break;
  case SYNC:x->automatic=!x->automatic;if(!x->automatic)return 1;break;
  case STAGGER:x->interleaved=!x->interleaved;alternate(x);if(!x->automatic)return 1;break;
  case EVEN:
   // Explicit uniform spacing keeps the current count, even when the old
   // layout used automatic fitting with a gap between groups.
   if(value==1){x->automatic=0;x->group=1;x->extra=0;}
   break;
  case ROW_DIAM:for(int i=0;i<x->n;i++)r[i].r=value*.5;if(!x->automatic)return 1;break;
  case ROW_WIDTH:for(int i=0;i<x->n;i++)r[i].width=value;return 1;
  case ROW_TRAVEL:for(int i=0;i<x->n;i++)r[i].travel=value;return 1;
  case ROW_Y:for(int i=0;i<x->n;i++)if(!l->opt.axle[i].locked)r[i].y=value;return 1;
  default:return 0;
 }
 return arrange(x,x->n,span,limit);
}
