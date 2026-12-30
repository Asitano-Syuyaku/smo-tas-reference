#pragma once
// Jump, cap throw and fall states under normal gravity: input to one frame of motion.
// Same operations as air.py and pose.py, plus the terrain response.
#include "collider.hpp"

namespace smo {
struct V2 { float x = 0, z = 0; };
SMO_HD inline V2 operator+(V2 a, V2 b) { return {a.x + b.x, a.z + b.z}; }
SMO_HD inline V2 operator-(V2 a, V2 b) { return {a.x - b.x, a.z - b.z}; }
SMO_HD inline V2 operator*(V2 a, float k) { return {a.x * k, a.z * k}; }
SMO_HD inline float dot(V2 a, V2 b) { return a.x * b.x + a.z * b.z; }
SMO_HD inline float length(V2 a) { return std::sqrt(dot(a, a)); }
SMO_HD inline V2 unit(V2 a) { const float n = length(a); return n >= .001f ? a * (1.f / n) : V2{}; }
SMO_HD inline V3 unit(V3 a) { return a * (1.f / length(a)); }

/// STAS stick units, with the camera looking along -Z (/absStick on).
SMO_HD inline V2 stick(int x, int y) {
    const V2 raw{float(x / 32767.), float(-y / 32767.)};
    const float n = length(raw);
    return n < .1f ? V2{} : n <= 1 ? raw : unit(raw);
}
/// TSV ls(radius; degrees).
SMO_HD inline V2 stickAngle(double degrees, double radius = 1) {
    const double a = degrees * (3.14159265358979323846 / 180);
    return stick(int(32767 * radius * std::cos(a)), int(32767 * radius * std::sin(a)));
}

/// CapBounce: off Cappy out of a dive. CatchBounce: the normal one, off Cappy out of anything else. Vault: off Cappy out of a roll. Still: start of a ground pound.
enum class Action : uint8_t { FJ, SJ, TJ, CRJ, SpinJump, CT, Fall, CapBounce, Vault, GroundPoundJump, Dive, Still, Run, Roll, SpinGround, CatchBounce, WallSlide, WallJump, CapCatchPop, Damage };
struct Profile { float gravity; int extend; };
SMO_HD inline Profile profile(Action a) {
    constexpr Profile table[] = {{1.5f, 10}, {1.5f, 10}, {1.f, 10}, {1.3f, 10}, {.4f, 0}, {.3f, 0}, {1.5f, 0},
                                 {1.f, 0}, {1.f, 0}, {1.5f, 0}, {2.f, 0}, {0.f, 0}, {0.f, 0}, {0.f, 0}, {0.f, 0}, {1.f, 0}, {0.f, 0}, {.95f, 0}, {.8f, 0}, {.95f, 0}};
    return table[int(a)];
}

SMO_HD inline Quat axisAngle(V3 axis, float angle) {
    const float h = angle * .5f, s = sinf_(h);
    return {axis.x * s, axis.y * s, axis.z * s, cosf_(h)};
}
SMO_HD inline V3 rotate(Quat q, V3 v) {
    const V3 u{q.x, q.y, q.z}, t = v * q.w + cross(u, v);
    const float d = -dot(v, u);
    return {(q.y * t.z + (q.w * t.x - q.z * t.y)) - q.x * d, ((q.z * t.x + q.w * t.y) - q.x * t.z) - q.y * d,
            (q.w * t.z + (q.x * t.y - q.y * t.x)) - q.z * d};
}

/// al::alongVectorNormalH: project on the plane of up, then turn up onto the normal.
SMO_HD inline V3 along(V3 v, V3 up, V3 normal) {
    const V3 axis = cross(up, normal);
    const float square = dot(axis, axis);
    const bool turn = square >= .001f * .001f;
    const V3 n = turn ? up : normal, flat = v - n * dot(n, v);
    if (!turn) return flat;
    const float len = std::sqrt(square);
    return rotate(axisAngle(axis * (1.f / len), atan2Game(len, dot(up, normal))), flat);
}

/// Actor orientation: the columns of the base matrix.
struct Pose {
    M34 m;
    SMO_HD V3 up() const { return {m.m[0][1], m.m[1][1], m.m[2][1]}; }
    SMO_HD V3 front() const { return {m.m[0][2], m.m[1][2], m.m[2][2]}; }
    /// The front direction carried from the actor's up to world up.
    SMO_HD V3 level() const { return along(front(), up(), {0, 1, 0}); }
    SMO_HD static Quat align(V3 up, V3 front) {
        const V3 r = unit(cross(up, front));
        up = unit(up);
        const V3 f = cross(r, up);
        return toQuat({{{r.x, up.x, f.x, 0}, {r.y, up.y, f.y, 0}, {r.z, up.z, f.z, 0}}});
    }
    static SMO_HD V3 quatUp(Quat q) {
        return {2 * q.x * q.y - 2 * q.w * q.z, 1.f - 2 * q.x * q.x - 2 * q.z * q.z, 2 * q.x * q.w + 2 * q.y * q.z};
    }
    /// rs::slerpUpFront toward the ground normal, at most 45 degrees from world up.
    SMO_HD void approach(V3 up, V3 front, float rate, float widest = 45) {
        V3 goal{0, 1, 0}, axis = cross(goal, up);
        const float square = dot(axis, axis);
        if (square >= 1.0000001e-06f) {
            axis = axis * (1.f / std::sqrt(square));
            const float angle = acosf_(least(1.f, most(-1.f, dot(goal, up))));
            goal = rotate(axisAngle(axis, angle * least(1.f, widest * kRad / angle)), goal);
            normalize(goal);
        }
        const V3 f0 = unit(front), side = unit(cross(up, f0)), u = cross(f0, side);
        const V3 level = quatUp(toQuat({{{side.x, u.x, f0.x, 0}, {side.y, u.y, f0.y, 0}, {side.z, u.z, f0.z, 0}}}));
        V3 f = along(front, level, goal);
        if (!tryNormalize(f)) return;
        m = toMatrix(align(quatUp(slerp(toQuat(m), align(goal, f), rate)), f));
    }
    /// The rotation whose up is up and whose front is nearest to front, as the game's makeQuatUpFront.
    SMO_HD static Quat upright(V3 up, V3 front) {
        V3 r = cross(up, front);
        normalize(r);
        const V3 f = cross(r, up);
        return toQuat({{{r.x, up.x, f.x, 0}, {r.y, up.y, f.y, 0}, {r.z, up.z, f.z, 0}}});
    }
    /// Standing on a part that does not turn: the front goes through its matrices and back.
    SMO_HD void follow() {
        V3 f = verticalize(up(), front());
        tryNormalize(f);
        m = toMatrix(upright(up(), f));
    }
    /// PlayerStateWait on level ground, with PlayerConst's SlerpQuatRateWait.
    SMO_HD void wait() { m = toMatrix(slerp(toQuat(m), upright({0, 1, 0}, front()), .15f)); }
    /// rs::slerpSkyPoseAir: upside down and facing away, the rotation goes straight to the goal.
    SMO_HD void sky(V3 direction, float rate) {
        if (dot(direction, front()) > 0 || up().y > 0) return void(approach(direction, rate));
        m = toMatrix(slerp(toQuat(m), align({0, 1, 0}, direction), rate));
    }
    /// rs::slerpUpFront toward world up and a horizontal direction.
    SMO_HD Quat approach(V3 direction, float rate) {
        const V3 f = unit(V3{direction.x, 0, direction.z});
        const Quat q = slerp(toQuat(m), align({0, 1, 0}, f), rate);
        const V3 u{2 * q.x * q.y - 2 * q.w * q.z, 1.f - 2 * q.x * q.x - 2 * q.z * q.z, 2 * q.x * q.w + 2 * q.y * q.z};
        const Quat r = align(u, f);
        m = toMatrix(r);
        return r;
    }
};

/// PlayerActionTurnControl.
struct Turn {
    float speed = 0;
    int sign = 0, count = 0;
    bool held = false;
    V3 previous, direction;
    float history[5] = {};

