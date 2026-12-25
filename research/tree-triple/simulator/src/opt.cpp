// tree triple: 転がり → 回転投げRC → FJ1F → SJ1F → TJ の最適化。焼きなまし。
#include "motion.hpp"
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <random>
#include <vector>
#include <string>
#include <cstring>
using namespace kfr;using motion::State;using motion::Phase;
struct Par{double h[6];int gap[10];int rc;double hs;int d1;double h1,h2,h3,h4;int k2,k3,hold;};
struct Row{bool zl=false,y=false,b=false,sh=false;double ang=0;bool st=true;};
static const double KN[6]={0,30,60,95,130,160};
static input::Pad pad(const Row&r){input::Pad p;p.mode=input::StickMode::Absolute;p.zl=r.zl;p.y=r.y;p.b=r.b;p.shake=r.sh;if(r.st)input::set_polar(p,1.,std::fmod(r.ang-90.+720.,360.));return p;}
struct Res{double score=1e9;int f=0,stage=0;double miss=1e9,y=0,sp=0,dir=0;int fj=0,sj=0,tj=0;};
// 途中まで実際に流した結果: 行の入力をK個固定し、Kの時点で位置・速度・向きを実測に置き換える
static std::vector<Row> PRE;static bool HASM=false;static double MS[7];
static const double TR[][3]={{3600,409,12100},{4300,570,11450},{6484,400,11806},{5358,400,10947},{3950,400,10200},{5870,500,9550},{5000,360,9550},{5700,430,7450},{3950,530,8300}};
static double trunk(const State&s){double b=0;for(auto&t:TR){double d=std::hypot(s.p.x-t[0],s.p.z-t[2]);if(d<150&&s.p.y<t[1]+950)b=std::max(b,150-d);}return b;}
static double GX=2850,GZ=8140,GR=110,GY=1098;static int KEEP=0;
static Res run(const kfrgeo::Mesh&m,const motion::Profile&pr,const Par&q,std::vector<Row>*out=nullptr,std::vector<State>*tr=nullptr){
 Res R;State s=motion::initial(pr);input::Pad pv{};int idx=0;double tb=0;auto go=[&](Row r){if(idx<(int)PRE.size())r=PRE[idx];auto p=pad(r);motion::step(s,m,p,pv,pr);pv=p;idx++;
  if(HASM&&idx==(int)PRE.size()){double a0=std::atan2(s.v.x,s.v.z),a1=std::atan2(MS[3],MS[5]);double dy=std::remainder(MS[6]-s.facing,360.)*.0087266463;s.p={MS[0],MS[1],MS[2]};s.v={MS[3],MS[4],MS[5]};s.facing=MS[6];
   double c=std::cos(dy),n=std::sin(dy);auto q=s.pose;s.pose.w=c*q.w-n*q.y;s.pose.x=c*q.x+n*q.z;s.pose.y=c*q.y+n*q.w;s.pose.z=c*q.z-n*q.x;(void)a0;(void)a1;}
  tb=std::max(tb,trunk(s));if(out)out->push_back(r);if(tr)tr->push_back(s);};
 // 297: しゃがみ1F → 298 で y
 for(int i=0;i<1;i++){Row r;r.zl=true;r.ang=q.h[0];go(r);}
 int ev[11],t=0;for(int i=0;i<10;i++){t+=q.gap[i]+1;ev[i]=t;}
 int gi=0;for(int f=0;f<q.rc;f++){Row r;r.zl=true;int k=0;while(k<4&&f>=KN[k+1])k++;double a=(f-KN[k])/(KN[k+1]-KN[k]);if(a>1)a=1;r.ang=q.h[k]+(q.h[k+1]-q.h[k])*a;if(f==0)r.y=true;while(gi<10&&ev[gi]<f)gi++;if(gi<10&&ev[gi]==f&&ev[gi]<q.rc-1)r.sh=true;go(r);}
 {Row r;r.zl=true;r.sh=true;r.ang=q.h[5];go(r);}
 {Row r;r.b=true;r.ang=q.hs;go(r);}
 if(s.phase!=Phase::SpinCap){R.score=5000+std::hypot(s.p.x-GX,s.p.z-GZ)*.01+std::max(0.,s.p.y)*0.;return R;}
 for(int i=1;i<q.d1;i++){Row r;r.y=true;r.ang=q.hs;go(r);}
 {Row r;r.y=true;r.b=true;r.ang=q.h1;go(r);}
 {int w=0;while(s.phase!=Phase::Jump&&w++<6){Row r;r.y=true;r.ang=q.h1;go(r);}}
 if(s.phase!=Phase::Jump||s.jump_stage!=1){R.score=4000+std::hypot(s.p.x-GX,s.p.z-GZ)*.01;return R;}
 R.fj=s.frame;
 for(int j=2;j<=3;j++){ // 着地Fを先読みし、k F前に押す
  double ha=j==2?q.h1:q.h2,hn=j==2?q.h2:q.h3;int k=j==2?q.k2:q.k3;State b=s;input::Pad bp=pv;int L=0;Row r;r.y=true;r.ang=ha;auto p=pad(r);
  for(;L<90&&b.phase==Phase::Jump;L++){motion::step(b,m,p,bp,pr);bp=p;}
  if(b.phase!=Phase::Run){R.score=3000-500*j+std::hypot(b.p.x-GX,b.p.z-GZ)*.01;return R;}
  int press=std::max(1,L-k);for(int i=1;i<press;i++)go(r);
  Row u=r;u.b=true;u.ang=hn;go(u);int n=1;Row v=r;v.ang=hn;v.b=(j==3);int held=1;
  while(!(s.phase==Phase::Jump&&s.jump_stage==j)&&n<8){v.b=(j==3&&held<q.hold);held++;go(v);n++;}
  if(!(s.phase==Phase::Jump&&s.jump_stage==j)){R.score=2500-500*j+std::hypot(s.p.x-GX,s.p.z-GZ)*.01;return R;}
  if(j==2)R.sj=s.frame;else{R.tj=s.frame;
   double best=1e9;int bf=0;for(int i=0;i<75;i++){Row w;w.y=true;w.b=(held<q.hold);held++;w.ang=q.h4;if(i<4)w.ang=q.h3;go(w);
    double d=std::hypot(s.p.x-GX,s.p.z-GZ),dy=std::max(0.,GY-s.p.y);double ms=std::max(0.,d-GR)+dy;if(ms<best){best=ms;bf=s.frame;R.y=s.p.y;R.sp=std::hypot(s.v.x,s.v.z);R.dir=std::atan2(s.v.x,s.v.z)*57.29578;if(R.dir<0)R.dir+=360;}
    if(ms<=0){R.stage=3;break;}if(s.phase!=Phase::Jump||s.p.y<GY-700)break;}
   R.miss=best;R.f=bf;double dd=std::abs(std::remainder(R.dir-250.,360.));
   R.score=best>0?600+best*.5+bf*.05:bf-297+q.hold*.02+std::max(0.,dd-30.)*.3-R.sp*.05;}
 }
 if(tb>0)R.score+=60+tb*2;return R;}
