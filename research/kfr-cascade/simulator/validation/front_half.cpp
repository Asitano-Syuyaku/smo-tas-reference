// stdin: x y z vx vy vz facing of the grounded post-hop Roll at F430.
#include "motion.hpp"
#include <cmath>
#include <iomanip>
#include <iostream>
#include <stdexcept>

using namespace kfr;
int main(int argc, char **argv) try {
    if (argc != 3) throw std::runtime_error("usage: front_half MESH TSV < seed");
    auto mesh = kfrgeo::Mesh::load(argv[1], kfrgeo::MiniFloor::AllInclines);
    auto pads = input::parse_file(argv[2]);
    if (pads.size() <= 527) throw std::runtime_error("need inputs through F527");
    motion::State s;
    if (!(std::cin >> s.p.x >> s.p.y >> s.p.z >> s.v.x >> s.v.y >> s.v.z >> s.facing))
        throw std::runtime_error("missing F430 sample");
    s.frame = 430;
    s.phase = motion::Phase::Rolling;
    // Two grounded controller ticks since the airborne roll. Estimate the
    // prior plane one displacement back, then probe the current three feet.
    auto prev = mesh.arrow(s.p - s.v + motion::Vec{0,40,0}, {0,-80,0});
    if (!prev) throw std::runtime_error("missing prior floor");
    s.old_n = prev->normal;
    constexpr double upright = .85 * .85;
    s.pose = kfrjump::projectedHeadingPose(s.old_n * (1.-upright) + motion::Vec{0,upright,0}, s.facing);
    auto probe = kfrjump::sweep(mesh, s.p, {0,-2,0}, s.pose, s.pose, {}, kfrjump::Form::Mini);
    if (!probe.contact.floor || probe.diagnostics.iteration_limit)
        throw std::runtime_error("cannot establish seed contact");
    s.contacts = probe.contact;
    s.contacts.consecutive = 3;
    s.grounded = true;
    std::cout << std::setprecision(12)
              << "frame,x,y,z,vx,vy,vz,horizontal_speed,facing,state,jump_stage,jumpfire,landed,qt\n";
    for (int f = s.frame + 1; f <= 527; ++f) {
        motion::step(s, mesh, pads[f], pads[f-1], {});
        std::cout << f << ',' << s.p.x << ',' << s.p.y << ',' << s.p.z << ','
                  << s.v.x << ',' << s.v.y << ',' << s.v.z << ',' << std::hypot(s.v.x,s.v.z)
                  << ',' << s.facing << ',' << motion::state_name(s) << ',' << s.jump_stage
                  << ',' << s.jumpfire << ',' << s.landed << ',' << s.qt << '\n';
    }
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
