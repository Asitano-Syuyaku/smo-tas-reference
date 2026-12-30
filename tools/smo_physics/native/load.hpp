#pragma once
// Reads the scene file of search.py's Batch.export. `place` copies an array to where the kernels run.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <thread>
#include <unordered_map>
#include <vector>
#if defined(__unix__) || defined(__APPLE__)
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "batch.hpp"

namespace smo {
struct SceneFile {
    struct MeshRecord { uint32_t first, grid; float reach; };
    struct GridRecord { V3 origin; int size[3]; uint32_t start, items, leaves; };
    struct CapBvhMeta {
        uint32_t rayNodeOff = 0, rayNodeCount = 0, rayTriOff = 0, rayFbStart = 0, rayFbCount = 0;
        uint32_t sphNodeOff = 0, sphNodeCount = 0, sphTriOff = 0, sphFbStart = 0, sphFbCount = 0;
        uint32_t count = 0;
        float sphMaxR = 0;
    };
    struct GridMeta {
        uint32_t startOff = 0, runOff = 0, spanOff = 0, poolOff = 0;
        uint32_t innerStartOff = 0, innerRunOff = 0;
        Grid::Tiles tiles{};
        V3 leafOrigin{};
        bool widePool = false;
        bool singleOrigin = false;
        bool uniformRunOrigins = false;
        bool hasInner = false;
    };
    std::vector<MeshRecord> records;
    std::vector<Prism> prisms;
    std::vector<PrismHot> hotPrisms;
    std::vector<GridRecord> grids;
    std::vector<uint32_t> starts;
    std::vector<Entry> items;
    std::vector<Leaf> leaves;
    std::vector<LeafBox> leafBoxes;
    std::vector<Part> parts;
    std::vector<Player> seeds;
    std::vector<int> offsets;
    std::vector<V2> sticks;
    std::vector<int> counts;  // parts per frame, frames
    std::vector<uint32_t> runStarts;
    std::vector<Run> runs;
    std::vector<uint32_t> innerStarts;
    std::vector<Run> innerRuns;
    std::vector<LeafSpan> overflowSpans;
    std::vector<uint16_t> leafPool16;
    std::vector<uint32_t> leafPool32;
    std::vector<GridMeta> gridMeta;
    std::vector<BvhNode> capRayNodes, capSphNodes;
    std::vector<uint32_t> capRayTris, capSphTris;
    std::vector<CapBvhMeta> capMeta;

    bool tooLarge = false;

