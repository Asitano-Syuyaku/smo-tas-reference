#pragma once
// Mario's terrain response: PlayerCollider over KCL collision parts (SMO 1.3.0).
// Arrows (feet) and spheres (body, head) for the Normal and Mini shape sets.
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <unordered_map>
#include <vector>

#include "math.hpp"

namespace smo {
struct Prism {
    V3 base, n, e1, e2, e3;
    float height, thickness;
    V3 vertex[3], lo, hi;
    uint32_t face;
};

/// One KCL file: inner models, each an octree over its triangles.
class Kcl {
    struct Model {
        V3 origin;
        uint32_t limit[3], shift, yShift, zShift;
        uint32_t tree, first;  // byte offset of the cells, index of prism 0
    };
    std::vector<uint32_t> words_;
    std::vector<Prism> prisms_;
    std::vector<Model> models_;
    float reach_ = 0;

    uint32_t u32(size_t at) const { return words_.at(at / 4); }
    uint16_t u16(size_t at) const { return uint16_t(u32(at) >> (at & 2) * 8); }
    float f32(size_t at) const { const uint32_t v = u32(at); float f; std::memcpy(&f, &v, 4); return f; }
    V3 vec(size_t at) const { return {f32(at), f32(at + 4), f32(at + 8)}; }
    static V3 corner(const Prism& t, V3 a, V3 b) {
        const V3 c = cross(a, b);
        return t.base + c * (t.height / std::max(dot(c, t.e3), 1.1920929e-07f));
    }

public:
    Kcl(const uint8_t* data, size_t size) : words_((size + 3) / 4) {
        std::memcpy(words_.data(), data, size);
        if (u32(0) != 0x202) throw std::runtime_error("not a KCL 2.02 file");
        for (uint32_t k = 0, table = u32(8); k < u32(12); ++k) {
            const size_t at = u32(table + 4 * k);
            const size_t points = at + u32(at), normals = at + u32(at + 4), prisms = at + u32(at + 8);
            models_.push_back({vec(at + 20), {~u32(at + 32), ~u32(at + 36), ~u32(at + 40)}, u32(at + 44),
                               u32(at + 48), u32(at + 52), uint32_t(at + u32(at + 12)),
                               uint32_t(prisms_.size())});
            for (size_t p = prisms; p < at + u32(at + 12); p += 20) {
                Prism t{vec(points + 12 * u16(p + 4)), vec(normals + 12 * u16(p + 6)),
                        vec(normals + 12 * u16(p + 8)), vec(normals + 12 * u16(p + 10)),
                        vec(normals + 12 * u16(p + 12)), f32(p), f32(at + 16), {}, {}, {}, u32(p + 16)};
                t.vertex[0] = t.base;
                t.vertex[1] = corner(t, t.n, t.e2);
                t.vertex[2] = corner(t, t.e1, t.n);
                t.lo = t.hi = t.base;
                for (V3 v : t.vertex) {
                    reach_ = std::max(reach_, length(v));
                    for (int i = 0; i < 3; ++i)
                        t.lo[i] = std::min(t.lo[i], v[i]), t.hi[i] = std::max(t.hi[i], v[i]);
                }
                prisms_.push_back(t);
            }
        }
    }

    size_t size() const { return prisms_.size(); }

    const std::vector<Prism>& prisms() const { return prisms_; }
    float reach() const { return reach_; }

