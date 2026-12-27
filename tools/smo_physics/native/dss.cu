// Search for the route of dss.hpp, on one GPU or (as C++) on CPU threads.
//   nvcc -O3 -std=c++17 -fmad=false -Werror cross-execution-space-call $D dss.cu -o dss
//   g++ -x c++ -O2 -std=c++17 -ffp-contract=off -DSMO_NO_OCTREE $D -pthread dss.cu -o dss
//   with D="-DSMO_GRID_WIDE=260 -DSMO_GRID_TALL=300 -DSMO_NEAR=220", the same as for the exporting library
//   ./dss scene.bin genes.txt check                                evaluate each line
//   ./dss scene.bin genes.txt trace                                inputs and positions of the first line
//   ./dss scene.bin genes.txt same                                 evaluate each line on the GPU and compare
//   ./dss scene.bin genes.txt search seconds chains rounds random  best found, one per line
//   Append --ends FILE for KFR seeds. noise [perturbed.bin] scores 32 trials.
#include <algorithm>
#include <chrono>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <thread>

#include "load.hpp"
#include "dss.hpp"

using namespace smo;

struct Job { DssGene gene; uint32_t random; float heat; int blank; };
struct Done { DssGene gene; DssResult result; long long frames; };

static bool parse(const std::string& line, DssGene& g) {
    const size_t bar = line.find('|');
    const char* s = line.c_str() + (bar == std::string::npos ? 0 : bar + 1);
    int v[17], used;
    for (int& x : v) {
        if (std::sscanf(s, "%d%n", &x, &used) != 1) return false;
        s += used;
    }
    int seed = 0;
    std::sscanf(s, "%d", &seed);
    if (seed < 0 || v[0] < 3 || v[0] > 8 || v[1] < 0 || v[1] > 4 || v[1] >= v[0]) return false;
    for (int i : {2,3,4,5,6,7,8,13,14,16}) if (v[i] < 0 || v[i] >= 3600) return false;
    g = {uint8_t(v[0]), uint8_t(v[1]), {uint16_t(v[2]), uint16_t(v[3]), uint16_t(v[4]), uint16_t(v[5])}, uint16_t(v[6]), {uint16_t(v[7]), uint16_t(v[8])},
         uint8_t(v[9]), uint8_t(v[10]), uint8_t(v[11]), uint8_t(v[12]), uint16_t(v[13]), uint16_t(v[14]), uint8_t(v[15]), uint16_t(v[16]), uint32_t(seed)};
    return true;
}
static void show(const DssGene& g, const DssResult& r) {
    std::printf("%.4f | %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %u | slide %d land %d gap %.2f cappy (%.3f, %.3f, %.3f) p (%.2f, %.2f, %.2f) v (%.2f, %.2f, %.2f)\n",
                r.cost, g.press, g.weak, g.twist[0], g.twist[1], g.twist[2], g.twist[3], g.aim, g.way[0], g.way[1], g.turn, g.rise, g.wait, g.steer,
                g.aim2, g.way2, g.slant, g.dive, g.seed, r.slide, r.land, r.gap, r.cappy.x, r.cappy.y, r.cappy.z, r.p.x, r.p.y, r.p.z, r.v.x, r.v.y, r.v.z);
}
/// Before each frame: the stick (tenths of a degree, 10000 more at 0.11, -1 none) and the change. After it: the state.
struct Printer {
    SMO_HD void operator()(int f, int stick, int change, const Player& m, bool before) const {
#ifndef __CUDA_ARCH__
        if (before) std::printf("%d %d %d", f, stick, change);
        else std::printf(" %d %.9g %.9g %.9g %.9g %.9g %.9g\n", int(m.action), m.p.x, m.p.y, m.p.z, m.v.x, m.v.y, m.v.z);
#endif
    }
};
SMO_HD static void work(const Dss& c, const Job& j, Done& out, DssRunner& runner, int rounds) {
    runner.frames = 0;
    DssChain chain;
    chain.run(c, runner, j.gene, Random{j.random | 1}, rounds, j.heat, j.blank);
    out = {chain.best, chain.result, runner.frames};
}
#ifdef __CUDACC__
__global__ void kernel(Dss c, const Job* jobs, Done* out, int count, int rounds) {
    const int i = blockIdx.x * blockDim.x + threadIdx.x;
    DssRunner runner;
    if (i < count) work(c, jobs[i], out[i], runner, rounds);
}
template <class T> T* device(size_t n) {
    T* p = nullptr;
    if (cudaMalloc(&p, n * sizeof(T) + 1)) std::fprintf(stderr, "GPU allocation failed\n"), std::exit(1);
    return p;
}
#endif

