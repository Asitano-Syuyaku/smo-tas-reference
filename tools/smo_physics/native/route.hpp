#pragma once
// Lost Kingdom race: from the first frame of the roll at F2 over the tree to the landing on the cliff.
// One set of inputs, its evaluation, and simulated annealing that keeps the states it can reuse.
#include "tree.hpp"

namespace smo {
/// Angles in degrees: 0 is +Z, 90 is +X. TSV ls = angle - 90.
struct Gene {
    float roll[6];        // directions at F2, 32, 62, 97, 132 and of the throw, straight lines between
    uint8_t gap[10];      // frames between the boosts
    uint8_t rolls;        // frames from F2 to the throw
    uint8_t spin;         // frames from the jump press that throws to the takeoff
    float curve;          // direction while spinning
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
    uint8_t wind;         // 0: predict the frame on which the leaves start to move. Otherwise that frame - 100, as measured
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
    const Player* start;  // after F2, rolling
    Shapes shapes, small;
    static constexpr int frame = 2;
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

struct Trace { int frame; Pad pad; float angle; int change; const Player* before; };  // optional record of the inputs

/// Evaluates a gene, reusing the state before the tree and at the third jump when they still apply.
struct Runner {
    struct Point { Player mario; Grove grove; int frame = 0, wind = 0; bool ok = false; };
    Point half, open, tree, leap;  // F97, the first takeoff, before the tree, the third jump on it
    Player last;  // on the frame of the landing
    Collider solver;
    long long frames = 0;

    template <class Log> SMO_HD bool advance(const Course& c, Point& s, Pad pad, int change, float angle, Log&& log) {
        s.grove.place();
        ++s.frame, ++frames;
        log(Trace{s.frame, pad, angle, change, &s.mario});
        if (!s.mario.step(pad, {c.meshes, s.grove.parts, c.count}, c.shapes, solver, change)) return false;
        if (solver.status != Status::Fine) return false;
        s.grove.weigh(s.mario);
        return true;
    }
    /// Away from the tree: fixed ground only.
    template <class Log> SMO_HD bool move(const Course& c, Point& s, Pad pad, float angle, Log&& log) {
        ++s.frame, ++frames;
        log(Trace{s.frame, pad, angle, 0, &s.mario});
        if (!s.mario.step(pad, {c.meshes, c.parts, c.count - 3}, c.shapes, solver, 0, &c.small) || solver.status != Status::Fine) return false;
        // The leaves move once the camera is near enough. Fitted to five measured ways down, 149 to 156.
        if (!s.wind && length(s.mario.p - V3{2850, 390, 8150}) <= 2117 + 12.f * float(s.frame - 149)) s.wind = s.frame;
        return !blocked(s.mario.p);
    }
    /// Small trees that are not in the ground mesh.
    SMO_HD static bool blocked(V3 p) {
        constexpr float at[9][3] = {{3600, 409, 12100}, {4300, 570, 11450}, {6484, 400, 11806}, {5358, 400, 10947}, {3950, 400, 10200},
                                    {5870, 500, 9550}, {5000, 360, 9550}, {5700, 430, 7450}, {3950, 530, 8300}};
        for (const auto& t : at)
            if (p.y < t[1] + 950 && length(V2{p.x - t[0], p.z - t[2]}) < 150) return true;
        return false;
    }
    static constexpr int kHalf = 97;

    /// The roll with its boosts, the throw (RC), and the first takeoff. resume: keep the state at F97.
    template <class Log> SMO_HD Result opening(const Course& c, const Gene& g, Log&& log, bool resume = false) {
        constexpr int knots[6] = {0, 30, 60, 95, 130, 160};
        Result r;
        open.ok = tree.ok = leap.ok = false;
        solver.status = Status::Fine;
        if (resume && half.ok) {
            open = half;
        } else {
            half.ok = false;
            open.mario = *c.start;
            open.frame = Course::frame;
            open.wind = 0;
        }
        const Player& m = open.mario;
        int next = 0, at = g.gap[0] + 1;
        const auto lost = [&](float cost) { return r.cost = cost + 200 - open.frame + distance(m.p), r; };
        while (open.frame < Course::frame + g.rolls) {
            const int f = open.frame + 1 - Course::frame;
            int k = 0;
            while (k < 4 && f >= knots[k + 1]) ++k;
            const float t = float(f - knots[k]) / float(knots[k + 1] - knots[k]);
            const bool last = f == g.rolls;
            const float a = last ? g.roll[5] : g.roll[k] + (g.roll[k + 1] - g.roll[k]) * (t < 1 ? t : 1);
            while (next < 10 && at < f) at += ++next < 10 ? g.gap[next] + 1 : 0;
            Pad pad{aim(a)};
            pad.shake = last || (next < 10 && at == f && f < g.rolls - 1);
            if (!move(c, open, pad, a, log)) return lost(9500);
            if (open.frame == kHalf) half = open, half.ok = true;
        }
        const V2 curve = aim(g.curve);
        if (!move(c, open, {curve, true}, g.curve, log) || m.action != Action::SpinGround) return lost(9000);
        for (int i = 1; i < g.spin; ++i) if (!move(c, open, {curve}, g.curve, log)) return lost(8700);
        if (!move(c, open, {aim(g.way[0]), true}, g.way[0], log) || !m.relaunch) return lost(8500);
        open.mario.walks = true;
        open.ok = true;
        return r;
    }
    SMO_HD static V2 aim(float angle) { return stickAngle(double(angle) - 90); }

