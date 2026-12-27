// Distance-ranked QT Roll sweep (F528..614) from measured F527 seeds.
// Same pulse rule as roll_sweep.cpp; adds the a->b switch frame and finer b.
// Score: estimated F624 position (F614 + 10F of SpinCap at 0.994*|v614| along v614)
// to the rock takeoff target (6190, -755). Smaller is better.
// usage: roll_sweep2 MESH SEEDS SHARD [smoke]   (shard: seed = id/4, X = 542 + id%4)
#include "motion.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <vector>
using namespace kfr;
using namespace motion;
struct Trial { State s; input::Pad last; double lo = 100, hi = 0, nearObs = 1000; };
struct Row { double d; int a, b, sw, j, k, l; double lo, hi, x, y, z, ex, ez; };
int main(int argc, char **argv) {
    if (argc < 4) return 1;
    const auto mesh = kfrgeo::Mesh::load(argv[1], kfrgeo::MiniFloor::AllInclines);
    const int id = std::stoi(argv[3]), x = 542 + id % 4;
    Trial root; auto &s = root.s;
    std::ifstream in(argv[2]); double jf, w;
    for (int z = 0; z <= id / 4; z++)
        if (!(in >> jf >> w >> s.p.x >> s.p.y >> s.p.z >> s.v.x >> s.v.y >> s.v.z >> s.facing)) return 2;
    s.frame = 527; s.phase = Phase::Rolling;
    s.contacts.floor = s.grounded = s.rolling_hop = true; s.contacts.consecutive = 4;
    s.pose = kfrjump::upFacingPose({0, 1, 0}, s.facing);
    root.last.mode = input::StickMode::Absolute; root.last.y = root.last.x = root.last.zl = true;
    const Profile prof{};
    auto run = [&](Trial t, int f1, int f2, int a, int j, int k, int l) {
        input::Pad u; u.mode = input::StickMode::Absolute; u.zl = true; input::set_polar(u, 1, a);
        for (int f = f1; f <= f2; f++) {
            u.y = f <= x; u.x = f == x;
            u.shake = f == x + 1 || f == j || f == j + 7 || f == k || f == k + 7 || f == l || (f == l + 7 && f <= 608);
            step(t.s, mesh, u, t.last, prof); t.last = u;
            double v = std::hypot(t.s.v.x, t.s.v.z); t.lo = std::min(t.lo, v); t.hi = std::max(t.hi, v);
            if (f >= 560 && f < 590) t.nearObs = std::min(t.nearObs, std::hypot(t.s.p.x - 8270, t.s.p.z - 795));
        }
        return t;
    };
    long n = 0, valid = 0;
    std::vector<Row> top;
    auto keep = [&](const Row &r) {
        top.push_back(r);
        if (top.size() > 400) {
            std::sort(top.begin(), top.end(), [](auto &p, auto &q) { return p.d < q.d; });
            top.resize(200);
        }
    };
    const bool smoke = argc > 4;
    for (int a = 90; a <= 248; a += 2)
    for (int j = x + 14; j <= x + 18; j++)
    for (int sw : {567, 571, 575}) {
        auto s1 = run(root, 528, sw - 1, a, j, 0, 0);
        for (int b = 90; b <= 240; b += 5)
        for (int k = j + 15; k <= j + 21; k++) {
            if (k + 14 < sw) continue;
            auto s2 = run(s1, sw, k + 14, b, j, k, 0);
            for (int l = k + 15; l <= k + 22; l++) {
                if (smoke && n >= 16) goto done;
                auto t = run(s2, k + 15, 614, b, j, k, l); n++;
                auto p = t.s.p; const double hv = std::hypot(t.s.v.x, t.s.v.z);
                if (!(t.nearObs >= 150 && p.y > 990 && p.y < 1080 && hv > 1)) continue;
                valid++;
                const double ex = p.x + 10 * 0.994 * t.s.v.x, ez = p.z + 10 * 0.994 * t.s.v.z;
                keep({std::hypot(ex - 6190, ez + 755), a, b, sw, j, k, l, t.lo, t.hi, p.x, p.y, p.z, ex, ez});
            }
        }
    }
done:
    std::sort(top.begin(), top.end(), [](auto &p, auto &q) { return p.d < q.d; });
    if (top.size() > 200) top.resize(200);
    std::printf("count %d %ld %ld\n", id, n, valid);
    for (auto &r : top)
        std::printf("%d %.1f %.0f %d %d %d %d %d %d %d %.4f %.4f %.2f %.2f %.2f %.2f %.2f %.3f\n", id, jf, w, x, r.a, r.b, r.sw,
                    r.j, r.k, r.l, r.lo, r.hi, r.x, r.y, r.z, r.ex, r.ez, r.d);
}
