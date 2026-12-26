// mid: 崖上の着地(実測F384の Rolling)から、Roll Boost 3回 → RC → FJ/SJ/TJ → GP → Dive → 高さ3150の床、までを探す。
// mid kcl pool "382Fの結果の1行" "x y z vx vy vz 向き"(F384の実測) 乱数 秒 [前回の結果]   /  … dump "行"
#include "search_lib.inc"
#include "tail.inc"
#include <map>
struct M{double a[4]={236,236,236,236};int b1=385,g2=16,g3=16,rc=26;double r=240;int d1=8;double h1=240,h2=240,h3=240,h4=240;int k2=2,k3=2,gp=30,th=16,b1h=1,b2h=1,tu=14;double hb=235;double dv=240;TailP tl;};
struct Q{double c=1e6;int rc=0,fj=0,sj=0,tj=0,gp=0,land=0;double hh[3]={};double x=0,y=0,z=0;TailR tr;};
static const double XT=getenv("XT")?atof(getenv("XT")):-4365;
struct VP{double c,x,z;};static std::vector<VP> VT=[]{std::vector<VP> v;if(const char*f=getenv("VTAB")){std::ifstream q(f);VP p;while(q>>p.c>>p.x>>p.z)v.push_back(p);}return v;}();
static double VAL(double x,double z){double b=1e9;for(auto&p:VT)b=std::min(b,p.c+.06*std::max(0.,std::hypot(p.x-x,p.z-z)-2));return b-1117;} // 1117Fとの差。押した後の最速(押すF=636換算)。離れるほど不利にする
static double TGT=3838; // 今ねらっている踏む位置のz
static State S0;static input::Pad P0;
static const double TX=-4380,TZ=3835; // スイッチの中心(6.20の動画の座標表示) // スイッチの床の手前側(後で実測に合わせる)
// キャッチムシ(CatchBomb、配置 -1300,2400,5600)。接触の実測: Mario 約80 u、帽子 約90 u。余裕を持って避ける
static const double EX=-1300,EZ=5570,ER=130,EC=170;static bool hitE=false;static double sideE=0; // 中心は左右2回の接触(mid2, mid3)から推定。必ず左(+z側)を通る
// 壊れるブロック ClashWorldBreakParts000(中心 x -2300/-2500, z 5500/5700、1個200角、上端2750)。手前の面 x=-2200 と上端は実測(mid6)、左右の端は配置から。Marioの半径60
static double hitB=0; // 当たったとき、左へあと何u必要か
static Q go(const kfrgeo::Mesh&m,const M&p,std::vector<Rec>*rec=nullptr){
 State s=S0;input::Pad pv=P0;Q r;hitE=false;sideE=0;hitB=0;
 auto st=[&](bool zl,bool y,bool b,bool sh,double ang){input::Pad w{};w.mode=input::StickMode::Absolute;w.zl=zl;w.y=y;w.b=b;input::set_polar(w,1.,std::fmod(ang-90.+720.,360.));w.shake=sh;
  motion::step(s,m,w,pv,pr);pv=w;if(std::hypot(s.p.x-EX,s.p.z-EZ)<ER&&s.p.y<2560)hitE=true;if(!sideE&&s.p.x<=EX){sideE=s.p.z-EZ;if(sideE<0)hitE=true;}if(!hitB&&s.p.x<-2138&&s.p.x>-2662&&s.p.z<5865&&s.p.z>5335&&s.p.y<2752)hitB=5866-s.p.z;if(rec)rec->push_back({s.frame-297,b,y,zl,sh,ang,s,0.});};
 auto D=[&]{return .18*std::hypot(s.p.x-TX,s.p.z-TZ);};auto F=[&]{return s.frame-297;};
 int B1=384,B2=B1+p.g2,B3=B2+p.g3,T=B3+p.rc;
 while(F()+1<T){int f=F()+1;bool sh=f==B1||f==B2||f==B3;double a=f<=B1?p.a[0]:f<=B2?p.a[1]:f<=B3?p.a[2]:p.a[3];st(true,false,false,sh,a);if(hitE||s.phase!=Phase::Rolling||s.p.y<2380){r.c=9000+D()+(sideE<0?-sideE:0);return r;}}
 st(true,false,false,true,p.a[3]);st(false,false,true,false,p.r);
 for(int i=0;i<6&&s.phase==Phase::Rolling;i++)st(false,false,false,false,p.r);
 if(s.phase!=Phase::SpinCap){r.c=8000+D();return r;}r.rc=F();
 double cx=s.p.x,cz=s.p.z;for(int i=1;i<p.d1;i++){st(false,true,false,false,p.r);if(i==7){cx=s.p.x;cz=s.p.z;}} // Cappyの発射位置
 int held=1;st(false,true,true,false,p.h1);for(int i=0;i<6&&s.phase!=Phase::Jump;i++)st(false,true,held++<p.b1h,false,p.h1);
 if(s.phase!=Phase::Jump||s.jump_stage!=1){r.c=7000+D();return r;}r.fj=F();
 {const double a=p.r*.0174532925,dx=EX-cx,dz=EZ-cz,t=std::clamp(dx*std::sin(a)+dz*std::cos(a),0.,700.),d=std::hypot(dx-t*std::sin(a),dz-t*std::cos(a));
  if(hitE||d<EC){r.c=6900+D()+(hitE?60+(sideE<0?-sideE:0):0)+std::max(0.,EC-d)*.2;return r;}}
 for(int j=2;j<=3;j++){double ha=j==2?p.h1:p.h2,hn=j==2?p.h2:p.h3;int k=j==2?p.k2:p.k3;State b=s;input::Pad bp=pv;int L=0;input::Pad w{};w.mode=input::StickMode::Absolute;w.y=true;input::set_polar(w,1.,std::fmod(ha-90.+720.,360.));
  for(;L<90&&b.phase==Phase::Jump;L++){w.b=held+L<(j==2?p.b1h:p.b2h);if(j==3&&L+1>p.tu)input::set_polar(w,1.,std::fmod(p.hb-90.+720.,360.));motion::step(b,m,w,bp,pr);bp=w;if(b.contacts.wall){r.c=6000-1000*(j-2)+.5*(j==2?std::hypot(b.p.x+2060,b.p.z-5800):std::hypot(b.p.x+2820,b.p.z-5760))+150;return r;}}
  const auto WP=[&](const State&q){return j==2?.5*std::hypot(q.p.x+2060,q.p.z-5800):.5*std::hypot(q.p.x+2820,q.p.z-5760);}; // 通過点: SJの踏切=ブロックの手前、TJの踏切=ブロックの向こう
  if(b.phase!=Phase::Run||b.p.y<2380||(j==3&&b.p.x>-2680)){r.c=6000-1000*(j-2)+WP(b)+(j==3&&b.p.x>-2680?100:0);return r;}
  if(j==2){const double dv=std::abs(std::remainder(hn-std::atan2(s.v.x,s.v.z)*57.29577951,360.));if(dv>40){r.c=5600+WP(b)*.2+dv;return r;}} // 崖のふちつかみ: 0〜15度は無し、69・77度で発生(実測)
  int press=std::max(1,L-k);const int H=j==2?p.b1h:p.b2h;for(int i=1;i<press;i++){st(false,true,held++<H,false,i<=L?(j==3&&i>p.tu?p.hb:ha):hn);if(hitE||hitB||(s.phase==Phase::Jump&&s.contacts.wall)){r.c=6000-1000*(j-2)+WP(s)+hitB*.5+(hitE?200:0);return r;}} // k<0 なら着地後に少し歩いてから踏み切る
  st(false,true,true,false,hn);held=1;int n=1;while(!(s.phase==Phase::Jump&&s.jump_stage==j)&&n<8){st(false,true,n<(j==3?p.th:p.b2h),false,hn);n++;held++;}
  if(!(s.phase==Phase::Jump&&s.jump_stage==j)){r.c=5500-1000*(j-2)+D();return r;}
  (j==2?r.sj:r.tj)=F();r.hh[j-2]=std::hypot(s.v.x,s.v.z);}
 if(hitB){r.c=4900+D()+hitB*.5;return r;}double ym=0;for(int i=0;i<p.gp;i++){st(false,true,i+2<p.th,false,i<3?p.h3:p.h4);ym=std::max(ym,s.p.y);if(hitB||s.phase!=Phase::Jump||s.contacts.wall){if(s.contacts.floor&&s.p.y>3140){r.land=F();r.c=F();return r;}r.c=3500+D()+std::max(0.,3150-s.p.y);return r;}}
 if(std::cos((p.dv-s.facing)*.0174532925)<.05){r.c=2600+D()-100*std::cos((p.dv-s.facing)*.0174532925);return r;} // Dive中は前寄りに入れる(後ろ寄りは減速し、モデルの誤差も出る)
 st(true,false,false,false,p.dv);r.gp=F();st(true,true,false,false,p.dv);
 double ap=0;for(int i=0;i<60;i++){ap=std::max(ap,s.p.y);const State sb=s;const input::Pad pb=pv;st(true,true,false,false,p.dv);
  if(s.phase==Phase::Rolling||s.phase==Phase::Run){if(s.p.y<3149)break;r.land=F();r.x=s.p.x;r.y=s.p.y;r.z=s.p.z;const double h=std::hypot(s.v.x,s.v.z);
   if(s.phase!=Phase::Rolling){r.land=0;r.c=1000+F();return r;} // Rollにつながらない着地は不可
   if(ap<3130.5){r.c=995+(3131-ap)*.1;r.land=0;return r;} /* 最高点3129は失敗、3131は成功 */{TailP q=p.tl;q.b2=99;r.tr=tail(m,sb,pb,q,rec!=nullptr);} /* 2回目のBoost直後のRCは実際には出ない(ta1,y2,y3) */if(!r.tr.ok){r.c=700+std::min(290.,r.tr.miss*.05);return r;}
   r.c=r.tr.press+.004*(p.th+p.b1h+p.b2h)+(VT.empty()?(r.tr.z>TGT?.12:.03)*std::max(0.,std::abs(r.tr.z-TGT)-3)+.05*std::max(0.,std::abs(r.tr.x-XT)-22):VAL(r.tr.x,r.tr.z));return r;}
  if(s.phase!=Phase::HeadSlid&&s.phase!=Phase::HipDrop)break;}
 r.x=s.p.x;r.y=s.p.y;r.z=s.p.z;r.c=2000+D()+std::max(0.,3150-s.p.y)*.5;return r;}
