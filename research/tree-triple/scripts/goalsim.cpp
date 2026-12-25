// 最後の壁(奥, z=3995)の踏切 → CT → Dive → upwarp → 着地Roll → Roll Boost → ゴール
#include "search_lib.inc"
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
#ifndef NOMAIN
int main(int c,char**v){auto m=kfrgeo::Mesh::load(v[1]);pr.position={6100,400,13500};pr.facing=pr.normal_up_world_deg=199.17;for(int j=0;j<3;j++)m.rotateLeaf(j,0);m.setPrev();
 GoalP p;p.b1=atoi(v[2]);p.b2=atoi(v[3]);p.d=atof(v[4]);p.g=atof(v[5]);if(c>6)p.c4=atof(v[6]);if(c>7)p.f1=atof(v[7]);if(c>8)p.c1=atof(v[8]);GoalR r=gsim(m,p,true);printf("成功%d upwarp+%d 着地Roll+%d ゴール+%d (%.2f) Diveの向き%.1f 最短%.0f\n",r.ok,r.up,r.land,r.goal,r.frac,r.ang,r.near);}
#endif
