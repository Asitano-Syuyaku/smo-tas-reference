#pragma once
#include "sim.hpp"
#include "tree.hpp"

namespace smo {
/// The race switch (HipDropSwitchTimer): the button's height follows its animations.
struct Button {
    const float* land;  // ReactionLand, one height a frame; 0 while waiting to be touched
    const float* on;
    int lands, ons;
    int frame = -1, mode = 0;
    int stop = 0;  // the pound's hit reaction stops the scene for one frame, two frames later
    SMO_HD float height() const { return mode == 0 ? 0 : mode == 1 ? land[frame < lands ? frame : lands-1] : on[frame < ons ? frame : ons-1]; }
    SMO_HD void tick() { if (mode) ++frame; }
    SMO_HD void touched(bool pound) {
        if (pound && mode < 2) mode = 2, frame = -1, stop = 2;
        else if (!mode) mode = 1, frame = -1;
    }
};

struct Target {
    V3 center;
    float radius, horizontal, height, minimum;
    int grounded, action, capture;
    SMO_HD float gap(const Player& m) const {
        const V3 d = m.p + m.pose.up()*height - center;
        return most(length(d)-radius, length(V2{d.x,d.z})-horizontal);
    }
    SMO_HD bool reached(const Player& m, float d) const {
        return d < 0 && m.p.y > minimum && (!grounded || m.body.ground.depth >= 0)
               && (action < 0 || action == int(m.action));
    }
};
struct Arena {
    Physics physics;
    Surroundings world;
    // leaf index, seed bits, wind, button index, reaction length, on length
    const int* config;
    const float* data;  // joint origin, then button heights
    const Part* timeline = nullptr;
    int ticks = 0;
};

struct Live {
    static constexpr int capacity = 32;
    Sim sim;
    Grove grove;
    Part parts[capacity];
    Button button{};
    int time = 0;
    bool shown = false;
    SMO_HD void begin(const Arena& a, const Player& start) {
        sim.m = start;
        sim.m.walks = sim.m.slides = true;
        const int* cfg = a.config;
        if (a.world.count > capacity || cfg[0] > Grove::kFixed ||
            (cfg[0] >= 0 && cfg[0]+3 > a.world.count) || cfg[3] >= a.world.count) { sim.fail(Sim::Full); return; }
        for (int i = 0; i < a.world.count; ++i) parts[i] = a.world.parts[i];
        if (cfg[0] >= 0) {
            grove.fixed = cfg[0], grove.seed = uint32_t(cfg[1]);
            for (int i = 0; i < cfg[0]+3; ++i) grove.parts[i] = parts[i];
        }
        if (cfg[3] >= 0) button = {a.data+3, a.data+3+cfg[4], cfg[4], cfg[5]};
    }
    SMO_HD bool step(const Arena& a, Controller pad, Collider& solver, Collider& capSolver) {
        if (sim.reason != Sim::Ok) return false;
        const int* cfg = a.config;
        const int fixed = cfg[0], wind = cfg[2], pressed = cfg[3];
        const V3 origin{a.data[0],a.data[1],a.data[2]};
        const int still = wind < 1 ? 1-wind : 0;
        int count = a.world.count;
        if (a.timeline) {
            if (time >= a.ticks) return sim.fail(Sim::Outside);
            for (int i = 0; i < count; ++i) {
                const auto mesh = parts[i].mesh;
                parts[i] = a.timeline[time*count+i];
                parts[i].mesh = mesh;
            }
        }
        const bool stopped = button.stop && --button.stop == 0;
        if (pressed >= 0) {
            if (!stopped) {
                button.tick();
                M34 m = a.world.parts[pressed].world;
                m.m[1][3] += button.height();
                parts[pressed].move(m);
                parts[pressed].active = !(button.mode == 2 && button.frame >= 8);
            }
            if (sim.pending == Sim::action(Action::GroundPoundJump)) shown = true;
            if (!shown) count = pressed+1;
        }
        if (fixed >= 0) {
            if (time < still) count = fixed;
            else {
                if (time == still) grove.wind(wind-1), grove.place(true,origin), grove.wind(1);
                grove.place(false,origin);
                for (int i = fixed; i < fixed+3; ++i) parts[i] = grove.parts[i];
            }
        }
        const bool cutscene = button.mode == 2 && button.frame >= cfg[6] && button.frame < cfg[7];
        if (!sim.step(a.physics,a.world.meshes,parts,count,pad,solver,capSolver,stopped,cutscene)) return false;
        const auto& m = sim.m;
        if (pressed >= 0 && m.body.ground.depth >= 0 && m.body.ground.part == pressed)
            button.touched(sim.mode == Sim::Pounding);
        if (fixed >= 0 && time >= still) grove.weigh(m,origin);
        ++time;
        return true;
    }
};
}  // namespace smo