struct Ends {
    std::vector<int> rocks;
    std::vector<Player> players;
    bool read(const char* path) {
        std::ifstream in(path, std::ios::binary);
        uint32_t n, size;
        if (!in.read(reinterpret_cast<char*>(&n), 4).read(reinterpret_cast<char*>(&size), 4)
            || !n || size != sizeof(Player)) return false;
        rocks.resize(n), players.resize(n);
        return bool(in.read(reinterpret_cast<char*>(rocks.data()), n*sizeof(int))
                      .read(reinterpret_cast<char*>(players.data()), n*sizeof(Player)));
    }
};

int main(int argc, char** argv) {
    if (argc < 4) return 2;
    SceneFile file(argv[1]);
    Ends ends;
    if (argc >= 6 && std::string(argv[argc-2]) == "--ends") {
        if (!ends.read(argv[argc-1])) return 2;
        argc -= 2;
    } else {
        ends.players = file.seeds;
        ends.rocks = {668};  // legacy scene from dss_scene.rise
    }
    // Earlier scenes stored animation frames 30..47.
    const int skip = file.offsets.size() == 18*4 ? 6 : 0;
    if ((!skip && file.offsets.size() != 6*4) || file.sticks.size() != 7200) return 2;
    for (int f : ends.rocks) if (f <= 0) return 2;
    std::vector<DssGene> genes;
    std::ifstream in(argv[2]);
    for (std::string line; std::getline(in, line);) {
        DssGene g;
        if (line.empty()) continue;
        if (!parse(line, g) || g.seed >= ends.players.size()) return 2;
        genes.push_back(g);
    }
    // Everything the first throw may meet on its 210 units.
    std::vector<uint32_t> wide;
    const auto size = [&](size_t mesh) {
        return (mesh + 1 < file.records.size() ? file.records[mesh + 1].first : uint32_t(file.prisms.size())) - file.records[mesh].first;
    };
    int ground = 0;  // the part with the most triangles; the others are rocks
    for (int i = 1; i < file.counts[0]; ++i) if (size(file.parts[i].mesh) > size(file.parts[ground].mesh)) ground = i;
    const auto& place = file.parts[ground].world.m;
    const V3 origin{place[0][3], place[1][3], place[2][3]};
    const Prism* prisms = file.prisms.data() + file.records[file.parts[ground].mesh].first;
    for (uint32_t i = 0; i < size(file.parts[ground].mesh); ++i) {
        V3 lo = prisms[i].vertex[0], hi = lo;
        for (const V3& v : prisms[i].vertex) for (int k = 0; k < 3; ++k) lo[k] = least(lo[k], v[k]), hi[k] = most(hi[k], v[k]);
        lo = lo + origin, hi = hi + origin;
        if (lo.x < 5650 && hi.x > 5150 && lo.y < 2000 && hi.y > 1700 && lo.z < -1100 && hi.z > -1800) wide.push_back(i);
    }
    const auto course = [&](auto&& place) {
        const V2* sticks = place(file.sticks);
        return Dss{file.meshes(place), place(file.parts), file.counts[0], place(ends.players), place(ends.rocks), sticks, sticks + 3600,
                   reinterpret_cast<const Player::Joint*>(place(file.offsets)) + skip, place(wide), int(wide.size()), ground,
                   Shapes::make(false), Shapes::make(true), Shapes::cappy()};
    };
    const auto hold = [&](const auto& v) {  // host copies live as long as the program
        auto* p = new std::remove_const_t<std::remove_reference_t<decltype(v)>>(v);
        return p->data();
    };
    const Dss host = course(hold);
    const std::string mode = argv[3];
    if (mode != "search" && genes.empty()) return 2;
    if (mode == "noise") {
        Ends noisy;
        const bool whole = argc == 5;
        if (whole && (!noisy.read(argv[4]) || noisy.players.size() != 32 * ends.players.size())) return 2;
        auto runner = std::make_unique<DssRunner>();
        for (const auto& g : genes) {
            const auto r = runner->all(host, g, DssChain::Quiet{});
            int kept = 0;
            Random random{12345};
            for (int j = 0; r.land && j < 32; ++j) {
                const size_t at = 32*g.seed+j;
                if (whole && noisy.rocks[at] != ends.rocks[g.seed]) continue;
                Player m = whole ? noisy.players[at] : ends.players[g.seed];
                if (!whole) for (int k = 0; k < 3; ++k) {
                    const float d = (random.unit()-.5f)*.008f;
                    m.p[k] += d, m.body.position[k] += d;
                }
                Dss test = host;
                test.start = &m, test.rocks = &ends.rocks[g.seed];
                auto trial = g;
                trial.seed = 0;
                const auto a = runner->all(test, trial, DssChain::Quiet{});
                kept += a.land == r.land && a.slide == r.slide;
            }
            std::printf("%.5f ", kept/32.);
            show(g, r);
        }
        return 0;
    }
    if (mode == "check" || mode == "trace") {
        for (const DssGene& g : genes) {
            auto runner = std::make_unique<DssRunner>();
            show(g, mode == "trace" ? runner->all(host, g, Printer{}) : runner->all(host, g, DssChain::Quiet{}));
            if (mode == "trace") break;
        }
        return 0;
    }
    if (mode != "same" && (mode != "search" || argc != 8)) return 2;
#ifdef __CUDACC__
    const Dss gpu = course([](const auto& v) {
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
            auto runner = std::make_unique<DssRunner>();
            for (int i = t; i < chains; i += threads) work(host, jobs[i], done[i], *runner, rounds);
        });
        for (auto& t : pool) t.join();
#endif
    };
    if (same) {
        for (int i = 0; i < chains; ++i) jobs[i] = {genes[i], 1, 1, 0};
        run();
        int bad = 0;
        auto runner = std::make_unique<DssRunner>();
        for (int i = 0; i < chains; ++i) {
            const DssResult h = runner->all(host, genes[i], DssChain::Quiet{});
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
        int index = 0;
        for (Job& j : jobs) {
            const float u = random.unit(), t = random.unit();
            const bool known = index >= int(ends.players.size()) && !elite.empty() && u < .75f, given = !known && !genes.empty() && u < .85f;
            j = {known ? elite[size_t(t * t * float(elite.size()))].gene : given ? genes[random.range(0, int(genes.size()) - 1)] : DssGene{},
                 random.next(), known ? 3.f : 300.f, !known && !given};
            if (!known && (!given || index < int(ends.players.size())))
                j.gene.seed = uint32_t((size_t(wave)*chains+index) % ends.players.size());
            ++index;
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
            if (d.result.cost == 1e5f) continue;
            const DssGene& g = d.gene;
            const uint32_t kind = uint32_t(g.press) << 24 | uint32_t(d.result.slide & 1023) << 12 | uint32_t(g.rise) << 4 | uint32_t(g.wait & 15);
            if (seen[kind ^ (g.seed*2654435761u)]++ < 6) kept.push_back(d);
        }
        if (kept.empty()) return 1;
        elite = kept;
        longest = std::max(longest, elapsed() - start);
        if (wave % 4 == 0) std::fprintf(stderr, "%.0f s best %.3f land %d tries %lld\n", elapsed(), elite[0].result.cost, elite[0].result.land, tries);
    }
    std::fprintf(stderr, "%.1f s, %lld tries, %.2f frames per try, %.3g frames per second\n", elapsed(), tries, double(frames)/tries, double(frames) / elapsed());
    for (const Done& d : elite) show(d.gene, d.result);
}
