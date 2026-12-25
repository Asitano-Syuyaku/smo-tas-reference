// 1試行をモデルで流す(ゲームの記録との比較用)。標準入力: 1行目 "x y z vx vy vz 向き 段数"(離陸の直前のF)、以降1Fずつ "sx sz hold press attack"
#include "koopa_sim.hpp"
#include <cstdlib>
int main(int c, char** a) {
    if (const char* e = getenv("EPS")) gEps = (float)atof(e);
    Mesh m; if (c < 2 || !m.load(a[1])) return 1; Koopa k; k.col.mesh = &m; float y;
    if (scanf("%f %f %f %f %f %f %f %d", &k.p.x, &k.p.y, &k.p.z, &k.v.x, &k.v.y, &k.v.z, &y, &k.stage) != 8) return 1;
    y *= (float)M_PI / 180; k.front = {std::sin(y), 0, std::cos(y)}; k.set(JUMP_START); Input i; int h, p, t;
    while (scanf("%f %f %d %d %d", &i.sx, &i.sz, &h, &p, &t) == 5) { i.hold = h; i.press = p; i.attack = t; k.update(i); printf("%.2f %.2f %.2f %.3f %d %d\n", k.p.x, k.p.y, k.p.z, k.v.y, k.nrv, k.stage); }
}
