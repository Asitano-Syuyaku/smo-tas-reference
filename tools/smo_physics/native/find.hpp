#pragma once
#include <cstdio>
#include <initializer_list>
#include "arena.hpp"
#ifndef __CUDACC__
#include <cstring>
#include <mutex>
#include <vector>
#endif

namespace smo {
/// A run of equal inputs: the stick and the buttons of two recorded pads. angle: tenths of a degree, -1 as recorded.
struct Segment { int duration, stick, buttons, angle; };
/// TSV ls(radius; degrees) of a recorded pad. radius 0: neutral, -1: camera-relative, -2: absolute lsx.
// Avoid rounding across an integer axis boundary before writing the TSV.
struct Dial { float degrees; double radius; };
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

#ifndef __CUDACC__
struct AngleTable {
    double c[3600], s[3600];
    V2 stick1[3600], raw1[3600];
    AngleTable() {
        for (int i = 0; i < 3600; ++i) {
            const double a = (i / 10.) * (3.14159265358979323846 / 180);
            c[i] = std::cos(a);
            s[i] = std::sin(a);
            const int x = int(32767 * c[i]), y = int(32767 * s[i]);
            stick1[i] = stick(x, y);
            raw1[i] = {x / 32767.f, y / 32767.f};
        }
    }
    static const AngleTable& get() {
        static const AngleTable tbl;
        return tbl;
    }
};
#endif

SMO_HD inline Controller controller(const Task& t, const Segment& s) {
    Controller pad = t.pads[s.buttons];
    pad.stick = t.pads[s.stick].stick;
    pad.raw = t.pads[s.stick].raw;
    if (s.angle >= 0) {
        const double r = t.dials[s.stick].radius > 0 ? t.dials[s.stick].radius : 1;
#ifndef __CUDACC__
        if (s.angle < 3600) {
            const AngleTable& tbl = AngleTable::get();
            if (r == 1.) {
                pad.stick = tbl.stick1[s.angle];
                pad.raw = tbl.raw1[s.angle];
            } else {
                const int x = int(32767 * r * tbl.c[s.angle]), y = int(32767 * r * tbl.s[s.angle]);
                pad.stick = stick(x, y);
                pad.raw = {x / 32767.f, y / 32767.f};
            }
            return pad;
        }
#endif
        const double a = (s.angle/10.)*(3.14159265358979323846/180);
        const int x = int(32767*r*std::cos(a)), y = int(32767*r*std::sin(a));
        pad.stick = stick(x,y);
        pad.raw = {x/32767.f,y/32767.f};
    }
    return pad;
}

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

    // These transitions can read the preceding collision query, which lives
    // in thread scratch outside Progress.
    SMO_HD bool canResume() const {
        const Player& m = live.sim.m;
        return !live.button.stop && m.body.wall.depth < 0 && m.action != Action::Fall &&
               m.action != Action::CT && m.action != Action::WallSlide &&
               !((m.action == Action::Run || m.action == Action::SpinGround) && m.body.ground.depth < 0);
    }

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

// Each flag has two bits: accepted, then trial. Rejected trials never
// move the windows used to steer the next candidate.
struct Steering {
    enum { useful = 1, landing = 4, setup = 16, accepted = useful | landing | setup };
    uint8_t* active = nullptr;
    uint32_t lane = 0;
    int start = 0, lo = 0, hi = 0, was = -1;
    bool smoother = false;

