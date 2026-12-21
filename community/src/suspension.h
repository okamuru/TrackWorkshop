static double axisRadius(const Layout *l,int i){
 const AxisRoute *a=l->opt.route+i;double radius=0;
 for(int d=0;d<fmax(1,fmin(4,l->opt.axle[i].count));d++)
  radius=fmax(radius,a->disc[d].diameter?a->disc[d].diameter*.5:l->road[i].r);
 return radius;
}
static double armRadius(const Layout *l,int i){
 const AxleOptions *o=&l->opt;
 double reach=o->hasPort?(o->actuator?o->actuator:.15):0;
 double dy=fabs(sin(o->route[i].angle*M_PI/180));
 return fmax(o->armLength?o->armLength:.55,(l->road[i].travel+reach+.001)/(1-dy));
}
static void armPivot(const Layout *l,int i,double *z,double *y){
 const AxleOptions *o=&l->opt;const Road *w=&l->road[i];
 double dir=o->reverseArm?-1:1,r=o->armLength?o->armLength:.55;
 double t=o->route[i].angle*M_PI/180;
 if(o->motion==1){r=armRadius(l,i);*z=w->z-dir*r*cos(t);*y=w->y+dir*r*sin(t);}
 else if(o->motion==2){*z=w->z;*y=w->y+r*.65;}
 else {*z=w->z-dir*r*.8;*y=w->y+r*.6;}
}
static double travelZ(const Layout *l,int i,double offset){
 double t=l->opt.route[i].angle*M_PI/180;
 if(l->opt.motion!=1)return offset*tan(t);
 double r=armRadius(l,i),side=l->opt.reverseArm?-1:1;
 double dy=offset-side*r*sin(t);
 return side*(sqrt(fmax(0,r*r-dy*dy))-r*cos(t));
}
// Coordinates in metres. Preserve the editor wheel table at its target Y.
// The unloaded wheel centre is target Y minus the static spring deflection.
enum {HEIGHT_GAP=1,HEIGHT_PITCH=2,HEIGHT_ROLL=4,HEIGHT_TRAVEL=8};
typedef struct {double down[32],kg[32];int warnings;} Suspension;
static Suspension suspension(const Layout *l,int n){
 Suspension s={0};
 if(l->heightMode!=1||n<2||n>30||l->mass<=0||l->ride[0]<=0)return s;
 const Road *w=l->road;
 double ground=INFINITY;
 int sprung=0;for(int i=0;i<n;i++)if(!l->opt.route[i].role){ground=fmin(ground,w[i].y-axisRadius(l,i));sprung++;}
 // Allow small construction tolerances in spring-height mode.
 int active[32]={0},count=0;
 double first=INFINITY,last=-INFINITY;
 for(int i=0;i<n;i++){
  if(l->opt.route[i].role)continue;
  if(w[i].y-axisRadius(l,i)>ground+(l->opt.springHeight&&!l->opt.holdHeight?.010001:1e-6)){s.warnings|=HEIGHT_GAP;continue;}
  active[i]=1;count++;first=fmin(first,w[i].z);last=fmax(last,w[i].z);
 }
 if(!count)return s;
 double centre=-l->oz+l->opt.loadCenter;
 double target=fmax(first,fmin(last,centre));
 if(fabs(target-centre)>1e-6||count<2)s.warnings|=HEIGHT_PITCH;
 // Minimise squared deviations from equal loads with sum=1 and sum(z*load)=COMz.
 // Negative reactions lift off. Re-solve on the remaining interval.
 double f[32]={0};
 for(int pass=0;pass<n;pass++){
  double mean=0,var=0;
  for(int i=0;i<n;i++)if(active[i])mean+=w[i].z/count;
  for(int i=0;i<n;i++)if(active[i])var+=pow(w[i].z-mean,2);
  double slope=var>1e-14?(target-mean)/var:0;
  int drop=-1;
  for(int i=0;i<n;i++)if(active[i]){
   f[i]=1./count+slope*(w[i].z-mean);
   if(f[i]<-1e-10&&(drop<0||f[i]<f[drop]))drop=i;
  }
  if(drop<0)break;
  f[drop]=0;active[drop]=0;count--;
 }
 // Mirror the weighted contact lane, including interleaved wheels.
 // pairWidth is the distance between the two mount voxels, not tyre centres.
 double lane=.125-.5*l->width,share=1;
 for(int i=0;i<n;i++)lane+=f[i]*w[i].x;
 if(l->pairWidth>0){
  double span=l->pairWidth-2*lane;
  double inward=l->side?l->ox:-l->ox;
  double ratio=span>1e-6?(inward-lane)/span:.5;
  if(span<=1e-6||ratio<0||ratio>1)s.warnings|=HEIGHT_ROLL;
  share=2*(1-fmax(0,fmin(1,ratio)));
 }
 double mass=l->mass*(l->opt.trackShare?l->opt.trackShare*.01:1);
 double k=mass*9.81/(sprung*.15)*(l->ride[0]/100);
 for(int i=0;i<n;i++){
  if(l->opt.route[i].role)continue;
  s.kg[i]=mass*share*fmax(0,f[i]);
  // Invert k*x + 4*k*max(0,x-.26). Keep the 20 mm hard-stop guard clear.
  double spring=l->opt.axle[i].spring;
  double d=s.kg[i]*9.81/(spring?k*spring/l->ride[0]:k);
  if(l->opt.springHeight)d=15./(spring?spring:l->ride[0]);
  if(d>.26)d=.26+(d-.26)/5;
  // The neutral point is a geometric constraint. Its reaction is baked
  // independently and the shared spring only controls the incremental force.
  if(l->opt.holdHeight)d=l->opt.held[i].side[l->side!=0];
  if(l->opt.droop[i])d=l->opt.droop[i]-1;
  s.down[i]=fmin(d,fmax(0,w[i].travel-.02));
  if(d>s.down[i]+1e-7)s.warnings|=HEIGHT_TRAVEL;
 }
 return s;
}
