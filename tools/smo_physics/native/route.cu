// Search for the tree-triple route of route.hpp, on one GPU or (as C++) on CPU threads.
//   nvcc -O3 -std=c++17 -fmad=false -Werror cross-execution-space-call route.cu -o route
//   g++ -x c++ -O2 -std=c++17 -ffp-contract=off -DSMO_NO_OCTREE -pthread route.cu -o route
//   ./route scene.bin genes.txt check                     evaluate each line
//   ./route scene.bin genes.txt trace                     inputs and positions of the first line
//   ./route scene.bin genes.txt compare                   first line on GPU and CPU, frame by frame
//   ./route scene.bin genes.txt search seconds chains rounds random > best.txt
#include <algorithm>
#include <memory>
#include <chrono>
#include <cstring>
#include <string>
#include <thread>

#include "load.hpp"
#include "route.hpp"

using namespace smo;

struct Job { Gene gene; uint32_t random; float heat, reseed; int from; };
struct Done { Gene gene; Result result; long long frames; };

static bool parse(const char* line, Gene& g) {
    const char* bar = std::strchr(line, '|');
    if (bar) line = bar + 1;
    double v[33];
    int n = 0, used;
    while (n < 33 && std::sscanf(line, "%lf%n", v + n, &used) == 1) line += used, ++n;
    if (n < 28) return false;
    const double* p = v;
    for (auto& x : g.way) x = float(*p++);
    for (auto& x : g.cut) x = uint8_t(*p++);
    for (auto& x : g.hold) x = uint8_t(*p++);
    g.seed = uint32_t(*p++);
    for (auto& x : g.leaf) x = float(*p++);
    for (auto& x : g.press) x = uint8_t(*p++);
    g.turn = uint8_t(*p++), g.flight = uint8_t(*p++), g.side = uint8_t(*p++);
    g.aim = float(*p++), g.swing = float(*p++);
    g.fall[0] = uint8_t(*p++), g.fall[1] = uint8_t(*p++);
    return true;
}
static void show(const Gene& g, const Result& r) {
    std::printf("%.4f |", r.cost);
    for (float x : g.way) std::printf(" %.9g", x);
    for (int x : g.cut) std::printf(" %d", x);
    for (int x : g.hold) std::printf(" %d", x);
    std::printf(" %u", g.seed);
    for (float x : g.leaf) std::printf(" %.9g", x);
    for (int x : g.press) std::printf(" %d", x);
    std::printf(" %d %d %d %.9g %.9g %d %d | FJ%d SJ%d TJ%d h %.2f %.2f %.2f CB%d land %d (%.1f, %.1f, %.1f)\n", g.turn, g.flight, g.side,
                g.aim, g.swing, g.fall[0], g.fall[1], r.jump[0], r.jump[1], r.jump[2], r.speed[0], r.speed[1], r.speed[2], r.hit, r.land,
                r.p.x, r.p.y, r.p.z);
}

struct Printer {
    bool on;
    SMO_HD void operator()(const Trace& t) const {
#ifndef __CUDA_ARCH__
        if (on) std::printf("%d %.6f %d %d\n", t.frame, t.angle, t.pad.jump, t.change);
#endif
    }
};

