// TASの入力(research/dss2-tas-input.csv)をモデルに流し、毎Fの記録(research/dss2-tas-100.csv)と比べる
// 使い方: replay wall.mesh 記録.csv 入力.csv 開始F 終了F 開始時の段数。開始Fは段数付きの離陸の直前(次のFで離れるF)
#include "koopa_sim.hpp"
#include <cstdlib>
#include <map>
struct Rec { V3 p; float vy, yaw; };
int main(int c, char** a) {
    if (const char* e = getenv("EPS")) gEps = (float)atof(e);
    Mesh m; if (c < 7 || !m.load(a[1])) return 1;
    std::map<int, Rec> R; std::map<int, Input> I; char l[256]; FILE* f = fopen(a[2], "r"); if (!f || !fgets(l, 256, f)) return 1;
    while (fgets(l, 256, f)) { int k; Rec r; if (sscanf(l, "%d,%f,%f,%f,%f,%f", &k, &r.p.x, &r.p.y, &r.p.z, &r.vy, &r.yaw) == 6) R[k] = r; }
    f = fopen(a[3], "r"); if (!f || !fgets(l, 256, f)) return 1;
    while (fgets(l, 256, f)) { int k, h, p, t; Input i; if (sscanf(l, "%d,%f,%f,%d,%d,%d", &k, &i.sx, &i.sz, &h, &p, &t) == 6) { i.hold = h; i.press = p; i.attack = t; I[k] = i; } }
    int s = atoi(a[4]), e = atoi(a[5]); Koopa k; k.col.mesh = &m; k.p = R[s].p; V3 d = R[s].p - R[s - 1].p; k.v = {d.x, R[s].vy, d.z};
    float y = R[s].yaw * (float)M_PI / 180; k.front = {std::sin(y), 0, std::cos(y)}; k.stage = atoi(a[6]); k.set(JUMP_START);
    if (k.stage < 0) { k.stage = 0; k.nrv = MOVE; k.step = 30; k.col.since = 0; k.col.gn = {0, 1, 0}; k.col.ground = true; k.v = {k.v.x * 1.027f, -8, k.v.z * 1.027f};   // 坂に押し戻される分だけ、実際の速さは移動量より大きい
        for (int t = s; t < 7262; t++) { I[t].sx = std::sin(y); I[t].sz = std::cos(y); } }   // -1: 地面を走っている所から
    double worst = 0;
    for (int t = s + 1; t <= e; t++) {
        Nerve was = k.nrv; k.update(I[t]); if (!R.count(t)) continue;
        V3 q = k.p - R[t].p; worst = std::max<double>(worst, q.len());
        if (getenv("V") || was != k.nrv || k.col.ground || I[t].attack || t == e) {
            printf("%d N%d 段%d 記録(%.1f %.1f %.1f vy%.1f) モデル(%.1f %.1f %.1f vy%.1f) 差%.2f", t, k.nrv, k.stage, R[t].p.x, R[t].p.y, R[t].p.z, R[t].vy, k.p.x, k.p.y, k.p.z, k.v.y, q.len());
            for (Hit& h : k.col.hits) if (getenv("V") || h.n.y > .3f) printf(" [%s#%d %s %.1f]", m.parts[h.part].name.c_str() + 24, h.prism, h.face ? "面" : "端", h.pen);
            puts("");
        }
        if (q.len() > 60) { puts("ずれたので終わり"); break; }
    }
    printf("最大の差 %.2f\n", worst);
}
