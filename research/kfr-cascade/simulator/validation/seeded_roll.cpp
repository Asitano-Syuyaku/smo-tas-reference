// Offline single-trial diagnostic for the F527 QT route only.
// stdin: x y z vx vy vz facing, from one LunaKit F527 sample.
#include "motion.hpp"
#include <cmath>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
using namespace kfr;
int main(int argc, char **argv) try {
    if (argc != 3 && !(argc == 4 && std::string(argv[3]) == "--legacy"))
        throw std::runtime_error("usage: seeded_roll MESH TSV [--legacy] < seed");
    const auto mode = argc == 4 ? kfrgeo::MiniFloor::SteepOnly : kfrgeo::MiniFloor::AllInclines;
    auto mesh = kfrgeo::Mesh::load(argv[1], mode);
    auto pads = input::parse_file(argv[2]);
    if (pads.size() <= 614 || !pads[527].zl || !pads[527].x)
        throw std::runtime_error("expected QT Roll at F527 and inputs through F614");
    motion::State s;
    if (!(std::cin >> s.p.x >> s.p.y >> s.p.z >> s.v.x >> s.v.y >> s.v.z >> s.facing))
        throw std::runtime_error("missing F527 sample");
    s.frame = 527;
    s.phase = motion::Phase::Rolling;
    s.contacts.floor = s.grounded = s.rolling_hop = true;
    s.contacts.consecutive = 4;
    s.pose = kfrjump::upFacingPose({0, 1, 0}, s.facing);
    motion::Profile profile{};
    std::cout << std::setprecision(12) << "frame,x,y,z,horizontal_speed\n";
    int last = 0;
    for (int f = 528; f <= 614; f++) {
        auto &p = pads[f];
        // Only the tested vertical right-hand pulses. ay=-2 and ay=0 both give |ay+1|=1.
        const auto &r = p.right.accel;
        if (p.left.accel != input::Sensor{}.accel || r[0] != 0 || r[2] != 0 ||
            (r[1] != 0 && r[1] != -2 && r[1] != 3))
            throw std::runtime_error("unsupported motion waveform");
        p.shake = r[1] == 3;
        if (p.shake) {
            if (f - last == 6) {
                p.shake = false;
            } else if (f - last < 7)
                throw std::runtime_error("overlapping motion peaks");
            last = f;
        }
        motion::step(s, mesh, p, pads[f - 1], profile);
        std::cout << f << ',' << s.p.x << ',' << s.p.y << ',' << s.p.z << ','
                  << std::hypot(s.v.x, s.v.z) << '\n';
    }
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
