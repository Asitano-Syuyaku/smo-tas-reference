#pragma once
// Cascade race from rest to 32 frames after the rock Triple Jump.
#include "route.hpp"

namespace smo {
struct KfrGene {
    // Ordered pulses (including the two RC shakes, QT and X), B intervals, stick changes.
    enum { Rc = 7, Qt = 8, X = 9, Rc2 = 17, Buttons = 18, Ways = 34, Count = Ways + 60 };
    int16_t v[Count];
    SMO_HD bool valid() const {
        int prev = 299;
        for (int i = 0; i <= Rc2; ++i) {
            if (v[i] <= prev || v[i] > 680) return false;
            prev = v[i];
        }
        if (v[X+1] != v[X]+1 || v[Rc2]-v[Rc2-1] < 7) return false;
        prev = 299;
        for (int i = Buttons; i < Ways; i += 2) {
            if (v[i] <= prev || v[i] > 720 || v[i+1] < 1 || v[i+1] > 20) return false;
            prev = v[i] + v[i+1];
        }
        if (v[Buttons] != v[Rc]+1 || v[Buttons+8] != v[Rc2]+1 || v[Buttons+6]+v[Buttons+7] >= v[Qt]) return false;
        prev = 299;
        for (int i = Ways; i < Count; i += 2) {
            if (v[i] <= prev || v[i] > 750 || v[i+1] < -1 || v[i+1] >= 7200) return false;
            prev = v[i];
        }
        return true;
    }
};

struct Kfr {
    const Mesh* meshes;
    const Part* parts;  // one copy per band
    int count;
    const int* cuts;
    int n;
    const Player* start;
    const V2* sticks;
    Shapes shapes, small;
};

struct KfrResult {
    float cost = 1e8f;
    int stage = 0, frame = 298, tj = 0;
    V3 p, v;
};
struct KfrRunner {
    struct Point {
        Player m;
        WallInput wall;
        int f = 298, stage = 0;
        float gap = 9000;
    };
    // Save only Roll and SpinGround: both refresh Collider before any ray query.
    Point cache[4], trial[4], state;
    int saved = 0, used = 0, inherited = 0;
    Collider solver;
    long long frames = 0;
    static constexpr float posWidth = 25, velWidth = .75f;
    struct Quiet { SMO_HD void operator()(int, int, int, bool, const Player&) const {} };

