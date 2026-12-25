// 環境変数 FREE=1 なら置き換えずに通しで計算する。
// 1Fごとの差: 毎F、位置・速度・向きを実測に置き換えてから1F進め、次のFの実測と比べる
#include "motion.hpp"
#include <cstdio>
#include <cmath>
#include <vector>
#include <cstdlib>
using namespace kfr;using motion::State;
struct L{int f,zl,y,b,sh;double a;int ok;double x,yy,z,vx,vy,vz,ang;};
int main(int c,char**v){auto m=kfrgeo::Mesh::load(v[1],getenv("ALL")?kfrgeo::MiniFloor::AllInclines:kfrgeo::MiniFloor::SteepOnly);motion::Profile pr;pr.position={6100,400,13500};pr.facing=pr.normal_up_world_deg=199.17098999;auto s=motion::initial(pr);input::Pad pv{};bool prevok=false;double lastang=1e9;L q;
 while(scanf("%d %d %d %d %d %lf %d %lf %lf %lf %lf %lf %lf %lf",&q.f,&q.zl,&q.y,&q.b,&q.sh,&q.a,&q.ok,&q.x,&q.yy,&q.z,&q.vx,&q.vy,&q.vz,&q.ang)==14){
  input::Pad p;p.mode=input::StickMode::Absolute;p.zl=q.zl;p.y=q.y;p.b=q.b;p.shake=q.sh;input::set_polar(p,1.,q.a);auto o=s;motion::step(s,m,p,pv,pr);pv=p;
  if(q.ok){auto n=s.contacts.normal;auto hd=[](double x,double z){double a=std::atan2(x,z)*57.29577951;return a<0?a+360:a;};
   if(prevok)printf("%d %s sh%d fl%d>%d 傾き%.0f 位置差%.5f,%.5f,%.5f 速さ %.5f/%.5f 進行 %.5f/%.5f vy %.5f/%.5f 顔 %.3f/%.3f tier%d\n",q.f-297,motion::state_name(s),q.sh,o.contacts.floor,s.contacts.floor,std::acos(std::min(1.,n.y))*57.3,s.p.x-q.x,s.p.y-q.yy,s.p.z-q.z,std::hypot(s.v.x,s.v.z),std::hypot(q.vx,q.vz),hd(s.v.x,s.v.z),hd(q.vx,q.vz),s.v.y,q.vy,s.facing,q.ang,s.roll_tier);
   // 向き(ang)は比べるだけで置き換えない: ang は姿勢の前方向の方位と一致しない量（傾いている間は最大0.3度ほど違う）で、
   // これで姿勢を回すと足の矢印の位置がずれ、深さ20の境目の当たりが変わって位置に数uの偽の差が出る。
   // ang が前のFとまったく同じFは、速度も更新前の値を読んだ記録（o0.in では90F目）とみなして速度を置き換えない。
   const bool stale=prevok&&q.ang==lastang;lastang=q.ang;
   if(!getenv("FREE")){s.p={q.x,q.yy,q.z};if(!stale)s.v={q.vx,q.vy,q.vz};}}
  prevok=q.ok;}
}
