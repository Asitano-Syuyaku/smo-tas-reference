// post: スイッチを踏む位置 → ジャンプ → ST → Dive → 足場(3900) → 反転 → Vault → TT → Dive → Cap Bounce → 溝の奥の壁(z=3995)。壁キックの残りは式で足す
// post kcl 乱数 秒 [前回の結果]  /  post kcl dump "行"
#include "search_lib.inc"
#include <map>
struct A{double x=-4379,z=3838,h0=184,a1=177,a2=168,a3=183,d=51,a4=75,a5=27,a6=45,a7=45;int n1=20,n2=26,m=6;};
struct B{double c=1e6;int land=0,vault=0,cb=0,wall=0,N=0,t=0;double H=0,x=0,cby=0,vd=0;bool coin=false;int w=0;};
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
 r.land=L;const double k=s.facing*.0174532925;double x=s.p.x+20*std::sin(k),z=s.p.z+20*std::cos(k);if(z>3322||z<3150){r.c=4900+std::abs(z-3300);return r;}
 const double dd=p.d*.0174532925;x+=20.5*std::sin(dd);z+=20.5*std::cos(dd); // 反転(0.5)とRollの1F目(20)
 const double vd=std::sqrt((x-cx)*(x-cx)+(z-cz)*(z-cz)+(3940-cy)*(3940-cy));r.vd=vd;if(vd>139){r.c=4000+vd;return r;} // Vaultできる距離(実測 138.4で成功、144.7で失敗)
 {const int f=L+4;s=mk(x,3900,z,p.d,f);jump(s,32.,20.,20.,true);pv=pd(p.d);}r.vault=L+5;
 for(int i=0;i<p.n2;i++)st(pd(p.d));
 if(s.phase!=Phase::Jump||s.contacts.wall){r.c=3500;return r;}
 const double tx0=s.p.x,tz0=s.p.z;st(pd(p.a4,true,true));if(s.phase!=Phase::SpinCap)return r;   // TT(状態の開始F)
 st(pd(p.a4));const double far=std::fmod(p.a4-140+360,360);for(int i=0;i<2;i++){st(pd(s.facing>p.a5+12?far:p.a5));}   // 急旋回
 const double tx=s.p.x,ty=s.p.y,tz=s.p.z;const double cd=std::atan2(-3600-tx0,3900-tz0)*57.29577951,df=std::abs(std::remainder(p.a4-cd,360.));const bool coin=df<=15;
 if(!coin&&df<21){r.c=3450+std::min(df-15,21-df);return r;} // 境目は不安定(実測 c72: 18.6度で帽子が出ない)
 double capx=-3760,capy=ty+70,capz;if(coin){const double q=(cd-.4)*.0174532925;const double cl=std::abs((-3700-tx0)*std::cos(q)-(3750-tz0)*std::sin(q));if(cl<58){r.c=3440+58-cl;return r;}capx=-3544.3;capz=tz0+(capx-tx0)/std::tan(q);if(capz>3990){r.c=3430+capz-3990;return r;}}
 else {const double ca=(p.a4-4.3)*.0174532925;capz=tz+(capx-tx)/std::tan(ca);}r.coin=coin;
 if(!coin&&capx-tx<150){r.c=3400+capx-tx;return r;} // 壁に近すぎると帽子が出ない(実測 139で失敗、160で成功)
 if(!coin&&capz>3790){r.c=3300+capz-3790;return r;} // 手前の柱の面から外れる
 s.phase_age=20;st(pd(p.a5,true,false,true));if(s.phase!=Phase::HipDrop){r.c=9.1e5;return r;}
 st(pd(p.a5,true,true));if(s.phase!=Phase::HeadSlid)return r;s.cappy.active=false;
 for(int i=0;i<30;i++){const double q=std::sqrt((s.p.x-capx)*(s.p.x-capx)+(s.p.z-capz)*(s.p.z-capz)+(s.p.y+40-capy)*(s.p.y+40-capy));
  if(i>=1&&q<144){r.cb=F()+1;break;}st(pd(p.a5));s.cappy.active=false;if(s.contacts.wall||s.phase!=Phase::HeadSlid){r.c=3000+q;return r;}}
 if(!r.cb){r.c=3100;return r;}
 {const int f=F();const auto P=s.p;const double fa=s.facing;s=mk(P.x,P.y,P.z,fa,f);jump(s,22.,16.,16.,true);pv=pd(p.a5);}
 double by=0;for(int i=0;i<60;i++){st(pd(i<p.m?p.a6:p.a7));if(i==0)r.cby=s.p.y;
  if(s.phase!=Phase::Jump){r.c=2500;return r;}
  if(s.p.x>-3699.9&&(s.p.z>=3994.5||s.p.z<=3805.5)&&s.v.y<=0.5){r.w=s.p.z<3900;r.wall=F();r.H=s.p.y;r.x=s.p.x;break;}if(s.p.y<4500&&s.v.y<0)break;by=s.p.y;}
 if(!r.wall){r.c=2000+std::max(0.,3995-s.p.z);return r;}
 if(false){r.c=1500-r.x-3699.9;return r;}
 if(r.x>-3560){r.c=1500;return r;}
 double best=1e9;for(int N=6;N<=9;N++){const double need=6942.7-r.H-267.*N;for(int t=3;t<=23;t++)if(HT(t)>=need){if(r.wall+26*N+t<best){best=r.wall+26*N+t;r.N=N;r.t=t;}break;}}
 r.c=1e6;for(int N=6;N<=9;N++){const double q=r.wall+26*N+LC((N+r.w)&1,r.H+267*N);if(q<r.c){r.c=q;r.N=N;}}if(r.c>5e5){r.c=1600+std::max(0.,4800-r.H);}return r;}
