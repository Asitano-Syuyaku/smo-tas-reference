#pragma once
#include "arena.hpp"

namespace smo {
/// A run of equal inputs: the stick and the buttons of two recorded pads. angle: tenths of a degree, -1 as recorded.
struct Segment { int duration, stick, buttons, angle; };
/// TSV ls(radius; degrees) of a recorded pad. radius 0: neutral, -1: not an absolute direction.
struct Dial { float degrees, radius; };
struct Task {
    Arena arena;
    const Player* start;
    const Target* targets;
    const Segment* original;
    const Controller* pads;
    const Dial* dials;
    int frame, goals, count;
    int last = 1 << 30;  // a candidate ends here at the latest: how far does it get by then?
    int first = 0;  // SMO_FIRST: the segments before this one stay as they are
};
struct Score {
    int frame = 0, stage = 0, reason = 0, capIssue = 0;
    float cost = 1e20f;
    V3 p, v;
    uint32_t hash = 2166136261u;
    SMO_HD void record(const Player& m) {
        p = m.p, v = m.v;
        for (int i = 0; i < 3; ++i) {
            union Bits { float f; uint32_t u; };
            hash = (hash ^ Bits{p[i]}.u)*16777619u;
            hash = (hash ^ Bits{v[i]}.u)*16777619u;
        }
        hash = (hash ^ uint32_t(m.action))*16777619u;
    }
};
struct Progress {
    Live live;
    Score score;
    float best = 1.e9f, last = 0, early = 0;
    bool capture = false;

    SMO_HD void update(const Task& t) {
        Player& m = live.sim.m;
        ++score.frame;
        if (capture) m.v = {}, score.stage = t.goals;
        else {
            const Target& target = t.targets[score.stage];
            const float d = target.gap(m);
            best = least(best,d);
            if (target.reached(m,d)) {
                // Among equal frames: near the target one frame ago, far past it now, early at the ones before.
                const float past = target.grounded ? m.body.ground.depth : -d, size = target.radius+50;
                if (score.stage+1 < t.goals) early -= .02f*(score.frame-t.frame);
                else early += .2f*most(0.f,past)/(most(0.f,past)+20) - .5f*least(1.f,most(0.f,last+target.radius)/size);
                capture = target.capture && score.stage+1 == t.goals;
                if (!capture) ++score.stage;
                best = 1.e9f;
            }
            last = d;
        }
        score.capIssue = live.sim.unobserved;
        score.record(m);
        score.cost = score.stage == t.goals ? score.frame-early
            : (t.goals-score.stage)*100000.f + least(90000.f,most(0,best));
    }
};

// Scratch and the checkpoint are per chain, in global memory on the device.
struct Experiment {
    Collider solver, capSolver;
    Score* history = nullptr;
    Progress state, saved;
    int at;
    long long frames;
    uint32_t random;
    SMO_HD uint32_t next() {
        random ^= random << 13;
        random ^= random >> 17;
        return random ^= random << 5;
    }
    // The candidate being played: its segment, the frames left in it, and whether it started at the beginning.
    int segment, left;
    bool first;
    Controller pad;

    SMO_HD void begin(const Task& t, bool fromStart) {
        first = fromStart;
        if (first) {
            state = Progress{};
            state.live.begin(t.arena,*t.start);
            state.score.frame = t.frame;
        } else state = saved;
        solver.status = capSolver.status = Status::Fine;
        capSolver.girth = 25;
        solver.girth = 25;
        solver.depth = 0;
        segment = first ? 0 : at;
        left = 0;
    }

    /// Play one frame. True once the candidate has ended.
    SMO_HD bool frame(const Task& t, const Segment* gene, bool trace) {
        if (!left) {
            // Wall and ledge checks read the previous collision query on contact and in a fall.
            if (first && segment == at) {
                const Player& m = state.live.sim.m;
                if (m.body.wall.depth >= 0 || m.action == Action::Fall || m.action == Action::CT || m.action == Action::WallSlide) ++at;
                else saved = state;
            }
            const Segment s = gene[segment];
            pad = t.pads[s.buttons];
            pad.stick = t.pads[s.stick].stick;
            pad.raw = t.pads[s.stick].raw;
            if (s.angle >= 0) {
                const double a = s.angle*.1*(3.14159265358979323846/180), r = t.dials[s.stick].radius > 0 ? t.dials[s.stick].radius : 1;
                pad.stick = stickAngle(s.angle*.1,r);
                pad.raw = {int(32767*r*std::cos(a))/32767.f,int(32767*r*std::sin(a))/32767.f};
            }
            left = s.duration;
        }
        ++frames;
        bool ended = !state.live.step(t.arena,pad,solver,capSolver);
        if (ended) {
            state.score.reason = state.live.sim.reason;
            state.score.cost = 1.e20f;
        } else {
            state.update(t);
            if (history) history[state.live.time-1] = state.score;
#ifndef __CUDA_ARCH__
            if (trace) {
                const Player& m = state.live.sim.m;
                std::printf("%d %d %.9g %.9g %.9g %.9g %.9g %.9g\n",state.score.frame,int(m.action),
                            m.p.x,m.p.y,m.p.z,m.v.x,m.v.y,m.v.z);
            }
#endif
            ended = state.score.stage == t.goals || state.score.frame >= t.last;
        }
        if (ended) {
            if (first && segment < at) at = -1;
            return true;
        }
        return !--left && ++segment == t.count;
    }

    SMO_HD Score run(const Task& t, const Segment* gene, bool fromStart, bool trace) {
        begin(t,fromStart);
        while (!frame(t,gene,trace)) {}
        return state.score;
    }