    SMO_HD static bool inAir(const Sim& s) {
        return s.m.action == Action::Roll && s.m.body.ground.depth < 0 && s.m.body.wall.depth < 0 &&
               s.cap.state == Cappy::Catch && !s.pending && s.throwAge < 0;
    }
    SMO_HD bool improves(const Score& candidate, const Score& current) const {
        return candidate.cost < current.cost || (candidate.cost == current.cost && smoother);
    }
    SMO_HD void accept(int last, int count) {
        if (active) for (int j = start; j <= last && j < count; ++j) active[j] = (active[j] >> 1) & accepted;
    }
    SMO_HD void undo(Segment* gene) const {
        for (int j = lo; j < hi; ++j) gene[j].angle = was;
    }
    SMO_HD static bool same(const Task& t, int a, int b) {
        return t.pads[a].raw.x == t.pads[b].raw.x && t.pads[a].raw.z == t.pads[b].raw.z &&
               t.pads[a].stick.x == t.pads[b].stick.x && t.pads[a].stick.z == t.pads[b].stick.z;
    }
    // Recorded angles can be finer than the 0.1 degree search steps. Use
    // 0.0001 degree units for the comparison, including across zero.
    static constexpr int circle = 3600000, step = 1000;
    SMO_HD static int original(float degrees) {
        return (int(std::round(std::fmod(double(degrees),360.)*10000))+circle)%circle;
    }
    SMO_HD static int heading(const Task& t, const Segment* gene, int i) {
        return gene[i].angle >= 0 ? gene[i].angle*step : original(t.dials[i].degrees);
    }
    SMO_HD static int bend(int a, int b) {
        const int d = a < b ? b-a : a-b;
        return d <= circle/2 ? d : circle-d;
    }
    // The native line search addresses individual frames. A contact is learned
    // from the replay, not from a fixed input schedule. Read the lookahead from
    // accepted flags only, including across a cached restart point.
    static constexpr int lead = 4, coarse = 8, focusRounds = 20, cycle = 30;
    int chain = 0;
    int focus = -1, stop = 0, phase = 0, center = 0;
    SMO_HD int zone(int j, int limit) const {
        if (!(active[j] & useful)) return 0;
        if (active[j] & setup) return 2;
        for (int i = j; i < limit && i <= j+lead; ++i)
            if (active[i] & (landing | setup)) return 1;
        return 0;
    }
    SMO_HD bool steerable(const Task& t, int i) const {
        return t.dials[i].radius > 0 && (t.pads[i].stick.x || t.pads[i].stick.z);
    }
    SMO_HD bool begins(const Task& t, const Segment* gene, int i, int first, int limit) const {
        return i == first || !same(t,i-1,i) || t.dials[i-1].radius != t.dials[i].radius ||
               gene[i-1].angle != gene[i].angle || zone(i-1,limit) != zone(i,limit);
    }
    // Alternate between the approach and the actual crouch/roll. With few
    // chains, still visit both kinds on successive sweeps.
    SMO_HD void select(const Task& t, const Segment* gene, int first, int limit, int block) {
        focus = -1;
        int counts[3]{};
        for (int i = first; i < limit; ++i) {
            if (!steerable(t,i)) continue;
            const int z = zone(i,limit);
            if (z && begins(t,gene,i,first,limit)) ++counts[z];
        }
        int z = ((chain/2+block)&1) ? 1 : 2;
        if (!counts[z]) z = 3-z;
        if (!counts[z]) return;
        const uint32_t order = lane/(counts[1] && counts[2] ? 4 : 2)+block;
        int pick = order%counts[z];
        // Vary the grid origin for chains revisiting the same hold.
        phase = int((order/counts[z]*137u)%450);
        for (int i = first; i < limit; ++i) {
            if (!steerable(t,i) || zone(i,limit) != z || !begins(t,gene,i,first,limit)) continue;
            if (pick--) continue;
            focus = i;
            stop = i+1;
            while (stop < limit && !begins(t,gene,stop,first,limit)) ++stop;
            return;
        }
    }
    // Probe the circle in opposite pairs, then center each finer pair on
    // the best direction accepted so far. Only a strict cost gain may
    // introduce a sharp turn. The rest of the held stick stays untouched.
    SMO_HD int sweep(const Task& t, Segment* gene, int limit, int slot) {
        if (focus < 0 || stop > limit) return t.count;
        int a;
        if (slot < coarse) {
            constexpr int sector[] = {0,4,2,6,1,5,3,7};
            a = phase + sector[slot]*450;
        } else {
            constexpr int delta[] = {150,50,17,6,2,1};
            if (!(slot&1)) center = (heading(t,gene,focus)+step/2)/step;
            const int by = delta[(slot-coarse)/2];
            a = (center + ((slot&1) ? by : -by) + 3600)%3600;
        }
        if (heading(t,gene,focus) == a*step) return t.count;
        lo = focus, hi = stop, was = gene[lo].angle;
        for (int k = lo; k < hi; ++k) gene[k].angle = a;
        return lo;
    }
    SMO_HD bool turn(const Task& t, Segment* gene, int j, int limit, int by) {
        const Dial d = t.dials[j];
        if (!steerable(t,j) || (j && same(t,j-1,j))) return false;
        int end = j;
        bool reached = false;
        do {
            // Never split a hold, even where prepare split the TSV or a button changed.
            if (t.dials[end].radius != d.radius || gene[end].angle != gene[j].angle) return false;
            if (end < limit && (active[end] & useful)) reached = true;
        } while (++end < t.count && same(t,j,end));
        if (!reached) return false;

        // Each offset is relative to the recorded direction, including across waves.
        const int base = original(d.degrees);
        const int angle = ((base+(by < 0 ? step-1 : 0))/step + by + 3600)%3600;
        const int old = heading(t,gene,j), proposed = angle*step;
        // Do not snap a previously improved entry back to the seed line.
        if (proposed == old || bend(old,base) > 30*step) return false;
        bool merged = false;
        int before = 0, after = 0;
        for (int side = 0; side < 2; ++side) {
            const int k = side ? end : j-1;
            if (k < 0 || k >= t.count || !t.dials[k].radius) continue;
            if (t.dials[k].radius < 0) return false;  // no angle for a relative stick
            const int neighbour = heading(t,gene,k);
            if (old == neighbour) return false;
            before += bend(old,neighbour);
            after += bend(proposed,neighbour);
            merged |= proposed == neighbour && t.dials[k].radius == d.radius;
        }
        if (after > before) return false;
        smoother = merged || after < before;
        lo = j, hi = end, was = gene[j].angle;
        for (int k = lo; k < hi; ++k) gene[k].angle = angle;
        return true;
    }
};

// Only the CPU keeps multiple restart points. On the GPU, starting all threads in
// a warp at the same segment is more important than skipping a few more steps.
#ifndef __CUDACC__
// Compare safe checkpoints at the same frame before an identical suffix.
// A changed stick can survive in the 70-frame spin history even when all
// movement agrees. Sim reads only the timer after update(). Check it on
// every raw pad until the histories agree again. Never accept a hash alone.
inline bool sameTail(const Progress& state, const Progress& saved, const Task& t,
                     const Segment* gene, int i) {
    if (saved.score.hash != state.score.hash) return false;
    if (!std::memcmp(&saved,&state,sizeof(Progress))) return true;
    Progress copy = state;
    copy.live.sim.spin = saved.live.sim.spin;
    if (std::memcmp(&saved,&copy,sizeof(Progress))) return false;
    SpinInput a = state.live.sim.spin, b = saved.live.sim.spin;
    for (int j = i; j < t.count && j < i+70; ++j) {
        const V2 raw = controller(t,gene[j]).raw;
        for (int k = 0; k < gene[j].duration; ++k) {
            a.update(raw);
            b.update(raw);
            if (a.timer != b.timer) return false;
        }
    }
    return !std::memcmp(&a,&b,sizeof(SpinInput));
}

struct Prefixes {
    // A rejected proposal leaves the initial and accepted paths intact.
    static constexpr int capacity = 32;
    struct Point { Progress state; int index; };
    Point slots[capacity][3];  // original, then two alternating paths
    int side[capacity]{};
    int stride, kept, shared, used, next;
    bool original;
    int unchanged;  // first segment past this trial's last edit
    bool rejoined(int i, const Progress& state, const Task& t, const Segment* gene) const {
        if (i < unchanged || i < next || used >= kept) return false;
        const Point& previous = slots[used][side[used]];
        return previous.index == i && sameTail(state,previous.state,t,gene,i);
    }

