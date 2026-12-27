#pragma once
// From the landing on the cliff to the switch of the Lost Kingdom race: roll and boosts, a throw out of the
// roll (RC), FJ, SJ, TJ, dive onto the upper floor, roll, RC, a jump onto the switch, spin jump, spin pound.
// Everything up to the switch is the exact model. The switch sinks under Mario; that part is a table of
// measured heights, and the time from the switch to the goal is a table of an older search.
#include "route.hpp"

namespace smo {
struct Value { float cost, x, z; };  // frames to add to the reference finish when the switch is hit at x, z

struct MidGene {
    int start;            // which landing
    float roll[4];        // stick during the three boosts and after them
    uint8_t boost[3];     // frames after the landing, then between boosts
    uint8_t rolls;        // from the third boost to the throw
    float curve;          // stick of the throw
    uint8_t spin;
    float air[6];         // FJ; SJ's first frames, then; TJ's first frames, then; dive
    uint8_t press[2];     // frames from a takeoff to the next jump input
    uint8_t cut[2];       // frames of the first direction
    uint8_t hold[3];
    uint8_t dive;         // frames from the third takeoff to the ground pound
    float top[4];         // upper floor: roll, later, throw, jump
    uint8_t up[3];        // boost, frames to the throw, spin
};
struct MidResult {
    float cost = 1e4f;
    uint16_t rc = 0, jump[3] = {}, floor = 0, rc2 = 0, leave = 0, touch = 0, press = 0;
    float speed[2] = {};
    V3 p, at;  // on the upper floor, on the switch
};
struct MidPoint { Player mario; int frame = 0; };
struct MidCourse {
    Course base;
    const MidPoint* starts;
    int startCount;
    const Value* values;
    int valueCount;
};

struct MidRunner {
    MidPoint point[4];  // the landing, first jump, third jump, upper floor
    int reached = 0;
    MidResult results[4];
    Collider solver;
    long long frames = 0;

    SMO_HD static V2 aim(float a) { return stickAngle(double(a) - 90); }
    SMO_HD static float away(V3 p, float x, float z) { return length(V2{p.x - x, p.z - z}); }
    SMO_HD static float turnOf(float a, float b) { float d = std::fmod(a - b, 360.f); return d > 180 ? d - 360 : d < -180 ? d + 360 : d; }
    template <class Log> SMO_HD bool step(const MidCourse& c, MidPoint& s, float angle, Pad pad, int change, Log&& log) {
        ++s.frame, ++frames;
        log(Trace{s.frame, pad, angle, change, &s.mario});
        pad.control = aim(angle);
        if (!s.mario.step(pad, {c.base.meshes, c.base.parts, c.base.count}, c.base.shapes, solver, change, &c.base.small)) return false;
        const V3 p = s.mario.p;
        // The enemy at (-1300, 2400, 5600) reaches a little further than his body.
        return solver.status == Status::Fine && !(p.y < 2560 && away(p, -1300, 5570) < 130) && p.y > 2330;
    }
    SMO_HD static bool airborneHit(const Player& m) { return m.body.wall.depth >= 0 || m.body.ceiling.depth >= 0; }

    template <class Log> SMO_HD MidResult run(const MidCourse& c, const MidGene& g, int from, Log&& log) {
        solver.status = Status::Fine;
        MidResult r;
        if (from > reached) from = reached;
        if (from > 0) r = results[from - 1];
        else point[0] = c.starts[g.start];
        reached = from;
        bool ok = true;
        if (reached == 0 && ok) ok = rolling(c, g, r, log);
        if (reached == 1 && ok) ok = jumps(c, g, r, log);
        if (reached == 2 && ok) ok = over(c, g, r, log);
        if (reached == 3 && ok) upper(c, g, r, log);
        if (!r.press) r.cost += 1000;  // above every finish
        return r;
    }

private:
    SMO_HD void save(const MidPoint& s, const MidResult& r) { results[reached] = r, point[++reached] = s; }

