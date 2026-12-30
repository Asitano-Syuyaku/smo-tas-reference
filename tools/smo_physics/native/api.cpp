// C ABI for tools/smo_physics/native.py.
#include <fstream>
#include <memory>
#include <thread>

#include "load.hpp"
#include "kcl.hpp"
#include "tree.hpp"
#include "arena.hpp"

using namespace smo;

// Indices own immutable arrays for the lifetime of the mesh. The geometry in
// a scene file is exported from the original KCL, never from these arrays.
struct CapIndex {
    std::vector<PrismHot> hot;
    std::vector<BvhNode> rays, spheres;
    std::vector<uint32_t> rayTris, sphereTris;

    void build(Mesh& mesh, const Kcl& kcl) {
        if (kcl.size() < 128 || !(kcl.reach() < 262144.f) || std::getenv("SMO_LINEAR_CAP")) return;
        hot.reserve(kcl.size());
        for (const auto& t : kcl.prisms())
            hot.push_back({t.base, t.n, t.e1, t.e2, t.e3, t.height});
        const auto index = SceneFile::appendCapIndex(mesh.prisms, uint32_t(kcl.size()), rays, rayTris, spheres, sphereTris);
        mesh.hot = hot.data();
        mesh.capBvh = SceneFile::capView(index, rays.data(), rayTris.data(), spheres.data(), sphereTris.data());
    }
};

struct World {
    std::vector<CapIndex> indices;
    std::vector<std::unique_ptr<Kcl>> files;
    std::vector<std::unique_ptr<GridStore>> grids;
    std::vector<Mesh> meshes;
    std::vector<Part> parts;
    std::vector<Part> timeline;  // every kept frame, parts.size() each
    Body body;
    Collider solver;
    Surroundings around() const { return {meshes.data(), parts.data(), int(parts.size())}; }
    int frames() const { return parts.empty() ? 0 : int(timeline.size() / parts.size()); }
};

static M34 matrix(const float* v) {
    M34 m;
    std::memcpy(m.m, v, sizeof m.m);
    return m;
}
/// 0: Mario, 1: rolling, 2: Cappy in flight.
static const Shapes& shapes(int kind) {
    static const Shapes all[] = {Shapes::make(false), Shapes::make(true), Shapes::cappy()};
    return all[kind];
}

/// seed: position, velocity, pose (3x3), ground normal, last landing (2).
static Player player(const float* seed, int action, int chain) {
    Player m;
    m.p = {seed[0], seed[1], seed[2]};
    m.v = {seed[3], seed[4], seed[5]};
    for (int i = 0; i < 9; ++i) m.pose.m.m[i / 3][i % 3] = seed[6 + i];
    m.lastLanding = {seed[18], seed[19]};
    m.chain = chain;
    m.body.position = m.p;
    m.body.pose = toQuat(m.pose.m);
    if (Action(action) == Action::Roll) {  // the frame of Y: velocity as measured, about to hop
        m.action = Action::Roll;
        m.plane = m.body.groundNormal = {seed[15], seed[16], seed[17]};
        m.body.ground = {0, 20, m.plane};
        m.body.grounded = 2;
        m.body.size = shapes(1).boundRadius;
        m.hopping = true;
        return m;
    }
    m.start(Action(action), {seed[15], seed[16], seed[17]});
    if (Action(action) == Action::Still) {  // standing: on this ground for more than a frame
        m.v = {seed[3], seed[4], seed[5]};
        m.plane = m.body.groundNormal = {seed[15], seed[16], seed[17]};
        m.body.ground = {0, 20, m.plane};
        m.body.grounded = 2;
    }
    return m;
}

static std::vector<Player> seeded(const float* seeds, const int* actions, int count) {
    std::vector<Player> players;
    for (int i = 0; i < count; ++i) {
        // Without the previous landing the jump after an SJ is unknown: end there.
        const float* s = seeds + 20 * i;
        players.push_back(player(s, actions[i], Action(actions[i]) == Action::SJ && (s[18] || s[19])));
    }
    return players;
}

