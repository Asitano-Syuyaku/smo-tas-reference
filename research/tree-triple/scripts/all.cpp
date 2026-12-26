// post: スイッチを踏む位置 → ジャンプ → ST → Dive → 足場(3900) → 反転 → Vault → TT → Dive → Cap Bounce → 溝の奥の壁(z=3995)。壁キックの残りは式で足す
// post kcl 乱数 秒 [前回の結果]  /  post kcl dump "行"
#include "search_lib.inc"
#include <map>
struct A{double x=-4379,z=3838,h0=184,a1=177,a2=168,a3=183,d=51,a4=75,a5=27,a6=45,a7=45;int n1=20,n2=26,m=6;};
struct B{double c=1e6;int land=0,vault=0,cb=0,wall=0,N=0,t=0;double H=0,x=0,cby=0,vd=0,cd=0;bool coin=false;int w=0;};
static input::Pad pd(double ang,bool st=true,bool y=false,bool zl=false,bool b=false){input::Pad w{};w.mode=input::StickMode::Absolute;w.y=y;w.zl=zl;w.b=b;if(st)input::set_polar(w,1.,std::fmod(ang-90.+720.,360.));return w;}
static State mk(double x,double y,double z,double f,int F){State s=motion::initial(pr);s.p={x,y,z};s.facing=f;s.pose=kfrjump::yawPose(f);s.frame=F+297;s.contacts={};s.cappy.active=false;s.cappy.catch_timer=0;return s;}
static void jump(State&s,double vy,double cap,double h,bool g1){const double a=s.facing*.0174532925;s.phase=Phase::Jump;s.phase_age=1;s.air_steps=1;s.jump_stage=1;s.extend=false;s.cap_bounce_jump=g1;s.cap_return_jump=false;s.countable=false;s.chain=0;s.axis={std::sin(a),0,std::cos(a)};s.cap=cap;s.v={std::sin(a)*h,vy,std::cos(a)*h};s.omega=0;s.has_prev_stick=false;s.last_turn_sign=0;s.turn_history={};s.contacts={};s.jump_buffer=0;}
static std::map<int,double> LT[2];
static double LC(int w,double y){auto&m=LT[w];auto it=m.upper_bound((int)std::floor(y));if(it==m.begin())return 1e9;--it;double c=it->second;if(it!=m.begin()&&y-it->first<4){auto n=std::next(it);if(n!=m.end())c+=(n->second-c)*std::min(1.,(y-it->first)/4.);}return c-std::max(0.,y-it->first-4)*.04;}
static void rdL(const char*f,int w){std::ifstream q(f);std::string l;double b=1e9;while(getline(q,l)){std::istringstream s(l);int y;double c;if(s>>y>>c){b=std::min(b,c);LT[w][y]=b;}}}
static double HT(double t){return 22.05*t-.95*t*(t-1)/2;} // 壁キックの t F 後の上昇
static B sim(const kfrgeo::Mesh&m,const A&p,std::vector<Rec>*rec=nullptr){
 B r;State s=mk(p.x,3187.5,p.z,p.h0,743);input::Pad pv=pd(0,false);
 auto st=[&](input::Pad w){motion::step(s,m,w,pv,pr);pv=w;if(rec)rec->push_back({s.frame-297,w.b,w.y,w.zl,false,0,s,0.});};
 auto F=[&]{return s.frame-297;};
 jump(s,40.,14.,0.,false);                                  // Spin Poundからのジャンプ 初速40・重力1.5
 for(int i=0;i<p.n1;i++)st(pd(p.a1));
 st(pd(p.a2,true,true));if(s.phase!=Phase::SpinCap)return r;   // ST
 const double lx=s.p.x,lz=s.p.z;double cx=0,cy=0,cz=3343.3;(void)lx;(void)lz;
 for(int i=0;i<9;i++){st(pd(i<2?p.a2:p.a3,true));if(i==7){const double an=(p.a2+1.4)*.0174532925;cx=s.p.x+(s.p.z-cz)*-std::tan(an);cy=s.p.y+93.1;}}  // 帽子は足場の壁(z 3343.3)で止まる
 st(pd(p.a3,true,false,true));if(s.phase!=Phase::HipDrop){r.c=9e5;return r;}
 st(pd(p.a3,true,true));if(s.phase!=Phase::HeadSlid)return r;
 s.cappy.active=false;int L=0;for(int i=0;i<40;i++){st(pd(s.facing));s.cappy.active=false;if(s.p.y>=3899.5&&s.contacts.floor&&s.v.y<=0){L=F();break;}if(s.phase!=Phase::HeadSlid)break;}
 if(!L){r.c=5000+std::abs(s.p.z-3300)+std::max(0.,3900-s.p.y);return r;}
 if(getenv("LAND")){r.land=L;const double k=s.facing*.0174532925;double X=s.p.x+20*std::sin(k),Z=s.p.z+20*std::cos(k);r.vault=0;r.H=s.p.z;r.x=s.p.x;r.cby=cy;double bd=1e9;if(Z>=3150){for(int a=20;a<=80;a+=2){double d=a*.0174532925,xx=X+20.5*std::sin(d),zz=Z+20.5*std::cos(d);bd=std::min(bd,std::sqrt((xx-cx)*(xx-cx)+(zz-cz)*(zz-cz)+(3940-cy)*(3940-cy)));}}r.vd=bd;r.c=L+std::max(0.,bd-138.)*.05;return r;}
 r.land=L;const double k=s.facing*.0174532925;double x=s.p.x+20*std::sin(k),z=s.p.z+20*std::cos(k);if(z>3322||z<3150){r.c=4900+std::abs(z-3300);return r;}
 const double dd=p.d*.0174532925;x+=20.5*std::sin(dd);z+=20.5*std::cos(dd); // 反転(0.5)とRollの1F目(20)
 const double vd=std::sqrt((x-cx)*(x-cx)+(z-cz)*(z-cz)+(3940-cy)*(3940-cy));r.vd=vd;if(vd>139.5){r.c=4000+vd;return r;} // Vaultできる距離(実測 138.4で成功、144.7で失敗)
 {const int f=L+4;s=mk(x,3900,z,p.d,f);jump(s,32.,20.,20.,true);pv=pd(p.d);}r.vault=L+5;
 for(int i=0;i<p.n2;i++){st(pd(p.d));if(i==13)r.cd=std::sqrt((s.p.x-cx)*(s.p.x-cx)+(s.p.y-cy)*(s.p.y-cy)+(s.p.z-cz)*(s.p.z-cz));} // 帽子はVaultの15F後に戻り始める。そのときの距離
 if(s.phase!=Phase::Jump||s.contacts.wall){r.c=3500;return r;}
 const double tx0=s.p.x,tz0=s.p.z;st(pd(p.a4,true,true));if(s.phase!=Phase::SpinCap)return r;const double ts_x=s.p.x,ts_y=s.p.y,ts_z=s.p.z;   // TT(状態の開始F)
 st(pd(p.a4));const double far=std::fmod(p.a4-140+360,360);for(int i=0;i<2;i++){st(pd(s.facing>p.a5+12?far:p.a5));}   // 急旋回
 const double tx=s.p.x,ty=s.p.y,tz=s.p.z;const double cd=std::atan2(-3600-tx0,3900-tz0)*57.29577951,df=std::abs(std::remainder(p.a4-cd,360.));const bool coin=df<=15;
 if(!coin&&df<21){r.c=3450+std::min(df-15,21-df);return r;} // 境目は不安定(実測 c72: 18.6度で帽子が出ない)
 double capx=-3760,capy=ts_y+86.2,capz;if(coin){const double q=(cd-.4)*.0174532925;const double cl=std::abs((-3700-tx0)*std::cos(q)-(3750-tz0)*std::sin(q));if(cl<58){r.c=3440+58-cl;return r;}capx=-3544.3;capz=tz0+(capx-tx0)/std::tan(q);if(capz>3990){r.c=3430+capz-3990;return r;}}
 else {capz=ts_z+(capx-ts_x)/std::tan(p.a4*.0174532925)+15.1-.48*(p.a4-85); /* 実測 w1/w2/w3 */ }r.coin=coin;
 if(!coin&&capx-tx<150){r.c=3400+capx-tx;return r;} // 壁に近すぎると帽子が出ない(実測 139で失敗、160で成功)
 if(!coin&&capz>3790){r.c=3300+capz-3790;return r;} // 手前の柱の面から外れる
 s.phase_age=20;st(pd(p.a5,true,false,true));if(s.phase!=Phase::HipDrop){r.c=9.1e5;return r;}
 st(pd(p.a5,true,true));if(s.phase!=Phase::HeadSlid)return r;s.cappy.active=false;
 for(int i=0;i<30;i++){const double q=std::sqrt((s.p.x-capx)*(s.p.x-capx)+(s.p.z-capz)*(s.p.z-capz)+(s.p.y+40-capy)*(s.p.y+40-capy));
  const double hd=std::hypot(s.p.x-capx,s.p.z-capz),by=s.p.y+75-capy,fy=s.p.y+40-capy-20;(void)q;
  if(i>=1&&(hd*hd+by*by<150*150||(fy<=70&&hd<=200&&fy>.34202015*std::hypot(hd,fy)))){ /* 体(Catch)か足(Trample, 仰角20度) */r.cb=F()+1;break;}st(pd(p.a5));s.cappy.active=false;if(s.contacts.wall||s.phase!=Phase::HeadSlid){r.c=3000+q;return r;}}
 if(!r.cb){r.c=3100;return r;}
 {const int f=F();const auto P=s.p;const double fa=s.facing;s=mk(P.x,P.y,P.z,fa,f);jump(s,22.,16.,16.,true);pv=pd(p.a5);}
 double by=0,fx=1e9;for(int i=0;i<60;i++){st(pd(i<p.m?p.a6:p.a7));if(i==0)r.cby=s.p.y;
  if(s.phase!=Phase::Jump){r.c=2500;return r;}
  if(fx>1e8&&s.p.z>=3994.4)fx=s.p.x; /* 壁に触れると横の動きはほぼ止まる(実測 i1/g3/p2) */
  if((fx<1e8?fx+3.5:s.p.x)>-3699.9&&(s.p.z>=3994.5||s.p.z<=3805.5)&&s.v.y<=0.5){r.w=s.p.z<3900;r.wall=F();r.H=s.p.y;r.x=fx<1e8?fx+3.5:s.p.x;break;}if(s.p.y<4500&&s.v.y<0)break;by=s.p.y;}
 if(!r.wall){r.c=2000+std::max(0.,3995-s.p.z);return r;}
 if(false){r.c=1500-r.x-3699.9;return r;}
 if(r.x>-3560){r.c=1500;return r;}
 double best=1e9;for(int N=6;N<=9;N++){const double need=6942.7-r.H-267.*N;for(int t=3;t<=23;t++)if(HT(t)>=need){if(r.wall+26*N+t<best){best=r.wall+26*N+t;r.N=N;r.t=t;}break;}}
 r.c=1e6;for(int N=6;N<=9;N++){const double q=r.wall+26*N+LC((N+r.w)&1,r.H+267*N);if(q<r.c){r.c=q;r.N=N;}}if(r.c>5e5){r.c=1600+std::max(0.,4800-r.H);}return r;}