    /// Up to the last frame before the tree is in reach.
    template <class Log> SMO_HD Result approach(const Course& c, const Gene& g, Log&& log) {
        Result r;
        tree.ok = leap.ok = false;
        if (!open.ok) return r.cost = 8e3f, r;
        solver.status = Status::Fine;
        tree.mario = open.mario;
        tree.frame = open.frame;
        tree.wind = open.wind;
        const int limit = open.frame + 110;
        int leg = 0, age = 0;
        const V2 aims[6] = {aim(g.way[0]), aim(g.way[1]), aim(g.way[2]), aim(g.way[3]), aim(g.way[4]), aim(g.way[5])};
        const Player* m = &tree.mario;
        while (tree.frame < limit) {
            ++age;
            const bool landing = m->landed;
            const int k = 2 * leg + (age > g.cut[leg]);
            const int j = landing ? least_(leg + 1, 2) * 2 : k;
            if (landing && leg == 2) return r.cost = 6000 + distance(m->p), r;
            if (!move(c, tree, {aims[j], landing || age <= g.hold[leg]}, g.way[j], log)) return r.cost = 7000 + distance(m->p) - 200 * leg, r;
            if (landing) {
                if (!m->relaunch || m->next != (leg ? Action::TJ : Action::SJ)) return r.cost = 6500 + distance(m->p) - 200 * leg, r;
                ++leg, age = 0;
            }
            if (leg == 2 && m->p.x < 3290 + 22) {
                tree.ok = true;
                tree.grove = Grove();
                for (int i = 0; i < c.count; ++i) tree.grove.parts[i] = c.parts[i];
                tree.grove.fixed = c.count - 3;
                reseed(g);
                // Without the tree in the way: how early he would come to its first leaf, and how well.
                r.speed[0] = m->speed();
                return r;
            }
            if (m->p.x < 3270) break;
        }
        return r.cost = 6400 + distance(m->p), r;
    }
    /// Time at which he passes x = 3030 on the way to the tree, in frames, with penalties for missing its first leaf.
    template <class Log> SMO_HD Result arrival(const Course& c, const Gene& g, Result r, Log&& log) {
        if (!tree.ok) return r;
        Point& s = leap;  // free here: the third jump on the tree comes later
        s.mario = tree.mario, s.frame = tree.frame;
        const Player& m = s.mario;
        const V2 to = aim(g.leaf[0]);
        while (m.p.x > 3030)
            if (s.frame > tree.frame + 30 || !move(c, s, {to}, g.leaf[0], log) || m.landed || m.body.wall.depth >= 0) return r.cost = 5500 + distance(m.p), r;
        const float t = (3030 - m.p.x) / -m.v.x, y = m.p.y - m.v.y * t, z = m.p.z - m.v.z * t;
        const auto out = [](float v, float lo, float hi) { return v < lo ? lo - v : v > hi ? v - hi : 0.f; };
        r.speed[0] = m.speed();
        r.p = {y, z, m.v.y};
        r.land = 0;
        r.cost = s.frame - t + .05f * (out(y, 1068, 1130) + out(z, 8080, 8130)) + .3f * out(m.v.y, 0, 14)
                 + .5f * out(m.speed(), 23, 40) + .1f * out(bearing(m.v.x, m.v.z), 235, 265) + 1000;
        return r;
    }
    SMO_HD static int least_(int a, int b) { return a < b ? a : b; }
    SMO_HD static float distance(V3 p) { return length(V2{p.x - 2900, p.z - 8150}) * .1f; }

