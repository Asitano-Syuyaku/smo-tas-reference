#pragma once
// Lost Kingdom race: from the takeoff at F156 over the tree to the landing on the cliff.
// One set of inputs, its evaluation, and simulated annealing that keeps the states it can reuse.
#include "tree.hpp"

namespace smo {
/// Angles in degrees: 0 is +Z, 90 is +X. TSV ls = angle - 90.
struct Gene {
    float way[6];         // to the tree: two directions for each of three jumps
    uint8_t cut[3];       // frame of each jump at which the second one starts
    uint8_t hold[3];      // frames the jump button stays down after each takeoff
    uint32_t seed;        // of the leaves' wind
    float leaf[5];        // up to the first jump, the second, a turn, the third, the third's first frame
    uint8_t press[3];     // frames from the checkpoint or the last takeoff to each press
    uint8_t turn;
    uint8_t flight, side; // third jump: frames to the throw, and of sideways input
    float aim, swing;     // direction of the throw and dives; of the sideways input, from the velocity
    uint8_t fall[2];      // frames from the throw, and from the bounce, to the ground pound
};
struct Result {
    float cost = 1e5f;
    uint16_t jump[3] = {}, hit = 0, land = 0;
    float speed[3] = {};
    V3 p;
};
struct Course {
    const Mesh* meshes;
    const Part* parts;  // ground and stem, then three leaves
    int count;
    const Player* start;  // after F156
    Shapes shapes;
    static constexpr int frame = 156, wind = 152;
};
struct Random {
    uint32_t s;
    SMO_HD uint32_t next() { return s ^= s << 13, s ^= s >> 17, s ^= s << 5; }
    SMO_HD float unit() { return float(next() >> 8) * (1.f / 16777216.f); }
    SMO_HD int range(int a, int b) { return a + int(next() % uint32_t(b - a + 1)); }
    SMO_HD float normal() { float t = 0; for (int i = 0; i < 6; ++i) t += unit(); return (t - 3) * 1.4142f; }
};
SMO_HD inline float bearing(float x, float z) { const float a = atan2f_(x, z) * 57.295776f; return a < 0 ? a + 360 : a; }
SMO_HD inline float turnBetween(float a, float b) { float d = std::fmod(a - b, 360.f); if (d > 180) d -= 360; if (d < -180) d += 360; return std::fabs(d); }

struct Trace { int frame; Pad pad; float angle; int change; };  // optional record of the inputs

/// Evaluates a gene, reusing the state before the tree and at the third jump when they still apply.
struct Runner {
    struct Point { Player mario; Grove grove; int frame = 0; bool ok = false; };
    Point tree, leap;
    Collider solver;
    long long frames = 0;

    template <class Log> SMO_HD bool advance(const Course& c, Point& s, Pad pad, int change, float angle, Log&& log) {
        s.grove.place();
        ++s.frame, ++frames;
        log(Trace{s.frame, pad, angle, change});
        if (!s.mario.step(pad, {c.meshes, s.grove.parts, c.count}, c.shapes, solver, change)) return false;
        if (solver.status != Status::Fine) return false;
        s.grove.weigh(s.mario);
        return true;
    }
    SMO_HD static V2 aim(float angle) { return stickAngle(double(angle) - 90); }

