#pragma once
// ゲームの当たり判定（KCL の段）の移植。単精度。
//   al::KCollisionServer::KCHitSphere / KCHitSphereForPlayer (1.0.0 0x853098、計算は同じ)
//   al::KCollisionServer::KCHitArrow (0x853D20)
//   alKCollisionFunc::calcSphereHitPos (0x8518B4)
//   al::KCollisionServer::calcPosLocal
// 引数の座標はすべて KCL ローカル（prism の頂点と同じ座標系）。部品の scale は 1。
#include "geom.hpp"

namespace kfrgeo::kc {
using V=detail::F3;
using detail::Prism;
inline float sq(V a){return a.x*a.x+a.y*a.y+a.z*a.z;}
inline float dt(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V sb(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline V ad(V a,V b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline V sc(V a,float s){return {a.x*s,a.y*s,a.z*s};}
inline V cr(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
// KCL header の thickness。面の当たりは「めり込み <= thickness」のときだけ成立する。
// Lost（ClashWorldHomeGround000）の 5 model はすべて 40。cache には入っていないので定数。
constexpr float kThickness=40.f;
// 当たった場所: 0 なし / 1 面 / 2,3,4 辺 e1,e2,e3 / 5 角12 / 6 角23 / 7 角31
inline int hitSphere(const Prism& p,V c,float r,float& depth){
    const V o=sb(c,p.base);
    const float a=dt(o,p.e1);if(r<=a)return 0;
    const float b=dt(o,p.e2);if(r<=b)return 0;
    const float d=dt(o,p.e3)-p.len;if(r<=d)return 0;
    const float h=dt(o,p.n);
    depth=r-h;if(depth<0.f)return 0;
    // 一番外に出ている辺 x と、その次 y。
    const V *nx,*ny;float x,y;int edge,corner;
    if(b<a&&d<a){        // e1 が最大
        nx=&p.e1;x=a;edge=2;
        if(b<=d){ny=&p.e3;y=d;corner=7;}else{ny=&p.e2;y=b;corner=5;}
    }else if(!(b<a)&&d<b){ // e2 が最大
        nx=&p.e2;x=b;edge=3;
        if(d<=a){ny=&p.e1;y=a;corner=5;}else{ny=&p.e3;y=d;corner=6;}
    }else{               // e3 が最大
        nx=&p.e3;x=d;edge=4;
        if(a<=b){ny=&p.e2;y=b;corner=6;}else{ny=&p.e1;y=a;corner=7;}
    }
    if(x<=0.f)return depth<=kThickness?1:0;
    const float cs=dt(*nx,*ny);
    float rest;int loc;
    if(y<x*cs){
        if(h<x)return 0;
        rest=r*r-x*x;loc=edge;
    }else{
        const float t=(x*cs-y)/(cs*cs-1.f),s=x-cs*t;
        const V q=ad(sc(*ny,t),sc(*nx,s));
        const float l2=sq(q),l=std::sqrt(l2);
        if(!(l<r)||!(l*.707106f<=h))return 0;
        rest=r*r-l2;loc=corner;
    }
    depth=std::sqrt(rest)-h;
    return depth>=0.f?loc:0;
}
// 矢印: start から delta。rate は当たった所までの割合。
inline bool hitArrow(const Prism& p,V start,V delta,float& rate){
    const V o=sb(start,p.base);
    const float h=dt(o,p.n);if(!(0.f<h))return false;
    const float g=dt(p.n,delta);if(!(h+g<=0.f))return false;
    const float t=h/-g;
    const V q=ad(o,sc(delta,t));
    if(!(dt(q,p.e1)<=.01f)||!(dt(q,p.e2)<=.01f)||!(dt(q,p.e3)<=p.len+.01f))return false;
    rate=t;return true;
}
inline V vertex(const Prism& p,int i){
    if(!i)return p.base;
    const V k=i==1?cr(p.n,p.e2):cr(p.e1,p.n);
    return ad(p.base,sc(k,p.len/std::max(dt(k,p.e3),1.1920929e-07f)));
}
inline V sphereHitPos(const Prism& p,V c,int loc){
    if(loc>=5)return vertex(p,loc-5);
    V out=sb(c,sc(p.n,dt(sb(c,p.base),p.n)));
    if(loc==1)return out;
    const V& e=loc==2?p.e1:loc==3?p.e2:p.e3;
    return sb(out,sc(e,dt(sb(c,loc==4?vertex(p,1):p.base),e)));
}
} // namespace kfrgeo::kc