    SMO_HD void update(V2 control, V3 facing) {
        facing = unit(facing);
        if (control.x == 0 && control.z == 0) {
            const float s = most(0.f, speed - .6f);
            *this = Turn();
            speed = s;
            direction = facing;
            return;
        }
        constexpr float degrees = 57.295776f;
        const V3 target = unit(V3{control.x, 0, control.z}), before = held ? unit(previous) : target;
        const float twist = held ? between(before, target) * degrees : 0;
        const int twistSign = signOf(cross(before, target).y);
        if (twist >= 70) {
            count = 0;
        } else {
            if (count == 5) for (int i = 0; i < 4; ++i) history[i] = history[i + 1];
            history[count == 5 ? 4 : count++] = twist;
        }
        const float angle = between(facing, target), error = angle * degrees;
        const V3 axis = cross(facing, target);
        int s = signOf(axis.y);
        bool keep = false, revolve = false;
        if (sign) {
            if (twistSign * sign <= 0) {
                keep = twist < 1;
                speed = most(0.f, speed - twist);
            } else if (s * twistSign < 0) {
                double sum = 0;
                for (int i = 0; i < count; ++i) sum += history[i];
                revolve = sum / 5 > 10 || twist > 3;
                keep = !revolve;
            }
        }
        const float bound = 6 * least(1.f, most(.25f, length(control) / .8f));
        if (error >= 135) speed = least(25.f, speed + 25.f);
        else if (error < 1) speed = most(0.f, speed - .6f);
        else if (speed >= bound) speed = most(0.f, speed - 2.5f);
        else speed = least(bound, speed + bound / 20);
        const float limit = speed * kRad;
        Quat q;
        const float widest = most(std::fabs(axis.x), most(std::fabs(axis.y), std::fabs(axis.z)));
        if (revolve || (dot(facing, target) < 0 && widest <= .01f)) {
            s = twistSign > 0 ? 1 : -1;
            q = axisAngle({0, float(s), 0}, limit);
        } else if (length(axis) >= .001f && angle >= .001f) {
            q = axisAngle(unit(axis), angle * least(1.f, limit / angle));
        }
        direction = unit(rotate(q, facing));
        previous = target;
        held = true;
        if (!(keep && s)) sign = s;
    }

    /// Leaning 85 degrees or more: straight to the stick, or along the actor's own front.
    SMO_HD void updateSky(V2 control, const Pose& pose) {
        if (control.x == 0 && control.z == 0) {
            *this = Turn();
            direction = pose.up().y < 0 ? pose.front() * -1.f : pose.front();
        } else {
            const V3 target = unit(V3{control.x, 0, control.z});
            const float twist = held ? between(unit(previous), target) * 57.295776f : 0;
            if (twist >= 70) {
                count = 0;
            } else {
                if (count == 5) for (int i = 0; i < 4; ++i) history[i] = history[i + 1];
                history[count == 5 ? 4 : count++] = twist;
            }
            direction = target;
        }
        speed = 25;
    }

    /// The same control on the ground: limit is 6.5 to 8.5 degrees per frame, by speed.
    /// Returns false where the game would start to brake or turn on the spot.
    V3 plane;
    SMO_HD bool updateGround(V3 control, float pressed, const Pose& pose, V3 n, float limit) {
        V3 facing = along(pose.front(), pose.up(), n), target = control;
        tryNormalize(facing);
        const bool any = tryNormalize(target);
        if (!any) {
            const float s = most(0.f, speed - limit / 20);
            *this = Turn();
            speed = s;
            direction = facing;
            return false;
        }
        V3 before;
        bool known = held;
        if (known) before = along(previous, plane, n), known = tryNormalize(before);
        float mean = 0;
        if (!known || dot(target, before) < .34202f) {
            count = 0;
        } else {
            if (count == 5) for (int i = 0; i < 4; ++i) history[i] = history[i + 1];
            history[count == 5 ? 4 : count++] = between(before, target) * 57.295776f;
            for (int i = 0; i < count; ++i) mean += history[i];
            mean /= 5;
        }
        if ((!known || mean <= 1) && dot(target, facing) <= -.087156f) return false;
        const float twist = between(known ? before : facing, target) * 57.295776f;
        V3 turned = cross(before, target), axis = cross(facing, target);
        tryNormalize(turned);
        const int twistSign = signOf(dot(turned, n));
        V3 toward = axis;
        const bool aside = tryNormalize(toward);
        int s = aside ? signOf(dot(toward, n)) : 0;
        bool keep = false, revolve = false;
        if (known && sign) {
            if (twistSign * sign <= 0) {
                if (twist < most(.5f, speed)) speed = most(0.f, speed - twist), keep = twist < .5f;
                else speed = 0;
            } else if (aside && s * twistSign < 0) {
                revolve = mean > 10 || twist > 3;
                keep = !revolve;
            }
        }
        const float angle = between(facing, target), error = angle * 57.295776f;
        const float bound = most(.25f, least(1.f, pressed / .8f)) * limit;
        if (error < .5f) speed = most(0.f, speed - limit / 20);
        else if (error >= 45) speed = least(limit, speed + limit / 5);
        else if (speed >= bound) speed = most(0.f, speed - limit / 20);
        else speed = least(bound, speed + bound / 20);
        const float most_ = speed * kRad;
        Quat q;
        const float widest = most(std::fabs(axis.x), most(std::fabs(axis.y), std::fabs(axis.z)));
        if (revolve || (dot(facing, target) < 0 && widest <= .01f)) {
            s = twistSign > 0 ? 1 : -1;
            q = axisAngle(n * float(s), most_);
        } else if (aside && angle >= .001f) {
            q = axisAngle(toward, angle * least(1.f, most_ / angle));
        }
        direction = rotate(q, facing);
        normalize(direction);
        previous = target;
        plane = n;
        held = true;
        if (!(keep && s)) sign = s;
        return true;
    }
    /// calcTurnPowerRate, unsigned
    SMO_HD float power(float limit) const {
        const float t = least(1.f, most(0.f, (speed - .5f) / (limit - .5f)));
        return (t * -.5f + 1.5f) * t * t;
    }

private:
    SMO_HD static float between(V3 a, V3 b) { return acosf_(least(1.f, most(-1.f, dot(a, b)))); }
    SMO_HD static int signOf(float v) { return std::fabs(v) < .001f ? 0 : v > 0 ? 1 : -1; }
};

// PlayerInput after wall contact. Upright Mario, horizontal normals, /absStick on.
struct WallInput {
    int hold = 0;
    float weight = 0;
    V3 normal;
    V2 original;

    // Called before the next frame's movement using the previous collision.
    SMO_HD void update(V2 raw, V3 contact = {}) {
        if (hold > 0) --hold;
        if (!nearZero(contact)) {
            if (!hold || dot(normal, contact) > .087155744f || dot(original, raw) < .9848077f) {
                normal = contact;
                original = raw;
            }
            hold = 5;
        }
        if (hold) weight += (1.f - weight) * .1f;
        else {
            weight += (0.f - weight) * .05f;
            if (weight < .005f) weight = 0;
        }
    }

    SMO_HD V3 apply(V3 v, V3 up) const {
        if (weight <= 0 || nearZero(v)) return v;
        V3 n = verticalize(up, normal);
        if (!tryNormalize(n)) return v;
        V3 t = cross(n, up);
        normalize(t);
        const float h = length(v), side = dot(v, n);
        const float a = acosf_(most(-1.f, least(1.f, dot(v, t))));
        const float limit = side <= 0 ? 50.f : 25.f;
        constexpr float pi = 3.1415927f, half = 1.5707964f, low = 1.3962635f, high = 1.7453293f;
        const float begin = limit * pi / 180.f, end = (180.f - limit) * pi / 180.f;
        float angle = 0;
        if (a >= end) angle = pi;
        else if (a > high) angle = half + least(half, (a - high) * pi * .5f / (end - high));
        else if (a >= low) angle = half;
        else if (a > begin) angle = least(half, (a - begin) * pi * .5f / (low - begin));
        const V3 along = t * (h * cosf_(angle)), away = n * (h * sinf_(angle));
        const V3 target = side >= 0 ? along + away : along - away;
        return target * weight + v * (1.f - weight);
    }
};

/// shake: a swing while rolling. push: Y or X pressed while rolling.
struct Pad { V2 control; bool jump = false, shake = false, push = false; };

struct Player {
    V3 p, v;
    V2 axis, side;
    float cap = 0;
    Action action = Action::SJ;
    int age = 0;
    bool extending = true, landed = false;
    Turn turn;
    Pose pose;
    Body body;
    // Jump buffering and the SJ to FJ / TJ choice on landing.
    bool jumpHeld = true, chain = false, relaunch = false;
    /// handy: Cappy came back at most 10 frames ago. returned: a jump off the ground began then, so it is a Cap Return Jump.
    bool handy = false, returned = false;
    uint8_t wait = 8;  // frames of a throw on the ground before a jump
    uint8_t span = 0;  // its length until Mario runs again, 0 where that is not known
    int buffered = 0;
    float power = 0;
    float height = -1;  // of the jump about to start, if already known
    V2 lastLanding;
    V3 skew;  // CT root offset: applied once, then undone over ten frames
    M34 before;  // the pose a CT replaces
    V3 aim;  // the throw of a CT that took over the joint's rotation
    bool leaning = false;
    /// JointRoot on the frame before a CT: cos and sin of its rotation about X, translation Y and Z. c = 1: not leaning.
    struct Joint { float c = 1, s = 0, y = 0, z = 0; } joint;
    Action next = Action::FJ;
    // On foot between jumps. jumps: how many of a triple jump have landed, for ten frames.
    bool walks = false;  // a landing without a buffered jump starts to run instead of ending
    bool carryOn = false;
    int jumps = 0, jumpsAge = 0, offFloor = 0;
    V3 plane, snapped, groundMove;
    float hill = 0, tilt = 0;
    // Rolling. boost: how strong the last one was, 0 to 3. shaken: the game sees a swing one frame late.
    int rollAge = 0, boost = 0, swung = 0;
    // How long since the last roll input on the ground, and since the last charged boost.
    int pushGap = 0, sinceCharged = 0;
    bool hopping = false, shaken = false;