static void out(const A&p,const B&r){printf("%.3f | %.3f %.3f %.2f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %d %d %d | 着地%d Vault%d(%.0f) CB%d y%.0f 壁%d%s 高さ%.1f x%.1f 壁キック%d回 %s\n",r.c,p.x,p.z,p.h0,p.a1,p.a2,p.a3,p.d,p.a4,p.a5,p.a6,p.a7,p.n1,p.n2,p.m,r.land,r.vault,r.vd,r.cb,r.cby,r.wall,r.w?"手前":"奥",r.H,r.x,r.N,r.coin?"コイン":"柱");fflush(stdout);}
static bool rdA(const std::string&l,A&p){auto i=l.find('|');std::istringstream q(i==std::string::npos?l:l.substr(i+1));q>>p.x>>p.z>>p.h0>>p.a1>>p.a2>>p.a3>>p.d>>p.a4>>p.a5>>p.a6>>p.a7>>p.n1>>p.n2>>p.m;return bool(q);}
static const double SX=-4450,SZ=3900;static double SR=157; // スイッチの中心(配置データ)と、踏めることを確認した距離(-4384,3758 は 157)
int main(int c,char**v){auto m=kfrgeo::Mesh::load(v[1]);rdL("last_w0.txt",0);rdL("last_w1.txt",1);pr.position={6100,400,13500};pr.facing=pr.normal_up_world_deg=199.17;for(int j=0;j<3;j++)m.rotateLeaf(j,0);m.setPrev();if(getenv("SR"))SR=atof(getenv("SR"));
 if(std::string(v[2])=="dump"){A p;rdA(v[3],p);std::vector<Rec> R;B r=sim(m,p,&R);out(p,r);for(auto&w:R)printf("R %d %.2f %.2f %.2f h%.2f vy%.2f 向き%.1f %s\n",w.f,w.s.p.x,w.s.p.y,w.s.p.z,std::hypot(w.s.v.x,w.s.v.z),w.s.v.y,w.s.facing,motion::state_name(w.s));return 0;}
 std::mt19937 g(atoi(v[2])*7919+5);double sec=atof(v[3]);std::normal_distribution<double> N;std::uniform_real_distribution<double> U;auto ir=[&](int a,int b){return std::uniform_int_distribution<int>(a,b)(g);};
 std::vector<A> init;if(c>4){std::ifstream q(v[4]);std::string l;A p;while(getline(q,l))if(rdA(l,p))init.push_back(p);}
 auto t0=std::chrono::steady_clock::now();auto el=[&]{return std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();};long ev=0;
 auto fix=[&](A&p){double dx=p.x-SX,dz=p.z-SZ,q=std::hypot(dx,dz);if(q>SR){p.x=SX+dx*SR/q;p.z=SZ+dz*SR/q;}static const bool FX=getenv("FIX");if(FX){p.x=-4378.836;p.z=3838.268;p.h0=184.22;}if(getenv("COIN")&&U(g)<.3)p.a4=45+U(g)*22;p.a5=std::clamp(p.a5,p.a4-48,p.a4+10);p.n1=std::clamp(p.n1,12,27);p.n2=std::clamp(p.n2,26,34) /* Vaultの帽子が戻るまでTTは出ない: 実測 q3・p1 とも Vault+26F */;p.m=std::clamp(p.m,1,30);};
 while(el()<sec){A x;B rx;if(!init.empty()&&U(g)<.6)x=init[ir(0,init.size()-1)];else{x.x=SX+N(g)*90+50;x.z=SZ+N(g)*90-80;x.h0=184+N(g)*8;x.a1=178+N(g)*6;x.a2=168+N(g)*10;x.a3=182+N(g)*6;x.d=51+N(g)*8;x.a4=75+N(g)*12;x.a5=27+N(g)*10;x.a6=45+N(g)*25;x.a7=45+N(g)*25;x.n1=ir(17,24);x.n2=ir(18,31);x.m=ir(1,15);}
  fix(x);rx=sim(m,x);A b=x;B rb=rx;const int IT=1500;for(int i=0;i<IT&&el()<sec;i++){double q=i/double(IT),w=std::pow(.04,q),T=60*std::pow(.004,q);A u=x;int n=ir(1,3);while(n--)switch(ir(0,13)){case 0:u.x+=N(g)*30*w;break;case 1:u.z+=N(g)*30*w;break;case 2:u.h0+=N(g)*5*w;break;case 3:u.a1+=N(g)*6*w;break;case 4:u.a2+=N(g)*8*w;break;case 5:u.a3+=N(g)*8*w;break;case 6:u.d+=N(g)*8*w;break;case 7:u.a4+=N(g)*10*w;break;case 8:u.a5+=N(g)*10*w;break;case 9:u.a6+=N(g)*25*w;break;case 10:u.a7+=N(g)*25*w;break;case 11:u.n1+=ir(-2,2);break;case 12:u.n2+=ir(-3,3);break;case 13:u.m+=ir(-3,3);break;}
   fix(u);B r=sim(m,u);ev++;if(r.c<rx.c||U(g)<std::exp((rx.c-r.c)/T)){x=u;rx=r;if(r.c<rb.c){rb=r;b=u;}}}
  out(b,rb);}
 fprintf(stderr,"evals %ld\n",ev);}
