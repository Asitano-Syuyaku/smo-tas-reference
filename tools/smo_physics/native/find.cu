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

struct Output { Score score; long long frames; bool done; };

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
__global__ void launch(Task t, Experiment* scratch, Output* out, Segment* result, int count, int rounds, unsigned seed, Score* history, bool sample, bool fresh) {
    const int i = blockIdx.x*blockDim.x + threadIdx.x;
    if (i >= count || (!fresh && out[i].done)) return;
    Experiment& e = fresh ? *new (scratch+i) Experiment : scratch[i];
    Segment* best = result + i*t.count;
    Segment* gene = best + count*t.count;
    if (fresh) {
        e.history = history;
        if (sample) e.prepare(t,best,rounds,seed+i);
        else e.start(t,gene,best,rounds,seed+i,seed+i/64);
    }
    out[i].done = sample ? !e.play(t,best) : !e.advance(t,gene,best,rounds,false);
    out[i].score = sample ? e.state.score : e.result;
    out[i].frames = e.frames;
}
#endif

int main(int argc, char** argv) {
    if (argc < 3) return 2;
    const std::string mode = argv[2];
    const bool sample = mode == "sample", search = mode == "search" || sample, same = mode == "same", trace = mode == "trace";
    if (!search && !same && !trace && mode != "check") return 2;
    if (search && argc != 6) return 2;
    const int count = search ? std::atoi(argv[3]) : 1;
    const int rounds = search ? std::atoi(argv[4]) : 0;
    const unsigned seed = search ? unsigned(std::strtoul(argv[5],nullptr,10)) : 1;
    if (count < 1 || rounds < 0) return 2;
    SceneFile file(argv[1]);
    std::ifstream stream(std::string(argv[1])+".txt");
    int frame, ground, regions, goals, n, size;
    if (!(stream >> frame >> ground >> regions >> goals >> n >> size)
        || regions < 1 || goals < 1 || n < 1 || size < 1 || file.counts.size()!=2 || file.seeds.size()!=1
        || ground < 0 || ground >= int(file.offsets.size()) || file.records.size()!=file.offsets.size()+regions-1
        || file.counts[0] > Live::capacity || file.parts.size()!=size_t(file.counts[0]*file.counts[1])) return 2;
    std::vector<uint32_t> prisms(file.offsets.begin(),file.offsets.end());
    prisms.resize(file.records.size(),prisms[ground]);
    std::vector<int> cfg(8);
    for (auto& x : cfg) stream >> x;
    if (cfg[0] > Grove::kFixed || (cfg[0]+3 > file.counts[0] && cfg[0]>=0) || cfg[3]>=file.counts[0]
        || (cfg[3]>=0 && (cfg[4]<=0 || cfg[5]<=0))) return 2;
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
    for (int i = 0; i < size; ++i) {
        Controller& p = pads[i];
        original[i] = {0,i,i};
        if (!(stream >> original[i].duration >> p.stick.x >> p.stick.z >> p.raw.x >> p.raw.z >> p.keys >> p.motion)
            || original[i].duration < 1) return 2;
    }
    const auto build = [&](auto place) {
        const Part* parts = place(file.parts);
        const Physics physics{Shapes::make(false),Shapes::make(true),Shapes::cappy(),place(joints),n,place(prisms),
                              place(boxes),ground,int(file.offsets.size()),regions};
        const Arena arena{physics,{file.meshes(place),parts,file.counts[0]},place(cfg),place(data),
                          file.counts[1]>1 ? parts : nullptr,file.counts[1]};
        return Task{arena,place(file.seeds),place(targets),place(original),place(pads),frame,goals,size};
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
    std::vector<Output> out(count);
    std::vector<Segment> result(size_t(count)*size);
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
        auto* d = allocate<Output>(count);
        auto* g = allocate<Segment>(2*result.size());
        Score* log = same ? allocate<Score>(length) : nullptr;
        auto* scratch = allocate<Experiment>(count);
        for (bool fresh = true, running = true; running; fresh = false) {
            launch<<<(count+63)/64,64>>>(gpu,scratch,d,g,count,rounds,seed,log,sample,fresh);
            require(cudaGetLastError());
            require(cudaMemcpy(out.data(),d,count*sizeof(Output),cudaMemcpyDeviceToHost));
            running = std::any_of(out.begin(),out.end(),[](const Output& o) { return !o.done; });
        }
        if (same) require(cudaMemcpy(history.data(),log,length*sizeof(Score),cudaMemcpyDeviceToHost));
        require(cudaMemcpy(result.data(),g,result.size()*sizeof(Segment),cudaMemcpyDeviceToHost));
    } else
#else
    if (same) { std::fprintf(stderr,"same requires CUDA\n"); return 2; }
#endif
    {
        const Task t = host();
        std::vector<std::thread> threads;
        const int workers = std::min(count,4);
        for (int k = 0; k < workers; ++k) threads.emplace_back([&,k] {
            auto e = std::make_unique<Experiment>();
            std::vector<Segment> gene(size);
            for (int i = k; i < count; i+=workers) {
                out[i].score = sample ? e->sample(t,gene.data(),rounds,seed+i)
                                      : e->search(t,gene.data(),result.data()+size_t(i)*size,rounds,seed+i,seed+i/64,trace);
                out[i].frames = e->frames;
            }
        });
        for (auto& thread : threads) thread.join();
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
    const int best = int(std::min_element(out.begin(),out.end(),[](const Output& a,const Output& b) {
        return a.score.cost < b.score.cost;
    })-out.begin());
    const Score& s = out[best].score;
    long long frames = 0;
    for (const auto& o : out) frames += o.frames;
    std::fprintf(stderr,"F%d stage %d/%d reason %d hash %08x %lld frames %.3fs %.0f F/s\n",
                 s.frame,s.stage,goals,s.reason,s.hash,frames,seconds,frames/seconds);
    if (s.capIssue) std::fprintf(stderr,"Mario only: unresolved Cappy state (issue %d)\n",s.capIssue);
    if (s.reason) std::fprintf(stderr,"unsupported F%d (reason %d)\n",s.frame+1,s.reason);
    if (trace) return s.reason ? 1 : 0;
    // Verify the entire winner without the checkpoint, including device results.
    auto e = std::make_unique<Experiment>();
    e->at = 0;
    const Segment* gene = result.data()+size_t(best)*size;
    std::vector<Score> replay(history.size());
    if (same) e->history = replay.data();
    const auto ref = e->run(host(),gene,true,false);
    if (ref.frame!=s.frame || ref.reason!=s.reason || ref.capIssue!=s.capIssue || ref.stage!=s.stage || ref.hash!=s.hash || ref.cost!=s.cost) {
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
    std::printf("%.9g |",s.cost);
    for (int i = 0; i < size; ++i) std::printf(" %d,%d,%d",gene[i].duration,gene[i].stick,gene[i].buttons);
    std::puts("");
}
