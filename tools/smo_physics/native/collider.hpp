#pragma once
// Mario's terrain response: PlayerCollider over KCL collision parts (SMO 1.3.0).
// Arrows (feet) and spheres (body, head) for the Normal and Mini shape sets.
// No allocation: usable in CUDA kernels. Meshes and grids are plain views.
#include "math.hpp"

namespace smo {
struct Prism {
    V3 base, n, e1, e2, e3;
    float height, thickness;
    V3 vertex[3];
    uint32_t face;
};

enum Region : uint8_t { None, Face, Edge1, Edge2, Edge3, Corner0, Corner1, Corner2 };

/// KCollisionServer::KCHitSphereForPlayer. Depth is along the face normal.
SMO_HD inline Region hitSphere(const Prism& t, V3 center, float r, float scale, float& depth) {
    const V3 u = center - t.base;
    const float a = dot(u, t.e1);
    if (r <= a) return None;
    const float b = dot(u, t.e2);
    if (r <= b) return None;
    const float c = dot(u, t.e3) - t.height;
    if (r <= c) return None;
    const float n = dot(u, t.n);
    depth = r - n;
    if (depth < 0) return None;
    // Order of the largest two edge distances decides edge against corner.
    int i, j;
    if (b < a) {
        if (a <= c) i = 2, j = a <= b ? 1 : 0;
        else i = 0, j = b <= c ? 2 : 1;
    } else if (c < b) {
        i = 1, j = c <= a ? 0 : 2;
    } else {
        i = 2, j = a <= b ? 1 : 0;
    }
    const float d[3] = {a, b, c};
    const V3 e[3] = {t.e1, t.e2, t.e3};
    if (d[i] <= 0) return t.thickness * scale < depth ? None : Face;
    const float q = dot(e[i], e[j]);
    const float rr = r * r;
    Region region;
    float square;
    if (d[j] < d[i] * q) {
        if (n < d[i]) return None;
        region = Region(Edge1 + i);
        square = rr - d[i] * d[i];
    } else {
        // Corner on edges p, s: p solves for s, whichever of them is larger.
        const int s = i + j == 1 ? 0 : i + j == 3 ? 1 : 2;
        const int p = i + j - s;
        const float k = (d[p] * q - d[s]) / (q * q - 1.f), h = d[p] - q * k;
        const V3 v = e[s] * k + e[p] * h;
        const float lateral = dot(v, v), far = std::sqrt(lateral);
        if (!(far < r) || far * 0.707106f > n) return None;
        region = i + j == 1 ? Corner0 : i + j == 3 ? Corner1 : Corner2;
        square = rr - lateral;
    }
    depth = std::sqrt(square) - n;
    return depth >= 0 ? region : None;
}

SMO_HD inline V3 contactPoint(const Prism& t, V3 center, Region region) {
    if (region >= Corner0) return t.vertex[region - Corner0];
    V3 p = center - t.n * dot(center - t.base, t.n);
    if (region != Face) {
        const V3 e = region == Edge1 ? t.e1 : region == Edge2 ? t.e2 : t.e3;
        p = p - e * dot(center - t.vertex[region == Edge3 ? 1 : 0], e);
    }
    return p;
}

/// KCollisionServer arrow test. One-sided, with 0.01 tolerance at the edges.
SMO_HD inline bool hitArrow(const Prism& t, V3 start, V3 d, float& rate) {
    const V3 u = start - t.base;
    const float above = dot(u, t.n);
    if (!(above > 0)) return false;
    const float down = dot(t.n, d);
    if (!(above + down <= 0)) return false;
    rate = above / -down;
    const V3 p = u + d * rate;
    return dot(p, t.e1) <= .01f && dot(p, t.e2) <= .01f && dot(p, t.e3) <= t.height + .01f;
}

class Kcl;  // kcl.hpp

/// An octree cell of the KCL file. A query box finds the cell's triangles if it touches it.
struct Leaf {
    V3 origin, lo, hi;  // of the inner model; bounds relative to it
    SMO_HD bool touches(V3 a, V3 b) const {
        return a.x - origin.x < hi.x && b.x - origin.x >= lo.x && a.y - origin.y < hi.y && b.y - origin.y >= lo.y &&
               a.z - origin.z < hi.z && b.z - origin.z >= lo.z;
    }
};
struct Entry { uint32_t prism, leaf; };

/// Can a sphere centre or an arrow inside the box touch the triangle? Spheres also hit the
/// extension of an edge past its ends, so the triangle's bounding box would be too small.
SMO_HD inline bool reachable(const Prism& t, V3 middle, V3 half, float r = 55) {
    const V3 u = middle - t.base;
    const auto range = [&](V3 n) { return std::fabs(n.x) * half.x + std::fabs(n.y) * half.y + std::fabs(n.z) * half.z + .1f; };
    if (std::fabs(dot(u, t.n)) > range(t.n)) return false;
    return dot(u, t.e1) < r + range(t.e1) && dot(u, t.e2) < r + range(t.e2) && dot(u, t.e3) - t.height < r + range(t.e3);
}

/// Triangles near each cell of a region, in the mesh's own space. Entries of one triangle
/// are adjacent. Size 0 means a single list for the whole mesh.
#ifndef SMO_GRID_WIDE  // larger for Mario upside down
#define SMO_GRID_WIDE 130
#define SMO_GRID_TALL 150
#define SMO_NEAR 80
#endif
struct Grid {
    static constexpr float cell = 64, wide = SMO_GRID_WIDE, tall = SMO_GRID_TALL;  // half sizes of the listed box
    V3 origin;
    int size[3] = {0, 0, 0};
    const uint32_t* start = nullptr;
    const Entry* items = nullptr;
    const Leaf* leaves = nullptr;