    /// Start an accepted action at the transition frame. power < 0 selects the jump's own.
    /// normal: of the ground, or for a jump without contact, Mario's own up direction.
    SMO_HD void start(Action a, V3 normal = {0, 1, 0}, V3 ground = {}, float strength = -1) {
        action = a;
        age = 0;
        lock = 0;
        extending = profile(a).extend > 0;
        turn = Turn();
        const V2 ahead{pose.front().x, pose.front().z};
        if (a == Action::Still) {
            v = {};
            return;
        }
        if (a == Action::Dive) {
            V2 h = unit(V2{v.x, v.z});
            h = (h.x || h.z ? h : ahead) * 20;
            v = {h.x, 28 + most(0.f, v.y), h.z};
            cap = 20;
            return;
        }
        if (a == Action::Damage) {
            // Dive bonk, neutral input. The first update has no gravity.
            const V2 back = unit(V2{v.x,v.z}) * -2.f;
            v = {back.x,12,back.z};
            return;
        }
        const V3 v0 = v;
        if (a == Action::CapCatchPop) strength = 10;
        const int kind = a == Action::CapCatchPop ? int(Action::CT) : a == Action::CatchBounce ? 10 : a == Action::WallJump ? 11 : int(a);
        if (strength < 0) {
            constexpr float fixed[] = {0, 0, 0, 22, 20, 6, 0, 22, 32, 40, 25, 23};
            strength = a <= Action::TJ ? jumpPower(a, v0, normal) : a == Action::Fall ? v0.y : fixed[kind];
        }
        const float into = dot(V2{normal.x, normal.z}, V2{v0.x, v0.z}) + normal.y * v0.y;
        const V2 h = V2{v0.x, v0.z} - V2{normal.x, normal.z} * into;
        axis = unit(h);
        if (axis.x == 0 && axis.z == 0) axis = ahead;
        constexpr float base[] = {14, 14, 14, 14, 8, 7, 11, 14, 14, 14, 14, 8.6f}, top[] = {30, 30, 30, 30, 8, 7, 30, 30, 30, 30, 30, 8.6f};
        constexpr float first[] = {24, 24, 24, 24, 8, 7, 30, 24, 24, 24, 24, 8.6f};
        const float before = length(h);
        // Out of a dive, always 20 fast in the records, a bounce starts at 16.
        const float speed = a == Action::CapBounce && before >= .001f ? 16.f : least(first[kind], before);
        V2 boost;
        if ((ground.x || ground.z) && a != Action::CT && a != Action::Fall) boost = inertia(axis * speed, {ground.x, ground.z});
        cap = most(speed, least(top[kind], base[kind] + length(boost)));
        const V2 w = axis * speed + boost;
        v = {w.x, strength, w.z};
        side = unit(V2{axis.z, -axis.x});
        power = strength;
    }

    /// Air cap throw: turns to the throw direction at once.
    SMO_HD void capThrow(V3 direction, V3 offset = {}) {
        pose.m = toMatrix(Pose::align({0, 1, 0}, unit(V3{direction.x, 0, direction.z})));
        start(Action::CT);
        skew = offset;
        leaning = false;
        if (joint.c < .5f) lean(unit(V3{direction.x, 0, direction.z}));
    }

    /// PlayerStateSpinCap::updateSpinAirNerve when JointRoot leans 60 degrees or more: the actor takes the
    /// joint's rotation, turned to the throw, and moves so that the joint stays where it was.
    SMO_HD void lean(V3 aim) {
        const M34& actor = before;
        const Joint joint = this->joint;
        const float c = joint.c, s = joint.s;
        const V3 u{actor.m[0][1], actor.m[1][1], actor.m[2][1]},
            f{actor.m[0][2], actor.m[1][2], actor.m[2][2]};
        // The game reads the joint's directions back from the quaternion it has set.
        const V3 jointUp = u * c + f * s, jointFront = f * c - u * s;
        if (jointUp.y >= .5f) return;
        const Quat turned = toQuat({{{actor.m[0][0], jointUp.x, jointFront.x, 0}, {actor.m[1][0], jointUp.y, jointFront.y, 0},
                                     {actor.m[2][0], jointUp.z, jointFront.z, 0}}});
        const V3 top = Pose{toMatrix(turned)}.up(), ahead = Pose{toMatrix(turned)}.front();
        leaning = true;
        this->aim = aim;
        this->joint = {};  // for this throw only
        V3 goalUp = top, goalFront = ahead;
        const float side = dot(top, aim);
        if (std::fabs(side) <= std::fabs(dot(ahead, aim))) {
            goalFront = aim;
        } else {
            const V3 along{0, top.y, 0};
            float size = length(top - along);
            if ((side > 0 && ahead.y > 0) || (side < 0 && ahead.y < 0)) size = -size;
            goalUp = aim * size + along;
        }
        // Through world coordinates and back, rounded as in the game.
        pose.m = toMatrix(turned);
        const V3 root = u * joint.y + f * joint.z + p, arm = root - p;
        const V3 side0{actor.m[0][0], actor.m[1][0], actor.m[2][0]};
        const V3 local{dot(side0, arm), dot(u, arm), dot(f, arm)};
        pose.approach(goalUp, goalFront, 1, 180);
        skew = root - (pose.m.rotate(local) + p);
    }

    /// Change to an action the caller knows is accepted now, such as a dive or a bounce off Cappy.
    SMO_HD void begin(Action a, V2 control) {
        chain = false;
        if (a == Action::CT) {
            const V3 f = pose.level();
            before = pose.m;
            capThrow(control.x || control.z ? V3{control.x, 0, control.z} : f);
        } else {
            if (a == Action::CatchBounce) {  // PlayerStateJump::appear, a high trample: TrampleRisingBrakeVelH while rising
                if (!control.x && !control.z) v = {};
                else if (v.y > 0) v.x *= .3f, v.z *= .3f;
            }
            start(a, a <= Action::CRJ || (a >= Action::CapBounce && a <= Action::GroundPoundJump) || a == Action::CatchBounce ? pose.up() : V3{0, 1, 0});
        }
    }

    // PlayerJudgeWallHitDown on ordinary walls (MASTER 3.10).
    SMO_HD bool diveBonk() const {
        if (body.wall.depth < 0 || body.ground.depth >= 0) return false;
        const V3 n = body.wall.normal, f = pose.level();
        return dot(unit(V2{n.x,n.z}),unit(V2{f.x,f.z})) <= -.57357644f;
    }