    explicit SceneFile(const char* path) {
        const Entry* rawItems = nullptr;
        size_t rawItemCount = 0;
#if defined(__unix__) || defined(__APPLE__)
        const int fd = ::open(path, O_RDONLY);
        struct stat st{};
        if (fd < 0 || ::fstat(fd, &st) != 0) std::exit(1);
        const size_t fileLen = size_t(st.st_size);
        const uint8_t* mapped = fileLen ? static_cast<const uint8_t*>(::mmap(nullptr, fileLen, PROT_READ, MAP_PRIVATE, fd, 0)) : nullptr;
        if (fileLen && mapped == MAP_FAILED) { ::close(fd); std::exit(1); }
        size_t pos = 0;
        const auto copyVec = [&](auto& v) {
            using T = typename std::decay_t<decltype(v)>::value_type;
            uint64_t n = 0;
            uint32_t size = 0;
            if (pos + 12 > fileLen) std::exit(1);
            std::memcpy(&n, mapped + pos, 8);
            std::memcpy(&size, mapped + pos + 8, 4);
            pos += 12;
            if (size != sizeof(T)) {
                std::fprintf(stderr, "bad scene: element size %u, expected %zu\n", size, sizeof(T));
                std::exit(1);
            }
            const size_t bytes = size_t(n) * sizeof(T);
            if (pos + bytes > fileLen) std::exit(1);
            v.resize(size_t(n));
            if (bytes) std::memcpy(v.data(), mapped + pos, bytes);
            pos += bytes;
        };
        const auto viewItems = [&]() {
            uint64_t n = 0;
            uint32_t size = 0;
            if (pos + 12 > fileLen) std::exit(1);
            std::memcpy(&n, mapped + pos, 8);
            std::memcpy(&size, mapped + pos + 8, 4);
            pos += 12;
            if (size != sizeof(Entry)) {
                std::fprintf(stderr, "bad scene: element size %u, expected %zu\n", size, sizeof(Entry));
                std::exit(1);
            }
            const size_t bytes = size_t(n) * sizeof(Entry);
            if (pos + bytes > fileLen) std::exit(1);
            rawItems = reinterpret_cast<const Entry*>(mapped + pos);
            rawItemCount = size_t(n);
            pos += bytes;
        };
        copyVec(records), copyVec(prisms), copyVec(grids), copyVec(starts), viewItems(), copyVec(leaves);
        copyVec(parts), copyVec(seeds), copyVec(offsets), copyVec(sticks), copyVec(counts);
#else
        std::ifstream in(path, std::ios::binary);
        read(in, records), read(in, prisms), read(in, grids), read(in, starts), read(in, items), read(in, leaves);
        read(in, parts), read(in, seeds), read(in, offsets), read(in, sticks), read(in, counts);
        rawItems = items.data();
        rawItemCount = items.size();
#endif
        // The prepared lists allow for rounding by fixed margins, which hold for the size of a stage.
        const auto large = [](V3 v) { return !(std::fabs(v.x) < 262144 && std::fabs(v.y) < 262144 && std::fabs(v.z) < 262144); };
        for (const auto& p : prisms) if (large(p.vertex[0]) || large(p.vertex[1]) || large(p.vertex[2])) tooLarge = true;
        for (const auto& g : grids) if (large(g.origin)) tooLarge = true;
        if (tooLarge) {
#if defined(__unix__) || defined(__APPLE__)
            if (mapped) ::munmap(const_cast<uint8_t*>(mapped), fileLen);
            ::close(fd);
#endif
            std::fprintf(stderr, "coordinates beyond 262144 are not supported\n");
            std::exit(2);
        }
        buildHotAndLeaves();
        std::thread bvhThread([this] { buildCapBvhs(); });
        buildRuns(rawItems, rawItemCount);
#if defined(__unix__) || defined(__APPLE__)
        if (mapped) ::munmap(const_cast<uint8_t*>(mapped), fileLen);
        ::close(fd);
#else
        std::vector<Entry>().swap(items);
#endif
        buildInnerRuns();
        bvhThread.join();
    }
    template <class Place> const Mesh* meshes(Place&& place) const {
        const Prism* p = place(prisms);
        const PrismHot* hp = place(hotPrisms);
        const uint32_t* rs = place(runStarts);
        const Run* r = place(runs);
        const uint32_t* irs = innerStarts.empty() ? nullptr : place(innerStarts);
        const Run* ir = innerRuns.empty() ? nullptr : place(innerRuns);
        const LeafSpan* osp = overflowSpans.empty() ? nullptr : place(overflowSpans);
        const uint16_t* lp16 = leafPool16.empty() ? nullptr : place(leafPool16);
        const uint32_t* lp32 = leafPool32.empty() ? nullptr : place(leafPool32);
        const Leaf* l = place(leaves);
        const LeafBox* lb = leafBoxes.empty() ? nullptr : place(leafBoxes);
        const BvhNode* rn = capRayNodes.empty() ? nullptr : place(capRayNodes);
        const uint32_t* rt = capRayTris.empty() ? nullptr : place(capRayTris);
        const BvhNode* sn = capSphNodes.empty() ? nullptr : place(capSphNodes);
        const uint32_t* st = capSphTris.empty() ? nullptr : place(capSphTris);
        std::vector<Grid> all(grids.size());
        for (size_t k = 0; k < all.size(); ++k) {
            all[k].origin = grids[k].origin;
            for (int d = 0; d < 3; ++d) all[k].size[d] = grids[k].size[d];
            const GridMeta& gm = gridMeta[k];
            all[k].start = rs + gm.startOff;
            all[k].items = nullptr;
            all[k].leaves = l + grids[k].leaves;
            all[k].runs = r + gm.runOff;
            all[k].innerStart = gm.hasInner ? irs + gm.innerStartOff : nullptr;
            all[k].innerRuns = gm.hasInner ? ir + gm.innerRunOff : nullptr;
            all[k].overflowSpans = osp ? osp + gm.spanOff : nullptr;
            all[k].leafPool16 = gm.widePool ? nullptr : (lp16 ? lp16 + gm.poolOff : nullptr);
            all[k].leafPool32 = gm.widePool ? (lp32 ? lp32 + gm.poolOff : nullptr) : nullptr;
            all[k].leafBoxes = lb ? lb + grids[k].leaves : nullptr;
            all[k].tiles = gm.tiles;
            all[k].leafOrigin = gm.leafOrigin;
            all[k].singleOrigin = gm.singleOrigin;
            all[k].uniformRunOrigins = gm.uniformRunOrigins;
        }
        const Grid* g = place(all);
        std::vector<Mesh> out;
        out.reserve(records.size());
        for (size_t k = 0; k < records.size(); ++k) {
            const auto& r = records[k];
            const CapBvh bvh = k < capMeta.size() ? capView(capMeta[k], rn, rt, sn, st) : CapBvh{};
            out.push_back({p + r.first, r.reach, g + r.grid, nullptr, hp + r.first, bvh});
        }
        return place(out);
    }

private:
    void buildHotAndLeaves() {
        hotPrisms.resize(prisms.size());
        for (size_t i = 0; i < prisms.size(); ++i)
            hotPrisms[i] = PrismHot::from(prisms[i]);
        leafBoxes.resize(leaves.size());
        for (size_t i = 0; i < leaves.size(); ++i)
            leafBoxes[i] = {leaves[i].lo, leaves[i].hi};
    }