    template <class Log> SMO_HD bool rolling(const MidCourse& c, const MidGene& g, MidResult& r, Log&& log) {
        MidPoint s = point[0];
        const Player& m = s.mario;
        const int land = s.frame, b1 = land + g.boost[0], b2 = b1 + g.boost[1], b3 = b2 + g.boost[2], end = b3 + g.rolls;
        const auto cost = [&] { return r.cost = 5000 + .2f * away(m.p, -1255, 5769) - float(s.frame - land), false; };
        while (s.frame < end) {
            const int f = s.frame + 1;
            const float a = g.roll[f <= b1 ? 0 : f <= b2 ? 1 : f <= b3 ? 2 : 3];
            Pad pad;
            pad.shake = f == b1 || f == b2 || f == b3 || f == end;
            if (!step(c, s, a, pad, 0, log) || m.p.y < 2380 || m.action != Action::Roll) return cost();
        }
        Pad pad;
        pad.jump = true;
        if (!step(c, s, g.curve, pad, 0, log) || m.action != Action::SpinGround) return r.cost = 4700 + .2f * away(m.p, -1035, 5805), false;
        r.rc = uint16_t(s.frame);
        V3 cap = m.p;
        for (int i = 1; i < g.spin; ++i) {
            if (!step(c, s, g.curve, {}, 0, log)) return cost();
            if (i == 7) cap = m.p;
        }
        if (!step(c, s, g.air[0], pad, 0, log) || !m.relaunch) return cost();
        r.jump[0] = uint16_t(s.frame);
        // He must pass on the enemy's left, and so must Cappy.
        if (cap.z < 5570 && cap.x < -1300) return r.cost = 4600, false;
        const V2 d = aim(g.curve);
        const float t = most(0.f, least(700.f, dot(V2{-1300 - cap.x, 5570 - cap.z}, d)));
        const float gap = length(V2{-1300 - cap.x, 5570 - cap.z} - d * t);
        if (gap < 170) return r.cost = 4400 + (170 - gap), false;
        save(s, r);
        return true;
    }

    template <class Log> SMO_HD bool jumps(const MidCourse& c, const MidGene& g, MidResult& r, Log&& log) {
        MidPoint s = point[1];
        const Player& m = s.mario;
        for (int j = 0; j < 2; ++j) {
            const float worst = j ? 3000.f : 4000.f, tx = j ? -3050.f : -1898.f, tz = j ? 5790.f : 5850.f;
            const auto cost = [&] { return r.cost = worst + .3f * away(m.p, tx, tz), false; };
            const int takeoff = s.frame, press = takeoff + (g.press[j] > 1 ? g.press[j] : 2);
            bool passed = m.p.x <= -1300;
            while (s.frame < press + 12) {
                const int k = s.frame + 1 - takeoff;
                const bool again = s.frame + 1 >= press;
                Pad pad;
                pad.jump = again ? s.frame + 1 < press + 2 : k < g.hold[j];
                const float a = again ? g.air[j ? 3 : 1] : j == 0 ? g.air[0] : g.air[k < g.cut[0] ? 1 : 2];
                if (!step(c, s, a, pad, 0, log)) return cost();
                if (!passed && m.p.x <= -1300) { passed = true; if (m.p.z < 5570) return r.cost = worst + 400 + (5570 - m.p.z), false; }
                if (m.action <= Action::TJ && airborneHit(m) && m.body.ground.depth < 0) return cost();
                if (m.relaunch) break;
            }
            if (!m.relaunch || m.next != (j ? Action::TJ : Action::SJ)) return cost();
            // Leaving with the stick far off his way, he grabs the edge.
            if (j == 0) {
                const float off = std::fabs(turnOf(g.air[1], bearing(m.v.x, m.v.z)));
                if (off > 40) return r.cost = 3500 + off, false;
            }
            r.jump[j + 1] = uint16_t(s.frame);
            r.speed[j] = m.speed();
        }
        if (m.p.x > -2700) return r.cost = 2900 + .3f * (m.p.x + 2700), false;  // past the blocks
        save(s, r);
        return true;
    }

    template <class Log> SMO_HD bool over(const MidCourse& c, const MidGene& g, MidResult& r, Log&& log) {
        MidPoint s = point[2];
        const Player& m = s.mario;
        const int takeoff = s.frame;
        const auto cost = [&](float base) { return r.cost = base + .2f * away(m.p, -3870, 5010) + .5f * most(0.f, 3150 - m.p.y), false; };
        while (s.frame < takeoff + g.dive) {
            const int k = s.frame + 1 - takeoff;
            Pad pad;
            pad.jump = k < g.hold[2];
            if (!step(c, s, g.air[k < g.cut[1] ? 3 : 4], pad, 0, log) || m.landed || airborneHit(m)) return cost(2200);
        }
        const V3 f = m.pose.front();
        const float ahead = dot(aim(g.air[5]), unit(V2{f.x, f.z}));
        if (ahead < .05f) return r.cost = 2100 - 60 * ahead, false;  // slows the dive down
        if (!step(c, s, g.air[5], {}, int(Action::Still) + 1, log) || !step(c, s, g.air[5], {}, int(Action::Dive) + 1, log)) return cost(2200);
        for (int i = 0; i < 45; ++i) {
            if (m.landed) break;
            if (m.body.wall.depth >= 0 || !step(c, s, g.air[5], {}, 0, log)) return cost(1500);
        }
        if (!m.landed || m.p.y < 3149) return cost(1500);
        r.floor = uint16_t(s.frame);
        r.p = m.p;
        save(s, r);
        return true;
    }

