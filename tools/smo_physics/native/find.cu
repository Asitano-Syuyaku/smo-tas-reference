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
#include "find.hpp"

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
#endif

int main(int argc, char** argv) {
    if (argc < 3) return 2;
    const std::string mode = argv[2];
    const bool sample = mode == "sample", search = mode == "search" || sample, same = mode == "same", trace = mode == "trace";
    if (!search && !same && !trace && mode != "check") return 2;
    // search CHAINS ROUNDS SEED [WAVES | SECONDSs [FILE]]; sample COUNT CHANGES SEED
    // FILE holds the best candidates after every wave.
    if (search && (argc < 6 || argc > (sample ? 6 : 8))) return 2;
    const std::string length_ = argc >= 7 ? argv[6] : "1";
    if (length_.empty()) return 2;
    const double limit = length_.back() == 's' ? std::atof(length_.c_str()) : 0;
    const int waves = limit > 0 ? 1 << 30 : std::atoi(length_.c_str());
    const char* keep = argc == 8 ? argv[7] : nullptr;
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
    std::vector<Segment> original(size);
    std::vector<Controller> pads(size);
    std::vector<Dial> dials(size);
    for (int i = 0; i < size; ++i) {
        Controller& p = pads[i];
        original[i] = {0,i,i,-1};
        if (!(stream >> original[i].duration >> p.stick.x >> p.stick.z >> p.raw.x >> p.raw.z >> p.keys >> p.motion
              >> dials[i].degrees >> dials[i].radius)
            || original[i].duration < 1) return 2;
    }
    const char* cutoff = std::getenv("SMO_LAST");
    const int last = cutoff ? std::atoi(cutoff) : 1 << 30;
    int first = 0;
    if (const char* from = std::getenv("SMO_FIRST")) {
        const int earliest = std::atoi(from);
        // The seed is the state after 'frame'. A run straddling the boundary stays intact.
        for (int f = frame+1; first < size && f < earliest; ++first) f += original[first].duration;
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
        for (const auto& e : elites) {
            std::fprintf(file,"%.9g |",e.score.cost);
            for (const auto& s : e.gene) std::fprintf(file," %d,%d,%d,%d",s.duration,s.stick,s.buttons,s.angle);
            std::fputc('\n',file);
        }
        if (!std::fclose(file)) std::rename(name.c_str(),keep);
    };
    int length = 0;
    for (auto s : original) length += s.duration;
    std::vector<Score> history(same ? length : 0);
    const auto start = std::chrono::steady_clock::now();
#ifdef __CUDACC__
    if (same || search) {
        const auto gpu = build([](const auto& v) {
            using T = typename std::decay_t<decltype(v)>::value_type;
            auto* p = allocate<T>(v.size());
            require(cudaMemcpy(p,v.data(),v.size()*sizeof(T),cudaMemcpyHostToDevice));
            return p;
        });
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
    {
        for (int wave = 0; more(wave); ++wave) {
        std::vector<std::thread> threads;
        const unsigned first = seed+unsigned(wave)*count;
        const int starts = int(bases.size()/size);
        const int workers = std::min(count,4);
        for (int k = 0; k < workers; ++k) threads.emplace_back([&,k] {
            auto e = std::make_unique<Experiment>();
#ifndef __CUDACC__
            std::unique_ptr<Prefixes> prefixes;
            if (!sample && rounds) {
                prefixes = std::make_unique<Prefixes>();
                e->prefixes = prefixes.get();
            }
#endif
            std::vector<uint8_t> active(line && rounds ? size : 0);
            if (!active.empty()) e->steering.active = active.data();
            std::vector<Segment> gene(size);
            // Neighbouring lanes try nearby edits. Keep them on one worker
            // to reuse identical trials, distributing every group evenly.
            for (int group = 0; group < count; group += 64) {
                const int n = std::min(count-group,64);
                for (int i = group+k*n/workers; i < group+(k+1)*n/workers; ++i) {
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
    const auto print = [&](const Score& score, const Segment* g) {
        std::printf("%.9g |",score.cost);
        for (int i = 0; i < size; ++i) std::printf(" %d,%d,%d,%d",g[i].duration,g[i].stick,g[i].buttons,g[i].angle);
        std::puts("");
    };
    print(s,gene);
    int bad = 0;
    for (size_t i = 1; i < elites.size(); ++i) {
        if (matches(elites[i].score,elites[i].gene.data())) print(elites[i].score,elites[i].gene.data());
        else ++bad;
    }
    if (bad) std::fprintf(stderr,"%d of the other candidates differ on the CPU\n",bad);
}