    void buildRuns(const Entry* rawItems, size_t rawItemCount) {
        gridMeta.resize(grids.size());
        runStarts.reserve(starts.size());
        runs.reserve(rawItemCount / 4 + 64);
        leafPool16.reserve(1 << 20);
        struct Slot { uint64_t hash; uint32_t pack; };
        const unsigned hw = std::min(std::max(1u, std::thread::hardware_concurrency()), 8u);

        struct ChunkOut {
            std::vector<uint32_t> runStarts;
            std::vector<Run> runs;
            std::vector<LeafSpan> overflowSpans;
            std::vector<uint16_t> leafPool16;
            std::vector<uint32_t> leafPool32;
            bool uniformRunOrigins = true;
        };

        const auto processRange = [](uint32_t c0, uint32_t c1, const Entry* gItems, const uint32_t* gStarts,
                                     const Leaf* gLeaves, bool wide, bool singleOrigin, ChunkOut& out) {
            out.runStarts.reserve(c1 - c0);
            const uint32_t approxItems = c1 > c0 ? gStarts[c1] - gStarts[c0] : 0;
            out.runs.reserve(approxItems / 4 + 64);
            size_t cap = 2048;
            std::vector<Slot> table(cap, {0, 0xffffffffu});
            size_t used = 0;
            const auto rehash = [&]() {
                std::vector<Slot> next(cap * 2, {0, 0xffffffffu});
                const size_t mask = next.size() - 1;
                for (const Slot& sl : table) {
                    if (sl.pack == 0xffffffffu) continue;
                    size_t pos = size_t(sl.hash) & mask;
                    while (next[pos].pack != 0xffffffffu) pos = (pos + 1) & mask;
                    next[pos] = sl;
                }
                table.swap(next);
                cap = table.size();
            };

            for (uint32_t c = c0; c < c1; ++c) {
                out.runStarts.push_back(uint32_t(out.runs.size()));
                const uint32_t s0 = gStarts[c], s1 = gStarts[c + 1];
                for (uint32_t k = s0; k < s1;) {
                    const uint32_t prism = gItems[k].prism;
                    uint32_t next = k + 1;
                    while (next < s1 && gItems[next].prism == prism) ++next;
                    const uint32_t len = next - k;
                    uint32_t pack;
                    if (len == 1 && gItems[k].leaf < 0x02000000u) {
                        pack = (1u << 25) | gItems[k].leaf;
                    } else {
                        uint64_t h = uint64_t(len) * 0x9e3779b97f4a7c15ull;
                        for (uint32_t j = k; j < next; ++j)
                            h = (h ^ gItems[j].leaf) * 0xbf58476d1ce4e5b9ull;
                        h ^= h >> 31;
                        if (used * 2 >= cap) rehash();
                        const size_t mask = cap - 1;
                        size_t pos = size_t(h) & mask;
                        bool found = false;
                        while (table[pos].pack != 0xffffffffu) {
                            if (table[pos].hash == h) {
                                const uint32_t cand = table[pos].pack;
                                uint32_t cLen = cand >> 25, cFirst = cand & 0x01ffffffu;
                                if (cLen == 0) {
                                    const LeafSpan sp = out.overflowSpans[cFirst];
                                    cFirst = sp.first;
                                    cLen = sp.count;
                                }
                                if (cLen == len) {
                                    bool eq = true;
                                    if (!wide) {
                                        const uint16_t* pl = out.leafPool16.data() + cFirst;
                                        for (uint32_t j = 0; j < len; ++j)
                                            if (uint32_t(pl[j]) != gItems[k + j].leaf) { eq = false; break; }
                                    } else {
                                        const uint32_t* pl = out.leafPool32.data() + cFirst;
                                        for (uint32_t j = 0; j < len; ++j)
                                            if (pl[j] != gItems[k + j].leaf) { eq = false; break; }
                                    }
                                    if (eq) {
                                        pack = cand;
                                        found = true;
                                        break;
                                    }
                                }
                            }
                            pos = (pos + 1) & mask;
                        }
                        if (!found) {
                            const uint32_t first = uint32_t(wide ? out.leafPool32.size() : out.leafPool16.size());
                            const V3 o0 = gLeaves[gItems[k].leaf].origin;
                            if (!wide) {
                                for (uint32_t j = k; j < next; ++j) {
                                    const uint32_t lf = gItems[j].leaf;
                                    out.leafPool16.push_back(uint16_t(lf));
                                    if (!singleOrigin && out.uniformRunOrigins) {
                                        const V3 oj = gLeaves[lf].origin;
                                        if (oj.x != o0.x || oj.y != o0.y || oj.z != o0.z) out.uniformRunOrigins = false;
                                    }
                                }
                            } else {
                                for (uint32_t j = k; j < next; ++j) {
                                    const uint32_t lf = gItems[j].leaf;
                                    out.leafPool32.push_back(lf);
                                    if (!singleOrigin && out.uniformRunOrigins) {
                                        const V3 oj = gLeaves[lf].origin;
                                        if (oj.x != o0.x || oj.y != o0.y || oj.z != o0.z) out.uniformRunOrigins = false;
                                    }
                                }
                            }
                            if (len >= 2 && len <= 126 && first < 0x02000000u) {
                                pack = (len << 25) | first;
                            } else {
                                const uint32_t ovIdx = uint32_t(out.overflowSpans.size());
                                out.overflowSpans.push_back({first, len});
                                pack = ovIdx;
                            }
                            table[pos] = {h, pack};
                            ++used;
                        }
                    }
                    out.runs.push_back({prism, pack});
                    k = next;
                }
            }
        };

        for (size_t g = 0; g < grids.size(); ++g) {
            const GridRecord& gr = grids[g];
            const uint32_t ncells = gr.size[0] ? uint32_t(gr.size[0]) * gr.size[1] * gr.size[2] : 1;
            const uint32_t nleaves = (g + 1 < grids.size() ? grids[g + 1].leaves : uint32_t(leaves.size())) - gr.leaves;
            const Entry* gItems = rawItems + gr.items;
            const uint32_t* gStarts = starts.data() + gr.start;
            const bool wide = nleaves > 65536u;

            GridMeta& gm = gridMeta[g];
            gm.startOff = uint32_t(runStarts.size());
            gm.runOff = uint32_t(runs.size());
            gm.spanOff = uint32_t(overflowSpans.size());
            gm.poolOff = uint32_t(wide ? leafPool32.size() : leafPool16.size());
            gm.widePool = wide;
            const Leaf* gLeaves = leaves.data() + gr.leaves;
            gm.singleOrigin = nleaves > 0;
            if (nleaves > 0) {
                gm.leafOrigin = gLeaves[0].origin;
                for (uint32_t li = 1; li < nleaves; ++li) {
                    const V3 o = gLeaves[li].origin;
                    if (o.x != gm.leafOrigin.x || o.y != gm.leafOrigin.y || o.z != gm.leafOrigin.z) {
                        gm.singleOrigin = false;
                        break;
                    }
                }
            }
            gm.uniformRunOrigins = true;

            const uint32_t gTotalItems = gStarts[ncells] - gStarts[0];
            const unsigned nChunks = (ncells >= 2048 && gTotalItems >= 200000 && hw > 1) ? hw : 1u;
            std::vector<ChunkOut> chunks(nChunks);
            if (nChunks == 1) {
                processRange(0, ncells, gItems, gStarts, gLeaves, wide, gm.singleOrigin, chunks[0]);
            } else {
                std::vector<std::thread> workers;
                workers.reserve(nChunks);
                for (unsigned t = 0; t < nChunks; ++t) {
                    const uint32_t c0 = uint32_t(uint64_t(t) * ncells / nChunks);
                    const uint32_t c1 = uint32_t(uint64_t(t + 1) * ncells / nChunks);
                    workers.emplace_back([&, t, c0, c1] {
                        processRange(c0, c1, gItems, gStarts, gLeaves, wide, gm.singleOrigin, chunks[t]);
                    });
                }
                for (auto& w : workers) w.join();
            }

            for (unsigned t = 0; t < nChunks; ++t) {
                const ChunkOut& ch = chunks[t];
                gm.uniformRunOrigins &= ch.uniformRunOrigins;
                const uint32_t runBase = uint32_t(runs.size()) - gm.runOff;
                const uint32_t poolBase = uint32_t((wide ? leafPool32.size() : leafPool16.size()) - gm.poolOff);
                const uint32_t ovBase = uint32_t(overflowSpans.size() - gm.spanOff);
                for (uint32_t rs : ch.runStarts) runStarts.push_back(runBase + rs);
                if (!wide) leafPool16.insert(leafPool16.end(), ch.leafPool16.begin(), ch.leafPool16.end());
                else leafPool32.insert(leafPool32.end(), ch.leafPool32.begin(), ch.leafPool32.end());
                for (LeafSpan sp : ch.overflowSpans) overflowSpans.push_back({sp.first + poolBase, sp.count});
                if (poolBase == 0 && ovBase == 0) {
                    runs.insert(runs.end(), ch.runs.begin(), ch.runs.end());
                } else {
                    const size_t oldSz = runs.size();
                    runs.resize(oldSz + ch.runs.size());
                    for (size_t i = 0; i < ch.runs.size(); ++i) {
                        Run r = ch.runs[i];
                        const uint32_t cnt = r.pack >> 25;
                        const uint32_t idx = r.pack & 0x01ffffffu;
                        if (cnt == 0) {
                            r.pack = ovBase + idx;
                        } else if (cnt >= 2) {
                            const uint32_t nidx = poolBase + idx;
                            if (nidx < 0x02000000u) r.pack = (cnt << 25) | nidx;
                            else {
                                const uint32_t ovIdx = uint32_t(overflowSpans.size()) - gm.spanOff;
                                overflowSpans.push_back({nidx, cnt});
                                r.pack = ovIdx;
                            }
                        }
                        runs[oldSz + i] = r;
                    }
                }
            }
            runStarts.push_back(uint32_t(runs.size()) - gm.runOff);
        }
    }