static void sh(const M&p,const Q&r){printf("%.3f | %.4f %.4f %.4f %.4f %d %d %d %d %.4f %d %.4f %.4f %.4f %.4f %d %d %d %.4f %d %d %d %d %.4f %d %d %d %d %d %.3f %.3f %.3f %.3f | RC%d FJ%d SJ%d TJ%d h %.1f %.1f GP%d 着地%d (%.0f,%.0f,%.0f) 触れる%d 押す%d 踏む %.1f %.1f 進行%.1f\n",r.c,p.a[0],p.a[1],p.a[2],p.a[3],p.b1,p.g2,p.g3,p.rc,p.r,p.d1,p.h1,p.h2,p.h3,p.h4,p.k2,p.k3,p.gp,p.dv,p.th,p.b1h,p.b2h,p.tu,p.hb,p.tl.b1,p.tl.b2,p.tl.t,p.tl.j,p.tl.bd,p.tl.r1,p.tl.r2,p.tl.th,p.tl.h,r.rc,r.fj,r.sj,r.tj,r.hh[0],r.hh[1],r.gp,r.land,r.x,r.y,r.z,r.tr.touch,r.tr.press,r.tr.x,r.tr.z,r.tr.dir);fflush(stdout);}
static bool rd(const std::string&l,M&p){auto i=l.find('|');if(i==std::string::npos)return false;std::istringstream q(l.substr(i+1));for(auto&x:p.a)q>>x;q>>p.b1>>p.g2>>p.g3>>p.rc>>p.r>>p.d1>>p.h1>>p.h2>>p.h3>>p.h4>>p.k2>>p.k3>>p.gp>>p.dv;bool ok=bool(q);if(!(q>>p.th))p.th=16;if(!(q>>p.b1h>>p.b2h))p.b1h=p.b2h=1;if(!(q>>p.tu>>p.hb)){p.tu=14;p.hb=p.h2;}{auto&t=p.tl;TailP d;if(!(q>>t.b1>>t.b2>>t.t>>t.j>>t.bd>>t.r1>>t.r2>>t.th>>t.h)){t=d;t.b2=99;t.t=22;t.r1=t.r2=212;t.th=138;t.h=186;}}return ok;}
int main(int c,char**v){auto m=kfrgeo::Mesh::load(v[1]);pr.rc_diagonal=true;pr.position={6100,400,13500};pr.facing=pr.normal_up_world_deg=199.17098999;
 {std::ifstream in(v[2]);std::string l;getline(in,l);std::istringstream ss(l.substr(l.find('|')+1));Par q;for(auto&x:q.h)ss>>x;for(auto&x:q.gap)ss>>x;ss>>q.rc>>q.hs>>q.d1>>q.h1>>q.h2>>q.h3>>q.h4>>q.k2>>q.k3>>q.hold;
  std::vector<Row> rows;std::vector<State> S;for(int j=0;j<3;j++)m.rotateLeaf(j,0);m.setPrev();run(m,pr,q,&rows,&S);int w=inject(m,l,rows,S);int k=int(S.size())-1;while(k>0&&S[k].p.x<3290)k--;
  P p;parse(v[3],p);Start st{S[k],pad(rows[k]),w,0};std::vector<Rec> rec;R r=eval(m,st,p,true,&rec);State s=rec.back().s;for(auto&e:rec)if(e.f==r.land-1)s=e.s;
  input::Pad z{};z.mode=input::StickMode::Absolute;z.zl=true;input::set_polar(z,1.,150);for(int i=0;i<4&&s.frame-297<384;i++)motion::step(s,m,z,z,pr);
  if(s.phase!=Phase::Rolling){fprintf(stderr,"着地後がRollingでない %s F%d y%.1f\n",motion::state_name(s),s.frame-297,s.p.y);return 3;}
  std::istringstream o(v[4]);double x[7];for(auto&e:x)o>>e;s.p={x[0],x[1],x[2]};s.v={x[3],x[4],x[5]};s.facing=x[6];s.pose=kfrjump::yawPose(x[6]);S0=s;z.shake=true;P0=z;} // F384 の振り(1回目のBoost)は実測の台本に入っている
 if(std::string(v[5])=="dump"){M p;rd(v[6],p);std::vector<Rec> rec;Q r=go(m,p,&rec);sh(p,r);for(auto&w:rec)printf("R %d %d %d %d %d 0 %.7f %.4f %.4f %.4f %s %.3f\n",w.f,w.zl,w.y,w.b,w.m,std::fmod(w.ang-90+720,360.),w.s.p.x,w.s.p.y,w.s.p.z,motion::state_name(w.s),std::hypot(w.s.v.x,w.s.v.z));return 0;}
 std::mt19937 g(atoi(v[5])*7919+3);double sec=atof(v[6]);std::normal_distribution<double> N;std::uniform_real_distribution<double> U;auto ir=[&](int a,int b){return std::uniform_int_distribution<int>(a,b)(g);};
 std::vector<M> init;if(c>7){std::ifstream q(v[7]);std::string l;M p;while(getline(q,l))if(rd(l,p))init.push_back(p);}
 auto t0=std::chrono::steady_clock::now();auto el=[&]{return std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();};long ev=0;
 while(el()<sec){TGT=getenv("TGT")?atof(getenv("TGT")):3765+U(g)*185;M x;Q rx;auto fresh=[&]{M p;double b=290+N(g)*30;for(auto&a:p.a)a=b+N(g)*8;p.b1=ir(385,387);p.g2=ir(16,18);p.g3=ir(16,18);p.rc=ir(2,34);p.r=240+N(g)*15;p.d1=ir(8,10);p.h1=262+N(g)*12;p.h2=280+N(g)*15;p.tu=ir(6,24);p.hb=235+N(g)*25;p.h3=240+N(g)*25;p.h4=240+N(g)*25;p.k2=ir(1,4);p.k3=ir(-6,4);p.th=ir(4,16);p.b1h=ir(1,10);p.b2h=ir(1,10);p.k2=ir(-6,4);p.gp=ir(18,38);p.dv=240+N(g)*25;return p;};
  if(!init.empty()){x=init[ir(0,init.size()-1)];rx=go(m,x);}else for(int i=0;i<40;i++){M p=fresh();Q r=go(m,p);ev++;if(r.c<rx.c){rx=r;x=p;}}
  M b=x;Q rb=rx;const int IT=2500;for(int i=0;i<IT&&el()<sec;i++){double q=i/double(IT),w=(init.empty()?1.:.4)*std::pow(.04,q),T=(init.empty()?120.:3.)*std::pow(.005,q);M u=x;int n=ir(1,3);
   while(n--)switch(ir(0,30)){case 21:u.tl.t=std::clamp(u.tl.t+ir(-2,2),12,34);break;case 22:u.tl.j=std::clamp(u.tl.j+ir(-2,2),8,16);break;case 23:u.tl.bd=std::clamp(u.tl.bd+ir(-1,1),0,4);break;case 24:u.tl.r1+=N(g)*14*w;break;case 25:u.tl.r2+=N(g)*14*w;break;case 26:case 27:u.tl.th+=N(g)*35*w;break;case 28:u.tl.h+=N(g)*12*w;break;case 29:u.tl.b1=std::clamp(u.tl.b1+ir(-1,1),1,6);break;case 30:u.tl.th+=N(g)*10*w;break;case 19:u.tu=std::clamp(u.tu+ir(-4,4),1,45);break;case 20:u.hb+=N(g)*25*w;break;case 17:u.b1h=std::clamp(u.b1h+ir(-3,3),1,16);break;case 18:u.b2h=std::clamp(u.b2h+ir(-3,3),1,16);break;case 16:u.th=std::clamp(u.th+ir(-3,3),1,18);break;case 0:u.a[ir(0,3)]+=N(g)*12*w;break;case 1:{double d=N(g)*6*w;for(auto&a:u.a)a+=d;}break;case 2:u.b1=384;break;case 3:u.g2=std::clamp(u.g2+ir(-2,2),15,30);break;case 4:u.g3=std::clamp(u.g3+ir(-2,2),15,30);break;case 5:u.rc=std::clamp(u.rc+ir(-4,4),2,70);break;case 6:u.r+=N(g)*15*w;break;case 7:u.d1=std::clamp(u.d1+ir(-1,1),8,14);break;case 8:u.h1+=N(g)*15*w;break;case 9:u.h2+=N(g)*20*w;break;case 10:u.h3+=N(g)*25*w;break;case 11:u.h4+=N(g)*25*w;break;case 12:u.k2=std::clamp(u.k2+ir(-2,2),-8,4);break;case 13:u.k3=std::clamp(u.k3+ir(-2,2),-8,4);break;case 14:u.gp=std::clamp(u.gp+ir(-3,3),5,50);break;case 15:u.dv+=N(g)*25*w;break;}
   Q r=go(m,u);ev++;if(r.c<rx.c||U(g)<std::exp((rx.c-r.c)/T)){x=u;rx=r;if(r.c<rb.c){rb=r;b=u;}}}
  sh(b,rb);}
 fprintf(stderr,"evals %ld\n",ev);}