template <class T> static void record(std::ostream& out, const T* data, uint64_t count) {
    const uint32_t size = sizeof(T);
    out.write(reinterpret_cast<const char*>(&count), 8).write(reinterpret_cast<const char*>(&size), 4);
    out.write(reinterpret_cast<const char*>(data), std::streamsize(count * size));
}

extern "C" {
World* world_new() {
    World* w = new World;
    w->solver.octree = true;
    return w;
}
void world_free(World* w) { delete w; }
int world_mesh(World* w, const uint8_t* data, size_t size) try {
    w->files.push_back(std::make_unique<Kcl>(data, size));
    const Kcl& kcl = *w->files.back();
    w->meshes.push_back({kcl.prisms().data(), kcl.reach(), nullptr, &kcl});
    w->indices.emplace_back().build(w->meshes.back(), kcl);
    return int(w->meshes.size()) - 1;
} catch (const std::exception&) {
    return -1;
}
/// Index one mesh for the fast path, over a box in its own space or (null) as a small object.
/// Returns the list entries.
int mesh_grid(World* w, int mesh, const float* lo, const float* hi) {
    const V3 *a = reinterpret_cast<const V3*>(lo), *b = reinterpret_cast<const V3*>(hi);
    w->grids.push_back(std::make_unique<GridStore>(*w->files[mesh], a, b));
    w->meshes[mesh].grid = &w->grids.back()->view;
    return int(w->grids.back()->items.size());
}
int world_part(World* w, int mesh, const float* m, int dynamic) {
    w->parts.emplace_back();
    w->parts.back().dynamic = dynamic;
    w->parts.back().place(mesh, matrix(m));
    return int(w->parts.size()) - 1;
}
void part_place(World* w, int i, const float* m) { w->parts[i].place(w->parts[i].mesh, matrix(m)); }
void part_move(World* w, int i, const float* m) { w->parts[i].move(matrix(m)); }
void part_active(World* w, int i, int on) { w->parts[i].active = on; }
void part_carry(World* w, int i, float* p) {
    const Part& part = w->parts[i];
    const V3 d = part.moving ? part.carry({p[0], p[1], p[2]}) : V3{};
    p[0] = d.x, p[1] = d.y, p[2] = d.z;
}
/// Keep a copy of the current placement as the next frame of the timeline.
void world_frame(World* w) { w->timeline.insert(w->timeline.end(), w->parts.begin(), w->parts.end()); }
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
/// A null matrix takes the final orientation from quat. Uses the game's octree.
/// out: position, ground depth, wall depth, ceiling depth, ground normal, wall normal, parts, sweeps.
void body_collide(World* w, const float* from, const float* m, const float* quat,
                  const float* v, int mini, float* out) {
    Body& b = w->body;
    w->solver.collide(b, w->around(), shapes(mini), {from[0], from[1], from[2]},
                      m ? toQuat(matrix(m)) : Quat{quat[0], quat[1], quat[2], quat[3]}, {v[0], v[1], v[2]});
    const V3 p = b.position, n = b.groundNormal, o = b.wall.normal;
    const float r[] = {p.x, p.y, p.z, b.ground.depth, b.wall.depth, b.ceiling.depth, n.x, n.y, n.z,
                       o.x, o.y, o.z, float(b.ground.part), float(b.wall.part), float(w->solver.sweeps)};
    std::memcpy(out, r, sizeof r);
}
int body_wall_face(const World* w) { return w->body.wallFace; }
void body_size(World* w, float size) { w->body.size = size; }
int body_status(World* w) { return int(w->solver.status); }

/// Replay one segment over the timeline. pads: stick x, z, jump.
/// out: position, velocity, front, landed, action, cap. Returns the frames before it ended,
/// or -1 - status when the fast path could not decide.
int player_run(const World* w, const float* seed, int action, int chain, const float* pads, int frames,
               int octree, float* out) {
    Player mario = player(seed, action, chain);
    Collider solver;
    solver.octree = octree;
    int done = 0;
    for (; done < frames && done < w->frames(); ++done) {
        const float* pad = pads + 4 * done;
        const Surroundings around{w->meshes.data(), w->timeline.data() + done * w->parts.size(), int(w->parts.size())};
        if (!mario.step({{pad[0], pad[1]}, pad[2] != 0}, around, shapes(0), solver, int(pad[3]))) break;
        if (solver.status != Status::Fine) return -1 - int(solver.status);
        const V3 f = mario.pose.front();
        const float r[] = {mario.p.x, mario.p.y, mario.p.z, mario.v.x, mario.v.y, mario.v.z,
                           f.x, f.y, f.z, float(mario.landed), float(int(mario.action)), mario.cap};
        std::memcpy(out + 12 * done, r, sizeof r);
    }
    return done;
}

/// One route over the tree. After the fixed parts come the three leaves, then `tail` parts: with a button, the
/// switch's frame, the button, and what the switch makes appear. wind: gusts before the first frame;
/// 0 or less: they start 1 - wind frames later, and until then only fixed ground is searched.
/// pads: x, z, jump, change. out: 13 floats a frame, plus actor up when replaying a wall route.
/// change: an action plus 1, 100 for a shake, Player::Scripted, or 200 to make the last parts appear.
/// Optional wall history: control x/z and previous contact normal x/z, oldest first.
int tree_replay(const World* w, const float* start, int action, int jumps, uint32_t seed, int wind, const float* pads,
             int frames, int octree, float* out, const float* history, int count, int tail, const float* heights, int lands, int ons) {
    WallInput wall;
    for (int i = 0; i < count; ++i) {
        const float* h = history + 4 * i;
        wall.update({h[0], h[1]}, {h[2], 0, h[3]});
    }
    Player mario = player(start, action, 0);
    mario.walks = true;
    mario.jumps = jumps;
    const int known = int(w->parts.size()) - tail;
    if (known < 3 || known > Grove::kParts || tail < 0 || (tail && (tail < 2 || !heights))) return -1;
    Grove grove;
    grove.fixed = known - 3;
    for (int i = 0; i < known; ++i) grove.parts[i] = w->parts[i];
    grove.seed = seed;
    std::vector<Part> all = w->parts;
    Button button{heights, heights + lands, lands, ons};
    const int pressed = known + 1;
    const M34 rest = tail ? all[pressed].world : M34{};
    int shown = tail ? known + 2 : known;
    const int still = wind < 1 ? 1 - wind : 0;
    const auto begin = [&] { grove.wind(wind - 1), grove.place(true), grove.wind(1); };
    if (!still) begin();
    Collider solver;
    solver.octree = octree;
    int done = 0;
    for (; done < frames; ++done) {
        const float* pad = pads + 4 * done;
        if (still && done == still) begin();
        if (done >= still) grove.place();
        int change = int(pad[3]);
        if (change >= 200) change -= 200, shown = int(all.size());
        const Pad input{{pad[0], pad[1]}, pad[2] != 0, change == 100};
        const bool leaves = done >= still;
        for (int i = 0; tail && i < known; ++i) all[i] = grove.parts[i];
        const bool stopped = button.stop && --button.stop == 0;
        if (tail && !stopped) {
            button.tick();
            M34 m = rest;
            m.m[1][3] = rest.m[1][3] + button.height();
            all[pressed].move(m);
            // HipDropSwitchTimer's On removes the button on its 8th step. Mario then stands on the frame.
            all[pressed].active = !(button.mode == 2 && button.frame >= 8);
        }
        const Surroundings around{w->meshes.data(), tail ? all.data() : grove.parts, !leaves ? known - 3 : tail ? shown : known};
        if (stopped) {
        } else if (change > 100) mario.scripted(change, input, around, shapes(0), shapes(1), solver);
        else if (!mario.step(input, around, shapes(0), solver, change == 100 ? 0 : change, &shapes(1), history ? &wall : nullptr)) break;
        if (solver.status != Status::Fine) return -1 - int(solver.status);
        if (tail && mario.body.ground.depth >= 0 && mario.body.ground.part == pressed) button.touched(change == Player::SpinPound);
        if (leaves) grove.weigh(mario);
        const V3 f = mario.pose.front();
        const float r[] = {mario.p.x, mario.p.y, mario.p.z, mario.v.x, mario.v.y, mario.v.z, f.x, f.y, f.z,
                           float(int(mario.action)), float(mario.relaunch), float(mario.body.ground.part), grove.leaves[1].angle};
        float* row = out + (history ? 16 : 13) * done;
        std::memcpy(row, r, sizeof r);
        if (history) {
            const V3 up = mario.pose.up();
            row[13] = up.x, row[14] = up.y, row[15] = up.z;
        }
    }
    return done;
}

/// The same player on fixed ground only. start, pads: as tree_replay. out: 17 floats a frame. joint: null, or JointRoot (cos, sin, Y, Z) before an air cap throw. Returns the frames done before the segment ended.
static int ground_walk(const World* w, const float* start, int action, const float* pads, int frames, int octree, float* out, const float* joint, Player& mario) {
    mario = player(start, action, 0);
    mario.walks = true;
    mario.slides = true;
    if (joint) mario.joint = {joint[0], joint[1], joint[2], joint[3]};
    Collider solver;
    solver.octree = octree;
    const Surroundings around{w->meshes.data(), w->parts.data(), int(w->parts.size())};
    WallInput wall;
    int done = 0;
    for (; done < frames; ++done) {
        const float* pad = pads + 4 * done;
        const int change = int(pad[3]);
        const Pad input{{pad[0], pad[1]}, pad[2] != 0, change == 100};
        if (change > 100) mario.scripted(change, input, around, shapes(0), shapes(1), solver);
        else if (!mario.step(input, around, shapes(0), solver, change == 100 ? 0 : change, &shapes(1), &wall)) break;
        if (solver.status != Status::Fine) return -1 - int(solver.status);
        const V3 f = mario.pose.front(), up = mario.pose.up();
        const float r[] = {mario.p.x, mario.p.y, mario.p.z, mario.v.x, mario.v.y, mario.v.z, f.x, f.y, f.z, up.x, up.y, up.z,
                           float(int(mario.action)), float(mario.relaunch), float(mario.body.ground.part), float(mario.body.wallFace), mario.body.ground.depth};
        std::memcpy(out + 17 * done, r, sizeof r);
    }
    return done;
}
int ground_replay(const World* w, const float* start, int action, const float* pads, int frames, int octree, float* out, const float* joint) {
    Player mario;
    return ground_walk(w, start, action, pads, frames, octree, out, joint, mario);
}

int tree_run(const World* w, const float* start, int action, int jumps, uint32_t seed, int wind, const float* pads,
             int frames, int octree, float* out) {
    return tree_replay(w, start, action, jumps, seed, wind, pads, frames, octree, out, nullptr, 0, 0, nullptr, 0, 0);
}

/// Simulate programs on the CPU. seeds: 20 floats each, actions/offsets: one int each.
void batch_run(const World* w, const float* seeds, const int* actions, const int* offsets, int seedCount,
               const float* sticks, const Program* programs, long count, int octree, int threads, Outcome* out) {
    const auto players = seeded(seeds, actions, seedCount);
    const Scene scene{w->meshes.data(), w->timeline.data(), int(w->parts.size()), w->frames(),
                      players.data(), offsets, reinterpret_cast<const V2*>(sticks), shapes(0)};
    std::vector<std::thread> pool;
    for (int t = 0; t < threads; ++t)
        pool.emplace_back([&, t] {
            Collider solver;
            solver.octree = octree;
            for (long i = t; i < count; i += threads) out[i] = simulate(scene, programs[i], solver);
        });
    for (auto& t : pool) t.join();
}
/// Write the scene for cuda.cu, which reads the same records in the same order.
static int write_scene(const World* w, const char* path, const std::vector<Player>& players, const int* offsets, int offsetCount,
                       const float* sticks, int stickCount, int bands = 1, int terrain = 0) {
    struct MeshRecord { uint32_t first, grid; float reach; };
    struct GridRecord { V3 origin; int size[3]; uint32_t start, items, leaves; };
    std::vector<MeshRecord> meshes;
    std::vector<GridRecord> grids;
    std::vector<Prism> prisms;
    std::vector<uint32_t> starts;
    std::vector<Entry> items;
    std::vector<Leaf> leaves;
    const auto append = [&](const GridStore& g) {
        const Grid& view = g.view;
        grids.push_back({view.origin, {view.size[0], view.size[1], view.size[2]}, uint32_t(starts.size()),
                         uint32_t(items.size()), uint32_t(leaves.size())});
        starts.insert(starts.end(), g.start.begin(), g.start.end());
        items.insert(items.end(), g.items.begin(), g.items.end());
        leaves.insert(leaves.end(), g.leaves.begin(), g.leaves.end());
    };
    for (size_t i = 0; i < w->meshes.size(); ++i) {
        const Grid* view = w->meshes[i].grid;
        if (!view) return -1;
        meshes.push_back({uint32_t(prisms.size()), uint32_t(grids.size()), w->meshes[i].reach});
        const auto& all = w->files[i]->prisms();
        prisms.insert(prisms.end(), all.begin(), all.end());
        for (const auto& g : w->grids) if (&g->view == view) append(*g);
    }
    // Additional grids of the main mesh share its prisms. The last band is the current view.
    for (int i = 1; i < bands; ++i) {
        meshes.push_back({meshes[terrain].first, uint32_t(grids.size()), meshes[terrain].reach});
        append(*w->grids[w->grids.size() - 1 - i]);
    }
    const int counts[] = {int(w->parts.size()), w->frames()};
    std::ofstream out(path, std::ios::binary);
    record(out, meshes.data(), meshes.size());
    record(out, prisms.data(), prisms.size());
    record(out, grids.data(), grids.size());
    record(out, starts.data(), starts.size());
    record(out, items.data(), items.size());
    record(out, leaves.data(), leaves.size());
    record(out, w->timeline.data(), w->timeline.size());
    record(out, players.data(), players.size());
    record(out, offsets, offsetCount);
    record(out, reinterpret_cast<const V2*>(sticks), stickCount);
    record(out, counts, 2);
    return out.good() ? 0 : -1;
}
int batch_export(const World* w, const char* path, const float* seeds, const int* actions, const int* offsets,
                 int seedCount, const float* sticks, int stickCount) {
    return write_scene(w, path, seeded(seeds, actions, seedCount), offsets, seedCount, sticks, stickCount);
}
/// The scene for dss.cu: Mario after ground_replay's last frame, and JointRoot's poses in place of the offsets.
int dss_export(const World* w, const char* path, const float* start, int action, const float* pads, int frames,
               const float* joints, int jointCount, const float* sticks, int stickCount) {
    Player mario;
    std::vector<float> out(17 * size_t(frames));
    if (ground_walk(w, start, action, pads, frames, 1, out.data(), nullptr, mario) != frames) return -1;
    return write_scene(w, path, {mario}, reinterpret_cast<const int*>(joints), jointCount * 4, sticks, stickCount);
}
/// index_region builds the small meshes first, then one grid per band of the main terrain.
int kfr_export(const World* w, const char* path, const float* start, int terrain, const int* cuts, int n,
               const float* sticks, int stickCount) {
    if (terrain < 0 || terrain >= int(w->meshes.size()) || n < 0 || w->grids.size() != w->meshes.size() + n) return -1;
    Player mario;
    ground_walk(w, start, int(Action::Still), nullptr, 0, 1, nullptr, nullptr, mario);
    return write_scene(w, path, {mario}, cuts, n, sticks, stickCount, n + 1, terrain);
}
int find_export(const World* w, const char* path, const float* start, int action, int terrain, int bands) {
    if (!w->frames() || terrain < 0 || terrain >= int(w->meshes.size()) || bands < 1
        || w->grids.size() != w->meshes.size() + bands - 1) return -1;
    std::vector<int> sizes;
    for (const auto& file : w->files) sizes.push_back(int(file->prisms().size()));
    return write_scene(w, path, {player(start,action,0)}, sizes.data(), int(sizes.size()), nullptr, 0, bands, terrain);
}
/// Independent octree path for raw pad validation.
int sim_replay_detail(const World* w, const float* start, int action, const float* pads, int frames,
               const Player::Joint* joints, int n, int* reason, float* out, const int* config, const float* data,
               const float* goal, float* detail) {
    Target target{};
    if (goal) target = {{goal[0],goal[1],goal[2]},goal[3],goal[4],goal[5],goal[6],int(goal[7]),int(goal[8]),int(goal[9])};
    bool capture = false;
    std::vector<uint32_t> counts;
    for (const auto& file : w->files) counts.push_back(uint32_t(file->prisms().size()));
    Physics physics{shapes(0),shapes(1),shapes(2),joints,n,counts.data()};
    Collider solver;
    solver.octree = true;
    Collider capSolver;
    capSolver.octree = true;
    Arena arena{physics, w->around(), config, data};
    if (w->frames()) arena.timeline = w->timeline.data(), arena.ticks = w->frames();
    Live live;
    live.begin(arena,player(start,action,0));
    Sim& sim = live.sim;
    for (int i = 0; i < frames; ++i) {
        const float* p = pads + 6*i;
        const Controller input{{p[0],p[1]}, {p[2],p[3]}, int(p[4]),int(p[5])};
        if (!live.step(arena,input,solver,capSolver)) { *reason = sim.reason; return i; }
        const auto& m = sim.m;
        if (capture) sim.m.v = {};
        float row[] = {m.p.x,m.p.y,m.p.z,m.v.x,m.v.y,m.v.z,float(m.action),float(m.age),float(sim.order),
                       float(sim.cap.state),sim.cap.body.position.x,sim.cap.body.position.y,sim.cap.body.position.z,float(sim.unobserved)};
        std::memcpy(out + 14*i,row,sizeof row);
        if (detail) {
            const V3 f = m.pose.front();
            const float extra[] = {f.x, f.y, f.z, float(sim.spin.timer), float(m.body.ground.depth >= 0)};
            std::memcpy(detail + 5*i, extra, sizeof extra);
        }
        if (capture) return i+1;
        capture = target.capture && target.reached(m,target.gap(m));
    }
    return frames;
}
int sim_replay(const World* w, const float* start, int action, const float* pads, int frames,
               const Player::Joint* joints, int n, int* reason, float* out, const int* config, const float* data,
               const float* goal) {
    return sim_replay_detail(w, start, action, pads, frames, joints, n, reason, out, config, data, goal, nullptr);
}
int cap_launch(const World* w, const V3* p, const V3* rest, const V3* dir, int order, int flags, V3* out) {
    std::vector<uint32_t> counts;
    for (const auto& file : w->files) counts.push_back(uint32_t(file->prisms().size()));
    Collider solver;
    solver.octree = true;
    Cappy cap;
    cap.launch({w->around(), counts.data()}, shapes(2), solver, *p, *rest, *dir, order, flags&1, flags&2);
    *out = cap.body.position;
    return int(cap.state) + 256*int(cap.issue);
}
/// A Spinthrow around measured positions of Mario, one a frame from the launch. A row: cap, five tails, state.
int cap_spiral(const World* w, const V3* mario, int frames, const V3* dir, const V3* top, int hand, float* out) {
    std::vector<uint32_t> counts;
    for (const auto& file : w->files) counts.push_back(uint32_t(file->prisms().size()));
    Collider solver;
    solver.octree = true;
    const CapTerrain scene{w->around(), counts.data()};
    Cappy cap;
    for (int i = 0; i < frames; ++i) {
        if (i) cap.orbit(scene, shapes(2), solver, mario[i]);
        else cap.launchSpiral(scene, shapes(2), solver, *mario, {}, *dir, *top, hand);
        std::memcpy(out + 19*i, &cap.body.position, 12);
        std::memcpy(out + 19*i + 3, cap.tail, 60);
        out[19*i + 18] = float(cap.state);
        if (cap.issue != Cappy::Known || cap.state != Cappy::Spiral) return i + 1;
    }
    return frames;
}
int cap_contact(const V3* p, const V3* cap) {
    const auto c = sensors(*p, *cap);
    return c.foot | (c.body << 1) | (c.head << 2);
}
int sizes(int which) { return which ? int(sizeof(Outcome)) : int(sizeof(Program)); }
}
