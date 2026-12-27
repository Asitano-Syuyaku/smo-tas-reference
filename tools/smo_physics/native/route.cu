// Search for the tree-triple route of route.hpp, on one GPU or (as C++) on CPU threads.
//   nvcc -O3 -std=c++17 -fmad=false -Werror cross-execution-space-call route.cu -o route
//   g++ -x c++ -O2 -std=c++17 -ffp-contract=off -DSMO_NO_OCTREE -pthread route.cu -o route
//   ./route scene.bin genes.txt check                     evaluate each line
//   ./route scene.bin genes.txt trace                     inputs and positions of the first line
//   ./route scene.bin genes.txt states                    position and velocity after each frame of the first line
//   ./route scene.bin genes.txt noise                     share of landings kept under tiny offsets, before each line
//   ./route scene.bin genes.txt noise trials seed         same sequence of offsets for every line
//   ./route scene.bin genes.txt ends FILE                 Mario on the frame of each landing, for mid.cu
//   ./route scene.bin genes.txt compare                   first line on GPU and CPU, frame by frame
//   ./route scene.bin genes.txt search seconds chains rounds random [threads [share]] > best.txt
#include <algorithm>
#include <map>
#include <memory>
#include <chrono>
#include <cstring>
#include <string>
#include <thread>

#include "load.hpp"
#include "route.hpp"

using namespace smo;

struct Job { Gene gene; uint32_t random; float heat, reseed; int from, early; };
struct Done { Gene gene; Result result; long long frames; };

static bool parse(const char* line, Gene& g) {
    const char* bar = std::strchr(line, '|');
    if (bar) line = bar + 1;
    double v[60];
    int n = 0, used;
    while (n < 60 && std::sscanf(line, "%lf%n", v + n, &used) == 1) line += used, ++n;
    if (n < 47) return false;
    const double* p = v;
    for (auto& x : g.roll) x = float(*p++);
    for (auto& x : g.gap) x = uint8_t(*p++);
    g.rolls = uint8_t(*p++), g.spin = uint8_t(*p++), g.curve = float(*p++);
    for (auto& x : g.way) x = float(*p++);
    for (auto& x : g.cut) x = uint8_t(*p++);
    for (auto& x : g.hold) x = uint8_t(*p++);
    g.seed = uint32_t(*p++);
    for (auto& x : g.leaf) x = float(*p++);
    for (auto& x : g.press) x = uint8_t(*p++);
    g.turn = uint8_t(*p++), g.flight = uint8_t(*p++), g.side = uint8_t(*p++);
    g.aim = float(*p++), g.swing = float(*p++);
    g.fall[0] = uint8_t(*p++), g.fall[1] = uint8_t(*p++);
    g.wind = n > 47 ? uint8_t(*p++) : 0;
    if (g.wind < 20) g.wind = 0;
    return true;
}
static void show(const Gene& g, const Result& r) {
    std::printf("%.4f |", r.cost);
    for (float x : g.roll) std::printf(" %.9g", x);
    for (int x : g.gap) std::printf(" %d", x);
    std::printf(" %d %d %.9g", g.rolls, g.spin, g.curve);
    for (float x : g.way) std::printf(" %.9g", x);
    for (int x : g.cut) std::printf(" %d", x);
    for (int x : g.hold) std::printf(" %d", x);
    std::printf(" %u", g.seed);
    for (float x : g.leaf) std::printf(" %.9g", x);
    for (int x : g.press) std::printf(" %d", x);
    std::printf(" %d %d %d %.9g %.9g %d %d %d | FJ%d SJ%d TJ%d h %.2f %.2f %.2f CB%d land %d (%.1f, %.1f, %.1f)\n", g.turn, g.flight, g.side,
                g.aim, g.swing, g.fall[0], g.fall[1], g.wind, r.jump[0], r.jump[1], r.jump[2], r.speed[0], r.speed[1], r.speed[2], r.hit, r.land,
                r.p.x, r.p.y, r.p.z);
}

struct Printer {
    bool on;
    SMO_HD void operator()(const Trace& t) const {
#ifndef __CUDA_ARCH__
        if (on) std::printf("%d %.6f %d %d\n", t.frame, t.angle, t.pad.jump, t.pad.shake ? 100 : t.change);
#endif
    }
};

