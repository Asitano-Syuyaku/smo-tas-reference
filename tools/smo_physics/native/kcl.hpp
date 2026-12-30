#pragma once
// Host side of the terrain: KCL files, the game's octree search and a grid for speed.
#include <algorithm>
#include <cstring>
#include <stdexcept>
#include <unordered_map>
#include <vector>

#include "collider.hpp"

namespace smo {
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
                        vec(normals + 12 * u16(p + 12)), f32(p), f32(at + 16), {}, u32(p + 16)};
                t.vertex[0] = t.base;
                t.vertex[1] = corner(t, t.n, t.e2);
                t.vertex[2] = corner(t, t.e1, t.n);
                for (V3 v : t.vertex) reach_ = std::max(reach_, length(v));
                prisms_.push_back(t);
            }
        }
    }

    size_t size() const { return prisms_.size(); }

    const std::vector<Prism>& prisms() const { return prisms_; }
    float reach() const { return reach_; }

    /// Visit the octree cells that a box touches: visit(model, x, y, z, width, triangle list).
    template <class F> void cells(V3 lo, V3 hi, F&& visit) const {
        for (uint32_t k = 0; k < models_.size(); ++k) {
            const Model& m = models_[k];
            uint32_t a[3], b[3];
            bool outside = false;
            for (int i = 0; i < 3; ++i) {
                const float l = lo[i] - m.origin[i], h = hi[i] - m.origin[i];
                outside |= h <= -1 || l >= 2147483648.f;
                a[i] = l > 0 && !outside ? uint32_t(l) : 0;
                b[i] = std::min(h > 0 && h < 2147483648.f ? uint32_t(h) : h > 0 ? ~0u : 0, m.limit[i]);
                if (outside || a[i] > b[i]) { outside = true; break; }
            }
            if (outside) continue;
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
                        const uint32_t width = 1u << shift, mask = width - 1;
                        visit(k, x & ~mask, y & ~mask, z & ~mask, width, base + (cell & 0x7fffffff) + 2);
                        dy = std::min(dy, width - (y & mask));
                        dz = std::min(dz, width - (z & mask));
                        x += width - (x & mask);
                    }
                }
            }
        }
    }
    /// Triangles of a cell's list, as indices into prisms().
    template <class F> void list(uint32_t model, uint32_t at, F&& visit) const {
        for (;; at += 2) {
            const uint32_t id = u16(at);
            if (id == 0xffff) return;
            if (prisms_[models_[model].first + id].height > 0) visit(models_[model].first + id);
        }
    }
    /// KCollisionServer::searchPrism: each triangle listed by a touched cell, once.
    template <class F> void search(V3 lo, V3 hi, F&& visit) const {
        // Most queries visit a handful of nearby triangles. Compare the full
        // index on a slot hit, preserving first-visit order even for collisions.
        uint32_t seen[64];
        uint64_t occupied = 0;
        std::vector<uint32_t> extra;
        cells(lo, hi, [&](uint32_t model, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t at) {
            list(model, at, [&](uint32_t id) {
                const uint32_t slot = id & 63;
                const uint64_t bit = uint64_t(1) << slot;
                if (!(occupied & bit)) {
                    occupied |= bit;
                    seen[slot] = id;
                } else {
                    if (seen[slot] == id || std::find(extra.begin(), extra.end(), id) != extra.end()) return;
                    extra.push_back(id);
                }
                visit(prisms_[id]);
            });
        });
    }
    V3 origin(uint32_t model) const { return models_[model].origin; }
};

template <class F> void Collider::search(int meshIdx, V3 lo, V3 hi, F&& visit) const {
    around_.meshes[meshIdx].kcl->search(lo, hi, visit);
}

/// Flattened octree of one mesh: (triangle, octree cell) pairs for a box around each grid
/// cell. Without a region the single list holds the whole mesh, for small moving objects.
struct GridStore {
    Grid view;
    std::vector<uint32_t> start{0};
    std::vector<Entry> items;
    std::vector<Leaf> leaves;

    GridStore(const Kcl& kcl, const V3* lo, const V3* hi) {
        std::unordered_map<uint64_t, uint32_t> known;  // list offset and model to leaf
        const auto collect = [&](V3 a, V3 b, const auto& keep) {
            kcl.cells(a, b, [&](uint32_t model, uint32_t x, uint32_t y, uint32_t z, uint32_t width, uint32_t at) {
                const uint64_t key = (uint64_t(x) << 40 | uint64_t(y) << 20 | z) ^ uint64_t(model) << 60;
                uint32_t leaf = ~0u;
                kcl.list(model, at, [&](uint32_t id) {
                    if (!keep(kcl.prisms()[id])) return;
                    if (leaf == ~0u) {
                        const auto [it, fresh] = known.try_emplace(key, uint32_t(leaves.size()));
                        // Coordinates are truncated: (-1, 0) still falls in the first cell.
                        const auto low = [](uint32_t v) { return v ? float(v) : -0.99999994f; };
                        if (fresh)
                            leaves.push_back({kcl.origin(model), {low(x), low(y), low(z)},
                                              {float(x + width), float(y + width), float(z + width)}});
                        leaf = it->second;
                    }
                    items.push_back({id, leaf});
                });
            });
            std::stable_sort(items.begin() + start.back(), items.end(),
                             [](Entry a, Entry b) { return a.prism < b.prism; });
            start.push_back(uint32_t(items.size()));
        };
        if (!lo) {
            const float far = 1e6f;
            collect({-far, -far, -far}, {far, far, far}, [](const Prism&) { return true; });
        } else {
            view.origin = *lo;
            for (int i = 0; i < 3; ++i) view.size[i] = std::max(1, int(std::ceil(((*hi)[i] - (*lo)[i]) / Grid::cell)));
            const V3 half{Grid::cell / 2 + Grid::wide, Grid::cell / 2 + Grid::tall, Grid::cell / 2 + Grid::wide};
            for (int z = 0; z < view.size[2]; ++z)
                for (int y = 0; y < view.size[1]; ++y)
                    for (int x = 0; x < view.size[0]; ++x) {
                        const V3 middle = *lo + V3{float(x) + .5f, float(y) + .5f, float(z) + .5f} * Grid::cell;
                        collect(middle - half, middle + half, [&](const Prism& t) { return reachable(t, middle, half); });
                    }
        }
        view.start = start.data();
        view.items = items.data();
        view.leaves = leaves.data();
    }
    GridStore(const GridStore&) = delete;
};
}  // namespace smo
