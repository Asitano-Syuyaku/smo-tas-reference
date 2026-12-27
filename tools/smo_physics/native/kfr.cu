// Search for the route of kfr.hpp, on one GPU or (as C++) on CPU threads.
//   nvcc -O3 -std=c++17 -fmad=false -Werror cross-execution-space-call kfr.cu -o kfr
//   g++ -x c++ -O2 -std=c++17 -ffp-contract=off -DSMO_NO_OCTREE -pthread kfr.cu -o kfr
//   ./kfr scene.bin genes.txt ends FILE                            TJ frames and Players for dss
//   ./kfr scene.bin genes.txt check                                evaluate each line
//   ./kfr scene.bin genes.txt trace                                inputs and positions of the first line
//   ./kfr scene.bin genes.txt same                                 evaluate each line on the GPU and compare
//   ./kfr scene.bin genes.txt search seconds chains rounds random  best found, one per line
#include <algorithm>
#include <chrono>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <thread>

#include "load.hpp"
#include "kfr.hpp"

using namespace smo;

struct Job { KfrGene gene; uint32_t random; float heat; };
struct Done { KfrGene gene; KfrResult result; long long frames; };

static bool parse(const std::string& line, KfrGene& g) {
    const size_t bar = line.find('|');
    const char* s = line.c_str() + (bar == std::string::npos ? 0 : bar + 1);
    for (auto& x : g.v) {
        int value, used;
        if (std::sscanf(s, "%d%n", &value, &used) != 1 || value < -1 || value >= 7200) return false;
        x = int16_t(value);
        s += used;
    }
    return g.valid();
}
static void show(const KfrGene& g, const KfrResult& r) {
    std::printf("%.4f |", r.cost);
    for (auto x : g.v) std::printf(" %d", x);
    std::printf(" | stage %d frame %d tj %d p (%.2f, %.2f, %.2f) v (%.2f, %.2f, %.2f)\n",
                r.stage, r.frame, r.tj, r.p.x, r.p.y, r.p.z, r.v.x, r.v.y, r.v.z);
}
struct Printer {
    SMO_HD void operator()(int f, int stick, int change, bool jump, const Player& m) const {
#ifndef __CUDA_ARCH__
        std::printf("%d %d %d %d %d %.9g %.9g %.9g %.9g %.9g %.9g\n", f, stick, change, jump,
                    int(m.action), m.p.x, m.p.y, m.p.z, m.v.x, m.v.y, m.v.z);
#endif
    }
};
SMO_HD static void work(const Kfr& c, const Job& j, Done& out, KfrRunner& runner, int rounds) {
    runner.frames = 0;
    KfrChain chain;
    chain.run(c, runner, j.gene, Random{j.random | 1}, rounds, j.heat);
    out = {chain.best, chain.result, runner.frames};
}
#ifdef __CUDACC__
__global__ void kernel(Kfr c, const Job* jobs, Done* out, int count, int rounds) {
    const int i = blockIdx.x * blockDim.x + threadIdx.x;
    KfrRunner runner;
    if (i < count) work(c, jobs[i], out[i], runner, rounds);
}
template <class T> T* device(size_t n) {
    T* p = nullptr;
    if (cudaMalloc(&p, n * sizeof(T) + 1)) std::fprintf(stderr, "GPU allocation failed\n"), std::exit(1);
    return p;
}
#endif

