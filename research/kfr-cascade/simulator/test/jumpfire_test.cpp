// Component tests only; no game traces are consulted in the collision library.
// "probe" is an explicit diagnostic taking measured OR synthetic incoming states.
#include "jumpfire.hpp"
#include <cmath>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
using namespace kfrjump;
static void check(bool value,const char* msg){if(!value)throw std::runtime_error(msg);}
static bool close(double a,double b,double e){return std::abs(a-b)<e;}
int main(int argc,char** argv)try{
    if(argc!=3){std::cerr<<"usage: jumpfire_test synthetic|probe cache\n";return 2;}
    auto mesh=kfrgeo::Mesh::load(argv[2]);std::string mode=argv[1];
    if(mode=="synthetic"){
        // The synthetic plane covers all feet around this pose.
        check(regularLeg(20.f) && !regularLeg(std::nextafter(20.f,0.f)) &&
              regularLeg(std::nextafter(20.f,30.f)), "margin includes equality only");
        const Vec p{100,0,100};
        auto tilted=projectedHeadingPose({.2,1,-.1},235.);
        auto f=poseFront(tilted),u=poseUp(tilted);
        check(close(360.+std::atan2(f.x,f.z)*180./std::acos(-1.),235.,1.e-5),"projected heading");
        check(close(u.x/u.y,.2,1.e-6)&&close(u.z/u.y,-.1,1.e-6),"preserve oriented up");
        auto relaxed=poseUp(airPose(tilted,235.,.15));
        check(relaxed.y>u.y&&relaxed.y<1,"slerp up toward vertical");
        auto shift=sweepShifted(mesh,{100,55,100},{100,-1,100},{0,6,0},yawPose(0),yawPose(0),{});
        check(shift.diagnostics.prepass&&shift.contact.floor&&shift.position.y>5.9,"pre-sweep detects prior relocation & carries contact");
        auto unchanged=sweepShifted(mesh,{100,35,100},{100,35.0001,100},{0,0,0},yawPose(0),yawPose(0),{});
        check(!unchanged.diagnostics.prepass,"stationary origin below 0.001");

        auto touch=sweep(mesh,{p.x,p.y-.01,p.z},{0,0,0},0,0,{});
        check(touch.contact.floor&&touch.contact.consecutive==1,"penetrating foot not counted");
        check(touch.contact.face==17&&touch.diagnostics.regular_legs>=3,"three regular legs");
        check(close(touch.position.y,0.,1e-4),"shallow foot push not resolved");
        check(!touch.diagnostics.iteration_limit,"zero movement iteration limit");
        auto buffer=sweep(mesh,{100,.01,100},{0,0,0},0,0,touch.contact);
        check(!buffer.contact.floor && buffer.diagnostics.support_legs>0,"support alone must not imply ground");
        check(buffer.contact.consecutive==0,"support reset counter");
        auto none=sweep(mesh,{100,60,100},{0,1,0},0,0,{});
        check(!none.contact.floor&&!none.diagnostics.support_legs,"out of range");
        auto step=sweep(mesh,{100,-.5,100},{0,8,0},0.,0.,touch.contact);
        check(step.contact.floor && step.contact.consecutive==2,"first substep contact retained at outward endpoint");
        check(step.position.y>7 && !step.diagnostics.iteration_limit,"outward move");
        auto fall=sweep(mesh,{100,65,100},{0,-80,0},0,0,{});
        check(fall.contact.floor&&close(fall.position.y,0.,1e-3),"fast ground sweep");
        check(fall.diagnostics.samples>=4&&!fall.diagnostics.iteration_limit,"30-unit increments");
        check(lands(touch.contact,{5,0,0})&&!lands(touch.contact,{0,5,0})&&lands(touch.contact,{0,-5,0}),"normalized landing predicate");
        check(lands(touch.contact,{0,.0005,0})&&!lands(touch.contact,{0,.0011,0}),"tryNormalizeOrZero 0.001 speed cutoff");
        check(!lands(touch.contact,{5,0,0},true)&&lands(touch.contact,{0,-5,0},true),"force-run falling gate");
        ContactState inclined{1,{.6,.8,0},17,0,true};check(close(oldGroundNormal(inclined).y,1.,1e-12),"first contact has no old normal");
        inclined.consecutive=2;check(close(oldGroundNormal(inclined).y,.8,1e-12),"continuous contact activates old normal");
        std::cout<<"jumpfire synthetic: PASS\n";
    }else if(mode=="lip"){
        auto lip=sweep(mesh,{-5,0,100},{0,-12,0},0.,0.,{},Form::Mini);
        check(lip.contact.floor && lip.diagnostics.sphere_contacts>=2,"shared edge setup");
        check(close(lip.position.x,-5.,1e-5),"wall rim must not add lateral push");
        auto wall=sweep(mesh,{-50,-110,100},{0,0,0},0.,0.,{},Form::Mini);
        check(close(wall.position.x,-55.,1e-5),"actual wall face must still push");
    }else if(mode=="airpose"){
        // Diagnostic only: projected yaw+known initial up, initial desired
        // sky yaw, then sequence of yaw increments. Does not accept case labels.
        double watchYaw,firstSky,rate;Vec up;
        while(std::cin>>up.x>>up.y>>up.z>>watchYaw>>firstSky>>rate){
            auto q=projectedHeadingPose(up,watchYaw);
            for(double add:{0.3,0.9,1.8}){
                q=airPose(q,firstSky+add,rate);
                auto v=poseFront(q),n=poseUp(q);std::cout<<std::setprecision(15)
                   <<std::atan2(v.x,v.z)*180./std::acos(-1.)<<" "<<n.x<<" "<<n.y<<" "<<n.z<<" ";
            }std::cout<<"\n";
        }
        return 0;
    }else if(mode=="probe"||mode=="projected-probe"){
        // Rows: pos.xyz requestedMove.xyz prevYaw newYaw prevUp.xyz newUp.xyz previousCount.
        Vec p,v,u0,u1;double a,b;int c;
        std::cout<<std::setprecision(15);
        while(std::cin>>p.x>>p.y>>p.z>>v.x>>v.y>>v.z>>a>>b>>u0.x>>u0.y>>u0.z>>u1.x>>u1.y>>u1.z>>c){
            auto orient=mode=="projected-probe"?projectedHeadingPose:upFacingPose;
            auto r=sweep(mesh,p,v,orient(u0,a),orient(u1,b),ContactState{c});
            std::cout<<r.contact.floor<<" "<<r.contact.consecutive<<" "<<r.contact.face<<" "
                     <<r.position.x<<" "<<r.position.y<<" "<<r.position.z<<" "
                     <<r.correction.x<<" "<<r.correction.y<<" "<<r.correction.z<<" "
                     <<r.contact.normal.x<<" "<<r.contact.normal.y<<" "<<r.contact.normal.z<<" "
                     <<r.diagnostics.max_arrow_depth<<" "<<r.diagnostics.regular_legs<<" "<<r.diagnostics.support_legs<<" "
                     <<r.diagnostics.sphere_contacts<<" "<<r.diagnostics.samples<<" "<<lands(r.contact,v)<<"\n";
        }
        if(!std::cin.eof())throw std::runtime_error("malformed probe input");
    }else throw std::runtime_error("unknown mode");
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
