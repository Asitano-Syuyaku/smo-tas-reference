// CPU checks for the common model. No game files or device required.
#include <cassert>
#include <cstdio>
#include <memory>
#include <random>
#include <vector>
#include "exact.hpp"

using namespace smo;

static void spinHistory() {
    // A direct backwards scan, with no early-out bound or circular buffer.
    SpinInput fast;
    std::vector<V2> history;
    int timer = 0, spins = 0;
    const auto step = [&](V2 v) {
        fast.update(v);
        if (history.size() == 70) history.erase(history.begin());
        history.push_back(v);
        float area = 0;
        for (int j = int(history.size())-1; j >= 0 && length(v) >= .001f; --j) {
            const V2 b = history[j];
            if (int(history.size())-1-j >= 30 && std::fabs(area) >= 5 && dot(unit(b),unit(v)) > .7f) {
                history.clear();
                timer = 31;
                ++spins;
                break;
            }
            if (j) {
                const V2 a = history[j-1];
                area += (a.x*b.z-a.z*b.x)*.5f;
            }
        }
        if (timer) --timer;
        assert(fast.timer == timer && fast.count == int(history.size()));
    };
    std::mt19937 rng(17);
    for (int i = 0; i < 10000; ++i)
        step(i%201 < 75 ? V2{1,0} : i%11 ? stickAngle(rng()%3600*.1) : V2{});
    for (float radius : {.9128708f, .912871f, 1.f}) {
        for (int i = 0; i < 80; ++i) step({});
        const V2 quarter[] = {{radius,0},{0,radius},{-radius,0},{0,-radius}};
        for (int i = 0; i <= 12; ++i) step(quarter[i%4]);
        for (int i = 0; i < 24; ++i) step(quarter[0]);
    }
    assert(spins > 0);
}

struct Fixture {
    static constexpr int n = 48;
    Player player{};
    Target goal{{1000,0,2000},10,1e9f,0,-1e9f,0,-1,0};
    Controller pads[n]{};
    Dial dials[n]{};
    Segment base[n]{};
    int config[10] = {-1,0,0,-1};
    float data[3]{};
    Task task{Arena{Physics{Shapes::make(false), Shapes::make(true), Shapes::cappy(), nullptr,0,nullptr},
                    {},config,data}, &player,&goal,base,pads,dials,0,1,n};

    void set(int i, float degrees, float radius = 1) {
        dials[i] = {degrees,radius};
        const double a = degrees*(3.14159265358979323846/180);
        pads[i] = {stickAngle(degrees,radius),
                   {int(32767*radius*std::cos(a))/32767.f,int(32767*radius*std::sin(a))/32767.f},
                   i%5 == 0 ? 1 : 0,0};
        base[i] = {1+i%3,i,i,-1};
    }
    Fixture() {
        player.v = {0,0,10};
        player.start(Action::FJ);
        for (int i = 0; i < n; ++i) set(i, float((320+7*i)%360));
    }
};

static void steering() {
    Fixture f;
    uint8_t active[f.n]{};
    Steering line;
    line.active = active;
    f.set(0,350);
    for (int i = 1; i < 22; ++i) f.set(i,359.9f);
    f.set(22,10);
    // Entirely airborne, then a landing in the same hold. Includes a hold
    // longer than the legacy edit buffer and several different button states.
    assert(!line.turn(f.task,f.base,1,f.n,1));
    active[21] = 1;
    assert(!line.turn(f.task,f.base,1,21,1));
    assert(!line.turn(f.task,f.base,2,f.n,1));
    assert(line.turn(f.task,f.base,1,f.n,1));
    for (int i = 1; i < 22; ++i) assert(f.base[i].angle == 0);
    line.undo(f.base);
    for (const auto& s : f.base) assert(s.angle == -1);
    for (int i = 1; i < 22; ++i) f.set(i,-359.9f);
    assert(line.turn(f.task,f.base,1,f.n,-3) && f.base[1].angle == 3598);
    line.undo(f.base);
    f.set(0,0);
    f.set(22,0);
    assert(!line.turn(f.task,f.base,1,f.n,30)); // would introduce a spike
    f.set(1,0,0);
    active[1] = 1;
    assert(!line.turn(f.task,f.base,1,f.n,10));
    f.set(1,15);
    f.dials[1].radius = -1;
    assert(!line.turn(f.task,f.base,1,f.n,10));

    // Rounding this strength to binary32 before truncation changes X by 1.
    f.dials[1].radius = (10000.-.000001)/32767;
    assert(controller(f.task,{1,1,1,0}).raw.x == 9999/32767.f);

    Experiment e{};
    e.edited = 0;
    auto* g = f.base;
    e.touch(g,8)->buttons = 9;
    assert(e.firstChange(f.task,g) == f.n);  // same keys and motion
    e.touch(g,8)->stick = 22;
    assert(e.firstChange(f.task,g) == 8);
    e.touch(g,8)->stick = 8;
    assert(e.firstChange(f.task,g) == f.n);  // restored after multiple edits
    f.pads[9].motion = 1;
    assert(e.firstChange(f.task,g) == 8);
    e.undo(g);
    assert(g[8].buttons == 8 && g[8].stick == 8);
}