    /// Index of the list valid for a box, or -1.
    SMO_HD int find(V3 lo, V3 hi) const {
        int at[3];
        for (int i = 0; i < 3; ++i) {
            const float middle = (lo[i] + hi[i]) * .5f, reach = i == 1 ? tall : wide;
            at[i] = int(std::floor((middle - origin[i]) / cell));
            if (at[i] < 0 || at[i] >= size[i]) return -1;
            const float low = origin[i] + float(at[i]) * cell;
            if (lo[i] < low - reach || hi[i] > low + cell + reach) return -1;
        }
        return (at[2] * size[1] + at[1]) * size[0] + at[0];
    }
};

struct Mesh {
    const Prism* prisms = nullptr;
    float reach = 0;  // farthest vertex from the origin
    const Grid* grid = nullptr;
    const Kcl* kcl = nullptr;    // the game's octree, host only
};

/// One placed mesh. `move` once per frame, before the player.
struct Part {
    int mesh = 0;
    M34 world, inverse, before;  // before: inverse of the previous frame's matrix
    float shrink = 1, grow = 1;  // world to part length ratio and its reciprocal
    // An actor can mark its part as always moving. While it rests, carrying Mario is then
    // only a rounding error, but it still reaches the inertia of the next jump.
    bool dynamic = false, moving = false, active = true;

    SMO_HD void place(int index, const M34& matrix) {
        mesh = index;
        set(matrix);
        before = inverse;
        moving = dynamic;
    }
    SMO_HD void move(const M34& matrix) {
        const bool changed = !(matrix == world);
        moving = changed || dynamic;
        before = inverse;
        if (changed) set(matrix);
    }
    /// al::CollisionParts::calcForceMovePower
    SMO_HD V3 carry(V3 p) const { return world.apply(before.apply(p)) - p; }

private:
    SMO_HD void set(const M34& matrix) {
        world = matrix;
        inverse = world.inverse();
        const V3 s = inverse.scale();
        shrink = (s.x + s.y + s.z) / 3.f;
        grow = 1.f / shrink;
    }
};

/// Everything Mario can touch on one frame.
struct Surroundings {
    const Mesh* meshes = nullptr;
    const Part* parts = nullptr;
    int count = 0;
};

struct Hit {
    int part = -1;  // index in the frame's part list
    V3 normal, point, center, reaction;
    float depth = -99999;
    int shape = 0;
    Region region = Face;
};

struct Shapes {
    struct Arrow { V3 start, vector; float margin; };
    struct Sphere { V3 center; float radius; bool support; float supportRadius; };
    Arrow arrows[3];
    Sphere spheres[2];
    int arrowCount = 0, sphereCount = 0;
    float supportHeight = 25;
    float boundRadius = 0;
    float step = 30;

    static Shapes make(bool mini) {
        Shapes s;
        for (int i = 0; i < 3; ++i) {
            const float half = float(i) * 120.f * kRad * .5f, c = cosf_(half), k = sinf_(half);
            const float x = k * 30.f, z = c * 30.f;
            s.arrows[s.arrowCount++] = {{k * z + c * x, 40.f, c * z - k * x}, {0, -60, 0}, 20};
        }
        s.spheres[s.sphereCount++] = {{0, mini ? 55.f : 65.f, 0}, 55, true, 14.5f};
        if (!mini) s.spheres[s.sphereCount++] = {{0, 105, 0}, 55, false, 0};
        s.bound();
        return s;
    }

