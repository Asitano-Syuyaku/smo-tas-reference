#pragma once
// Straight throws under normal gravity. MASTER 8.1, 8.2.1, 8.4, 8.11, 10.2.1, 10.3.2.
#include "player.hpp"

namespace smo {
struct CapTerrain {
    Surroundings around;
    const uint32_t* counts;  // prisms per mesh, or one preselected list
    const uint32_t* list = nullptr;
    int count = 0, part = -1;
    float edgeRadius = 60;

    SMO_HD bool test(V3 from, V3 along, bool corner, V3& normal) const {
        float best = 2;
        for (int i = 0; i < around.count; ++i) {
            const Part& p = around.parts[i];
            if (!p.active || (part >= 0 && i != part)) continue;
            const Prism* tris = around.meshes[p.mesh].prisms;
            const V3 a = p.inverse.apply(from), d = p.inverse.rotate(along);
            const int n = part >= 0 ? count : int(counts[p.mesh]);
            for (int j = 0; j < n; ++j) {
                const Prism& t = tris[list ? list[j] : j];
                float depth;
                if (corner) {
                    if (hitSphere(t, a, edgeRadius*p.shrink, p.shrink, depth) > Face) return true;
                } else if (hitArrow(t, a, d, depth) && depth < best) best = depth, normal = p.world.rotate(t.n);
            }
        }
        return best <= 1;
    }
};

struct CapContact {
    bool foot, body, head;
    float gap;
    SMO_HD bool touch() const { return body || head; }
    SMO_HD bool bounce(bool held, bool enabled, bool wallStored, bool grounded, bool attacking, bool rolling) const {
        return held && enabled && !wallStored && !attacking && (foot || (!grounded && !rolling && touch()));
    }
};
SMO_HD inline CapContact sensors(V3 mario, V3 cap) {
    const V3 d = mario - cap;
    const float away = length(V2{d.x,d.z}), above = d.y + 20;
    const float span = std::sqrt(away*away + above*above);
    const float angle = (span ? above/span : 0) - .34202015f;
    const float foot = least(least(70-above,200-away),angle*150);
    const float body = 150 - length(d + V3{0,75,0}), head = 140 - length(d + V3{0,110,0});
    return {above <= 70 && away <= 200 && angle > 0, body > 0, head > 0, most(foot,most(body,head))};
}

struct Cappy {
    enum State { Flying, ThrowStay, Slide, Blocked, Trample, Return, Catch };
    enum Issue { Known, Seam, Tilt, Swing, TwoPlayers, ReturnPath, Collision, UnknownChain };
    State state = Catch;
    Issue issue = Known;
    Body body;
    V3 dir;
    float speed = 0, facing = 0;
    int age = 0, chain = 0;

    SMO_HD static int delay(int order, bool air, bool motion) {
        if (order < 1 || order > 3) return -1;
        return order == 3 ? 2 : order == 2 || motion ? 7 : (air ? 8 : 12);
    }
    SMO_HD static V3 remaining(V3 skew, int step) { return skew * (most(0,9-step)*.1f); }
    SMO_HD static float returnSpeed(float v, float horizontal) {
        return least(80.f, (horizontal < 200 ? least(v,horizontal*.8f) : v) + 18);
    }
    SMO_HD void trample() { state = Trample; age = 0; }
    SMO_HD void recall() { state = Return; age = 0; speed = 0; }
    // A Catch message, not the separate Foot/Trample interaction (MASTER 8.11).
    SMO_HD bool catchAt(V3 p, bool held, bool stayAttack) {
        if (state == ThrowStay && held && stayAttack) return false;
        if (state == Flying || state == Slide) {
            if (age < (chain == 3 ? 4 : 12)) return false;  // still Throw, not ThrowBrake
        } else if (state != ThrowStay && state != Return) return false;
        state = Catch;
        body.position = p;
        age = 0;
        speed = 0;
        return true;
    }

    SMO_HD void move(const CapTerrain& scene, const Shapes& shape, Collider& solver) {
        const V3 v = dir*speed;
        const Quat pose = body.pose;
        solver.collide(body, scene.around, shape, body.position, pose, v);
        if (solver.status != Status::Fine) { issue = Collision; return; }
        if (body.ground.depth >= 0 || body.ceiling.depth >= 0) { issue = Tilt; return; }
        if (body.wall.depth < 0) return;
        V3 unused;
        if (!body.wallFace || scene.test(body.position + V3{0,10,0}, {}, true, unused)) issue = Seam;
        if (!body.wallFace) return;
        const V2 n = unit(V2{body.wall.normal.x,body.wall.normal.z});
        facing = std::fabs(n.x*dir.x + n.z*dir.z);
        if (facing >= .86602545f) state = ThrowStay, age = 0, speed = 0;
        else {
            dir = unit(verticalize({n.x,0,n.z},v));
            state = Slide;
        }
    }
    SMO_HD void launch(const CapTerrain& scene, const Shapes& shape, Collider& solver,
                       V3 p, V3 rest, V3 ahead, int order, bool curved = false, bool two = false) {
        *this = Cappy{};
        if (two || curved || order < 1 || order > 3) {
            issue = two ? TwoPlayers : curved ? Swing : UnknownChain;
            return;
        }
        const V3 from = p - rest + V3{0,70,0};
        V3 normal;
        if (scene.test(from-ahead*5.f, ahead*210.f, false, normal)) {
            if (std::fabs(normal.y) >= .34202015f) issue = Tilt;
            state = Blocked;
            return;
        }
        chain = order;
        dir = ahead;
        body.position = from + ahead*150.f;
        body.pose = Pose::upright({0,1,0}, ahead * -1.f);
        body.size = 20;
        speed = chain == 3 ? 64 : 32;
        state = Flying;
        move(scene,shape,solver);
    }
    SMO_HD void advance(const CapTerrain& scene, const Shapes& shape, Collider& solver, bool held) {
        if (issue != Known) return;
        ++age;
        if (state == Trample) {
            if (age >= 15) recall();
        } else if (state == ThrowStay) {
            if ((!held && age >= 20) || age >= 120) recall();
        } else if (state == Flying || state == Slide) {
            const int brake = chain == 3 ? 4 : 12;
            if (age >= brake) speed -= (chain == 3 ? 64.f : 32.f)/10;
            if (age >= brake+9 || speed <= 0) state = ThrowStay, speed = 0, age = 0;
            else move(scene,shape,solver);
        } else if (state == Return) {
            // Steering and residual velocity have not been verified.
            issue = ReturnPath;
        }
    }
};
}  // namespace smo