static void angles() {
    // One STAS unit changes the observed QT result. A 0.0001 degree
    // grid misses the middle cell of this arc.
    const auto qt = arc(1,226.7052,226.7054);
    assert(qt.size() == 3);
    assert(qt[0].x == -22470 && qt[0].y == -23848);
    assert(qt[1].x == -22470 && qt[1].y == -23849);
    assert(qt[2].x == -22469 && qt[2].y == -23849);
    assert(arc(1,0,360).size() == 8*32767-4);
    assert(arc(1,226.70530,226.70529).size() == 8*32767-4);
    assert(arc(1,360,0).size() == 1);
    assert(arc(0,0,360).empty() && arc(1.1,0,1).empty());
    assert(arc(1,-1,1).empty() && arc(1,0,361).empty());
    const auto axis = arc(1,359.999,0.001);
    assert(axis.size() == 2 && axis[0].x == 32766 && axis[1].x == 32767);
    // Independently enumerate a small disk. Each touched cell has its
    // near corner inside/on the circle and far corner strictly outside.
    for (double r : {0.5, 5., 12.5, 25.}) {
        const auto v = arc(r/32767.,0,360);
        int n = 0;
        for (int i = -int(r); i <= int(r); ++i) for (int j = -int(r); j <= int(r); ++j) {
            const int x = std::abs(i), y = std::abs(j);
            if (x*x+y*y > r*r || (x+1)*(x+1)+(y+1)*(y+1) <= r*r) continue;
            ++n;
            int seen = 0;
            for (auto a : v) seen += a.x == i && a.y == j;
            assert(seen == 1);
        }
        assert(n == int(v.size()));
    }
}

static void landingWindow() {
    Fixture f;
    Steering line;
    uint8_t flags[f.n]{};
    line.active = flags;
    for (int i = 0; i < f.n; ++i) {
        f.set(i,359.9f);
        f.base[i].duration = 1;
        flags[i] = Steering::useful;
    }
    flags[9] |= Steering::landing;
    flags[10] |= Steering::setup;
    flags[11] |= Steering::setup;
    flags[23] |= Steering::landing << 1;  // rejected trial
    assert(!line.zone(4,f.n) && line.zone(5,f.n) == 1 && line.zone(10,f.n) == 2);
    assert(!line.zone(12,f.n) && !line.zone(23,f.n));
    line.select(f.task,f.base,0,f.n,0);
    assert(line.focus == 10 && line.stop == 12);
    bool seen[8]{};
    for (int slot = 0; slot < Steering::coarse; ++slot) {
        assert(line.sweep(f.task,f.base,f.n,slot) == 10);
        const int a = f.base[10].angle;
        assert(a%450 == 0 && !seen[a/450]);
        seen[a/450] = true;
        assert(f.base[9].angle == -1 && f.base[11].angle == a && f.base[12].angle == -1);
        line.undo(f.base);
    }
    assert(!line.improves(Score{},Score{}));
    assert(line.sweep(f.task,f.base,f.n,18) == 10 && f.base[10].angle == 3598);
    line.undo(f.base);
    assert(line.sweep(f.task,f.base,f.n,19) == 10 && f.base[10].angle == 0);
    line.undo(f.base);
    line.select(f.task,f.base,7,f.n,1);
    assert(line.focus == 7 && line.stop == 10);
    // A late landing cannot mark a wholly airborne Roll for steering.
    flags[8] = 0;
    assert(!line.zone(8,f.n));
    line.select(f.task,f.base,0,9,0);
    assert(line.focus < 0);
    line.start = 23;
    line.accept(23,f.n);
    assert(flags[23] == Steering::landing && line.zone(22,f.n) == 1);
}