    /// Advance one frame. Returns false once the segment has ended by landing.
    /// change: 0, or the action that replaces the current one, plus 1.
    /// small: the shapes of a roll.
    SMO_HD SMO_NOINLINE bool step(Pad pad, Surroundings around, const Shapes& shapes, Collider& solver, int change = 0,
                     const Shapes* small = nullptr, WallInput* wall = nullptr) {
        buffered = pad.jump && !jumpHeld ? 5 : buffered ? buffered - 1 : 0;
        jumpHeld = pad.jump;
        if (relaunch) {
            start(next, body.ground.depth >= 0 ? body.groundNormal : pose.up(), support(around, body.ground, true), height);
            height = -1;
            relaunch = false;
        }
        const bool onGround = body.onGround(v);
        V3 inertia;  // PlayerExternalVelocity: the last ground motion, for a run off the edge
        if (onGround) {
            left = jumped = false;
            groundMove = {};
            if (body.ground.part >= 0) {
                const Part& gp = around.part(body.ground.part);
                if (gp.moving) {
                    groundMove = gp.carry(body.groundPoint);
                    if (dot(groundMove, body.groundNormal) > 0) groundMove = verticalize(body.groundNormal, groundMove);
                }
            }
        } else if (carryOn) {
            inertia = groundMove;
        } else {
            groundMove = {};
        }
        carryOn = false;
        solver.depth = 0;
        if (wall) wall->update(pad.control, body.wallFace ? body.wall.normal : V3{});
        if (action == Action::Roll) return roll(pad, onGround, around, shapes, *small, solver, wall);
        if (action == Action::SpinGround) return spin(pad, around, shapes, solver, wall);
        if (walks && action == Action::Run) return run(pad, around, shapes, solver, inertia, wall);
        if (wall && wall->weight > 0) {
            const V3 input = wall->apply({pad.control.x, 0, pad.control.z}, {0, 1, 0});
            pad.control = {input.x, input.z};
        }
        if (walks && landed) return touchDown(pad, around, shapes, solver, small);
        const bool takeoff = landed;
        if (takeoff && (!buffered || !chain || change)) return false;
        if (change) {
            const Action nextAction = Action(change - 1);
            // A wall kick into SpinAir normalizes the throw direction before
            // slerpUpFront normalizes its horizontal projection again.
            const V2 control = wall && nextAction == Action::CT ? unit(pad.control) : pad.control;
            if (wall && action == Action::CT && nextAction == Action::Still)
                pose.m = toMatrix(toQuat(pose.m));
            // PlayerStateSpinCap::cancelPoseInterpole: a ground pound out of a leaning CT stands Mario up at once.
            // Also when Cappy turns the chosen pound into a bounce before it has moved.
            if (action == Action::CT && (nextAction == Action::Still || nextAction == Action::CatchBounce) && leaning && age < 20) {
                pose.m = toMatrix(Pose::upright({0, 1, 0}, aim));
                pose.m = toMatrix(Pose::upright({0, 1, 0}, pose.front()));  // measured: rebuilt once more on this frame
            }
            begin(nextAction, control);
        } else if (action == Action::CT && age == 24) start(Action::Fall);
        if (action != Action::WallSlide && action != Action::CapCatchPop && action != Action::Damage) {
            // The locked kick retains its speed on contact until the slide starts.
            if (body.wall.depth >= 0 && !(action == Action::WallJump && lock)) wallHit(support(around, body.wall));
            if (body.ceiling.depth >= 0) v.y = 0, extending = false;
        }
        if (action == Action::CT && age < 10) {
            if (age == 0) p = p + skew;
            p = p - skew * .1f;
        }
        if (action == Action::WallSlide && !change) {
            if (slideJump) jumped = true, jumpedAt = p, jumpedWall = body.wall.normal, wallJump(), slideJump = false;
            else if (slideFollow()) slideMove(pad.control), slideJump = buffered > 0;
            else left = true, leftAt = p, start(Action::Fall), fresh = true;
        }
        if (action != Action::WallSlide && !fresh) accelerate(pad);
        fresh = false;
        ledge = slides && !takeoff && mayGrab(pad, around, solver);
        if (slides && action != Action::WallSlide && action <= Action::WallJump && action != Action::Dive && action != Action::Still
            && !takeoff && wallKeep(pad, around, solver)) slideStart();
        const float h = length(V2{v.x, v.z});
        if (takeoff) {
            if (h > cap) v.x *= cap / h, v.z *= cap / h;
            // The next jump's appear(): follow the ground, minus 3, and slow down at walls again.
            v = along(v, {0, 1, 0}, body.groundNormal) - body.groundNormal * 3;
            if (body.wall.depth >= 0) wallHit(support(around, body.wall));
        }
        solver.collide(body, around, shapes, p, toQuat(pose.m), v);
        p = body.position;
        landed = !takeoff && body.onGround(v);
        if (takeoff) {
            next = follow();
            returned = handy;
            relaunch = true;
            chain = false;
        }
        return true;
    }

    SMO_HD float speed() const { return length(V2{v.x, v.z}); }

    // The ledge conditions of the game that can be told apart cheaply hold. Mario may hang on the ledge.
    bool ledge = false;

    // Wall slide: the wall's normal, the one the speed is split by, the speed along the wall.
    bool slides = false;  // slide by itself where the game does
    int lock = 0;         // PlayerActionAirMoveControl: frames that ignore the stick
    V3 slideWall, slideKeep;
    float slideSide = 0;
    bool slideJump = false, fresh = false;
    // PlayerWallActionHistory: where the last slide was left without a wall jump, and the last wall jump.
    bool left = false, jumped = false;
    V3 leftAt, jumpedAt, jumpedWall;

    /// rs::judgeEnableWallKeepHistory
    SMO_HD bool wallAgain() const {
        if (left && p.y - leftAt.y > -160) return false;
        if (!jumped) return true;
        const V3 d = p - jumpedAt;
        const float away = length(V2{d.x, d.z}), c = dot(body.wall.normal, jumpedWall);
        if (c <= -.34202015f) return !(away > 1500 && d.y > 1500 - away);
        const bool square = c <= .087155744f;
        const float t = least(1.f, most(-1.f, ((square ? 1000.f : 750.f) - away) / (square ? 500.f : 750.f)));
        return !(d.y > (t - 1) * 750);
    }

    /// The edge test shared by rs::findWallCatchPos and findWallCatchPosWallHit, without its checks for free
    /// space. So it also answers yes for some ledges that the game rejects, never the other way round.
    SMO_HD bool edge(V3 dir, V3 at, V3 n, Surroundings around, const Collider& solver) const {
        if (-dot(dir, n) < .5f) return false;
        const V3 in = unit(V3{-n.x, 0, -n.z});
        const float top = least(at.y, p.y) + 120, reach = top - at.y + 3;
        if (reach <= 0) return false;
        for (float depth : {5.f, 2.5f}) {
            const V3 from{at.x + in.x * depth, top, at.z + in.z * depth};
            V3 floor;
            if (solver.arrow(around, from, {0, -reach, 0}, floor) && floor.y >= .7313537f) return true;
        }
        return false;
    }

    /// PlayerJudgeWallCatch, and PlayerJudgeWallCatchInputDir in a fall.
    SMO_HD SMO_NOINLINE bool mayGrab(const Pad& pad, Surroundings around, const Collider& solver) const {
        if (body.size == 0) return false;  // the solver has not collected any triangles yet
        if (body.ground.depth >= 0 || !(v.y < 0) || action > Action::WallJump || action == Action::Dive
            || action == Action::Still || action == Action::Run || action == Action::Roll || action == Action::SpinGround) return false;
        const bool touch = body.wall.depth >= 0;
        if (touch && edge(pose.front(), body.wallPoint, body.wall.normal, around, solver)) return true;
        if (action != Action::Fall) return false;
        V3 dir{pad.control.x, 0, pad.control.z}, n;
        if (nearZero(dir)) dir = touch ? body.wall.normal * -1.f : pose.front() * -1.f;
        dir.y = 0;
        if (nearZero(dir)) return false;
        dir = unit(dir);
        float rate;
        if (!solver.arrow(around, p, dir * 75.f, n, &rate) || std::fabs(n.y) >= .34202015f) return false;
        return edge(dir, p + dir * (75.f * rate), n, around, solver);
    }

    /// The rotation whose front is front and whose up is nearest to up.
    SMO_HD static Quat facing(V3 front, V3 up) {
        front = unit(front);
        const V3 r = unit(cross(up, front)), u = cross(front, r);
        return toQuat({{{r.x, u.x, front.x, 0}, {r.y, u.y, front.y, 0}, {r.z, u.z, front.z, 0}}});
    }

    /// PlayerJudgeWallKeep::update
    SMO_HD SMO_NOINLINE bool wallKeep(const Pad& pad, Surroundings around, const Collider& solver) const {
        if (body.ground.depth >= 0 || body.wall.depth < 0 || !(v.y < 0) || !wallAgain()) return false;
        const V3 n = body.wall.normal;
        V3 floor;
        if (solver.arrow(around, p, {0, -120, 0}, floor)) return false;
        if (-dot(pose.front(), n) < .5f) return false;
        const float away = n.x * pad.control.x + n.z * pad.control.z;
        if (away > 0 && away < .5f) return false;
        if (nearZero(V3{v.x, 0, v.z})) return false;
        V3 hit;
        if (!solver.arrow(around, p + pose.up() * 120.f, n * -77.f, hit)) return false;
        if (body.wallFace) return true;
        const V3 side = unit(cross(n, {0, -1, 0})) * 50.f, at = body.wallPoint - n * 5.f;
        return !(solver.arrow(around, at + side, side * -1.f, hit) && bent(n, hit))
            && !(solver.arrow(around, at - side, side, hit) && bent(n, hit));
    }

