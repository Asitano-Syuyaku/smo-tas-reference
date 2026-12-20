#include "jumpfire.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <optional>

namespace kfrjump {
namespace {
constexpr double pi=3.14159265358979323846;
constexpr double cos_floor=0.3420201433256687; // 70 degrees
constexpr float foot_margin=20.0f, leg_len=60.0f;
inline double dp(Vec a,Vec b) {return a.x*b.x+a.y*b.y+a.z*b.z;}
inline double mag(Vec v){return std::sqrt(dp(v,v));}
inline Vec qf(Vec v){return {float(v.x),float(v.y),float(v.z)};}
inline Vec mul(Vec a,double s){return {a.x*s,a.y*s,a.z*s};}
inline Vec add(Vec a,Vec b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline Vec sub(Vec a,Vec b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline Vec prod(Vec a,Vec b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline Vec norm(Vec v){double d=mag(v); return d>1e-12?mul(v,1/d):Vec{};}
Orientation normalQ(Orientation a){double inv=1/std::sqrt(a.w*a.w+a.x*a.x+a.y*a.y+a.z*a.z);return {a.w*inv,a.x*inv,a.y*inv,a.z*inv};}
Orientation qinterp(Orientation a,Orientation b,double t){
    double d=a.w*b.w+a.x*b.x+a.y*b.y+a.z*b.z;
    if(d<0){d=-d; b={-b.w,-b.x,-b.y,-b.z};}
    double x=1-t,y=t;
    if(d<0.9995){double theta=std::acos(std::clamp(d,0.0,1.0)), denom=std::sin(theta);
        x=std::sin(x*theta)/denom;y=std::sin(y*theta)/denom;}
    return normalQ({x*a.w+y*b.w,x*a.x+y*b.x,x*a.y+y*b.y,x*a.z+y*b.z});
}
Vec rotate(Orientation q,Vec v){
    Vec a{q.x,q.y,q.z}, u=mul(prod(a,v),2.);
    return qf(add(v,add(mul(u,q.w),prod(a,u))));
}
void mergePush(Vec v,Vec& lo,Vec& hi) {
    lo={std::min(lo.x,v.x),std::min(lo.y,v.y),std::min(lo.z,v.z)};
    hi={std::max(hi.x,v.x),std::max(hi.y,v.y),std::max(hi.z,v.z)};
}
struct Slots{
    int prior_contacts=0;
    std::array<std::optional<kfrgeo::Hit>,3> hit{};
    std::array<double,3> depth{{-1.,-1.,-1.}};
};
bool nearDirection(Vec a,Vec b){
    Vec c=prod(a,b); // al::isNearDirection -> isParallelDirection, not a dot-product threshold.
    return dp(a,b)>=0. && std::abs(c.x)<=.01 && std::abs(c.y)<=.01 && std::abs(c.z)<=.01;
}
struct Sample{
    bool regular=false, floor=false, lateral_block=false;
    Vec push{},normal{},single_normal{};
    double record_depth=-1;
    std::uint32_t face=0,object=0;
};
Sample atPose(const kfrgeo::Mesh& mesh, Vec p, Orientation pose,Form form, Diagnostics& diag,Slots& slots) {
    ++diag.samples;
    Sample out{};
    // LegFront, LegLeft, LegRight; margin and range from PlayerColliderHakoniwa::init.
    static const std::array<Vec,3> a{{{0,40,30},{25.98076211353316,40,-15},{-25.98076211353316,40,-15}}};
    std::array<std::optional<kfrgeo::Hit>,3> h{};
    std::array<double,3> depths{};
    Vec up=norm(rotate(pose,{0,1,0}));
    Vec delta=rotate(pose,{0,-leg_len,0});
    double ysum=0;int supportN=0;
    Vec avg{},lo{},hi{};
    // A regular sphere/leg result is required before ANY support-only result
    // for this interpolation point is passed to calcGroundArrowAverage.
    std::array<std::vector<kfrgeo::SphereHit>,2> sh;
    for(int k=0;k<(form==Form::Mini?1:2);++k){
        const double height=k?105:(form==Form::Mini?55:65);
        sh[k]=mesh.sphere(qf(add(p,rotate(pose,{0,height,0}))),55.,
                          form==Form::Mini?std::optional{cos_floor}:std::nullopt);
        if(!sh[k].empty())out.regular=true;
    }
    for(int i=0;i<3;i++){
        auto r=mesh.arrow(qf(add(p,rotate(pose,a[i]))),delta);
        if(!r)continue;
        const float length=form==Form::Mini ? leg_len : std::sqrt((float(delta.x)*float(delta.x)+float(delta.y)*float(delta.y))+float(delta.z)*float(delta.z));
        float depth=(1.f-r->arrow_fraction)*length;
        // Inferred contact skin at a previously supported sweep origin only.
        if(form==Form::Normal && slots.prior_contacts && diag.samples==1 &&
           r->normal.y>=cos_floor && depth>foot_margin-.001f)
            depth=std::max(depth,foot_margin);
        if(regularLeg(depth))out.regular=true;
        if(r->normal.y<cos_floor)continue;
        h[i]=r; depths[i]=depth;
        diag.max_arrow_depth=std::max(diag.max_arrow_depth,double(depth));
        if(!regularLeg(depth)){++diag.support_legs;}
        else{++diag.regular_legs;out.floor=true;
            if(depth>out.record_depth){out.record_depth=depth;out.face=r->face;out.object=r->object;out.single_normal=r->normal;}}
    }
    if(!out.regular) return out;
    for(int i=0;i<3;++i)if(h[i]&&slots.depth[i]<depths[i]){
        slots.hit[i]=h[i];slots.depth[i]=depths[i];
    }
    for(int i=0;i<3;++i)if(slots.hit[i]){
        auto const& r=*slots.hit[i];
        bool distinct=true;
        for(int j=0;j<i;++j)if(slots.hit[j]&&nearDirection(r.normal,slots.hit[j]->normal)){distinct=false;break;}
        if(distinct)avg=add(avg,r.normal);
        if(regularLeg(float(slots.depth[i]))){ysum+=r.point.y;++supportN;}
    }
    avg=norm(avg);out.normal=avg;
    for(int i=0;i<3;i++) if(h[i] && regularLeg(float(depths[i]))){
        double amt=std::max(0.,(depths[i]-foot_margin)*dp(up,avg));
        mergePush(mul(avg,amt),lo,hi);
    }
    for(int k=0;k<(form==Form::Mini?1:2);k++) {
        const double height=k?105:(form==Form::Mini?55:65);
        Vec center=qf(add(p,rotate(pose,{0,height,0})));
        for(const auto& r:sh[k]){
            ++diag.sphere_contacts;
            // The game's sphere callback sets a regular hit even when its
            // result is ignored as a ground support in calcResultVecSphere.
            out.regular=true;
            if(r.normal.y>=cos_floor){
                const double dx=r.point.x-center.x,dz=r.point.z-center.z;
                const bool supports=k==0 && (dx*dx+dz*dz<=14.5*14.5 ||
                       (supportN && r.point.y<=ysum/supportN+25.));
                // PlayerCollider::calcResultVecSphere → SphereHitInfo::calcFixVectorNormal
                if(supports){mergePush(mul(r.normal,r.depth),lo,hi);
                    if(!out.floor||r.depth>out.record_depth){
                        out.face=r.face;out.object=r.object;out.record_depth=r.depth;
                        out.single_normal=r.normal;
                        if(mag(avg)<.5)out.normal=r.normal;
                    }
                    out.floor=true;
                }else if(!supportN||r.point.y>ysum/supportN+2.5){
                    out.lateral_block=true;
                    mergePush({r.push.x,0,r.push.z},lo,hi);
                }
            }else if(r.normal.y<=-cos_floor) mergePush(r.push,lo,hi);
            else{
                Vec rv=norm(r.push);bool face=dp(rv,r.normal)>.99999;
                // At a platform lip the closest point on the vertical side
                // can be the same edge already supported by the top face.
                // Avoid a second, sideways response to that shared edge.
                if(!face && supportN && rv.y>=cos_floor &&
                   std::any_of(sh[k].begin(),sh[k].end(),[&](const auto& top){
                       return top.object==r.object && top.normal.y>=cos_floor &&
                              mag(sub(top.point,r.point))<.01 &&
                              std::any_of(slots.hit.begin(),slots.hit.end(),[&](const auto& leg){
                                  return leg && leg->object==top.object && leg->face==top.face;
                              });
                   })) continue;
                out.lateral_block=true;
                mergePush(face?r.push:Vec{r.push.x,0,r.push.z},lo,hi);
            }
        }
    }
    out.push=qf(add(lo,hi));
    return out;
}
}
Orientation yawPose(double yaw){double a=yaw*pi/360.;return {std::cos(a),0,std::sin(a),0};}
Orientation upFacingPose(Vec up,double yaw){
    // Align the upright world plane to up, then apply world-heading yaw in
    // that tilted basis. For authoritative full quaternions use sweep directly.
    up=norm(up);if(mag(up)<.5) return yawPose(yaw);
    Orientation tilt=up.y<-.9999999?Orientation{0,1,0,0}:normalQ({1.+up.y,up.z,0.,-up.x});
    Orientation y=yawPose(yaw);
    return normalQ({tilt.w*y.w-tilt.y*y.y,tilt.x*y.w-tilt.z*y.y,
                    tilt.y*y.w+tilt.w*y.y,tilt.z*y.w+tilt.x*y.y});
}
Vec poseUp(Orientation q){return norm(rotate(normalQ(q),{0,1,0}));}
Vec poseFront(Orientation q){return norm(rotate(normalQ(q),{0,0,1}));}
namespace {
Orientation basis(Vec up,Vec front){
    up=norm(up);front=norm(sub(front,mul(up,dp(front,up))));
    if(mag(front)<.5)front=norm(prod(up,std::abs(up.x)<.9?Vec{1,0,0}:Vec{0,0,1}));
    Vec right=norm(prod(up,front));
    // World-from-body column basis (right, up, front).
    double trace=right.x+up.y+front.z;
    if(trace>0.){double s=std::sqrt(1+trace)*2.;
        return normalQ({s*.25,(up.z-front.y)/s,(front.x-right.z)/s,(right.y-up.x)/s});}
    if(right.x>=up.y&&right.x>=front.z){double s=std::sqrt(1+right.x-up.y-front.z)*2.;
        return normalQ({(up.z-front.y)/s,s*.25,(up.x+right.y)/s,(front.x+right.z)/s});}
    if(up.y>=front.z){double s=std::sqrt(1+up.y-right.x-front.z)*2.;
        return normalQ({(front.x-right.z)/s,(up.x+right.y)/s,s*.25,(front.y+up.z)/s});}
    double s=std::sqrt(1+front.z-right.x-up.y)*2.;
    return normalQ({(right.y-up.x)/s,(right.z+front.x)/s,(up.z+front.y)/s,s*.25});
}
}
Orientation projectedHeadingPose(Vec up,double yaw){
    up=norm(up);if(std::abs(up.y)<1e-8)return upFacingPose(up,yaw);
    Vec f=poseFront(yawPose(yaw));f.y=-(up.x*f.x+up.z*f.z)/up.y;
    return basis(up,f);
}
Orientation airPose(Orientation q,double yaw,double rate){
    Orientation target=yawPose(yaw);
    return basis(poseUp(qinterp(normalQ(q),target,std::clamp(rate,0.,1.))),poseFront(target));
}
bool lands(const ContactState& c,Vec v,bool forceRun){
    if(!c.floor|| (forceRun&&v.y>=0.))return false;
    const float x=float(v.x),y=float(v.y),z=float(v.z);
    const float d2=(x*x+y*y)+z*z;
    // al::tryNormalizeOrZero uses isNearZero(vec, .001f) first.
    if(d2<.001f*.001f)return true;
    const float inv=1.f/std::sqrt(d2);
    const float d=((x*inv)*float(c.normal.x)+(y*inv)*float(c.normal.y))+(z*inv)*float(c.normal.z);
    return d<.001f;
}
Vec oldGroundNormal(const ContactState& c){return c.floor&&c.consecutive>=2?c.normal:Vec{0.,1.,0.};}
namespace {
Vec sweepSegment(const kfrgeo::Mesh& mesh, Vec start,Vec req,Orientation a,Orientation b,
                 Form form,float stride,bool skip0,Step& out,double& rawDepth,Orientation& poseOut,Slots& slots){
    start=qf(start); req=qf(req);
    Vec from=start,target=qf(add(start,req)),pos=from,prevDirection{};
    a=normalQ(a);b=normalQ(b);
    for(unsigned iter=0;iter<=100;iter++){
        Vec move=qf(sub(target,from));
        float len=std::sqrt((float(move.x)*float(move.x)+float(move.y)*float(move.y))+float(move.z)*float(move.z));
        float increment=len>0?stride/len:1.f;
        float t=skip0?std::min(increment,1.f):0.f;
        bool retry=false;
        for(;;){
            pos=qf(add(from,mul(move,t)));
            const auto q=qinterp(a,b,t);poseOut=q;
            Sample hit=atPose(mesh,pos,q,form,out.diagnostics,slots);
            if(hit.regular){
                out.contact.lateral_block |= hit.lateral_block;
                if(hit.floor && hit.record_depth>rawDepth){
                    out.contact.floor=true;out.contact.normal=hit.single_normal;out.contact.face=hit.face;
                    out.contact.object=hit.object;rawDepth=hit.record_depth;
                }
                if(out.contact.floor&&mag(hit.normal)>.5)out.contact.normal=hit.normal;
                Vec before=pos;pos=qf(add(pos,hit.push));
                if(t>=1.) break;
                Vec remain=qf(mul(move,1.-t));
                double l=mag(hit.push); Vec dir{};
                // A resting contact can constrain inward travel without penetration.
                // Drop this approximation on first contact and abrupt reversals.
                if(form==Form::Normal && slots.prior_contacts>=2 && t==0 && hit.floor &&
                   l<1e-7 && dp(poseFront(a),poseFront(b))>0.){
                    double inward=dp(hit.normal,remain);
                    if(inward<0){
                        remain=qf(sub(remain,mul(hit.normal,inward)));
                        ++out.diagnostics.projected_moves;
                    }
                }
                if(l>(form==Form::Mini ? .0001 : 1e-7)){
                    dir=mul(hit.push,1./l);
                    double inward=dp(dir,remain);
                    if(inward<0) ++out.diagnostics.projected_moves;
                    remain=qf(sub(remain,mul(dir,inward<0?inward:std::min(inward,l))));
                }
                if(dp(req,remain)<-.001 ||(mag(remain)<.001&&dp(dir,prevDirection)<0)) break;
                // Restart BEFORE the push and skip its first pose; the
                // displacement of the push itself is part of the next sweep.
                from=before;target=qf(add(pos,remain));a=q;skip0=true;
                prevDirection=dir;retry=true;break;
            }
            if(t>=1.)break;
            t=std::min(1.f,t+increment);
        }
        if(!retry)break;
        if(iter==100)out.diagnostics.iteration_limit=true;
    }
    return pos;
}
}
Step sweepShifted(const kfrgeo::Mesh& mesh,Vec old,Vec start,Vec req,Orientation a,Orientation b,
                  const ContactState& previous,Form form){
    old=qf(old);start=qf(start);req=qf(req);
    Step out{};Slots slots{previous.consecutive};double rawDepth=-1.;Orientation q=a;Vec delta=qf(sub(start,old));
    // On static geometry the platform translation is zero.
    bool pre=mag(delta)>=.001;
    Vec from=pre?sweepSegment(mesh,old,delta,a,b,form,29.7f,false,out,rawDepth,q,slots):old;
    out.diagnostics.prepass=pre;
    out.position=sweepSegment(mesh,from,req,q,b,form,30.f,pre,out,rawDepth,q,slots);
    out.correction=sub(out.position,add(start,req));
    out.contact.consecutive=out.contact.floor?std::min(previous.consecutive+1,100000):0;
    return out;
}
Step sweep(const kfrgeo::Mesh& mesh,Vec p,Vec v,Orientation a,Orientation b,const ContactState& c,Form f){
    return sweepShifted(mesh,p,p,v,a,b,c,f);
}
Step sweep(const kfrgeo::Mesh& mesh,Vec p,Vec v,double prev,double now,const ContactState& c,Form form){
    return sweep(mesh,p,v,yawPose(prev),yawPose(now),c,form);
}
} // namespace kfrjump