    // Large secondary meshes might otherwise visit hundreds of prisms for every
    // query. Bound the preprocessing cost and retain the complete list for misses.
    bool tileMesh(size_t g) {
        const GridRecord& gr = grids[g];
        GridMeta& gm = gridMeta[g];
        const uint32_t n = runStarts[gm.startOff+1];
        if (n < 8 || !gm.singleOrigin) return false;
        const size_t end = g+1 < grids.size() ? grids[g+1].leaves : leaves.size();
        LeafBox bounds = leafBoxes[gr.leaves];
        for (size_t j = gr.leaves+1; j < end; ++j)
            for (int d = 0; d < 3; ++d) {
                bounds.lo[d] = least(bounds.lo[d],leafBoxes[j].lo[d]);
                bounds.hi[d] = most(bounds.hi[d],leafBoxes[j].hi[d]);
            }
        Grid::Tiles t;
        t.origin = gm.leafOrigin + bounds.lo;
        t.bounds = bounds;
        uint64_t work = n;
        for (int d = 0; d < 3; ++d) {
            const float cells = std::ceil((bounds.hi[d]-bounds.lo[d])/Grid::Tiles::width);
            if (!(cells > 0 && cells <= 4096)) return false;
            t.size[d] = int(cells);
            work *= t.size[d];
            if (work > 8*1024*1024) return false;
        }
        gm.tiles = t;
        return true;
    }