int main(int argc, char** argv) {
    if (argc < 4) return 2;
    SceneFile file(argv[1]);
    std::vector<KfrGene> genes;
    std::ifstream in(argv[2]);
    for (std::string line; std::getline(in, line);) {
        KfrGene g;
        if (line.empty()) continue;
        if (!parse(line, g)) return 2;
        genes.push_back(g);
    }
    if (genes.empty() || file.sticks.size() != 7200 || file.offsets.empty()) return 2;
    // The last records are grid aliases, not new prism ranges.
    const int original = int(file.records.size()) - int(file.offsets.size());
    if (original <= 0 || file.seeds.size() != 1 || file.counts.empty() || file.counts[0] < 1) return 2;
    const auto size = [&](int mesh) {
        return (mesh+1 < original ? file.records[mesh+1].first : uint32_t(file.prisms.size())) - file.records[mesh].first;
    };
    const int count = file.counts[0];
    int ground = 0;
    for (int i = 1; i < count; ++i)
        if (size(file.parts[i].mesh) > size(file.parts[ground].mesh)) ground = i;
    file.seeds[0].body.ground.part = ground;
    auto parts = file.parts;
    for (int i = 0; i < int(file.offsets.size()); ++i) {
        if (file.records[original+i].first != file.records[file.parts[ground].mesh].first) return 2;
        parts.insert(parts.end(), file.parts.begin(), file.parts.end());
        parts[(i+1)*count+ground].mesh = original+i;
    }
    const auto course = [&](auto&& place) {
        return Kfr{file.meshes(place), place(parts), count, place(file.offsets), int(file.offsets.size()),
                   place(file.seeds), place(file.sticks), Shapes::make(false), Shapes::make(true)};
    };
    const auto hold = [&](const auto& v) {  // host copies live as long as the program
        auto* p = new std::remove_const_t<std::remove_reference_t<decltype(v)>>(v);
        return p->data();
    };
    const Kfr host = course(hold);
    const std::string mode = argv[3];
    if (mode == "check" || mode == "trace") {
        for (const KfrGene& g : genes) {
            auto runner = std::make_unique<KfrRunner>();
            show(g, mode == "trace" ? runner->all(host, g, Printer{}) : runner->all(host, g, KfrRunner::Quiet{}));
            if (mode == "trace") break;
        }
        return 0;
    }
    if (mode == "ends" || mode == "noise") {
        if (argc != 5) return 2;
        std::vector<Player> ends;
        std::vector<int> when;
        for (const KfrGene& g : genes) {
            auto runner = std::make_unique<KfrRunner>();
            const KfrResult r = runner->all(host, g, KfrRunner::Quiet{});
            if (!r.tj) continue;
            show(g, r);
            if (mode == "ends") {
                ends.push_back(runner->state.m), when.push_back(r.tj);
                continue;
            }
            Random random{12345};
            for (int i = 0; i < 32; ++i) {
                Player start = *host.start;
                for (int k = 0; k < 3; ++k) {
                    const float d = (random.unit()-.5f)*.008f;
                    start.p[k] += d, start.body.position[k] += d;
                }
                Kfr test = host;
                test.start = &start;
                const auto a = runner->all(test, g, KfrRunner::Quiet{});
                ends.push_back(runner->state.m), when.push_back(a.tj);
            }
        }
        std::ofstream out(argv[4], std::ios::binary);
        const uint32_t n = uint32_t(ends.size()), size = sizeof(Player);
        out.write(reinterpret_cast<const char*>(&n), 4).write(reinterpret_cast<const char*>(&size), 4);
        out.write(reinterpret_cast<const char*>(when.data()), std::streamsize(n * 4)).write(reinterpret_cast<const char*>(ends.data()), std::streamsize(n * sizeof(Player)));
        return out && n ? 0 : 1;
    }
    if (mode != "same" && (mode != "search" || argc != 8)) return 2;
#ifdef __CUDACC__
    const Kfr gpu = course([](const auto& v) {
        using T = std::remove_const_t<std::remove_pointer_t<decltype(v.data())>>;
        T* p = device<T>(v.size());
        cudaMemcpy(p, v.data(), v.size() * sizeof(T), cudaMemcpyHostToDevice);
        return p;
    });
#endif
    const bool same = mode == "same";
    const double seconds = same ? 0 : std::atof(argv[4]);
    const int chains = same ? int(genes.size()) : std::atoi(argv[5]), rounds = same ? 1 : std::atoi(argv[6]);
    if (chains <= 0 || rounds <= 0) return 2;
    Random random{(same ? 1u : uint32_t(std::atoi(argv[7]))) * 2654435761u | 1};
    std::vector<Job> jobs(chains);
    std::vector<Done> done(chains), elite;
#ifdef __CUDACC__
    Job* deviceJobs = device<Job>(chains);
    Done* deviceDone = device<Done>(chains);
#endif
    const auto run = [&] {
#ifdef __CUDACC__
        cudaMemcpy(deviceJobs, jobs.data(), sizeof(Job) * chains, cudaMemcpyHostToDevice);
        kernel<<<(chains + 127) / 128, 128>>>(gpu, deviceJobs, deviceDone, chains, rounds);
        if (const auto e = cudaDeviceSynchronize()) std::fprintf(stderr, "%s\n", cudaGetErrorString(e)), std::exit(1);
        cudaMemcpy(done.data(), deviceDone, sizeof(Done) * chains, cudaMemcpyDeviceToHost);
#else
        const int threads = 4;
        std::vector<std::thread> pool;
        for (int t = 0; t < threads; ++t) pool.emplace_back([&, t] {
            auto runner = std::make_unique<KfrRunner>();
            for (int i = t; i < chains; i += threads) work(host, jobs[i], done[i], *runner, rounds);
        });
        for (auto& t : pool) t.join();
#endif
    };
    if (same) {
        for (int i = 0; i < chains; ++i) jobs[i] = {genes[i], 1, 1};
        run();
        int bad = 0;
        auto runner = std::make_unique<KfrRunner>();
        for (int i = 0; i < chains; ++i) {
            const KfrResult h = runner->all(host, genes[i], KfrRunner::Quiet{});
            if (std::memcmp(&h, &done[i].result, sizeof h) && ++bad < 6) show(genes[i], h), show(genes[i], done[i].result);
        }
        std::printf("different %d of %d\n", bad, chains);
        return bad != 0;
    }
    const auto begin = std::chrono::steady_clock::now();
    const auto elapsed = [&] { return std::chrono::duration<double>(std::chrono::steady_clock::now() - begin).count(); };
    long long frames = 0, tries = 0;
    double longest = 0;
    for (int wave = 0; !wave || elapsed() + longest < seconds; ++wave) {
        const double start = elapsed();
        for (Job& j : jobs) {
            const float u = random.unit(), t = random.unit();
            const bool known = !elite.empty() && u < .8f;
            j = {known ? elite[size_t(t*t*float(elite.size()))].gene : genes[random.range(0, int(genes.size())-1)],
                 random.next(), known ? 2.f : 60.f};
        }
        run();
        for (const Done& d : done) frames += d.frames;
        tries += (long long)(chains) * rounds;
        elite.insert(elite.end(), done.begin(), done.end());
        std::sort(elite.begin(), elite.end(), [](const Done& a, const Done& b) { return a.result.cost < b.result.cost; });
        std::vector<Done> kept;
        std::map<uint32_t, int> seen;  // a few of each kind, so one does not take over
        for (const Done& d : elite) {
            if (kept.size() >= 512) break;
            const KfrGene& g = d.gene;
            if (d.result.cost >= 1e8f) continue;
            const uint32_t kind = (uint32_t(g.v[KfrGene::Qt]) << 20) | (uint32_t(g.v[KfrGene::Rc2]) << 10) | d.result.tj;
            if (seen[kind]++ < 6) kept.push_back(d);
        }
        if (kept.empty()) return 1;
        elite = kept;
        longest = std::max(longest, elapsed() - start);
        if (wave % 4 == 0) std::fprintf(stderr, "%.0f s best %.3f tj %d tries %lld\n", elapsed(), elite[0].result.cost, elite[0].result.tj, tries);
    }
    std::fprintf(stderr, "%.1f s, %lld tries, %.2f frames per try, %.3g frames per second\n", elapsed(), tries, double(frames)/tries, double(frames) / elapsed());
    for (const Done& d : elite) show(d.gene, d.result);
}