    /// WallFollowAngleH 20 and WallFollowAngleV 30 degrees.
    SMO_HD static bool bent(V3 a, V3 b) {
        const V2 ha = unit(V2{a.x, a.z}), hb = unit(V2{b.x, b.z});
        if (dot(ha, hb) < .9396926f) return true;
        const float d = acosf_(least(1.f, most(-1.f, a.y))) - acosf_(least(1.f, most(-1.f, b.y)));
        return std::fabs(d) > 30.f * kRad;
    }

    /// PlayerStateNormalWallSlide::appear.
    SMO_HD void slideStart() {
        const V3 n = body.wall.normal, down{0, -1, 0};
        action = Action::WallSlide;
        age = -1;
        slideWall = slideKeep = n;
        slideSide = 0;
        turn = Turn();
        pose.m = toMatrix(facing(n * -1.f, {0, 1, 0}));
        v = {};
        addLimited(v, n * -15.f, 15);
        body.position = p;
        body.size = 20;  // the collider is reset with small shapes
        body.pose = toQuat(pose.m);
        if (!body.wallFace) {
            const V3 off = verticalize(n, p - body.wallPoint), t = unit(cross(n, down)), u = unit(cross(n, t));
            p = p - verticalize(u, off);
        }
        const float gap = most(0.f, dot(p - body.wallPoint, n) - 55.f);
        p = p - n * gap;
    }

    /// PlayerStateNormalWallSlide::followNormal. False: the slide ends and Mario falls.
    SMO_HD bool slideFollow() {
        const V3 down{0, -1, 0};
        if (body.wall.depth >= 0 && !bent(slideWall, body.wall.normal)) {
            const V3 n = body.wall.normal, side = unit(cross(n, down));
            slideWall = n;
            pose.m = toMatrix(slerp(toQuat(pose.m), facing(n * -1.f, {0, 1, 0}), .25f));
            const V3 axis = unit(cross(n, side)), keep = unit(verticalize(axis, pose.front())) * -1.f;
            v = along(v, slideKeep, keep);
            slideKeep = keep;
            if (!body.onGround(v)) return true;
        }
        v = verticalize(slideKeep, v);
        return false;
    }

    /// One frame on the wall: 4 frames held still, then sliding down.
    SMO_HD void slideMove(V2 control) {
        const V3 push = slideKeep * -15.f, g{0, -1, 0};
        if (++age <= 3) return addLimited(v, push, 15);
        const V3 down = unit(verticalize(slideKeep, g));
        V3 into = slideKeep * dot(slideKeep, v);
        const V3 rest = v - into, side = unit(cross(slideKeep, down));
        V3 fall = down * dot(down, rest);
        const float goal = (control.x * side.x + control.z * side.z) * 3.f;
        slideSide = slideSide < goal ? least(goal, slideSide + .1f) : most(goal, slideSide - .1f);
        addLimited(into, push, 15);
        addLimited(fall, down * .5f, 15);
        v = side * slideSide + into + fall;
    }

    /// PlayerStateNormalWallJump::exeJump: straight away from the wall.
    SMO_HD void wallJump() {
        const V3 away = pose.front() * -1.f;
        v = away * 8.6f;
        pose.m = toMatrix(facing(away, {0, 1, 0}));
        start(Action::WallJump);
        // The kick can start with the previous slide frame still touching the overhang.
        if (body.ceiling.depth >= 0) v.y = 0;
        lock = 25;
    }

    /// Leave the ground at the start of a jump: PlayerStateJump::appear after this frame's movement.
    SMO_HD void hop() {
        if (body.ground.depth >= 0 && body.grounded == 1) v = along(v, {0, 1, 0}, body.groundNormal) - body.groundNormal * 3;
        next = jumps == 0 ? Action::FJ : jumps == 1 ? Action::SJ : Action::TJ;
        returned = handy;
        if (next == Action::TJ) {
            const V2 h{v.x, v.z}, f = unit(V2{pose.front().x, pose.front().z}), a = f * dot(f, h);
            if (length(a) < 14 * .99f || dot(unit(a), lastLanding) < .707106769f) next = Action::FJ;
        }
        // The jump's height is settled now, on this frame's ground, before Mario moves on.
        const V3 n = body.ground.depth >= 0 ? body.groundNormal : V3{0, 1, 0};
        V3 f = along(pose.front(), pose.up(), n);
        normalize(f);
        height = jumpPower(next, dot(v, f));
        relaunch = true;
        buffered = 0;
    }

    /// Air movement when the caller handles moving-floor contact separately.
    SMO_HD void switchAir(Pad pad, bool landing = false) {
        accelerate(pad);
        if (landing) {
            const float h = speed();
            if (h > cap) v.x *= cap / h, v.z *= cap / h;
            v.y = 0;
            action = Action::Run;
        }
        p = p + v;
    }

    /// PlayerStateGroundSpin::exeGroundSpin on the level switch, before SpinJump.
    SMO_HD void groundSpin(V2 stick) {
        spinVelocity(stick);
        p.x += v.x, p.z += v.z;
    }
    SMO_HD void spinVelocity(V2 stick) {
        V2 h = V2{v.x, v.z} * .95f;
        const float maximum = most(8.f, length(h));
        h = h + stick * .5f;
        const float speed = length(h);
        if (speed > maximum) h = h * (maximum / speed);
        v = {h.x, -7, h.z};
        pose.m = toMatrix(Pose::align({0, 1, 0}, unit(V3{h.x, 0, h.z})));
    }

    /// Moves outside the jumps, on frames the caller knows. The velocity they set is exact; the caller
    /// chooses the frame from the buttons.
    enum Scripted { LandToSpin = 101, GroundSpin, SpinJumpOff, SpinPound, WaitFirst, Wait, Rest, DiveLand, Stop, Turn180, RollStart, SquatRoll };
    SMO_HD SMO_NOINLINE void scripted(int move, const Pad& pad, Surroundings around, const Shapes& shapes, const Shapes& small, Collider& solver) {
        const Shapes* used = &shapes;
        solver.depth = 0;
        relaunch = landed = false;
        switch (move) {
        case LandToSpin: {  // the jump's last air update, before GroundSpin
            accelerate(pad);
            const float h = speed();
            if (h > cap) v.x *= cap / h, v.z *= cap / h;
            v.y = 0;
            break;
        }
        case GroundSpin: spinVelocity(pad.control); break;
        case SpinJumpOff:
            start(Action::SpinJump);
            accelerate(pad);
            break;
        case SpinPound:  // 35 down, then gravity
            start(Action::Still);
            v = {0, -36.5f, 0};
            break;
        case WaitFirst:  // Jump's last pose update, then Wait's
            pose.approach(pose.level(), .15f);
            [[fallthrough]];
        case Wait:
            pose.follow();
            pose.wait();
            [[fallthrough]];
        case Rest: v = {0, -3, 0}; break;
        case DiveLand: v.y = -3; break;
        case Stop: v = {}; break;
        case Turn180: {  // on the spot, along the stick
            const V2 d = unit(pad.control);
            pose.m = toMatrix(Pose::align({0, 1, 0}, {d.x, 0, d.z}));
            v = {pad.control.x * .5f, -7, pad.control.z * .5f};
            break;
        }
        case RollStart: {
            const V2 d = unit(pad.control);
            v = {d.x * 20, -3, d.z * 20};
            used = &small;
            break;
        }
        case SquatRoll:
            squat(pad);
            plane = body.grounded == 1 ? V3{0, 1, 0} : body.groundNormal;
            push(plane, 20.f);
            action = Action::Roll;
            rollAge = boost = swung = pushGap = sinceCharged = 0;
            hopping = true, shaken = pad.shake;
            used = &small;
            break;
        }
        solver.collide(body, around, *used, p, toQuat(pose.m), v);
        p = body.position;
    }

