// Batch simulation on one GPU. The kernels compile the same headers as the CPU.
//   nvcc -O3 -std=c++17 -fmad=false cuda.cu -o batch && ./batch scene.bin programs.bin out.bin
// Contraction stays off, so results match the CPU bit for bit.
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <vector>

#include "batch.hpp"

using namespace smo;

template <class T> T* upload(const std::vector<T>& v) {
    T* p = nullptr;
    if (cudaMalloc(&p, v.size() * sizeof(T) + 1) || cudaMemcpy(p, v.data(), v.size() * sizeof(T), cudaMemcpyHostToDevice)) {
        std::fprintf(stderr, "GPU allocation failed\n");
        std::exit(1);
    }
    return p;
}
template <class T> std::vector<T> read(std::istream& in) {
    uint64_t n = 0;
    uint32_t size = 0;
    in.read(reinterpret_cast<char*>(&n), 8).read(reinterpret_cast<char*>(&size), 4);
    if (!in || size != sizeof(T)) {
        std::fprintf(stderr, "bad input: element size %u, expected %zu\n", size, sizeof(T));
        std::exit(1);
    }
    std::vector<T> v(n);
    if (!in.read(reinterpret_cast<char*>(v.data()), n * sizeof(T))) std::exit(1);
    return v;
}

__global__ void run(Scene scene, const Program* programs, Outcome* out, long count, unsigned long long* next, int chunk) {
    // Idle threads fetch more work: trajectories end at very different times.
    Collider solver;
    for (;;) {
        const long first = long(atomicAdd(next, (unsigned long long)chunk));
        if (first >= count) return;
        for (long i = first; i < first + chunk && i < count; ++i) out[i] = simulate(scene, programs[i], solver);
    }
}

int main(int argc, char** argv) {
    if (argc < 4) return std::fprintf(stderr, "usage: batch scene programs out [threads [repeat to this many]]\n"), 2;
    std::ifstream in(argv[1], std::ios::binary), work(argv[2], std::ios::binary);
    // Layout written by search.py: meshes as offsets into one prism array, then the rest.
    struct MeshRecord { uint32_t first, grid; float reach; };
    struct GridRecord { V3 origin; int size[3]; uint32_t start, items, leaves; };
    const auto records = read<MeshRecord>(in);
    const auto prisms = read<Prism>(in);
    const auto gridRecords = read<GridRecord>(in);
    const auto starts = read<uint32_t>(in);
    const auto items = read<Entry>(in);
    const auto leaves = read<Leaf>(in);
    const auto parts = read<Part>(in);
    const auto seeds = read<Player>(in);
    const auto offsets = read<int>(in);
    const auto sticks = read<V2>(in);
    const auto counts = read<int>(in);  // parts per frame, frames
    auto programs = read<Program>(work);
    // For timing, repeat a short list until it fills the GPU.
    const size_t wanted = argc > 5 ? std::strtoull(argv[5], nullptr, 10) : programs.size(), given = programs.size();
    for (size_t i = given; i < wanted; ++i) programs.push_back(programs[i - given]);

    const Prism* devicePrisms = upload(prisms);
    const uint32_t* deviceStarts = upload(starts);
    const Entry* deviceItems = upload(items);
    const Leaf* deviceLeaves = upload(leaves);
    std::vector<Grid> grids(gridRecords.size());
    for (size_t i = 0; i < grids.size(); ++i) {
        const auto& g = gridRecords[i];
        grids[i].origin = g.origin;
        for (int k = 0; k < 3; ++k) grids[i].size[k] = g.size[k];
        grids[i].start = deviceStarts + g.start;
        grids[i].items = deviceItems + g.items;
        grids[i].leaves = deviceLeaves + g.leaves;
    }
    const Grid* deviceGrids = upload(grids);
    std::vector<Mesh> meshes;
    for (const auto& r : records)
        meshes.push_back({devicePrisms + r.first, r.reach, deviceGrids + r.grid, nullptr});
    Scene scene{upload(meshes), upload(parts), counts[0], counts[1], upload(seeds), upload(offsets), upload(sticks), Shapes::make(false)};

    const long total = long(programs.size());
    Outcome* out = nullptr;
    unsigned long long* next = nullptr;
    const long batch = 1 << 22;
    if (cudaMalloc(&out, std::min(batch, total) * sizeof(Outcome)) || cudaMalloc(&next, sizeof *next)) return 1;
    const int threads = argc > 4 ? std::atoi(argv[4]) : 1 << 16, block = 128;
    std::vector<Outcome> result(total);
    double seconds = 0;
    for (long at = 0; at < total; at += batch) {
        const long n = std::min(batch, total - at);
        const std::vector<Program> slice(programs.begin() + at, programs.begin() + at + n);
        Program* device = upload(slice);
        cudaMemset(next, 0, sizeof *next);
        cudaDeviceSynchronize();
        const auto begin = std::chrono::steady_clock::now();
        run<<<threads / block, block>>>(scene, device, out, n, next, 4);
        if (const auto error = cudaDeviceSynchronize()) return std::fprintf(stderr, "%s\n", cudaGetErrorString(error)), 1;
        seconds += std::chrono::duration<double>(std::chrono::steady_clock::now() - begin).count();
        cudaMemcpy(result.data() + at, out, n * sizeof(Outcome), cudaMemcpyDeviceToHost);
        cudaFree(device);
    }
    long frames = 0, bad = 0;
    for (const auto& r : result) frames += r.frames, bad += r.status != 0;
    std::ofstream(argv[3], std::ios::binary).write(reinterpret_cast<const char*>(result.data()), result.size() * sizeof(Outcome));
    std::printf("{\"trajectories\": %ld, \"frames\": %ld, \"undecided\": %ld, \"kernel_seconds\": %.4f}\n", total, frames, bad, seconds);
}