static void exactReplay() {
    for (int x = -32767; x <= 32767; ++x)
        assert(static_cast<long long>(std::round((x / 32767.f) * 32767.f)) == x);
    Fixture f;
    std::vector<Controller> pads(f.pads,f.pads+f.n);
    const auto cells = arc(1,359.97,0.04);
    for (auto [x,y] : cells) pads.push_back({stick(x,y),{x/32767.f,y/32767.f},0,0});
    f.task.pads = pads.data();
    for (auto& g : f.base) g.duration = 1;
    for (int first : {0, 8, 34}) {
        const int end = first+3;
        ExactResult merged, preparedMerged;
        const ExactPrefix prefix = prepareExact(f.task, first);
        assert(!prefix.ended);
        for (int lane = 0; lane < 4; ++lane) {
            Experiment e{};
            Segment gene[f.n];
            auto r = exactLane(f.task,e,gene,first,end,lane,4,int(cells.size()));
            merged.consider(r.score,r.index,r.distance);
            merged.supported += r.supported;
            for (int j = 0; j < f.n; ++j) {
                assert(gene[j].buttons == j && gene[j].angle == -1);
                assert((gene[j].stick != j) == (j >= first && j < end));
            }
            Experiment ep{};
            auto rp = exactLanePrepared(f.task,ep,prefix.saved,prefix.restart,first,end,lane,4,int(cells.size()),cells.data());
            preparedMerged.consider(rp.score,rp.index,rp.distance);
            preparedMerged.supported += rp.supported;
        }
        assert(merged.supported == int(cells.size()));
        assert(merged.index >= 0);
        assert(preparedMerged.supported == merged.supported && preparedMerged.index == merged.index &&
               preparedMerged.distance == merged.distance && preparedMerged.score.cost == merged.score.cost &&
               preparedMerged.score.hash == merged.score.hash);
        Experiment full{};
        full.at = f.n;
        for (int i = 0; i < int(cells.size()); ++i) {
            for (int j = first; j < end; ++j) f.base[j].stick = f.n+i;
            const Score s = full.run(f.task,f.base,true,false);
            assert(!s.reason && s.cost >= merged.score.cost);
            if (i == merged.index) assert(s.cost == merged.score.cost && s.hash == merged.score.hash);
        }
        for (int j = first; j < end; ++j) f.base[j].stick = j;
    }
    ExactResult tie;
    tie.consider(Score{},4,9);
    tie.consider(Score{},8,3);
    tie.consider(Score{},7,3);
    assert(tie.index == 7);
}

static void identicalTail() {
    Fixture f;
    Progress a{}, b{};
    for (int i = 0; i < f.n; ++i) f.set(i,0);
    // The old pad drops out after 70 common frames, with no spin in between.
    a.live.sim.spin.update({1,0});
    b.live.sim.spin.update({0,1});
    assert(sameTail(a,b,f.task,f.base,0));
    b.live.sim.spin.timer = 3;
    assert(!sameTail(a,b,f.task,f.base,0));
    b.live.sim.spin.timer = 0;
    b.live.sim.m.v.x += 1;  // same score hash, different actual state
    assert(!sameTail(a,b,f.task,f.base,0));
    b = a;
    Prefixes p{};
    p.slots[0][0] = {a,10};
    p.kept = 1;
    p.next = 10;
    p.unchanged = 11;
    assert(!p.rejoined(10,b,f.task,f.base));
    p.unchanged = 10;
    assert(p.rejoined(10,b,f.task,f.base));
}

static void compareSearch(bool line) {
    Fixture f;
    f.task.first = 4;
    f.task.last = 72;
    Experiment fast{}, full{};
    Prefixes prefixes{};
    fast.prefixes = &prefixes;
    uint8_t activity[f.n]{};
    if (line) fast.steering.active = activity;
    Segment gene[f.n], best[f.n];
    constexpr int rounds = 30;
    for (int seed = 0; seed < 8; ++seed) {
        fast.start(f.task,f.base,gene,best,rounds,seed,1);
        do {
            if (!fast.repeat) while (!fast.frame(f.task,gene,false)) {}
            const Score& trial = fast.repeat ? fast.current : fast.state.score;
            full.at = f.n;
            const Score check = full.run(f.task,gene,true,false);
            assert(trial.frame == check.frame && trial.stage == check.stage && trial.reason == check.reason);
            assert(trial.hash == check.hash && trial.capIssue == check.capIssue && trial.cost == check.cost);
            for (int i = 0; i < f.task.first; ++i)
                assert(gene[i].angle == -1 && gene[i].duration == f.base[i].duration && gene[i].buttons == i);
        } while (fast.settle(f.task,gene,best,rounds));
        assert(fast.round == rounds && fast.frames < (rounds+1)*f.task.last);
    }
}

