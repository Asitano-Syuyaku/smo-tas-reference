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
    TreeLeaves grove;
    Part buttonPart;
    Button button{};
    int time = 0;
    bool shown = false;
    bool buttonAtRest = false;
    SMO_HD void begin(const Arena& a, const Player& start) {
        sim.m = start;
        sim.m.walks = sim.m.slides = true;
        const int* cfg = a.config;
        if (a.world.count > capacity || cfg[0] > Grove::kFixed ||
            (cfg[0] >= 0 && cfg[0]+3 > a.world.count) || cfg[3] >= a.world.count) { sim.fail(Sim::Full); return; }
        if (cfg[0] >= 0) {
            grove.fixed = cfg[0], grove.seed = uint32_t(cfg[1]);
            grove.activeMask = 0;
            grove.built = false;
            for (int i = 0; i < 3; ++i) {
                grove.parts[i] = a.world.parts[cfg[0]+i];
                if (grove.parts[i].active) grove.activeMask |= uint8_t(1u << i);
            }
        }
        if (cfg[3] >= 0) {
            buttonPart = a.world.parts[cfg[3]];
            button = {a.data+3, a.data+3+cfg[4], cfg[4], cfg[5]};
            buttonAtRest = false;
        }
    }
    SMO_HD bool step(const Arena& a, Controller pad, Collider& solver, Collider& capSolver) {
        if (sim.reason != Sim::Ok) return false;
        const int* cfg = a.config;
        const int fixed = cfg[0], wind = cfg[2], pressed = cfg[3];
        const V3 origin{a.data[0],a.data[1],a.data[2]};
        const int still = wind < 1 ? 1-wind : 0;
        Surroundings env{a.world.meshes, a.world.parts, a.world.count};
        if (a.timeline) {
            if (time >= a.ticks) return sim.fail(Sim::Outside);
            env.parts = a.timeline + size_t(time)*a.world.count;
            env.meshParts = a.world.parts;
            if (pressed >= 0) {
                const auto mesh = a.world.parts[pressed].mesh;
                buttonPart = env.parts[pressed];
                buttonPart.mesh = mesh;
                buttonAtRest = false;
            }
        }
        const bool stopped = button.stop && --button.stop == 0;
        if (pressed >= 0) {
            if (!stopped) {
                button.tick();
                if (button.mode != 0 || !buttonAtRest) {
                    M34 m = a.world.parts[pressed].world;
                    m.m[1][3] += button.height();
                    buttonPart.move(m);
                    buttonPart.active = !(button.mode == 2 && button.frame >= 8);
                    buttonAtRest = (button.mode == 0);
                }
            }
            if (sim.pending == Sim::action(Action::GroundPoundJump)) shown = true;
            if (!shown) env.count = pressed+1;
            env.buttonPart = &buttonPart;
            env.buttonAt = pressed;
        }
        if (fixed >= 0) {
            if (time < still) env.count = fixed;
            else {
                if (time == still) grove.wind(wind-1), grove.snapshotPrev(), grove.wind(1);
                const Mesh& m0 = a.world.meshes[grove.parts[0].mesh];
                const Mesh& m1 = a.world.meshes[grove.parts[1].mesh];
                const Mesh& m2 = a.world.meshes[grove.parts[2].mesh];
                // The octree build has no grids and always places the leaves.
                bool skipLeaves = m0.grid && m1.grid && m2.grid && !m0.grid->size[0] && !m1.grid->size[0] && !m2.grid->size[0] &&
                    !(sim.m.body.ground.part >= fixed && sim.m.body.ground.part < fixed + 3) &&
                    !(sim.m.body.wall.part >= fixed && sim.m.body.wall.part < fixed + 3);
                if (skipLeaves) {
                    const float reach = most(m0.reach, most(m1.reach, m2.reach));
                    const V3 mp = sim.m.p, bp = sim.m.body.position, mv = sim.m.v;
                    const float mGuard = reach * 2.f + 1000.f + std::fabs(mv.x) + std::fabs(mv.y) + std::fabs(mv.z);
                    const bool mFar = std::fabs(mp.x - origin.x) > mGuard || std::fabs(mp.y - origin.y) > mGuard || std::fabs(mp.z - origin.z) > mGuard;
                    const bool bFar = std::fabs(bp.x - origin.x) > mGuard || std::fabs(bp.y - origin.y) > mGuard || std::fabs(bp.z - origin.z) > mGuard;
                    bool cFar = true;
                    if (sim.cap.state != Cappy::Catch) {
                        const V3 cp = sim.cap.body.position, cv = sim.cap.velocity;
                        const float cGuard = reach * 2.f + 1000.f + std::fabs(cv.x) + std::fabs(cv.y) + std::fabs(cv.z);
                        cFar = std::fabs(cp.x - origin.x) > cGuard || std::fabs(cp.y - origin.y) > cGuard || std::fabs(cp.z - origin.z) > cGuard;
                    }
                    skipLeaves = mFar && bFar && cFar;
                }
                if (skipLeaves) grove.skipFrame();
                else grove.place(origin);
                env.groveParts = grove.parts;
                env.groveAt = fixed;
            }
        }
        const bool cutscene = button.mode == 2 && button.frame >= cfg[6] && button.frame < cfg[7];
        // Mario ignores B from the pound until one frame after the cutscene, while his pose still turns.
        const bool locked = button.mode == 2 && button.frame <= cfg[7];
        if (!sim.step(a.physics,env,pad,solver,capSolver,stopped,cutscene,locked)) return false;
        const auto& m = sim.m;
        if (pressed >= 0 && m.body.ground.depth >= 0 && m.body.ground.part == pressed)
            button.touched(sim.mode == Sim::Pounding);
        if (fixed >= 0 && time >= still) grove.weigh(m,origin);
        ++time;
        return true;
    }
};
}  // namespace smo