    /// PlayerColliderHackCap: Cappy in flight.
    static Shapes cappy() {
        Shapes s;
        s.spheres[s.sphereCount++] = {{0, 10, 0}, 60, false, 0};
        s.step = 60;  // the 30 above comes from Mario's arrows. Measured: a sweep strides 35, not 30
        s.bound();
        return s;
    }

private:
    /// CollisionShapeKeeper::updateShape: the radius only enters through rounding.
    void bound() {
        V3 at;
        const auto add = [&](V3 c, float r, bool first) {
            if (first) { at = c; boundRadius = r; return; }
            V3 off = c - at;
            const float d = length(off);
            if (nearZero(d)) { boundRadius = most(boundRadius, r); return; }
            if (!(r + d > boundRadius)) return;
            normalize(off);
            const V3 back = at - off * boundRadius, full = off * r + c - back;
            at = back + full * .5f;
            boundRadius = length(full) * .5f;
        };
        for (int i = 0; i < arrowCount; ++i) add(arrows[i].start + arrows[i].vector * .5f, length(arrows[i].vector) * .5f, i == 0);
        for (int i = 0; i < sphereCount; ++i) add(spheres[i].center, spheres[i].radius, !arrowCount && i == 0);
    }
};

/// What PlayerCollider remembers between frames. Cheap to copy for a search.
struct Body {
    struct Side { int part = -1; float depth = -99999; V3 normal; };
    V3 position;
    Quat pose;
    Side ground, wall, ceiling;
    V3 groundNormal{0, 1, 0};  // mean of the feet, used by rs::isOnGround
    V3 groundPoint;            // mean of the feet, where a moving part carries Mario
    V3 wallPoint;              // where the wall was touched
    int grounded = 0;          // frames in a row with ground contact
    bool wallFace = false;     // a sphere touched the inside of a wall triangle
    float size = 0;            // bounding radius of the shapes last used, 0 at first

    SMO_HD bool onGround(V3 velocity) const {
        if (ground.depth < 0) return false;
        tryNormalize(velocity);
        const float d = dot(velocity, groundNormal);
        return d <= 0 || nearZero(d);
    }
};

enum class Status : uint8_t { Fine, Outside, Full };

/// Scratch space for collide(). One per thread.
class Collider {
public:
    int sweeps = 0;
    Status status = Status::Fine;  // sticky: anything else invalidates the trajectory
    bool settle = false;           // sweep once at the start position first
    float depth = 0;               // also gather floors this far under the feet, for below()
    float girth = 0;               // of the largest sphere beyond Mario's 55
    bool octree = false;           // host only: ask the game's octree on every step instead

    /// PlayerCollider::collide. Moves body.position. Velocity is the caller's.
    SMO_HD void collide(Body& body, Surroundings around, const Shapes& shapes, V3 from, Quat end, V3 move) {
        around_ = around;
        shapes_ = &shapes;
        flags_ = 0;
        sweeps = 0;
        V3 at = body.position;
        Quat q = body.pose;
        V3 carried;
        if (body.ground.depth >= 0 && body.ground.part >= 0 && around.parts[body.ground.part].moving) {
            carried = around.parts[body.ground.part].carry(from);
            if (dot(body.ground.normal, carried) > 0) carried = verticalize(body.ground.normal, carried);
        }
        const V3 target = from + carried, first = target - body.position;
        // Rolling uses smaller shapes. They grow or shrink in a sweep of their own.
        float size = body.size > 0 ? body.size : shapes.boundRadius;
        const bool shifted = !nearZero(first) || !nearZero(size - shapes.boundRadius) || settle;
        body.size = shapes.boundRadius;
        ground = wall = ceiling = Hit();
        body.ground = body.wall = body.ceiling = Body::Side();
        if (!octree && !gather(at, shifted ? target : at, move, q, end) && !shifted) {
            // Nothing in reach: the result of an uninterrupted sweep.
            at = (at + move - at) + at;
        } else {
            for (Leg& leg : legs_) leg = Leg();
            if (shifted) sweep(at, q, size, target, end, first, least(35.f, shapes.step * .99f), false);
            sweep(at, q, size, at + move, end, move, least(35.f, shapes.step), shifted);
            body.ground = {ground.part, ground.depth, ground.normal};
            body.wall = {wall.part, wall.depth, wall.normal};
            body.ceiling = {ceiling.part, ceiling.depth, ceiling.normal};
            if (ground.depth >= 0) body.groundNormal = groundNormal, body.groundPoint = groundPoint;
        }
        body.grounded = body.ground.depth >= 0 ? body.grounded + 1 : 0;
        body.wallFace = body.wall.depth >= 0 && wall.region == Face;
        if (body.wall.depth >= 0) body.wallPoint = wall.point;
        body.position = from + (at - from);
        body.pose = end;
    }

