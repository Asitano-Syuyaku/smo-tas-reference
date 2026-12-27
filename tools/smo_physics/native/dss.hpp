#pragma once
// Cascade Kingdom race: from the rise of the Triple Jump at the rock over the Cap Throw, the Cap Bounce,
// the wall jump, a second throw, the Ground Pound and the dive to the landing on the cliff corner.
#include "route.hpp"
#include "cappy.hpp"

namespace smo {
/// Angles in tenths of a degree of TSV ls, which the game rounds to whole stick steps.
struct DssGene {
    uint8_t press;      // frame of the first throw's input, after TJ+32
    uint8_t weak;       // frames of weak stick before it, up to 4
    uint16_t twist[4];  // their directions
    uint16_t aim;       // of the first throw
    uint16_t way[2];    // stick after the bounce
    uint8_t turn;       // frames of the first of them
    uint8_t rise;       // frames from the wall jump to the second Cap Throw
    uint8_t wait;       // frames of that throw
    uint8_t steer;      // whether the stick is held during it
    uint16_t aim2, way2;
    uint8_t slant;      // stick during the dive: 0 none
    uint16_t dive;
    uint32_t seed;
};
struct DssResult {
    float cost = 1e5f;
    uint16_t slide = 0, land = 0;
    V3 cappy, p, v;
    float gap = 0;      // how far inside the limits of the bounce, in u
};
struct Dss {
    const Mesh* meshes;
    const Part* parts;
    int count;
    const Player* start;  // after TJ+32
    const int* rocks;
    const V2 *full, *faint;  // stick of each tenth of a degree, full and at 0.11
    const Player::Joint* joints;  // JointRoot from animation frame 36
    const uint32_t* wide;  // triangles for the free path of the throw
    int wideCount, ground;  // and the part they belong to
    Shapes shapes, small, cappy;
    static constexpr int elapsed = 32;
};

struct DssRunner {
    Player m;
    Collider solver;
    long long frames = 0;

    template <class Log> SMO_HD DssResult all(const Dss& c, const DssGene& g, Log&& log) {
        const DssResult r = evaluate(c, g, log);
        return solver.status == Status::Fine ? r : DssResult{};
    }

    template <class Log> SMO_HD DssResult evaluate(const Dss& c, const DssGene& g, Log& log) {
        DssResult r;
        const Surroundings around{c.meshes, c.parts, c.count};
        m = c.start[g.seed];
        m.walks = m.slides = true;
        solver.status = Status::Fine;
        solver.girth = 25;  // the wall's ray is 77 long, the floor's 120
        WallInput wall;
        const int rock = c.rocks[g.seed], frame = rock + Dss::elapsed;
        int f = frame;
        const auto step = [&](V2 stick, int change, int sticks) {
            ++f, ++frames;
            const Pad pad{stick, false, false};
            log(f, sticks, change, m, true);
            const bool ok = m.step(pad, around, c.shapes, solver, change, &c.small, &wall) && solver.status == Status::Fine;
            log(f, sticks, change, m, false);
            return ok;
        };
        constexpr int kThrow = int(Action::CT) + 1, kPound = int(Action::Still) + 1, kBounce = int(Action::CatchBounce) + 1, kDive = int(Action::Dive) + 1;
        const int press = frame + g.press, ct = press + 2;
        r.cost = 9000;
        while (f + 1 < ct) {
            const int n = f + 1, k = n - (press - g.weak);
            const bool faint = k >= 0 && k < g.weak;
            if (!step(faint ? c.faint[g.twist[k]] : n >= press ? c.full[g.aim] : V2{}, 0, faint ? 10000 + g.twist[k] : n >= press ? g.aim : -1)) return r;
        }
        m.joint = c.joints[ct - 1 - rock - 36];
        for (int i = 0; i < 3; ++i) if (!step(c.full[g.aim], i ? 0 : kThrow, g.aim)) return r;
        // Cappy leaves on this frame.
        Cappy cap;
        cap.launch({around, nullptr, c.wide, c.wideCount, c.ground, 62}, c.cappy, solver, m.p,
                   Cappy::remaining(m.skew, 2), unit(V3{c.full[g.aim].x, 0, c.full[g.aim].z}), 3);
        if (cap.state == Cappy::Blocked) return r;
        r.cappy = cap.body.position;
        r.cost = 8000;
        if (cap.issue != Cappy::Known) return r;
        if (cap.state == Cappy::Slide) return r.cost += 100 * (1 - cap.facing), r;
        if (cap.state != Cappy::ThrowStay) return r;
        const auto contact = sensors(m.p, r.cappy);
        r.gap = contact.gap;
        r.cost = 7000 - most(-900.f, r.gap);
        if (!contact.bounce(true, true, false, false, false, false)) return r;
        if (!step(c.full[g.aim], kPound, g.aim)) return r;
        if (!step(c.full[g.way[0]], kBounce, g.way[0])) return r;
        r.cost = 6000;
        const int bend = press + 6 + g.turn;
        while (m.action != Action::WallSlide) {
            if (f > press + 44) return r;
            const uint16_t way = g.way[f + 1 < bend ? 0 : 1];
            if (!step(c.full[way], 0, way)) return r;
        }
        r.slide = uint16_t(f);
        if (m.p.y < 2080) return r.cost += 2080 - m.p.y, r;
        m.buffered = 5;
        const int throw2 = f + 2 + g.rise;
        while (f + 1 < throw2) if (!step(f + 1 >= throw2 - 2 ? c.full[g.aim2] : V2{}, 0, f + 1 >= throw2 - 2 ? g.aim2 : -1)) return r;
        r.cost = 5000;
        const V2 held = g.steer ? c.full[g.way2] : V2{};
        const int hold = g.steer ? g.way2 : -1;
        for (int i = 0; i < g.wait; ++i) if (!step(i ? held : c.full[g.aim2], i ? 0 : kThrow, i ? hold : g.aim2)) return r;
        if (!step({}, kPound, -1)) return r;
        const V3 goal{5441, 2648, -1549};
        float best = 1e9f;
        for (int i = 0; i < 26; ++i) {
            const int stick = g.slant && i ? g.dive : -1;
            if (!step(stick >= 0 ? c.full[stick] : V2{}, i ? 0 : kDive, stick)) break;
            // PlayerJudgeWallHitDown: a wall within CollisionHitDownAngleH (55 degrees) of the way Mario faces throws him back.
            if (m.body.wall.depth >= 0 && m.body.ground.depth < 0
                && dot(unit(V2{m.body.wall.normal.x, m.body.wall.normal.z}), unit(V2{m.pose.level().x, m.pose.level().z})) <= -.57357644f) break;
            const float gap_ = length(m.p - goal);
            best = least(best, gap_);
            if (m.body.ground.depth >= 0 && gap_ < 40 && m.p.y > 2620) {
                r.land = uint16_t(f), r.p = m.p, r.v = m.v;
                r.cost = float(f) + gap_ * .002f - least(r.gap, 10.f) * .02f;
                return r;
            }
        }
        r.cost = 3000 + best;
        return r;
    }
};

struct DssChain {
    DssGene best;
    DssResult result;