/// Per frame: position, velocity, wall and ground part, action.
struct Step { V3 p, v; int frame, action, ground, wall; };
struct Recorder {
    Step* out;
    int* count;
    SMO_HD void operator()(const Trace& t) const {
        const Player& m = *t.before;
        if (*count < 400) out[(*count)++] = {m.p, m.v, t.frame, int(m.action), m.body.ground.part, m.body.wall.part};
    }
};
SMO_HD static void work(const Course& c, const Job& job, Done& out, Runner& runner, int rounds) {
    runner.frames = 0;
    Chain chain;
    chain.run(c, runner, job.gene, Random{job.random | 1}, rounds, job.heat, job.from, job.reseed, job.early);
    out = {chain.best, chain.result, runner.frames};
}
#ifdef __CUDACC__
__global__ void kernel(Course c, const Job* jobs, Done* out, int count, int rounds) {
    const int i = blockIdx.x * blockDim.x + threadIdx.x;
    Runner runner;
    if (i < count) work(c, jobs[i], out[i], runner, rounds);
}
__global__ void record(Course c, const Gene* g, Step* out, int* count, Result* result) {
    Runner runner;
    *count = 0;
    *result = runner.all(c, *g, Recorder{out, count});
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
    std::vector<Gene> genes;
    std::ifstream in(argv[2]);
    for (std::string line; std::getline(in, line);) {
        Gene g;
        if (parse(line.c_str(), g)) genes.push_back(g);
    }
    const auto hold = [&](const auto& v) {  // host copies live as long as the program
        auto* p = new std::remove_reference_t<decltype(v)>(v);
        return p->data();
    };
    Course host{file.meshes(hold), file.parts.data(), file.counts[0], file.seeds.data(), Shapes::make(false), Shapes::make(true)};
    const std::string mode = argv[3];
    if (mode == "states") {  // position after each frame of the first line
        std::vector<Step> steps(400);
        int count = 0;
        auto runner = std::make_unique<Runner>();
        runner->all(host, genes[0], Recorder{steps.data(), &count});
        for (int i = 1; i < count; ++i)
            std::printf("%d %d %.9g %.9g %.9g %.9g %.9g %.9g\n", steps[i].frame - 1, steps[i].action, steps[i].p.x, steps[i].p.y, steps[i].p.z,
                        steps[i].v.x, steps[i].v.y, steps[i].v.z);
        return 0;
    }
    if (mode == "noise") {  // how often a route lands on its frame when it comes to the tree a few thousandths off
        const bool paired = argc == 6;
        const int trials = paired ? std::atoi(argv[4]) : 32;
        const uint32_t seed = paired ? uint32_t(std::strtoul(argv[5], nullptr, 10)) : 12345u;
        if ((!paired && argc != 4) || trials <= 0 || !seed)
            return std::fprintf(stderr, "noise [positive trials nonzero-seed]\n"), 1;
        Random dice{seed};
        for (const Gene& g : genes) {
            auto runner = std::make_unique<Runner>();
            const Result r = runner->all(host, g, Silent{});
            const auto tree = runner->tree;
            int same = 0;
            if (paired) dice = Random{seed};
            for (int i = 0; tree.ok && i < trials; ++i) {
                runner->tree = tree;
                for (int k = 0; k < 3; ++k) {
                    const float d = (dice.unit() - .5f) * .008f;
                    runner->tree.mario.p[k] += d, runner->tree.mario.body.position[k] += d;
                }
                Result n = runner->climb(host, g, Silent{});
                n = runner->finish(host, g, n, Silent{});
                same += n.land == r.land && n.land;
            }
            std::printf("%.3f ", double(same) / trials);
            show(g, r);
        }
        return 0;
    }
    if (mode == "ends") {  // Mario on the frame of each landing, for mid.cu: ends FILE
        std::vector<Player> ends;
        std::vector<int> when;
        for (const Gene& g : genes) {
            auto runner = std::make_unique<Runner>();
            const Result r = runner->all(host, g, Silent{});
            if (r.land) ends.push_back(runner->last), when.push_back(r.land), show(g, r);
        }
        std::ofstream out(argv[4], std::ios::binary);
        const uint32_t n = uint32_t(ends.size()), size = sizeof(Player);
        out.write(reinterpret_cast<const char*>(&n), 4).write(reinterpret_cast<const char*>(&size), 4);
        out.write(reinterpret_cast<const char*>(when.data()), std::streamsize(n * 4)).write(reinterpret_cast<const char*>(ends.data()), std::streamsize(n * sizeof(Player)));
        return 0;
    }
    if (mode == "arrive") {
        for (const Gene& g : genes) {
            auto runner = std::make_unique<Runner>();
            Result r = runner->opening(host, g, Silent{});
            if (runner->open.ok) r = runner->approach(host, g, Silent{});
            show(g, runner->arrival(host, g, r, Silent{}));
        }
        return 0;
    }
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
        const Course gpu{file.meshes(send), send(file.parts), file.counts[0], send(file.seeds), Shapes::make(false), Shapes::make(true)};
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
        const Result h = runner->all(host, genes[0], Recorder{b.data(), &m});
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
    std::vector<Done> done(chains), elite, fast;  // best landings, and soonest at the tree
    const double share = argc > 9 ? std::atof(argv[9]) : .4;  // of the time, for the way to the tree alone
    const auto keep = [](std::vector<Done>& list, const std::vector<Done>& fresh, size_t size, auto&& key, int most_) {
        list.insert(list.end(), fresh.begin(), fresh.end());
        std::sort(list.begin(), list.end(), [](const Done& a, const Done& b) { return a.result.cost < b.result.cost; });
        std::vector<Done> kept;
        std::map<uint64_t, int> seen;  // a few of each kind, so one does not take over
        for (const Done& d : list) {
            if (kept.size() >= size) break;
            if (seen[key(d.gene)]++ < most_) kept.push_back(d);
        }
        list = kept;
    };
    const auto opening = [](const Gene& g) { return uint64_t(g.rolls) << 8 | uint64_t(g.spin) << 16 | uint64_t(g.gap[0] + g.gap[1]) << 24 | uint64_t(g.gap[2] + g.gap[3]) << 32; };
#ifdef __CUDACC__
    const auto upload = [](const auto& v) {
        using T = std::remove_const_t<std::remove_pointer_t<decltype(v.data())>>;
        T* p = device<T>(v.size());
        cudaMemcpy(p, v.data(), v.size() * sizeof(T), cudaMemcpyHostToDevice);
        return p;
    };
    const Course gpu{file.meshes(upload), upload(file.parts), file.counts[0], upload(file.seeds), Shapes::make(false), Shapes::make(true)};
    Job* deviceJobs = device<Job>(chains);
    Done* deviceDone = device<Done>(chains);
#endif
    const auto begin = std::chrono::steady_clock::now();
    const auto elapsed = [&] { return std::chrono::duration<double>(std::chrono::steady_clock::now() - begin).count(); };
    long long frames = 0, tries = 0;
    double longest = 0;
    for (int wave = 0; elapsed() + longest * .9 < seconds; ++wave) {
        const double start = elapsed();
        const bool early = start < share * seconds;
        const auto pick = [&](const std::vector<Done>& list) -> const Gene& { const float u = random.unit(); return list[size_t(u * u * float(list.size()))].gene; };
        const auto known = [&]() -> const Gene& { return genes[random.range(0, int(genes.size()) - 1)]; };
        for (Job& j : jobs) {
            const float u = random.unit();
            j = {known(), random.next(), 40.f, 1.f, 1, early};
            if (early) {
                j.from = -2, j.heat = 3;
                if (u < .7f && !fast.empty()) {
                    j.gene = pick(fast), j.heat = u < .3f ? 2.f : .5f;
                } else if (u < .9f) {  // a new line down the hill
                    Gene& g = j.gene;
                    const float a = 203 + random.normal() * 5;
                    constexpr int gaps[10] = {15, 16, 17, 19, 19, 19, 17, 17, 17, 15};
                    for (int i = 0; i < 6; ++i) g.roll[i] = a + 2 * i + random.normal() * 8;
                    for (int i = 0; i < 10; ++i) g.gap[i] = uint8_t(std::max(14, gaps[i] + random.range(-1, 2)));
                    g.rolls = uint8_t(random.range(125, 156)), g.spin = uint8_t(random.range(8, 12));
                    g.curve = g.roll[5] + random.normal() * 20;
                    j.heat = 30;
                }
            } else if (u < .45f && !fast.empty()) {  // an early arrival with a known way over the tree, new wind
                const Gene tree = u < .2f && !elite.empty() ? pick(elite) : known();
                j.gene = tree;
                const Gene& f = pick(fast);
                std::copy(f.roll, f.roll + 6, j.gene.roll), std::copy(f.gap, f.gap + 10, j.gene.gap);
                std::copy(f.way, f.way + 6, j.gene.way), std::copy(f.cut, f.cut + 3, j.gene.cut), std::copy(f.hold, f.hold + 3, j.gene.hold);
                j.gene.rolls = f.rolls, j.gene.spin = f.spin, j.gene.curve = f.curve;
                j.gene.leaf[0] = f.leaf[0], j.gene.wind = f.wind;
                j.gene.seed = random.next();
            } else if (u < .9f && !elite.empty()) {
                j.gene = pick(elite);
                j.heat = u < .6f ? 5.f : 1.f, j.reseed = u < .6f ? .3f : .02f;
                j.from = random.unit() < .5f ? 1 : random.unit() < .5f ? 0 : -2;
            }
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
        if (early) {
            keep(fast, done, 6000, opening, 40);
        } else {
            keep(elite, done, 6000, [&](const Gene& g) { return opening(g) * 1000003u ^ g.seed; }, 8);
        }
        longest = std::max(longest, elapsed() - start);
        int landed = 0;
        for (const Done& d : done) landed += d.result.land > 0;
        std::fprintf(stderr, "wave %d %.1fs %s best %.3f (land %d) landed %d/%d  %.3g inputs %.3g frames, %.1f frames each\n", wave, elapsed(),
                     early ? "arrival" : "landing", (early ? fast : elite)[0].result.cost, (early ? fast : elite)[0].result.land, landed, chains, double(tries), double(frames), double(frames) / double(tries));
    }
    for (const Done& d : elite) show(d.gene, d.result);
    for (const Done& d : fast) show(d.gene, d.result);  // cost 1000 + frame of arrival
}
