// Search from the landing on the cliff to the switch (mid.hpp), on one GPU or (as C++) on CPU threads.
//   build like route.cu
//   ./mid scene.bin starts.bin values.txt genes.txt check | trace | states | compare
//   ./mid scene.bin starts.bin values.txt genes.txt search seconds chains rounds random [threads] > best.txt
// Replace search with balanced to allocate equal chains and retain up to 48 results per landing.
// starts.bin: route ... ends. values.txt: frames of the finish when the switch is hit on F636 at x z.
#include <algorithm>
#include <chrono>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <thread>

#include "load.hpp"
#include "mid.hpp"

using namespace smo;

struct Job { MidGene gene; uint32_t random; float heat; int from; };
struct Done { MidGene gene; MidResult result; long long frames; };

/// Every number of a gene in file order.
template <class G, class F> static void each(G& g, F&& f) {
    f(g.start);
    for (auto& x : g.roll) f(x);
    for (auto& x : g.boost) f(x);
    f(g.rolls), f(g.curve), f(g.spin);
    for (auto& x : g.air) f(x);
    for (auto& x : g.press) f(x);
    for (auto& x : g.cut) f(x);
    for (auto& x : g.hold) f(x);
    f(g.dive);
    for (auto& x : g.top) f(x);
    for (auto& x : g.up) f(x);
}
static bool parse(const char* line, MidGene& g) {
    const char* bar = std::strchr(line, '|');
    if (bar) line = bar + 1;
    bool ok = true;
    each(g, [&](auto& x) {
        double v;
        int used;
        if (!ok || std::sscanf(line, "%lf%n", &v, &used) != 1) return void(ok = false);
        x = std::remove_reference_t<decltype(x)>(v), line += used;
    });
    return ok;
}
static void show(const MidGene& g, const MidResult& r) {
    std::printf("%.4f |", r.cost);
    each(g, [](const auto& x) { std::printf(" %.9g", double(x)); });
    std::printf(" | RC%d FJ%d SJ%d TJ%d h %.2f %.2f floor%d (%.1f, %.1f) RC%d J%d touch%d press%d (%.1f, %.1f)\n", r.rc, r.jump[0], r.jump[1], r.jump[2],
                r.speed[0], r.speed[1], r.floor, r.p.x, r.p.z, r.rc2, r.leave, r.touch, r.press, r.at.x, r.at.z);
}
struct Step { V3 p, v; int frame, action; };
struct Recorder {
    Step* out;
    int* count;
    SMO_HD void operator()(const Trace& t) const {
        if (*count < 400) out[(*count)++] = {t.before->p, t.before->v, t.frame - 1, int(t.before->action)};
    }
};
struct Printer {
    SMO_HD void operator()(const Trace& t) const {
#ifndef __CUDA_ARCH__
        std::printf("%d %.6f %d %d\n", t.frame, t.angle, t.pad.jump, t.pad.shake ? 100 : t.change);
#endif
    }
};
SMO_HD static void work(const MidCourse& c, const Job& job, Done& out, MidRunner& runner, int rounds) {
    runner.frames = 0;
    MidChain chain;
    chain.run(c, runner, job.gene, Random{job.random | 1}, rounds, job.heat, job.from);
    out = {chain.best, chain.result, runner.frames};
}
#ifdef __CUDACC__
__global__ void kernel(MidCourse c, const Job* jobs, Done* out, int count, int rounds) {
    const int i = blockIdx.x * blockDim.x + threadIdx.x;
    MidRunner runner;
    if (i < count) work(c, jobs[i], out[i], runner, rounds);
}
__global__ void record(MidCourse c, const MidGene* g, Step* out, int* count, MidResult* result) {
    MidRunner runner;
    *result = runner.run(c, *g, 0, Recorder{out, count});
}
template <class T> static T* device(size_t n) {
    T* p = nullptr;
    if (cudaMalloc(&p, std::max<size_t>(n, 1) * sizeof(T)) != cudaSuccess) std::fprintf(stderr, "out of device memory\n"), std::exit(1);
    return p;
}
#endif