    // What the last proposal replaced, oldest first.
    struct Edit { int at; Segment was; };
    Edit edits[16];
    int edited;
    SMO_HD Segment* touch(Segment* gene, int j) {
        if (edited == 16) return nullptr;
        edits[edited++] = {j,gene[j]};
        return gene+j;
    }
    SMO_HD void undo(Segment* gene) {
        while (edited) --edited, gene[edits[edited].at] = edits[edited].was;
    }

    SMO_HD void turn(const Task& t, Segment& s, int by) {
        const Dial& dial = t.dials[s.stick];
        if (dial.radius < 0) return;  // not an absolute direction
        if (s.angle < 0) s.angle = dial.radius > 0 ? int(dial.degrees*10+.5f) : int(next()%3600);
        s.angle = ((s.angle+by)%3600+3600)%3600;
    }

    /// One change at segment `from` or later. Nothing here knows the course.
    SMO_HD void change(const Task& t, Segment* gene, int from) {
        const int j = from+int(next()%(t.count-from)), kind = int(next()%16), n = 1+int(next()%3);
        const bool up = next()%2;
        Segment* s = touch(gene,j);
        if (!s) return;
        if (kind < 8) {
            constexpr int sizes[] = {1, 3, 10, 30, 100, 300};
            const int size = sizes[next()%6], by = (1+int(next()%size))*(up ? 1 : -1);
            turn(t,*s,by);
            // Also steer the segments after it by the same amount.
            if (kind >= 5) for (int k = j+1; k < t.count && k <= j+n; ++k) {
                Segment* more = touch(gene,k);
                if (!more) return;
                turn(t,*more,by);
            }
        } else if (kind < 11) {
            // Move the boundary to the next segment. What follows keeps its time.
            if (j+1 == t.count) return;
            Segment* more = touch(gene,j+1);
            if (!more) return;
            Segment& from = up ? *more : *s, &to = up ? *s : *more;
            const int moved = n < from.duration ? n : from.duration-1;
            from.duration -= moved, to.duration += moved;
        } else if (kind < 14) s->duration = up ? s->duration+n : s->duration > n ? s->duration-n : 1;
        else {
            const int src = int(next()%t.count);
            if (kind == 14) s->stick = src, s->angle = t.original[src].angle;
            else s->buttons = src;
        }
    }

    /// The original with a few changes, from the start. Most of these fail somewhere, which is the point.
    SMO_HD void prepare(const Task& t, Segment* gene, int changes, uint32_t seed) {
        frames = 0;
        random = (seed+1)*2654435761u | 1;
        for (int i = 0; i < 8; ++i) next();
        for (int i = 0; i < t.count; ++i) gene[i] = t.original[i];
        if (t.first < t.count)
            for (int i = 0; i < changes; ++i) edited = 0, change(t,gene,t.first);
        at = t.count;
        begin(t,true);
    }
    SMO_HD bool play(const Task& t, const Segment* gene) {
        while (!frame(t,gene,false)) {}
        return false;
    }
    SMO_HD Score sample(const Task& t, Segment* gene, int changes, uint32_t seed) {
        prepare(t,gene,changes,seed);
        play(t,gene);
        return state.score;
    }

    // Annealing from the checkpoint. round is -1 while the original is played.
    Score current, result;
    int round;

    SMO_HD void start(const Task& t, const Segment* base, Segment* gene, Segment* best, int rounds, uint32_t seed, uint32_t group) {
        frames = 0;
        // The chains of a group share the checkpoint, so that a warp plays the same part of the course.
        random = (group+1)*2654435761u | 1;
        for (int i = 0; i < 8; ++i) next();
        at = rounds && t.first < t.count ? t.first+int(next()%(t.count-t.first)) : t.count;
        random = seed*2654435761u | 1;
        for (int i = 0; i < 8; ++i) next();
        for (int i = 0; i < t.count; ++i) gene[i] = best[i] = base[i];
        round = -1;
        begin(t,true);
    }

    /// A candidate has ended: keep or undo its change, then set up the next one. False after the last round.
    SMO_HD bool settle(const Task& t, Segment* gene, Segment* best, int rounds) {
        const Score candidate = state.score;
        if (round < 0) {
            result = current = candidate;
            if (at < 0 || at >= t.count) return false;
        } else {
            const float heat = 2.f*(1.f-float(round)/rounds);
            const float u = float(next() >> 8)*(1.f/16777216);
            if (!candidate.reason && (candidate.cost <= current.cost ||
                    (candidate.stage == current.stage && u < std::exp((current.cost-candidate.cost)/heat)))) {
                current = candidate;
                if (current.cost < result.cost) {
                    result = current;
                    for (int i = 0; i < t.count; ++i) best[i] = gene[i];
                }
            } else undo(gene);
        }
        if (++round >= rounds) return false;
        edited = 0;
        change(t,gene,at);
        if (next()%3 == 0) change(t,gene,at);
        if (next()%6 == 0) change(t,gene,at);
        begin(t,false);
        return true;
    }

    /// Play one candidate to its end. On the device every chain does this once per launch: the threads of a warp
    /// start each candidate together at the same checkpoint, four times as fast as letting them drift apart.
    /// False once the search is over.
    SMO_HD bool advance(const Task& t, Segment* gene, Segment* best, int rounds, bool trace) {
        while (!frame(t,gene,trace)) {}
        return settle(t,gene,best,rounds);
    }

    SMO_HD Score search(const Task& t, const Segment* base, Segment* gene, Segment* best, int rounds, uint32_t seed, uint32_t group, bool trace) {
        start(t,base,gene,best,rounds,seed,group);
        while (advance(t,gene,best,rounds,trace)) {}
        return result;
    }
};
}  // namespace smo
