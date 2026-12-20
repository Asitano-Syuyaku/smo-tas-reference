// LOCALIZATION ONLY. This binary uses measured prior state and can never qualify
// a free-running candidate. Never add this translation unit to the simulator.
#include "../src/geom.hpp"
#include "../src/input.hpp"
#include "../src/jumpfire.hpp"
#include <iomanip>
#include <iostream>

using V = kfrgeo::Vec3;
static V unit(V x) { return x/kfrgeo::length(x); }
static V project(V v,V n) { return v-n*kfrgeo::dot(v,n); }

int main(int argc,char** argv) try {
    if (argc != 3) { std::cerr << "prefix_controls COURSE.kclcache g15.tsv\n"; return 2; }
    auto mesh = kfrgeo::Mesh::load(argv[1]);
    auto pads = kfr::input::parse_file(argv[2]);
    std::cout << std::setprecision(10);

    // No logged state is injected into these first two controls. Fixed course
    // placement / orientation, standstill, then the squat's world-down impulse.
    const V spawn{13900,588.49407958984375,5700};
    const auto q=kfrjump::yawPose(225);
    auto settle = kfrjump::sweep(mesh,spawn,{},q,q,{},kfrjump::Form::Normal);
    auto squat = kfrjump::sweep(mesh,settle.position,{0,-3,0},q,q,settle.contact,kfrjump::Form::Mini);
    const double e297=length(settle.position-V{13900.0205078125,589.6292724609375,5699.98974609375});
    const double e298=length(squat.position-V{13900.0791015625,589.62799072265625,5699.9306640625});
    std::cout << "from course placement: position error F297="<<e297<<" F298="<<e298<<" u\n";

    // Independent isolated normal-stick ground-steering check. Prior P/V/yaw is
    // taken from g15 at F314; no logged velocities/corrections enter the simulator.
    const V p{13674.5029296875,589.93658447265625,5472.94189453125};
    const V prior{-14.098984718322754,-10.5,-14.185274124145508};
    constexpr double rad = 3.14159265358979323846/180.;
    const double yaw=224.8251953125*rad;
    const V up{0,1,0}; V n{};
    // All three rays must agree at this sample; don't smuggle in a chosen
    // trial-specific normal or guess which KCL face should win at a seam.
    for (V offset : {V{0,40,30},V{25.9807621135,40,-15},V{-25.9807621135,40,-15}}) {
        const V arm{offset.x*std::cos(yaw)+offset.z*std::sin(yaw),40,
                    -offset.x*std::sin(yaw)+offset.z*std::cos(yaw)};
        auto hit=mesh.arrow(p+arm,{0,-60,0});
        if (!hit || (length(n)>0 && dot(n,unit(hit->normal))<.9999999)) {
            std::cerr << "F314 support rays did not agree\n"; return 1; }
        n=unit(hit->normal);
    }
    if (pads.size()<=412 || pads[315].mode!=kfr::input::StickMode::Normal ||
        pads[411].mode!=kfr::input::StickMode::Normal ||
        pads[412].mode!=kfr::input::StickMode::Absolute) {
        std::cerr << "wrong input conventions\n"; return 1; }
    auto a=pads[315].heading(225); if (!a) { std::cerr<<"neutral/undefined stick\n";return 1; }
    const auto stick=unit(project({std::sin(*a*rad),0,std::cos(*a*rad)},n))*pads[315].strength();
    const V u=project(prior,up), k=cross(up,n);
    const V tangent=u+cross(k,u)+cross(k,cross(k,u))/(1+dot(up,n));
    const V side=unit(cross(n,unit(tangent)));
    const double lateral=.4*dot(side,stick);
    const V predicted=tangent*.998+side*lateral-n*7;
    const V observed{-14.269146919250488,-6.947722434997559,-13.985474586486816};
    const double e315=length(predicted-observed);
    std::cout << "measured prior state: F315 stick_world_deg="<<*a<<" side_accel="<<lateral
              <<" velocity error="<<e315<<" u/F\n";
    return e297<=.002 && e298<=.002 && e315<=.0001 ? 0:1;
} catch (const std::exception& e) { std::cerr<<e.what()<<'\n';return 2; }