    // Within one worker and wave the same group always has the same base and
    // restart index. Its initial replay and eligibility mask are immutable.
    const Segment* base = nullptr;
    uint32_t group = 0;
    Score score;
    int at, end, points;
    std::vector<uint8_t> active;

    // Per worker, for one task and wave only. Different starting lines can
    // converge on the same proposal. Reuse only a guaranteed rejection, so
    // no eligibility bits or restart points have to be reconstructed.
    struct Trial {
        std::vector<Segment> gene;
        Score score;
    };
    std::vector<Trial> trials;
    Trial* lookup(const Segment* gene, int n) {
        if (trials.empty()) {
            const size_t count = (2u << 20)/(sizeof(Trial)+sizeof(Segment)*n);
            if (!count) return nullptr;
            trials.resize(count < 512 ? count : 512);
        }
        // In line mode the stick index is fixed. The hash only selects a slot.
        uint32_t h = 2166136261u;
        for (int i = 0; i < n; ++i) {
            const Segment& s = gene[i];
            h = (h ^ (uint32_t(s.angle+1)+4099u*s.buttons+131071u*s.duration))*16777619u;
        }
        return &trials[(h ^ (h >> 16)) % trials.size()];
    }

    void reset(int at, int size) {
        original = true;
        stride = 1 + (size-at)/capacity;
        if (stride < 6) stride = 6;
        next = at+stride;
        kept = shared = used = 0;
    }
    int target(int i) const { return original ? 0 : side[i] == 1 ? 2 : 1; }
    void record(int i, const Progress& p) {
        if (i < next || used == capacity || !p.canResume()) return;
        slots[used][target(used)] = {p,i};
        ++used;
        next = i+stride;
    }
    void accept() {
        for (int i = shared; i < used; ++i) side[i] = target(i);
        original = false;
        kept = used;
    }
    void resume(int changed, int& segment, Progress& state) {
        shared = kept;
        while (shared && slots[shared-1][side[shared-1]].index > changed) --shared;
        if (shared) {
            const Point& p = slots[shared-1][side[shared-1]];
            state = p.state;
            segment = p.index;
        }
        used = shared;
        next = segment+stride;
    }
};

// Sharded cross-worker cache keyed by the exact run-length-encoded canonical
// Controller timeline (stick, raw, keys, motion, duration). Always compares
// the full sequence on hash match; never trusts a hash alone.
struct SharedTrialCache {
    static constexpr int kShards = 64, kSets = 128, kWays = 4;
    struct Entry {
        uint64_t hash = 0;
        Score score{};
        std::vector<uint32_t> canon;
        bool used = false;
    };
    struct Set {
        Entry ways[kWays];
        uint32_t cursor = 0;
    };
    struct alignas(64) Shard {
        std::mutex mu;
        Set sets[kSets];
    };
    Shard shards[kShards];

