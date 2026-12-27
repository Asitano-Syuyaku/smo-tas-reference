#pragma once
// Reads the scene file of search.py's Batch.export. `place` copies an array to where the kernels run.
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <vector>

#include "batch.hpp"

namespace smo {
struct SceneFile {
    struct MeshRecord { uint32_t first, grid; float reach; };
    struct GridRecord { V3 origin; int size[3]; uint32_t start, items, leaves; };
    std::vector<MeshRecord> records;
    std::vector<Prism> prisms;
    std::vector<GridRecord> grids;
    std::vector<uint32_t> starts;
    std::vector<Entry> items;
    std::vector<Leaf> leaves;
    std::vector<Part> parts;
    std::vector<Player> seeds;
    std::vector<int> offsets;
    std::vector<V2> sticks;
    std::vector<int> counts;  // parts per frame, frames

    explicit SceneFile(const char* path) {
        std::ifstream in(path, std::ios::binary);
        read(in, records), read(in, prisms), read(in, grids), read(in, starts), read(in, items), read(in, leaves);
        read(in, parts), read(in, seeds), read(in, offsets), read(in, sticks), read(in, counts);
    }
    template <class Place> const Mesh* meshes(Place&& place) const {
        const Prism* p = place(prisms);
        const uint32_t* s = place(starts);
        const Entry* i = place(items);
        const Leaf* l = place(leaves);
        std::vector<Grid> all(grids.size());
        for (size_t k = 0; k < all.size(); ++k) {
            all[k].origin = grids[k].origin;
            for (int d = 0; d < 3; ++d) all[k].size[d] = grids[k].size[d];
            all[k].start = s + grids[k].start, all[k].items = i + grids[k].items, all[k].leaves = l + grids[k].leaves;
        }
        const Grid* g = place(all);
        std::vector<Mesh> out;
        for (const auto& r : records) out.push_back({p + r.first, r.reach, g + r.grid, nullptr});
        return place(out);
    }

private:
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