    /// First triangle under a point, asking the triangles kept by the last collide().
    SMO_HD bool below(Surroundings around, V3 from, float length, V3& normal) const {
        return arrow(around, from, {0, -length, 0}, normal);
    }

    /// First triangle on the way along a vector. Without the octree only those kept by the last collide().
    /// at: how far along it was, 0 to 1.
    SMO_HD bool arrow(Surroundings around, V3 from, V3 along, V3& normal, float* at = nullptr) const {
        float best = 2;
        for (int i = 0; i < around.count; ++i) {
            const Part& part = around.parts[i];
            if (!part.active) continue;
            const V3 a = part.inverse.apply(from), d = part.inverse.rotate(along);
            const auto test = [&](const Prism& t) {
                float rate;
                if (hitArrow(t, a, d, rate) && rate < best) best = rate, normal = part.world.rotate(t.n);
            };
#ifndef SMO_NO_OCTREE
            if (octree) {
                V3 lo, hi;
                for (int k = 0; k < 3; ++k) lo[k] = least(a[k], a[k] + d[k]), hi[k] = most(a[k], a[k] + d[k]);
                search(part, lo, hi, test);
                continue;
            }
#endif
            for (const Near& n : near_) if (n.part == i) test(*n.prism);
        }
        if (best > 1) return false;
        normalize(normal);
        if (at) *at = best;
        return true;
    }

private:
    static constexpr int kNear = SMO_NEAR, kArrows = 8, kSupports = 12, kSpheres = 16;
    template <class T, int N> struct List {
        T data[N];
        int count = 0;
        SMO_HD const T* begin() const { return data; }
        SMO_HD const T* end() const { return data + count; }
        SMO_HD bool push(const T& v) { return count < N ? data[count++] = v, true : false; }
    };

    Hit ground, wall, ceiling;
    V3 groundPoint, groundNormal;

    /// Triangles that a shape could reach this frame. The game asks the octree again for
    /// every shape and step; only the cost differs.
    struct Near {
        const Prism* prism;
        const Leaf* leaves;
        const Entry* cells;  // where the octree lists the triangle
        int count, part;
        SMO_HD bool listed(V3 lo, V3 hi) const {
            for (int i = 0; i < count; ++i) if (leaves[cells[i].leaf].touches(lo, hi)) return true;
            return false;
        }
    };
    List<Near, kNear> near_;

    SMO_HD bool gather(V3 a, V3 carried, V3 move, Quat q0, Quat q1) {
        const auto lean = [](Quat q) {  // horizontal size of the up axis, rounded up
            const float h = q.x * q.x + q.z * q.z;
            return std::sqrt(most(0.f, h * (1 - h))) * 2 + .01f;
        };
        // Upside down, or on the way there, the shapes may reach anywhere around the feet.
        const bool over = most(q0.x * q0.x + q0.z * q0.z, q1.x * q1.x + q1.z * q1.z) > .5f;
        const float tilt = over ? 1.f : most(lean(q0), lean(q1));
        const float wide = 56 + 105 * tilt + girth, low = over ? 161.f : 21 + 30 * tilt + girth * 5;
        const V3 b = carried + move;
        V3 lo, hi;
        for (int i = 0; i < 3; ++i)
            lo[i] = least(least(a[i], carried[i]), b[i]) - wide, hi[i] = most(most(a[i], carried[i]), b[i]) + wide;
        lo.y += wide - most(low, depth), hi.y += 161 - wide;
        const V3 middle = (lo + hi) * .5f, half = (hi - lo) * .5f;
        near_.count = 0;
        for (int i = 0; i < around_.count; ++i) {
            const Part& part = around_.parts[i];
            if (!part.active) continue;
            const Mesh& mesh = around_.meshes[part.mesh];
            const Grid& grid = *mesh.grid;
            int cell = 0;
            if (!grid.size[0]) {
                const float size = mesh.reach * most(1.f, 1.8f / part.shrink) + 50;
                const V3 d = middle - V3{part.world.m[0][3], part.world.m[1][3], part.world.m[2][3]};
                if (std::fabs(d.x) > half.x + size || std::fabs(d.y) > half.y + size || std::fabs(d.z) > half.z + size) continue;
            }
            V3 l, h;
            const auto cover = [&](const M34& inverse, bool more) {
                const V3 c = inverse.apply(middle);
                for (int k = 0; k < 3; ++k) {
                    const auto& m = inverse.m[k];
                    const float r = std::fabs(m[0]) * half.x + std::fabs(m[1]) * half.y + std::fabs(m[2]) * half.z + .1f;
                    l[k] = more ? least(l[k], c[k] - r) : c[k] - r;
                    h[k] = more ? most(h[k], c[k] + r) : c[k] + r;
                }
            };
            cover(part.inverse, false);
            if (part.moving) cover(part.before, true);
            const V3 center = (l + h) * .5f, reach = (h - l) * .5f;
            if (grid.size[0] && (cell = grid.find(l, h)) < 0) {
                status = Status::Outside;
                continue;
            }
            for (uint32_t k = grid.start[cell], last = grid.start[cell + 1], next; k < last; k = next) {
                const Entry* first = grid.items + k;
                for (next = k + 1; next < last && grid.items[next].prism == first->prism;) ++next;
                const Near item{mesh.prisms + first->prism, grid.leaves, first, int(next - k), i};
                if (!reachable(*item.prism, center, reach, (55 + girth) * part.shrink) || !item.listed(l, h)) continue;
                if (!near_.push(item)) status = Status::Full;
            }
        }
        return near_.count > 0;
    }