static void out(const A&p,const B&r){printf("%.3f | %.3f %.3f %.2f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %d %d %d | 着地%d Vault%d(%.0f) CB%d y%.0f 壁%d%s 高さ%.1f x%.1f 壁キック%d回 %s\n",r.c,p.x,p.z,p.h0,p.a1,p.a2,p.a3,p.d,p.a4,p.a5,p.a6,p.a7,p.n1,p.n2,p.m,r.land,r.vault,r.vd,r.cb,r.cby,r.wall,r.w?"手前":"奥",r.H,r.x,r.N,r.coin?"コイン":"柱");fflush(stdout);}
static bool rdA(const std::string&l,A&p){auto i=l.find('|');std::istringstream q(i==std::string::npos?l:l.substr(i+1));q>>p.x>>p.z>>p.h0>>p.a1>>p.a2>>p.a3>>p.d>>p.a4>>p.a5>>p.a6>>p.a7>>p.n1>>p.n2>>p.m;return bool(q);}
static const double SX=-4450,SZ=3900;static double SR=157; // スイッチの中心(配置データ)と、踏めることを確認した距離(-4384,3758 は 157)
static double wrap(double a){return std::fmod(a+720,360.);}
static input::Pad pg(double a,bool y=false,bool zl=false){input::Pad w{};w.mode=input::StickMode::Absolute;w.y=y;w.zl=zl;input::set_polar(w,1.,wrap(a-90));return w;}
struct GoalP{double x=-3692.85,y=6866;int t=4,w=9;double c1=55.2,f1=80.8,c3=299.8,c4=55,d=55,g=58;int b1=20,b2=38;}; // c3: 急旋回の1F c4: その後 d: Dive中 g: 転がり  b1,b2: Boostの振り(Diveの1F目=0からのF)
struct GoalR{bool ok=false;int up=0,land=0,goal=0;double frac=0,ang=0,near=1e9;};
static GoalR gsim(const kfrgeo::Mesh&m,const GoalP&p,bool show=false){GoalR r;State s=motion::initial(pr);s.p={p.x,p.y,3995};s.facing=180;s.pose=kfrjump::yawPose(180);s.contacts={};s.cappy.active=false;s.cappy.catch_timer=0;s.phase=Phase::Jump;s.phase_age=1;s.air_steps=1;s.jump_stage=1;s.countable=false;s.extend=false;s.chain=0;s.axis={0,0,-1};s.cap=14;s.jump_buffer=0;
 double vy=22.05;for(int i=0;i<p.t;i++){s.p.z-=8.6;s.p.y+=vy;vy-=.95;}s.v={0,vy+1.5,-8.6};int F=p.t;input::Pad pv{};
 auto st=[&](input::Pad q){motion::step(s,m,q,pv,pr);pv=q;F++;if(show)printf("G %d %.1f %.2f %.1f h%.2f vy%.2f 向き%.1f %s\n",F,s.p.x,s.p.y,s.p.z,std::hypot(s.v.x,s.v.z),s.v.y,s.facing,motion::state_name(s));};
 const double z0=s.p.z;st(pg(180,true));if(s.phase!=Phase::SpinCap)return r;s.facing=180;s.p.z=z0-8.6;s.p.x=p.x;double vx=0,vz=-7;
 // CT中(実測 k2/n1/n2/i1): 横の加速は 0.33×stick。向きは2F目に f1、逆側へ1F入れて-25度、その後は1Fに+0.3度
 for(int i=1;i<p.w;i++){const double k=(i==1?p.c1:i==2?p.c3:p.c4)*.0174532925;const double X=s.p.x,Z=s.p.z;const double fa=i==1?p.f1:i==2?p.f1-25:p.f1-25+.3*(i-2);
  s.facing=fa;s.pose=kfrjump::yawPose(fa);s.omega=0;st(pg(fa));vx+=.33*std::sin(k);vz+=.33*std::cos(k);s.p.x=X+vx;s.p.z=Z+vz;s.v.x=vx;s.v.z=vz;s.facing=fa;s.pose=kfrjump::yawPose(fa);}
 {vx+=.33*std::sin(p.c4*.0174532925);vz+=.33*std::cos(p.c4*.0174532925);const double X=s.p.x,Z=s.p.z;s.v.x=vx;s.v.z=vz;st(pg(s.facing,false,true));if(s.phase!=Phase::HipDrop)return r;s.p.x=X+vx;s.p.z=Z+vz;s.facing+=.3;s.pose=kfrjump::yawPose(s.facing);}
 st(pg(s.facing,true,true));if(s.phase!=Phase::HeadSlid)return r;s.cappy.active=false;const int D=F;r.ang=s.facing;
 for(int i=1;i<75;i++){const double py=s.p.y,px=s.p.x,pz=s.p.z;if(s.phase==Phase::HeadSlid&&s.contacts.wall&&s.p.y+65>7200){const auto wn=s.contacts.wall_normal;const double k=s.facing*.0174532925,h=std::hypot(wn.x,wn.z);const double c=-(std::sin(k)*wn.x+std::cos(k)*wn.z)/std::max(h,1e-9);if(c<std::cos(48*.0174532925))s.contacts.wall=false;else return r;} /* 縁に斜め(48度以上)なら滑る: 実測 n3 は54度で滑り、p2 は約17度で跳ね返る */
  input::Pad q=pg(i<=25?p.d:p.g,false,true);if(i==p.b1-1||i==p.b2-1)q.shake=true;
  st(q);s.cappy.active=false;if(s.phase==Phase::DamageLi||s.p.y<6990)return r;
  if(!r.up&&s.p.y-py>std::max(0.,s.v.y)+3&&s.p.y>7190)r.up=F;if(!r.land&&s.phase==Phase::Rolling)r.land=F;
  const double q0=std::hypot(px+2750,pz-4550),q1=std::hypot(s.p.x+2750,s.p.z-4550);r.near=std::min(r.near,q1);
  if(q1<260){r.ok=true;r.goal=F;r.frac=(q0-260)/std::max(1e-6,q0-q1);return r;}}
 return r;}