static bool loadpre(const char*f){FILE*h=fopen(f,"r");if(!h)return false;int n,hm;if(fscanf(h,"%d %d",&n,&hm)!=2)return false;for(int i=0;i<n;i++){int z,y,b,k;double a;if(fscanf(h,"%d %d %d %d %lf",&z,&y,&b,&k,&a)!=5)return false;Row r;r.zl=z;r.y=y;r.b=b;r.sh=k;r.ang=a+90;PRE.push_back(r);}if(hm){for(double&d:MS)if(fscanf(h,"%lf",&d)!=1)return false;HASM=true;}fclose(h);return true;}
static void dump(const kfrgeo::Mesh&m,const motion::Profile&pr,char**a){Par q;int k=0;for(double&h:q.h)h=atof(a[k++]);for(int&i:q.gap)i=atoi(a[k++]);q.rc=atoi(a[k++]);q.hs=atof(a[k++]);q.d1=atoi(a[k++]);q.h1=atof(a[k++]);q.h2=atof(a[k++]);q.h3=atof(a[k++]);q.h4=atof(a[k++]);q.k2=atoi(a[k++]);q.k3=atoi(a[k++]);q.hold=atoi(a[k++]);
 std::vector<Row> o;std::vector<State> t;Res r=run(m,pr,q,&o,&t);fprintf(stderr,"score %.3f F%d fj%d sj%d tj%d hold%d\n",r.score,r.f-297,r.fj-297,r.sj-297,r.tj-297,q.hold);
 for(size_t i=0;i<o.size();i++){auto&w=o[i];auto&z=t[i];printf("%d,%d,%d,%d,%d,%.7f,%.3f,%.3f,%.3f,%s,%d\n",z.frame,w.zl,w.y,w.b,w.sh,std::fmod(w.ang-90+720,360.),z.p.x,z.p.y,z.p.z,motion::state_name(z),z.jump_stage);}}
