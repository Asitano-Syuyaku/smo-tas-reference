// 最後の壁キック → CT → Dive → 高さ7200の床へupwarp。 last kcl check / last kcl 壁(0=奥3995 1=手前3805) 乱数 秒
#include "search_lib.inc"
#include <map>
static input::Pad pd(double a,bool y=false,bool zl=false){input::Pad w{};w.mode=input::StickMode::Absolute;w.y=y;w.zl=zl;input::set_polar(w,1.,std::fmod(a-90+720,360.));return w;}
struct L{int f=0;double y=0,px=0,pz=0,u=0,ang=0;bool ok=false;};
// t: 踏切からCTまでのF  w: CTからDiveまで(9以上)  a: CTの向き b: CT中のスティック e: Dive中のスティック
static L sim(const kfrgeo::Mesh&m,double x,double z0,int sg,double y0,int t,int w,double a,double c1,double c2,double b,double e,bool pr_=false){L r;State s=motion::initial(pr);double f=sg>0?0:180;
 s.p={x,y0,z0};s.facing=f;s.pose=kfrjump::yawPose(f);s.contacts={};s.cappy.active=false;s.cappy.catch_timer=0;s.phase=Phase::Jump;s.phase_age=1;s.air_steps=1;s.jump_stage=1;s.countable=false;s.extend=false;s.chain=0;s.axis={0,0,double(sg)};s.cap=14;s.jump_buffer=0;
 double vy=22.05;for(int i=0;i<t;i++){s.p.z+=sg*8.6;s.p.y+=vy;vy-=.95;if(s.p.z>3995||s.p.z<3805)return r;}s.v={0,vy+1.5,sg*8.6};int F=t;
 input::Pad pv{};auto st=[&](input::Pad q){motion::step(s,m,q,pv,pr);pv=q;F++;if(pr_)printf("  +%d (%.1f %.2f %.1f) h%.1f vy%.2f %.1f %s\n",F,s.p.x,s.p.y,s.p.z,std::hypot(s.v.x,s.v.z),s.v.y,s.facing,motion::state_name(s));};
 st(pd(a,true));if(s.phase!=Phase::SpinCap)return r;for(int i=1;i<w;i++)st(pd(i==1?c1:i==2?c2:b));st(pd(b,false,true));if(s.phase!=Phase::HipDrop)return r;st(pd(b,true));if(s.phase!=Phase::HeadSlid)return r;s.cappy.active=false;
 for(int i=0;i<26;i++){const double y=s.p.y;if(s.contacts.wall&&s.p.y+65>7200)s.contacts.wall=false; /* 縁に触れただけなら跳ね返らない(動画 n544-545) */ st(pd(e));s.cappy.active=false;
  if(s.phase==Phase::DamageLi)return r;
  if(s.p.y>7192&&s.contacts.floor){r.ok=true;r.f=F;r.y=s.p.y;r.px=s.p.x;r.pz=s.p.z;r.u=s.p.y-y-s.v.y;r.ang=s.facing;return r;}
  if(s.v.y<-12)return r;}
 return r;}
static int Y0=6824;
static double DV=55; // Diveの向き
static double cost(const L&r){ // Diveの向きのまま進み、ゴール(-2750,4550)の約355手前(動画 n571 から)に入るまで
 const double dx=-2750-r.px,dz=4550-r.pz,k=r.ang*.0174532925,al=dx*std::sin(k)+dz*std::cos(k),pe=std::abs(dx*std::cos(k)-dz*std::sin(k));if(pe>300)return 1e3;return r.f+(al-std::sqrt(355.*355-pe*pe))/24.5;}

int main(int c,char**v){auto m=kfrgeo::Mesh::load(v[1]);pr.position={6100,400,13500};pr.facing=pr.normal_up_world_deg=199.17;for(int j=0;j<3;j++)m.rotateLeaf(j,0);m.setPrev();
 const double X=atof(v[2]),Y=atof(v[3]);
 if(c>8){L r=sim(m,X,3995,-1,Y,atoi(v[4]),atoi(v[5]),atof(v[6]),atof(v[7]),atof(v[8]),atof(v[9]),atof(v[10]),true);printf("%d u%.1f 費用%.2f\n",r.ok,r.u,cost(r));return 0;}
 std::mt19937 g(atoi(v[4]));double sec=atof(v[5]);std::uniform_real_distribution<double> U;std::normal_distribution<double> N;auto t0=std::chrono::steady_clock::now();
 struct S{double c=1e9;double p[5];int t,w;L r;};std::map<int,S> best;
 while(std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count()<sec){S q;q.t=1+int(U(g)*8);q.w=9+int(U(g)*2);q.p[0]=55+N(g)*8;q.p[1]=q.p[2]=q.p[3]=q.p[0]+N(g)*5;q.p[4]=q.p[0]+N(g)*20;
  if(!best.empty()&&U(g)<.7){auto it=best.begin();std::advance(it,int(U(g)*best.size()));q=it->second;double z=std::pow(10,-U(g)*2);for(int i=0;i<5;i++)if(U(g)<.5)q.p[i]+=N(g)*8*z;if(U(g)<.2)q.w=9+int(U(g)*2);q.p[1]=q.p[2]=q.p[3];}
  // 縁との誤差に強い候補だけ残す: 高さと位置を少しずらしても乗れる
  auto run=[&](double dx,double dy){return sim(m,X+dx,3995,-1,Y+dy,q.t,q.w,q.p[0],q.p[1],q.p[2],q.p[3],q.p[4]);};
  q.r=run(0,0);if(!q.r.ok)continue;q.c=cost(q.r);auto it=best.find(q.t);if(it!=best.end()&&q.c>=it->second.c)continue;if(!run(3,0).ok||!run(-3,0).ok||!run(0,-1.5).ok)continue;best[q.t]=q;}
 for(auto&[k,q]:best)printf("%.2f 着地+%d CTまで%d Diveまで%d | %.1f %.1f %.1f %.1f %.1f | u%.1f 着地(%.0f,%.0f) 進む向き%.1f\n",q.c,q.r.f,q.t,q.w,q.p[0],q.p[1],q.p[2],q.p[3],q.p[4],q.r.u,q.r.px,q.r.pz,q.r.ang);}