// ==== スイッチ → ゴールの通し ====
struct J{A a;GoalP g;};struct JR{double c=1e6;B b;GoalR g;};
// 踏む位置で変わる押すFの差: スイッチへ1Fに約25 uで近づく(実測 s15: 631F z3877, 前Fとの差24)。奥(zが小さい)ほど遅い
static double PD(const A&p){static const bool on=!getenv("NOPD");return on?std::ceil((3838.3-p.z)/25.-.06):0.;}
static void joinG(const kfrgeo::Mesh&m,const J&j,JR&r,bool strict=true){ // r.b は計算済み
 r.c=r.b.c+2000;if(!r.b.wall)return;if(r.b.w){r.c=2900;return;}
 const double y=r.b.H+2136;if(y>6880){r.c=1900+(y-6880);return;}if(r.b.x<-3698.5){r.c=1900-3698.5-r.b.x;return;}if(r.b.x>-3580){r.c=1950;return;}
 GoalP p=j.g;p.x=r.b.x;p.y=y;r.g=gsim(m,p);const double base=r.b.wall+210+PD(j.a);
 if(!r.g.ok){r.c=base+200+std::min(800.,r.g.near)*.3;return;}double c=base+r.g.goal-1+r.g.frac;
 if(strict){double bad=0;if(getenv("SAFE")){A p2=j.a;p2.z+=2.2;B b2=sim(m,p2);if(b2.land!=r.b.land)bad+=3;static const double CD=getenv("CDMAX")?atof(getenv("CDMAX")):1e9;if(j.a.n2==26&&r.b.cd>CD)bad+=1.5+(r.b.cd-CD)*.1;} /* 足場の縁に3.5 uの余裕(実測 c2 は数u足りず) */for(double dx:{-1.5,1.5}){GoalP q=p;q.x+=dx;auto z=gsim(m,q);if(!z.ok)bad+=1;}for(double df:{-.7,.7}){GoalP q=p;q.f1+=df;auto z=gsim(m,q);if(!z.ok)bad+=1;}c+=bad*.4;}
 r.c=c;}