    void buildInnerRuns() {
        // Map each grid index to the unique prism base offset (skip if multiple distinct meshes share one grid).
        std::vector<uint32_t> gridFirst(grids.size(), ~0u);
        std::vector<bool> gridShared(grids.size(), false);
        for (const auto& rec : records) {
            if (rec.grid >= grids.size()) continue;
            if (gridFirst[rec.grid] == ~0u) gridFirst[rec.grid] = rec.first;
            else if (gridFirst[rec.grid] != rec.first) gridShared[rec.grid] = true;
        }
        innerStarts.reserve(runStarts.size());
        innerRuns.reserve(runs.size() / 3 + 64);
        constexpr float iw = Grid::innerWide, it = Grid::innerTall, ir = Grid::innerMaxR + 1.0f;
        const auto reachableSafe = [](const PrismHot& t, V3 middle, V3 half, float r) {
#if !defined(__CUDACC__) && defined(__SSE2__)
            return reachablePre(t, middle, _mm_set1_ps(half.x), _mm_set1_ps(half.y), _mm_set1_ps(half.z),
                                _mm_set_ps(r, r, r, 0.f), _mm_set1_ps(1.1f), _mm_set1_ps(-0.f));
#else
            const V3 u = middle - t.base();
            const auto range = [&](V3 n) { return std::fabs(n.x) * half.x + std::fabs(n.y) * half.y + std::fabs(n.z) * half.z + 1.1f; };
            if (std::fabs(dot(u, t.n())) > range(t.n())) return false;
            return dot(u, t.e1()) < r + range(t.e1()) && dot(u, t.e2()) < r + range(t.e2()) && dot(u, t.e3()) - t.height() < r + range(t.e3());
#endif
        };
        const unsigned hw = std::min(std::max(1u, std::thread::hardware_concurrency()), 8u);
        for (size_t g = 0; g < grids.size(); ++g) {
            const GridRecord& gr = grids[g];
            GridMeta& gm = gridMeta[g];
            if (gridFirst[g] == ~0u || gridShared[g]) continue;
            const bool local = !gr.size[0];
            if (local && !tileMesh(g)) continue;
            const float side = local ? Grid::Tiles::width : Grid::cell;
            const V3 origin = local ? gm.tiles.origin : gr.origin;
            const int* dims = local ? gm.tiles.size : gr.size;
            Grid view{};
            view.start = runStarts.data() + gm.startOff;
            view.leaves = leaves.data() + gr.leaves;
            view.runs = runs.data() + gm.runOff;
            view.overflowSpans = overflowSpans.empty() ? nullptr : overflowSpans.data() + gm.spanOff;
            view.leafPool16 = gm.widePool ? nullptr : (leafPool16.empty() ? nullptr : leafPool16.data() + gm.poolOff);
            view.leafPool32 = gm.widePool ? (leafPool32.empty() ? nullptr : leafPool32.data() + gm.poolOff) : nullptr;
            view.leafBoxes = leafBoxes.data() + gr.leaves;
            view.leafOrigin = gm.leafOrigin;
            view.singleOrigin = gm.singleOrigin;
            view.uniformRunOrigins = gm.uniformRunOrigins;

            const PrismHot* hot = hotPrisms.data() + gridFirst[g];
            gm.innerStartOff = uint32_t(innerStarts.size());
            gm.innerRunOff = uint32_t(innerRuns.size());
            gm.hasInner = true;

            const uint32_t xy = uint32_t(dims[0]) * uint32_t(dims[1]);
            const uint32_t totalCells = xy * uint32_t(dims[2]);
            const auto runZ = [&](int z0, int z1, std::vector<uint32_t>& lStarts, std::vector<Run>& lRuns) {
                lStarts.reserve(size_t(z1 - z0) * xy);
                for (int z = z0; z < z1; ++z) {
                    uint32_t c = uint32_t(z) * xy;
                    for (int y = 0; y < dims[1]; ++y) {
                        for (int x = 0; x < dims[0]; ++x, ++c) {
                            lStarts.push_back(uint32_t(lRuns.size()));
                            const uint32_t src = local ? 0 : c;
                            const uint32_t k0 = view.start[src], k1 = view.start[src + 1];
                            if (k0 == k1) continue;
                            const V3 low{origin.x + float(x) * side,
                                         origin.y + float(y) * side,
                                         origin.z + float(z) * side};
                            const V3 ilo{low.x - iw, low.y - it, low.z - iw};
                            const V3 ihi{low.x + side + iw, low.y + side + it, low.z + side + iw};
                            const V3 imid = (ilo + ihi) * 0.5f;
                            const V3 padHalf{(ihi.x - ilo.x) * 0.5f + 1.0f,
                                             (ihi.y - ilo.y) * 0.5f + 1.0f,
                                             (ihi.z - ilo.z) * 0.5f + 1.0f};
                            if (view.singleOrigin) {
                                const V3 al = ilo - view.leafOrigin, bl = ihi - view.leafOrigin;
                                for (uint32_t k = k0; k < k1; ++k) {
                                    const Run run = view.runs[k];
                                    if (!reachableSafe(hot[run.prism], imid, padHalf, ir)) continue;
                                    if (!view.packListedLocal(run.pack, al, bl, ilo, ihi)) continue;
                                    lRuns.push_back(run);
                                }
                            } else {
                                for (uint32_t k = k0; k < k1; ++k) {
                                    const Run run = view.runs[k];
                                    if (!reachableSafe(hot[run.prism], imid, padHalf, ir)) continue;
                                    if (!view.packListed(run.pack, ilo, ihi)) continue;
                                    lRuns.push_back(run);
                                }
                            }
                        }
                    }
                }
            };

            const unsigned nChunks = (totalCells >= 1024 && dims[2] >= 2 && hw > 1) ? std::min(hw, unsigned(dims[2])) : 1u;
            if (nChunks == 1) {
                std::vector<uint32_t> ls;
                std::vector<Run> lr;
                runZ(0, dims[2], ls, lr);
                const uint32_t base = uint32_t(innerRuns.size()) - gm.innerRunOff;
                for (uint32_t s : ls) innerStarts.push_back(base + s);
                innerRuns.insert(innerRuns.end(), lr.begin(), lr.end());
            } else {
                std::vector<std::vector<uint32_t>> lStarts(nChunks);
                std::vector<std::vector<Run>> lRuns(nChunks);
                std::vector<std::thread> workers;
                workers.reserve(nChunks);
                for (unsigned t = 0; t < nChunks; ++t) {
                    const int z0 = int(uint64_t(t) * dims[2] / nChunks);
                    const int z1 = int(uint64_t(t + 1) * dims[2] / nChunks);
                    workers.emplace_back([&, t, z0, z1] { runZ(z0, z1, lStarts[t], lRuns[t]); });
                }
                for (auto& w : workers) w.join();
                for (unsigned t = 0; t < nChunks; ++t) {
                    const uint32_t base = uint32_t(innerRuns.size()) - gm.innerRunOff;
                    for (uint32_t s : lStarts[t]) innerStarts.push_back(base + s);
                    innerRuns.insert(innerRuns.end(), lRuns[t].begin(), lRuns[t].end());
                }
            }
            innerStarts.push_back(uint32_t(innerRuns.size()) - gm.innerRunOff);
        }
    }