// Exercise initial-path reuse, a change of group and direct-mapped cache
// collisions. Every best input must agree with an uncached, independent chain.
static void compareChains(bool line) {
    Fixture f;
    f.task.first = 4;
    f.task.last = 72;
    Experiment fast{};
    Prefixes prefixes{};
    fast.prefixes = &prefixes;
    prefixes.trials.resize(7);
    uint8_t activity[f.n]{};
    if (line) fast.steering.active = activity;
    Segment gene[f.n], best[f.n], ref[f.n];
    int hits = 0;
    for (int i = 0; i < 32; ++i) {
        Experiment slow{};
        uint8_t reference[f.n]{};
        if (line) slow.steering.active = reference;
        const int seed = i/2, group = i/16;
        const Score a = slow.search(f.task,f.base,gene,ref,24,seed,group,false);
        const Score b = fast.search(f.task,f.base,gene,best,24,seed,group,false);
        assert(a.hash == b.hash && a.cost == b.cost && a.frame == b.frame && a.reason == b.reason);
        for (int j = 0; j < f.n; ++j) {
            assert(ref[j].angle == best[j].angle && ref[j].stick == best[j].stick);
            assert(ref[j].duration == best[j].duration && ref[j].buttons == best[j].buttons);
        }
        hits += fast.skipped - slow.skipped;
    }
    assert(line ? hits > 0 : hits == 0);
}

static void sharedTrialCache() {
    Fixture f;
    // Different segment splits of the exact same per-frame Controller timeline
    // must produce identical canonical keys and match in SharedTrialCache.
    for (int i = 0; i < f.n; ++i) f.set(i, 90.f);
    std::vector<Segment> a(f.n), b(f.n);
    for (int i = 0; i < f.n; ++i) a[i] = {1, i, i, -1}, b[i] = {1, i, i, 900};
    b[0].buttons = 0;
    std::vector<uint32_t> ca, cb;
    const uint64_t ha = SharedTrialCache::canonicalize(f.task, a.data(), ca);
    const uint64_t hb = SharedTrialCache::canonicalize(f.task, b.data(), cb);
    assert(ha == hb && ca == cb);
    // Changing one angle by 0.1 deg must change the canonical vector.
    b[10].angle = 901;
    std::vector<uint32_t> cc;
    SharedTrialCache::canonicalize(f.task, b.data(), cc);
    assert(ca != cc);

    // Compare shared-cache line search against uncached independent chains.
    Fixture f2;
    f2.task.first = 4;
    f2.task.last = 72;
    auto shared = std::make_unique<SharedTrialCache>();
    Experiment fast{};
    Prefixes prefixes{};
    fast.prefixes = &prefixes;
    fast.sharedTrials = shared.get();
    uint8_t activity[f2.n]{};
    fast.steering.active = activity;
    Segment gene[f2.n], best[f2.n], ref[f2.n];
    int hits = 0;
    for (int i = 0; i < 32; ++i) {
        Experiment slow{};
        uint8_t reference[f2.n]{};
        slow.steering.active = reference;
        const int seed = i/2, group = i/16;
        const Score sa = slow.search(f2.task,f2.base,gene,ref,24,seed,group,false);
        const Score sb = fast.search(f2.task,f2.base,gene,best,24,seed,group,false);
        assert(sa.hash == sb.hash && sa.cost == sb.cost && sa.frame == sb.frame && sa.reason == sb.reason);
        for (int j = 0; j < f2.n; ++j) {
            assert(ref[j].angle == best[j].angle && ref[j].stick == best[j].stick);
            assert(ref[j].duration == best[j].duration && ref[j].buttons == best[j].buttons);
        }
        hits += fast.skipped - slow.skipped;
    }
    assert(hits > 0);
}

int main() {
    spinHistory();
    steering();
    angles();
    landingWindow();
    exactReplay();
    identicalTail();
    compareSearch(false);
    compareSearch(true);
    compareChains(false);
    compareChains(true);
    sharedTrialCache();
    std::puts("common model and search checks passed");
}