    /// Give the leaves the wind of another seed. They have not met Mario yet.
    SMO_HD void reseed(const Gene& gene) {
        Grove& g = tree.grove;
        for (auto& l : g.leaves) l = Leaf1();
        g.seed = gene.seed;
        g.last = -1;
        const int start = gene.wind ? 100 + gene.wind : tree.wind ? tree.wind : tree.frame;
        if (tree.frame > start) g.wind(tree.frame - start);
        g.place(true);
        if (tree.frame >= start) g.wind(1);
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
                last = m;
                const float off = std::fabs((m.p.z - 6597) - .5f * (m.p.x - 380)), x = m.p.x;
                // Distance past the edge, in frames of a dive: with one more frame's worth he lands a frame earlier.
                const float past = ((516 - x) * .826f + (6700 - m.p.z) * .564f) / 20;
                // Never reaches a whole frame, but keeps rewarding more of it.
                r.cost = r.land - (past > 0 ? past / (past + .4f) : 0) + most(0.f, off - 35) * .3f + most(0.f, 395 - x) * .3f;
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
        Result r = opening(c, g, log);
        if (open.ok) r = approach(c, g, log);
        if (tree.ok) r = climb(c, g, log);
        return leap.ok ? finish(c, g, r, log) : r;
    }
};

struct Silent { SMO_HD void operator()(const Trace&) const {} };

SMO_HD inline uint8_t nudge(uint8_t v, int d, int lo, int hi) { const int x = int(v) + d; return uint8_t(x < lo ? lo : x > hi ? hi : x); }

/// Change one or two inputs. Returns the first part that has to run again:
/// -2 from the start, -1 from F97, 0 approach, 1 tree, 2 flight.
SMO_HD inline int least_(int a, int b) { return a < b ? a : b; }
/// Returns -2 if the inputs before F97 changed.
SMO_HD inline int mutateRoll(Gene& g, Random& r, float w) {
    switch (r.range(0, 9)) {
    case 0: case 1: { const int i = r.range(0, 5); g.roll[i] += r.normal() * 12 * w; return i < 4 ? -2 : -1; }
    case 2: { const float d = r.normal() * 6 * w; const int from = r.range(0, 5); for (int i = from; i < 6; ++i) g.roll[i] += d; return from < 4 ? -2 : -1; }
    case 3: { const int i = r.range(0, 9); int sum = 0; for (int k = 0; k < i; ++k) sum += g.gap[k] + 1;
              g.gap[i] = uint8_t(r.range(14, 23)); return sum < 95 ? -2 : -1; }
    case 4: { const int i = r.range(0, 8), d = r.range(-1, 1);  // move one boost, keep the later ones
              if (g.gap[i] + d < 14 || g.gap[i + 1] - d < 14) return -1;
              g.gap[i] = uint8_t(g.gap[i] + d), g.gap[i + 1] = uint8_t(g.gap[i + 1] - d);
              int sum = 0; for (int k = 0; k < i; ++k) sum += g.gap[k] + 1; return sum < 95 ? -2 : -1; }
    case 5: g.rolls = nudge(g.rolls, r.range(-3, 3), 100, 158); return -1;
    case 6: case 7: g.curve += r.normal() * 15 * w; return -1;
    case 8: g.spin = nudge(g.spin, r.range(-2, 2), 8, 14); return -1;
    default: g.roll[r.range(4, 5)] += r.normal() * 8 * w; return -1;
    }
}
SMO_HD inline int mutate(Gene& g, Random& r, float w, int from, bool seeds, int to = 2) {
    int first = 2;
    for (int n = r.range(1, 2); n--;) {
        const int part = r.range(from, to);
        first = part < first ? part : first;
        if (part < 0) {
            first = least_(first, mutateRoll(g, r, w));
        } else if (part == 0) {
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
    SMO_HD void run(const Course& c, Runner& runner, const Gene& seedling, Random random, int rounds, float heat, int from, float reseed, bool early = false) {
        Gene now = seedling;
        Silent quiet;
        // early: only how soon he reaches the tree counts.
        const auto rest = [&](const Gene& g, Result r) {
            return early ? runner.arrival(c, g, r, quiet) : runner.tree.ok ? runner.climb(c, g, quiet) : r;
        };
        Result r;
        if (early) {
            r = runner.opening(c, now, quiet);
            if (runner.open.ok) r = runner.approach(c, now, quiet);
            r = rest(now, r);
        } else {
            r = runner.all(c, now, quiet);
        }
        Result top = r;
        best = now;
        Runner::Point half = runner.half, open = runner.open, tree = runner.tree, leap = runner.leap;  // of the current gene
        for (int i = 0; i < rounds; ++i) {
            const float q = float(i) / float(rounds), w = 1 - .95f * q, t = heat * std::pow(.02f, q);
            Gene g = now;
            int first = mutate(g, random, w, from, random.unit() < reseed * (1 - q), early ? 0 : 2);
            if (!leap.ok && first == 2) continue;
            Result n;
            if (first <= 0) {
                if (first < 0) {
                    runner.half = half;
                    n = runner.opening(c, g, quiet, first == -1);
                } else {
                    runner.open = open;
                }
                if (runner.open.ok) n = runner.approach(c, g, quiet);
                n = rest(g, n);
            } else {
                runner.tree = tree;
                if (first == 1) {
                    if (g.seed != now.seed) runner.reseed(g);
                    n = runner.climb(c, g, quiet);
                } else {
                    runner.leap = leap;
                    n = r;
                }
            }
            if (!early && runner.leap.ok) n = runner.finish(c, g, n, quiet);
            if (n.cost <= r.cost || random.unit() < std::exp((r.cost - n.cost) / t)) {
                now = g, r = n;
                if (first < 0) half = runner.half, open = runner.open;
                if (first < 2) leap = runner.leap;
                if (first < 2) tree = runner.tree;
                if (n.cost < top.cost) top = n, best = g;
            }
        }
        result = top;
    }
};
}  // namespace smo