    template <class Log> SMO_HD void upper(const MidCourse& c, const MidGene& g, MidResult& r, Log&& log) {
        constexpr float sx = -4450, sz = 3900;
        MidPoint s = point[3];
        Player& m = s.mario;
        const auto cost = [&](float base) { r.cost = base + .1f * away(m.p, sx, sz); };
        for (int k = 1; k <= g.up[1]; ++k) {
            float a = g.top[k <= g.up[0] + 9 ? 0 : 1];
            if (k >= g.up[0] + 4 && k < g.up[1] - 1) a += float((k % 3 - 1) * 90);  // winding up for the spin on the switch
            Pad pad;
            pad.shake = k == g.up[0] || k == g.up[1];
            if (!step(c, s, a, pad, 0, log) || m.action != Action::Roll || m.p.y < 3100 || m.body.wall.depth >= 0) return cost(1300);
        }
        const float off = std::fabs(turnOf(g.top[2], bearing(m.v.x, m.v.z)));
        if (off > 90) return cost(1250 + off);
        Pad pad;
        pad.jump = true;
        if (!step(c, s, g.top[2], pad, 0, log) || m.action != Action::SpinGround) return cost(1200);
        r.rc2 = uint16_t(s.frame);
        if (r.rc2 - r.jump[2] < 74) { r.cost = 1190 + float(74 - (r.rc2 - r.jump[2])); return; }  // Cappy is not back
        for (int i = 1; i < g.up[2] + 6 && !m.relaunch; ++i) {
            Pad p;
            p.jump = i == g.up[2] - 2;
            if (!step(c, s, g.top[2], p, 0, log) || m.p.y < 3100 || m.body.wall.depth >= 0) return cost(1150);
        }
        if (!m.relaunch) return cost(1150);
        r.leave = uint16_t(s.frame);
        // The stick cycle continues through contact, GroundSpin and both SpinJump frames.
        const auto angle = [&]() {
            constexpr int swing[3] = {0, 1, -1};
            return g.top[3] + float(swing[(s.frame - r.leave) % 3] * 90);
        };
        constexpr float top = 3266.62598f;
        for (int k = 0;; ++k) {
            if (k > 40 || !step(c, s, angle(), {}, 0, log) || airborneHit(m) || m.p.y < 3150) return cost(1000);
            if (away(m.p, sx, sz) <= 178 && m.p.y < top) break;
        }
        if (m.p.y < 3240) return cost(950 + .3f * (3240 - m.p.y));
        r.touch = uint16_t(s.frame);
        const auto input = [&](bool jump = false) {
            const float a = angle();
            Pad pad{aim(a), jump};
            ++s.frame, ++frames;
            log(Trace{s.frame, pad, a, 0, &m});
            return pad;
        };
        // The vertical trajectory of the moving platform is still an empirical approximation.
        // Contact +5, +6 and +7 are measured for the five-frame descent (tt_goal_1683.csv).
        constexpr float floor[] = {top, top, 3260.75195f, 3256.67f, 3254.11f, 3252.72632f, 3252.20142f, 3252.79468f};
        V3& p = m.p;
        p.y = top;
        bool hit = m.v.y <= 0;
        for (int k = 1; k < 30 && !hit; ++k) {
            m.switchAir(input());
            if (k == 2) p.y -= top - floor[2];
            const float low = floor[k < 6 ? k : 6];
            if (away(p, sx, sz) > 175) { r.cost = 800 + .1f * away(p, sx, sz); return; }
            hit = m.v.y <= 0 && p.y <= low;
            if (hit) p.y = low;
        }
        const int descent = s.frame - r.touch;
        m.switchAir(input(), true);
        if (descent == 5) p.y = floor[6];
        if (descent <= 2) {
            // Early contact requires one extra frame before the spin. Approximate it by coasting.
            input();
            p = p + m.v;
        }
        m.groundSpin(input(true).control);
        if (descent == 5) p.y = floor[7];
        const Pad launch = input();
        m.start(Action::SpinJump);
        m.switchAir(launch);
        m.switchAir(input());
        // Trace the input on the first pound frame so states includes the second SpinJump frame.
        log(Trace{s.frame + 1, {}, angle(), 0, &m});
        r.at = p;
        const float out = away(p, sx, sz) - 150;
        if (!hit || out > 0) { r.cost = 700 + (out > 0 ? out : 0); return; }
        r.press = uint16_t(s.frame + 2);
        float add = 1e9f;
        for (int i = 0; i < c.valueCount; ++i) {
            const Value& u = c.values[i];
            add = least(add, u.cost + .06f * most(0.f, length(V2{u.x - p.x, u.z - p.z}) - 2));
        }
        // One frame earlier needs one frame's worth (24) further along at the takeoff: reward part of the way.
        r.cost = float(r.press) + add - .3f * least(1.f, most(0.f, (150 - away(p, sx, sz)) / 150));
    }
};

SMO_HD inline int mutate(MidGene& g, Random& r, float w, int from) {
    int first = 3;
    for (int n = r.range(1, 3); n--;) {
        const int part = r.range(from, 3);
        first = least_(first, part);
        if (part == 0) {
            switch (r.range(0, 9)) {
            case 0: case 1: case 2: g.roll[r.range(0, 3)] += r.normal() * 15 * w; break;
            case 3: { const float d = r.normal() * 8 * w; for (float& a : g.roll) a += d; break; }
            case 4: g.boost[0] = nudge(g.boost[0], r.range(-1, 1), 2, 8); break;
            case 5: g.boost[r.range(1, 2)] = uint8_t(r.range(16, 26)); break;
            case 6: g.rolls = nudge(g.rolls, r.range(-3, 3), 2, 40); break;
            case 7: { const int d = r.range(-2, 2), i = r.range(0, 1);  // move a boost, keep the rest
                      g.boost[2] = nudge(g.boost[2], d, 16, 40); if (i) g.rolls = nudge(g.rolls, -d, 2, 40); else g.boost[1] = nudge(g.boost[1], -d, 16, 40); break; }
            case 8: g.curve += r.normal() * 12 * w; break;
            default: g.spin = nudge(g.spin, r.range(-1, 1), 8, 12);
            }
        } else if (part == 1) {
            switch (r.range(0, 7)) {
            case 0: g.air[0] += r.normal() * 12 * w; first = 0; break;
            case 1: g.air[1] += r.normal() * 12 * w; break;
            case 2: g.air[2] += r.normal() * 15 * w; break;
            case 3: g.press[0] = nudge(g.press[0], r.range(-2, 2), 4, 60); break;
            case 4: g.press[1] = nudge(g.press[1], r.range(-2, 2), 4, 70); break;
            case 5: g.cut[0] = nudge(g.cut[0], r.range(-3, 3), 2, 40); break;
            case 6: { const int i = r.range(0, 1); g.hold[i] = nudge(g.hold[i], r.range(-2, 2), 1, 14); break; }
            default: g.air[3] += r.normal() * 15 * w;
            }
        } else if (part == 2) {
            switch (r.range(0, 5)) {
            case 0: case 1: g.air[4] += r.normal() * 15 * w; break;
            case 2: g.air[5] += r.normal() * 20 * w; break;
            case 3: g.cut[1] = nudge(g.cut[1], r.range(-3, 3), 2, 40); break;
            case 4: g.hold[2] = nudge(g.hold[2], r.range(-2, 2), 1, 16); break;
            default: g.dive = nudge(g.dive, r.range(-2, 2), 15, 60);
            }
        } else {
            switch (r.range(0, 6)) {
            case 0: case 1: g.top[0] += r.normal() * 15 * w; break;
            case 2: g.top[1] += r.normal() * 15 * w; break;
            case 3: g.top[2] += r.normal() * 25 * w; break;
            case 4: g.top[3] += r.normal() * 10 * w; break;
            case 5: g.up[1] = nudge(g.up[1], r.range(-2, 2), 12, 36); break;
            default: if (r.range(0, 1)) g.up[0] = nudge(g.up[0], r.range(-1, 1), 2, 6); else g.up[2] = nudge(g.up[2], r.range(-1, 1), 8, 12);
            }
        }
    }
    return first;
}

struct MidChain {
    MidGene best;
    MidResult result;
    SMO_HD void run(const MidCourse& c, MidRunner& runner, const MidGene& seedling, Random random, int rounds, float heat, int from) {
        Silent quiet;
        MidGene now = seedling;
        MidResult r = runner.run(c, now, 0, quiet);
        best = now, result = r;
        MidPoint points[4];
        MidResult results[4];
        int reached = runner.reached;
        const auto put = [&](int a) { for (int i = a; i < 4; ++i) points[i] = runner.point[i], results[i] = runner.results[i]; };
        put(0);
        for (int i = 0; i < rounds; ++i) {
            const float q = float(i) / float(rounds), w = 1 - .95f * q, t = heat * std::pow(.02f, q);
            MidGene g = now;
            const int first = mutate(g, random, w, from);
            if (first > reached) continue;
            runner.reached = reached;
            // Later points were overwritten by the last try: put back those of the current gene.
            for (int k = 1; k <= first; ++k) runner.point[k] = points[k], runner.results[k - 1] = results[k - 1];
            const MidResult n = runner.run(c, g, first, quiet);
            if (n.cost <= r.cost || random.unit() < std::exp((r.cost - n.cost) / t)) {
                now = g, r = n, reached = runner.reached;
                put(0);
                if (n.cost < result.cost) result = n, best = g;
            }
        }
    }
};
}  // namespace smo