    struct Box3 { V3 lo, hi; };

    // Exact conservative AABB of { x : |u.n| <= Rn, u.e1 <= Re, u.e2 <= Re, u.e3 <= height + Re } with u = x - base.
    // Returns false for degenerate/ultra-acute prisms, which are tested unconditionally via fallback.
    static bool exactPrismBox(const Prism& t, double Rn, double Re, Box3& out) {
        if (!(t.height > 0.f)) return false;
        struct D3 { double x, y, z; };
        const auto add = [](D3 a, D3 b) -> D3 { return {a.x + b.x, a.y + b.y, a.z + b.z}; };
        const auto mul = [](D3 a, double k) -> D3 { return {a.x * k, a.y * k, a.z * k}; };
        const auto ddot = [](D3 a, D3 b) -> double { return a.x * b.x + a.y * b.y + a.z * b.z; };
        const auto dcross = [](D3 a, D3 b) -> D3 { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; };
        const D3 n{t.n.x, t.n.y, t.n.z};
        const D3 e[3] = {{t.e1.x, t.e1.y, t.e1.z}, {t.e2.x, t.e2.y, t.e2.z}, {t.e3.x, t.e3.y, t.e3.z}};
        if (std::fabs(ddot(n, n) - 1.0) > 1e-3) return false;
        for (int i = 0; i < 3; ++i) {
            if (std::fabs(ddot(e[i], e[i]) - 1.0) > 1e-3) return false;
            if (std::fabs(ddot(e[i], n)) > 1e-3) return false;
        }
        const double rhs[3] = {Re, Re, double(t.height) + Re};
        out = {{1e30f, 1e30f, 1e30f}, {-1e30f, -1e30f, -1e30f}};
        constexpr int pairs[3][2] = {{0, 1}, {1, 2}, {2, 0}};
        for (int p = 0; p < 3; ++p) {
            const int i = pairs[p][0], j = pairs[p][1], k = 3 - i - j;
            const D3 bxc = dcross(e[i], e[j]);
            const double det = ddot(n, bxc);
            if (std::fabs(det) < 1e-3) return false;
            const D3 cxa = dcross(e[j], n);
            const D3 axb = dcross(n, e[i]);
            for (double sn : {-Rn, Rn}) {
                const D3 u = mul(add(add(mul(bxc, sn), mul(cxa, rhs[i])), mul(axb, rhs[j])), 1.0 / det);
                if (!(ddot(u, e[k]) < rhs[k] - 1e-4)) return false;
                const V3 w{float(double(t.base.x) + u.x), float(double(t.base.y) + u.y), float(double(t.base.z) + u.z)};
                for (int d = 0; d < 3; ++d) out.lo[d] = least(out.lo[d], w[d]), out.hi[d] = most(out.hi[d], w[d]);
            }
        }
        for (int d = 0; d < 3; ++d) {
            out.lo[d] -= 0.5f;
            out.hi[d] += 0.5f;
            if (double(out.hi[d]) - double(out.lo[d]) > 20000.0) return false;
        }
        for (int v = 0; v < 3; ++v)
            for (int d = 0; d < 3; ++d)
                if (t.vertex[v][d] < out.lo[d] || t.vertex[v][d] > out.hi[d]) return false;
        return true;
    }