    /// Up to the last frame before the tree is in reach.
    template <class Log> SMO_HD Result approach(const Course& c, const Gene& g, Log&& log) {
        Result r;
        tree.ok = leap.ok = false;
        solver.status = Status::Fine;
        tree.mario = *c.start;
        tree.frame = Course::frame;
        tree.grove = Grove();
        for (int i = 0; i < c.count; ++i) tree.grove.parts[i] = c.parts[i];
        tree.grove.fixed = c.count - 3;
        tree.grove.seed = g.seed;
        tree.grove.wind(Course::frame - Course::wind);
        tree.grove.place(true);
        tree.grove.wind(1);
        int leg = 0, age = 0;
        const V2 aims[6] = {aim(g.way[0]), aim(g.way[1]), aim(g.way[2]), aim(g.way[3]), aim(g.way[4]), aim(g.way[5])};
        const Player* m = &tree.mario;
        while (tree.frame < 262) {
            ++age;
            const bool landing = m->landed;
            const int k = 2 * leg + (age > g.cut[leg]);
            const int j = landing ? least_(leg + 1, 2) * 2 : k;
            if (landing && leg == 2) return r.cost = 6000 + distance(m->p), r;
            if (!advance(c, tree, {aims[j], landing || age <= g.hold[leg]}, 0, g.way[j], log)) return r.cost = 7000 + distance(m->p), r;
            if (landing) {
                if (!m->relaunch || m->next != (leg ? Action::TJ : Action::SJ)) return r.cost = 6500 + distance(m->p) - 200 * leg, r;
                ++leg, age = 0;
            }
            if (leg == 2 && m->p.x < 3290 + 22) {
                tree.ok = true;
                return r;
            }
            if (m->p.x < 3270) break;
        }
        return r.cost = 6400 + distance(m->p), r;
    }
    SMO_HD static int least_(int a, int b) { return a < b ? a : b; }
    SMO_HD static float distance(V3 p) { return length(V2{p.x - 2900, p.z - 8150}) * .1f; }

    /// Give the leaves the wind of another seed. They have not met Mario yet.
    SMO_HD void reseed(uint32_t seed) {
        Grove& g = tree.grove;
        for (auto& l : g.leaves) l = Leaf1();
        g.seed = seed;
        g.wind(tree.frame - Course::wind);
        g.place(true);
        g.wind(1);
    }

    /// The three jumps on the tree. The cost estimates the landing frame.
    template <class Log> SMO_HD Result climb(const Course& c, const Gene& g, Log&& log) {
        Result r;
        leap.ok = false;
        if (!tree.ok) return r.cost = 6e3f, r;
        solver.status = Status::Fine;
        leap.mario = tree.mario, leap.grove = tree.grove, leap.frame = tree.frame;
        const Player& m = leap.mario;
        int stage = 0, age = 0;
        for (int i = 0; i < 80; ++i, ++age) {
            const bool press = stage < 3 && age == g.press[stage];
            const float a = stage == 0 ? g.leaf[press ? 1 : 0] : stage == 1 ? g.leaf[press ? 2 : 1]
                          : stage == 3 || press ? g.leaf[4] : g.leaf[age < g.turn ? 2 : 3];
            if (!advance(c, leap, {aim(a), press || stage == 3}, 0, a, log)) return r.cost = 3300.f - 600 * stage, r;
            if (stage == 0 && m.body.wall.part == 1 && m.body.wall.depth >= 0 && m.p.y < 1080) return r.cost = 3500, r;  // climbs the trunk
            if (stage == 3) {  // first frame of the third jump
                const float h = r.speed[2] = m.speed();
                if (m.v.y < 24.5f || m.p.y < 1250 || m.p.x > 2800) return r.cost = 1500 + (24 - h) * 10, r;
                const float D = length(V2{m.p.x - 490, m.p.z - 6655}), to = bearing(490 - m.p.x, 6655 - m.p.z);
                leap.ok = true;
                r.p = m.p;
                r.cost = 600 + leap.frame + D / 22 + 1.05f * (24 - h) + .12f * turnBetween(bearing(m.v.x, m.v.z) - 14, to)
                       + most(0.f, 1489 - m.p.y) * .03f;
                return r;
            }
            if (m.relaunch) {
                if (int(m.next) != stage) return r.cost = 3000.f - 600 * stage, r;
                r.jump[stage++] = uint16_t(leap.frame), age = -1;
            } else {
                if (m.action <= Action::TJ && m.age == 1 && stage) {
                    const float h = r.speed[stage - 1] = m.speed();
                    if (stage == 1 && h < 20) return r.cost = 2700 + (24 - h) * 10, r;
                    if (stage == 2 && (h < 18 || m.v.y < 20.5f)) return r.cost = 2100 + (24 - h) * 10, r;
                }
                if (stage < 3 && age > g.press[stage] + 7) return r.cost = 3400.f - 600 * stage + (stage ? 0 : distance(m.p)), r;
            }
            if (m.p.y < 950 && m.v.y <= 0) return r.cost = 3300.f - 600 * stage, r;
        }
        return r.cost = 3300, r;
    }

