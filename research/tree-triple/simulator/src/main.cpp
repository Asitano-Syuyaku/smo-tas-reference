#include "geom.hpp"
#include "input.hpp"
#include "motion.hpp"
#include <charconv>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <filesystem>
#include <algorithm>
using namespace std::literals;
namespace in = kfr::input;
namespace mot = kfr::motion;
namespace fs = std::filesystem;

static unsigned integer(std::string_view s, unsigned min, unsigned max) {
    unsigned value{};
    auto [p, e] = std::from_chars(s.data(), s.data() + s.size(), value);
    if (e != std::errc{} || p != s.data() + s.size() || value < min || value > max)
        throw std::runtime_error("integer outside supported range");
    return value;
}

static mot::Profile load_profile(const std::string& path) {
    mot::Profile p{};
    if (path.empty()) return p;
    std::ifstream f(path);
    if (!f) throw std::runtime_error("cannot open profile: " + path);
    // One fixed race setup, never a saved per-trial mid-run state.
    f.imbue(std::locale::classic());
    if (!(f >> p.position.x >> p.position.y >> p.position.z >> p.facing >> p.normal_up_world_deg))
        throw std::runtime_error("profile: expected race start x y z facing normal_camera_up_deg");
    for (double v : {p.position.x,p.position.y,p.position.z,p.facing,p.normal_up_world_deg})
        if (!std::isfinite(v) || std::abs(v) > 1.e6) throw std::runtime_error("non-finite or out-of-range profile field");
    std::string rest;
    if (f >> rest) throw std::runtime_error("profile: unexpected field");
    return p;
}

template<class State>
static std::ostream& emit(std::ostream& o, const State& s) {
    bool rock = s.jumpfire;
    if constexpr (requires { s.rock; }) rock = s.rock;
    kfrgeo::Vec3 corr{};
    if constexpr (requires { s.correction; }) corr = s.correction;
    bool valid = false;
    if constexpr (requires { s.physical_valid; }) valid = s.physical_valid;
    return o << s.frame << ',' << s.p.x << ',' << s.p.y << ',' << s.p.z << ','
             << s.v.x << ',' << s.v.y << ',' << s.v.z << ',' << s.facing << ','
             << mot::state_name(s) << ',' << s.contacts.floor << ',' << rock << ','
             << corr.x << ',' << corr.y << ',' << corr.z << ',' << s.qt << ','
             << valid << ',' << s.landed << ',' << s.jumpfire << ',' << s.contacts.consecutive << ',' << s.contacts.face << ',' << s.contacts.object << ',' << s.jump_stage << ',' << s.contacts.normal.x << ',' << s.contacts.normal.y << ',' << s.contacts.normal.z << ',' << s.view_yaw << '\n';
}

static unsigned end_frame(const in::Timeline& pad, unsigned requested) {
    const auto actual = static_cast<unsigned>(pad.size()-1); // element 0 is reserved
    return std::min(requested, actual);
}

template<class Sink>
static mot::State run(const kfrgeo::Mesh& mesh, const in::Timeline& pad, const mot::Profile& profile, unsigned end, Sink&& sink) {
    auto s = mot::initial(profile);
    if (end <= static_cast<unsigned>(s.frame)) throw std::runtime_error("input ends before race start");
    for (unsigned frame = s.frame + 1; frame <= end; ++frame) {
        mot::step(s,mesh,pad[frame],pad[frame-1],profile);
        if (s.frame != static_cast<int>(frame)) throw std::runtime_error("non-monotone model frame");
        for(double v:{s.p.x,s.p.y,s.p.z,s.v.x,s.v.y,s.v.z,s.facing})
            if (!std::isfinite(v)) throw std::runtime_error("model produced a non-finite state");
        sink(s);
    }
    return s;
}