    static uint64_t canonicalize(const Task& t, const Segment* gene, std::vector<uint32_t>& out) {
        out.clear();
        union Bits { float f; uint32_t u; };
        for (int i = 0; i < t.count; ++i) {
            const Segment& s = gene[i];
            if (s.duration <= 0) continue;
            const Controller c = controller(t, s);
            const uint32_t w0 = Bits{c.stick.x}.u, w1 = Bits{c.stick.z}.u;
            const uint32_t w2 = Bits{c.raw.x}.u, w3 = Bits{c.raw.z}.u;
            const uint32_t w4 = uint32_t(c.keys), w5 = uint32_t(c.motion);
            const size_t n = out.size();
            if (n >= 7 && out[n - 7] == w0 && out[n - 6] == w1 && out[n - 5] == w2 &&
                out[n - 4] == w3 && out[n - 3] == w4 && out[n - 2] == w5) {
                out[n - 1] += uint32_t(s.duration);
            } else {
                out.push_back(w0); out.push_back(w1); out.push_back(w2);
                out.push_back(w3); out.push_back(w4); out.push_back(w5);
                out.push_back(uint32_t(s.duration));
            }
        }
        uint64_t h = 14695981039346656037ull;
        for (uint32_t w : out) h = (h ^ w) * 1099511628211ull;
        h ^= h >> 33;
        h *= 0xff51afd7ed558ccdull;
        h ^= h >> 33;
        return h;
    }

    bool lookup(uint64_t h, const std::vector<uint32_t>& canon, Score& out) {
        Shard& sh = shards[h & (kShards - 1)];
        std::lock_guard<std::mutex> lock(sh.mu);
        const Set& set = sh.sets[(h >> 6) & (kSets - 1)];
        for (int w = 0; w < kWays; ++w) {
            const Entry& e = set.ways[w];
            if (e.used && e.hash == h && e.canon == canon) {
                out = e.score;
                return true;
            }
        }
        return false;
    }

