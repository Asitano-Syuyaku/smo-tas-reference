#include "../src/input.hpp"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>

using namespace kfr::input;
namespace {
void check(bool p,const char* m) { if(!p) throw std::runtime_error(m); }
Timeline parse(const char* s,bool strict=false) {std::istringstream in(s);return parse_stream(in,strict);}
void must_fail(const char* s,bool strict=false) {
    try { (void)parse(s,strict); } catch(const std::exception&) { return; }
    throw std::runtime_error("invalid script accepted");
}
} // namespace
int main(int argc,char**argv) {
    try {
        const auto t=parse("410\t\n1\tzl\tlsx(-21255; 24937)\n/speed 6\n/absStick on\n1\tls(114)\n",true);
        check(t.size()==413 && t[411].mode==StickMode::Normal && t[411].lx==-21255 && t[411].ly==24937 && t[411].zl, "normal F411");
        check(t[412].mode==StickMode::Absolute && !t[412].zl && t[412].lx==-13327 && t[412].ly==29934, "AB F412");
        const double n=std::numeric_limits<double>::quiet_NaN();
        check(!t[411].heading(n) && t[412].heading(n) && std::abs(*t[412].heading(n)-204.)<0.003, "AB independent of camera");
        const auto v=parse("1\tls(90)\n1\tls(0)\n1\tls(0.11;226.70529)\n1\n");
        check(v[1].heading(80.)==80. && v[2].heading(80.)==350., "normal camera frame");
        check(!v[4].heading(1.) && v[4].strength()==0., "no invented neutral heading");
        auto p=parse("1\tls(226.70529)\n")[1];check(p.lx==-22470 && p.ly==-23849, "quantized reference");
        const auto held=parse("1\ty\tzl\n1\ty\tzl\tx\n1\ty\tzl\n");
        check(!held[1].x && held[2].x && held[2].y && held[2].zl && !held[3].x && held[3].y,
              "X boost while holding Y");
        auto s=parse("$independent_gyro = true\r\n1\t+\tal(3;3;0)\tgl(0;0;0;-3;-3;0)\n1\tm-uu\tb\n1\t\n");
        check(s[1].left.accel[0]==3 && s[1].left.gyro[1]==-3 && s[1].right.gyro[0]==0 && s[1].plus && s[1].shake,"independent left motion");
        check(s[2].left.gyro[0]==-2 && s[2].right.gyro[0]==-2 && s[2].b && !s[2].plus,"both motion; new buttons");
        check(s[3].left.gyro[0]==0 && s[3].right.accel[1]==0 && !s[3].shake && !s[3].b,"one-frame motion not sticky");
        must_fail("/absStick on\n420\tls(90)\n",true);must_fail("412\t\n/absStick on\n1\n",true);
        must_fail("411\n",true); must_fail("411\n1\n",true);
        must_fail("3\tls(NaN)\n");must_fail("1\tlsx(32768;0)\n"); must_fail("1\tsomething\n");
        must_fail("1\tgr(0;0;0;-3;0;0)\n");must_fail("20001\n");
        if(argc>1) {
            auto full=parse_file(argv[1]);
            check(full.size()>522 && full[3].plus && full[13].a, "course menu prefix");
            check(full[299].zl && full[299].y && !full[298].y, "F299 Roll");
            check(full[411].mode==StickMode::Normal && full[411].right.accel[1]==3 && full[411].right.gyro[0]==-3 && full[411].shake &&
                  full[412].mode==StickMode::Absolute && !full[412].shake, "real F411/412 boundary and gyro");
            check(full[437].left.gyro[0]==-2 && full[437].right.gyro[0]==-2 &&
                  !full[437].heading(n) && full[438].b && full[442].b && full[473].b && !full[474].b &&
                  full[479].b && full[486].b && !full[487].b && full[522].zl && full[522].y, "g15 reference events");
        }
        std::cout<<"input tests passed\n"; return EXIT_SUCCESS;
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return EXIT_FAILURE;}
}
