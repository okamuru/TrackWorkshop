// The installed pipe remains the local origin. Moving the drive relative to
// the row translates every other axis; vehicle measurements do not move.
static int roleCount(const RowDesign *x,int role){
 int n=0;for(int j=0;j<x->n;j++)n+=x->layout.opt.route[j].role==role;return n;
}
static int discIndex(const RowDesign *x){
 int count=(int)x->layout.opt.axle[x->selected].count;
 return x->discIndex>=0&&x->discIndex<count&&x->discIndex<4?x->discIndex:0;
}
static double axisWidth(const Layout *l,int i,int d){
 double w=l->opt.route[i].disc[d].width;return w?w:l->road[i].width;
}
static double packWidth(const Layout *l,int i){
 int count=(int)fmax(1,l->opt.axle[i].count);double width=(count-1)*l->opt.axle[i].gap;
 for(int k=0;k<count;k++)width+=axisWidth(l,i,k);
 return width;
}
static int endRoad(const RowDesign *x,int back){
 for(int j=0;j<x->n;j++){
  int i=back?x->n-1-j:j;
  if(x->layout.opt.route[i].role==0)return i;
 }
 return back?x->n-1:0;
}
static double routeValue(const RowDesign *x,int id){
 const Layout *l=&x->layout;const AxleOptions *a=&l->opt;
 int i=x->selected,d=discIndex(x);const AxisRoute *p=a->route+i;
 switch(id){
 case DRIVE_REL_Z:return l->driveZ-(l->road[endRoad(x,0)].z+l->road[endRoad(x,1)].z)*.5;
 case DRIVE_REL_Y:return l->driveY-l->road[endRoad(x,0)].y;
 case ARM_LENGTH:return a->armLength?a->armLength:.55;
 case BOGIE_LIMIT:return a->bogieLimit?a->bogieLimit:22;
 case TAKE_UP:return a->takeUp?a->takeUp:.08;
 case TAKE_RATE:return a->rate?a->rate:100;
 case ACTUATOR:return a->actuator?a->actuator:.15;
 case AXIS_ANGLE:return p->angle;case LINK_GROUP:return p->group;
 case PATH_NUMBER:return p->order;case DRIVE_NUMBER:return a->driveOrder;
 case IDLER_NUMBER:return a->idlerOrder;
 case UPPER_NUMBER:return a->upperOrder[x->upperIndex>=0&&x->upperIndex<l->saved?x->upperIndex:0];
 case PICK_DISC:return d+1;
 case DISC_DIA:return p->disc[d].diameter?p->disc[d].diameter:2*l->road[i].r;
 case DISC_WIDTH:return axisWidth(l,i,d);
 case PLATE_DEPTH:return a->thickness?a->thickness:.068;
 case TIGHTNESS:return a->tension;case MOTION_SAG:return a->dynamic;
 case PLATE_STYLE:return a->linkStyle;case RIM_STYLE:return a->wheelStyle;
 default:return 0;
 }
}
static int insertGuide(RowDesign *x,int limit,int front){
 Layout *l=&x->layout;AxleOptions *a=&l->opt;
 if(x->n>=limit||x->n>=30)return 0;
 int i=front?x->n:0;
 Road edge=l->road[front?x->n-1:0];
 double sign=front?1:-1;
 if(!front){
  memmove(l->road+1,l->road,x->n*sizeof(Road));
  memmove(a->held+1,a->held,x->n*sizeof(HeldTravel));
  memmove(a->droop+1,a->droop,x->n*sizeof(double));
  memmove(a->axle+1,a->axle,x->n*sizeof(RoadOptions));
  memmove(a->route+1,a->route,x->n*sizeof(AxisRoute));
 }
 double z=edge.z+sign*(edge.r+a->idlerR+.08);
 if((l->idlerZ-z)*sign>-.01)z=l->idlerZ+sign*(2*a->idlerR+.1);
 if((l->driveZ-z)*sign>-.01)z=l->driveZ+sign*(a->driveR+a->idlerR+.1);
 l->road[i]=(Road){z,edge.y+fmax(0,a->idlerR-edge.r)+.05,a->idlerR,a->idlerWidth,0,a->idlerX};
 a->held[i]=(HeldTravel){0};a->droop[i]=0;a->route[i]=(AxisRoute){.role=1};a->axle[i]=(RoadOptions){0};
 x->n++;x->selected=i;x->automatic=x->interleaved=0;
 return 1;
}
static int routeEdit(RowDesign *x,int id,double v,int limit){
 Layout *l=&x->layout;AxleOptions *a=&l->opt;int i=x->selected;
 AxisRoute *p=a->route+i;DiscSize *disc=&p->disc[discIndex(x)];
 switch(id){
 case MOTION_LINEAR:case MOTION_ARC:case MOTION_BOGIE:
  a->motion=id-MOTION_LINEAR;return 1;
 case SHOW_ARMS:a->arms=!a->arms;return 1;
 case REVERSE_ARM:a->reverseArm=!a->reverseArm;return 1;
 case HOLD_LENGTH:a->holdLength=!a->holdLength;return 1;
 case ARM_LENGTH:if(v<.1||v>3)return 0;a->armLength=v;return 1;
 case BOGIE_LIMIT:if(v<1||v>60||v!=round(v))return 0;a->bogieLimit=v;return 1;
 case TAKE_UP:if(v<.001||v>.25)return 0;a->takeUp=v;return 1;
 case TAKE_RATE:if(v<1||v>1000)return 0;a->rate=v;return 1;
 case ACTUATOR:if(!a->hasPort||v<.01||v>.5)return 0;a->actuator=v;return 1;
 case ROUTE_LEGACY:
  if(roleCount(x,0)!=x->n)return 0;
  a->mode=0;return 1;
 case ROUTE_AUTO:case ROUTE_MANUAL:
  a->mode=id==ROUTE_AUTO?1:2;x->automatic=0;return 1;
 case DRIVE_REL_Z:case DRIVE_REL_Y:{
  double delta=routeValue(x,id)-v;
  if(id==DRIVE_REL_Z)l->idlerZ+=delta;else l->idlerY+=delta;
  for(int j=0;j<x->n+(int)l->saved;j++){
   Road *r=j<x->n?l->road+j:l->roller+j-x->n;
   if(id==DRIVE_REL_Z)r->z+=delta;else r->y+=delta;
  }
  return 1;
 }
 case TRIANGLE:{
  if(x->n>=30||roleCount(x,0)!=x->n)return 0;
  l->enabled=0;
  double mid=(l->road[0].z+l->road[x->n-1].z)*.5;
  double high=-INFINITY;
  for(int j=0;j<x->n;j++)high=fmax(high,l->road[j].y+axisRadius(l,j));
  double dy=l->driveY-a->driveR-.18-high;
  for(int j=0;j<x->n;j++){l->road[j].z+=l->driveZ-mid;l->road[j].y+=dy;}
  l->idlerZ=l->road[x->n-1].z+axisRadius(l,x->n-1)+a->idlerR+.08;
  l->idlerY=l->road[x->n-1].y+fmax(0,a->idlerR-axisRadius(l,x->n-1))+.05;
  a->mode=1;
  if(!insertGuide(x,30,0))return 0;
  break;
 }
 case ADD_GUIDE:if(!insertGuide(x,limit,l->idlerZ<l->driveZ))return 0;break;
 case AS_ROAD:case AS_GUIDE:case AS_TOP:
  if(id==AS_ROAD&&p->role&&!l->road[i].travel)l->road[i].travel=.38;
  p->role=id-AS_ROAD;break;
 case AXIS_ANGLE:if(fabs(v)>60)return 0;p->angle=v;return 1;
 case LINK_GROUP:if(v<0||v>8||v!=round(v))return 0;p->group=v;return 1;
 case PATH_NUMBER:case DRIVE_NUMBER:case IDLER_NUMBER:case UPPER_NUMBER:
  if(v!=round(v)||v<0||v>99)return 0;
  if(id==PATH_NUMBER)p->order=v;
  if(id==DRIVE_NUMBER)a->driveOrder=v;
  if(id==IDLER_NUMBER)a->idlerOrder=v;
  if(id==UPPER_NUMBER){
   if(!l->enabled||!l->saved)return 0;
   a->upperOrder[x->upperIndex>=0&&x->upperIndex<l->saved?x->upperIndex:0]=v;
  }
  return 1;
 case RESET_ORDER:
  a->driveOrder=a->idlerOrder=0;memset(a->upperOrder,0,sizeof(a->upperOrder));
  for(int j=0;j<x->n;j++)a->route[j].order=0;
  a->mode=1;return 1;
 case PICK_DISC:if(v<1||v>fmax(1,a->axle[i].count)||v!=round(v))return 0;x->discIndex=(int)v-1;return 1;
 case DISC_DIA:if(v<.16||v>4)return 0;disc->diameter=v;return 1;
 case DISC_WIDTH:if(v<.05||v>2)return 0;disc->width=v;return 1;
 case DISC_RESET:*disc=(DiscSize){0};return 1;
 case PLATE_DEPTH:if(v<.02||v>.16)return 0;a->thickness=fabs(v-.068)<1e-9?0:v;return 1;
 case TIGHTNESS:case MOTION_SAG:if(v<0||v>100)return 0;
  if(id==TIGHTNESS)a->tension=v;else a->dynamic=v;return 1;
 case PLATE_STYLE:a->linkStyle=((int)a->linkStyle+1)%3;return 1;
 case RIM_STYLE:a->wheelStyle=((int)a->wheelStyle+1)%3;return 1;
 default:return 0;
 }
 if(!a->mode)a->mode=1;
 x->automatic=0;return 1;
}
static int routeReady(const RowDesign *x){
 const AxleOptions *a=&x->layout.opt;
 if(!a->driveOrder)return 0;
 int used[100]={0},count=0;
 for(int i=-2;i<x->n+(x->layout.enabled?(int)x->layout.saved:0);i++){
  int k=(int)(i==-2?a->driveOrder:i==-1?a->idlerOrder:i<x->n?a->route[i].order:a->upperOrder[i-x->n]);
  if(k){if(k<1||k>99||used[k])return 0;used[k]=1;count++;}
 }
 return count>=2;
}
// In free placement a guide can cross the column of a different-height
// wheel. Move every associated control with the selected axis.
static void sortMovedAxis(RowDesign *x){
 Layout *l=&x->layout;if(!l->opt.mode)return;
 int k=x->selected;
 for(;;){
  int j=k;
  if(k>0&&l->road[k].z<l->road[k-1].z)j--;
  else if(k+1<x->n&&l->road[k].z>l->road[k+1].z)j++;
  if(k==j)break;
  Road r=l->road[k];l->road[k]=l->road[j];l->road[j]=r;
  HeldTravel h=l->opt.held[k];l->opt.held[k]=l->opt.held[j];l->opt.held[j]=h;
  double down=l->opt.droop[k];l->opt.droop[k]=l->opt.droop[j];l->opt.droop[j]=down;
  RoadOptions o=l->opt.axle[k];l->opt.axle[k]=l->opt.axle[j];l->opt.axle[j]=o;
  AxisRoute a=l->opt.route[k];l->opt.route[k]=l->opt.route[j];l->opt.route[j]=a;
  k=j;
 }
 x->selected=k;
}
