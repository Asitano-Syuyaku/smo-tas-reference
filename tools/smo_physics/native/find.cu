// Export with tools.smo_physics.find. The grid format must match dss_scene.library.
#define SMO_GRID_WIDE 260
#define SMO_GRID_TALL 300
#define SMO_NEAR 220
#include <algorithm>
#include <chrono>
#include <cstring>
#include <new>
#include <memory>
#include <string>
#include <thread>
#include "load.hpp"
#include "exact.hpp"

using namespace smo;

struct Output { Score score; long long frames; int proposals, skipped; bool done; };

#ifdef __CUDACC__
static void require(cudaError_t error) {
    if (error != cudaSuccess) {
        std::fprintf(stderr, "%s\n", cudaGetErrorString(error));
        std::exit(1);
    }
}
template<class T> static T* allocate(size_t n) {
    T* p;
    require(cudaMalloc(&p,n*sizeof(T)));
    return p;
}
__global__ void launch(Task t, const Segment* bases, int elites, Experiment* scratch, Output* out, Segment* result, int count, int rounds, unsigned seed, Score* history, uint8_t* active, bool sample, bool fresh) {
    const int i = blockIdx.x*blockDim.x + threadIdx.x;
    if (i >= count || (!fresh && out[i].done)) return;
    Experiment& e = fresh ? *new (scratch+i) Experiment : scratch[i];
    Segment* best = result + i*t.count;
    Segment* gene = best + count*t.count;
    if (fresh) {
        e.history = history;
        e.steering.chain = i;
        if (active) e.steering.active = active+size_t(i)*t.count;
        if (sample) e.prepare(t,best,rounds,seed+i);
        else e.start(t,bases+(i/64%elites)*t.count,gene,best,rounds,seed+i,active ? i/64 : seed+i/64);
    }
    out[i].done = sample ? !e.play(t,best) : !e.advance(t,gene,best,rounds,false);
    if (!out[i].done) return;
    out[i].score = sample ? e.state.score : e.result;
    out[i].frames = e.frames;
    if (!sample) {
        out[i].proposals = e.round > 0 ? e.round : 0;
        out[i].skipped = e.skipped;
    }
}

__global__ void enumerate(Task t, Experiment* scratch, const Progress* saved, const Axes* cells,
                          ExactResult* out, int restart, int first, int end, int lanes, int count) {
    const int i = blockIdx.x*blockDim.x + threadIdx.x;
    if (i < lanes)
        out[i] = exactLanePrepared(t,*new (scratch+i) Experiment,*saved,restart,first,end,i,lanes,count,cells);
}
#endif

static int cpuThreads() {
    const int hw = std::max(1, int(std::thread::hardware_concurrency()));
    if (const char* env = std::getenv("SMO_THREADS")) {
        const int n = std::atoi(env);
        if (n > 0) return n;
        if (n == 0) return hw;
    }
    return std::min(4, hw);
}

static ExactResult exactSearch(const Task& hostTask,
#ifdef __CUDACC__
                               const Task& devTask,
#endif
                               const std::vector<Axes>& cells, int first, int end, int count) {
    const ExactPrefix prefix = prepareExact(hostTask, first);
    if (prefix.ended) {
        ExactResult early;
        early.score = prefix.earlyScore;
        early.frames = prefix.frames;
        return early;
    }
#ifdef __CUDACC__
    const int lanes = std::min(count,4096);
    std::vector<ExactResult> results(lanes);
    auto* out = allocate<ExactResult>(lanes);
    auto* scratch = allocate<Experiment>(lanes);
    auto* dSaved = allocate<Progress>(1);
    auto* dCells = allocate<Axes>(cells.size());
    require(cudaMemcpy(dSaved,&prefix.saved,sizeof(Progress),cudaMemcpyHostToDevice));
    require(cudaMemcpy(dCells,cells.data(),cells.size()*sizeof(Axes),cudaMemcpyHostToDevice));
    enumerate<<<(lanes+63)/64,64>>>(devTask,scratch,dSaved,dCells,out,prefix.restart,first,end,lanes,count);
    require(cudaGetLastError());
    require(cudaMemcpy(results.data(),out,lanes*sizeof(ExactResult),cudaMemcpyDeviceToHost));
#else
    const int lanes = std::min(count,cpuThreads());
    std::vector<ExactResult> results(lanes);
    std::vector<std::thread> workers;
    for (int i = 0; i < lanes; ++i) workers.emplace_back([&,i] {
        auto e = std::make_unique<Experiment>();
        results[i] = exactLanePrepared(hostTask,*e,prefix.saved,prefix.restart,first,end,i,lanes,count,cells.data());
    });
    for (auto& worker : workers) worker.join();
#endif
    ExactResult best;
    best.frames = prefix.frames;
    for (const auto& result : results) {
        best.consider(result.score,result.index,result.distance);
        best.supported += result.supported;
        best.frames += result.frames;
    }
    return best;
}