    /// PlayerStateSquat::exeBrake on its first frame, on ordinary ground.
    SMO_HD SMO_NOINLINE void squat(const Pad& pad) {
        const bool contact = body.ground.depth >= 0;
        const V3 n = contact ? body.groundNormal : V3{0, 1, 0};
        const V3 fall = parallelize(n, v);
        V3 flat = v - fall, ahead = verticalize(n, pose.front());
        tryNormalize(ahead);
        float forward = dot(ahead, flat);
        if (forward < 0) flat = flat - ahead * forward, forward = 0;
        const float h = length(flat);
        if (forward > 0 && h <= 14) {
            float to = h * 1.2f;
            if (to <= 3.5f) to = 0;
            if (h > 0) flat = flat * (to / h);
        }
        v = flat + fall;
        // PlayerActionVelocityControl: 5% off the front, 7% off the side or the stick's push, 3 into the ground.
        V3 f = along(pose.front(), unit(pose.up()), n);
        normalize(f);
        V3 side = cross(n, f);
        normalize(side);
        V3 vf = parallelize(f, v), vs = parallelize(side, v), rest = (v - vf) - vs;
        vf = verticalize(n, vf), vs = verticalize(n, vs), rest = verticalize(n, rest);
        vf = vf * .95f;
        // Apply the stick dead zone to the component across the slope-relative facing.
        const float lateral = dot(onSlope(pad.control, n, nullptr), side);
        const float across = std::copysign(most(0.f, std::fabs(lateral) - .1f) / .9f, lateral);
        if (std::fabs(across) < .001f) {
            vs = vs * .93f;
        } else {
            vs = vs + side * (across * .25f);
            const float limit = length(vf) * .5f, now = length(vs);
            if (limit < now) vs = vs * (limit / now);
        }
        rest = rest + n * -1.f * 3.f;
        v = vf + vs + rest;
        pose.approach(n, pose.front(), .15f);
        if (length(verticalize(n, v)) <= 3.5f) v.x = v.z = 0;  // on to exeWait
    }

    /// A throw out of a run, at the end of the running frame.
    SMO_HD void groundThrow() {
        action = Action::SpinGround;
        turn = Turn();
        age = buffered = 0;
        landed = false;
    }

private:
    /// The frame on which a jump lands: its last air update, then a jump or the first running frame.
    SMO_HD SMO_NOINLINE bool touchDown(const Pad& pad, Surroundings around, const Shapes& shapes, Collider& solver, const Shapes* small) {
        const Action was = action;
        if (body.wall.depth >= 0) wallHit(support(around, body.wall));
        if (body.ceiling.depth >= 0) v.y = 0, extending = false;
        if (was == Action::Dive && small) {  // a dive with ZL held goes on as a roll that has been boosted once
            shaken = pad.shake;
            accelerate(pad);
            // DirectRolling starts with at least 20 along the facing direction, even after braking.
            plane = body.grounded == 1 ? V3{0, 1, 0} : body.groundNormal;
            push(plane, 20.f);
            action = Action::Roll;
            rollAge = 15, boost = 1, swung = 0, pushGap = 40, sinceCharged = 0;
            hopping = landed = false;
            solver.collide(body, around, *small, p, toQuat(pose.m), v);
            p = body.position;
            return true;
        }
        if (was > Action::CRJ) return false;
        accelerate(pad);
        const float h = length(V2{v.x, v.z});
        const V2 heading = unit(V2{v.x, v.z});
        const bool straight = dot(heading, lastLanding) >= .707106769f;
        jumps = was == Action::FJ ? 1 : was == Action::SJ && power >= 19.5f * .99f && straight ? 2 : 0;
        jumpsAge = 0;
        lastLanding = heading;
        if (h > cap) v.x *= cap / h, v.z *= cap / h;
        landed = false;
        if (buffered) {
            hop();
        } else {
            // PlayerActionGroundMoveControl::appear
            const V3 n = body.groundNormal;
            v = along(v, body.grounded == 1 ? V3{0, 1, 0} : n, n) - n * 7;
            plane = snapped = n;
            hill = tilt = 0;
            offFloor = 0;
            turn = Turn();
            action = Action::Run;
            age = 0;
            carryOn = true;
        }
        solver.collide(body, around, shapes, p, toQuat(pose.m), v);
        p = body.position;
        return true;
    }

    /// updateNormalAndSnap: the velocity along the ground, or along the floor just below.
    SMO_HD V3 follow(Surroundings around, Collider& solver) {
        const V3 old = plane;
        if (body.ground.depth >= 0) {
            snapped = plane = body.groundNormal;
        } else {
            plane = {0, 1, 0};
            V3 floor;
            if (solver.below(around, p, 100, floor) && floor.y > .5f) {
                if (dot(snapped, floor) <= .087155744f) {
                    const float h = length(V2{v.x, v.z}), n = length(v);
                    if (n > h) v = v * (h / n);
                } else {
                    V3 axis = cross(old, floor);
                    const float square = dot(axis, axis);
                    Quat q;
                    if (square >= 1.0000001e-06f)
                        q = axisAngle(axis * (1.f / std::sqrt(square)), acosf_(least(1.f, most(-1.f, dot(old, floor)))) * .5f);
                    plane = rotate(q, old);
                    normalize(plane);
                    snapped = plane;
                }
            }
        }
        return along(v, old, plane);
    }

    /// PlayerInput::calcMoveInput: the stick on a plane, seen by a camera that looks along -Z.
    SMO_HD static V3 onSlope(V2 control, V3 n, const WallInput* wall) {
        const float pressed = least(1.f, length(control));
        if (pressed < .1f) return {};
        V3 side = verticalize({1, 0, 0}, n);
        if (!tryNormalize(side)) side = n;
        V3 ahead = along({0, 0, -1}, {0, 1, 0}, side);
        normalize(ahead);
        V3 right = cross(ahead, n);
        normalize(right);
        const V3 stick = right * control.x + ahead * -control.z;
        const V3 v = stick * (pressed / length(stick));
        return wall ? wall->apply(v, n) : v;
    }

    /// al::addVectorLimit
    SMO_HD static void addLimited(V3& u, V3 a, float limit) {
        const float n = length(a);
        if (!tryNormalize(a)) return;
        const float now = dot(a, u);
        if (now < limit) u = u + a * least(n, limit - now);
    }
    /// Speed up to at least target along the front direction on the plane n.
    SMO_HD void push(V3 n, float target) {
        V3 d = verticalize(n, pose.front());
        tryNormalize(d);
        const float gain = most(0.f, target - dot(v, d));
        tryNormalize(d);  // al::addVelocityToDirection normalizes the direction again
        v = v + d * gain;
    }

    /// PlayerStateRolling: one frame of PlayerActionSlopeSlideControl, then a boost or a throw (RC).
    SMO_HD SMO_NOINLINE bool roll(const Pad& pad, bool support, Surroundings around, const Shapes& shapes, const Shapes& small, Collider& solver, const WallInput* wall) {
        const bool contact = body.ground.depth >= 0;
        const V3 n = contact ? body.groundNormal : V3{0, 1, 0}, world{0, 1, 0};
        const bool swing = shaken && !pad.shake;  // a swing held for several frames counts once, when it ends
        shaken = pad.shake;
        const bool input = swing || pad.push;  // a button counts at once
        swung = input ? 5 : swung ? swung - 1 : 0;
        ++rollAge;
        if (pushGap < 41) ++pushGap;
        if (sinceCharged < 60) ++sinceCharged;
        bool held = support;
        if (hopping) {
            V3 launch = n;
            normalize(launch);
            v = along(v, plane, n) + launch * 12;
            hopping = false;
            held = false;
        }
        V3 up = world;
        if (held) {
            up = n;
            v = along(v, plane, n);
            const V3 stick = onSlope(pad.control, n, wall);
            V3 ahead, aside;
            if (n.y >= .98480775301f) {  // flatter than 10 degrees
                aside = parallelize(n, v);
                ahead = (v - aside) * .998f;
                aside = aside * .985f;
                V3 d = ahead;
                tryNormalize(d);
                V3 side = cross(n, d);
                tryNormalize(side);
                addLimited(ahead, side * dot(side, stick) * .4f, 35);
            } else {
                V3 down = V3{0, -1, 0} - n * -n.y;
                normalize(down);
                down = cross(cross(n, down), n);
                normalize(down);
                ahead = parallelize(down, v);
                aside = v - ahead;
                const float speed = dot(ahead, down);
                if (speed < 0) ahead = ahead * .998f;
                const float against = least(1.f, most(0.f, -dot(down, stick)));
                const float low = least(1.f, most(0.f, 1.f - against * .5f)), rate = least(1.f, most(low, speed + 1.f));
                const float steep = least(90.f, most(0.f, 90.f - atan2Game(length(cross(down, {0, -1, 0})), dot(down, {0, -1, 0})) * 57.295776f));
                addLimited(ahead, down * (rate * least(1.f, steep / 30.f)) * .6f, 35);
                aside = aside * .985f;
                V3 d = stick;
                if (tryNormalize(d)) {
                    const V3 side = cross(n, down);
                    addLimited(aside, side * dot(side, d) * length(stick) * .4f, 10);
                }
            }
            v = ahead + aside;
            const float len = length(v);
            if (len > 35) v = v * (35 / len);
            v = v - n * 7;
        } else {
            const float rise = dot(plane, v);
            v = along(v, plane, world);
            v = {rise * 0.f + v.x, rise * 1.f + v.y, rise * 0.f + v.z};
            addLimited(v, {0, -1.5f, 0}, 35);
        }
        plane = up;
        V3 h = verticalize(up, v);
        if (tryNormalize(h)) {
            V3 f = verticalize(up, pose.front());
            tryNormalize(f);
            f = turnOnPlane(f, h, up, cosf_(5 * kRad));
            pose.approach(up, f, .15f);
        }
        const Shapes* used = &small;
        // For the seven frames of RollingStart, after every boost too, there is no jump and so no throw out of it.
        if (buffered && swung && support && rollAge > 7) {
            action = Action::SpinGround;
            buffered = swung = 0;
            v = along(v, body.grounded == 1 ? world : n, n) - n * 7;
            plane = snapped = n;
            turn = Turn();
            age = 0;
            used = &shapes;
        } else if (input && contact && rollAge >= 15) {
            // restartRolling. A button gives at most the second step, and none at all too soon after the last input.
            const bool charged = swing || sinceCharged >= 60 || pushGap >= 40;
            const int most_ = swing ? 3 : 2;
            if (charged) boost += (boost < most_) - (boost > most_), sinceCharged = 0;
            const float speed = length(verticalize(n, v)), m = charged ? float(boost) : 0.f;
            push(body.grounded == 1 ? world : n, most(20.f, least(speed + m * 6, most(20 + m * 3, speed))));
            hopping = true;
            rollAge = 0;
        }
        if (input && contact) pushGap = -1;
        solver.collide(body, around, *used, p, toQuat(pose.m), v);
        p = body.position;
        return true;
    }

