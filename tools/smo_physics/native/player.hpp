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

/// CapBounce: off Cappy out of a dive. Vault: off Cappy out of a roll. Still: start of a ground pound.
enum class Action : uint8_t { FJ, SJ, TJ, CRJ, SpinJump, CT, Fall, CapBounce, Vault, GroundPoundJump, Dive, Still };
struct Profile { float gravity; int extend; };
SMO_HD inline Profile profile(Action a) {
    constexpr Profile table[] = {{1.5f, 10}, {1.5f, 10}, {1.f, 10}, {1.3f, 10}, {.4f, 0}, {.3f, 0}, {1.5f, 0},
                                 {1.f, 0}, {1.f, 0}, {1.5f, 0}, {2.f, 0}, {0.f, 0}};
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
    const V3 axis = cross(up, normal), order{axis.z, axis.x, axis.y};
    const float square = dot(order, order);
    const bool turn = square >= .001f * .001f;
    const V3 n = turn ? up : normal, flat = v - n * dot(n, v);
    if (!turn) return flat;
    const float len = std::sqrt(square);
    return rotate(axisAngle(axis * (1.f / len), atan2f_(len, dot(up, normal))), flat);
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

private:
    SMO_HD static float between(V3 a, V3 b) { return acosf_(least(1.f, most(-1.f, dot(a, b)))); }
    SMO_HD static int signOf(float v) { return std::fabs(v) < .001f ? 0 : v > 0 ? 1 : -1; }
};

struct Pad { V2 control; bool jump = false; };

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
    int buffered = 0;
    float power = 0;
    V2 lastLanding;
    V3 skew;  // CT root offset: applied once, then undone over ten frames
    Action next = Action::FJ;

    /// Start an accepted action at the transition frame. power < 0 selects the jump's own.
    /// normal: of the ground, or for a jump without contact, Mario's own up direction.
    SMO_HD void start(Action a, V3 normal = {0, 1, 0}, V3 ground = {}, float strength = -1) {
        action = a;
        age = 0;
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
        if (a == Action::CapBounce && speed() >= .001f) {
            const V2 h = unit(V2{v.x, v.z}) * 16;
            v.x = h.x, v.z = h.z;
        }
        const V3 v0 = v;
        if (strength < 0) {
            constexpr float fixed[] = {0, 0, 0, 22, 20, 6, 0, 22, 32, 40};
            strength = a <= Action::TJ ? jumpPower(a, v0, normal) : a == Action::Fall ? v0.y : fixed[int(a)];
        }
        const float into = dot(V2{normal.x, normal.z}, V2{v0.x, v0.z}) + normal.y * v0.y;
        const V2 h = V2{v0.x, v0.z} - V2{normal.x, normal.z} * into;
        axis = unit(h);
        if (axis.x == 0 && axis.z == 0) axis = ahead;
        constexpr float base[] = {14, 14, 14, 14, 8, 7, 11, 14, 14, 14}, top[] = {30, 30, 30, 30, 8, 7, 30, 30, 30, 30};
        constexpr float first[] = {24, 24, 24, 24, 8, 7, 30, 24, 24, 24};
        const float speed = least(first[int(a)], length(h));
        V2 boost;
        if ((ground.x || ground.z) && a != Action::CT && a != Action::Fall) boost = inertia(axis * speed, {ground.x, ground.z});
        cap = most(speed, least(top[int(a)], base[int(a)] + length(boost)));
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
    }

    /// Change to an action the caller knows is accepted now, such as a dive or a bounce off Cappy.
    SMO_HD void begin(Action a, V2 control) {
        chain = false;
        if (a == Action::CT) {
            const V3 f = pose.level();
            capThrow(control.x || control.z ? V3{control.x, 0, control.z} : f);
        } else {
            start(a, a <= Action::CRJ || (a >= Action::CapBounce && a <= Action::GroundPoundJump) ? pose.up() : V3{0, 1, 0});
        }
    }

    /// Advance one frame. Returns false once the segment has ended by landing.
    /// change: 0, or the action that replaces the current one, plus 1.
    SMO_HD bool step(const Pad& pad, Surroundings around, const Shapes& shapes, Collider& solver, int change = 0) {
        const Part* parts = around.parts;
        buffered = pad.jump && !jumpHeld ? 5 : buffered ? buffered - 1 : 0;
        jumpHeld = pad.jump;
        if (relaunch) {
            start(next, body.ground.depth >= 0 ? body.groundNormal : pose.up(), support(parts, body.ground, true));
            relaunch = false;
        }
        const bool takeoff = landed;
        if (takeoff && (!buffered || !chain || change)) return false;
        if (change) begin(Action(change - 1), pad.control);
        else if (action == Action::CT && age == 24) start(Action::Fall);
        if (body.wall.depth >= 0) wallHit(support(parts, body.wall));
        if (body.ceiling.depth >= 0) v.y = 0, extending = false;
        if (action == Action::CT && age < 10) {
            if (age == 0) p = p + skew;
            p = p - skew * .1f;
        }
        accelerate(pad);
        const float h = length(V2{v.x, v.z});
        if (takeoff) {
            if (h > cap) v.x *= cap / h, v.z *= cap / h;
            // The next jump's appear(): follow the ground, minus 3, and slow down at walls again.
            v = along(v, {0, 1, 0}, body.groundNormal) - body.groundNormal * 3;
            if (body.wall.depth >= 0) wallHit(support(parts, body.wall));
        }
        solver.collide(body, around, shapes, p, toQuat(pose.m), v);
        p = body.position;
        landed = !takeoff && body.onGround(v);
        if (takeoff) {
            next = follow();
            relaunch = true;
            chain = false;
        }
        return true;
    }

    SMO_HD float speed() const { return length(V2{v.x, v.z}); }

private:
    /// Motion this frame of the part Mario touched on the last one.
    SMO_HD V3 support(const Part* parts, const Body::Side& s, bool flat = false) const {
        if (s.depth < 0 || s.part < 0 || !parts[s.part].moving) return {};
        const V3 d = parts[s.part].carry(p);
        return flat ? V3{d.x, 0, d.z} : d;
    }

    SMO_HD float jumpPower(Action a, V3 v0, V3 n) const {
        const V3 f = pose.front(), h = f - n * dot(n, f);
        const float along = dot(v0, h * (1.f / length(h)));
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

    SMO_HD void accelerate(const Pad& pad) {
        if (action == Action::Still) return void(++age);
        if (action == Action::Dive) return dive(pad.control);
        const bool extend = extending && age < profile(action).extend;
        if (!extend) v.y = most(-35.f, v.y - profile(action).gravity);
        axis = unit(axis);
        V2 h{v.x, v.z};
        const float forward = dot(axis, h), amount = dot(axis, pad.control);
        const float rate = amount * forward >= 0 || std::fabs(forward) < .001f ? .5f : 1.f;
        h = h + axis * (amount * rate);
        h = h + (pad.control - axis * amount) * .3f;
        h = limit(limit(h, axis, cap), side, cap);
        v.x = h.x, v.z = h.z;
        turn.update(pad.control, pose.level());
        pose.approach(turn.direction, action == Action::CT ? .1f : .15f);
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