    SMO_HD static uint16_t shift(Random& random, uint16_t a, float by) {
        int x = int(a) + int(random.normal() * by * 10);
        x %= 3600;
        return uint16_t(x < 0 ? x + 3600 : x);
    }
    SMO_HD static uint8_t clamp(int x, int a, int b) { return uint8_t(x < a ? a : x > b ? b : x); }
    SMO_HD static DssGene fresh(Random& random) {
        DssGene g{};
        g.press = uint8_t(random.range(3, 8)), g.weak = uint8_t(random.range(0, int(g.press) < 5 ? int(g.press) - 1 : 4));
        for (auto& x : g.twist) x = uint16_t(random.range(0, 3599));
        g.aim = uint16_t(random.range(1500, 2200));
        g.way[0] = uint16_t(random.range(900, 2000)), g.way[1] = uint16_t(random.range(700, 2300));
        g.turn = uint8_t(random.range(3, 30)), g.rise = uint8_t(random.range(5, 27)), g.wait = uint8_t(random.range(8, 11));
        g.steer = uint8_t(random.range(0, 1)), g.aim2 = uint16_t(random.range(1000, 2000)), g.way2 = uint16_t(random.range(0, 3599));
        g.slant = uint8_t(random.range(0, 1)), g.dive = uint16_t(random.range(0, 3599));
        return g;
    }
    SMO_HD static DssGene change(Random& random, DssGene g) {
        const float by = random.unit() < .5f ? .5f : random.unit() < .5f ? 5.f : 40.f;
        for (int n = random.unit() < .6f ? 1 : 2; n; --n) switch (random.range(0, 14)) {
            case 0: g.press = clamp(int(g.press) + random.range(-1, 1), 3, 8); if (g.weak >= g.press) g.weak = uint8_t(g.press - 1); break;
            case 1: g.weak = uint8_t(random.range(0, int(g.press) < 5 ? int(g.press) - 1 : 4)); break;
            case 2: { auto& x = g.twist[random.range(0, 3)]; x = shift(random, x, by); break; }
            case 3: case 4: g.aim = shift(random, g.aim, by); break;
            case 5: case 6: { auto& x = g.way[random.range(0, 1)]; x = shift(random, x, by); break; }
            case 7: g.turn = clamp(int(g.turn) + random.range(-3, 3), 1, 40); break;
            case 8: g.rise = clamp(int(g.rise) + random.range(-3, 3), 3, 28); break;
            case 9: g.wait = clamp(int(g.wait) + random.range(-1, 1), 8, 16); break;
            case 10: g.steer ^= 1; break;
            case 11: g.aim2 = shift(random, g.aim2, by); break;
            case 12: g.way2 = shift(random, g.way2, by); break;
            case 13: g.slant ^= 1; break;
            default: g.dive = shift(random, g.dive, by);
        }
        return g;
    }
    struct Quiet { template <class... T> SMO_HD void operator()(T&&...) const {} };
    /// heat: cost that is still accepted, on average, at the start. blank: begin with a new gene.
    SMO_HD void run(const Dss& c, DssRunner& runner, DssGene g, Random random, int rounds, float heat, bool blank) {
        if (blank) { const uint32_t seed = g.seed; g = fresh(random); g.seed = seed; }
        DssResult now = runner.all(c, g, Quiet{});
        best = g, result = now;
        for (int i = 1; i < rounds; ++i) {
            const DssGene next = change(random, g);
            const DssResult r = runner.all(c, next, Quiet{});
            const float t = heat * (1 - float(i) / float(rounds)) + .001f, u = random.unit();
            if (r.cost != 1e5f && (r.cost <= now.cost || u < std::exp((now.cost - r.cost) / t))) g = next, now = r;
            if (now.cost < result.cost) best = g, result = now;
        }
    }
};
}  // namespace smo