int main(int c,char**v){auto m=kfrgeo::Mesh::load(v[1]);if(getenv("PRE")&&!loadpre(getenv("PRE"))){fprintf(stderr,"PREが読めない\n");return 3;}if(std::string(v[2])=="dump"){motion::Profile pr;pr.position={6100,400,13500};pr.facing=pr.normal_up_world_deg=199.17098999;dump(m,pr,v+3);return 0;}motion::Profile pr;pr.position={6100,400,13500};pr.facing=pr.normal_up_world_deg=199.17098999;unsigned seed=atoi(v[2]);double sec=atof(v[3]);
 std::mt19937 g(seed);std::normal_distribution<double> N;std::uniform_real_distribution<double> U;auto ir=[&](int a,int b){return a+int(U(g)*(b-a+1));};
 int base[10]={15,16,17,19,19,19,7,12,16,13};clock_t t0=clock();Par gb;double gs=1e9;long ev=0;
 auto fresh=[&]{Par p;double a=205+N(g)*4;for(int i=0;i<6;i++)p.h[i]=a+i*2+N(g)*6;for(int i=0;i<10;i++)p.gap[i]=std::max(14,base[i]+ir(-1,2));p.rc=ir(110,185);p.hs=p.h[5]+N(g)*15;p.d1=ir(8,15);p.h1=215+N(g)*10;p.h2=225+N(g)*12;p.h3=240+N(g)*10;p.h4=245+N(g)*12;p.k2=ir(0,3);p.k3=ir(0,3);p.hold=ir(4,31);return p;};
 std::vector<Par> init;if(getenv("INIT")){FILE*h=fopen(getenv("INIT"),"r");char L[4096];while(h&&fgets(L,sizeof L,h)){char*b=strchr(L,'|');if(!b)continue;Par q;std::vector<double> z;char*e=b+1;for(;;){char*n;double d=strtod(e,&n);if(n==e)break;z.push_back(d);e=n;}if(z.size()<26)continue;int k=0;for(double&w:q.h)w=z[k++];for(int&w:q.gap)w=z[k++];q.rc=z[k++];q.hs=z[k++];q.d1=z[k++];q.h1=z[k++];q.h2=z[k++];q.h3=z[k++];q.h4=z[k++];q.k2=z[k++];q.k3=z[k++];q.hold=z[k++];init.push_back(q);}if(h)fclose(h);}
 while((clock()-t0)/double(CLOCKS_PER_SEC)<sec){Par x=init.empty()?fresh():init[ir(0,init.size()-1)];double sx=run(m,pr,x).score;if(init.empty())for(int i=0;i<60;i++){Par y=fresh();double s=run(m,pr,y).score;ev++;if(s<sx){sx=s;x=y;}}
  Par b=x;double sb=sx;const int IT=2500;for(int it=0;it<IT;it++){double T=(init.empty()?6.:2.)*std::pow(.02,it/double(IT)),w=(init.empty()?1.:.4)*std::pow(.05,it/double(IT));Par y=x;int n=ir(1,3);while(n--)switch(ir(0,11)){
    case 0:case 1:y.h[ir(0,5)]+=N(g)*12*w;break;case 2:{double d=N(g)*6*w;for(int i=ir(0,5);i<6;i++)y.h[i]+=d;}break;case 3:y.gap[ir(0,9)]=ir(14,23);break;case 4:y.rc+=ir(-4,4);if(y.rc<60)y.rc=60;break;case 5:y.hs+=N(g)*15*w;break;case 6:y.d1=std::clamp(y.d1+ir(-2,2),8,18);break;case 7:y.h1+=N(g)*15*w;break;case 8:y.h2+=N(g)*15*w;break;case 9:y.h3+=N(g)*15*w;y.h4+=N(g)*15*w;break;case 10:y.k2=ir(0,4);y.k3=ir(0,4);break;case 11:y.hold=std::clamp(y.hold+ir(-3,3),1,40);break;}
   double s=run(m,pr,y).score;ev++;if(s<sx||U(g)<std::exp((sx-s)/T)){x=y;sx=s;if(s<sb){sb=s;b=y;}}}
  if(sb<gs){gs=sb;gb=b;}
  Res r=run(m,pr,b);printf("%.3f %d %d %d %d %d hold%d y%.0f sp%.1f dir%.0f |",sb,r.f-297,r.fj-297,r.sj-297,r.tj-297,r.stage,b.hold,r.y,r.sp,r.dir);for(double h:b.h)printf(" %.7f",h);for(int i:b.gap)printf(" %d",i);printf(" %d %.7f %d %.7f %.7f %.7f %.7f %d %d %d\n",b.rc,b.hs,b.d1,b.h1,b.h2,b.h3,b.h4,b.k2,b.k3,b.hold);fflush(stdout);}
 fprintf(stderr,"evals %ld\n",ev);}
