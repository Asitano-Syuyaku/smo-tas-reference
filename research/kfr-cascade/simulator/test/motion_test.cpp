// Synthetic isolated movement checks. No ROM data, recorded state trajectory,
// case labels, or simulator-generated golden-byte comparisons.
#include "motion.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace kfr::motion;
using kfr::input::Pad;
using kfrgeo::Mesh;
static void check(bool b,const char* m){if(!b)throw std::runtime_error(m);}
static void near(double a,double b,const char* m){if(std::abs(a-b)>1e-7)throw std::runtime_error(m);}
int main()try{
    Profile cfg{};Mesh airMesh;Pad off{},press{};press.b=true;
    // After a powered jump, releasing B still gives a gravity-free frame.
    State s=initial(cfg);s.phase=Phase::Jump;s.jump_stage=3;s.jump_power=25.;s.extend=true;
    s.contacts={};s.v={0.,0.,24.};s.facing=0.;s.pose=kfrjump::yawPose(0.);
    Pad turn{};turn.b=true;turn.mode=kfr::input::StickMode::Absolute;
    kfr::input::set_polar(turn,1.,0.); // world +X, orthogonal to +Z velocity
    step(s,airMesh,turn,press,cfg);
    near(s.v.y,25.,"TJ step 0 launch");near(s.v.x,.3,"input must apply on step zero");near(s.v.z,24.,"fixed Initial Direction");
    step(s,airMesh,off,turn,cfg);near(s.v.y,25.,"release grace");
    step(s,airMesh,press,off,cfg);near(s.v.y,24.,"re-press cannot renew extension");
    s.air_steps=9;s.extend=true;s.v.y=25.;
    step(s,airMesh,press,press,cfg);near(s.v.y,25.,"tenth held jump frame");
    step(s,airMesh,press,press,cfg);near(s.v.y,24.,"maximum ten-frame extension");
    // A controller which already rotated a slope launch into world horizontal
    // must not apply that change of basis again on the following airborne tick.
    s=initial(cfg);s.phase=Phase::Rolling;s.pose=kfrjump::yawPose(0.);s.facing=0.;
    s.old_n={0.,.8,.6};s.contacts.normal=s.old_n;s.contacts.consecutive=2;s.contacts.floor=true;
    s.rolling_hop=true;s.v={0.,-17.6,11.8}; // (plane 20) -7*normal
    Pad crouch{};crouch.zl=true;
    step(s,airMesh,crouch,crouch,cfg);double x=s.v.x,z=s.v.z;near(s.v.y,10.5,"rolling launch");
    step(s,airMesh,crouch,crouch,cfg);near(s.v.x,x,"airborne roll vx");near(s.v.z,z,"airborne roll vz");
    near(s.v.y,9.,"single applications of basis change and gravity");
    // Pure plane regression: after a sloped contact is lost, an empty mesh
    // returns world-up for the snap. exeRun's first-step reset probes the plane
    // once and discards the tangent. A later tick does not do this reset.
    // Thus the same actor velocity (24 forward) must retain 24 vs 19.2 speed
    // before Run braking, despite having the same end normal and input.
    Pad forward{};forward.mode=kfr::input::StickMode::Absolute;
    kfr::input::set_polar(forward,1.,270.); // AB 270 -> world +Z
    auto leavingSlope=[&](int age){
        State q=initial(cfg);q.phase=Phase::Run;q.phase_age=age;
        q.pose=kfrjump::yawPose(0.);q.facing=0.;q.contacts={};
        q.old_n=q.remembered_n=Vec{0.,.8,.6};q.v={0.,0.,24.};
        step(q,airMesh,forward,forward,cfg);return q;
    };
    auto first=leavingSlope(0),later=leavingSlope(1);
    near(std::hypot(first.v.x,first.v.z),24.-7./60.,"Run step 0 re-probes motion plane before transport");
    near(std::hypot(later.v.x,later.v.z),19.2-7./60.,"later Run uses a single snap/transport");
    near(first.v.y,-7.,"snap is a motion plane, not support");
    check(!first.grounded && !later.grounded,"normal probing must not register a floor");
    // ZL on the landing tick still goes through Run. Neutral Run braking
    // aligns the remaining speed before the next Squat -> Rolling tick.
    s=initial(cfg);s.phase=Phase::Jump;s.jump_stage=3;s.last_was_triple=true;
    s.pose=kfrjump::yawPose(0.);s.facing=0.;s.air_steps=30;s.axis={.8,0,.6};
    s.cap=24.;s.v={19.2,-7.,14.4};s.contacts.consecutive=1;
    step(s,airMesh,crouch,off,cfg);
    check(s.phase==Phase::Run,"landing ZL must not skip Run");
    s.contacts.floor=true;s.contacts.normal={0,1,0};
    step(s,airMesh,crouch,crouch,cfg);
    check(s.phase==Phase::Squat,"neutral ZL after landing");
    near(s.v.x,0.,"neutral Run must not feed lateral drift to QT");
    near(s.v.z,22.6,"neutral Run brake");
    s.contacts.floor=true;
    Pad neutralRoll=crouch;neutralRoll.y=true;
    step(s,airMesh,neutralRoll,crouch,cfg);
    check(s.qt&&s.phase==Phase::Rolling,"neutral roll entry");
    near(s.v.z,21.47,"no artificial boost above the forward minimum");
    // Neutral slide before Crouch Roll: no sideways clamp. Strong rear stick
    // reverses neither the ongoing old velocity nor the chosen heading here.
    s=initial(cfg);s.phase=Phase::Squat;s.phase_age=0;s.facing=0.;s.pose=kfrjump::yawPose(0.);
    s.v={12.,-7.,.1};s.last_was_triple=true;Pad roll=crouch;roll.y=true;
    step(s,airMesh,roll,crouch,cfg);check(s.phase==Phase::Rolling&&s.qt,"QT transition");
    near(s.v.x,12*1.2*.93,"crouch neutral side decay");near(s.v.z,20.,"roll front floor");
    check(!s.physical_valid,"no synthetic test can certify real-game verification");
    std::cout<<"motion: passed air extension, fixed vectoring, single slope-hop transform, two-pass Run entry snap, QT preservation\n";return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<"\n";return 1;}