    /// KCollisionServer::searchPrism: triangles listed by the cells the box touches.
    template <class F> void search(V3 lo, V3 hi, F&& visit) const {
        for (const Model& m : models_) {
            uint32_t a[3], b[3];
            bool outside = false;
            for (int i = 0; i < 3; ++i) {
                const float l = lo[i] - m.origin[i], h = hi[i] - m.origin[i];
                outside |= h <= -1 || l >= 2147483648.f;
                a[i] = l > 0 && !outside ? uint32_t(l) : 0;
                b[i] = std::min(h > 0 && h < 2147483648.f ? uint32_t(h) : h > 0 ? ~0u : 0, m.limit[i]);
                outside |= a[i] > b[i];
            }
            if (outside) continue;
            uint32_t seen[64], count = 0;
            for (uint32_t z = a[2], dz; z <= b[2]; z += dz) {
                dz = 1u << 30;
                for (uint32_t y = a[1], dy; y <= b[1]; y += dy) {
                    dy = 1u << 30;
                    for (uint32_t x = a[0]; x <= b[0];) {
                        uint32_t shift = m.shift, base = m.tree, cell = 0;
                        if ((m.yShift & m.zShift) != ~0u)
                            cell = z >> shift << m.zShift | y >> shift << m.yShift | x >> shift;
                        cell = u32(base + 4 * cell);
                        while (!(cell >> 31)) {
                            --shift;
                            base += cell;
                            cell = u32(base + 4 * ((z >> shift & 1) << 2 | (y >> shift & 1) << 1 | (x >> shift & 1)));
                        }
                        base += cell & 0x7fffffff;
                        const uint32_t width = 1u << shift, mask = width - 1;
                        dy = std::min(dy, width - (y & mask));
                        dz = std::min(dz, width - (z & mask));
                        x += width - (x & mask);
                        for (size_t at = base + 2;; at += 2) {
                            const uint32_t id = u16(at);
                            if (id == 0xffff) break;
                            bool old = false;
                            for (uint32_t i = 0; i < std::min(count, 64u); ++i) old |= seen[i] == id;
                            if (old) continue;
                            seen[count++ % 64] = id;
                            const Prism& t = prisms_[m.first + id];
                            if (t.height > 0) visit(t);
                        }
                    }
                }
            }
        }
    }
};

enum Region : uint8_t { None, Face, Edge1, Edge2, Edge3, Corner0, Corner1, Corner2 };

/// KCollisionServer::KCHitSphereForPlayer. Depth is along the face normal.
inline Region hitSphere(const Prism& t, V3 center, float r, float scale, float& depth) {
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

inline V3 contactPoint(const Prism& t, V3 center, Region region) {
    if (region >= Corner0) return t.vertex[region - Corner0];
    V3 p = center - t.n * dot(center - t.base, t.n);
    if (region != Face) {
        const V3 e = region == Edge1 ? t.e1 : region == Edge2 ? t.e2 : t.e3;
        p = p - e * dot(center - t.vertex[region == Edge3 ? 1 : 0], e);
    }
    return p;
}

/// KCollisionServer arrow test. One-sided, with 0.01 tolerance at the edges.
inline bool hitArrow(const Prism& t, V3 start, V3 d, float& rate) {
    const V3 u = start - t.base;
    const float above = dot(u, t.n);
    if (!(above > 0)) return false;
    const float down = dot(t.n, d);
    if (!(above + down <= 0)) return false;
    rate = above / -down;
    const V3 p = u + d * rate;
    return dot(p, t.e1) <= .01f && dot(p, t.e2) <= .01f && dot(p, t.e3) <= t.height + .01f;
}

/// One placed KCL. `move` once per frame, before the player.
struct Part {
    const Kcl* kcl = nullptr;
    M34 world, inverse, before;  // before: inverse of the previous frame's matrix
    float shrink = 1, grow = 1;  // world to part length ratio and its reciprocal
    bool moving = false, active = true;

    void place(const Kcl* mesh, const M34& matrix) {
        kcl = mesh;
        set(matrix);
        before = inverse;
        moving = false;
    }
    void move(const M34& matrix) {
        moving = !(matrix == world);
        before = inverse;
        if (moving) set(matrix);
    }
    /// al::CollisionParts::calcForceMovePower
    V3 carry(V3 p) const { return world.apply(before.apply(p)) - p; }

private:
    void set(const M34& matrix) {
        world = matrix;
        inverse = world.inverse();
        const V3 s = inverse.scale();
        shrink = (s.x + s.y + s.z) / 3.f;
        grow = 1.f / shrink;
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
    std::vector<Arrow> arrows;
    std::vector<Sphere> spheres;
    float supportHeight = 25;
    float boundRadius = 0;
    float step = 30;

    static Shapes make(bool mini) {
        Shapes s;
        for (int i = 0; i < 3; ++i) {
            const float half = float(i) * 120.f * kRad * .5f, c = std::cos(half), k = std::sin(half);
            const float x = k * 30.f, z = c * 30.f;
            s.arrows.push_back({{k * z + c * x, 40.f, c * z - k * x}, {0, -60, 0}, 20});
        }
        s.spheres.push_back({{0, mini ? 55.f : 65.f, 0}, 55, true, 14.5f});
        if (!mini) s.spheres.push_back({{0, 105, 0}, 55, false, 0});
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
            if (nearZero(d)) { boundRadius = std::max(boundRadius, r); return; }
            if (!(r + d > boundRadius)) return;
            normalize(off);
            const V3 back = at - off * boundRadius, full = off * r + c - back;
            at = back + full * .5f;
            boundRadius = length(full) * .5f;
        };
        bool first = true;
        for (const auto& a : arrows) add(a.start + a.vector * .5f, length(a.vector) * .5f, first), first = false;
        for (const auto& b : spheres) add(b.center, b.radius, first), first = false;
    }
};

/// What PlayerCollider remembers between frames. Cheap to copy for a search.
struct Body {
    struct Side { int part = -1; float depth = -99999; V3 normal; };
    V3 position;
    Quat pose;
    Side ground, wall, ceiling;
    V3 groundNormal{0, 1, 0};  // mean of the feet, used by rs::isOnGround

    bool onGround(V3 velocity) const {
        if (ground.depth < 0) return false;
        tryNormalize(velocity);
        const float d = dot(velocity, groundNormal);
        return d <= 0 || nearZero(d);
    }
};

/// Scratch space for collide(). Use one per thread.
class Collider {
public:
    int sweeps = 0;
    bool shortcut = true;  // skip frames that cannot touch anything; same result

    /// PlayerCollider::collide. Moves body.position. Velocity is the caller's.
    void collide(Body& body, const std::vector<Part>& parts, const Shapes& shapes, V3 from, Quat end, V3 move) {
        parts_ = &parts;
        shapes_ = &shapes;
        flags_ = 0;
        sweeps = 0;
        V3 at = body.position;
        Quat q = body.pose;
        V3 carried;
        if (body.ground.depth >= 0 && body.ground.part >= 0 && parts[body.ground.part].moving) {
            carried = parts[body.ground.part].carry(from);
            if (dot(body.ground.normal, carried) > 0) carried = verticalize(body.ground.normal, carried);
        }
        const V3 target = from + carried, first = target - body.position;
        const bool shifted = !nearZero(first);
        ground = wall = ceiling = Hit();
        body.ground = body.wall = body.ceiling = {};
        empty_ = false;
        listed_ = shortcut && !shifted && gather(at, at + move, q, end);
        if (empty_) {
            // Same rounding as an uninterrupted sweep.
            at = (at + move - at) + at;
        } else {
            for (Leg& leg : legs_) leg = Leg();
            if (shifted) sweep(at, q, target, end, first, std::min(35.f, shapes.step * .99f), false);
            sweep(at, q, at + move, end, move, std::min(35.f, shapes.step), shifted);
            body.ground = {ground.part, ground.depth, ground.normal};
            body.wall = {wall.part, wall.depth, wall.normal};
            body.ceiling = {ceiling.part, ceiling.depth, ceiling.normal};
            if (ground.depth >= 0) body.groundNormal = groundNormal;
        }
        body.position = from + (at - from);
        body.pose = end;
    }

private:
    Hit ground, wall, ceiling;
    V3 groundPoint, groundNormal;

    /// Triangles near this frame's path, one list per part. The game asks the octree
    /// again for every shape and step; only the cost differs.
    struct Key {
        const Kcl* kcl;
        int x, y, z;
        bool operator==(const Key& o) const { return kcl == o.kcl && x == o.x && y == o.y && z == o.z; }
    };
    struct Mix {
        size_t operator()(const Key& k) const {
            return ((uint64_t(k.x) * 73856093) ^ (uint64_t(k.y) * 19349663) ^ (uint64_t(k.z) * 83492791)) + uintptr_t(k.kcl);
        }
    };
    std::unordered_map<Key, std::vector<const Prism*>, Mix> cells_;
    std::vector<std::vector<const Prism*>> near_;
    bool listed_ = false;

    static bool apart(const Prism& t, V3 lo, V3 hi) {
        return t.lo.x > hi.x || t.hi.x < lo.x || t.lo.y > hi.y || t.hi.y < lo.y || t.lo.z > hi.z || t.hi.z < lo.z;
    }

    const std::vector<const Prism*>& cell(const Kcl& kcl, V3 at) {
        constexpr float size = 100, margin = 200;
        const Key key{&kcl, int(std::floor(at.x / size)), int(std::floor(at.y / size)), int(std::floor(at.z / size))};
        const auto [it, fresh] = cells_.try_emplace(key);
        if (fresh) {
            const V3 lo{key.x * size - margin, key.y * size - margin, key.z * size - margin};
            const V3 hi = lo + V3{1, 1, 1} * (size + 2 * margin);
            for (const Prism& t : kcl.prisms())
                if (t.height > 0 && !apart(t, lo, hi)) it->second.push_back(&t);
        }
        return it->second;
    }

    /// Fill near_. False if the path is too long for the cells.
    bool gather(V3 a, V3 b, Quat q0, Quat q1) {
        const auto lean = [](Quat q) {  // horizontal size of the up axis, rounded up
            return std::sqrt((q.x * q.x + q.z * q.z) * (1 - q.x * q.x - q.z * q.z)) * 2 + .01f;
        };
        const float tilt = std::max(lean(q0), lean(q1));
        const float wide = 56 + 105 * tilt, low = 21 + 30 * tilt;
        if (length(b - a) + wide > 190) return false;
        V3 lo, hi;
        for (int i = 0; i < 3; ++i) lo[i] = std::min(a[i], b[i]) - wide, hi[i] = std::max(a[i], b[i]) + wide;
        lo.y = std::min(a.y, b.y) - low, hi.y = std::max(a.y, b.y) + 161;
        near_.resize(parts_->size());
        bool any = false;
        for (size_t i = 0; i < near_.size(); ++i) {
            const Part& part = (*parts_)[i];
            near_[i].clear();
            if (!part.active) continue;
            if (part.moving || part.shrink < .999f || part.shrink > 1.001f || part.kcl->prisms().size() < 64) {
                // Small or scaled objects: accept or reject as a whole.
                const V3 middle{part.world.m[0][3], part.world.m[1][3], part.world.m[2][3]};
                const V3 s = part.world.scale();
                const float size = part.kcl->reach() * std::max({1.f, s.x, s.y, s.z}) + 200;
                if (middle.x + size < lo.x || middle.x - size > hi.x || middle.y + size < lo.y ||
                    middle.y - size > hi.y || middle.z + size < lo.z || middle.z - size > hi.z) continue;
                for (const Prism& t : part.kcl->prisms()) if (t.height > 0) near_[i].push_back(&t);
            } else {
                V3 l, h;  // the box in the part's axes
                const V3 center = part.inverse.apply((lo + hi) * .5f), half = (hi - lo) * .5f;
                for (int k = 0; k < 3; ++k) {
                    const auto& m = part.inverse.m[k];
                    const float r = std::fabs(m[0]) * half.x + std::fabs(m[1]) * half.y + std::fabs(m[2]) * half.z + .1f;
                    l[k] = center[k] - r, h[k] = center[k] + r;
                }
                for (const Prism* t : cell(*part.kcl, center))
                    if (!apart(*t, l, h)) near_[i].push_back(t);
            }
            any |= !near_[i].empty();
        }
        return any || !(empty_ = true);
    }
    bool empty_ = false;

    enum : uint32_t { FaceGround = 1, FaceWall = 2, FaceCeiling = 4, ArrowGround = 0x40 };
    struct Leg { float depth = -99999, margin = 0; V3 point, normal; };
    struct Range {
        V3 lo, hi;
        void add(V3 v) {
            for (int i = 0; i < 3; ++i) lo[i] = std::min(lo[i], v[i]), hi[i] = std::max(hi[i], v[i]);
        }
    };
    enum Kind { Ground, Wall, Ceiling };

    const std::vector<Part>* parts_ = nullptr;
    const Shapes* shapes_ = nullptr;
    uint32_t flags_ = 0;
    Leg legs_[3];
    std::vector<Hit> arrows_, supports_, spheres_;

    struct Walk {  // al::SpherePoseInterpolator / al::SphereInterpolator
        V3 start, move;
        Quat q0, q1;
        float step, at = 0, last = 0;
        Walk(V3 a, V3 b, float radius, float stride, Quat qa = {}, Quat qb = {})
            : start(a), move(b - a), q0(qa), q1(qb) {
            const float n = length(move) + radius - radius;
            step = n <= 0 ? 1.f : stride / n;
        }
        void next() { last = at; at = std::min(1.f, step + at); }
        bool done() const { return last == 1.f && at == 1.f; }
        V3 point() const { return move * at + start; }
        V3 left() const { return move * (1.f - at); }
        Quat pose() const {
            Quat q = slerp(q0, q1, at);
            const float n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
            if (n > 0) {
                const float k = 1.f / n;
                q = {k * q.x, k * q.y, k * q.z, k * q.w};
            }
            return q;
        }
    };

    static Kind classify(V3 n) {
        static const float limit = std::cos(70.f * kRad);
        const float c = -n.y;
        if (c < 0 && std::fabs(c) >= limit) return Ground;
        return std::fabs(c) < limit ? Wall : Ceiling;
    }

    /// CollisionMultiShape::check
    bool check(const M34& pose, V3 left) {
        for (size_t i = 0; i < shapes_->arrows.size(); ++i) vectors_[i] = pose.rotate(shapes_->arrows[i].vector);
        up_ = pose.rotate({0, 1, 0});
        ++sweeps;
        arrows_.clear();
        supports_.clear();
        spheres_.clear();
        const int legs = int(shapes_->arrows.size()), all = legs + int(shapes_->spheres.size());
        for (const Part& part : *parts_) {
            if (!part.active) continue;
            for (int i = 0; i < all; ++i) {
                const bool arrow = i < legs;
                V3 center, start, vector;
                float radius;
                if (arrow) {
                    const auto& a = shapes_->arrows[i];
                    start = pose.apply(a.start);
                    vector = vectors_[i];
                    center = pose.apply(a.start + a.vector * .5f);
                    radius = 30;
                } else {
                    const auto& s = shapes_->spheres[i - legs];
                    center = pose.apply(s.center);
                    radius = s.radius;
                }
                if (!part.moving) {
                    shape(part, i, arrow, center, start, vector, radius, {}, {});
                    continue;
                }
                // The part's motion is applied to the shape, seen from the part.
                const V3 a = part.before.apply(center), b = part.inverse.apply(center);
                const V3 approach = part.world.rotate(b - a) + left;
                Walk walk(a, b, radius, std::min(35.f, radius * .99f));
                for (; !walk.done(); walk.next())
                    shape(part, i, arrow, center, start, vector, radius, walk.left() * -1.f,
                          walk.at >= 1.f ? V3{} : approach);
            }
        }
        return !arrows_.empty() || !spheres_.empty();
    }

    void shape(const Part& part, int index, bool arrow, V3 center, V3 start, V3 vector, float radius,
               V3 shift, V3 approach) {
        const float r = radius * part.shrink;
        const V3 local = part.inverse.apply(center) + shift;
        const V3 reach{r, r, r};
        const V3 from = arrow ? part.inverse.apply(start) + shift : V3{};
        const V3 along = arrow ? part.inverse.rotate(vector) : V3{};
        const auto test = [&](const Prism& t) {
            Hit hit;
            float depth = 0;
            if (arrow) {
                if (!hitArrow(t, from, along, depth)) return;
            } else {
                hit.region = hitSphere(t, local, r, part.shrink, depth);
                if (!hit.region) return;
            }
            hit.normal = part.world.rotate(t.n);
            normalize(hit.normal);
            if (part.moving) {
                if (!nearZero(approach) && dot(hit.normal, approach) > 0) return;
                hit.reaction = parallelize(hit.normal, part.world.rotate(shift));
            }
            hit.part = int(&part - parts_->data());
            hit.shape = index;
            if (arrow) {
                hit.point = part.world.apply(from + along * depth);
                hit.depth = (1.f - depth) * length(vector);
                (hit.depth < shapes_->arrows[index].margin ? supports_ : arrows_).push_back(hit);
            } else {
                hit.point = part.world.apply(contactPoint(t, local, hit.region));
                hit.center = part.world.apply(local);
                hit.depth = part.grow * depth;
                spheres_.push_back(hit);
            }
        };
        const V3 lo = local - reach, hi = local + reach;
        if (listed_) {
            for (const Prism* t : near_[&part - parts_->data()]) if (!apart(*t, lo, hi)) test(*t);
        } else {
            part.kcl->search(lo, hi, test);
        }
    }

    bool find(Walk& walk, V3 (&held)[2]) {
        for (; !walk.done(); walk.next()) {
            held[0] = walk.point();
            if (check(toMatrix(walk.pose(), held[0]), walk.left())) return true;
        }
        return false;
    }

    /// PlayerCollider::moveCollide
    void sweep(V3& at, Quat& q, V3 target, Quat end, V3 request, float stride, bool skip) {
        const float radius = shapes_->boundRadius;
        Walk walk(at, target, radius, stride, q, end);
        if (skip) walk.next();
        V3 held[2], last, budget;
        for (int count = 0;; ++count) {
            const bool hit = find(walk, held);
            at = walk.point();
            q = walk.pose();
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
                left = left - axis * (along >= 0 ? std::min(n, along) : along);
            }
            const float forward = dot(request, left);
            if (forward < 0 && !nearZero(forward)) return;
            if (nearZero(left) && dot(last, axis) < 0) return;
            const V3 origin = at - push;
            walk = Walk(origin, at + left, radius, stride, q, end);
            walk.next();
            budget = at - push - walk.point() + fixed;
            last = axis;
        }
    }

    void note(V3 push, V3 normal) {  // directions in which fixed terrain pushes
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

    static void addMoving(Range& range, V3 push, V3 reaction) {
        const float n = length(push);
        V3 axis = push;
        if (!nearZero(push)) {
            normalize(axis);
            const float along = dot(axis, reaction);
            if (along < 0) {
                range.add(axis * std::max(0.f, along + n));
                return;
            }
        }
        range.add(push);
        range.add(reaction);
    }

    static void keep(Hit& best, const Hit& hit) { if (best.depth < hit.depth) best = hit; }

    void average() {  // calcGroundArrowAverage
        for (const auto* list : {&arrows_, &supports_})
            for (const Hit& hit : *list) {
                Leg& leg = legs_[hit.shape];
                if (classify(hit.normal) == Ground && leg.depth < hit.depth)
                    leg = {hit.depth, shapes_->arrows[hit.shape].margin, hit.point, hit.normal};
            }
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

    void resolveArrow(const Hit& hit, Range& fixed, Range& moving) {
        if (!(flags_ & ArrowGround) || classify(hit.normal) != Ground) return;
        const auto& arrow = shapes_->arrows[hit.shape];
        V3 d = vectors_[hit.shape];
        tryNormalize(d);
        const float depth = std::max(0.f, hit.depth - arrow.margin);
        const V3 n = groundNormal;
        const V3 push = n * (d.x * -depth * n.x - d.y * depth * n.y - d.z * depth * n.z);
        if ((*parts_)[hit.part].moving) {
            addMoving(moving, push, hit.reaction);
        } else {
            fixed.add(push);
            note(push, n);
        }
        keep(ground, hit);
    }

    void resolveSphere(const Hit& hit, Range& fixed, Range& moving) {
        const auto& sphere = shapes_->spheres[hit.shape - int(shapes_->arrows.size())];
        const Kind kind = classify(hit.normal);
        const bool face = hit.region == Face;
        V3 push = hit.normal * hit.depth, normal = hit.normal;
        bool rim = false;
        if (kind == Ground) {
            rim = !sphere.support || length(verticalize(up_, hit.point - hit.center)) >= sphere.supportRadius;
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
                const float along = dot(hit.normal, d);
                push = d * dot(push, d);
                normal = d * along;
                if (kind == Wall) {
                    push = verticalize({0, -1, 0}, push);
                    normal = push;
                    tryNormalize(normal);
                }
            }
        }
        if ((*parts_)[hit.part].moving) {
            addMoving(moving, push, hit.reaction);
        } else {
            fixed.add(push);
            note(push, normal);
        }
        if (!rim) keep(kind == Ground ? ground : kind == Wall ? wall : ceiling, hit);
    }

    /// An edge covered by a flush, opposite face is not a wall.
    bool backed(const Hit& hit) const {
        const V3 start = hit.point - hit.normal, d = hit.normal + hit.normal;
        float best = 2;
        V3 normal;
        for (const Part& part : *parts_) {
            if (!part.active) continue;
            const V3 a = part.inverse.apply(start), v = part.inverse.rotate(d), b = a + v;
            V3 lo, hi;
            for (int i = 0; i < 3; ++i) lo[i] = std::min(a[i], b[i]) , hi[i] = std::max(a[i], b[i]);
            part.kcl->search(lo, hi, [&](const Prism& t) {
                float rate;
                if (hitArrow(t, a, v, rate) && rate < best) best = rate, normal = part.world.rotate(t.n);
            });
        }
        if (best > 1) return false;
        normalize(normal);
        const V3 c = cross(normal, hit.normal);
        return dot(normal, hit.normal) < 0 && std::fabs(c.x) <= .01f && std::fabs(c.y) <= .01f && std::fabs(c.z) <= .01f;
    }

    /// PlayerCollider::calcResultVec
    void resolve(V3& push, V3& fixedSum, V3 budget) {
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
            float v = std::min(fixed.lo[i], moving.lo[i]) + std::max(fixed.hi[i], moving.hi[i]);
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
};
}  // namespace smo