    enum : uint32_t { FaceGround = 1, FaceWall = 2, FaceCeiling = 4, ArrowGround = 0x40 };
    struct Leg { float depth = -99999, margin = 0; V3 point, normal; };
    struct Range {
        V3 lo, hi;
        SMO_HD void add(V3 v) {
            for (int i = 0; i < 3; ++i) lo[i] = least(lo[i], v[i]), hi[i] = most(hi[i], v[i]);
        }
    };
    enum Kind { Ground, Wall, Ceiling };

    Surroundings around_;
    const Shapes* shapes_ = nullptr;
    uint32_t flags_ = 0;
    Leg legs_[3];
    List<Hit, kArrows> arrows_;
    List<Hit, kSupports> supports_;
    List<Hit, kSpheres> spheres_;

    struct Walk {  // al::SpherePoseInterpolator / al::SphereInterpolator
        V3 start, move;
        Quat q0, q1;
        float step, at = 0, last = 0, r0, r1;
        SMO_HD Walk(V3 a, V3 b, float from, float to, float stride, Quat qa = {}, Quat qb = {})
            : start(a), move(b - a), q0(qa), q1(qb), r0(from), r1(to) {
            const float n = length(move) + to - from;
            step = n <= 0 ? 1.f : stride / n;
        }
        SMO_HD void next() { last = at; at = least(1.f, step + at); }
        SMO_HD bool done() const { return last == 1.f && at == 1.f; }
        SMO_HD V3 point() const { return move * at + start; }
        SMO_HD V3 left() const { return move * (1.f - at); }
        SMO_HD float size() const { return r0 + (r1 - r0) * at; }
        SMO_HD float scale() const { return r0 == r1 ? 1.f : most(0.f, least(1.f, size() / r1)); }
        SMO_HD Quat pose() const {
            Quat q = slerp(q0, q1, at);
            const float n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
            if (n > 0) {
                const float k = 1.f / n;
                q = {k * q.x, k * q.y, k * q.z, k * q.w};
            }
            return q;
        }
    };

    SMO_HD static Kind classify(V3 n) {
        constexpr float limit = 0.342020153f;  // cosf(70 degrees)
        const float c = -n.y;
        if (c < 0 && std::fabs(c) >= limit) return Ground;
        return std::fabs(c) < limit ? Wall : Ceiling;
    }

