#pragma once
#include "arena.hpp"

namespace smo {
struct Segment { int duration, stick, buttons; };
struct Task {
    Arena arena;
    const Player* start;
    const Target* targets;
    const Segment* original;
    const Controller* pads;
    int frame, goals, count;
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
    float best = 1.e9f;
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
                capture = target.capture && score.stage+1 == t.goals;
                if (!capture) ++score.stage;
                best = 1.e9f;
            }
        }
        score.capIssue = live.sim.unobserved;
        score.record(m);
        score.cost = score.stage == t.goals ? float(score.frame)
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
    SMO_HD Score run(const Task& t, const Segment* gene, bool first, bool trace) {
        if (first) {
            state = Progress{};
            state.live.begin(t.arena,*t.start);
            state.score.frame = t.frame;
        } else state = saved;
        solver.status = capSolver.status = Status::Fine;
        capSolver.girth = 25;
        solver.girth = 25;
        solver.depth = 0;
        for (int j = first ? 0 : at; j < t.count; ++j) {
            // Wall and ledge checks read the previous collision query on contact and in a fall.
            if (first && j == at) {
                const Player& m = state.live.sim.m;
                if (m.body.wall.depth >= 0 || m.action == Action::Fall || m.action == Action::CT || m.action == Action::WallSlide) ++at;
                else saved = state;
            }
            const Segment s = gene[j];
            Controller pad = t.pads[s.buttons];
            pad.stick = t.pads[s.stick].stick;
            pad.raw = t.pads[s.stick].raw;
            for (int n = 0; n < s.duration; ++n) {
                ++frames;
                if (!state.live.step(t.arena,pad,solver,capSolver)) {
                    state.score.reason = state.live.sim.reason;
                    state.score.cost = 1.e20f;
                    if (first && j < at) at = -1;
                    return state.score;
                }
                state.update(t);
                if (history) history[state.live.time-1] = state.score;
#ifndef __CUDA_ARCH__
                if (trace) {
                    const Player& m = state.live.sim.m;
                    std::printf("%d %d %.9g %.9g %.9g %.9g %.9g %.9g\n",state.score.frame,int(m.action),
                                m.p.x,m.p.y,m.p.z,m.v.x,m.v.y,m.v.z);
                }
#endif
                if (state.score.stage == t.goals) {
                    if (first && j < at) at = -1;
                    return state.score;
                }
            }
        }
        return state.score;
    }

    SMO_HD void change(const Task& t, Segment& s) {
        const int src = int(next()%t.count);
        switch (next()%3) {
            case 0: s.duration += s.duration == 1 || next()%2 ? 1 : -1; break;
            case 1: s.stick = src; break;
            default: s.buttons = src; break;
        }
    }

    /// The original with a few changes, from the start. Most of these fail somewhere, which is the point.
    SMO_HD Score sample(const Task& t, Segment* gene, int changes, uint32_t seed) {
        frames = 0;
        random = (seed+1)*2654435761u | 1;
        for (int i = 0; i < 8; ++i) next();
        for (int i = 0; i < t.count; ++i) gene[i] = t.original[i];
        for (int i = 0; i < changes; ++i) {
            const int j = int(next()%t.count);
            change(t,gene[j]);
        }
        at = t.count;
        return run(t,gene,true,false);
    }

    SMO_HD Score search(const Task& t, Segment* gene, Segment* best, int rounds, uint32_t seed, bool trace) {
        frames = 0;
        random = seed ? seed : 1;
        at = rounds ? int(next()%t.count) : 0;
        for (int i = 0; i < t.count; ++i) gene[i] = best[i] = t.original[i];
        Score result = run(t,gene,true,trace), current = result;
        if (at < 0 || at >= t.count) return result;
        for (int r = 0; r < rounds; ++r) {
            const int j = at + int(next()%(t.count-at));
            Segment& s = gene[j];
            const Segment before = s;
            change(t,s);
            const Score candidate = run(t,gene,false,false);
            const float heat = 10.f*(1.f-float(r)/rounds);
            const float u = float(next() >> 8)*(1.f/16777216);
            if (!candidate.reason && (candidate.cost <= current.cost ||
                    (candidate.stage == current.stage && u < std::exp((current.cost-candidate.cost)/heat)))) {
                current = candidate;
                if (current.cost < result.cost) {
                    result = current;
                    for (int i = 0; i < t.count; ++i) best[i] = gene[i];
                }
            } else s = before;
        }
        return result;
    }
};
}  // namespace smo