    struct BuildItem { uint32_t idx; Box3 box; V3 mid; };

    static uint32_t buildRec(std::vector<BuildItem>& items, uint32_t begin, uint32_t end, int depth,
                             std::vector<BvhNode>& nodes, std::vector<uint32_t>& tris, uint32_t triBase) {
        Box3 bounds{{1e30f, 1e30f, 1e30f}, {-1e30f, -1e30f, -1e30f}};
        Box3 cbounds{{1e30f, 1e30f, 1e30f}, {-1e30f, -1e30f, -1e30f}};
        for (uint32_t i = begin; i < end; ++i) {
            for (int d = 0; d < 3; ++d) {
                bounds.lo[d] = least(bounds.lo[d], items[i].box.lo[d]);
                bounds.hi[d] = most(bounds.hi[d], items[i].box.hi[d]);
                cbounds.lo[d] = least(cbounds.lo[d], items[i].mid[d]);
                cbounds.hi[d] = most(cbounds.hi[d], items[i].mid[d]);
            }
        }
        const uint32_t myIdx = uint32_t(nodes.size());
        nodes.push_back({bounds.lo, bounds.hi, 0, 0});
        const uint32_t count = end - begin;
        if (count <= 8 || depth >= 28) {
            const uint32_t start = uint32_t(tris.size()) - triBase;
            for (uint32_t i = begin; i < end; ++i) tris.push_back(items[i].idx);
            nodes[myIdx].left = 0x80000000u | start;
            nodes[myIdx].right = count;
            return myIdx;
        }
        int axis = 0;
        float span = cbounds.hi[0] - cbounds.lo[0];
        for (int d = 1; d < 3; ++d) {
            const float s = cbounds.hi[d] - cbounds.lo[d];
            if (s > span) span = s, axis = d;
        }
        uint32_t mid = begin + count / 2;
        if (span > 0.f) {
            const float split = 0.5f * (cbounds.lo[axis] + cbounds.hi[axis]);
            auto it = std::partition(items.begin() + begin, items.begin() + end,
                                     [axis, split](const BuildItem& x) { return x.mid[axis] < split; });
            mid = uint32_t(it - items.begin());
        }
        if (mid == begin || mid == end) {
            mid = begin + count / 2;
            std::nth_element(items.begin() + begin, items.begin() + mid, items.begin() + end,
                             [axis](const BuildItem& a, const BuildItem& b) { return a.mid[axis] < b.mid[axis]; });
        }
        const uint32_t left = buildRec(items, begin, mid, depth + 1, nodes, tris, triBase);
        const uint32_t right = buildRec(items, mid, end, depth + 1, nodes, tris, triBase);
        nodes[myIdx].left = left;
        nodes[myIdx].right = right;
        return myIdx;
    }

