#pragma once
// ゲーム（1.0.0）の al:: / rs:: / sead:: の姿勢・ベクトル関数の単精度移植。
// 足の矢印の深さは押し戻しのあと 20（通常当たりと支えの境目）ちょうどになり、
// 最後の桁の丸めで次のFの当たり方が変わるので、演算の順序もゲームに合わせる。
#include "jumpfire.hpp"
#include "kcol.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

namespace gm {
using V=kfrgeo::kc::V;
using kfrgeo::kc::sq; using kfrgeo::kc::dt; using kfrgeo::kc::sb;
using kfrgeo::kc::ad; using kfrgeo::kc::sc; using kfrgeo::kc::cr;
constexpr float kZero2=1.0000001e-06f, kRad=.017453292f;
struct Q{float x=0,y=0,z=0,w=1;};
struct M{float m[3][3];};
inline V fv(kfrgeo::Vec3 v){return {float(v.x),float(v.y),float(v.z)};}
inline kfrgeo::Vec3 dv(V v){return {v.x,v.y,v.z};}
inline Q fq(kfrjump::Orientation q){return {float(q.x),float(q.y),float(q.z),float(q.w)};}
inline kfrjump::Orientation dq(Q q){return {q.w,q.x,q.y,q.z};}
inline float len(V v){return std::sqrt(sq(v));}
inline V normalize(V v){const float l=len(v);if(!(l>0.f))return v;const float i=1.f/l;return {i*v.x,i*v.y,i*v.z};}
inline bool tryNormalizeOrZero(V& v){if(sq(v)<kZero2){v={};return false;}v=normalize(v);return true;}
inline V verticalizeVec(V n,V v){const float d=-dt(n,v);return {d*n.x+v.x,d*n.y+v.y,d*n.z+v.z};}
// v を軸 a（正弦込み）・余弦 c の quaternion で回す
inline V rotate(V v,V a,float c){
    const float x=v.x*c+(v.z*a.y-v.y*a.z),y=v.y*c+(v.x*a.z-v.z*a.x),z=v.z*c+(v.y*a.x-v.x*a.y);
    const float w=(-(v.x*a.x)-v.y*a.y)-v.z*a.z;
    return {(a.y*z+(c*x-a.z*y))-a.x*w,((a.z*x+c*y)-a.x*z)-a.y*w,(c*z+(a.x*y-a.y*x))-a.z*w};
}
inline V alongVectorNormalH(V v,V from,V to){ // 0x92444C
    V axis=cr(from,to);const float l2=axis.z*axis.z+axis.x*axis.x+axis.y*axis.y;
    if(!(kZero2<=l2)){const float d=dt(to,v);return {v.x-to.x*d,v.y-to.y*d,v.z-to.z*d};}
    const float d=dt(from,v),l=std::sqrt(l2);
    if(0.f<l)axis=sc(axis,1.f/l);
    v={v.x-from.x*d,v.y-from.y*d,v.z-from.z*d};
    const float ang=std::atan2(l,dt(from,to));
    return rotate(v,sc(axis,std::sin(ang*.5f)),std::cos(ang*.5f));
}
inline V turnVecToVecDegree(V a,V b,float deg){ // 0x92A888
    V axis=cr(a,b);const float d=dt(a,b);
    float c=1.f;V s{};
    const float l2=sq(axis);
    if(!(l2<kZero2)){ // 逆向き（d<0 かつ平行）は坂では起きないので省く
        axis=sc(axis,1.f/std::sqrt(l2));
        const float ang=std::acos(std::clamp(d,-1.f,1.f));
        const float half=ang*std::clamp((deg*kRad)/ang,0.f,1.f)*.5f;
        c=std::cos(half);s=sc(axis,std::sin(half));
    }
    return normalize(rotate(a,s,c));
}
inline V turnVecToVecCosOnPlane(V a,V b,V n,float cs){ // 0x92AF50 → turnVecToVecCos 0x92AC28
    const float db=dt(n,b);b={b.x-n.x*db,b.y-n.y*db,b.z-n.z*db};tryNormalizeOrZero(b);
    const V a0=a;const float da=dt(n,a);a={a.x-n.x*da,a.y-n.y*da,a.z-n.z*da};
    if(!tryNormalizeOrZero(a))a={-b.x,-b.y,-b.z};
    if(sq(b)<kZero2)return a0;
    const float d=dt(a,b);
    if(cs<d)return normalize(b);
    const float sn=std::sqrt(1.f-cs*cs);
    V p={b.x-a.x*d,b.y-a.y*d,b.z-a.z*d};const float p2=p.z*p.z+p.x*p.x+p.y*p.y;
    if(kZero2<=p2){
        p=sc(p,1.f/std::sqrt(p2));
        return normalize({sn*p.x+a.x*cs,sn*p.y+a.y*cs,sn*p.z+a.z*cs});
    }
    p=normalize(cr(a,n));return normalize({p.x*.02f+a.x,p.y*.02f+a.y,p.z*.02f+a.z}); // 真後ろ
}
inline void addVectorLimit(V& v,V a,float limit){ // 0x9242E0。長さ 0.001 未満の a は足さない
    const float l=len(a);if(!tryNormalizeOrZero(a))return;
    const float now=dt(a,v);
    if(now<limit){const float t=std::min(l,limit-now);v={v.x+a.x*t,v.y+a.y*t,v.z+a.z*t};}
}
inline V limitLength(V v,float limit){const float l=len(v);return l>limit?sc(v,limit/l):v;}
inline Q toQuat(const M& n){ // sead::Matrix34CalcCommon::toQuat
    const auto& m=n.m;const float t=m[0][0]+m[1][1]+m[2][2];Q q;
    if(t>0.f){float s=std::sqrt(t+1.f);q.w=s*.5f;s=.5f/s;
        q.x=(m[2][1]-m[1][2])*s;q.y=(m[0][2]-m[2][0])*s;q.z=(m[1][0]-m[0][1])*s;}
    else if(m[1][1]>m[0][0]&&m[2][2]<=m[1][1]){float s=std::sqrt(m[1][1]-(m[2][2]+m[0][0])+1.f);q.y=s*.5f;if(s!=0.f)s=.5f/s;
        q.w=(m[0][2]-m[2][0])*s;q.x=(m[1][0]+m[0][1])*s;q.z=(m[1][2]+m[2][1])*s;}
    else if(m[1][1]>m[0][0]||m[2][2]>m[0][0]){float s=std::sqrt(m[2][2]-(m[0][0]+m[1][1])+1.f);q.z=s*.5f;if(s!=0.f)s=.5f/s;
        q.w=(m[1][0]-m[0][1])*s;q.x=(m[2][0]+m[0][2])*s;q.y=(m[2][1]+m[1][2])*s;}
    else{float s=std::sqrt(m[0][0]-(m[1][1]+m[2][2])+1.f);q.x=s*.5f;if(s!=0.f)s=.5f/s;
        q.w=(m[2][1]-m[1][2])*s;q.y=(m[0][1]+m[1][0])*s;q.z=(m[0][2]+m[2][0])*s;}
    return q;
}
inline M toMtx(Q q){ // makeQT（ActorPoseKeeperTQSV::calcBaseMtx と findCollidePos は同じ式）
    const float x2=q.x+q.x,y2=q.y+q.y,z2=q.z+q.z,w2=q.w+q.w;
    const float yy=q.y*y2,xx=q.x*x2,zz=q.z*z2,xy=q.y*x2,xz=q.z*x2,yz=y2*q.z,zw=q.z*w2,xw=q.x*w2,yw=q.y*w2;
    return {{{(1.f-yy)-zz,xy-zw,xz+yw},{xy+zw,(1.f-xx)-zz,yz-xw},{xz-yw,yz+xw,(1.f-xx)-yy}}};
}
inline M fromAxes(V s,V u,V f){return {{{s.x,u.x,f.x},{s.y,u.y,f.y},{s.z,u.z,f.z}}};}
inline Q makeQuatUpFront(V up,V front){const V u=normalize(up),s=normalize(cr(up,front));return toQuat(fromAxes(s,u,cr(s,u)));}
inline Q makeQuatFrontUp(V front,V up){const V f=normalize(front),s=normalize(cr(up,f));return toQuat(fromAxes(s,cr(f,s),f));}
inline Q slerpQuat(Q a,Q b,float t){ // sead::QuatCalcCommon::slerpTo
    float d=std::clamp((a.x*b.x)+(a.y*b.y)+(a.z*b.z)+(a.w*b.w),-1.f,1.f);const bool neg=d<0.f;if(neg)d=-d;
    const float th=std::acos(d),sn=std::sin(th);float p,q;
    if(std::fabs(sn)<std::numeric_limits<float>::epsilon()){p=1.f-t;q=t;}
    else{const float k=th*t,inv=1.f/sn;p=inv*std::sin(th-k);q=inv*std::sin(k);}
    if(neg)q=-q;
    return {p*a.x+q*b.x,p*a.y+q*b.y,p*a.z+q*b.z,p*a.w+q*b.w};
}
inline Q normalizeQ(Q q){
    const float l=std::sqrt(((q.w*q.w+q.x*q.x)+q.y*q.y)+q.z*q.z);if(!(l>0.f))return q;
    const float i=1.f/l;return {i*q.x,i*q.y,i*q.z,i*q.w};
}
inline V quatUp(Q q){return {2.f*(q.x*q.y)-2.f*(q.w*q.z),1.f-2.f*(q.x*q.x)-2.f*(q.z*q.z),2.f*(q.y*q.z)+2.f*(q.x*q.w)};}
inline V frontDir(Q q){const M m=toMtx(q);return {m.m[0][2],m.m[1][2],m.m[2][2]};} // al::calcFrontDir
// rs::slerpUpFront 0x55CDA8（重力は (0,-1,0)、傾きの上限 45°）
inline Q slerpUpFront(Q cur,V up,V front,float rate){
    const V goalUp=turnVecToVecDegree({0,1,0},up,45.f);
    const V orthUp=quatUp(makeQuatFrontUp(front,up));
    V f=alongVectorNormalH(front,orthUp,goalUp);
    if(!tryNormalizeOrZero(f))return cur; // 前が真上・真下を向くとき。転がりでは起きない
    return makeQuatUpFront(quatUp(slerpQuat(cur,makeQuatUpFront(goalUp,f),rate)),f);
}
} // namespace gm