    /// CollisionMultiShape::check
    SMO_HD bool check(const M34& pose, V3 left, float scale) {
        scale_ = scale;
        for (int i = 0; i < shapes_->arrowCount; ++i) vectors_[i] = pose.rotate(shapes_->arrows[i].vector * scale);
        up_ = pose.rotate({0, 1, 0});
        ++sweeps;
        arrows_.count = supports_.count = spheres_.count = 0;
        const int legs = shapes_->arrowCount, all = legs + shapes_->sphereCount;
        for (int index = 0; index < around_.count; ++index) {
            const Part& part = around_.parts[index];
            if (!part.active) continue;
            for (int i = 0; i < all; ++i) {
                const bool arrow = i < legs;
                V3 center, start, vector;
                float radius;
                if (arrow) {
                    const auto& a = shapes_->arrows[i];
                    start = pose.apply(a.start * scale);
                    vector = vectors_[i];
                    center = pose.apply((a.start + a.vector * .5f) * scale);
                    radius = 30 * scale;
                } else {
                    const auto& s = shapes_->spheres[i - legs];
                    center = pose.apply(s.center * scale);
                    radius = s.radius * scale;
                }
                if (!part.moving) {
                    shape(index, i, arrow, center, start, vector, radius, {}, {});
                    continue;
                }
                // The part's motion is applied to the shape, seen from the part.
                const V3 a = part.before.apply(center), b = part.inverse.apply(center);
                const V3 approach = part.world.rotate(b - a) + left;
                Walk walk(a, b, radius, radius, least(35.f, radius * .99f));
                for (; !walk.done(); walk.next())
                    shape(index, i, arrow, center, start, vector, radius, walk.left() * -1.f,
                          walk.at >= 1.f ? V3{} : approach);
            }
        }
        return arrows_.count || spheres_.count;
    }

    SMO_HD void shape(int owner, int index, bool arrow, V3 center, V3 start, V3 vector, float radius,
               V3 shift, V3 approach) {
        const Part& part = around_.parts[owner];
        const float r = radius * part.shrink;
        const V3 local = part.inverse.apply(center) + shift;
        const V3 reach{r, r, r};
        const V3 from = arrow ? part.inverse.apply(start) + shift : V3{};
        const V3 along = arrow ? part.inverse.rotate(vector) : V3{};
        const V3 lo = local - reach, hi = local + reach;
        const auto test = [&](const Prism& t, const Near* near) {
            Hit hit;
            float depth = 0;
            if (arrow) {
                if (!hitArrow(t, from, along, depth)) return;
            } else {
                hit.region = hitSphere(t, local, r, part.shrink, depth);
                if (!hit.region) return;
            }
            if (near && !near->listed(lo, hi)) return;
            hit.normal = part.world.rotate(t.n);
            normalize(hit.normal);
            if (part.moving) {
                if (!nearZero(approach) && dot(hit.normal, approach) > 0) return;
                hit.reaction = parallelize(hit.normal, part.world.rotate(shift));
            }
            hit.part = owner;
            hit.shape = index;
            if (arrow) {
                hit.point = part.world.apply(from + along * depth);
                hit.depth = (1.f - depth) * length(vector);
                if (!(hit.depth < shapes_->arrows[index].margin ? supports_.push(hit) : arrows_.push(hit)))
                    status = Status::Full;
            } else {
                hit.point = part.world.apply(contactPoint(t, local, hit.region));
                hit.center = part.world.apply(local);
                hit.depth = part.grow * depth;
                if (!spheres_.push(hit)) status = Status::Full;
            }
        };
#ifndef SMO_NO_OCTREE
        if (octree) return search(part, lo, hi, [&](const Prism& t) { test(t, nullptr); });
#endif
        for (const Near& n : near_) if (n.part == owner) test(*n.prism, &n);
    }

    SMO_HD bool find(Walk& walk, V3 (&held)[2]) {
        for (; !walk.done(); walk.next()) {
            held[0] = walk.point();
            if (check(toMatrix(walk.pose(), held[0]), walk.left(), walk.scale())) return true;
        }
        return false;
    }

    /// PlayerCollider::moveCollide
    SMO_HD void sweep(V3& at, Quat& q, float& size, V3 target, Quat end, V3 request, float stride, bool skip) {
        const float radius = shapes_->boundRadius;
        Walk walk(at, target, size, radius, stride, q, end);
        if (skip) walk.next();
        V3 held[2], last, budget;
        for (int count = 0;; ++count) {
            const bool hit = find(walk, held);
            at = walk.point();
            q = walk.pose();
            size = walk.size();
            if (!hit || count > 100) return;
            V3 left = walk.left(), push, fixed;
            resolve(push, fixed, budget);
            at = at + push;
            if (walk.at >= 1.f) return;
            V3 axis;
            if (!nearZero(push, 1e-7f)) {
                const float n = length(push);
                axis = push * (1.f / n);
                const float along = dot(axis, left);
                left = left - axis * (along >= 0 ? least(n, along) : along);
            }
            const float forward = dot(request, left);
            if (forward < 0 && !nearZero(forward)) return;
            if (nearZero(left) && dot(last, axis) < 0) return;
            const V3 origin = at - push;
            walk = Walk(origin, at + left, size, radius, stride, q, end);
            walk.next();
            budget = at - push - walk.point() + fixed;
            last = axis;
        }
    }

