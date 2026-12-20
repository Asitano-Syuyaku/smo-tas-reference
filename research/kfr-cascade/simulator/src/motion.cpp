#include "motion.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace kfr::motion {
namespace {
using namespace std;
constexpr double pi=3.14159265358979323846;
const Vec up{0,1,0};
double cs(double x,double a,double b){return std::max(a,std::min(x,b));}
double normdeg(double a){a=std::fmod(a,360.);return a<0?a+360.:a;}
double diff(double a,double b){return std::remainder(a-b,360.);}
Vec axis(double a){a*=pi/180.;return {sin(a),0,cos(a)};}
double yaw(Vec a){return normdeg(atan2(a.x,a.z)*180./pi);}
Vec hv(Vec a){return {a.x,0,a.z};}
double mag(Vec v){return sqrt(kfrgeo::dot(v,v));}
Vec unit(Vec a){double l=mag(a);return l>1.e-8?a/l:Vec{};}
Vec proj(Vec a,Vec n){return a-n*kfrgeo::dot(a,n);}
Vec lim(Vec a,double l){double m=mag(a);return (m>l && m>0.)? a*(l/m):a;}
Vec along(Vec v,Vec a,Vec b){
    // al::alongVectorNormalH discards old-normal velocity and rotates between frames.
    v=proj(v,a);Vec k=kfrgeo::cross(a,b);double d=kfrgeo::dot(a,b);
    if(d < -0.9999) return proj(v,b);
    return v+kfrgeo::cross(k,v)+kfrgeo::cross(k,kfrgeo::cross(k,v))/(1.+d);
}
using Q=kfrjump::Orientation;
Q uq(Q q){double l=std::sqrt(q.w*q.w+q.x*q.x+q.y*q.y+q.z*q.z);return {q.w/l,q.x/l,q.y/l,q.z/l};}
Vec apply(Q q,Vec v){Vec a{q.x,q.y,q.z};Vec t=kfrgeo::cross(a,v)*2.;return v+t*q.w+kfrgeo::cross(a,t);}
Q pose(Vec upDir,Vec frontDir) {
    const Vec y=unit(upDir),z=unit(proj(frontDir,y));
    if(mag(z)<1e-7) return kfrjump::upFacingPose(y,0);
    const Vec x=kfrgeo::cross(y,z);
    const double tr=x.x+y.y+z.z;
    if(tr>0.){double a=2.*std::sqrt(1.+tr);return uq({a/4.,(y.z-z.y)/a,(z.x-x.z)/a,(x.y-y.x)/a});}
    if(x.x>y.y&&x.x>z.z){double a=2.*std::sqrt(1.+x.x-y.y-z.z);return uq({(y.z-z.y)/a,a/4.,(y.x+x.y)/a,(z.x+x.z)/a});}
    if(y.y>z.z){double a=2.*std::sqrt(1.+y.y-x.x-z.z);return uq({(z.x-x.z)/a,(y.x+x.y)/a,a/4.,(z.y+y.z)/a});}
    double a=2.*std::sqrt(1.+z.z-x.x-y.y);return uq({(x.y-y.x)/a,(z.x+x.z)/a,(z.y+y.z)/a,a/4.});
}
Q slerp(Q a,Q b,double t){
    double ab=a.w*b.w+a.x*b.x+a.y*b.y+a.z*b.z;
    if(ab<0){b={-b.w,-b.x,-b.y,-b.z};ab=-ab;}
    double s=1.-t;
    if(ab<.9995){const double h=std::acos(cs(ab,0.,1.)), d=std::sin(h);s=std::sin(s*h)/d;t=std::sin(t*h)/d;}
    return uq({s*a.w+t*b.w,s*a.x+t*b.x,s*a.y+t*b.y,s*a.z+t*b.z});
}
Vec getFront(const State&s){return apply(s.pose,{0,0,1});}
void updatePose(State&s,Vec goalUp,Vec goalFront,double rate=.15){
    // rs::slerpUpFront: limit tilt, slerp whole orientation, then constrain front
    // using the interpolated up rather than independently interpolating heading.
    Vec fu=unit(goalUp), ff=unit(goalFront);
    Vec side=unit(kfrgeo::cross(fu,ff));
    if(mag(side)<1e-7)return;
    Vec orthUp=unit(kfrgeo::cross(ff,side));
    double tilt=std::acos(cs(fu.y,-1.,1.));
    if(tilt>pi/4.) fu=unit(hv(fu))*std::sin(pi/4.)+up*std::cos(pi/4.);
    ff=unit(along(ff,orthUp,fu));
    Q goal=pose(fu,ff),mix=slerp(s.pose,goal,rate);
    s.pose=pose(apply(mix,up),ff);
    s.facing=yaw(getFront(s));
}
Vec onPlaneTurn(Vec v,Vec dst,Vec normal,double limitDeg){
    Vec orig=unit(proj(v,normal)),goal=unit(proj(dst,normal));
    if(mag(orig)<1e-8)return goal;
    if(mag(goal)<1e-8)return orig;
    double angle=std::atan2(kfrgeo::dot(normal,kfrgeo::cross(orig,goal)),cs(kfrgeo::dot(orig,goal),-1.,1.));
    angle=cs(angle,-limitDeg*pi/180.,limitDeg*pi/180.);
    return orig*std::cos(angle)+kfrgeo::cross(normal,orig)*std::sin(angle);
}
Vec add_at_least(Vec v,Vec a,double h){return v+a*max(0.,h-kfrgeo::dot(v,a));}
void phase(State& s,Phase p){s.phase=p;s.phase_age=0;}
struct Control{bool active;double direction,r; Vec stick;};
Vec turn(State&s,Control c,bool air,double speed,Vec plane=up){
    const double L=air?6.:cs(22.5-speed,6.5,8.5), fast=air?25.:L;
    const double k=cs(c.r/.8,.25,1.),start=air?1.:.5,fastdeg=air?135.:45.,brake=air?10.:20.;
    Vec f=unit(along(getFront(s),apply(s.pose,up),plane));
    if(!c.active){s.omega=max(0.,s.omega-L/brake);s.has_prev_stick=false;s.last_turn_sign=0.;
        s.turn_history={};updatePose(s,plane,f);return f;}
    Vec d=unit(proj(c.stick,plane));
    double e=std::atan2(kfrgeo::dot(plane,kfrgeo::cross(f,d)),cs(kfrgeo::dot(f,d),-1.,1.))*180./pi;
    double twist=0.,av=0.;bool revolve=false,keepSign=false;
    if(s.has_prev_stick){
        Vec old=unit(along(s.prev_stick,s.prev_plane,plane));
        twist=atan2(kfrgeo::dot(plane,kfrgeo::cross(old,d)),cs(kfrgeo::dot(old,d),-1.,1.))*180./pi;
        if(abs(twist)>=70.)s.turn_history={};
        else{
            for(std::size_t j=0;j+1<s.turn_history.size();++j)s.turn_history[j]=s.turn_history[j+1];
            s.turn_history.back()=abs(twist);for(double t:s.turn_history)av+=t/5.;
        }
        if(s.last_turn_sign!=0.){
            if(twist*s.last_turn_sign<=0.){
                s.omega=max(0.,s.omega-abs(twist));keepSign=abs(twist)<start;
            }else if(e*twist<0.){
                revolve=av>10.||abs(twist)>3.;keepSign=!revolve;
            }
        }
    }
    const double err=abs(e);
    if(err>=fastdeg)s.omega=min(fast,s.omega+fast/(air?1.:5.));
    else if(err<start)s.omega=max(0.,s.omega-L/brake);
    else if(s.omega>=k*L-1e-5)s.omega=max(0.,s.omega-fast/brake);
    else s.omega=min(k*L,s.omega+k*L/20.);
    double sign=e<0?-1.:(e>0?1.:0.);
    bool reverse=(std::abs(180.-err)<.01);
    if(revolve||reverse)sign=twist>0.?1.:-1.;
    double theta=(revolve||reverse?s.omega:min(err,s.omega))*sign*pi/180.;
    Vec target=f*cos(theta)+kfrgeo::cross(plane,f)*sin(theta);
    updatePose(s,plane,target);
    if(!keepSign||s.last_turn_sign==0.)s.last_turn_sign=sign;
    s.prev_stick=d;s.prev_plane=plane;s.has_prev_stick=true;return target;
}
void reset_turn(State&s){s.omega=0;s.has_prev_stick=false;s.last_turn_sign=0.;s.turn_history={};}
Vec tangentDir(double dir,Vec n){return unit(proj(axis(dir),n));}
void start_jump(State&s){
    // The actor switches nerve now; exeJump starts its vertical motion next tick.
    Vec n=s.contacts.floor?s.contacts.normal:up;
    Vec h=hv(proj(s.v,n));double heading=mag(h)>1.e-7?yaw(h):s.facing;
    double front=kfrgeo::dot(h,axis(s.facing));
    int stage=s.chain+1;s.countable=true;
    if(stage==3 && (std::abs(front)<13.86 || abs(diff(s.facing+(front<0.?180.:0.),s.last_land_heading))>45.)){
        stage=1;s.chain=0;s.countable=false;
    }
    const double t=cs((abs(front)-3.)/11.,0.,1.);
    s.jump_power=(stage==1?17.+2.5*t:(stage==2?19.5+1.5*t:19.5+5.5*t));
    s.axis=axis(heading);s.cap=max(14.,min(24.,mag(h)));
    s.air_steps=0;s.jump_stage=stage;s.extend=true;s.jump_buffer=0;
    s.last_was_triple=(stage==3);reset_turn(s);phase(s,Phase::Jump);
}
void begin_roll(State&s,Vec n,bool qt){
    s.qt=qt;
    s.v=add_at_least(s.v,unit(proj(getFront(s),n)),20.);
    s.roll_age=0;s.roll_tier=0;s.press_gap=0;s.charged_gap=0;s.rolling_hop=true;s.chain=0;
    phase(s,Phase::Rolling);
}
void roll_update(State&s,Control c,Vec n,bool support){
    // Start helper 0x47b228 changes to the latest collided ground normal before the
    // slope controller leaves it. Its previous orientation can differ at a seam.
    bool onGround=support;
    if(s.rolling_hop){
        Vec n0=s.old_n;
        Vec primed=along(s.v,n0,n)+n*12.;
        s.v=along(primed,n0,up)+up*(kfrgeo::dot(primed,n0)-1.5);
        onGround=false;
        s.rolling_hop=false;
    }else if(support){
        Vec tang=along(s.v,s.old_n,n);double slope=acos(cs(n.y,-1.,1.))*180./pi;
        if(slope<=10.) {
            Vec stick=unit(proj(c.stick,n))*c.r;
            double h=mag(tang);
            Vec dir=unit(tang);if(h<1e-7)dir=tangentDir(s.facing,n);
            Vec si=unit(kfrgeo::cross(n,dir));tang=tang*.998+si*(kfrgeo::dot(si,stick)*.4);
        } else {
            Vec stick=unit(proj(c.stick,n))*c.r;
            Vec down=unit(proj(Vec{0,-1,0},n)), lateral=unit(kfrgeo::cross(n,down));
            double vd=kfrgeo::dot(tang,down),vs=kfrgeo::dot(tang,lateral);
            double add=.6*min(slope/30.,1.)*cs(vd+1.,1.-.5*cs(-kfrgeo::dot(stick,down),0.,1.),1.);
            const double vin=vd* (vd<0?.998:1.); vd=vin+min(add,max(0.,35.-vin));
            double sa=.4*kfrgeo::dot(stick,lateral);
            vs*=.985;
            if(sa<0)vs-=min(-sa,max(0.,10.+vs));else vs+=min(sa,max(0.,10.-vs));
            tang=down*vd+lateral*vs;
        }
        tang=lim(tang,35.);s.v=tang-n*7.;
    } else {
        // Roll travel while airborne preserves horizontal speed, no air steering.
        if(kfrgeo::dot(s.old_n,up)<.999999)
            s.v=along(s.v,s.old_n,up)+up*kfrgeo::dot(s.v,s.old_n);
        s.v.y=max(-35.,s.v.y-1.5);
    }
    s.old_n=onGround?n:up;
    Vec axisUp=onGround?n:up;
    Vec tangent=proj(s.v,axisUp);
    if(mag(tangent)>1.e-7)updatePose(s,axisUp,onPlaneTurn(getFront(s),tangent,axisUp,5.));
}
void boost(State&s,Vec n,bool shake){
    bool charged=shake||s.charged_gap>=60||s.press_gap>=40;
    if(charged){int goal=shake?3:2;s.roll_tier+=(s.roll_tier<goal)-(s.roll_tier>goal);s.charged_gap=0;}
    int m=charged?s.roll_tier:0;double h=mag(proj(s.v,n));
    double target=cs(h+6.*m,20.,max(20.+3.*m,h));
    Vec boostNormal=s.contacts.consecutive==1?up:n; // just-land boosts use the horizontal facing
    s.v=add_at_least(s.v,unit(proj(getFront(s),boostNormal)),target);s.rolling_hop=true;s.roll_age=0;
}
void ground_run(State&s,Control c,Vec n,bool entering){
    Vec tangent=along(s.v,entering?kfrjump::oldGroundNormal(s.contacts):s.old_n,n);
    double h=mag(tangent), oldHeading=h>1e-7?yaw(tangent):s.facing;
    // appear sets up ground controls; its entry frame consumes no exeRun input.
    if(entering){
        s.v=tangent-n*7.;s.pivot=false;s.remembered_n=n;s.off_floor_steps=0;s.pivot_age=0;s.smoothed_turn=0.;reset_turn(s);return;
    }
    if(c.r<.15 && abs(diff(c.direction,s.facing))>=95.)c.active=false;
    bool away=c.active && abs(diff(c.direction,s.facing))>=95.;
    bool opposite=abs(diff(oldHeading,s.facing))>=90.;
    if(s.pivot){
        if(c.active)s.pivot_target=c.direction;
        s.pivot_age=min(10,s.pivot_age+1);
        s.facing=normdeg(s.facing+diff(s.pivot_target,s.facing)*s.pivot_age*.1);
        if(abs(diff(s.pivot_target,s.facing))<=5.){s.facing=s.pivot_target;s.pivot=false;tangent=tangentDir(s.facing,n)*h;}
    }else if(away&&opposite){
        tangent=unit(tangent)*max(0.,h-1.4);s.pivot=true;s.pivot_age=0;s.pivot_target=c.direction;reset_turn(s);
    }else{
        double slope=acos(cs(n.y,-1.,1.))*180./pi, r=cs(slope/60.,0.,1.);
        double goalHill=kfrgeo::dot(tangentDir(s.facing,n),unit(proj(Vec{0,-1,0},n)))*(1.5*r-.5*r*r*r);
        s.hill+=cs(goalHill-s.hill,-.01,1./60.);
        double target=c.active&&!away&&!opposite?3.+(11.+15.*max(0.,s.hill))*c.r:0.;
        if(h>target)h=max(target,h-((away||!c.active)?1.4:(opposite?14.:14./120.)));
        else h=min(target,h+.35*(h<7.?2.:1.));
        Vec forward=turn(s,c,false,h,n);
        double F=kfrgeo::dot(tangent,forward);
        double limangle=cs(22.5-h,6.5,8.5);
        double q=cs((s.omega-.5)/(limangle-.5),0.,1.);
        double p=1.5*q*q-.5*q*q*q;
        double keep=.3+.6*cs(p-s.smoothed_turn,0.,1.);
        s.smoothed_turn+=.15*(p-s.smoothed_turn);
        // Neutral Run braking keeps the decelerated magnitude along
        // facing. Carrying sideways drift here creates a false QT boost.
        tangent=c.active?unit(forward*max(3.,F)+(tangent-forward*F)*keep)*h:forward*h;
    }
    s.v=tangent-n*7.;
}
void air(State&s,Control c,bool held){
    if(s.air_steps==0){
        // Air setup erases gravity/normal component of the just-finished ground move.
        Vec n=s.contacts.floor?s.contacts.normal:up;
        Vec h=hv(proj(s.v,n));
        // Inferred for a jump after Run has lost floor contact.
        s.axis=(!s.contacts.floor && s.off_floor_steps) || mag(h)<=1.e-7 ? axis(s.facing) : unit(h);
        s.v=s.axis*min(mag(h),24.)+up*s.jump_power;
        s.cap=max(14.,min(mag(h),24.));
    }
    // Jump passes noInputFrame=0: setup AND update run on the first airborne tick.
    // The release tick itself still gets extension; gravity begins one tick later.
    double vf=kfrgeo::dot(s.v,s.axis);
    Vec side=unit(kfrgeo::cross(up,s.axis));
    double vs=kfrgeo::dot(s.v,side),f=kfrgeo::dot(c.stick,s.axis);
    vf=cs(vf+f*((vf*f>=0.||abs(vf)<.001)?.5:1.),-s.cap,s.cap);
    vs=cs(vs+.3*kfrgeo::dot(c.stick,side),-s.cap,s.cap);
    double vy=s.v.y;
    if(s.extend && s.air_steps<10)s.extend=held;
    else {s.extend=false;vy=max(-35.,vy-(s.jump_stage==3?1.:1.5));}
    s.v=s.axis*vf+side*vs+up*vy;
    ++s.air_steps;turn(s,c,true,mag(hv(s.v)));
}
} // namespace
State initial(const Profile& p) {
    if(p.start_frame<0||!std::isfinite(p.facing)||!std::isfinite(p.normal_up_world_deg)||
       !std::isfinite(p.position.x)||!std::isfinite(p.position.y)||!std::isfinite(p.position.z))
        throw std::invalid_argument("nonfinite KFR race-start profile");
    State s{};s.frame=p.start_frame;s.p=p.position;s.facing=normdeg(p.facing);s.pose=kfrjump::yawPose(s.facing);
    s.follow_yaw=s.view_yaw=p.normal_up_world_deg;
    s.grounded=true;s.contacts.floor=true;s.contacts.normal=up;s.contacts.consecutive=2;return s;
}
const char* state_name(const State&s){
    switch(s.phase){case Phase::Wait:return "Wait";case Phase::Squat:return "Squat";
        case Phase::Rolling:return "Rolling";case Phase::SpinCap:return "SpinCap";case Phase::Jump:return "Jump";
        case Phase::Run:return "Run";case Phase::Fall:return "Fall";}
    return "Unknown";
}
void step(State&s,const kfrgeo::Mesh& mesh,const input::Pad& pad,const input::Pad& prev,const Profile& prof){
    // Scenario placement is a spawn anchor, not an actor origin already resolved
    // by collision. The first normal-form, zero-displacement sweep settles it
    // against the KCL; no measured starting position is imported.
    if(s.frame==prof.start_frame && s.phase==Phase::Wait){
        auto settled=kfrjump::sweep(mesh,s.p,{},s.pose,s.pose,{},kfrjump::Form::Normal);
        if(settled.diagnostics.iteration_limit)throw std::runtime_error("spawn collision sweep iteration limit");
        s.p=settled.position;s.contacts=settled.contact;s.grounded=s.contacts.floor;
    }
    ++s.frame; ++s.phase_age;
    auto hd=pad.heading(s.view_yaw);
    const double r=cs(pad.strength(),0.,1.);
    Control c{bool(hd)&&r>=.1,hd?*hd:0.,r,hd?axis(*hd)*r:Vec{}};
    if(!c.active)c.stick=Vec{};
    const bool held=pad.a||pad.b,jedge=held&&!(prev.a||prev.b),cap_edge=(pad.x&&!prev.x)||(pad.y&&!prev.y);
    // Script motion pulse peaks one tick later in the game's swing analyzer.
    const bool swing=prev.shake;
    s.jump_buffer=jedge?5:max(0,s.jump_buffer-1);
    s.cap_buffer=(swing||cap_edge)?5:max(0,s.cap_buffer-1);
    s.landed=s.jumpfire=s.qt=s.rock=false;
    Vec n=s.contacts.floor?s.contacts.normal:up;
    // GroundMoveControl::updateNormalAndSnap: snapping changes the *motion
    // plane*, not the collision flag. On an ungrounded tick transport onto the
    // half-angle between the previous plane and a nearby floor. A missing floor
    // must not fabricate a new contact or a physically verified trajectory.
    if(s.phase==Phase::Run || s.phase==Phase::SpinCap){
        auto hit=s.contacts.floor?std::optional<kfrgeo::Hit>{}:mesh.arrow(s.p,{0.,-100.,0.});
        auto snap=[&](Vec old){
            if(s.contacts.floor)return s.remembered_n=s.contacts.normal;
            if(!hit || hit->normal.y<=.5) return up;
            if(kfrgeo::dot(s.remembered_n,hit->normal)<=.087155744){
                s.v=lim(s.v,mag(hv(s.v)));return up;
            }
            return s.remembered_n=unit(old+hit->normal);
        };
        if(s.phase==Phase::Run && s.phase_age==1){
            // exeRun's first-step reset calls calcInitBrakeOnCounter, which
            // advances the plane but discards its output tangent. Normal update
            // calls updateNormalAndSnap again; it projects the unchanged actor
            // velocity from the intermediate plane, not the original plane.
            s.remembered_n=s.old_n;s.old_n=snap(s.old_n);
        }
        n=snap(s.old_n);
    }
    // calcMoveInputImpl projects the view right vector first. Rotating
    // the combined horizontal stick onto a slope changes its polar angle.
    if(c.active && (s.phase==Phase::Rolling || s.phase==Phase::Squat || s.phase==Phase::SpinCap || s.phase==Phase::Run)){
        double camera=pad.mode==input::StickMode::Absolute?180.:s.view_yaw;
        Vec right=unit(proj(axis(camera-90.),n));
        Vec forward=kfrgeo::cross(n,right);
        c.stick=unit(right*pad.lx+forward*pad.ly)*r;
    }
    const Q poseBefore=s.pose;
    bool support=s.contacts.floor && (mag(s.v)<.001||kfrgeo::dot(unit(s.v),n)<.001);
    const Phase oldPhase=s.phase;
    // Inferred wall braking acts on the next update, preserving the sampled impact velocity.
    const bool blocked=support && s.contacts.lateral_block && mag(hv(s.correction))>5. && kfrgeo::dot(s.correction,hv(s.v))<0.;
    if(blocked && (s.phase==Phase::Run || (s.phase==Phase::Jump && !s.air_steps)))
        s.v=hv(s.v)*.25+up*s.v.y;
    switch(s.phase){
        case Phase::Wait:
            if(pad.zl){phase(s,Phase::Squat);s.v=up*(-3.);}
            else if(s.jump_buffer)start_jump(s);else if(c.active)phase(s,Phase::Run);
            break;
        case Phase::Squat:{
            // PlayerStateSquat::exeBrake projects onto the current floor, not
            // onto the floor used by the preceding controller. setVelocityZeroH
            // clears world-horizontal velocity if inertiaSlide returned <=3.5.
            Vec t=proj(s.v,n), f=unit(proj(getFront(s),n));double fw=kfrgeo::dot(t,f);
            Vec lateral=t-f*fw;
            if(s.phase_age==1 && fw<0.)fw=0.;
            if(s.phase_age==1 && mag(t)<=14. && fw>0.){
                double scale=mag(t)*1.2<=3.5?0.:1.2;fw*=scale;lateral=lateral*scale;
            }
            fw*=.95;
            Vec latAxis=kfrgeo::cross(n,f);
            double side=kfrgeo::dot(unit(proj(c.stick,n))*c.r,latAxis);
            double pow=std::copysign(cs((std::abs(side)-.1)/.9,0.,1.),side);
            if(std::abs(pow)<.01)lateral=lateral*.93;
            else lateral=lim(lateral+latAxis*(.25*pow),std::abs(fw)*.5);
            s.v=f*fw+lateral-n*3.;
            if(mag(f*fw+lateral)<=3.5){s.v.x=0.;s.v.z=0.;}
            updatePose(s,n,getFront(s));
            if(pad.zl&&s.contacts.floor&&(cap_edge||swing))begin_roll(s,n,s.last_was_triple);
            else if(!pad.zl)phase(s,Phase::Run);
            break;}
        case Phase::Rolling:{
            ++s.roll_age;++s.press_gap;++s.charged_gap;
            roll_update(s,c,n,support);
            // RC uses a jump edge plus a current/buffered cap trigger; ordinary shakes alone boost.
            if(jedge && s.cap_buffer && support){phase(s,Phase::SpinCap);s.rc_motion=swing||prev.shake||pad.shake;s.jump_buffer=s.cap_buffer=0;s.rolling_hop=false;}
            else if(pad.zl && s.contacts.floor && (cap_edge||swing)){
                if(s.roll_age>=15)boost(s,n,swing);
                s.press_gap=0;
            }else if(!pad.zl && support && s.roll_age>=45)phase(s,Phase::Run);
            break;}
        case Phase::SpinCap:{
            // At step 0 Mario faces the throw stick, prior roll momentum is retained.
            if(s.phase_age==1 && c.active)updatePose(s,n,c.stick,1.);
            Vec t=support?along(s.v,s.old_n,n):hv(s.v);double vn=support?-7.:max(-35.,s.v.y-1.5);
            Vec front=getFront(s);
            Vec f=unit(along(front,apply(s.pose,up),n));
            if(support)t=t-f*(.05*kfrgeo::dot(t,f));
            if(c.active&&mag(t)>1.e-7){
                Vec vunit=unit(t),d=unit(proj(c.stick,n));double dot=cs(kfrgeo::dot(vunit,d),-1.,1.);
                double angle=acos(dot)*180./pi;
                if(angle<95. && angle>1e-6){
                    double a=min(5.,angle)*pi/180.;
                    Vec ax=unit(kfrgeo::cross(vunit,d));
                    t=(vunit*cos(a)+kfrgeo::cross(ax,vunit)*sin(a))*mag(t);
                    front=front*cos(a)+kfrgeo::cross(ax,front)*sin(a)+ax*kfrgeo::dot(ax,front)*(1.-cos(a));
                }
            }
            updatePose(s,n,front);
            s.v=t+n*vn;
            if(s.jump_buffer && s.phase_age>=(s.rc_motion?8:13)){s.chain=0;start_jump(s);}
            else if(s.phase_age>=22){phase(s,support?Phase::Run:Phase::Fall);reset_turn(s);}
            break;}
        case Phase::Jump:{
            const bool ascending=s.v.y>0.;
            const bool landNow=s.air_steps>0 && kfrjump::lands(s.contacts,s.v);
            // PlayerStateJump::exeJump snapshots onGround *before* updating
            // but calls AirMoveControl::update even on the landing tick.
            air(s,c,held);
            if(landNow){
                const double landedDir=mag(hv(s.v))>.001?yaw(s.v):s.facing;
                if(!s.countable) s.chain=0;
                else if(s.jump_stage==1)s.chain=1;
                else if(s.jump_stage==2&&s.jump_power>=19.305&&abs(diff(landedDir,s.last_land_heading))<=45.)s.chain=2;
                else s.chain=0;
                s.chain_age=0;s.last_land_heading=landedDir;
                s.jumpfire=s.jump_stage==2&&ascending&&s.contacts.consecutive>=2;
                Vec h=lim(hv(s.v)*(blocked?.25:1.),s.cap);s.v.x=h.x;s.v.z=h.z;
                if(s.jump_buffer) start_jump(s);
                else {ground_run(s,c,n,true);phase(s,Phase::Run);}
            }
            break;}
        case Phase::Run:
            // PlayerJudgeSpeedCheckFall permits five Run updates after the last
            // colliding walkable floor, including the final judged Fall tick.
            s.off_floor_steps=(s.contacts.floor&&n.y>=.5)?0:s.off_floor_steps+1;
            ground_run(s,c,n,false);
            if(s.off_floor_steps>=5){s.chain=0;phase(s,Phase::Fall);}
            else if(s.jump_buffer)start_jump(s);
            else if(pad.zl){phase(s,Phase::Squat);s.chain=0;}
            else if(++s.chain_age>=10)s.chain=0;
            break;
        case Phase::Fall:
            s.v.y=max(-35.,s.v.y-1.5);
            if(support){ground_run(s,c,n,true);phase(s,Phase::Run);} break;
    }
    if(oldPhase!=Phase::Rolling && oldPhase!=Phase::Squat && oldPhase!=Phase::Wait
      && s.pose.x==poseBefore.x && s.pose.y==poseBefore.y && s.pose.z==poseBefore.z && s.pose.w==poseBefore.w)
        updatePose(s,(support && s.phase!=Phase::Jump)?n:up,axis(s.facing));
    const bool mini=(s.phase==Phase::Squat||s.phase==Phase::Rolling);
    auto result=kfrjump::sweep(mesh,s.p,s.v,poseBefore,s.pose,s.contacts,mini?kfrjump::Form::Mini:kfrjump::Form::Normal);
    if(result.diagnostics.iteration_limit)throw std::runtime_error("motion collision sweep iteration limit");
    bool prevFloor=s.contacts.floor;
    s.correction=result.correction;
    // Scenario 5 horizontal follow approximation. Transport the camera boom
    // by the resolved displacement, then lag the published azimuth.
    if(s.frame>prof.start_frame+23){
        const Vec boom=axis(s.follow_yaw)*1200.+hv(result.position-s.p);
        s.follow_yaw=yaw(boom);
        s.view_yaw=normdeg(s.view_yaw+.16*diff(s.follow_yaw,s.view_yaw));
    }
    s.p=result.position;s.contacts=result.contact;s.grounded=s.contacts.floor;
    s.landed=!prevFloor&&s.grounded&&s.v.y<0.;
    // This route's rock window is spatial; bindings never depend on trial names.
    s.rock=s.grounded && s.p.x>=10000.&&s.p.x<=10460.&&s.p.z>=2250.&&s.p.z<=2680.;
    if(oldPhase!=Phase::Rolling)s.old_n=n;
}
} // namespace kfr::motion
