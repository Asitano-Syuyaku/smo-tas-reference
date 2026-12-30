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

/// Hot collision geometry of a Prism packed into a single 64-byte cache line.
struct alignas(64) PrismHot {
    V3 base, n, e1, e2, e3;
    float height;
};

enum Region : uint8_t { None, Face, Edge1, Edge2, Edge3, Corner0, Corner1, Corner2 };

/// KCollisionServer::KCHitSphereForPlayer. Depth is along the face normal.
template <class P>
SMO_HD inline Region hitSphereHot(const P& t, float thickness, V3 center, float r, float scale, float& depth) {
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
    if (d[i] <= 0) return thickness * scale < depth ? None : Face;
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

SMO_HD inline Region hitSphere(const Prism& t, V3 center, float r, float scale, float& depth) {
    return hitSphereHot(t, t.thickness, center, r, scale, depth);
}

SMO_HD inline Region hitSphereTail(const PrismHot& t, const Prism* full, uint32_t idx, float a, float b, float c, float n,
                                   float r, float scale, float& depth) {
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
    if (d[i] <= 0) return full[idx].thickness * scale < depth ? None : Face;
    const float q = dot(e[i], e[j]);
    const float rr = r * r;
    Region region;
    float square;
    if (d[j] < d[i] * q) {
        if (n < d[i]) return None;
        region = Region(Edge1 + i);
        square = rr - d[i] * d[i];
    } else {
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

SMO_HD SMO_INLINE Region hitSphereFast(const PrismHot& t, const Prism* full, uint32_t idx, V3 center, float r, float scale, float& depth) {
    const V3 u = center - t.base;
    const float n = dot(u, t.n);
    depth = r - n;
    if (depth < 0) return None;
    const float a = dot(u, t.e1);
    if (r <= a) return None;
    const float b = dot(u, t.e2);
    if (r <= b) return None;
    const float c = dot(u, t.e3) - t.height;
    if (r <= c) return None;
    return hitSphereTail(t, full, idx, a, b, c, n, r, scale, depth);
}

SMO_HD inline Region hitSphereIndexed(const PrismHot* hot, const Prism* full, uint32_t idx, V3 center, float r, float scale, float& depth) {
    return hitSphereFast(hot[idx], full, idx, center, r, scale, depth);
}

/// Sphere test for CapTerrain corner check (only cares about result > Face, so never reads thickness).
SMO_HD inline bool hitSphereEdgeOrCorner(const PrismHot& t, V3 center, float r) {
    const V3 u = center - t.base;
    const float n = dot(u, t.n);
    if (r - n < 0) return false;
    const float a = dot(u, t.e1);
    if (r <= a) return false;
    const float b = dot(u, t.e2);
    if (r <= b) return false;
    const float c = dot(u, t.e3) - t.height;
    if (r <= c) return false;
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
    if (d[i] <= 0) return false;
    const V3 e[3] = {t.e1, t.e2, t.e3};
    const float q = dot(e[i], e[j]);
    const float rr = r * r;
    float square;
    if (d[j] < d[i] * q) {
        if (n < d[i]) return false;
        square = rr - d[i] * d[i];
    } else {
        const int s = i + j == 1 ? 0 : i + j == 3 ? 1 : 2;
        const int p = i + j - s;
        const float k = (d[p] * q - d[s]) / (q * q - 1.f), h = d[p] - q * k;
        const V3 v = e[s] * k + e[p] * h;
        const float lateral = dot(v, v), far = std::sqrt(lateral);
        if (!(far < r) || far * 0.707106f > n) return false;
        square = rr - lateral;
    }
    return std::sqrt(square) - n >= 0;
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
template <class P>
SMO_HD inline bool hitArrow(const P& t, V3 start, V3 d, float& rate) {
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
    SMO_HD SMO_INLINE bool touches(V3 a, V3 b) const {
        return (a.x - origin.x < hi.x) & (b.x - origin.x >= lo.x) &
               (a.y - origin.y < hi.y) & (b.y - origin.y >= lo.y) &
               (a.z - origin.z < hi.z) & (b.z - origin.z >= lo.z);
    }
};
struct LeafBox {
    V3 lo, hi;
    SMO_HD SMO_INLINE bool touchesLocal(V3 al, V3 bl) const {
        return (al.x < hi.x) & (bl.x >= lo.x) & (al.y < hi.y) & (bl.y >= lo.y) & (al.z < hi.z) & (bl.z >= lo.z);
    }
};
struct Entry { uint32_t prism, leaf; };

/// One unique triangle in a grid cell, with packed leaf-list descriptor.
/// pack = (cnt << 25) | idx:
///   cnt == 1: single leaf directly at grid.leaves[idx] (idx < 2^25)
///   cnt >= 2: cnt leaves in grid.leafPool16/32 starting at idx
///   cnt == 0: overflow descriptor at grid.overflowSpans[idx] (handles cnt >= 128 or idx >= 2^25)
struct Run { uint32_t prism, pack; };
struct LeafSpan { uint32_t first, count; };

/// Can a sphere centre or an arrow inside the box touch the triangle? Spheres also hit the
/// extension of an edge past its ends, so the triangle's bounding box would be too small.
template <class P>
SMO_HD SMO_INLINE bool reachable(const P& t, V3 middle, V3 half, float r = 55) {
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
#endif
// Clouds that Cappy can call up, and room for the contacts on one. Only for courses with clouds in a search.
#if !defined(SMO_CLOUDS) && !defined(SMO_NO_OCTREE)
#define SMO_CLOUDS 3
#endif
#ifndef SMO_NEAR
#ifdef SMO_CLOUDS
#define SMO_NEAR 256
#else
#define SMO_NEAR 80
#endif
#endif
struct Grid {
    static constexpr float cell = 64, wide = SMO_GRID_WIDE, tall = SMO_GRID_TALL;  // half sizes of the listed box
    static constexpr float innerWide = 115, innerTall = 185, innerMaxR = 80.5f;
    V3 origin;
    int size[3] = {0, 0, 0};
    const uint32_t* start = nullptr;
    const Entry* items = nullptr;
    const Leaf* leaves = nullptr;
    const Run* runs = nullptr;
    const uint32_t* innerStart = nullptr;
    const Run* innerRuns = nullptr;
    const LeafSpan* overflowSpans = nullptr;
    const uint16_t* leafPool16 = nullptr;
    const uint32_t* leafPool32 = nullptr;
    const LeafBox* leafBoxes = nullptr;
    V3 leafOrigin{};
    bool singleOrigin = false;
    bool uniformRunOrigins = false;

    // Unbounded meshes keep their original whole-mesh list as a fallback. Only the
    // optional inner list has cells for them. Keep size[0] == 0 for the tree code.
    struct Tiles {
        static constexpr float width = 256;
        V3 origin;
        int size[3]{};
        LeafBox bounds;
    } tiles;

    /// Region: -1 means outside the model. Local tile: fall back to the complete list.
    template<bool local = false>
    SMO_HD SMO_INLINE int findInner(V3 lo, V3 hi, bool& inner) const {
        inner = false;
        constexpr float side = local ? Tiles::width : cell;
        const V3 base = local ? tiles.origin : origin;
        const int* dims = local ? tiles.size : size;
        int at[3];
        bool ok = innerRuns != nullptr;
        for (int i = 0; i < 3; ++i) {
            const float middle = (lo[i] + hi[i]) * .5f, reach = i == 1 ? tall : wide;
            at[i] = int(std::floor((middle - base[i]) / side));
            if (at[i] < 0 || at[i] >= dims[i]) return -1;
            const float low = base[i] + float(at[i]) * side;
            if (lo[i] < low - reach || hi[i] > low + side + reach) return -1;
            const float inReach = i == 1 ? innerTall : innerWide;
            if (lo[i] < low - inReach || hi[i] > low + side + inReach) ok = false;
        }
        inner = ok;
        return (at[2] * dims[1] + at[1]) * dims[0] + at[0];
    }

    SMO_HD int find(V3 lo, V3 hi) const {
        bool inner;
        return findInner(lo,hi,inner);
    }

    /// Cold path for overflow spans (cnt >= 127 or pool offset >= 2^25) or >65535 leaves.
    SMO_HD bool packListedSlow(uint32_t pack, V3 lo, V3 hi) const {
        uint32_t cnt = pack >> 25;
        uint32_t idx = pack & 0x01ffffffu;
        if (cnt == 0) {
            const LeafSpan sp = overflowSpans[idx];
            idx = sp.first;
            cnt = sp.count;
        }
        if (leafPool16) {
            const uint16_t* pool = leafPool16 + idx;
            for (uint32_t i = 0; i < cnt; ++i)
                if (leaves[pool[i]].touches(lo, hi)) return true;
        } else {
            const uint32_t* pool = leafPool32 + idx;
            for (uint32_t i = 0; i < cnt; ++i)
                if (leaves[pool[i]].touches(lo, hi)) return true;
        }
        return false;
    }

    /// Fast path when singleOrigin is true and al = lo - leafOrigin, bl = hi - leafOrigin are precomputed.
    SMO_HD SMO_INLINE bool packListedLocal(uint32_t pack, V3 al, V3 bl, V3 lo, V3 hi) const {
        const uint32_t cnt = pack >> 25;
        const uint32_t idx = pack & 0x01ffffffu;
        if (cnt == 1) return leafBoxes[idx].touchesLocal(al, bl);
        if (cnt == 0 || !leafPool16) return packListedSlow(pack, lo, hi);
        const uint16_t* pool = leafPool16 + idx;
        for (uint32_t i = 0; i < cnt; ++i)
            if (leafBoxes[pool[i]].touchesLocal(al, bl)) return true;
        return false;
    }

    /// Exact leaf-list overlap test for a packed Run descriptor.
    SMO_HD SMO_INLINE bool packListed(uint32_t pack, V3 lo, V3 hi) const {
        const uint32_t cnt = pack >> 25;
        const uint32_t idx = pack & 0x01ffffffu;
        if (cnt == 1) return leaves[idx].touches(lo, hi);
        if (cnt == 0 || !leafPool16) return packListedSlow(pack, lo, hi);
        const uint16_t* pool = leafPool16 + idx;
        if (uniformRunOrigins) {
            const V3 o = leaves[pool[0]].origin;
            const V3 al = lo - o, bl = hi - o;
            for (uint32_t i = 0; i < cnt; ++i)
                if (leafBoxes[pool[i]].touchesLocal(al, bl)) return true;
            return false;
        }
        for (uint32_t i = 0; i < cnt; ++i)
            if (leaves[pool[i]].touches(lo, hi)) return true;
        return false;
    }
};

struct BvhNode {
    V3 lo, hi;
    uint32_t left, right;  // leaf if left & 0x80000000u: start = left & 0x7fffffffu, count = right
};

struct CapBvh {
    const BvhNode* rayNodes = nullptr;
    const uint32_t* rayTris = nullptr;
    uint32_t rayNodeCount = 0, rayFallbackStart = 0, rayFallbackCount = 0;
    const BvhNode* sphNodes = nullptr;
    const uint32_t* sphTris = nullptr;
    uint32_t sphNodeCount = 0, sphFallbackStart = 0, sphFallbackCount = 0;
    uint32_t count = 0;
    float sphMaxR = 0;
};

struct Mesh {
    const Prism* prisms = nullptr;
    float reach = 0;  // farthest vertex from the origin
    const Grid* grid = nullptr;
    const Kcl* kcl = nullptr;    // the game's octree, host only
    const PrismHot* hot = nullptr;
    CapBvh capBvh{};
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
    const Part* groveParts = nullptr;
    const Part* buttonPart = nullptr;
    const Part* cloudParts = nullptr;
    const Part* meshParts = nullptr;
    int groveAt = -1, buttonAt = -1, cloudAt = -1, clouds = 0;
    int groundBase = -1, groundLimit = 0, groundMesh = -1;

    SMO_HD const Part& part(int i) const {
        if (groveParts && i >= groveAt && i < groveAt + 3) return groveParts[i - groveAt];
        if (buttonPart && i == buttonAt) return *buttonPart;
        if (cloudParts && i >= cloudAt && i < cloudAt + clouds) return cloudParts[i - cloudAt];
        return parts[i];
    }
    SMO_HD int meshOf(int i, const Part& p) const {
        const int m = meshParts ? meshParts[i].mesh : p.mesh;
        if (groundBase >= 0 && (m == groundBase || m >= groundLimit)) return groundMesh;
        return m;
    }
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
        if (body.ground.depth >= 0 && body.ground.part >= 0) {
            const Part& gp = around.part(body.ground.part);
            if (gp.moving) {
                carried = gp.carry(from);
                if (dot(body.ground.normal, carried) > 0) carried = verticalize(body.ground.normal, carried);
            }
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
#ifndef SMO_NO_OCTREE
        if (octree) {
            for (int i = 0; i < around.count; ++i) {
                const Part& part = around.part(i);
                if (!part.active) continue;
                const V3 a = part.inverse.apply(from), d = part.inverse.rotate(along);
                V3 lo, hi;
                for (int k = 0; k < 3; ++k) lo[k] = least(a[k], a[k] + d[k]), hi[k] = most(a[k], a[k] + d[k]);
                search(around.meshOf(i, part), lo, hi, [&](const Prism& t) {
                    float rate;
                    if (hitArrow(t, a, d, rate) && rate < best) best = rate, normal = part.world.rotate(t.n);
                });
            }
        } else
#endif
        {
            for (const Slice& sl : slices_) {
                if (int(sl.part) >= around.count) continue;
                const Part& part = around.part(sl.part);
                if (!part.active) continue;
                const Mesh& mesh = around.meshes[sl.mesh];
                const Prism* prisms = mesh.prisms;
                const Grid& grid = *mesh.grid;
                const V3 a = part.inverse.apply(from), d = part.inverse.rotate(along);
                if (grid.runs) {
                    const PrismHot* hot = mesh.hot;
                    for (int k = sl.begin; k < sl.end; ++k) {
                        float rate;
                        const uint32_t idx = near_.data[k].a;
                        if (hitArrow(hot[idx], a, d, rate) && rate < best) best = rate, normal = part.world.rotate(hot[idx].n);
                    }
                } else {
                    for (int k = sl.begin; k < sl.end; ++k) {
                        float rate;
                        const Prism& t = prisms[grid.items[near_.data[k].a].prism];
                        if (hitArrow(t, a, d, rate) && rate < best) best = rate, normal = part.world.rotate(t.n);
                    }
                }
            }
        }
        if (best > 1) return false;
        normalize(normal);
        if (at) *at = best;
        return true;
    }

private:
#ifndef SMO_CLOUDS
    static constexpr int kArrows = 8, kSupports = 12, kSpheres = 16;  // to save GPU memory; more is Status::Full
#else
    // CollisionShapeKeeper(5, 64, 32) of PlayerColliderHakoniwa. Arrows and spheres share the 64.
    static constexpr int kArrows = 64, kSupports = 32, kSpheres = 64;
#endif
    static constexpr int kNear = SMO_NEAR;
    template <class T, int N> struct List {
        T data[N];
        int count = 0;
        SMO_HD const T* begin() const { return data; }
        SMO_HD const T* end() const { return data + count; }
        SMO_HD bool push(const T& v) { return count < N ? data[count++] = v, true : false; }
    };

    Hit ground, wall, ceiling;
    V3 groundPoint, groundNormal;

    /// Compact triangle entry (8 bytes): when grid.runs != nullptr, (a=prism, b=span);
    /// otherwise legacy fallback (a=item start, b=item count).
    struct Near { uint32_t a, b; };
    struct Slice { uint32_t mesh; uint16_t part, begin, end; };
    List<Near, kNear> near_;
    List<Slice, kNear> slices_;

    SMO_HD void gatherLegacy(const Mesh& mesh, const Grid& grid, int cell, V3 center, V3 reach, float rReach, V3 l, V3 h) {
        for (uint32_t k = grid.start[cell], last = grid.start[cell + 1], next; k < last; k = next) {
            const Entry* first = grid.items + k;
            for (next = k + 1; next < last && grid.items[next].prism == first->prism;) ++next;
            if (!reachable(mesh.prisms[first->prism], center, reach, rReach)) continue;
            bool hitLeaf = false;
            for (uint32_t j = k; j < next; ++j)
                if (grid.leaves[grid.items[j].leaf].touches(l, h)) { hitLeaf = true; break; }
            if (!hitLeaf) continue;
            if (!near_.push({k, next - k})) status = Status::Full;
        }
    }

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
        slices_.count = 0;
        for (int i = 0; i < around_.count; ++i) {
            const Part& part = around_.part(i);
            if (!part.active) continue;
            const int meshIdx = around_.meshOf(i, part);
            const Mesh& mesh = around_.meshes[meshIdx];
            const Grid& grid = *mesh.grid;
            int cell = 0;
            if (!grid.size[0]) {
                const float size = part.shrink == 1.f ? mesh.reach * 1.8f + 50 : mesh.reach * most(1.f, 1.8f / part.shrink) + 50;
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
            bool useInner = false;
            const float rReach = (55 + girth) * part.shrink;
            if (grid.size[0]) {
                cell = grid.findInner(l, h, useInner);
                if (cell < 0) { status = Status::Outside; continue; }
                useInner &= rReach <= Grid::innerMaxR;
            } else if (grid.tiles.size[0]) {
                if (!grid.tiles.bounds.touchesLocal(l-grid.leafOrigin,h-grid.leafOrigin)) continue;
                if (rReach <= Grid::innerMaxR) {
                    const int tile = grid.findInner<true>(l, h, useInner);
                    if (useInner) cell = tile;
                }
            }
            const int begin = near_.count;
            if (grid.runs) {
                const Run* runs = useInner ? grid.innerRuns : grid.runs;
                const uint32_t* starts = useInner ? grid.innerStart : grid.start;
                const PrismHot* hot = mesh.hot;
                const uint32_t k0 = starts[cell], last = starts[cell + 1];
                if (grid.singleOrigin) {
                    const V3 al = l - grid.leafOrigin, bl = h - grid.leafOrigin;
                    for (uint32_t k = k0; k < last; ++k) {
#if !defined(__CUDACC__) && defined(__GNUC__)
                        if (k + 4 < last) __builtin_prefetch(&hot[runs[k + 4].prism], 0, 1);
#endif
                        const Run run = runs[k];
                        if (!reachable(hot[run.prism], center, reach, rReach)) continue;
                        if (!grid.packListedLocal(run.pack, al, bl, l, h)) continue;
                        if (!near_.push({run.prism, run.pack})) status = Status::Full;
                    }
                } else {
                    for (uint32_t k = k0; k < last; ++k) {
#if !defined(__CUDACC__) && defined(__GNUC__)
                        if (k + 4 < last) __builtin_prefetch(&hot[runs[k + 4].prism], 0, 1);
#endif
                        const Run run = runs[k];
                        if (!reachable(hot[run.prism], center, reach, rReach)) continue;
                        if (!grid.packListed(run.pack, l, h)) continue;
                        if (!near_.push({run.prism, run.pack})) status = Status::Full;
                    }
                }
            } else {
                gatherLegacy(mesh, grid, cell, center, reach, rReach, l, h);
            }
            if (near_.count > begin)
                slices_.push({uint32_t(meshIdx), uint16_t(i), uint16_t(begin), uint16_t(near_.count)});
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

    struct ShapeSpec { V3 center, start, vector; float radius; };

    SMO_HD static void sortHits(Hit* data, uint16_t* ord, int n) {
        for (int i = 1; i < n; ++i) {
            const Hit h = data[i];
            const uint16_t o = ord[i];
            int j = i - 1;
            while (j >= 0 && ord[j] > o) {
                data[j + 1] = data[j];
                ord[j + 1] = ord[j];
                --j;
            }
            data[j + 1] = h;
            ord[j + 1] = o;
        }
    }

    SMO_HD void checkStaticPart(int owner, int meshIdx, int begin, int end,
                                const ShapeSpec* specs, int legs, int scnt, bool sameVec) {
        const Part& part = around_.part(owner);
        const Mesh& mesh = around_.meshes[meshIdx];
        const Prism* prisms = mesh.prisms;
        const PrismHot* hot = mesh.hot;
        const Grid& grid = *mesh.grid;
        const float shrink = part.shrink;

        V3 fromA[3], alongA[3], loA[3], hiA[3];
        float lenVecA[3], marginA[3];
        for (int i = 0; i < legs; ++i) {
            const float r = specs[i].radius * shrink;
            const V3 local = part.inverse.apply(specs[i].center);
            const V3 reach{r, r, r};
            fromA[i] = part.inverse.apply(specs[i].start);
            alongA[i] = (i > 0 && sameVec) ? alongA[0] : part.inverse.rotate(specs[i].vector);
            loA[i] = local - reach;
            hiA[i] = local + reach;
            lenVecA[i] = (i > 0 && sameVec) ? lenVecA[0] : length(specs[i].vector);
            marginA[i] = shapes_->arrows[i].margin;
        }
        V3 localS[2], loS[2], hiS[2];
        float rS[2];
        for (int j = 0; j < scnt; ++j) {
            const ShapeSpec& sp = specs[legs + j];
            const float r = sp.radius * shrink;
            const V3 local = part.inverse.apply(sp.center);
            const V3 reach{r, r, r};
            localS[j] = local;
            rS[j] = r;
            loS[j] = local - reach;
            hiS[j] = local + reach;
        }

        const int a0 = arrows_.count, s0 = supports_.count, h0 = spheres_.count;
        uint16_t aOrd[kArrows], sOrd[kSupports], hOrd[kSpheres];

        for (int k = begin; k < end; ++k) {
#if !defined(__CUDACC__) && defined(__GNUC__)
            if (k + 2 < end) __builtin_prefetch(&hot[near_.data[k + 2].a], 0, 1);
#endif
            const Near n = near_.data[k];
            const PrismHot& t = hot[n.a];
            const uint16_t triIdx = uint16_t(k - begin);

            if (legs > 0) {
                if (sameVec) {
                    const float down = dot(t.n, alongA[0]);
                    if (down < 0.f) {
                        bool hasPrev = false;
                        float prevAbove = 0.f, prevDepth = 0.f;
                        for (int i = 0; i < legs; ++i) {
                            const V3 u = fromA[i] - t.base;
                            const float above = dot(u, t.n);
                            if (!(above > 0.f) || !(above + down <= 0.f)) continue;
                            const float depth = (hasPrev && above == prevAbove) ? prevDepth : (prevAbove = above, hasPrev = true, prevDepth = above / -down);
                            const V3 p = u + alongA[0] * depth;
                            if (!(dot(p, t.e1) <= .01f && dot(p, t.e2) <= .01f && dot(p, t.e3) <= t.height + .01f)) continue;
                            if (!grid.packListed(n.b, loA[i], hiA[i])) continue;
                            Hit hit;
                            hit.region = Face;
                            hit.normal = part.world.rotate(t.n);
                            normalize(hit.normal);
                            hit.part = owner;
                            hit.shape = i;
                            hit.point = part.world.apply(fromA[i] + alongA[0] * depth);
                            hit.depth = (1.f - depth) * lenVecA[i];
                            const uint16_t key = uint16_t((i << 12) | triIdx);
                            if (hit.depth < marginA[i]) {
                                const int pos = supports_.count;
                                if (!supports_.push(hit)) status = Status::Full;
                                else sOrd[pos - s0] = key;
                            } else {
                                const int pos = arrows_.count;
                                if (!arrows_.push(hit)) status = Status::Full;
                                else aOrd[pos - a0] = key;
                            }
                        }
                    }
                } else {
                    for (int i = 0; i < legs; ++i) {
                        float depth = 0;
                        if (!hitArrow(t, fromA[i], alongA[i], depth)) continue;
                        if (!grid.packListed(n.b, loA[i], hiA[i])) continue;
                        Hit hit;
                        hit.region = Face;
                        hit.normal = part.world.rotate(t.n);
                        normalize(hit.normal);
                        hit.part = owner;
                        hit.shape = i;
                        hit.point = part.world.apply(fromA[i] + alongA[i] * depth);
                        hit.depth = (1.f - depth) * lenVecA[i];
                        const uint16_t key = uint16_t((i << 12) | triIdx);
                        if (hit.depth < marginA[i]) {
                            const int pos = supports_.count;
                            if (!supports_.push(hit)) status = Status::Full;
                            else sOrd[pos - s0] = key;
                        } else {
                            const int pos = arrows_.count;
                            if (!arrows_.push(hit)) status = Status::Full;
                            else aOrd[pos - a0] = key;
                        }
                    }
                }
            }

            for (int j = 0; j < scnt; ++j) {
                float depth = 0;
                const Region region = hitSphereFast(t, prisms, n.a, localS[j], rS[j], shrink, depth);
                if (!region) continue;
                if (!grid.packListed(n.b, loS[j], hiS[j])) continue;
                Hit hit;
                hit.region = region;
                hit.normal = part.world.rotate(t.n);
                normalize(hit.normal);
                hit.part = owner;
                hit.shape = legs + j;
                hit.point = part.world.apply(contactPoint(prisms[n.a], localS[j], region));
                hit.center = part.world.apply(localS[j]);
                hit.depth = part.grow * depth;
                const uint16_t key = uint16_t(((legs + j) << 12) | triIdx);
                const int pos = spheres_.count;
                if (!spheres_.push(hit)) status = Status::Full;
                else hOrd[pos - h0] = key;
            }
        }

        if (arrows_.count - a0 > 1) sortHits(arrows_.data + a0, aOrd, arrows_.count - a0);
        if (supports_.count - s0 > 1) sortHits(supports_.data + s0, sOrd, supports_.count - s0);
        if (spheres_.count - h0 > 1) sortHits(spheres_.data + h0, hOrd, spheres_.count - h0);
    }

    SMO_HD void checkPart(int index, int meshIdx, int begin, int end,
                          const ShapeSpec* specs, int legs, int scnt, bool sameVec, V3 left) {
        const Part& part = around_.part(index);
        if (!part.active) return;
        if (!octree && !part.moving && around_.meshes[meshIdx].grid->runs) {
            checkStaticPart(index, meshIdx, begin, end, specs, legs, scnt, sameVec);
            return;
        }
        const int all = legs + scnt;
        for (int i = 0; i < all; ++i) {
            const bool arrow = i < legs;
            const ShapeSpec& sp = specs[i];
            if (!part.moving) {
                shape(index, meshIdx, i, arrow, sp.center, sp.start, sp.vector, sp.radius, {}, {}, begin, end);
                continue;
            }
            // The part's motion is applied to the shape, seen from the part.
            const V3 a = part.before.apply(sp.center), b = part.inverse.apply(sp.center);
            const V3 approach = part.world.rotate(b - a) + left;
            const V3 invStart = arrow ? part.inverse.apply(sp.start) : V3{};
            const V3 invAlong = arrow ? part.inverse.rotate(sp.vector) : V3{};
            Walk walk(a, b, sp.radius, sp.radius, least(35.f, sp.radius * .99f));
            for (; !walk.done(); walk.next())
                shapeLocal(index, meshIdx, i, arrow, b, invStart, invAlong, sp.vector, sp.radius, walk.left() * -1.f,
                           walk.at >= 1.f ? V3{} : approach, begin, end);
        }
    }

    /// CollisionMultiShape::check
    SMO_HD bool check(const M34& pose, V3 left, float scale) {
        scale_ = scale;
        for (int i = 0; i < shapes_->arrowCount; ++i) vectors_[i] = pose.rotate(shapes_->arrows[i].vector * scale);
        up_ = pose.rotate({0, 1, 0});
        ++sweeps;
        arrows_.count = supports_.count = spheres_.count = 0;
        if (!octree && near_.count == 0) return false;
        const int legs = shapes_->arrowCount, scnt = shapes_->sphereCount, all = legs + scnt;
        ShapeSpec specs[5];
        for (int i = 0; i < all; ++i) {
            if (i < legs) {
                const auto& a = shapes_->arrows[i];
                specs[i] = {pose.apply((a.start + a.vector * .5f) * scale), pose.apply(a.start * scale), vectors_[i], 30 * scale};
            } else {
                const auto& s = shapes_->spheres[i - legs];
                specs[i] = {pose.apply(s.center * scale), {}, {}, s.radius * scale};
            }
        }
        bool sameVec = legs > 1;
        for (int i = 1; i < legs; ++i) {
            if (vectors_[i].x != vectors_[0].x || vectors_[i].y != vectors_[0].y || vectors_[i].z != vectors_[0].z)
                sameVec = false;
        }
#ifndef SMO_NO_OCTREE
        if (octree) {
            for (int index = 0; index < around_.count; ++index) {
                const Part& p = around_.part(index);
                checkPart(index, around_.meshOf(index, p), 0, 0, specs, legs, scnt, sameVec, left);
            }
        } else
#endif
        {
            for (const Slice& sl : slices_) checkPart(sl.part, sl.mesh, sl.begin, sl.end, specs, legs, scnt, sameVec, left);
        }
        return arrows_.count || spheres_.count;
    }

    SMO_HD void recordHit(const Part& part, int owner, int index, bool arrow, V3 local, V3 from, V3 along,
                          V3 vector, V3 shift, V3 approach, const Prism& t, Region region, float depth) {
        Hit hit;
        hit.region = region;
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
            keepHit(hit.depth < shapes_->arrows[index].margin ? supports_.push(hit) : room() && arrows_.push(hit));
        } else {
            hit.point = part.world.apply(contactPoint(t, local, hit.region));
            hit.center = part.world.apply(local);
            hit.depth = part.grow * depth;
            keepHit(room() && spheres_.push(hit));
        }
    }
    SMO_HD bool room() const { return arrows_.count + spheres_.count < 64; }
    /// The game drops a hit that finds its list full. The smaller lists of a search stop instead.
    SMO_HD void keepHit(bool kept) { if (!kept && !octree) status = Status::Full; }

    SMO_HD void shape(int owner, int meshIdx, int index, bool arrow, V3 center, V3 start, V3 vector, float radius,
               V3 shift, V3 approach, int begin, int end) {
        const Part& part = around_.part(owner);
        const V3 invCenter = part.inverse.apply(center);
        const V3 invStart = arrow ? part.inverse.apply(start) : V3{};
        const V3 invAlong = arrow ? part.inverse.rotate(vector) : V3{};
        shapeLocal(owner, meshIdx, index, arrow, invCenter, invStart, invAlong, vector, radius, shift, approach, begin, end);
    }

    SMO_HD void shapeLocal(int owner, int meshIdx, int index, bool arrow, V3 invCenter, V3 invStart, V3 along,
               V3 vector, float radius, V3 shift, V3 approach, int begin, int end) {
        const Part& part = around_.part(owner);
        const float r = radius * part.shrink;
        const V3 local = invCenter + shift;
        const V3 reach{r, r, r};
        const V3 from = arrow ? invStart + shift : V3{};
        const V3 lo = local - reach, hi = local + reach;
#ifndef SMO_NO_OCTREE
        if (octree) return search(meshIdx, lo, hi, [&](const Prism& t) {
            float depth = 0;
            Region region = Face;
            if (arrow) {
                if (!hitArrow(t, from, along, depth)) return;
            } else {
                region = hitSphere(t, local, r, part.shrink, depth);
                if (!region) return;
            }
            recordHit(part, owner, index, arrow, local, from, along, vector, shift, approach, t, region, depth);
        });
#endif
        const Mesh& mesh = around_.meshes[meshIdx];
        const Prism* prisms = mesh.prisms;
        const Grid& grid = *mesh.grid;
        if (grid.runs) {
            const PrismHot* hot = mesh.hot;
            if (arrow) {
                for (int k = begin; k < end; ++k) {
                    const Near n = near_.data[k];
                    float depth = 0;
                    if (!hitArrow(hot[n.a], from, along, depth)) continue;
                    if (!grid.packListed(n.b, lo, hi)) continue;
                    recordHit(part, owner, index, arrow, local, from, along, vector, shift, approach, prisms[n.a], Face, depth);
                }
            } else {
                for (int k = begin; k < end; ++k) {
                    const Near n = near_.data[k];
                    float depth = 0;
                    const Region region = hitSphereIndexed(hot, prisms, n.a, local, r, part.shrink, depth);
                    if (!region) continue;
                    if (!grid.packListed(n.b, lo, hi)) continue;
                    recordHit(part, owner, index, arrow, local, from, along, vector, shift, approach, prisms[n.a], region, depth);
                }
            }
        } else {
            for (int k = begin; k < end; ++k) {
                const Near n = near_.data[k];
                const Prism& t = prisms[grid.items[n.a].prism];
                float depth = 0;
                Region region = Face;
                if (arrow) {
                    if (!hitArrow(t, from, along, depth)) continue;
                } else {
                    region = hitSphere(t, local, r, part.shrink, depth);
                    if (!region) continue;
                }
                bool hitLeaf = false;
                for (uint32_t j = 0; j < n.b; ++j)
                    if (grid.leaves[grid.items[n.a + j].leaf].touches(lo, hi)) { hitLeaf = true; break; }
                if (!hitLeaf) continue;
                recordHit(part, owner, index, arrow, local, from, along, vector, shift, approach, t, region, depth);
            }
        }
    }

    /// PlayerCollider::moveCollide
    SMO_HD void sweep(V3& at, Quat& q, float& size, V3 target, Quat end, V3 request, float stride, bool skip) {
        const float radius = shapes_->boundRadius;
        Walk walk(at, target, size, radius, stride, q, end);
        if (skip) walk.next();
        V3 last, budget;
        for (int count = 0;; ++count) {
            // Keep the pose already computed for this collision test, including the last miss.
            for (;;) {
                at = walk.point();
                q = walk.pose();
                size = walk.size();
                if (check(toMatrix(q, at), walk.left(), walk.scale())) break;
                walk.next();
                if (walk.done()) return;
            }
            if (count > 100) return;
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
        if (around_.part(hit.part).moving) {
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
        if (around_.part(hit.part).moving) {
            addMoving(moving, push, hit.reaction);
        } else {
            fixed.add(push);
            note(push, normal);
        }
        if (!rim) keep(kind == Ground ? ground : kind == Wall ? wall : ceiling, hit);
    }

#ifndef SMO_NO_OCTREE
    template <class F> void search(int meshIdx, V3 lo, V3 hi, F&& visit) const;  // kcl.hpp
#endif

    /// An edge covered by a flush, opposite face is not a wall.
    SMO_HD bool backed(const Hit& hit) const {
        const V3 start = hit.point - hit.normal, d = hit.normal + hit.normal;
        float best = 2;
        V3 normal;
#ifndef SMO_NO_OCTREE
        if (octree) {
            for (int i = 0; i < around_.count; ++i) {
                const Part& part = around_.part(i);
                if (!part.active) continue;
                const V3 a = part.inverse.apply(start), v = part.inverse.rotate(d), b = a + v;
                V3 lo, hi;
                for (int k = 0; k < 3; ++k) lo[k] = least(a[k], b[k]), hi[k] = most(a[k], b[k]);
                search(around_.meshOf(i, part), lo, hi, [&](const Prism& t) {
                    float rate;
                    if (hitArrow(t, a, v, rate) && rate < best) best = rate, normal = part.world.rotate(t.n);
                });
            }
        } else
#endif
        {
            for (const Slice& sl : slices_) {
                const Part& part = around_.part(sl.part);
                if (!part.active) continue;
                const Mesh& mesh = around_.meshes[sl.mesh];
                const Prism* prisms = mesh.prisms;
                const Grid& grid = *mesh.grid;
                const V3 a = part.inverse.apply(start), v = part.inverse.rotate(d), b = a + v;
                V3 lo, hi;
                for (int k = 0; k < 3; ++k) lo[k] = least(a[k], b[k]), hi[k] = most(a[k], b[k]);
                if (grid.runs) {
                    const PrismHot* hot = mesh.hot;
                    for (int k = sl.begin; k < sl.end; ++k) {
                        const Near n = near_.data[k];
                        float rate;
                        if (hitArrow(hot[n.a], a, v, rate) && rate < best && grid.packListed(n.b, lo, hi))
                            best = rate, normal = part.world.rotate(hot[n.a].n);
                    }
                } else {
                    for (int k = sl.begin; k < sl.end; ++k) {
                        const Near n = near_.data[k];
                        const Prism& t = prisms[grid.items[n.a].prism];
                        float rate;
                        if (!hitArrow(t, a, v, rate) || !(rate < best)) continue;
                        bool hitLeaf = false;
                        for (uint32_t j = 0; j < n.b; ++j)
                            if (grid.leaves[grid.items[n.a + j].leaf].touches(lo, hi)) { hitLeaf = true; break; }
                        if (hitLeaf) best = rate, normal = part.world.rotate(t.n);
                    }
                }
            }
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
