// Query the private local KFRKCL1 mesh without exporting triangles.
#include "../simulator/src/geom.hpp"

extern "C" {
kfrgeo::Mesh* open_course(const char* path) {
    try { return new kfrgeo::Mesh(kfrgeo::Mesh::load(path)); }
    catch (...) { return nullptr; }
}

void close_course(kfrgeo::Mesh* mesh) { delete mesh; }

// TJ starts at y=600 with vy=25 for the first ten ticks.
// Test only static Ground000 while the lower sphere can touch the stump.
int stump_hit(const kfrgeo::Mesh* mesh, const double* xz) {
    for (int i=0; i<=8; ++i) {
        for (int height : {65,105}) {
            bool hit = false;
            mesh->sphere_each({xz[2*i],600.0+25*i+height,xz[2*i+1]},55.,
                [&](const auto& h) { if (h.object==0) hit=true; });
            if (hit) return i;
        }
    }
    return -1;
}
}