    SMO_HD void note(V3 push, V3 normal) {  // directions in which fixed terrain pushes
        V3 v = push;
        if (nearZero(v)) {
            v = normal;
            for (int i = 0; i < 3; ++i) if (nearZero(v[i], .05f)) v[i] = 0;
            normalize(v);
        } else {
            const float n = length(v);
            for (int i = 0; i < 3; ++i) if (nearZero(v[i] / n, .05f)) v[i] = 0;
        }
        for (int i = 0; i < 3; ++i)
            if (!nearZero(v[i])) flags_ |= (v[i] > 0 ? 0x80u : 0x100u) << 2 * i;
    }

    SMO_HD static void addMoving(Range& range, V3 push, V3 reaction) {
        const float n = length(push);
        V3 axis = push;
        if (!nearZero(push)) {
            normalize(axis);
            const float along = dot(axis, reaction);
            if (along < 0) {
                range.add(axis * most(0.f, along + n));
                return;
            }
        }
        range.add(push);
        range.add(reaction);
    }

    SMO_HD static void keep(Hit& best, const Hit& hit) { if (best.depth < hit.depth) best = hit; }

    SMO_HD void average() {  // calcGroundArrowAverage
        const auto note = [&](const Hit& hit) {
            Leg& leg = legs_[hit.shape];
            if (classify(hit.normal) == Ground && leg.depth < hit.depth)
                leg = {hit.depth, shapes_->arrows[hit.shape].margin, hit.point, hit.normal};
        };
        for (const Hit& hit : arrows_) note(hit);
        for (const Hit& hit : supports_) note(hit);
        const auto same = [](V3 a, V3 b) {
            const V3 c = cross(a, b);
            return dot(a, b) >= 0 && std::fabs(c.x) <= .01f && std::fabs(c.y) <= .01f && std::fabs(c.z) <= .01f;
        };
        V3 point, normal;
        int points = 0, normals = 0;
        for (int i = 0; i < 3; ++i) {
            if (legs_[i].depth < 0) continue;
            if (legs_[i].margin <= legs_[i].depth) point = point + legs_[i].point, ++points;
            bool repeated = false;
            for (int j = 0; j < i; ++j)
                repeated |= legs_[j].depth >= 0 && same(legs_[i].normal, legs_[j].normal);
            if (!repeated) normal = normal + legs_[i].normal, ++normals;
        }
        hasPoint_ = points;
        hasNormal_ = normals;
        groundPoint = points ? point * (1.f / float(points)) : V3{};
        groundNormal = normals ? normal * (1.f / float(normals)) : V3{};
        if (normals) normalize(groundNormal);
    }
    bool hasPoint_ = false, hasNormal_ = false;

    SMO_HD void resolveArrow(const Hit& hit, Range& fixed, Range& moving) {
        if (!(flags_ & ArrowGround) || classify(hit.normal) != Ground) return;
        const auto& arrow = shapes_->arrows[hit.shape];
        V3 d = vectors_[hit.shape];
        tryNormalize(d);
        const float depth = most(0.f, hit.depth - arrow.margin);
        const V3 n = groundNormal;
        const V3 push = n * (d.x * -depth * n.x - d.y * depth * n.y - d.z * depth * n.z);
        if (around_.parts[hit.part].moving) {
            addMoving(moving, push, hit.reaction);
        } else {
            fixed.add(push);
            note(push, n);
        }
        keep(ground, hit);
    }

