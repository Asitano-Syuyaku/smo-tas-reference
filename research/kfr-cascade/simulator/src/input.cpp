#include "input.hpp"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace kfr::input {
namespace {
constexpr double pi=3.1415926535897932384626433832795;
constexpr std::size_t max_frames=20000;
std::string trim(const std::string& s) {
    auto i=s.find_first_not_of(" \t\r\n"); if(i==s.npos) return {};
    return s.substr(i,s.find_last_not_of(" \t\r\n")-i+1);
}
double finite_number(const std::string& text) {
    const auto s=trim(text);
    std::size_t p=0; double x=std::stod(s,&p);
    if(p!=s.size() || !std::isfinite(x)) throw std::invalid_argument("invalid finite number: "+s);
    return x;
}
int integer(const std::string& text) {
    const std::string s=trim(text);
    int n{}; const char* end=s.data()+s.size();
    auto result=std::from_chars(s.data(),end,n);
    if(result.ec!=std::errc{} || result.ptr!=end) throw std::invalid_argument("invalid integer: "+s);
    return n;
}
std::vector<std::string> split(const std::string& s, char sep) {
    std::vector<std::string> out;
    std::size_t i=0;
    for(;;) {
        auto j=s.find(sep,i); out.push_back(trim(s.substr(i,j==s.npos?j:j-i)));
        if(j==s.npos) return out;
        i=j+1;
    }
}
std::int16_t axis(const std::string& s) {
    int n=integer(s); if(n < -32768 || n > 32767) throw std::out_of_range("stick axis outside int16");
    return static_cast<std::int16_t>(n);
}
std::array<float,3> vec3(const std::vector<std::string>& a,std::size_t start) {
    std::array<float,3> r{};
    for(std::size_t i=0;i<r.size();++i) {
        auto x=finite_number(a.at(i+start)); r[i]=static_cast<float>(x);
        if(!std::isfinite(r[i])) throw std::out_of_range("sensor axis outside float range");
    }
    return r;
}
double wrap(double degrees) {
    const double d=std::fmod(degrees,360.);
    return d<0 ? d+360. : d;
}
void motion_macro(Pad& p, const std::string& token) {
    // Pinned TSV-TAS-2-GUI STAS macro values. Do not turn raw two-hand pulses into one button.
    bool both=false; char dir='u';
    if(token!="m") {
        if(token.size()<3 || token.size()>4 || token[1]!='-' ||
            std::string("udlr").find(token[2])==std::string::npos ||
            (token.size()==4 && token[3]!=token[2])) throw std::invalid_argument("unknown motion "+token);
        dir=token[2]; both=token.size()==4;
    }
    Sensor s{};
    if(dir=='u' || dir=='d') {
        s.accel={0,3,0}; const float magnitude=both?2.f:3.f;
        s.gyro={dir=='u'?-magnitude:magnitude,0,0};
    } else {
        const float sign=dir=='l' ? -1.f:1.f;
        s.accel={3.f*sign,0,0};s.gyro={0,-2.f*sign,0};
    }
    p.left=s; p.right=both?s:Sensor{};
    p.shake=true;
}
void token_to_pad(Pad& p,const std::string& token,bool independent) {
    if(token.empty()) return;
    if(token=="a") p.a=true;
    else if(token=="b") p.b=true;
    else if(token=="x") p.x=true;
    else if(token=="y") p.y=true;
    else if(token=="zl") p.zl=true;
    else if(token=="+" || token=="plus") p.plus=true;
    else if(token=="m" || token.rfind("m-",0)==0) motion_macro(p,token);
    else {
        auto i=token.find('(');
        if(i==token.npos || token.back()!=')') throw std::invalid_argument("unsupported input "+token);
        auto name=token.substr(0,i);
        auto a=split(token.substr(i+1,token.size()-i-2),';');
        if(name=="ls" && (a.size()==1 || a.size()==2)) {
            set_polar(p,a.size()==1?1.:finite_number(a[0]),finite_number(a.back())); return;
        }
        if(name=="lsx" && a.size()==2) {p.lx=axis(a[0]); p.ly=axis(a[1]);return;}
        if((name=="al"||name=="ar") && a.size()==3) {
            (name=="al"?p.left:p.right).accel=vec3(a,0); return;
        }
        if((name=="gl"||name=="gr") && independent && a.size()==6) {
            (void)vec3(a,0); // STAS stores angular velocity, not Euler orientation.
            (name=="gl"?p.left:p.right).gyro=vec3(a,3);return;
        }
        throw std::invalid_argument("unsupported input, arity or gyro mode: "+token);
    }
}
} // namespace
double Pad::strength() const {
    return std::min(1.,std::hypot(static_cast<double>(lx),static_cast<double>(ly))/32767.);
}
std::optional<double> Pad::heading(double normal_up_world_deg) const {
    if(lx==0 && ly==0) return std::nullopt;
    if(mode==StickMode::Normal && !std::isfinite(normal_up_world_deg)) return std::nullopt;
    const double polar_deg=std::atan2(static_cast<double>(ly),static_cast<double>(lx))*180./pi;
    return wrap(polar_deg+(mode==StickMode::Absolute ? 90. : normal_up_world_deg-90.));
}
void set_polar(Pad& p,double r,double degrees) {
    if(!std::isfinite(degrees) || !std::isfinite(r) || r<0. || r>1.)
        throw std::invalid_argument("stick polar requires strength [0,1] and a finite angle");
    // The exporter uses int(32767*r*cos/sin(radians(theta))), i.e. truncation toward zero.
    const double theta=degrees*(pi/180.);
    p.lx=static_cast<std::int16_t>(32767.*r*std::cos(theta));
    p.ly=static_cast<std::int16_t>(32767.*r*std::sin(theta));
}
Timeline parse_stream(std::istream& source,bool strict_course) {
    Timeline frames(1); StickMode mode=StickMode::Normal; bool independent=false;
    std::string line; std::size_t line_no=0;
    while(std::getline(source,line)) {
        ++line_no;
        try {
            if(line_no==1 && line.compare(0,3,"\xef\xbb\xbf")==0) line.erase(0,3);
            const auto stripped=trim(line);
            if(stripped.empty() || stripped.rfind("//",0)==0) continue;
            if(stripped[0]=='$') {
                auto eq=stripped.find('=');
                if(eq==stripped.npos || trim(stripped.substr(0,eq))!="$independent_gyro" ||
                   (trim(stripped.substr(eq+1))!="true" && trim(stripped.substr(eq+1))!="false"))
                    throw std::invalid_argument("unsupported directive: "+stripped);
                independent=trim(stripped.substr(eq+1))=="true"; continue;
            }
            if(stripped[0]=='/') {
                std::istringstream iss(stripped); std::string cmd,arg,extra; iss>>cmd>>arg;
                if(iss>>extra) throw std::invalid_argument("extra command argument");
                if(cmd=="/speed" && integer(arg)>0) continue;
                if(cmd=="/absStick" && (arg=="on"||arg=="off")) {
                    mode=arg=="on"?StickMode::Absolute:StickMode::Normal;
                    continue;
                }
                throw std::invalid_argument("unsupported command: "+stripped);
            }
            auto cells=split(line,'\t'); int count=integer(cells.at(0));
            if(count<=0 || static_cast<std::size_t>(count)>max_frames-(frames.size()-1))
                throw std::out_of_range("nonpositive duration or timeline exceeds limit");
            Pad p{}; p.mode=mode;
            for(std::size_t i=1;i<cells.size();++i) token_to_pad(p,cells[i],independent);
            auto requested=[](const Sensor& s){return std::any_of(s.gyro.begin(),s.gyro.end(),[](float x){return x!=0;});};
            p.shake=p.shake || requested(p.left) || requested(p.right);
            frames.insert(frames.end(),count,p);
        } catch (const std::exception& e) {
            throw std::invalid_argument("TSV line "+std::to_string(line_no)+": "+e.what());
        }
    }
    if(source.bad()) throw std::runtime_error("TSV read failure");
    if(strict_course) {
        if(frames.size()<=412) throw std::invalid_argument("course script ends before frame 412");
        for(std::size_t f=1;f<frames.size();++f)
            if(frames[f].mode!=(f<412?StickMode::Normal:StickMode::Absolute))
                throw std::invalid_argument("KFRCascade5 needs Normal F1..411, Absolute from F412; mismatch at F"+std::to_string(f));
    }
    return frames;
}
Timeline parse_file(const std::string& path,bool strict_course) {
    std::ifstream fs(path); if(!fs) throw std::runtime_error("cannot open TSV: "+path);
    return parse_stream(fs,strict_course);
}
} // namespace kfr::input