int main(int argc, char** argv) {
    if (argc < 3) return 2;
    const std::string mode = argv[2];
    const bool sample = mode == "sample", search = mode == "search" || sample, same = mode == "same", trace = mode == "trace";
    const bool exact = mode == "exact";
    if (!search && !exact && !same && !trace && mode != "check") return 2;
    // exact FIRST LAST ANGLE_FROM ANGLE_TO [RADIUS] (inclusive frame numbers)
    if (exact && argc != 7 && argc != 8) return 2;
    // search CHAINS ROUNDS SEED [WAVES | SECONDSs [FILE]]; sample COUNT CHANGES SEED
    // FILE holds the best candidates after every wave.
    if (search && (argc < 6 || argc > (sample ? 6 : 8))) return 2;
    const std::string length_ = search && argc >= 7 ? argv[6] : "1";
    if (length_.empty()) return 2;
    const double limit = length_.back() == 's' ? std::atof(length_.c_str()) : 0;
    const int waves = limit > 0 ? 1 << 30 : std::atoi(length_.c_str());
    const char* keep = search && argc == 8 ? argv[7] : nullptr;
    const int count = search ? std::atoi(argv[3]) : 1;
    const int rounds = search ? std::atoi(argv[4]) : 0;
    const unsigned seed = search ? unsigned(std::strtoul(argv[5],nullptr,10)) : 1;
    if (count < 1 || rounds < 0 || waves < 1) return 2;
    const char* setting = std::getenv("SMO_SEARCH_MODE");
    const bool line = mode == "search" && (!setting || !std::strcmp(setting,"line"));
    if (mode == "search" && setting && std::strcmp(setting,"line") && std::strcmp(setting,"legacy")) {
        std::fprintf(stderr,"SMO_SEARCH_MODE must be line or legacy\n");
        return 2;
    }
    SceneFile file(argv[1]);
    std::ifstream stream(std::string(argv[1])+".txt");
    int frame, ground, regions, goals, n, size;
    if (!(stream >> frame >> ground >> regions >> goals >> n >> size)
        || regions < 1 || goals < 1 || n < 1 || size < 1 || file.counts.size()!=2 || file.seeds.size()!=1
        || ground < 0 || ground >= int(file.offsets.size()) || file.records.size()!=file.offsets.size()+regions-1
        || file.counts[0] > Live::capacity || file.parts.size()!=size_t(file.counts[0]*file.counts[1])) return 2;
    std::vector<uint32_t> prisms(file.offsets.begin(),file.offsets.end());
    prisms.resize(file.records.size(),prisms[ground]);
    std::vector<int> cfg(10);
    for (auto& x : cfg) stream >> x;
    if (cfg[0] > Grove::kFixed || (cfg[0]+3 > file.counts[0] && cfg[0]>=0) || cfg[3]>=file.counts[0]
        || (cfg[3]>=0 && (cfg[4]<=0 || cfg[5]<=0)) || cfg[9]<0 || cfg[9]>Live::kClouds) return 2;
    std::vector<float> data(3+cfg[4]+cfg[5]);
    for (auto& x : data) stream >> x;
    std::vector<Player::Joint> joints(n);
    for (auto& x : joints) stream >> x.c >> x.s >> x.y >> x.z;
    std::vector<Box> boxes(regions);
    for (auto& b : boxes) stream >> b.lo.x >> b.lo.y >> b.lo.z >> b.hi.x >> b.hi.y >> b.hi.z;
    std::vector<Target> targets(goals);
    for (auto& g : targets) stream >> g.center.x >> g.center.y >> g.center.z >> g.radius >> g.horizontal
                                   >> g.height >> g.minimum >> g.grounded >> g.action >> g.capture;
    // Map frame-level changes inside a hold back to the prepared segments.
    const bool perFrame = (line && rounds) || exact;
    std::vector<Segment> original;
    std::vector<Controller> pads;
    std::vector<Dial> dials;
    std::vector<int> source;
    for (int i = 0; i < size; ++i) {
        int duration;
        Controller p;
        Dial dial;
        if (!(stream >> duration >> p.stick.x >> p.stick.z >> p.raw.x >> p.raw.z >> p.keys >> p.motion
              >> dial.degrees >> dial.radius) || duration < 1) return 2;
        const int unit = perFrame ? 1 : duration;
        for (int f = 0; f < duration; f += unit) {
            const int j = int(original.size());
            original.push_back({unit,j,j,-1});
            pads.push_back(p);
            dials.push_back(dial);
            source.push_back(i);
        }
    }
    size = int(original.size());
    std::vector<Axes> cells;
    const auto write = [&](std::FILE* file, const Score& score, const Segment* gene) {
        std::fprintf(file,"%.9g |",score.cost);
        for (int i = 0; i < size;) {
            const Segment s = gene[i];
            const bool raw = exact && s.stick >= size;
            const int stick = source[raw ? i : s.stick], keys = source[s.buttons];
            int duration = s.duration;
            ++i;
            while (perFrame && i < size && source[i] == stick &&
                   (gene[i].stick >= size) == raw &&
                   source[gene[i].buttons] == keys && gene[i].angle == s.angle)
                duration += gene[i++].duration;
            std::fprintf(file," %d,%d,%d,%d",duration,stick,keys,s.angle);
            if (raw) {
                const Axes a = cells[s.stick-size];
                std::fprintf(file,",%d,%d",a.x,a.y);
            }
        }
        std::fputc('\n',file);
    };
    const char* cutoff = std::getenv("SMO_LAST");
    const int last = cutoff ? std::atoi(cutoff) : 1 << 30;
    int first = 0;
    if (const char* from = std::getenv("SMO_FIRST")) {
        const int earliest = std::atoi(from);
        // The seed is the state after 'frame'. Legacy keeps a run straddling the boundary intact.
        for (int f = frame+1; first < size && f < earliest; ++first) f += original[first].duration;
    }
    int begin = 0, end = 0;
    if (exact) {
        const auto number = [](const char* arg) {
            char* tail;
            const double x = std::strtod(arg,&tail);
            return *arg && !*tail && std::isfinite(x) ? x : -1.;
        };
        const double a = number(argv[3]), b = number(argv[4]);
        if (a <= frame || a-frame <= first || b < a || b-frame > size || b > last ||
            a != std::floor(a) || b != std::floor(b)) {
            std::fprintf(stderr,"exact: choose frames within F%d..F%d\n",frame+1+first,std::min(last,frame+size));
            return 2;
        }
        begin = int(a)-frame-1;
        end = int(b)-frame;
        const double radius = argc == 8 ? number(argv[7]) : dials[begin].radius;
        for (int i = begin; i < end; ++i) {
            if (dials[i].radius == -1) {
                std::fprintf(stderr,"exact: prepare with /absStick on or camera_yaw 180\n");
                return 2;
            }
            if (argc != 8 && (radius <= 0 || dials[i].radius != radius)) {
                std::fprintf(stderr,"exact: set --radius for neutral, lsx or mixed strengths\n");
                return 2;
            }
        }
        cells = arc(radius,number(argv[5]),number(argv[6]));
        if (cells.empty()) {
            std::fprintf(stderr,"exact: angles must be in [0,360] and radius in (0,1]\n");
            return 2;
        }
        pads.reserve(size+cells.size());
        for (const auto [x,y] : cells) pads.push_back({stick(x,y),{x/32767.f,y/32767.f},0,0});
    }
    const auto build = [&](auto place) {
        const Part* parts = place(file.parts);
        const Physics physics{Shapes::make(false),Shapes::make(true),Shapes::cappy(),place(joints),n,place(prisms),
                              place(boxes),ground,int(file.offsets.size()),regions};
        const Arena arena{physics,{file.meshes(place),parts,file.counts[0]},place(cfg),place(data),
                          file.counts[1]>1 ? parts : nullptr,file.counts[1]};
        return Task{arena,place(file.seeds),place(targets),place(original),place(pads),place(dials),frame,goals,size,last,first};
    };
    std::vector<std::shared_ptr<void>> copies;
    const auto host = [&] {
        return build([&](const auto& v) {
            using T = typename std::decay_t<decltype(v)>::value_type;
            if constexpr (std::is_same_v<T,Mesh> || std::is_same_v<T,Grid>) {
                auto copy = std::make_shared<std::vector<T>>(v);
                copies.push_back(copy);
                return static_cast<const T*>(copy->data());
            } else return v.data();
        });
    };
    const Task t = host();
    std::vector<Output> out(count);
    std::vector<Segment> result(size_t(count)*size);
    // The best candidates so far, one start for each group of chains.
    struct Elite { Score score; std::vector<Segment> gene; };
    std::vector<Elite> elites;
    std::vector<Segment> bases = original;
    long long played = 0, proposals = 0, skipped = 0;
    const auto began = std::chrono::steady_clock::now();
    const auto more = [&](int wave) {
        return wave < waves && (!wave || limit <= 0 || std::chrono::duration<double>(std::chrono::steady_clock::now()-began).count() < limit);
    };
    const auto gather = [&](int wave) {
        std::vector<int> order(count);
        for (int i = 0; i < count; ++i) {
            order[i] = i;
            played += out[i].frames;
            proposals += out[i].proposals;
            skipped += out[i].skipped;
        }
        std::sort(order.begin(),order.end(),[&](int a, int b) { return out[a].score.cost < out[b].score.cost; });
        for (int i = 0, taken = 0; i < count && taken < 64; ++i) {
            const Score& s = out[order[i]].score;
            if (s.reason || std::any_of(elites.begin(),elites.end(),[&](const Elite& e) { return e.score.hash == s.hash; })) continue;
            const auto* g = result.data()+size_t(order[i])*size;
            elites.push_back({s,{g,g+size}});
            ++taken;
        }
        std::stable_sort(elites.begin(),elites.end(),[](const Elite& a, const Elite& b) { return a.score.cost < b.score.cost; });
        if (elites.size() > 64) elites.resize(64);
        if (elites.empty()) return;
        bases.clear();
        for (const auto& e : elites) bases.insert(bases.end(),e.gene.begin(),e.gene.end());
        std::fprintf(stderr,"wave %d: F%d %.4f .. %.4f, %zu starts\n",wave,elites[0].score.frame,elites[0].score.cost,elites.back().score.cost,elites.size());
        if (!keep) return;
        const std::string name = std::string(keep)+".tmp";
        std::FILE* file = std::fopen(name.c_str(),"w");
        if (!file) return;
        for (const auto& e : elites) write(file,e.score,e.gene.data());
        if (!std::fclose(file)) std::rename(name.c_str(),keep);
    };
    int length = 0;
    for (auto s : original) length += s.duration;
    std::vector<Score> history(same ? length : 0);
    const auto start = std::chrono::steady_clock::now();
#ifdef __CUDACC__
    const auto device = [&] {
        return build([](const auto& v) {
            using T = typename std::decay_t<decltype(v)>::value_type;
            auto* p = allocate<T>(v.size());
            require(cudaMemcpy(p,v.data(),v.size()*sizeof(T),cudaMemcpyHostToDevice));
            return p;
        });
    };
    if (same || search) {
        const auto gpu = device();
        auto* active = line && rounds ? allocate<uint8_t>(result.size()) : nullptr;
        auto* d = allocate<Output>(count);
        auto* g = allocate<Segment>(2*result.size());
        Score* log = same ? allocate<Score>(length) : nullptr;
        auto* scratch = allocate<Experiment>(count);
        auto* from = allocate<Segment>(size_t(64)*size);
        for (int wave = 0; more(wave); ++wave) {
        require(cudaMemcpy(from,bases.data(),bases.size()*sizeof(Segment),cudaMemcpyHostToDevice));
        // A live chain consumes one launch per proposal plus the original.
        // Finished chains exit in the kernel. Read results only at wave end.
        const int steps = sample ? 0 : rounds;
        for (int step = 0; ; ++step) {
            launch<<<(count+63)/64,64>>>(gpu,from,int(bases.size()/size),scratch,d,g,count,rounds,seed+unsigned(wave)*count,log,active,sample,step==0);
            require(cudaGetLastError());
            if (step == steps) break;
        }
        require(cudaMemcpy(out.data(),d,count*sizeof(Output),cudaMemcpyDeviceToHost));
        require(cudaMemcpy(result.data(),g,result.size()*sizeof(Segment),cudaMemcpyDeviceToHost));
        if (search && !sample) gather(wave);
        }
        if (same) require(cudaMemcpy(history.data(),log,length*sizeof(Score),cudaMemcpyDeviceToHost));
    } else
#else
    if (same) { std::fprintf(stderr,"same requires CUDA\n"); return 2; }
#endif
    if (exact) {
#ifdef __CUDACC__
        const auto best = exactSearch(t,device(),cells,begin,end,int(cells.size()));
#else
        const auto best = exactSearch(t,cells,begin,end,int(cells.size()));
#endif
        std::fprintf(stderr,"exact F%d..F%d: %d/%zu supported\n",frame+begin+1,frame+end,best.supported,cells.size());
        if (best.index < 0) {
            std::fprintf(stderr,"exact: %s\n",best.frames ? "no supported candidate" : "input not reached");
            if (best.score.reason)
                std::fprintf(stderr,"unsupported F%d (reason %d)\n",best.score.frame+1,best.score.reason);
            return 1;
        }
        const auto [x,y] = cells[best.index];
        std::fprintf(stderr,"best lsx(%d;%d)\n",x,y);
        result = original;
        for (int i = begin; i < end; ++i) result[i].stick = size+best.index;
        out[0].score = best.score;
        out[0].frames = best.frames;
    } else {
#ifndef __CUDACC__
        std::unique_ptr<SharedTrialCache> sharedCache;
        if (line && rounds) sharedCache = std::make_unique<SharedTrialCache>();
#endif
        for (int wave = 0; more(wave); ++wave) {
        std::vector<std::thread> threads;
        const unsigned first = seed+unsigned(wave)*count;
        const int starts = int(bases.size()/size);
        const int workers = std::min(count,cpuThreads());
        for (int k = 0; k < workers; ++k) threads.emplace_back([&,k] {
            auto e = std::make_unique<Experiment>();
#ifndef __CUDACC__
            std::unique_ptr<Prefixes> prefixes;
            if (!sample && rounds) {
                prefixes = std::make_unique<Prefixes>();
                e->prefixes = prefixes.get();
            }
            if (sharedCache) e->sharedTrials = sharedCache.get();
#endif
            std::vector<uint8_t> active(line && rounds ? size : 0);
            if (!active.empty()) e->steering.active = active.data();
            std::vector<Segment> gene(size);
            // Neighbouring lanes try nearby edits. Keep them on one worker
            // to reuse identical trials, distributing every group evenly.
            for (int group = 0; group < count; group += 64) {
                const int n = std::min(count-group,64);
                for (int i = group+k*n/workers; i < group+(k+1)*n/workers; ++i) {
                    e->steering.chain = i;
                    out[i].score = sample ? e->sample(t,gene.data(),rounds,first+i)
                                          : e->search(t,bases.data()+size_t(i/64%starts)*size,gene.data(),result.data()+size_t(i)*size,
                                                      rounds,first+i,line ? i/64 : first+i/64,trace);
                    out[i].frames = e->frames;
                    if (!sample) {
                        out[i].proposals = e->round > 0 ? e->round : 0;
                        out[i].skipped = e->skipped;
                    }
                }
            }
        });
        for (auto& thread : threads) thread.join();
        if (search && !sample) gather(wave);
        }
    }
    const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
    if (sample) {
        // Every candidate, the failed ones too: compare the lines of two builds with diff.
        long long total = 0;
        for (int i = 0; i < count; ++i) {
            const Score& s = out[i].score;
            total += out[i].frames;
            std::printf("%d F%d stage %d reason %d cap %d cost %.9g at %.9g %.9g %.9g hash %08x\n",
                        i,s.frame,s.stage,s.reason,s.capIssue,s.cost,s.p.x,s.p.y,s.p.z,s.hash);
        }
        std::fprintf(stderr,"%d candidates %lld frames %.3fs %.0f F/s\n",count,total,seconds,total/seconds);
        return 0;
    }
    if (search) std::fprintf(stderr,"%s: %lld proposals, %lld skipped, %.0f proposals/s\n",
                             line ? "line" : "legacy",proposals,skipped,proposals/seconds);
    const int best = int(std::min_element(out.begin(),out.end(),[](const Output& a,const Output& b) {
        return a.score.cost < b.score.cost;
    })-out.begin());
    const Score s = elites.empty() ? out[best].score : elites[0].score;
    const long long frames = search ? played : out[0].frames;
    std::fprintf(stderr,"F%d stage %d/%d reason %d hash %08x %lld frames %.3fs %.0f F/s\n",
                 s.frame,s.stage,goals,s.reason,s.hash,frames,seconds,frames/seconds);
    if (s.capIssue) std::fprintf(stderr,"Mario only: unresolved Cappy state (issue %d)\n",s.capIssue);
    if (s.reason) std::fprintf(stderr,"unsupported F%d (reason %d)\n",s.frame+1,s.reason);
    if (trace) return s.reason ? 1 : 0;
    // Verify the entire winner without the checkpoint, including device results.
    auto e = std::make_unique<Experiment>();
    e->at = 0;
    const Segment* gene = elites.empty() ? result.data()+size_t(best)*size : elites[0].gene.data();
    std::vector<Score> replay(history.size());
    if (same) e->history = replay.data();
    const auto matches = [&](const Score& score, const Segment* input) {
        const Score ref = e->run(t,input,true,false);
        return ref.frame == score.frame && ref.reason == score.reason && ref.capIssue == score.capIssue &&
               ref.stage == score.stage && ref.hash == score.hash && ref.cost == score.cost;
    };
    if (!matches(s,gene)) {
        std::fprintf(stderr,"CPU replay mismatch\n");
        return 1;
    }
    if (same) {
        for (int i = 0; i < s.frame-frame; ++i) {
            const Score& a = history[i], &b = replay[i];
            if (a.hash!=b.hash || std::memcmp(&a.p,&b.p,sizeof(V3)) || std::memcmp(&a.v,&b.v,sizeof(V3))) {
                std::fprintf(stderr,"CPU/GPU mismatch F%d\n",frame+1+i);
                return 1;
            }
        }
        std::fprintf(stderr,"CPU/GPU match %d frames\n",s.frame-frame);
    }
    if (s.reason) return 1;
    write(stdout,s,gene);
    int bad = 0;
    if (elites.size() > 1) {
        const size_t rest = elites.size() - 1;
        std::vector<uint8_t> ok(rest, 0);
        const int rWorkers = std::min(int(rest), cpuThreads());
        if (rWorkers > 1) {
            std::vector<std::thread> rThreads;
            rThreads.reserve(rWorkers);
            for (int k = 0; k < rWorkers; ++k) rThreads.emplace_back([&, k] {
                auto re = std::make_unique<Experiment>();
                re->at = 0;
                for (size_t idx = size_t(k); idx < rest; idx += size_t(rWorkers)) {
                    const Score& sc = elites[idx + 1].score;
                    const Score ref = re->run(t, elites[idx + 1].gene.data(), true, false);
                    ok[idx] = (ref.frame == sc.frame && ref.reason == sc.reason && ref.capIssue == sc.capIssue &&
                               ref.stage == sc.stage && ref.hash == sc.hash && ref.cost == sc.cost) ? 1 : 0;
                }
            });
            for (auto& th : rThreads) th.join();
        } else {
            for (size_t idx = 0; idx < rest; ++idx)
                ok[idx] = matches(elites[idx + 1].score, elites[idx + 1].gene.data()) ? 1 : 0;
        }
        for (size_t idx = 0; idx < rest; ++idx) {
            if (ok[idx]) write(stdout, elites[idx + 1].score, elites[idx + 1].gene.data());
            else ++bad;
        }
    }
    if (bad) std::fprintf(stderr,"%d of the other candidates differ on the CPU\n",bad);
}
