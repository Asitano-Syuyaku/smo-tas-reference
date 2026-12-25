// 1段目の探索: 岩からのSJを離れた所から始め、向き・奥へ倒すF・継ぎ目で押すFを総当たりする。Fは FJ を押したF(7261)を 0 とする
// 使い方: stage1 wall.mesh 記録.csv 入力.csv tas  … TASのスティックで、奥へ倒すFだけを変える(昨日の実験との比較)
//         stage1 wall.mesh 記録.csv 入力.csv grid … 一定の向き→奥。CSVを出す
#include "koopa_sim.hpp"
#include <chrono>
#include <cstdlib>
#include <map>
struct Rec { V3 p; float vy, yaw; };
static std::map<int, Rec> R; static std::map<int, Input> I;
constexpr int T0 = 7261, S = 7314;
struct Out { int land = 0; V3 at; int fj = 0, tj = 0, first = 0, last = 0; float top = 0; };   // fj,tj: 跳べる「押すF」の数
template <class F> Out run(const Mesh& m, V3 dp, F stick, bool neutral) {
    Koopa k; k.col.mesh = &m; k.p = R[S].p + dp; V3 d = R[S].p - R[S - 1].p; k.v = {d.x, R[S].vy, d.z};
    float y = R[S].yaw * (float)M_PI / 180; k.front = {std::sin(y), 0, std::cos(y)}; k.stage = 1; k.set(JUMP_START);
    Out o; int t = S + 1 - T0;
    for (; t < 110; t++) {
        Input i; stick(t, i); i.hold = t < 76; k.update(i);
        if (k.p.y < 7000 && t > 70) return o;
        if (k.nrv == JUMP_END) { o.land = t; o.at = k.p; break; }
    }
    if (!o.land) return o;
    // 着地から4F目より前に押した分は、先行入力(10F)で同じ動きになる。1つずつではなくまとめて数える
    for (int p = o.land + 4; p < o.land + 25; p++) {
        Koopa q = k; bool jumped = false; int st = 0; float top = -1e9f;
        for (int u = o.land + 1; u < p + 60; u++) {
            Input i; stick(u, i); if (neutral && !jumped) i.sx = i.sz = 0;
            i.press = u == p; i.hold = u >= p && u < p + 20; q.update(i);
            if (!jumped && q.nrv == JUMP_START && q.step == 0) { jumped = true; st = q.stage; }
            if (q.nrv == FALL && !jumped) break;
            if (jumped) { top = std::max(top, q.p.y); if (q.v.y < 0) break; }
        }
        if (!jumped) break;                                         // もう落ちている
        int w = p == o.land + 4 ? 10 : 1;
        if (top > 8200) { (st == 3 ? o.tj : o.fj) += w; if (!o.first) o.first = w == 10 ? p - 9 : p; o.last = p; o.top = std::max(o.top, top); }
    }
    return o;
}
static void dir(Input& i, float deg) { i.sx = std::sin(deg * (float)M_PI / 180); i.sz = std::cos(deg * (float)M_PI / 180); }
int main(int c, char** a) {
    Mesh m; if (c < 5 || !m.load(a[1])) return 1; char l[256]; FILE* f = fopen(a[2], "r"); if (!f || !fgets(l, 256, f)) return 1;
    while (fgets(l, 256, f)) { int k; Rec r; if (sscanf(l, "%d,%f,%f,%f,%f,%f", &k, &r.p.x, &r.p.y, &r.p.z, &r.vy, &r.yaw) == 6) R[k] = r; }
    f = fopen(a[3], "r"); if (!f || !fgets(l, 256, f)) return 1;
    while (fgets(l, 256, f)) { int k; Input i; if (sscanf(l, "%d,%f,%f", &k, &i.sx, &i.sz) == 3) I[k] = i; }
    auto t0 = std::chrono::steady_clock::now(); long n = 0;
    if (!strcmp(a[4], "tas")) for (int z = 74; z <= 95; z++) for (int ne = 0; ne < 2; ne++) {
        Out o = run(m, {}, [&](int t, Input& i) { if (t < z) i = I[std::min(t, 80) + T0]; else dir(i, 352); i.press = i.attack = false; }, ne); n++;
        printf("奥%d %s 着地%d (%.0f %.0f %.0f) 押せるF FJ%d TJ%d (%d〜%d) 最高%.0f\n", z, ne ? "着地後は離す" : "倒したまま", o.land, o.at.x, o.at.y, o.at.z, o.fj, o.tj, o.first, o.last, o.top);
    } else {
        int part = c > 5 ? atoi(a[5]) : 0, of = c > 6 ? atoi(a[6]) : 1, job = 0;   // 分担: 何番目/全部でいくつ
        for (int dz = -40; dz <= 40; dz += 10) for (float h = 276; h <= 316; h += .5f) if (job++ % of == part) for (int z = 74; z <= 100; z++) {
            auto s = [&](int t, Input& i) { dir(i, t < z ? h : 360); };
            Out o = run(m, {0, 0, (float)dz}, s, false); n++;
            if (o.land) { Out q = run(m, {0, 0, (float)dz}, s, true); printf("%d,%.1f,%d,%d,%.1f,%.1f,%.1f,%d,%d,%d,%d,%d,%d\n", dz, h, z, o.land, o.at.x, o.at.y, o.at.z, o.fj, o.tj, o.first, o.last, q.fj, q.tj); }
        }
    }
    fprintf(stderr, "%ld 条件 %.2f 秒\n", n, std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
}