    SMO_HD void resolveSphere(const Hit& hit, Range& fixed, Range& moving) {
        const auto& sphere = shapes_->spheres[hit.shape - shapes_->arrowCount];
        const Kind kind = classify(hit.normal);
        const bool face = hit.region == Face;
        V3 push = hit.normal * hit.depth, normal = hit.normal;
        bool rim = false;
        if (kind == Ground) {
            rim = shapes_->arrowCount && (!sphere.support || length(verticalize(up_, hit.point - hit.center)) >= sphere.supportRadius * scale_);
            if (rim && sphere.support && flags_ & ArrowGround) {
                // Close enough to the height of the feet to stand on.
                const V3 d = hit.point - groundPoint;
                const float below = shapes_->supportHeight + (0.f * d.x + -1.f * d.y + 0.f * d.z);
                rim = below < 0 && !nearZero(below);
            }
            if (rim) {
                // Beside the feet: slide off horizontally instead of standing.
                if (flags_ & ArrowGround && dot(hit.point - groundPoint, groundNormal) < 2.5f) return;
                V3 d = hit.center - hit.point;
                if (!tryNormalize(d)) return;
                push = verticalize({0, -1, 0}, d * dot(push, d));
                normal = push;
                if (!tryNormalize(normal)) return;
            }
        } else {
            if (kind == Wall && !face && backed(hit)) return;
            if (!(flags_ & (kind == Wall ? FaceWall : FaceCeiling)) && !face) {
                V3 d = hit.center - hit.point;
                tryNormalize(d);
                push = d * dot(push, d);
                if (kind == Wall) push = verticalize({0, -1, 0}, push);
            }
        }
        if (around_.parts[hit.part].moving) {
            addMoving(moving, push, hit.reaction);
        } else {
            fixed.add(push);
            note(push, normal);
        }
        if (!rim) keep(kind == Ground ? ground : kind == Wall ? wall : ceiling, hit);
    }

#ifndef SMO_NO_OCTREE
    template <class F> void search(const Part& part, V3 lo, V3 hi, F&& visit) const;  // kcl.hpp
#endif

    /// An edge covered by a flush, opposite face is not a wall.
    SMO_HD bool backed(const Hit& hit) const {
        const V3 start = hit.point - hit.normal, d = hit.normal + hit.normal;
        float best = 2;
        V3 normal;
        for (int i = 0; i < around_.count; ++i) {
            const Part& part = around_.parts[i];
            if (!part.active) continue;
            const V3 a = part.inverse.apply(start), v = part.inverse.rotate(d), b = a + v;
            V3 lo, hi;
            for (int k = 0; k < 3; ++k) lo[k] = least(a[k], b[k]), hi[k] = most(a[k], b[k]);
            const auto test = [&](const Prism& t, const Near* near) {
                float rate;
                if (hitArrow(t, a, v, rate) && rate < best && (!near || near->listed(lo, hi)))
                    best = rate, normal = part.world.rotate(t.n);
            };
#ifndef SMO_NO_OCTREE
            if (octree) {
                search(part, lo, hi, [&](const Prism& t) { test(t, nullptr); });
                continue;
            }
#endif
            for (const Near& n : near_) if (n.part == i) test(*n.prism, &n);
        }
        if (best > 1) return false;
        normalize(normal);
        const V3 c = cross(normal, hit.normal);
        return dot(normal, hit.normal) < 0 && std::fabs(c.x) <= .01f && std::fabs(c.y) <= .01f && std::fabs(c.z) <= .01f;
    }

    /// PlayerCollider::calcResultVec
    SMO_HD void resolve(V3& push, V3& fixedSum, V3 budget) {
        const uint32_t before = flags_;
        flags_ = 0;
        for (const Hit& hit : arrows_)
            if (classify(hit.normal) == Ground) flags_ |= ArrowGround;
        for (const Hit& hit : spheres_)
            if (hit.region == Face) flags_ |= FaceGround << classify(hit.normal);
        average();
        Range fixed, moving;
        for (const Hit& hit : arrows_) resolveArrow(hit, fixed, moving);
        for (const Hit& hit : spheres_) resolveSphere(hit, fixed, moving);
        if (ground.depth >= 0) {
            if (!hasPoint_) groundPoint = ground.point;
            if (!hasNormal_) groundNormal = ground.normal;
        }
        fixedSum = fixed.lo + fixed.hi;
        for (int i = 0; i < 3; ++i) {
            const uint32_t plus = 0x80u << 2 * i, minus = 0x100u << 2 * i;
            float v = least(fixed.lo[i], moving.lo[i]) + most(fixed.hi[i], moving.hi[i]);
            // Fixed terrain wins when a moving part pushes Mario back into it.
            if ((v > 0 && flags_ & minus) || (v < 0 && flags_ & plus)) v = fixedSum[i];
            const float cap = budget[i];
            if (before & minus) {
                if (v > 0 && cap < v && (cap >= 0 || nearZero(cap))) v = flags_ & plus ? (cap + v) * .5f : cap;
            } else if (before & plus && v < 0 && v < cap && (cap <= 0 || nearZero(cap))) {
                v = flags_ & minus ? (cap + v) * .5f : cap;
            }
            push[i] = v;
        }
    }

    V3 vectors_[3], up_;
    float scale_ = 1;
};
}  // namespace smo
