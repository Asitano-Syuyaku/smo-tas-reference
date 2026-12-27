// C ABI for tools/smo_physics/native.py.
#include <memory>

#include "player.hpp"

using namespace smo;

struct World {
    std::vector<std::unique_ptr<Kcl>> meshes;
    std::vector<Part> parts;
    std::vector<std::vector<Part>> frames;  // timeline for player_run
    Body body;
    Collider solver;
};

static M34 matrix(const float* v) {
    M34 m;
    std::memcpy(m.m, v, sizeof m.m);
    return m;
}
static const Shapes& shapes(int mini) {
    static const Shapes normal = Shapes::make(false), small = Shapes::make(true);
    return mini ? small : normal;
}

extern "C" {
World* world_new() { return new World; }
void world_free(World* w) { delete w; }
int world_part(World* w, const uint8_t* kcl, size_t size, const float* m) try {
    w->meshes.push_back(std::make_unique<Kcl>(kcl, size));
    w->parts.emplace_back();
    w->parts.back().place(w->meshes.back().get(), matrix(m));
    return int(w->parts.size()) - 1;
} catch (const std::exception&) {
    return -1;
}
void part_place(World* w, int i, const float* m) { w->parts[i].place(w->parts[i].kcl, matrix(m)); }
void part_move(World* w, int i, const float* m) { w->parts[i].move(matrix(m)); }
void part_active(World* w, int i, int on) { w->parts[i].active = on; }
void part_carry(World* w, int i, float* p) {
    const Part& part = w->parts[i];
    const V3 d = part.moving ? part.carry({p[0], p[1], p[2]}) : V3{};
    p[0] = d.x, p[1] = d.y, p[2] = d.z;
}
/// Keep a copy of the current placement as the next frame of the timeline.
void world_frame(World* w) { w->frames.push_back(w->parts); }
void world_shortcut(World* w, int on) { w->solver.shortcut = on; }
int body_ground(World* w, const float* v) { return w->body.onGround({v[0], v[1], v[2]}); }
void body_reset(World* w, const float* p, const float* m) {
    w->body = {};
    w->body.position = {p[0], p[1], p[2]};
    w->body.pose = toQuat(matrix(m));
}
/// Seed the support that carries Mario on the next frame.
void body_support(World* w, int part, const float* n) {
    w->body.groundNormal = {n[0], n[1], n[2]};
    w->body.ground = {part, 0, w->body.groundNormal};
}
/// A null matrix takes the final orientation from quat.
/// out: position, ground depth, wall depth, ceiling depth, ground normal, wall normal, parts, sweeps.
void body_collide(World* w, const float* from, const float* m, const float* quat,
                  const float* v, int mini, float* out) {
    Body& b = w->body;
    w->solver.collide(b, w->parts, shapes(mini), {from[0], from[1], from[2]},
                      m ? toQuat(matrix(m)) : Quat{quat[0], quat[1], quat[2], quat[3]}, {v[0], v[1], v[2]});
    const V3 p = b.position, n = b.groundNormal, o = b.wall.normal;
    const float r[] = {p.x, p.y, p.z, b.ground.depth, b.wall.depth, b.ceiling.depth, n.x, n.y, n.z,
                       o.x, o.y, o.z, float(b.ground.part), float(b.wall.part), float(w->solver.sweeps)};
    std::memcpy(out, r, sizeof r);
}

/// Replay one segment over the timeline. seed: position, velocity, pose (3x3), ground normal,
/// last landing (2). pads: stick x, z, jump. out: position, velocity, front, state flags.
/// Returns the number of frames before the segment ended.
int player_run(const World* w, const float* seed, int action, int chain, const float* pads, int frames,
               int shortcut, int repeat, float* out) {
    Player first;
    first.p = {seed[0], seed[1], seed[2]};
    first.v = {seed[3], seed[4], seed[5]};
    for (int i = 0; i < 9; ++i) first.pose.m.m[i / 3][i % 3] = seed[6 + i];
    first.lastLanding = {seed[18], seed[19]};
    first.chain = chain;
    first.body.position = first.p;
    first.body.pose = toQuat(first.pose.m);
    first.start(Action(action), {seed[15], seed[16], seed[17]});
    Collider solver;
    solver.shortcut = shortcut;
    int done = 0;
    for (int k = 0; k < repeat; ++k) {
        Player mario = first;
        for (done = 0; done < frames && done < int(w->frames.size()); ++done) {
            const float* pad = pads + 3 * done;
            if (!mario.step({{pad[0], pad[1]}, pad[2] != 0}, w->frames[done], solver)) break;
            if (k) continue;
            const V3 f = mario.pose.front();
            const float r[] = {mario.p.x, mario.p.y, mario.p.z, mario.v.x, mario.v.y, mario.v.z,
                               f.x, f.y, f.z, float(mario.landed), float(int(mario.action)), mario.cap};
            std::memcpy(out + 12 * done, r, sizeof r);
        }
    }
    return done;
}
}