static void trace(const kfrgeo::Mesh& mesh, const std::string& tsv, const std::string& output,
                  const mot::Profile& profile, unsigned end) {
    const auto pad = in::parse_file(tsv);
    if (output != "-" && fs::exists(output) && fs::equivalent(tsv,output))
        throw std::runtime_error("input TSV and output trace are the same file");
    // Buffer the small trace so a failed simulation never publishes a partially valid trace.
    std::ostringstream csv;
    csv.imbue(std::locale::classic());
    csv << std::setprecision(12) << "frame,x,y,z,vx,vy,vz,facing,state,floor,rock,correction_x,correction_y,correction_z,qt_roll,physical_valid,landed,jumpfire,floor_consecutive,floor_face,floor_object,jump_stage,floor_nx,floor_ny,floor_nz,view_yaw\n";
    run(mesh,pad,profile,end_frame(pad,end),[&](const auto& s){emit(csv,s);});
    if (output == "-") {
        if (!(std::cout << csv.str())) throw std::runtime_error("stdout write failed");
    } else {
        std::ofstream f(output);
        if (!f || !(f << csv.str())) throw std::runtime_error("cannot write trace: " + output);
        f.close();
        if (!f) throw std::runtime_error("cannot finish trace: " + output);
    }
}

int main(int argc,char** argv) try {
    if (argc == 1 || std::string_view(argv[1]) == "--help") {
        std::cout << "kfr_sim replay --mesh M --tsv I --out O [--profile P] [--end 538]\n"
                     "kfr_sim batch --mesh M [--profile P] [--end 538]   # TSV path, tab, trace path per stdin line\n"
                     "kfr_sim bench --mesh M --tsv I [--repeat 100] [--profile P] [--end 538]\n";
        return argc == 1 ? 2 : 0;
    }
    std::string mode = argv[1];
    if (mode != "replay" && mode != "batch" && mode != "bench") throw std::runtime_error("unknown subcommand");
    std::unordered_map<std::string,std::string> args;
    for(int i=2;i<argc;i+=2){
        std::string key = argv[i];
        const bool allowed = key=="--mesh" || key=="--profile" || key=="--end" ||
            (mode!="batch" && key=="--tsv") || (mode=="replay" && key=="--out") || (mode=="bench" && key=="--repeat");
        if(!allowed || i+1>=argc || !args.emplace(key,argv[i+1]).second)
            throw std::runtime_error("unknown, duplicate or missing option: "+key);
    }
    auto require = [&](const char* key) -> const std::string& {
        if (!args.contains(key) || args.at(key).empty()) throw std::runtime_error(std::string("required: ") + key);
        return args.at(key);
    };
    const auto end = args.contains("--end") ? integer(args.at("--end"), 298, 20000) : 538u;
    const auto profile = load_profile(args["--profile"]);
    const auto mesh = kfrgeo::Mesh::load(require("--mesh"));
    if (mode == "replay") {
        trace(mesh, require("--tsv"), require("--out"), profile, end);
    } else if (mode == "batch") {
        std::string line;
        unsigned n{};
        while (std::getline(std::cin,line)) {
            if (line.size()>16384) throw std::runtime_error("batch line too long");
            if (!line.empty() && line.back()=='\r') line.pop_back();
            const auto p = line.find('\t');
            if(p==0 || p==std::string::npos || p+1>=line.size() || line.find('\t',p+1)!=std::string::npos ||
               line.substr(p+1)=="-") throw std::runtime_error("batch expects source<TAB>destination at line "+std::to_string(n+1));
            trace(mesh,line.substr(0,p),line.substr(p+1),profile,end);
            ++n;
        }
        if (!std::cin.eof()) throw std::runtime_error("batch input error");
        std::cerr << "replays=" << n << '\n';
    } else {
        const auto repeat = args.contains("--repeat") ? integer(args.at("--repeat"),1,100000) : 100u;
        auto pad = in::parse_file(require("--tsv"));
        const auto last = end_frame(pad,end);
        double accum{};
        auto start = std::chrono::steady_clock::now();
        for(unsigned i=0;i<repeat;++i) accum += run(mesh,pad,profile,last,[](const auto&){}).p.x;
        const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
        std::cout << "replays=" << repeat << " frames_per_replay=" << last-profile.start_frame
                  << " seconds=" << seconds << " replays_per_second=" << repeat/seconds << " checksum=" << accum << '\n';
    }
    return 0;
} catch (const std::exception& e) {
    std::cerr << "kfr_sim: " << e.what() << '\n';
    return 2;
}
