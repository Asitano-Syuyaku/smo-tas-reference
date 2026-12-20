// Diagnostic for test/input_parity.py; not linked into the simulator.
#include "../src/input.hpp"
#include <iomanip>
#include <iostream>
#include <limits>
int main(int argc,char**argv) {
    if(argc!=2) return 2;
    try {
        auto t=kfr::input::parse_file(argv[1]);
        std::cout << std::setprecision(std::numeric_limits<float>::max_digits10);
        for(std::size_t f=1; f<t.size();++f) {
            const auto& p=t[f];
            const unsigned buttons=unsigned(p.a) | (unsigned(p.b)<<1) | (unsigned(p.x)<<2) | (unsigned(p.y)<<3) |
                                    (unsigned(p.zl)<<8) | (unsigned(p.plus)<<10);
            std::cout<<f<<' '<<(p.mode==kfr::input::StickMode::Absolute)<<' '<<buttons<<' '<<p.lx<<' '<<p.ly;
            for(auto sensor:{p.left,p.right}) {
                for(float a:sensor.accel) std::cout<<' '<<a;
                for(float g:sensor.gyro) std::cout<<' '<<g;
            }
            std::cout<<'\n';
        }
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