    /// al::turnVecToVecCosOnPlane
    SMO_HD static V3 turnOnPlane(V3 a, V3 b, V3 n, float cosine) {
        b = verticalize(n, b);
        tryNormalize(b);
        const V3 from = a;
        a = verticalize(n, a);
        if (!tryNormalize(a)) a = b * -1.f;
        if (nearZero(b)) return from;
        const float d = dot(a, b);
        if (cosine < d) {
            normalize(b);
            return b;
        }
        V3 side = b - a * d, r;
        const float square = dot(side, side);
        if (square >= 1.0000001e-06f) {
            side = side * (1.f / std::sqrt(square));
            const float sine = std::sqrt(1.f - cosine * cosine);
            r = side * sine + a * cosine;
        } else {
            side = cross(a, n);
            normalize(side);
            r = side * .02f + a;
        }
        normalize(r);
        return r;
    }

    /// PlayerStateSpinCap on the ground: the throw out of a roll. A jump may follow from the 8th frame.
    SMO_HD SMO_NOINLINE bool spin(const Pad& pad, Surroundings around, const Shapes& shapes, Collider& solver, const WallInput* wall) {
        const bool contact = body.ground.depth >= 0;
        const V3 n = contact ? body.groundNormal : pose.up();
        if (++age > 15) {
            // From step 15 on PlayerActionGroundMoveControl moves him as in a run: his speed snaps to where he faces.
            if (!span) return false;
            const int step = age;
            age = step == 16 ? 0 : step;
            if (!run(pad, around, shapes, solver, V3{}, wall)) return false;
            age = step;
            if (action == Action::SpinGround && step >= span) action = Action::Run, age = 0;
            return true;
        }
        V3 stick = onSlope(pad.control, n, wall);
        bool turnedOver = false;
        if (age == 1) {
            V3 d = stick;
            if (!tryNormalize(d)) d = along(pose.front(), pose.up(), n), normalize(d);
            // 1.3.0: rs::resetCollisionExpandCheck when the ground is this far from his up direction. The
            // collider forgets the old pose and grows its shapes again from Mini's size. The limit is
            // inferred: 12.9 degrees did not do it and 15.7 did (1.0.0 has CollisionResetLimit 20).
            turnedOver = dot(pose.up(), n) <= cosf_(15 * kRad);
            pose.approach(n, d, 1.f);
        }
        tryNormalize(stick);
        // Unlike a run, a spin does not look for a floor below.
        const V3 old = plane;
        plane = contact ? body.groundNormal : V3{0, 1, 0};
        v = along(v, old, plane);
        // rs::moveInertiaTurn on PlayerActionVelocityControl's three parts
        const V3 level = contact ? body.groundNormal : V3{0, 1, 0};
        V3 up = pose.up();
        normalize(up);
        V3 f = along(pose.front(), up, level);
        normalize(f);
        V3 side = cross(level, f);
        normalize(side);
        V3 front = parallelize(f, v), across = parallelize(side, v), rest = v - front - across;
        V3 base{0, 1, 0};
        if (body.onGround(v)) {
            base = body.groundNormal;
            front = verticalize(base, front) * .95f;
            across = verticalize(base, across);
            rest = verticalize(base, rest) + base * -1.f * 7.f;
            v = front + across + rest;
        } else {
            rest.y = -1.5f + rest.y;
            v = front + across + rest;
            v.y = most(-35.f, v.y);
        }
        const V3 vertical = parallelize(base, v);
        V3 flat = v - vertical;
        const float speed = length(flat);
        V3 heading = flat, wish = verticalize(base, stick);
        V3 ahead = pose.front();
        if (tryNormalize(heading) && tryNormalize(wish) && dot(wish, heading) > -.087156f) {
            V3 axis = cross(heading, wish);
            const float angle = acosf_(least(1.f, most(-1.f, dot(heading, wish))));
            if (tryNormalize(axis) && angle >= .001f) {
                const Quat q = axisAngle(axis, angle * least(1.f, 5.f * kRad / angle));
                heading = rotate(q, heading);
                ahead = rotate(q, ahead);
            }
        }
        v = heading * speed + vertical;
        pose.approach(n, ahead, .15f);
        if (buffered && age >= wait && contact) jumps = 0, hop();
        if (turnedOver) {
            body.size = 82.9120483f;
            body.position = p;
            body.pose = toQuat(pose.m);
            body.grounded = 2;
            body.ground = body.wall = body.ceiling = Body::Side();
        }
        solver.collide(body, around, shapes, p, toQuat(pose.m), v);

        p = body.position;
        landed = false;
        return true;
    }

