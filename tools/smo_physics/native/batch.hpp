#pragma once
// Many input programs from a few starting states over one timeline of moving parts.
#include "player.hpp"

namespace smo {
/// A run of identical frames. Angle is an index into the stick table.
struct Input {
    uint16_t frames = 0;
    uint16_t angle = 0;  // Scene::neutral releases the stick
    uint8_t jump = 0;
    uint8_t change = 0;  // action + 1 that begins on the first of these frames, or 0
    uint8_t pad[2] = {};
};
struct Program {
    static constexpr int size = 12;
    uint32_t seed = 0;
    Input inputs[size];
};
struct Outcome {
    V3 p, v;
    float cap = 0;
    uint16_t frames = 0;  // simulated frames
    uint16_t launch = 0;  // frame of the buffered relaunch, 0 if none
    uint8_t landed = 0, action = 0, status = 0, wall = 0;  // wall: frames that ended touching one
};

struct Scene {
    static constexpr uint16_t neutral = 0xffff;
    const Mesh* meshes = nullptr;
    const Part* parts = nullptr;  // frames * count, seed frame + 1 first
    int count = 0, frames = 0;
    const Player* seeds = nullptr;
    const int* offsets = nullptr;  // first timeline frame of each seed
    const V2* sticks = nullptr;
    Shapes shapes;
};

SMO_HD inline Outcome simulate(const Scene& scene, const Program& program, Collider& solver) {
    Player mario = scene.seeds[program.seed];
    const int offset = scene.offsets[program.seed];
    Outcome out;
    int done = 0;
    bool running = true;
    solver.status = Status::Fine;
    for (int i = 0; running && i < Program::size; ++i) {
        const Input& in = program.inputs[i];
        const Pad pad{in.angle == Scene::neutral ? V2{} : scene.sticks[in.angle], in.jump != 0};
        for (int k = 0; k < in.frames; ++k) {
            const int at = offset + done;
            if (at >= scene.frames || solver.status != Status::Fine ||
                !mario.step(pad, {scene.meshes, scene.parts + size_t(at) * scene.count, scene.count}, scene.shapes, solver,
                            k ? 0 : in.change)) {
                running = false;
                break;
            }
            ++done;
            out.wall += mario.body.wall.depth >= 0 && out.wall < 255;
            if (mario.relaunch) out.launch = uint16_t(done);
        }
    }
    out.p = mario.p, out.v = mario.v, out.cap = mario.cap;
    out.frames = uint16_t(done);
    out.landed = mario.landed, out.action = uint8_t(mario.action), out.status = uint8_t(solver.status);
    return out;
}
}  // namespace smo
