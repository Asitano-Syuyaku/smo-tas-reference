#pragma once
// Throws under normal gravity. MASTER 8.1, 8.2.1, 8.4, 8.11, 10.2.1, 10.3.2.
#include "player.hpp"

namespace smo {
struct CapTerrain {
    Surroundings around;
    const uint32_t* counts;  // prisms per mesh, or one preselected list
    const uint32_t* list = nullptr;
    int count = 0, part = -1;
    float edgeRadius = 60;

    SMO_HD SMO_NOINLINE bool test(V3 from, V3 along, bool corner, V3& normal, float* rate = nullptr) const {
        float best = 2;
        uint64_t bestKey = ~uint64_t(0);
        for (int i = 0; i < around.count; ++i) {
            const Part& p = around.part(i);
            if (!p.active || (part >= 0 && i != part)) continue;
            const int meshIdx = around.meshOf(i, p);
            const Mesh& mesh = around.meshes[meshIdx];
            const Prism* tris = mesh.prisms;
            const V3 a = p.inverse.apply(from), d = p.inverse.rotate(along);
            const int n = part >= 0 ? count : int(counts[meshIdx]);
            const CapBvh& bvh = mesh.capBvh;
            if (part < 0 && !list && bvh.count == uint32_t(n)) {
                const PrismHot* hot = mesh.hot;
                if (corner) {
                    const float r = edgeRadius * p.shrink;
                    if (r <= bvh.sphMaxR) {
                        if (bvh.sphNodeCount) {
                            uint32_t stack[40];
                            int top = 0;
                            stack[top++] = 0;
                            while (top > 0) {
                                const BvhNode& nd = bvh.sphNodes[stack[--top]];
                                if (a.x < nd.lo.x || a.x > nd.hi.x || a.y < nd.lo.y || a.y > nd.hi.y || a.z < nd.lo.z || a.z > nd.hi.z)
                                    continue;
                                if (nd.left & 0x80000000u) {
                                    const uint32_t start = nd.left & 0x7fffffffu, end = start + nd.right;
                                    for (uint32_t k = start; k < end; ++k)
                                        if (hitSphereEdgeOrCorner(hot[bvh.sphTris[k]], a, r)) return true;
                                } else {
                                    stack[top++] = nd.right;
                                    stack[top++] = nd.left;
                                }
                            }
                        }
                        for (uint32_t k = 0; k < bvh.sphFallbackCount; ++k)
                            if (hitSphereEdgeOrCorner(hot[bvh.sphTris[bvh.sphFallbackStart + k]], a, r)) return true;
                        continue;
                    }
                } else {
                    const V3 b = a + d;
                    const V3 qlo{least(a.x, b.x), least(a.y, b.y), least(a.z, b.z)};
                    const V3 qhi{most(a.x, b.x), most(a.y, b.y), most(a.z, b.z)};
                    const uint64_t partHi = uint64_t(i) << 32;
                    float depth;
                    if (bvh.rayNodeCount) {
                        uint32_t stack[40];
                        int top = 0;
                        stack[top++] = 0;
                        while (top > 0) {
                            const BvhNode& nd = bvh.rayNodes[stack[--top]];
                            if (qhi.x < nd.lo.x || qlo.x > nd.hi.x || qhi.y < nd.lo.y || qlo.y > nd.hi.y || qhi.z < nd.lo.z || qlo.z > nd.hi.z)
                                continue;
                            if (nd.left & 0x80000000u) {
                                const uint32_t start = nd.left & 0x7fffffffu, end = start + nd.right;
                                for (uint32_t k = start; k < end; ++k) {
                                    const uint32_t idx = bvh.rayTris[k];
                                    const PrismHot& t = hot[idx];
                                    if (hitArrow(t, a, d, depth)) {
                                        const uint64_t key = partHi | idx;
                                        if (depth < best || (depth == best && key < bestKey))
                                            best = depth, bestKey = key, normal = p.world.rotate(t.n());
                                    }
                                }
                            } else {
                                stack[top++] = nd.right;
                                stack[top++] = nd.left;
                            }
                        }
                    }
                    for (uint32_t k = 0; k < bvh.rayFallbackCount; ++k) {
                        const uint32_t idx = bvh.rayTris[bvh.rayFallbackStart + k];
                        const PrismHot& t = hot[idx];
                        if (hitArrow(t, a, d, depth)) {
                            const uint64_t key = partHi | idx;
                            if (depth < best || (depth == best && key < bestKey))
                                best = depth, bestKey = key, normal = p.world.rotate(t.n());
                        }
                    }
                    continue;
                }
            }
            const uint64_t partHi = uint64_t(i) << 32;
            for (int j = 0; j < n; ++j) {
                const Prism& t = tris[list ? list[j] : j];
                float depth;
                if (corner) {
                    if (hitSphere(t, a, edgeRadius*p.shrink, p.shrink, depth) > Face) return true;
                } else if (hitArrow(t, a, d, depth)) {
                    const uint64_t key = partHi | uint32_t(j);
                    if (depth < best || (depth == best && key < bestKey))
                        best = depth, bestKey = key, normal = p.world.rotate(t.n);
                }
            }
        }
        if (rate) *rate = best;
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
    enum State { Flying, ThrowStay, Slide, Blocked, Trample, Return, Catch, Rebound, Spiral, Append };
    enum Issue { Known, Seam, Tilt, Swing, TwoPlayers, ReturnPath, Collision, UnknownChain };
    State state = Catch;
    Issue issue = Known;
    Body body;
    V3 dir, up{0,1,0}, velocity;
    int vertical = 0, stuck = 0;  // ThrowRolling: -1 down, +1 up
    float speed = 0, facing = 0;
    int age = 0, chain = 0;
    float side = 0, range = 500, dist = 0, roll = 0, angular = 0;
    V3 ring, tail[5];  // Spinthrow: the direction the angles count from, and the sensors that trail inwards
    int hand = 0, high = 0;  // Spinthrow: -1 for a swing to the right; frames in a row far above the ground

    SMO_HD float initialSpeed() const { return vertical ? 30.f : chain == 3 ? 64.f : 32.f; }
    SMO_HD int brakeTime() const { return vertical < 0 ? 30 : vertical > 0 ? 5 : 10; }
    SMO_HD int brakeAge() const {
        const float s = initialSpeed();
        const float t = float(brakeTime()), reach = vertical < 0 ? 1000 : vertical > 0 ? 400 : 500;
        return 2 + int((reach - (s*t - s/t*.5f*t*t))/s);  // ThrowStart, then steps 0..N
    }
    SMO_HD void swing(V2 direction) {
        if (!length(direction)) return;
        side = direction.x > 0 ? -1.f : 1.f;
        const float a = atan2Game(direction.z, std::fabs(direction.x)) * (1.f/kRad);
        const float t = least(1,most(0,(std::fabs(a)*1.2f - 6)/64));
        if (t > 0) roll = (a*side > 0 ? -1.f : 1.f)*(6 + 64*((t*-.5f*t+1.5f)*t));
    }
    SMO_HD V3 curve(float s) {
        V3 displacement;
        if (!range) return {};
        if (dist > 0 && side) {
            const float end = least(1,(dist+s)/range)*180*.017453292f;
            const float start = least(1,dist/range)*180*.017453292f;
            const float offset = 40*sinf_(end) - 40*sinf_(start);
            V3 axis = cross(dir,up);
            if (std::fabs(roll) >= .001f) axis = rotate(axisAngle(dir,-roll*kRad),axis);
            displacement = unit(axis)*offset*side;
        }
        dist += s;
        return displacement;
    }

    SMO_HD static int delay(int order, bool air, bool motion) {
        if (order < 1 || order > 3) return -1;
        return order == 3 ? 2 : order == 2 || motion ? 7 : (air ? 8 : 12);
    }
    SMO_HD static V3 remaining(V3 skew, int step) { return skew * (most(0,9-step)*.1f); }
    SMO_HD void trample() { state = Trample; age = 0; velocity = {}; }
    SMO_HD void rebound() { state = Rebound; age = 0; velocity = {}; }
    SMO_HD void recall() {
        state = Return;
        age = stuck = 0;
        speed = 0;
        dir = dir * -1.f;  // the cap faces backwards during flight
    }
    SMO_HD SMO_NOINLINE void home(const CapTerrain& scene, const Shapes& shape, Collider& solver, V3 head) {
        const V3 delta = head - body.position;
        if (nearZero(delta)) return;
        const V3 target = unit(delta);
        if (length(V2{delta.x,delta.z}) < 200) {
            speed = least(speed,length(delta)*.8f);
            const V3 normal = Pose::quatUp(body.pose);
            if (length(cross(normal,target)) > .01f) {
                body.pose = slerp(body.pose,Player::facing(target,normal),.25f);
                dir = rotate(body.pose,{0,0,1});
            }
        }
        V3 axis = cross(dir,target);
        if (!tryNormalize(axis)) axis = up;
        V3 from = verticalize(axis,dir), to = verticalize(axis,target);
        if (!tryNormalize(to)) { issue = ReturnPath; return; }
        if (!tryNormalize(from)) from = to * -1.f;
        const float c = cosf_(40*kRad), s = std::sqrt(1-c*c);
        if (dot(from,to) > c) dir = unit(to);
        else {
            V3 tangent = verticalize(from,to);
            if (!tryNormalize(tangent)) tangent = cross(axis,from);
            dir = unit(from*c + tangent*s);
        }
        speed = least(80,speed+18);
        const float t = least(1,age*.1f);
        velocity = dir*speed + verticalize(dir,velocity)*(1-(1.5f-.5f*t)*t*t);
        const V3 n = body.wall.depth >= 0 ? body.wall.normal : body.ceiling.depth >= 0 ? body.ceiling.normal :
                     body.ground.depth >= 0 ? body.ground.normal : V3{};
        stuck = dot(n,target) < -.087155744f ? stuck+1 : 0;
        if (age > 180 || stuck > 45) { catchAt(head,false,false); return; }
        const V3 top = vertical ? cross(dir,rotate(body.pose,{1,0,0})) : V3{0,1,0};
        const Quat q = nearZero(cross(top,dir)) ? body.pose : Pose::upright(unit(top),dir);
        solver.collide(body,scene.around,shape,body.position,q,velocity);
        ++age;
    }
    // A Catch message, not the separate Foot/Trample interaction (MASTER 8.11).
    SMO_HD bool catchAt(V3 p, bool held, bool stayAttack) {
        if (state == ThrowStay && held && stayAttack) return false;
        if (state == Flying || state == Slide) {
            if (age < brakeAge() && age <= 20) return false;
        } else if (state != ThrowStay && state != Return && state != Rebound) return false;
        state = Catch;
        body.position = p;
        velocity = {};
        age = 0;
        speed = 0;
        return true;
    }

    SMO_HD void move(const CapTerrain& scene, const Shapes& shape, Collider& solver, V3 offset = {}) {
        const Quat pose = Pose::upright(up,dir * -1.f);
        solver.collide(body, scene.around, shape, body.position + offset, pose, velocity);
        if (solver.status != Status::Fine) { issue = Collision; return; }
        if (vertical) return;
        if (body.ceiling.depth >= 0) { issue = Tilt; return; }
        if (body.wall.depth < 0) return;
        if (!body.wallFace) return;  // an edge or a corner only pushes
        const V2 n = unit(V2{body.wall.normal.x,body.wall.normal.z});
        facing = std::fabs(n.x*dir.x + n.z*dir.z);
        if (facing >= .86602545f) state = ThrowStay, age = 0, speed = 0, velocity = {};
        else {
            dir = unit(verticalize({n.x,0,n.z},velocity));
            range = dist = 0;
            speed = length(velocity);
            velocity = dir*speed;
            state = Slide;
        }
    }
    SMO_HD SMO_NOINLINE void launch(const CapTerrain& scene, const Shapes& shape, Collider& solver,
                       V3 p, V3 rest, V3 ahead, int order, bool curved = false, bool two = false, int rolling = 0, V3 top = {0,1,0}) {
        *this = Cappy{};
        if (two || curved || order < 1 || order > 3) {
            issue = two ? TwoPlayers : curved ? Swing : UnknownChain;
            return;
        }
        const V3 from = p - rest + top*70;
        V3 normal;
        if (scene.test(from-ahead*5.f, ahead*210.f, false, normal)) {
            if (std::fabs(normal.y) >= .34202015f) issue = Tilt;
            state = Blocked;
            return;
        }
        chain = order;
        dir = ahead;
        body.position = from + ahead*150.f;
        vertical = rolling;
        up = top;
        if (vertical) {
            up = unit(cross(ahead,top))*float(-vertical);
            dir = vertical > 0 ? V3{0,1,0} : top * -1.f;
        }
        body.pose = Pose::upright(up, dir * -1.f);
        body.size = 20;
        speed = initialSpeed();
        velocity = dir*speed;
        state = Flying;
        move(scene,shape,solver);
    }
    SMO_HD void rollingDirection() {
        const V3 hit = body.ground.depth >= 0 ? body.ground.normal : body.wall.depth >= 0 ? body.wall.normal :
                       body.ceiling.depth >= 0 ? body.ceiling.normal : V3{};
        if (!nearZero(hit)) {
            V3 along = cross(hit,up);
            if (!tryNormalize(along)) { issue = Tilt; return; }
            const float d = dot(along,dir);
            dir = d < 0 ? unit(along-dir*(2*d)) : along;
        } else {
            const V3 gravity{0,float(vertical),0};
            V3 axis = cross(dir,gravity);
            const float angle = atan2Game(length(axis),dot(dir,gravity));
            if (!tryNormalize(axis)) axis = up * -1.f;
            dir = unit(rotate(axisAngle(axis,angle*.1f),dir));
        }
        velocity = dir*length(velocity);
    }

    /// HackCap::exeThrowStart for a Spinthrow. The cap leaves from Mario and shows up diagonally in front of him.
    SMO_HD SMO_NOINLINE void launchSpiral(const CapTerrain& scene, const Shapes& shape, Collider& solver, V3 p, V3 rest, V3 ahead,
                             V3 top, int swing) {
        *this = Cappy{};
        state = Spiral;
        age = -1;
        hand = swing;
        dir = ahead;
        up = top;
        body.position = p - rest + top*70;
        body.pose = Pose::upright(up, dir * -1.f);
        body.size = 20;
        const V3 at = body.position + unit(cross(dir,up)*float(hand) + dir)*150.f;
        solver.collide(body, scene.around, shape, at, body.pose, {});
        if (solver.status != Status::Fine) issue = Collision;
    }
    SMO_HD static float easeOut(float t) { return (t*-.5f*t+1.5f)*t; }
    /// HackCap::calcThrowMove without the velocity, which a Spinthrow sets itself. Returns a correction of the position.
    SMO_HD V3 follow(const CapTerrain& scene) {
        V3 shift, n;
        float rate = 0;
        const V3 ray = up * -200.f;
        const bool hit = scene.test(body.position,ray,false,n,&rate);
        const V3 above = ray * -rate;
        if (hit && (dot(above,up)-70 <= .001f || (dir.y < 0 && dot(dir,n) > 0))) high = 0;
        else {
            high = high < 5 ? high+1 : 5;
            const V3 world{0,up.y < 0 ? -1.f : 1.f,0};
            V3 axis = cross(up,world), u = up;
            const float angle = atan2Game(length(axis),dot(up,world));
            if (tryNormalize(axis)) u = unit(rotate(axisAngle(axis,angle*most(0,float(high-2)/3)*.5f),up));
            const V3 d = unit(along(dir,up,u));
            if (hit && dir.y >= -.001f && std::fabs(dot(u,n)) < .9961947f && std::fabs(u.y) < n.y)
                shift = n*(easeOut(float(high)/5)*least(0,70-dot(above,n)));
            dir = d;
            up = u;
        }
        const V3 wall = body.wall.normal;
        const bool slope = body.wall.depth >= 0 && body.wallFace && dot(wall,up) >= .5f && wall.y > .087155744f;
        const V3 floor = slope ? wall : body.ground.normal;
        if ((slope || body.ground.depth >= 0) && dot(floor,up) > 0) {
            dir = unit(along(dir,up,floor));
            up = floor;
            high = 0;
        }
        return shift;
    }
    /// HackCap::exeThrowSpiral: out to a circle of 750 in front, then a circle around Mario that widens to 450.
    SMO_HD SMO_NOINLINE void orbit(const CapTerrain& scene, const Shapes& shape, Collider& solver, V3 mario) {
        const int n = ++age + 1;
        if (!age) ring = dir;
        const V3 centre = mario + up*70, before = up;
        const V3 at = body.position + follow(scene);
        ring = along(ring,before,up);
        if (n == 10) for (V3& t : tail) t = at;
        else if (n > 10) {
            for (int i = 4; i > 0; --i) {
                V3 in = mario - tail[i-1];
                tail[i] = tail[i-1] + (tryNormalize(in) ? in*40.f : V3{});
            }
            tail[0] = at;
        }
        const float late = float(most(0,float(age-9)));
        const V3 axis = up*float(hand);
        const auto turned = [&](float degrees) { return rotate(axisAngle(axis,degrees*kRad),ring); };
        V3 target = centre + turned(330 + 3*least(float(n),10) + 8*late)*least(float(n)*60+175,750);
        if (age > 8) {
            const V3 inner = centre + turned(19*late)*least(50+6*late,450);
            target = target + (inner-target)*easeOut(least(1,late*.125f));
        }
        velocity = target - at;
        const float far = length(velocity);
        if (far > 200) velocity = velocity*(200/far);
        V3 flat = verticalize(up,velocity);
        if (tryNormalize(flat)) dir = flat;
        const Quat pose = Pose::upright(up, dir * -1.f);
        if (n > 104) { recall(); dir = dir * -1.f; }
        solver.collide(body, scene.around, shape, at, pose, velocity);
        if (solver.status != Status::Fine) issue = Collision;
    }

    /// The nearest of the "Attack" sensors, radius 100, to a point. The tails count from step 9 on.
    SMO_HD float attack(V3 target, V3& from) const {
        from = body.position + Pose::quatUp(body.pose)*20.f;
        float best = length(target-from);
        if (state == Spiral && age >= 9) for (V3 t : tail) {
            t = t + V3{0,20,0};
            const float d = length(target-t);
            if (d < best) best = d, from = t;
        }
        return best;
    }
    SMO_HD bool attacking() const { return state == Spiral || state == Flying || state == ThrowStay || state == Slide || state == Return || state == Append; }

    /// tryAppendAttack without a target: a swing once he slows down or stays sends him 300 further and then home, along
    /// the stronger axis of the swing (vertical if equal), and ahead as well unless the stick is neutral.
    /// swung: x to the right of the camera, z up. right: the camera's right in the world.
    SMO_HD SMO_NOINLINE void advance(const CapTerrain& scene, const Shapes& shape, Collider& solver, bool held, V3 head, V2 swung = {}, bool steered = false, V2 right = {}) {
        if (issue != Known || state == Catch) return;
        if (state == Return) { home(scene,shape,solver,head); return; }
        if (!nearZero(V3{swung.x,0,swung.z}) && !vertical && (state == ThrowStay || (state == Flying && age+1 >= brakeAge()))) {
            V3 way = up * swung.z;
            if (std::fabs(swung.x) > std::fabs(swung.z)) {
                const V3 lens = unit(verticalize(up,{right.x,0,right.z})), depth = cross(lens,up);
                V3 side = unit(cross(dir,up));
                if (dot(side,lens) < 0 && std::fabs(dot(side,depth)) < .9659258f) side = side * -1.f;
                way = side * swung.x;
            }
            if (steered) way = way + dir;
            way = unit(way);
            const V3 axis = cross(dir,way);
            if (!nearZero(axis)) up = unit(rotate(axisAngle(unit(axis),atan2Game(length(axis),dot(dir,way))),up));
            dir = way;
            velocity = dir * initialSpeed();
            state = Append, age = 0;
            return;
        }
        ++age;
        if (state == Append) {
            if (age > 9) { recall(); return; }
            // The ground does not end it, only a wall he flies straight into.
            const V3 was = velocity;
            solver.collide(body,scene.around,shape,body.position,Pose::upright(up,dir * -1.f),velocity);
            velocity = was;
            if (solver.status != Status::Fine) issue = Collision;
            else if (body.wall.depth >= 0 && body.wallFace) {
                V3 n{body.wall.normal.x,0,body.wall.normal.z};
                if (tryNormalize(n) && dot(n,dir) <= -.86602545f) recall();
            }
            return;
        }
        if (state == Trample || state == Rebound) {
            if (age >= (state == Trample ? 16 : 4)) recall();
        } else if (state == ThrowStay) {
            if ((!held && age > 20) || age > 120) recall();
        } else if (state == Flying || state == Slide) {
            angular -= roll*.002f;
            roll += angular;
            if (vertical) rollingDirection();
            else if (body.ground.depth >= 0 && dot(up,body.ground.normal) > 0) {
                // Carry both components to the new plane before applying curvature.
                const V3 forward = dir*dot(dir,velocity);
                dir = unit(along(dir,up,body.ground.normal));
                up = body.ground.normal;
                velocity = up*length(velocity-forward) + dir*length(forward);
            }
            const bool braking = age >= brakeAge();
            if (braking) velocity = velocity - dir*(initialSpeed()/brakeTime());
            V3 offset;
            if (!braking) offset = curve(length(velocity));
            const V3 forward = dir*dot(dir,velocity);
            velocity = forward + (velocity-forward)*.94f;
            if (braking) offset = curve(length(velocity));
            if (nearZero(velocity) || dot(dir,velocity)<0) {
                state = ThrowStay;
                speed = 0;
                velocity = {};
                age = 0;
            } else move(scene,shape,solver,offset);
        }
    }
};
}  // namespace smo