    void insert(uint64_t h, const std::vector<uint32_t>& canon, const Score& score) {
        Shard& sh = shards[h & (kShards - 1)];
        std::lock_guard<std::mutex> lock(sh.mu);
        Set& set = sh.sets[(h >> 6) & (kSets - 1)];
        for (int w = 0; w < kWays; ++w) {
            const Entry& e = set.ways[w];
            if (e.used && e.hash == h && e.canon == canon) return;
        }
        Entry& slot = set.ways[set.cursor++ & (kWays - 1)];
        slot.hash = h;
        slot.score = score;
        slot.canon = canon;
        slot.used = true;
    }
};
#endif

// Scratch and the checkpoint are per chain, in global memory on the device.
struct Experiment {
    Collider solver, capSolver;
    Score* history = nullptr;
    Progress state, saved;
    Steering steering;
#ifndef __CUDACC__
    Prefixes* prefixes = nullptr;
    SharedTrialCache* sharedTrials = nullptr;
    std::vector<uint32_t> canonBuf;
#endif
    int exactFirst = 0, exactEnd = 0, exactStick = 0;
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
                // Legacy keeps its original mutation range for seed comparisons.
                const bool legacyUnsafe = m.body.wall.depth >= 0 || m.action == Action::Fall ||
                                          m.action == Action::CT || m.action == Action::WallSlide;
                if (steering.active ? !state.canResume() : legacyUnsafe) ++at;
                else saved = state;
            }
            Segment s = gene[segment];
            if (exactEnd && segment >= exactFirst && segment < exactEnd) s.stick = exactStick;
#ifndef __CUDACC__
            if (prefixes) {
                // Accepting a smoother tie would require fresh flags and checkpoints.
                if (!first && steering.active && !steering.smoother && prefixes->rejoined(segment,state,t,gene)) {
                    state.score = current;
                    return true;
                }
                prefixes->record(segment,state);
            }
#endif
            if (steering.active) {
                if (first || segment > currentEnd) steering.active[segment] = 0;
                else steering.active[segment] &= Steering::accepted;
            }
            pad = controller(t,s);
            left = s.duration;
        }
        ++frames;
        const Sim& sim = state.live.sim;
        const bool air = steering.active && Steering::inAir(sim);
        const Action previous = sim.m.action;
        const bool grounded = sim.m.body.ground.depth >= 0;
        const bool crouch = steering.active && grounded && (previous == Action::Run || previous == Action::Still) &&
                            (pad.keys & Controller::Squat) && !sim.ducked;
        bool ended = !state.live.step(t.arena,pad,solver,capSolver);
        if (steering.active) {
            // Keep the actual pad in the spin history, even on airborne Roll frames.
            int flags = (!air || ended || !Steering::inAir(sim)) ? Steering::useful : 0;
            if (!ended && previous != Action::Roll && sim.m.action != Action::Roll &&
                sim.m.body.ground.depth >= 0 && (!grounded || (previous != Action::Run && sim.m.action == Action::Run)))
                flags |= Steering::landing;
            if (crouch || (!ended && sim.m.action == Action::Roll && (previous == Action::Run || previous == Action::Still)))
                flags |= Steering::setup;
            steering.active[segment] |= flags << 1;
        }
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
        if (steering.active) steering.undo(gene);
        while (edited) --edited, gene[edits[edited].at] = edits[edited].was;
    }

    // Compare the pad read by the simulation, including raw spin input and
    // camera-relative control. The first touch holds the value before all edits.
    SMO_HD int firstChange(const Task& t, const Segment* gene) const {
        int first = t.count;
        for (int i = 0; i < edited; ++i) {
            const int j = edits[i].at;
            if (j >= first) continue;
            bool seen = false;
            for (int k = 0; k < i; ++k) if (edits[k].at == j) seen = true;
            if (seen) continue;
            const Segment& a = edits[i].was;
            const Segment& b = gene[j];
            if (a.duration != b.duration || t.pads[a.buttons].keys != t.pads[b.buttons].keys ||
                t.pads[a.buttons].motion != t.pads[b.buttons].motion) {
                first = j;
            } else if (a.stick != b.stick || a.angle != b.angle) {
                const Controller x = controller(t,a), y = controller(t,b);
                union Bits { float f; uint32_t u; };
                if (Bits{x.stick.x}.u != Bits{y.stick.x}.u || Bits{x.stick.z}.u != Bits{y.stick.z}.u ||
                    Bits{x.raw.x}.u != Bits{y.raw.x}.u || Bits{x.raw.z}.u != Bits{y.raw.z}.u) first = j;
            }
        }
        return first;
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

    // Deterministic coordinate search. Alternate signs and walk through the
    // reached part of the line. Change only one hold or button boundary at a time.
    SMO_HD int adjust(const Task& t, Segment* gene) {
        const int limit = currentEnd < t.count ? currentEnd+1 : t.count;
        const int n = limit-at, pair = round/2;
        // Cover the reached interval even with a small number of chains.
        // Each group has 32 pairs, taking opposite directions at the same hold.
        const uint32_t lane = steering.lane/2;
        const int bin = (lane%8)*4 + lane/8%4;
        const uint32_t order = uint32_t(uint64_t(bin)*n/32) + lane/32 + uint32_t(pair)*(1+n/16);
        const int sign = (steering.lane+round)&1 ? 1 : -1;
        constexpr int steps[] = {1, 3, 10, 30};
        const int kind = (lane/32 + pair)%5;
        steering.lo = steering.hi = 0;
        steering.smoother = false;
        // Half of the chains spend the first 20 of each 30 trials on
        // one entry. The others keep exploring the full route.
        if (!(steering.chain & 1)) {
            const int slot = round%Steering::cycle;
            if (!slot) steering.select(t,gene,at,limit,round/Steering::cycle);
            if (steering.stop > limit) steering.focus = -1;
            if (slot < Steering::focusRounds && steering.focus >= 0)
                return steering.sweep(t,gene,limit,slot);
        }
        for (int i = 0, j = at+int(order%n); i < n; ++i, j = j+1 == limit ? at : j+1) {
            if (kind != 4) {
                if (steering.turn(t,gene,j,limit,steps[kind]*sign)) return j;
                continue;
            }
            // Move one button edge by one frame without changing the stick timeline.
            if (j+1 >= t.count) continue;
            const int src = sign > 0 ? j+1 : j, dst = sign > 0 ? j : j+1;
            const Controller& from = t.pads[gene[src].buttons];
            const Controller& to = t.pads[gene[dst].buttons];
            if (from.motion || to.motion || from.keys == to.keys) continue;
            if (gene[src].duration > 1 && Steering::same(t,j,j+1) && gene[j].angle == gene[j+1].angle) {
                --touch(gene,src)->duration;
                ++touch(gene,dst)->duration;
                return j;
            }
            const int next = src+sign;
            if (gene[src].duration == 1 && next >= 0 && next < t.count) {
                const Controller& keep = t.pads[gene[next].buttons];
                if (!keep.motion && keep.keys == from.keys) {
                    touch(gene,src)->buttons = gene[dst].buttons;
                    return src;
                }
            }
        }
        return t.count;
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

    // Round is -1 while the original is played.
    Score current, result;
    int round, currentEnd, skipped;
    bool repeat;

    SMO_HD void start(const Task& t, const Segment* base, Segment* gene, Segment* best, int rounds, uint32_t seed, uint32_t group) {
        frames = 0;
        // The chains of a group share the checkpoint, so that a warp plays the same part of the course.
        if (steering.active) {
            steering.lane = seed;
            steering.start = 0;
            const int band = ((group&1)<<2) | (group&2) | ((group&4)>>2);
            const int end = t.last-t.frame < t.count ? t.last-t.frame : t.count;
            at = end > t.first ? t.first+int(band*uint64_t(end-t.first)/8) : t.count;
        } else {
            random = (group+1)*2654435761u | 1;
            for (int i = 0; i < 8; ++i) next();
            at = rounds && t.first < t.count ? t.first+int(next()%(t.count-t.first)) : t.count;
            random = seed*2654435761u | 1;
            for (int i = 0; i < 8; ++i) next();
        }
        for (int i = 0; i < t.count; ++i) gene[i] = best[i] = base[i];
        round = -1;
        skipped = 0;
        repeat = false;
#ifndef __CUDACC__
        if (prefixes) prefixes->reset(at,t.count);
#endif
        begin(t,true);
    }

    /// A candidate has ended: keep or undo its change, then set up the next one. False after the last round.
    SMO_HD bool settle(const Task& t, Segment* gene, Segment* best, int rounds) {
        const Score candidate = repeat ? current : state.score;
        if (round < 0) {
            result = current = candidate;
            steering.accept(segment,t.count);
            currentEnd = segment;
            if (at < 0 || at >= t.count) return false;
#ifndef __CUDACC__
            if (prefixes) prefixes->accept();
#endif
        } else {
            bool improve = steering.improves(candidate,current);
            if (!steering.active) {
                const float heat = 2.f*(1.f-float(round)/rounds);
                const float u = float(next() >> 8)*(1.f/16777216);
                improve = candidate.cost <= current.cost ||
                    (candidate.stage == current.stage && u < std::exp((current.cost-candidate.cost)/heat));
            }
            if (!candidate.reason && improve) {
                current = candidate;
                if (!repeat) {
                    currentEnd = segment;
                    steering.accept(segment,t.count);
#ifndef __CUDACC__
                    if (prefixes) prefixes->accept();
#endif
                }
                if (steering.active || current.cost < result.cost) {
                    result = current;
                    for (int i = 0; i < t.count; ++i) best[i] = gene[i];
                }
            } else undo(gene);
        }
        if (++round >= rounds) return false;
        edited = 0;
        int changed;
        if (steering.active) changed = adjust(t,gene);
        else {
            change(t,gene,at);
            if (next()%3 == 0) change(t,gene,at);
            if (next()%6 == 0) change(t,gene,at);
            changed = firstChange(t,gene);
        }
        // Legacy proposals still consume the acceptance draw and retain
        // accepted edits even if they did not change any evaluated input.
        repeat = changed == t.count || changed > currentEnd;
        if (repeat) ++skipped;
        else {
            begin(t,false);
#ifndef __CUDACC__
            if (prefixes) {
                // A button edit may move an edge between two segments.
                prefixes->unchanged = steering.hi > changed ? steering.hi : changed+2;
                prefixes->resume(changed,segment,state);
            }
#endif
            steering.start = segment;
        }
        return true;
    }

    /// Play one candidate to its end. On the device every chain does this once per launch: the threads of a warp
    /// start each candidate together at the same checkpoint, four times as fast as letting them drift apart.
    /// False once the search is over.
    SMO_HD bool advance(const Task& t, Segment* gene, Segment* best, int rounds, bool trace) {
#ifndef __CUDACC__
        if (sharedTrials && steering.active && !repeat && round >= 0) {
            const uint64_t h = SharedTrialCache::canonicalize(t, gene, canonBuf);
            Score cached;
            if (sharedTrials->lookup(h, canonBuf, cached) &&
                (cached.reason || !steering.improves(cached, current))) {
                ++skipped;
                state.score = cached;
                return settle(t, gene, best, rounds);
            }
            while (!frame(t, gene, trace)) {}
            sharedTrials->insert(h, canonBuf, state.score);
            return settle(t, gene, best, rounds);
        }
        Prefixes::Trial* trial = prefixes && steering.active && !repeat && round >= 0
            ? prefixes->lookup(gene,t.count) : nullptr;
        if (trial && trial->gene.size() == size_t(t.count) &&
            !std::memcmp(gene,trial->gene.data(),sizeof(Segment)*t.count) &&
            (trial->score.reason || !steering.improves(trial->score,current))) {
            ++skipped;
            state.score = trial->score;
            return settle(t,gene,best,rounds);
        }
#endif
        if (!repeat) while (!frame(t,gene,trace)) {}
#ifndef __CUDACC__
        if (trial) {
            trial->score = state.score;
            trial->gene.assign(gene,gene+t.count);
        }
#endif
        return settle(t,gene,best,rounds);
    }

    SMO_HD Score search(const Task& t, const Segment* base, Segment* gene, Segment* best, int rounds, uint32_t seed, uint32_t group, bool trace) {
        start(t,base,gene,best,rounds,seed,group);
#ifndef __CUDACC__
        if (prefixes) {
            Prefixes& p = *prefixes;
            if (p.base == base && p.group == group) {
                // saved still holds this group's restart point: only a full
                // replay can write it. Each chain retains its own random state.
                state.score = p.score;
                at = p.at, segment = p.end, p.used = p.points;
                if (steering.active)
                    for (int j = 0; j < t.count; ++j) steering.active[j] = p.active[j];
            } else {
                while (!frame(t,gene,false)) {}
                p.base = base, p.group = group;
                p.score = state.score;
                p.at = at, p.end = segment, p.points = p.used;
                if (steering.active) p.active.assign(steering.active,steering.active+t.count);
            }
            if (!settle(t,gene,best,rounds)) return result;
        }
#endif
        while (advance(t,gene,best,rounds,trace)) {}
        return result;
    }
};
}  // namespace smo
