#include "motion.hpp"
#include <cmath>
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <map>
using namespace kfr;
using namespace motion;
struct Trial{State s; input::Pad last; double lo=100,hi=0,near=1000;};
struct Row{double score=-1e9;int a,b,j,k,l;Trial t;};
int main(int argc,char**argv){
 if(argc<4)return 1;
 const auto mesh=kfrgeo::Mesh::load(argv[1],kfrgeo::MiniFloor::AllInclines);
 int id=std::stoi(argv[3]),x=542+id%4;
 Trial root;
 auto&s=root.s;
 std::ifstream in(argv[2]);double jf,w;
 for(int z=0;z<=id/4;z++)if(!(in>>jf>>w>>s.p.x>>s.p.y>>s.p.z>>s.v.x>>s.v.y>>s.v.z>>s.facing))return 2;
 s.frame=527;s.phase=Phase::Rolling;s.contacts.floor=s.grounded=s.rolling_hop=true;s.contacts.consecutive=4;
 s.pose=kfrjump::upFacingPose({0,1,0},s.facing);
 root.last.mode=input::StickMode::Absolute;root.last.y=root.last.x=root.last.zl=true;
 Profile prof{};
 auto run=[&](Trial t,int f1,int f2,int a,int j,int k,int l){
 input::Pad u;u.mode=input::StickMode::Absolute;u.zl=true;input::set_polar(u,1,a);
 for(int f=f1;f<=f2;f++){
 u.y=f<=x;u.x=f==x;u.shake=f==x+1||f==j||f==j+7||f==k||f==k+7||f==l||(f==l+7&&f<=608);
 step(t.s,mesh,u,t.last,prof);t.last=u;
 double v=hypot(t.s.v.x,t.s.v.z);t.lo=std::min(t.lo,v);t.hi=std::max(t.hi,v);
 if(f>=560&&f<590)t.near=std::min(t.near,hypot(t.s.p.x-8270,t.s.p.z-795));
 }return t;};
 int n=0,pass=0,low=0,high=0;
 std::map<int,Row> best;
 for(int a=90;a<=248;a+=2)for(int j=x+14;j<=x+18;j++){
 auto s1=run(root,528,570,a,j,0,0);
 for(int b=90;b<=240;b+=10)for(int k=j+15;k<=j+21;k++){
 auto s2=run(s1,571,k+14,b,j,k,0);
 for(int l=k+15;l<=k+22;l++){
 auto t=run(s2,k+15,614,b,j,k,l);n++;
 bool ok=t.lo>=28&&t.hi>=32;pass+=ok;low+=t.lo>=28;high+=t.hi>=32;
 auto p=t.s.p; double d=hypot(p.x-6190,p.z+755);
 auto save=[&](int key,double val){auto&r=best[key];if(val>r.score)r={val,a,b,j,k,l,t};};
 save(0,t.hi);save(1,t.lo);
 if(t.near>=150&&p.y>990&&p.y<1080){
 save(2,-d);save(3,t.hi);save(4,t.lo);
 if(ok)save(5,-d);
 int bin=10+a/10;
 save(bin,-d-100*std::max(0.,28-t.lo)-40*std::max(0.,32-t.hi));
 if(t.hi>=32)save(30+a/10,t.lo-d/1000);
 if(t.lo>=28)save(60+a/10,t.hi-d/100);
 }
 if(argc>4&&n>=16)goto done;
 }}}
 done:
 printf("count %d %d %d %d %d\n",id,n,pass,low,high);
 for(auto &[key,r]:best){auto&t=r.t;auto p=t.s.p;printf("%d %d %.1f %.0f %d %d %d %d %d %d %.6f %.6f %.2f %.2f %.2f %.2f %.2f\n",id,key,jf,w,x,r.a,r.b,r.j,r.k,r.l,t.lo,t.hi,p.x,p.y,p.z,t.near,hypot(p.x-6190,p.z+755));}
}