    static void buildOne(const Prism* base, uint32_t n, double Rn, double Re,
                         std::vector<BvhNode>& nodes, std::vector<uint32_t>& tris,
                         uint32_t& nodeOff, uint32_t& nodeCount, uint32_t& triOff,
                         uint32_t& fbStart, uint32_t& fbCount) {
        std::vector<BuildItem> items;
        items.reserve(n);
        std::vector<uint32_t> fallback;
        for (uint32_t j = 0; j < n; ++j) {
            Box3 b;
            if (exactPrismBox(base[j], Rn, Re, b)) {
                items.push_back({j, b, (b.lo + b.hi) * 0.5f});
            } else {
                fallback.push_back(j);
            }
        }
        nodeOff = uint32_t(nodes.size());
        triOff = uint32_t(tris.size());
        if (!items.empty()) {
            // Node indices are stored relative to nodeOff!
            std::vector<BvhNode> localNodes;
            localNodes.reserve(items.size() / 4 + 16);
            buildRec(items, 0, uint32_t(items.size()), 0, localNodes, tris, triOff);
            nodeCount = uint32_t(localNodes.size());
            nodes.insert(nodes.end(), localNodes.begin(), localNodes.end());
        } else {
            nodeCount = 0;
        }
        fbStart = uint32_t(tris.size()) - triOff;
        fbCount = uint32_t(fallback.size());
        tris.insert(tris.end(), fallback.begin(), fallback.end());
    }

public:
    // The search packs indices for many meshes. Replays can use the same
    // builder with a single mesh and keep the original octree for collisions.
    static CapBvhMeta appendCapIndex(const Prism* base, uint32_t n,
                                     std::vector<BvhNode>& capRayNodes, std::vector<uint32_t>& capRayTris,
                                     std::vector<BvhNode>& capSphNodes, std::vector<uint32_t>& capSphTris) {
        CapBvhMeta m{};
        m.count = n;
        m.sphMaxR = 60.5f;
        buildOne(base, n, 1.0, 0.1,
                 capRayNodes, capRayTris, m.rayNodeOff, m.rayNodeCount, m.rayTriOff, m.rayFbStart, m.rayFbCount);
        buildOne(base, n, 61.5, 61.5,
                 capSphNodes, capSphTris, m.sphNodeOff, m.sphNodeCount, m.sphTriOff, m.sphFbStart, m.sphFbCount);
        return m;
    }
    static CapBvh capView(const CapBvhMeta& m, const BvhNode* rn, const uint32_t* rt,
                          const BvhNode* sn, const uint32_t* st) {
        CapBvh bvh{};
        bvh.rayNodes = m.rayNodeCount ? rn + m.rayNodeOff : nullptr;
        bvh.rayTris = rt ? rt + m.rayTriOff : nullptr;
        bvh.rayNodeCount = m.rayNodeCount;
        bvh.rayFallbackStart = m.rayFbStart;
        bvh.rayFallbackCount = m.rayFbCount;
        bvh.sphNodes = m.sphNodeCount ? sn + m.sphNodeOff : nullptr;
        bvh.sphTris = st ? st + m.sphTriOff : nullptr;
        bvh.sphNodeCount = m.sphNodeCount;
        bvh.sphFallbackStart = m.sphFbStart;
        bvh.sphFallbackCount = m.sphFbCount;
        bvh.count = m.count;
        bvh.sphMaxR = m.sphMaxR;
        return bvh;
    }

private:
    void buildCapBvhs() {
        capMeta.assign(records.size(), CapBvhMeta{});
        // Map each unique record.first to its prism count (from offsets[0..offsets.size()-1]).
        std::unordered_map<uint32_t, CapBvhMeta> built;
        const size_t uniqueMeshes = std::min(records.size(), offsets.size());
        for (size_t k = 0; k < uniqueMeshes; ++k) {
            const uint32_t first = records[k].first;
            const int n = offsets[k];
            if (n <= 0 || size_t(first) + size_t(n) > prisms.size()) continue;
            auto it = built.find(first);
            if (it == built.end()) {
                const auto m = appendCapIndex(prisms.data()+first, uint32_t(n), capRayNodes, capRayTris, capSphNodes, capSphTris);
                it = built.emplace(first, m).first;
            }
            capMeta[k] = it->second;
        }
        for (size_t k = uniqueMeshes; k < records.size(); ++k) {
            auto it = built.find(records[k].first);
            if (it != built.end()) capMeta[k] = it->second;
        }
    }

    template <class T> static void read(std::istream& in, std::vector<T>& v) {
        uint64_t n = 0;
        uint32_t size = 0;
        in.read(reinterpret_cast<char*>(&n), 8).read(reinterpret_cast<char*>(&size), 4);
        if (!in || size != sizeof(T)) {
            std::fprintf(stderr, "bad scene: element size %u, expected %zu\n", size, sizeof(T));
            std::exit(1);
        }
        v.resize(n);
        if (!in.read(reinterpret_cast<char*>(v.data()), std::streamsize(n * sizeof(T)))) std::exit(1);
    }
};
}  // namespace smo