static void outJ(const J&j,const JR&r){auto&p=j.a;auto&q=j.g;printf("%.3f | %.3f %.3f %.2f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %d %d %d | %d %d %.2f %.2f %.2f %.2f %d %d | 着地%d Vault%d(%.0f) CB%d y%.0f 壁%d 高さ%.0f x%.1f %s | upwarp%d Roll%d ゴール%d 向き%.1f\n",r.c,p.x,p.z,p.h0,p.a1,p.a2,p.a3,p.d,p.a4,p.a5,p.a6,p.a7,p.n1,p.n2,p.m,q.t,q.w,q.f1,q.c4,q.d,q.g,q.b1,q.b2,r.b.land,r.b.vault,r.b.vd,r.b.cb,r.b.cby,r.b.wall,r.b.H,r.b.x,r.b.coin?"コイン":"柱",r.b.wall+210+r.g.up,r.b.wall+210+r.g.land,r.b.wall+210+r.g.goal,r.g.ang);fflush(stdout);}
static bool rdJ(const std::string&l,J&j){auto i=l.find('|');if(i==std::string::npos)return false;auto k=l.find('|',i+1);if(k==std::string::npos)return false;std::istringstream q(l.substr(k+1));auto&p=j.g;return rdA(l,j.a)&&bool(q>>p.t>>p.w>>p.f1>>p.c4>>p.d>>p.g>>p.b1>>p.b2);}
int main(int c,char**v){auto m=kfrgeo::Mesh::load(v[1]);rdL("last_w0.txt",0);rdL("last_w1.txt",1);pr.position={6100,400,13500};pr.facing=pr.normal_up_world_deg=199.17;for(int j=0;j<3;j++)m.rotateLeaf(j,0);m.setPrev();if(getenv("SR"))SR=atof(getenv("SR"));
 if(std::string(v[2])=="dump"){J j;rdJ(v[3],j);JR r;std::vector<Rec> R;r.b=sim(m,j.a,&R);joinG(m,j,r);outJ(j,r);for(auto&w:R)if(w.f==r.b.land)printf("着地の向き %.1f 帽子との距離 %.1f\n",w.s.facing,r.b.cd);return 0;}
 std::mt19937 g(atoi(v[2])*7919+5);double sec=atof(v[3]);std::normal_distribution<double> N;std::uniform_real_distribution<double> U;auto ir=[&](int a,int b){return std::uniform_int_distribution<int>(a,b)(g);};
 std::vector<J> init;if(c>4){std::ifstream q(v[4]);std::string l;J p;while(getline(q,l))if(rdJ(l,p))init.push_back(p);}
 auto t0=std::chrono::steady_clock::now();auto el=[&]{return std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();};long ev=0;
 auto fix=[&](J&j){A&p=j.a;static const char*FXS=getenv("FIX");static double fxv[3];static const bool FX=FXS&&std::sscanf(FXS,"%lf,%lf,%lf",fxv,fxv+1,fxv+2)==3;if(FX){p.x=fxv[0];p.z=fxv[1];p.h0=fxv[2];}double dx=p.x-SX,dz=p.z-SZ,q=std::hypot(dx,dz);if(q>SR){p.x=SX+dx*SR/q;p.z=SZ+dz*SR/q;}static const char*UPS=getenv("UPFIX");static double uf[4];static const bool UF=UPS&&std::sscanf(UPS,"%lf,%lf,%lf,%lf",uf,uf+1,uf+2,uf+3)==4;if(UF){p.a1=uf[0];p.a2=uf[1];p.a3=uf[2];p.d=uf[3];p.n1=20;p.n2=26;} // yuzuで確認済みの前半を固定
  static const bool SF=getenv("SAFE");static const double DMX=getenv("DMX")?atof(getenv("DMX")):52;if(SF)p.d=std::clamp(p.d,48.,DMX);static const double ZM=getenv("ZMIN")?atof(getenv("ZMIN")):0;if(ZM>0){static const double ZW=getenv("ZW")?atof(getenv("ZW")):24.;p.z=std::clamp(p.z,ZM,ZM+ZW);}{static const char*xt=getenv("XT");static const double XC=xt?atof(xt):0;if(xt)p.x=std::clamp(p.x,XC-22.,XC+22.);}p.a5=std::clamp(p.a5,p.a4-60,p.a4+10);p.n1=std::clamp(p.n1,12,27);p.n2=std::clamp(p.n2,26,34);p.m=std::clamp(p.m,1,30);
  GoalP&k=j.g;k.t=std::clamp(k.t,1,8);k.w=std::clamp(k.w,9,12);k.f1=std::clamp(k.f1,75.6,80.8);k.c4=std::clamp(k.c4,30.,80.);k.b1=std::clamp(k.b1,8,45);k.b2=std::clamp(k.b2,k.b1+15,k.b1+40); /* 最短15F: 実測 s15 */};
 while(el()<sec){J x;JR rx;if(!init.empty()&&U(g)<.7)x=init[ir(0,init.size()-1)];else{x.a.x=SX+N(g)*70+50;x.a.z=SZ+N(g)*70-80;x.a.h0=184+N(g)*8;x.a.a1=178+N(g)*8;x.a.a2=168+N(g)*10;x.a.a3=182+N(g)*8;x.a.d=50+N(g)*6;x.a.a4=80+N(g)*8;x.a.a5=32+N(g)*12;x.a.a6=90+N(g)*30;x.a.a7=20+N(g)*25;x.a.n1=ir(17,22);x.a.n2=26;x.a.m=ir(4,15);x.g.d=40+N(g)*20;x.g.g=45+N(g)*20;x.g.f1=78;}
  fix(x);rx.b=sim(m,x.a);joinG(m,x,rx,false);J b=x;JR rb=rx;const int IT=2500;for(int i=0;i<IT&&el()<sec;i++){double q=i/double(IT),w=std::pow(.03,q),T=30*std::pow(.002,q);J u=x;const bool up=rx.b.wall==0||U(g)<.6;A&a=u.a;GoalP&k=u.g;int n=ir(1,3);
   if(up)while(n--)switch(ir(0,13)){case 0:a.x+=N(g)*25*w;break;case 1:a.z+=N(g)*25*w;break;case 2:a.h0+=N(g)*5*w;break;case 3:a.a1+=N(g)*8*w;break;case 4:a.a2+=N(g)*8*w;break;case 5:a.a3+=N(g)*8*w;break;case 6:a.d+=N(g)*8*w;break;case 7:a.a4+=N(g)*10*w;break;case 8:a.a5+=N(g)*10*w;break;case 9:a.a6+=N(g)*40*w;break;case 10:a.a7+=N(g)*40*w;break;case 11:a.n1+=ir(-2,2);break;case 12:a.n2+=ir(-1,1);break;case 13:a.m+=ir(-3,3);break;}
   if(!up||U(g)<.2)switch(ir(0,7)){case 0:k.t+=ir(-1,1);break;case 1:if(U(g)<.3)k.w+=ir(-1,1);break;case 2:k.f1+=N(g)*3*w;break;case 3:k.c4+=N(g)*20*w;break;case 4:k.d+=N(g)*30*w;break;case 5:k.g+=N(g)*30*w;break;case 6:{int e=ir(-2,2);k.b1+=e;k.b2+=e;break;}case 7:k.b2+=ir(-2,2);break;}
   fix(u);JR r;r.b=up?sim(m,u.a):rx.b;joinG(m,u,r,q>.5);ev++;if(r.c<rx.c||U(g)<std::exp((rx.c-r.c)/T)){x=u;rx=r;}
   if(r.c<rb.c){JR s=r;joinG(m,u,s,true);if(s.c<rb.c){rb=s;b=u;}}}
  outJ(b,rb);}
 fprintf(stderr,"evals %ld\n",ev);}
