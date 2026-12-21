// Row coordinates are the centre of the bounding box of movable axle centres.
// Never re-space, sort, or move the end wheels to make a translation fit.
static int movableRoad(const Layout *l,int i){
 return !l->opt.route[i].role&&!l->opt.axle[i].locked;
}
static double roadCentre(const RowDesign *x,int vertical){
 double lo=INFINITY,hi=-INFINITY;
 for(int i=0;i<x->n;i++)if(movableRoad(&x->layout,i)){
  Road w=x->layout.road[i];double v=vertical?w.y:w.z;
  lo=fmin(lo,v);hi=fmax(hi,v);
 }
 return lo>hi?0:(hi+lo)*.5;
}
static int translateRoads(RowDesign *x,double dz,double dy){
 int moved=0;
 for(int i=0;i<x->n;i++)if(movableRoad(&x->layout,i)){
  x->layout.road[i].z+=dz;x->layout.road[i].y+=dy;moved++;
 }
 return moved!=0;
}
static double toolValue(const RowDesign *x,int id){
 const Layout *l=&x->layout;const AxleOptions *a=&l->opt;int i=x->selected;
 switch(id){
 case ROW_CENTER_Z:case ROW_CENTER_Y:return roadCentre(x,id==ROW_CENTER_Y);
 case SMALL_GRIP:return l->hub&&l->stockDrive>=0?l->stockDrive==2:-1;
 case HOLD_HEIGHT:return l->heightMode==1&&l->hub?a->holdHeight:-1;
 case SPRING_HEIGHT:return a->springHeight;
 case DROOP:return suspension(l,x->n).down[i];
 case BUMP:return l->road[i].travel-suspension(l,x->n).down[i];
 case TRAVEL_AUTO:return a->droop[i]!=0;
 case TRACK_SHARE:return a->trackShare?a->trackShare:100;
 case LOAD_CENTER:return a->loadCenter;
 case ANTI_PITCH:return a->antiPitch;
 default:return 0;
 }
}
static int editTools(RowDesign *x,int id,double v){
 Layout *l=&x->layout;AxleOptions *a=&l->opt;int i=x->selected;
 switch(id){
 case ROW_CENTER_Z:return translateRoads(x,v-roadCentre(x,0),0);
 case ROW_CENTER_Y:return translateRoads(x,0,v-roadCentre(x,1));
 case ROW_SHIFT_Z:return translateRoads(x,v,0);
 case ROW_SHIFT_Y:return translateRoads(x,0,v);
 case SMALL_GRIP:
  if(!l->hub||l->stockDrive<0)return 0;
  l->stockDrive=l->stockDrive==2?1:2;return 1;
 case HOLD_HEIGHT:{
  if(l->heightMode!=1||!l->hub||!l->ride[0]||l->mass<=0)return 0;
  memset(a->held,0,sizeof(a->held));
  if(a->holdHeight){a->holdHeight=0;return 1;}
  Suspension neutral=suspension(l,x->n);
  for(int j=0;j<x->n;j++)
   a->held[j].side[0]=a->held[j].side[1]=neutral.down[j];
  a->holdHeight=1;return 1;
 }
 case SPRING_HEIGHT:if(a->holdHeight)return 0;a->springHeight=!a->springHeight;return 1;
 case DROOP:case BUMP:{
  if(l->heightMode!=1||a->route[i].role)return 0;
  double down=id==DROOP?v:toolValue(x,DROOP);
  double up=id==BUMP?v:fmax(.02,toolValue(x,BUMP));
  if(down<0||up<.02-1e-9||down+up>1.50000001)return 0;
  a->droop[i]=1+down;l->road[i].travel=fmin(1.5,down+up);return 1;
 }
 case TRAVEL_AUTO:a->droop[i]=0;return 1;
 case TRACK_SHARE:if(v<1||v>100||v!=round(v))return 0;a->trackShare=v==100?0:v;return 1;
 case LOAD_CENTER:if(fabs(v)>5)return 0;a->loadCenter=v;return 1;
 case ANTI_PITCH:if(v<0||v>100||v!=round(v))return 0;a->antiPitch=v;return 1;
 default:return 0;
 }
}