    /// Third jump, throw, dive, bounce off Cappy, dive, and landing.
    template <class Log> SMO_HD Result finish(const Course& c, const Gene& g, Result r, Log&& log) {
        if (!leap.ok) return r;
        Point s = leap;
        const Player& m = s.mario;
        const int takeoff = s.frame - 1, thrown = takeoff + g.flight + 1;
        const float side = bearing(m.v.x, m.v.z) + g.swing;
        const V2 sideways = aim(side), ahead = aim(g.aim);
        r.cost = 590;
        const auto fly = [&](float a, V2 v, bool jump, int change = 0) { return advance(c, s, {v, jump}, change, a, log); };
        const auto lost = [&] { return m.p.y < 1350 || m.landed || m.body.wall.depth >= 0; };
        while (s.frame < thrown) {
            const int t = s.frame + 1 - takeoff;
            const bool out = t <= 1 + g.side;
            if (!fly(out ? side : g.aim, out ? sideways : ahead, t < 15) || lost()) return r.cost = 580, r;
        }
        const V3 from = m.p, direction = unit(V3{ahead.x, 0, ahead.z});
        const bool held = g.fall[0] > 16;
        const V3 cap = from + direction * (held ? 597.f : 636.f) + V3{0, 72, 0};
        for (int i = 1; i <= g.fall[0]; ++i)
            if (!fly(g.aim, ahead, false, i == 1 ? int(Action::CT) + 1 : 0) || lost()) return r.cost = 570, r;
        if (!fly(g.aim, ahead, false, int(Action::Still) + 1) || !fly(g.aim, ahead, false, int(Action::Dive) + 1)) return r;
        float near = 1e9f;
        int bounce = 0;
        for (int i = 0; i < 45 && !bounce; ++i) {
            const V3 d = m.p - cap;
            const bool touch = held ? length(V2{d.x, d.z}) <= 80 && std::fabs(d.y) <= 81 : length(d) <= 49.5f;
            near = least(near, length(d));
            if (touch && s.frame + 1 - thrown >= 10) bounce = s.frame + 1;
            if (!fly(g.aim, ahead, false, bounce ? int(Action::CapBounce) + 1 : 0)) return r;
            if (lost()) return r.cost = 520 + least(60.f, near * .1f), r;
        }
        if (!bounce) return r.cost = 520 + least(60.f, near * .1f), r;
        r.hit = uint16_t(bounce);
        for (int i = 1; i <= g.fall[1]; ++i)
            if (!fly(g.aim, ahead, false) || lost()) return r.cost = 500, r;
        if (!fly(g.aim, ahead, false, int(Action::Still) + 1) || !fly(g.aim, ahead, false, int(Action::Dive) + 1)) return r;
        for (int i = 0; i < 45; ++i) {
            r.p = m.p;
            const auto miss = [&] { return 460 + most(0.f, 2400 - m.p.y) * .06f + length(V2{m.p.x - 515, m.p.z - 6686}) * .02f; };
            if (m.body.ground.depth >= 0 && m.p.y > 2399) {
                r.land = uint16_t(s.frame);
                const float off = std::fabs((m.p.z - 6597) - .5f * (m.p.x - 380)), x = m.p.x;
                // Distance past the edge, in frames of a dive: with one more frame's worth he lands a frame earlier.
                const float past = ((516 - x) * .826f + (6700 - m.p.z) * .564f) / 20;
                r.cost = r.land - most(0.f, least(.95f, past)) + most(0.f, off - 35) * .3f + most(0.f, 395 - x) * .3f;
                return r;
            }
            // PlayerJudgeWallHitDown: a wall within 55 degrees of head-on ends the dive.
            if (m.body.wall.depth >= 0) {
                const V3 f = unit(V3{m.pose.front().x, 0, m.pose.front().z});
                V3 n = m.body.wall.normal;
                n.y = 0;
                if (tryNormalize(n) && dot(n, f) <= -.573576436f) return r.cost = miss(), r;
            }
            if (m.landed || m.p.y < 1700 || !fly(g.aim, ahead, false)) return r.cost = miss(), r;
        }
        return r;
    }
    template <class Log> SMO_HD Result all(const Course& c, const Gene& g, Log&& log) {
        Result r = approach(c, g, log);
        if (tree.ok) r = climb(c, g, log);
        return leap.ok ? finish(c, g, r, log) : r;
    }
};

struct Silent { SMO_HD void operator()(const Trace&) const {} };

SMO_HD inline uint8_t nudge(uint8_t v, int d, int lo, int hi) { const int x = int(v) + d; return uint8_t(x < lo ? lo : x > hi ? hi : x); }

/// Change one or two inputs. Returns the first part that has to run again: 0 approach, 1 tree, 2 flight.
SMO_HD inline int mutate(Gene& g, Random& r, float w, int from, bool seeds) {
    int first = 2;
    for (int n = r.range(1, 2); n--;) {
        const int part = r.range(from, 2);
        first = part < first ? part : first;
        if (part == 0) {
            const int k = r.range(0, 9);
            if (k < 6) g.way[k] += r.normal() * 12 * w;
            else if (k < 8) { const int i = r.range(0, 2); g.cut[i] = nudge(g.cut[i], r.range(-3, 3), 0, 40); }
            else { const int i = r.range(0, 2); g.hold[i] = nudge(g.hold[i], r.range(-2, 2), 0, 11); }
        } else if (part == 1) {
            switch (r.range(0, 10)) {
            case 0: g.press[0] = nudge(g.press[0], r.range(-2, 2), 1, 40); break;
            case 1: g.press[1] = nudge(g.press[1], r.range(-2, 2), 2, 14); break;
            case 2: g.press[2] = nudge(g.press[2], r.range(-3, 3), 3, 30); break;
            case 3: g.turn = nudge(g.turn, r.range(-4, 4), 0, 30); break;
            case 4: if (seeds) { g.seed = r.next(); break; } [[fallthrough]];
            case 5: g.leaf[0] += r.normal() * 8 * w; break;
            case 6: case 7: g.leaf[1] += r.normal() * 20 * w; break;
            case 8: g.leaf[2] += r.normal() * 25 * w; break;
            case 9: g.leaf[3] += r.normal() * 20 * w; break;
            default: g.leaf[4] += r.normal() * 15 * w;
            }
        } else {
            switch (r.range(0, 6)) {
            case 0: g.flight = nudge(g.flight, r.range(-2, 2), 22, 56); break;
            case 1: g.side = nudge(g.side, r.range(-3, 3), 0, 50); break;
            case 2: case 3: g.aim += r.normal() * 4 * w; break;
            case 4: g.fall[0] = nudge(g.fall[0], r.range(-2, 2), 9, 22); break;
            case 5: g.fall[1] = nudge(g.fall[1], r.range(-2, 2), 1, 26); break;
            default: g.swing += r.normal() * 6 * w;
            }
        }
    }
    return first;
}

/// One annealing run. budget counts simulated frames.
struct Chain {
    Gene best;
    Result result;
    SMO_HD void run(const Course& c, Runner& runner, const Gene& seedling, Random random, int rounds, float heat, int from, float reseed) {
        Gene now = seedling;
        Silent quiet;
        Result r = runner.all(c, now, quiet), top = r;
        best = now;
        Runner::Point tree = runner.tree, leap = runner.leap;  // of the current gene
        for (int i = 0; i < rounds; ++i) {
            const float q = float(i) / float(rounds), w = 1 - .95f * q, t = heat * std::pow(.02f, q);
            Gene g = now;
            int first = mutate(g, random, w, from, random.unit() < reseed * (1 - q));
            if (!leap.ok && first == 2) continue;
            Result n;
            if (first == 0) {
                n = runner.approach(c, g, quiet);
                if (runner.tree.ok) n = runner.climb(c, g, quiet);
            } else {
                runner.tree = tree;
                if (first == 1) {
                    if (g.seed != now.seed) runner.reseed(g.seed);
                    n = runner.climb(c, g, quiet);
                } else {
                    runner.leap = leap;
                    n = r;
                }
            }
            if (runner.leap.ok) n = runner.finish(c, g, n, quiet);
            if (n.cost <= r.cost || random.unit() < std::exp((r.cost - n.cost) / t)) {
                now = g, r = n;
                if (first < 2) leap = runner.leap;
                if (first < 2) tree = runner.tree;
                if (n.cost < top.cost) top = n, best = g;
            }
        }
        result = top;
    }
};
}  // namespace smo