SMO_HD static void work(const Course& c, const Job& job, Done& out, Runner& runner, int rounds) {
    runner.frames = 0;
    Chain chain;
    chain.run(c, runner, job.gene, Random{job.random | 1}, rounds, job.heat, job.from, job.reseed);
    out = {chain.best, chain.result, runner.frames};
}
#ifdef __CUDACC__
__global__ void kernel(Course c, const Job* jobs, Done* out, int count, int rounds) {
    const int i = blockIdx.x * blockDim.x + threadIdx.x;
    Runner runner;
    if (i < count) work(c, jobs[i], out[i], runner, rounds);
}
/// Per frame: position, velocity, wall and ground part, action.
struct Step { V3 p, v; int frame, action, ground, wall; };
struct Recorder {
    Runner* runner;
    Step* out;
    int* count;
    SMO_HD void operator()(const Trace& t) const {
        const Player& m = (runner->leap.ok || runner->tree.ok ? runner->leap : runner->tree).mario;
        if (*count < 400) out[(*count)++] = {m.p, m.v, t.frame, int(m.action), m.body.ground.part, m.body.wall.part};
    }
};
__global__ void record(Course c, const Gene* g, Step* out, int* count, Result* result) {
    Runner runner;
    *count = 0;
    *result = runner.all(c, *g, Recorder{&runner, out, count});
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
    for (auto& s : file.seeds) s.walks = true;
    std::vector<Gene> genes;
    std::ifstream in(argv[2]);
    for (std::string line; std::getline(in, line);) {
        Gene g;
        if (parse(line.c_str(), g)) genes.push_back(g);
    }
    const auto keep = [](const auto& v) { return v.data(); };
    const auto hold = [&](const auto& v) {  // host copies live as long as the program
        auto* p = new std::remove_reference_t<decltype(v)>(v);
        return p->data();
    };
    (void)keep;
    Course host{file.meshes(hold), file.parts.data(), file.counts[0], file.seeds.data(), Shapes::make(false)};
    const std::string mode = argv[3];
    if (mode == "check" || mode == "trace") {
        for (const Gene& g : genes) {
            auto runner = std::make_unique<Runner>();
            const Result r = runner->all(host, g, Printer{mode == "trace"});
            show(g, r);
            if (mode == "trace") break;
        }
        return 0;
    }
#ifdef __CUDACC__
    if (mode == "compare") {  // the first line on the GPU, frame by frame
        const auto send = [](const auto& v) {
            using T = std::remove_const_t<std::remove_pointer_t<decltype(v.data())>>;
            T* p = device<T>(v.size());
            cudaMemcpy(p, v.data(), v.size() * sizeof(T), cudaMemcpyHostToDevice);
            return p;
        };
        const Course gpu{file.meshes(send), send(file.parts), file.counts[0], send(file.seeds), Shapes::make(false)};
        Step* steps = device<Step>(400);
        int *count = device<int>(1), n = 0;
        Result *result = device<Result>(1), r;
        record<<<1, 1>>>(gpu, send(genes), steps, count, result);
        if (const auto e = cudaDeviceSynchronize()) return std::fprintf(stderr, "%s\n", cudaGetErrorString(e)), 1;
        cudaMemcpy(&n, count, 4, cudaMemcpyDeviceToHost), cudaMemcpy(&r, result, sizeof r, cudaMemcpyDeviceToHost);
        std::vector<Step> a(400), b(400);
        cudaMemcpy(a.data(), steps, sizeof(Step) * 400, cudaMemcpyDeviceToHost);
        auto runner = std::make_unique<Runner>();
        int m = 0;
        const Result h = runner->all(host, genes[0], Recorder{runner.get(), b.data(), &m});
        std::printf("frames %d %d cost %.4f %.4f\n", n, m, r.cost, h.cost);
        for (int i = 0, bad = 0; i < std::min(n, m) && bad < 6; ++i)
            if (std::memcmp(&a[i], &b[i], sizeof(Step))) {
                ++bad;
                for (const Step& x : {a[i], b[i]})
                    std::printf("%d act %d ground %d wall %d p %.9g %.9g %.9g v %.9g %.9g %.9g\n", x.frame, x.action, x.ground, x.wall, x.p.x, x.p.y, x.p.z, x.v.x, x.v.y, x.v.z);
            }
        return 0;
    }
#endif
    const double seconds = std::atof(argv[4]);
    const int chains = std::atoi(argv[5]), rounds = std::atoi(argv[6]);
    Random random{uint32_t(std::atoi(argv[7])) * 2654435761u | 1};
    std::vector<Job> jobs(chains);
    std::vector<Done> done(chains), elite;
#ifdef __CUDACC__
    const auto upload = [](const auto& v) {
        using T = std::remove_const_t<std::remove_pointer_t<decltype(v.data())>>;
        T* p = device<T>(v.size());
        cudaMemcpy(p, v.data(), v.size() * sizeof(T), cudaMemcpyHostToDevice);
        return p;
    };
    const Course gpu{file.meshes(upload), upload(file.parts), file.counts[0], upload(file.seeds), Shapes::make(false)};
    Job* deviceJobs = device<Job>(chains);
    Done* deviceDone = device<Done>(chains);
#endif
    const auto begin = std::chrono::steady_clock::now();
    const auto elapsed = [&] { return std::chrono::duration<double>(std::chrono::steady_clock::now() - begin).count(); };
    long long frames = 0, tries = 0;
    double longest = 0;
    for (int wave = 0; elapsed() + longest * .9 < seconds; ++wave) {
        const double start = elapsed();
        for (Job& j : jobs) {
            // Waves alternate between new wind seeds from known routes and refining the best so far.
            const bool refine = wave && random.unit() < .7f && !elite.empty();
            const float u = random.unit();
            j.gene = refine ? elite[size_t(u * u * float(elite.size()))].gene : genes[random.range(0, int(genes.size()) - 1)];
            j.random = random.next();
            j.heat = refine ? 1.f : 40.f;
            j.reseed = refine ? .02f : 1.f;
            j.from = random.unit() < .35f ? 0 : 1;
        }
#ifdef __CUDACC__
        cudaMemcpy(deviceJobs, jobs.data(), chains * sizeof(Job), cudaMemcpyHostToDevice);
        kernel<<<(chains + 127) / 128, 128>>>(gpu, deviceJobs, deviceDone, chains, rounds);
        if (const auto e = cudaDeviceSynchronize()) return std::fprintf(stderr, "%s\n", cudaGetErrorString(e)), 1;
        cudaMemcpy(done.data(), deviceDone, chains * sizeof(Done), cudaMemcpyDeviceToHost);
#else
        const int threads = argc > 8 ? std::atoi(argv[8]) : 2;
        std::vector<std::thread> pool;
        for (int t = 0; t < threads; ++t)
            pool.emplace_back([&, t] {
                auto runner = std::make_unique<Runner>();
                for (int i = t; i < chains; i += threads) work(host, jobs[i], done[i], *runner, rounds);
            });
        for (auto& t : pool) t.join();
#endif
        for (const Done& d : done) frames += d.frames, tries += rounds + 1;
        elite.insert(elite.end(), done.begin(), done.end());
        std::sort(elite.begin(), elite.end(), [](const Done& a, const Done& b) { return a.result.cost < b.result.cost; });
        std::vector<Done> kept;  // a few per wind seed, so one seed does not take over
        for (const Done& d : elite) {
            int same = 0;
            for (const Done& k : kept) same += k.gene.seed == d.gene.seed;
            if (same < 8) kept.push_back(d);
            if (kept.size() >= 3000) break;
        }
        elite = kept;
        longest = std::max(longest, elapsed() - start);
        int landed = 0;
        for (const Done& d : done) landed += d.result.land > 0;
        std::fprintf(stderr, "wave %d %.1fs best %.3f (land %d) landed %d/%d  %.3g inputs %.3g frames, %.1f frames each\n", wave, elapsed(),
                     elite[0].result.cost, elite[0].result.land, landed, chains, double(tries), double(frames), double(frames) / double(tries));
    }
    for (const Done& d : elite) show(d.gene, d.result);
}