int main(int argc, char** argv) {
    if (argc < 6) return std::fprintf(stderr, "see the top of mid.cu\n"), 1;
    const SceneFile file(argv[1]);
    std::vector<MidPoint> starts;
    {
        std::ifstream in(argv[2], std::ios::binary);
        uint32_t n = 0, size = 0;
        in.read(reinterpret_cast<char*>(&n), 4).read(reinterpret_cast<char*>(&size), 4);
        if (!in || size != sizeof(Player)) return std::fprintf(stderr, "bad starts\n"), 1;
        std::vector<int> when(n);
        std::vector<Player> players(n);
        in.read(reinterpret_cast<char*>(when.data()), n * 4).read(reinterpret_cast<char*>(players.data()), std::streamsize(n * sizeof(Player)));
        for (uint32_t i = 0; i < n; ++i) starts.push_back({players[i], when[i]});
    }
    std::vector<Value> values;
    {
        std::ifstream in(argv[3]);
        for (Value v; in >> v.cost >> v.x >> v.z;) v.cost -= 636, values.push_back(v);
    }
    std::vector<MidGene> genes;
    {
        std::ifstream in(argv[4]);
        MidGene g;
        for (std::string line; std::getline(in, line);)
            if (parse(line.c_str(), g) && g.start >= 0 && g.start < int(starts.size())) genes.push_back(g);
    }
    if (genes.empty() || values.empty()) return std::fprintf(stderr, "no genes or values\n"), 1;
    const auto here = [](const auto& v) { return v.data(); };
    const Course base{file.meshes([](const auto& v) {
        auto* copy = new std::decay_t<decltype(v)>(v);
        return copy->data();
    }), file.parts.data(), file.counts[0], file.seeds.data(), Shapes::make(false), Shapes::make(true)};
    const MidCourse host{base, here(starts), int(starts.size()), here(values), int(values.size())};
    const std::string mode = argv[5];
    if (mode == "check") {
        for (const MidGene& g : genes) {
            auto runner = std::make_unique<MidRunner>();
            show(g, runner->run(host, g, 0, Silent{}));
        }
        return 0;
    }
    if (mode == "trace") {
        auto runner = std::make_unique<MidRunner>();
        show(genes[0], runner->run(host, genes[0], 0, Printer{}));
        return 0;
    }
    if (mode == "states") {
        std::vector<Step> steps(400);
        int count = 0;
        auto runner = std::make_unique<MidRunner>();
        runner->run(host, genes[0], 0, Recorder{steps.data(), &count});
        for (int i = 0; i < count; ++i)
            std::printf("%d %d %.9g %.9g %.9g %.9g %.9g %.9g\n", steps[i].frame, steps[i].action, steps[i].p.x, steps[i].p.y, steps[i].p.z, steps[i].v.x, steps[i].v.y, steps[i].v.z);
        return 0;
    }
#ifdef __CUDACC__
    const auto send = [](const auto& v) {
        using T = std::remove_const_t<std::remove_pointer_t<decltype(v.data())>>;
        T* p = device<T>(v.size());
        cudaMemcpy(p, v.data(), v.size() * sizeof(T), cudaMemcpyHostToDevice);
        return p;
    };
    const Course far{file.meshes(send), send(file.parts), file.counts[0], send(file.seeds), Shapes::make(false), Shapes::make(true)};
    const MidCourse gpu{far, send(starts), int(starts.size()), send(values), int(values.size())};
    if (mode == "compare") {
        Step* steps = device<Step>(400);
        int *count = device<int>(1), n = 0, m = 0;
        MidResult *result = device<MidResult>(1), r;
        cudaMemset(count, 0, sizeof(int));
        record<<<1, 1>>>(gpu, send(std::vector<MidGene>(genes.begin(), genes.begin() + 1)), steps, count, result);
        if (const auto e = cudaDeviceSynchronize()) return std::fprintf(stderr, "%s\n", cudaGetErrorString(e)), 1;
        std::vector<Step> a(400), b(400);
        cudaMemcpy(&n, count, sizeof n, cudaMemcpyDeviceToHost), cudaMemcpy(a.data(), steps, 400 * sizeof(Step), cudaMemcpyDeviceToHost);
        cudaMemcpy(&r, result, sizeof r, cudaMemcpyDeviceToHost);
        auto runner = std::make_unique<MidRunner>();
        const MidResult h = runner->run(host, genes[0], 0, Recorder{b.data(), &m});
        for (int i = 0; i < std::min(n, m); ++i)
            if (std::memcmp(&a[i], &b[i], sizeof(Step))) return std::printf("first difference on F%d\n", a[i].frame), 1;
        std::printf("frames %d %d cost %.4f %.4f\n", n, m, r.cost, h.cost);
        return n != m || r.cost != h.cost;
    }
#endif
    const bool balanced = mode == "balanced";
    if ((!balanced && mode != "search") || argc < 10) return 1;
    const double seconds = std::atof(argv[6]);
    const int chains = std::atoi(argv[7]), rounds = std::atoi(argv[8]);
    Random random{uint32_t(std::atoi(argv[9])) * 2654435761u | 1};
    if (balanced && (chains <= 0 || chains % starts.size() != 0))
        return std::fprintf(stderr, "balanced: chains must be a positive multiple of starts\n"), 1;
    std::vector<std::vector<MidGene>> parents(starts.size());
    std::vector<Job> jobs(chains);
    std::vector<Done> done(chains), elite;
#ifdef __CUDACC__
    Job* deviceJobs = device<Job>(chains);
    Done* deviceDone = device<Done>(chains);
#endif
    const auto begin = std::chrono::steady_clock::now();
    const auto elapsed = [&] { return std::chrono::duration<double>(std::chrono::steady_clock::now() - begin).count(); };
    long long frames = 0, tries = 0;
    double longest = 0;
    for (int wave = 0; elapsed() + longest * .9 < seconds; ++wave) {
        const double start = elapsed();
        for (int index = 0; index < chains; ++index) {
            Job& j = jobs[index];
            const float u = random.unit(), v = random.unit();
            const bool old = elite.empty() || u < .15f;
            j = {old ? genes[random.range(0, int(genes.size()) - 1)] : elite[size_t(v * v * float(elite.size()))].gene, random.next(), old ? 200.f : u < .4f ? 60.f : u < .75f ? 6.f : .8f, 0};
            if (balanced) {
                const int id = index % int(starts.size());
                const auto& pool = parents[id];
                if (!old && !pool.empty() && u < .9f) {
                    j.gene = pool[std::min(pool.size() - 1, size_t(v * v * float(pool.size())))];
                    if (u > .5f) j.from = random.range(0, 3);
                }
                j.gene.start = id;
            } else if (random.unit() < (old ? 1.f : .3f)) j.gene.start = random.range(0, int(starts.size()) - 1);
            else if (u > .5f) j.from = random.range(0, 3);
            if (old && random.unit() < .5f) {  // another line altogether
                MidGene& g = j.gene;
                for (float& a : g.roll) a += random.normal() * 20;
                for (float& a : g.air) a += random.normal() * 12;
                g.boost[1] = uint8_t(random.range(16, 24)), g.boost[2] = uint8_t(random.range(16, 24)), g.rolls = uint8_t(random.range(2, 30));
            }
        }
#ifdef __CUDACC__
        cudaMemcpy(deviceJobs, jobs.data(), chains * sizeof(Job), cudaMemcpyHostToDevice);
        kernel<<<(chains + 127) / 128, 128>>>(gpu, deviceJobs, deviceDone, chains, rounds);
        if (const auto e = cudaDeviceSynchronize()) return std::fprintf(stderr, "%s\n", cudaGetErrorString(e)), 1;
        cudaMemcpy(done.data(), deviceDone, chains * sizeof(Done), cudaMemcpyDeviceToHost);
#else
        const int threads = argc > 10 ? std::atoi(argv[10]) : 2;
        std::vector<std::thread> pool;
        for (int t = 0; t < threads; ++t)
            pool.emplace_back([&, t] {
                auto runner = std::make_unique<MidRunner>();
                for (int i = t; i < chains; i += threads) work(host, jobs[i], done[i], *runner, rounds);
            });
        for (auto& t : pool) t.join();
#endif
        int pressed = 0;
        for (const Done& d : done) frames += d.frames, tries += rounds + 1, pressed += d.result.press > 0;
        elite.insert(elite.end(), done.begin(), done.end());
        std::sort(elite.begin(), elite.end(), [](const Done& a, const Done& b) { return a.result.cost < b.result.cost; });
        std::vector<Done> kept;
        std::map<uint64_t, int> seen;  // a few of each kind
        if (balanced)
            for (auto& pool : parents) pool.clear();
        for (const Done& d : elite) {
            const MidGene& g = d.gene;
            const uint64_t kind = uint64_t(g.start) | uint64_t(g.boost[1] / 2) << 16 | uint64_t(g.boost[2] / 2) << 24 | uint64_t(g.rolls / 3) << 32 | uint64_t(g.dive / 3) << 40;
            if (!balanced && kept.size() >= 6000) break;
            if (balanced && parents[g.start].size() >= 48) continue;
            if (seen[kind]++ >= 6) continue;
            kept.push_back(d);
            if (balanced) parents[g.start].push_back(g);
        }
        elite = kept;
        longest = std::max(longest, elapsed() - start);
        const MidResult& r = elite[0].result;
        std::fprintf(stderr, "wave %d %.1fs best %.3f (floor %d press %d) pressed %d/%d  %.3g inputs %.3g frames\n", wave, elapsed(), r.cost, r.floor, r.press, pressed, chains, double(tries), double(frames));
    }
    for (const Done& d : elite) show(d.gene, d.result);
}