    /// PlayerStateRunHakoniwa::exeRun while the stick keeps Mario going. False: it would brake or turn back.
    SMO_HD SMO_NOINLINE bool run(const Pad& pad, Surroundings around, const Shapes& shapes, Collider& solver, V3 inertia, const WallInput* wall) {
        if (age++ == 0) {
            if (action != Action::SpinGround) follow(around, solver);
            turn = Turn(), tilt = 0;
        }
        V3 w = follow(around, solver);
        const V3 n = plane;
        float speed = std::sqrt(w.x * w.x + w.y * w.y + w.z * w.z);
        if (speed < .1f) w = {};
        V3 heading = w;
        tryNormalize(heading);
        const float mix = 1.f - least(1.f, most(0.f, (speed - 14.f) / 2.f));
        const float limit = 6.5f * (1.f - mix) + mix * 8.5f;
        const float pressed = least(1.f, length(pad.control));
        const V3 stick = onSlope(pad.control, n, wall);
        if (!turn.updateGround(stick, length(stick), pose, n, limit)) return false;
        const V3 f = turn.direction;
        V3 wish = stick;
        tryNormalize(wish);
        const float forward = dot(f, heading);
        const bool blocked = body.wall.depth >= 0 && dot(body.wall.normal, heading) < -.17364818f;
        slope(n, f);
        float target = 0;
        if (forward >= 0) {
            target = pressed * ((hill > 0 ? hill * 15.f : 0.f) + 14.f) + (1.f - pressed) * 3.f;
            if (blocked) target = least(target, 14.f);
            if (speed < target) {  // calcAccelRate
                const float first = 14.f / 40.f * .5f, gain = (14.f - first * 40.f) * 2 / 1600.f;
                const float rate = speed < 14 ? first + gain * ((std::sqrt(first * first + 2 * gain * speed) - first) / gain + 1.f) : 14.f / 40.f;
                speed = least(target, speed + rate);
            }
        }
        const bool against = dot(wish, f) <= -.087156f;
        if (against) return false;
        if (target < speed) speed = most(target, speed - 14.f / (blocked || forward < 0 ? 1.f : 120.f));
        V3 u = f * speed;
        if (heading.x || heading.y || heading.z) {
            const float power = turn.power(limit), change = least(1.f, most(0.f, power - tilt));
            tilt = tilt * (1.f - .15f) + .15f * power;
            V3 side = verticalize(f, heading);
            // A throw on the ground does not carry the old direction along as a run does.
            if (action != Action::SpinGround && tryNormalize(side)) {
                const float keep = .3f * (1.f - change) + change * .9f, slip = dot(heading, side);
                const V3 mixed = f * most(3.f, speed * dot(f, heading)) + side * slip * speed * keep;
                const float len = length(mixed);
                u = len > 0 ? mixed * (speed / len) : mixed;
            }
        } else {
            tilt = 0;
        }
        if (body.wallFace) {
            const float rise = verticalize(body.wall.normal, u).y + (n * -7.f).y * .9f;
            if (rise >= -.001f) u.y -= rise;
        }
        v = u - n * 7;
        // A throw on the ground leans him into the turn; a run leaves that to the joints.
        V3 lean = n;
        if (action == Action::SpinGround && turn.sign)
            lean = rotate(axisAngle(f, turn.power(limit) * 20.f * kRad * float(-turn.sign)), n);
        pose.approach(lean, f, .15f);
        offFloor = body.ground.depth >= 0 && body.groundNormal.y >= .5f ? 0 : offFloor + 1;
        if (buffered) {
            hop();
            const V3 h{inertia.x, 0, inertia.z};
            V3 d = h, ahead{pose.front().x, 0, pose.front().z};
            if (tryNormalize(d)) v = v + h * (tryNormalize(ahead) ? most(0.f, dot(ahead, d)) * .7f : .7f);
            inertia = {};
            groundMove = {};
        } else if (offFloor >= 5) {
            return false;
        } else {
            if (++jumpsAge >= 10) jumps = 0;
            carryOn = true;
        }
        solver.depth = 100;  // the next frame may look for a floor below
        solver.collide(body, around, shapes, p, toQuat(pose.m), v + inertia);
        p = body.position;
        landed = false;
        return true;
    }

    /// updateHillAffect
    SMO_HD void slope(V3 n, V3 f) {
        const float angle = acosf_(least(1.f, most(-1.f, n.y)));
        V3 down = verticalize(n, {0, -1, 0});
        float goal = 0, fall = 0;
        bool descending = false;
        if (tryNormalize(down)) {
            const float r = least(1.f, most(0.f, angle * 57.295776f / 60.f));
            fall = dot(down, f);
            goal = fall > 0 ? fall * (((r * -.5f) * r + 1.5f) * r) : -((r * -.5f + 1.5f) * r * r);
            fall = most(0.f, angle * 57.295776f * fall);
            descending = goal > 0;
            if (descending && hill < 0) hill = 0;
        }
        int frames = 60;
        if (goal < hill) {
            const float share = least(1.f, most(0.f, goal + 1.f)) * 99.f;
            frames = int(share) + (float(int(share)) != share) + 1;
            if (descending) {
                float t = least(1.f, fall / 20.f);
                for (int i = 0; i < 2; ++i) t = ((t * -.5f) * t + 1.5f) * t;
                goal = goal * (1.f - t) + t * hill;
            }
        }
        const float step = 1.f / float(frames);
        hill = hill < goal ? least(goal, hill + step) : most(goal, hill - step);
    }

    /// Motion this frame of the part Mario touched on the last one.
    SMO_HD V3 support(const Surroundings& around, const Body::Side& s, bool flat = false) const {
        if (s.depth < 0 || s.part < 0) return {};
        const Part& part = around.part(s.part);
        if (!part.moving) return {};
        const V3 d = part.carry(p);
        return flat ? V3{d.x, 0, d.z} : d;
    }

    SMO_HD float jumpPower(Action a, V3 v0, V3 n) const {
        const V3 f = pose.front(), h = f - n * dot(n, f);
        return jumpPower(a, dot(v0, h * (1.f / length(h))));
    }
    SMO_HD static float jumpPower(Action a, float along) {
        const float rate = most(0.f, least(1.f, (std::fabs(along) - 3.f) / 11.f));
        const float low = a == Action::FJ ? 17.f : 19.5f;
        const float high = a == Action::FJ ? 19.5f : a == Action::SJ ? 21.f : 25.f;
        return low + (high - low) * rate;
    }

    /// rs::calcJumpInertia. A ground motion below 0.001 has no direction.
    SMO_HD static V2 inertia(V2 u, V2 g) {
        float rate = .7f;
        if (length(u) >= 3) rate = most(0.f, dot(unit(g), unit(u))) * rate;
        return g * rate;
    }

    /// rs::scaleVelocityInertiaWallHit(0.25, 1, 14): only within 60 degrees of head-on.
    SMO_HD void wallHit(V3 move) {
        const V2 h{v.x, v.z}, n = unit(V2{body.wall.normal.x, body.wall.normal.z}), d = unit(h);
        const float facing = dot(d, n);
        if (!(facing < -.5f)) return;
        const float s = length(h), slow = s * .25f;
        float target = least(s, 1.f);
        if (target <= slow) target = least(14.f, slow);
        V2 w = h * (target / s);
        const float push = dot(V2{move.x, move.z}, d);
        if (-push < facing) w = w * (push / length(w));
        v.x = w.x, v.z = w.z;
    }

    SMO_HD static V2 limit(V2 u, V2 along, float bound) {
        V2 a = along * dot(u, along);
        const V2 rest = u - a;
        if (dot(a, a) > bound * bound) a = a * (bound / length(a));
        return a + rest;
    }

    /// rs::moveDivingJump: 2.5 to 20 along the pose, side acceleration only.
    SMO_HD void dive(V2 control) {
        const V3 front = pose.front(), move{control.x, 0, control.z}, now{v.x, 0, v.z};
        V3 side = cross(pose.up(), front);
        if (length(side) >= .001f) side = unit(side);
        const float amount = dot(front, move), speed = dot(front, now);
        const V3 rest = now - front * speed;
        V3 u = front * least(20.f, most(2.5f, speed + amount * (amount >= 0 ? 0.f : .5f))) + rest;
        if (length(control) >= .001f) u = u + side * (dot(side, unit(move)) * .125f);
        v = {u.x, u.y + most(-35.f, v.y - 2.f), u.z};
        const V3 flat{u.x, 0, u.z};
        if (length(flat) >= .001f) pose.approach(unit(flat), .4f);
        ++age;
    }

    SMO_HD SMO_NOINLINE void accelerate(const Pad& pad) {
        if (action == Action::Damage) {
            if (age++) v.y -= .95f;
            return;
        }
        if (action == Action::Still) return void(++age);
        if (action == Action::Dive) return dive(pad.control);
        const bool extend = extending && age < profile(action).extend;
        if (!extend) v.y = most(-35.f, v.y - profile(action).gravity);
        axis = unit(axis);
        V2 h{v.x, v.z};
        if (lock > 0) {
            --lock, ++age;
            h = limit(limit(h, axis, cap), side, cap);
            v.x = h.x, v.z = h.z;
            turn.update({}, pose.level());
            pose.approach(turn.direction, .15f);
            extending = false;
            return;
        }
        const float forward = dot(axis, h), amount = dot(axis, pad.control);
        const float gain = amount * forward >= 0 || std::fabs(forward) < .001f ? .5f : 1.f;
        h = h + axis * (amount * gain);
        h = h + (pad.control - axis * amount) * .3f;
        h = limit(limit(h, axis, cap), side, cap);
        v.x = h.x, v.z = h.z;
        const float rate = action == Action::CT ? .1f : .15f;
        const bool sky = pose.up().y < .087155744f;
        if (sky) turn.updateSky(pad.control, pose);
        else turn.update(pad.control, pose.level());
        if (sky) pose.sky(turn.direction, rate);
        else pose.approach(turn.direction, rate);
        ++age;
        extending = extend && pad.jump;
    }

    /// Which jump a buffered input gives when a countable SJ lands.
    SMO_HD Action follow() const {
        const V2 h{v.x, v.z}, d = unit(h);
        constexpr float diagonal = .707106769f;
        if (power < 19.5f * .99f || dot(d, unit(lastLanding)) < diagonal) return Action::FJ;
        const V3 f = pose.level();
        const V2 forward = unit(V2{f.x, f.z}), along = forward * dot(forward, h);
        if (length(along) < 14 * .99f || dot(unit(along), d) < diagonal) return Action::FJ;
        return Action::TJ;
    }
};
}  // namespace smo