    SMO_HD void accept() {
        for (int i = inherited; i < used; ++i) cache[i] = trial[i];
        saved = used;
    }
    template<class Log>
    SMO_HD KfrResult all(const Kfr& c, const KfrGene& gene, Log log, int changed = 299) {
        const auto* g = gene.v;
        using G = KfrGene;
        const int rc = g[G::Rc], qt = g[G::Qt], rc2 = g[G::Rc2];
        inherited = saved;
        while (inherited && cache[inherited-1].f >= changed) --inherited;
        used = inherited;
        if (used) state = cache[used-1];
        else state = {*c.start, {}};
        Player& m = state.m;
        int& stage = state.stage;
        solver.status = Status::Fine;
        solver.girth = 0;
        int pulse = 0, button = G::Buttons, way = G::Ways, tj = 0;
        log(state.f, -1, 0, false, m);
        for (int f = state.f+1; f <= g[G::Ways-2]+40; ++f) {
            while (pulse <= G::Rc2 && g[pulse] < f) ++pulse;
            while (button < G::Ways && g[button]+g[button+1] <= f) button += 2;
            while (way < G::Count && g[way] <= f) way += 2;
            const int stick = f == rc || f == rc2 || f == qt || way == G::Ways ? -1 : g[way-1];
            const bool jump = button < G::Ways && g[button] <= f;
            const bool shake = pulse <= G::Rc2 && g[pulse] == f && f != qt;
            const Pad pad{stick < 0 ? V2{} : c.sticks[stick], jump, shake};
            const bool squat = f == 299 || f == qt;
            if (f == qt && (stage != 4 || m.action != Action::Run || m.body.ground.depth < 0 || m.p.y < 990)) break;
            int band = 0;
            while (band < c.n && m.p.x >= c.cuts[band]) ++band;
            const Surroundings around{c.meshes, c.parts + band*c.count, c.count};
            ++frames;
            const Action old = m.action;
            const bool rock = stage == 8 && m.relaunch && m.p.y == 1200.f;
            // WallKeep needs the extended DSS ray lists. This course has no wall jump.
            if (m.body.wall.depth >= 0 && m.body.ground.depth < 0 && old != Action::Roll && old != Action::SpinGround)
                return {};
            if (squat) m.scripted(Player::SquatRoll, pad, around, c.shapes, c.small, solver);
            else if (!m.step(pad, around, c.shapes, solver, 0, &c.small, &state.wall)) break;
            if (solver.status != Status::Fine) return {};
            state.f = f;
            log(f, stick, squat ? 112 : shake ? 100 : 0, jump, m);
            if (old != m.action) {
                if (((stage == 0 && f == rc+1) || (stage == 5 && f == rc2+1)) && m.action == Action::SpinGround) ++stage;
                else if ((stage == 1 || stage == 6) && m.action == Action::FJ) ++stage;
                else if ((stage == 2 || stage == 7) && m.action == Action::SJ) ++stage;
                else if (stage == 3 && m.action == Action::TJ) ++stage;
                else if (stage == 4 && f == qt) ++stage;
                else if (rock && m.action == Action::TJ && m.v.y == 25.f
                         && m.p.x > 6000 && m.p.x < 6500 && m.p.z > -1050 && m.p.z < -600) ++stage, tj = f;
                else if (m.action != Action::Run && f != 299) break;
                if (m.action != Action::Run) state.gap = 9000;
            }
            if (stage == 9) {
                if (f == tj+32) {
                    const float dp = length(m.p - V3{5662.17f,1749,-1297.11f});
                    const float dv = length(m.v - V3{-17.4f,2,-16.53f});
                    const float cost = tj + most(0, dp-posWidth)*.04f + most(0, dv-velWidth)*2;
                    return {cost, stage, f, tj, m.p, m.v};
                }
                continue;
            }
            // Closest approach to the next takeoff or QT. Keep stages disjoint.
            V3 target;
            float speed = 24;
            int due;
            switch (stage) {
                case 0: target = {10973,407,3071}; speed = 32; due = 438; break;
                case 1: target = {10781,440,2875}; due = 447; break;
                case 2: target = {10317,473,2427}; due = 474; break;
                case 3: target = {10165,548,2324}; due = 481; break;
                case 4: target = {9106,1000,1990}; due = 526; break;
                case 5: target = {7190,1000,111}; speed = 32; due = 616; break;
                case 6: target = {6980,1017,-71}; due = 625; break;
                case 7: target = {6534,1021,-473}; due = 650; break;
                default: target = {6236,1200,-752}; due = 667;
            }
            state.gap = least(state.gap, length(m.p-target) + 6*most(0,speed-m.speed()) + 2*std::fabs(float(f-due)));
            if ((f == 400 || f == rc+1 || f == qt || f == rc2+1) &&
                (m.action == Action::Roll || m.action == Action::SpinGround)) trial[used++] = state;
            if ((f >= rc+5 && !stage) || (f >= rc2+5 && stage == 5)) break;
        }
        if (solver.status != Status::Fine || stage == 9) return {};
        return {(10-stage)*10000.f + state.gap, stage, state.f, 0, m.p, m.v};
    }
};

struct KfrChain {
    KfrGene best;
    KfrResult result;
    // Move a pulse or a stick boundary, rotate a stick, or shift the entire suffix.
    SMO_HD static int mutate(KfrGene& gene, Random& r, int until) {
        using G = KfrGene;
        for (int tries = 0; tries < 32; ++tries) {
            G candidate = gene;
            auto* v = candidate.v;
            const int i = r.range(0, G::Count-1);
            const int k = i < G::Buttons ? i : i & ~1;
            int first = v[k];
            if (first > until || i == G::Ways || i == G::X+1) continue;
            const int d = (r.next() & 1 ? 1 : -1) * (r.unit() < .8f ? 1 : r.range(2, 5));
            if (i >= G::Ways && (i & 1)) {
                if (v[i] < 0) continue;
                const int base = v[i] >= 3600 ? 3600 : 0;
                const int delta = r.unit() < .5f ? d : int(r.normal() * (r.unit() < .7f ? 25 : 150));
                v[i] = base + (v[i]-base + 3600 + delta)%3600;
                if (v[i] == gene.v[i]) continue;
            } else if (i == G::Rc || i == G::Rc2 || i == G::Qt || (i >= G::Buttons && !(i&1) && r.unit() < .25f)) {
                for (int j = 0; j < G::Count; j += j < G::Buttons ? 1 : 2)
                    if (v[j] >= first) v[j] += d;
                if (d < 0) first += d;
            } else {
                v[i] += d;
                if (i == G::X) v[i+1] += d;
                if (d < 0) first += d;
            }
            if (candidate.valid()) {
                gene = candidate;
                return first;
            }
        }
        return 299;
    }
    SMO_HD void run(const Kfr& c, KfrRunner& runner, KfrGene g, Random random, int rounds, float heat) {
        runner.saved = 0;
        KfrResult now = runner.all(c, g, KfrRunner::Quiet{});
        runner.accept();
        best = g, result = now;
        for (int i = 1; i < rounds; ++i) {
            KfrGene next = g;
            const int first = mutate(next, random, now.frame+1);
            const KfrResult a = runner.all(c, next, KfrRunner::Quiet{}, first);
            const float t = heat * (1 - float(i)/float(rounds)) + .001f;
            if (a.cost < 1e8f && (a.cost <= now.cost || random.unit() < std::exp((now.cost-a.cost)/t))) {
                g = next, now = a;
                runner.accept();
                if (now.cost < result.cost) best = g, result = now;
            }
        }
    }
};
}  // namespace smo
