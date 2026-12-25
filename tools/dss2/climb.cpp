// 1段目から最上段までの探索。段ごとに「人がやる形の操作」を総当たり+改良し、ばらつきを入れた成功率が高いものを残す(ビームサーチ)
// 使い方: climb wall.mesh 記録.csv 秒/段 残す数 スレッド数 [種]
#include "koopa_sim.hpp"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <random>
#include <thread>
using Rng = std::mt19937;
constexpr int NP = 64;                 // 1つの候補を確かめる粒の数(ばらつき違い。半分ずつ許容値 0 と 0.001)
static float SIG_T = 1.2f, SIG_A = 4, SIG_Z = 15, SIG_V = .6f;   // ばらつき: ボタン・スティックの時刻(F)、角度(度)、岩を離れるZ
// 1回の跳び方。press: 着地から押すまでのF(負なら先行入力) hold: 押すF数 h0: 着地〜離陸 h1→h2: 離陸から t1 F で切り替え atk: パンチが効くF(離陸から、0=なし)
struct Act { int press = 0, hold = 10, t1 = 20, atk = 0; float h0 = 0, h1 = 0, h2 = 0; };
static std::vector<Act> gWarm[9];     // 種にする操作(段ごと)。環境変数 WARM のファイル: 段 press hold h0 h1 t1 h2 atk
struct Node { Act a[10]; int n = 0; std::vector<Koopa> s; float score = 1, time = 0, step[10] = {}, at[10][3] = {}; int level = 0; };
static float deg(float a) { return a * (float)M_PI / 180; }
static void stick(Input& i, float a) { i.sx = std::sin(deg(a)); i.sz = std::cos(deg(a)); }
// 着地した場所の段。1段目=1 … 7段目=7、最上段=8。関係ない床は 0。2段目からは左側(Z 59500 より奥)だけ
static int gSide = 0;                  // 4・6段目の壁。0: どちらでも、1: 正面だけ(人間のルート)、2: 横だけ
static bool gNoSkip = false;           // 段を飛ばさない
static float gFast = 0;                // 0 より大きいと、早く着くほど優先する(1Fあたりの重み)
thread_local int tFrames;              // 直前の hop にかかったF
static int level(const Koopa& k) {
    float y = k.p.y, z = k.p.z; if (gSide && ((y > 9850 && y < 10090) || (y > 8650 && y < 8890)) && (z > 60400) != (gSide == 2)) return 0;
    if (y > 11200) return 8;
    if (z < 59500) return y > 7450 && y < 7690 ? 1 : 0;             // 右の角の高さ8050(Z 57800付近)にも乗れるが、先へ続く道は見つかっていない
    if (y > 10700 && y < 10990) return 7; if (y > 9850 && y < 10090) return 6; if (y > 9250 && y < 9490) return 5;
    if (y > 8650 && y < 8890) return 4; if (y > 7850 && y < 8090) return 3; if (y > 7450 && y < 7690) return 2; return 0;
}
// 着地している k から1回跳ぶ。次の段に着いたら段の番号、だめなら 0
static int hop(Koopa& k, const Act& a, int from, float dt, float dt1, float dta, float dh) {
    int pr = std::max(-9, (int)std::lround(a.press + dt)), t1 = (int)std::lround(a.t1 + dt1), at = a.atk ? (int)std::lround(a.atk + dta) : -1, air = -1; const float y0 = k.p.y;
    if (pr <= 0) k.buf = std::max(0, -pr);                         // 着地の前に押した分は先行入力として残っている
    for (int f = 1; f < 130; f++) {
        Input i; int t = f - pr; i.press = pr > 0 && f == pr; i.hold = t >= 0 && t < a.hold;
        stick(i, (air < 0 ? a.h0 : air < t1 ? a.h1 : a.h2) + dh); if (air >= 0 && air == at) i.attack = true;
        k.update(i);
        if (k.nrv == JUMP_START && k.step == 0) air = 0; else if (air >= 0) air++;
        if (air < 0 && k.nrv == FALL) return 0;
        if (k.nrv == JUMP_END && k.step == -1 && air >= 0) { tFrames = f; int l = level(k); return (gNoSkip ? l == from + 1 : l > from || l == 8) ? l : 0; }
        if (air >= 0 && (k.p.y < 7000 || (k.v.y < -12 && k.p.y < y0 - 250 && !(a.atk && air < at)))) return 0;   // もう次の段より下
    }
    return 0;
}
static Act rnd(Rng& g, int from) {
    auto u = [&](int a, int b) { return std::uniform_int_distribution<int>(a, b)(g); };
    Act a; a.press = u(-6, 5); a.hold = u(2, 20); a.t1 = u(5, 70); a.atk = 0; a.h0 = 5.f * u(0, 71); a.h1 = 5.f * u(0, 71); a.h2 = 5.f * u(0, 71);
    if (from == 1) { a.press = u(-6, 5); a.hold = u(6, 20); a.h0 = 5.f * u(-7, 6); a.h1 = 5.f * u(-6, 4); a.t1 = u(45, 95); a.h2 = 5.f * u(44, 76); a.atk = u(32, 62); }   // 2100 以上飛ぶので、奥へ全力+途中のパンチに絞る
    return a;
}
static Act mut(Act a, Rng& g, int from) {
    auto u = [&](int x, int y) { return std::uniform_int_distribution<int>(x, y)(g); };
    for (int n = u(1, 3); n--;) switch (u(0, 6)) {
        case 0: a.press = std::clamp(a.press + u(-2, 2), -8, 6); break; case 1: a.hold = std::clamp(a.hold + u(-3, 3), 1, 20); break;
        case 2: a.t1 = std::clamp(a.t1 + u(-6, 6), 1, 90); break; case 3: if (from == 1) a.atk = std::clamp(a.atk + u(-5, 5), 14, 90); break;   // パンチは1段目からの跳びだけ
        case 4: a.h0 += 5.f * u(-3, 3); break; case 5: a.h1 += 5.f * u(-3, 3); break; default: a.h2 += 5.f * u(-3, 3); }
    return a;
}
struct Eval { float ok = 0, time = 0; int lv = 0; float at[3] = {}; std::vector<Koopa> s; };
static Eval eval(const Node& nd, const Act& a, int np, Rng& g, bool keep) {
    Eval e; int cnt[9] = {}; std::normal_distribution<float> N; std::vector<std::pair<int, Koopa>> r; std::vector<int> fr;
    for (int i = 0; i < np; i++) {
        Koopa k = nd.s[np < NP ? (i * 7) % nd.s.size() : i % nd.s.size()]; k.col.eps = i & 1 ? .001f : 0;
        bool noisy = np == NP || i >= 2; float q = noisy ? 1.f : 0.f; k.v.x += q * SIG_V * N(g); k.v.z += q * SIG_V * N(g);
        int l = hop(k, a, nd.level, q * SIG_T * N(g), q * SIG_T * N(g), q * SIG_T * N(g), q * SIG_A * N(g)); cnt[l]++; if (l) { r.push_back({l, k}); fr.push_back(tFrames); }
    }
    for (int l = 1; l < 9; l++) if (cnt[l] > cnt[e.lv] || !e.lv) e.lv = l;
    e.ok = (float)cnt[e.lv] / np; int n = 0;
    for (size_t i = 0; i < r.size(); i++) if (r[i].first == e.lv) e.time += fr[i];
    for (auto& [l, k] : r) if (l == e.lv) { e.at[0] += k.p.x; e.at[1] += k.p.y; e.at[2] += k.p.z; n++; if (keep) e.s.push_back(k); }
    if (n) { for (float& v : e.at) v /= n; e.time /= n; }
    return e;
}
int main(int c, char** v) {
    Mesh m; if (c < 6 || !m.load(v[1])) return 1; float sec = atof(v[3]); int beam = atoi(v[4]), nt = atoi(v[5]), seed = c > 6 ? atoi(v[6]) : 1;
    float q[2][6]; char l[256]; FILE* f = fopen(v[2], "r"); if (!f) return 1;
    while (fgets(l, 256, f)) { int k; float x[5]; if (sscanf(l, "%d,%f,%f,%f,%f,%f", &k, x, x + 1, x + 2, x + 3, x + 4) == 6 && (k == 7313 || k == 7314)) memcpy(q[k - 7313], x, 20); }
    if (const char* e = getenv("SIDE")) gSide = atoi(e);
    gNoSkip = getenv("NOSKIP");
    if (const char* e = getenv("FAST")) gFast = (float)atof(e);
    if (const char* e = getenv("NOISE")) { float z = (float)atof(e); SIG_T *= z; SIG_A *= z; SIG_Z *= z; }
    if (const char* e = getenv("WARM")) { FILE* w = fopen(e, "r"); int lv; Act a; while (w && fscanf(w, "%d %d %d %f %f %d %f %d", &lv, &a.press, &a.hold, &a.h0, &a.h1, &a.t1, &a.h2, &a.atk) == 8) { if (lv != 1) a.atk = 0; gWarm[lv].push_back(a); } if (w) fclose(w); }
    float vx = q[1][0] - q[0][0], vz = q[1][2] - q[0][2]; if (const char* e = getenv("START")) sscanf(e, "%f %f %f %f %f %f %f", q[1], q[1] + 1, q[1] + 2, &vx, q[1] + 3, &vz, q[1] + 4);   // 離れる直前の状態を変える
    // 0段目: 岩から離れる瞬間(TASの記録)。Zをばらつかせる。SJ は押しっぱなし
    Node root; Rng g0(seed); std::normal_distribution<float> N;
    std::vector<Koopa> start;
    for (int i = 0; i < NP; i++) {
        Koopa k; k.col.mesh = &m; k.p = {q[1][0], q[1][1], q[1][2] + SIG_Z * N(g0)}; k.v = {vx, q[1][3], vz};
        k.front = {std::sin(deg(q[1][4])), 0, std::cos(deg(q[1][4]))}; k.stage = 1; k.set(JUMP_START); start.push_back(k);
    }
    std::vector<Node> B; auto now = [] { return std::chrono::steady_clock::now(); };
    auto par = [&](auto fn) { std::vector<std::thread> T; for (int i = 0; i < nt; i++) T.emplace_back(fn, i); for (auto& t : T) t.join(); };
    {   // 最初の1段: 向き h1→h2、切り替え t1
        std::vector<std::vector<Node>> out(nt);
        par([&](int id) { Rng g(seed * 1000 + id); std::normal_distribution<float> M;
            for (int j = id; j < 17 * 25 * 5; j += nt) {
                Act a; a.h1 = 260 + 2.5f * (j % 17); a.t1 = 22 + 2 * (j / 17 % 25); a.h2 = 320 + 10 * (j / 425); a.hold = 20; Node n; n.a[0] = a; n.n = 1; int ok = 0;
                for (int i = 0; i < NP; i++) { Koopa k = start[i]; k.col.eps = i & 1 ? .001f : 0; int t1 = (int)std::lround(a.t1 + SIG_T * M(g)); float dh = SIG_A * M(g);
                    for (int t = 0; t < 70; t++) { Input in; stick(in, (t < t1 ? a.h1 : a.h2) + dh); in.hold = t < 20; k.update(in); if (k.nrv == JUMP_END) { if (level(k) == 1) { ok++; n.s.push_back(k); for (int d = 0; d < 3; d++) n.at[0][d] += (&k.p.x)[d]; } break; } if (k.p.y < 7000 && t > 20) break; } }
                if (ok < NP / 5) continue; for (float& x : n.at[0]) x /= ok; n.score = n.step[0] = (float)ok / NP; n.level = 1; out[id].push_back(std::move(n));
            } });
        for (auto& o : out) for (auto& n : o) B.push_back(std::move(n));
    }
    auto cut = [&](std::vector<Node>& A) {   // 着地する場所が似たものは減らして残す
        std::sort(A.begin(), A.end(), [](const Node& a, const Node& b) { return a.score * std::exp(-gFast * a.time) > b.score * std::exp(-gFast * b.time); }); std::vector<Node> K;
        for (auto& n : A) { int same = 0; for (auto& k : K) { float d = 0; for (int i = 0; i < 3; i++) d += std::fabs(k.at[k.n - 1][i] - n.at[n.n - 1][i]); same += k.level == n.level && d < 12 && std::fabs(k.s[0].v.z - n.s[0].v.z) < 3; } if (same < 2) K.push_back(std::move(n)); if ((int)K.size() >= beam) break; }
        A = std::move(K); };
    cut(B); fprintf(stderr, "1段目: %zu 通り 最高 %.2f\n", B.size(), B.empty() ? 0 : B[0].score);
    std::vector<Node> best; std::atomic<long> total{0}; int first = 2;
    if (const char* e = getenv("PREFIX")) {      // 途中までの操作を決めて、その先だけを探す。1行目は1段目へのSJ。粒は小さいばらつきで流す
        FILE* w = fopen(e, "r"); Act a; std::vector<Act> A; while (w && fscanf(w, "%d %d %f %f %d %f %d", &a.press, &a.hold, &a.h0, &a.h1, &a.t1, &a.h2, &a.atk) == 7) A.push_back(a); if (w) fclose(w);
        Node n; n.n = (int)A.size(); std::copy(A.begin(), A.end(), n.a); for (auto& x : n.step) x = 1; Rng g(seed + 5);
        for (int t = 0; t < 4000 && (int)n.s.size() < NP; t++) {
            Koopa k = start[0]; k.p.z = q[1][2]; k.col.eps = t & 1 ? .001f : 0; float z = .15f; bool ok = false;
            for (int u = 0; u < 70 && !ok; u++) { Input in; stick(in, u < A[0].t1 ? A[0].h1 : A[0].h2); in.hold = u < A[0].hold; k.update(in); ok = k.nrv == JUMP_END; }
            int lv = 1; for (size_t j = 1; ok && j < A.size(); j++) { lv = hop(k, A[j], lv, 0, 0, 0, z * SIG_A * N(g)); ok = lv > 0; }
            if (const char* e = getenv("FIX")) { int l; V3 f; if (sscanf(e, "%d %f %f %f", &l, &f.x, &f.y, &f.z) == 4 && l == lv) k.p = k.p + f; }
            if (ok && (!n.level || lv == n.level)) { n.level = lv; for (int d = 0; d < 3; d++) n.at[n.n - 1][d] = (&k.p.x)[d]; n.s.push_back(k); }
        }
        fprintf(stderr, "途中まで: %d段目 粒 %zu\n", n.level, n.s.size()); if (n.s.empty()) return 1; B.clear(); B.push_back(n); first = n.n + 1;
    }
    for (int stage = first; stage <= 9 && !B.empty(); stage++) {
        std::vector<std::vector<Node>> out(nt); std::atomic<int> next{0}; auto t0 = now();
        par([&](int id) { Rng g(seed * 7919 + stage * 131 + id); long cnt = 0;
            for (int j = id;; j += nt) {                             // 候補が少ない時は同じ候補を別の乱数で何度も調べる
                const Node& nd = B[j % B.size()]; float left = sec - std::chrono::duration<float>(now() - t0).count(); if (left <= 0) break;
                float budget = std::max(sec * nt / std::max<float>(nt, B.size()) * .95f, .5f); auto t1 = now(); std::vector<std::pair<float, Act>> top;
                auto add = [&](float s, const Act& a) { if (s <= 0) return; top.push_back({s, a}); if (top.size() > 60) { std::sort(top.begin(), top.end(), [](auto& x, auto& y) { return x.first > y.first; }); top.resize(24); } };
                for (float el = 0; el < std::min(budget, left); el = std::chrono::duration<float>(now() - t1).count()) for (int r = 0; r < 64; r++) {
                    bool explore = top.size() < 6 || el < budget * .4f; Act a = !gWarm[nd.level].empty() && (r & 1) ? mut(gWarm[nd.level][g() % gWarm[nd.level].size()], g, nd.level) : explore && (r & 3) ? rnd(g, nd.level) : top.empty() ? rnd(g, nd.level) : mut(top[g() % std::min<size_t>(top.size(), 24)].second, g, nd.level);
                    Koopa one = nd.s[g() % nd.s.size()]; one.col.eps = g() & 1 ? .001f : 0; cnt++; if (!hop(one, a, nd.level, 0, 0, 0, 0)) continue;   // まず1粒だけ
                    Eval e = eval(nd, a, 8, g, false); cnt += 8; if (e.ok < .25f) continue;
                    e = eval(nd, a, 32, g, false); cnt += 32; add(e.ok * std::exp(-gFast * e.time), a);
                }
                std::sort(top.begin(), top.end(), [](auto& x, auto& y) { return x.first > y.first; });
                for (size_t i = 0; i < top.size() && i < 12; i++) { Eval e = eval(nd, top[i].second, NP, g, true); Eval e2 = eval(nd, top[i].second, NP, g, false); cnt += 2 * NP; if (!e.lv || e.lv != e2.lv) continue;
                    Node n; for (int d = 0; d < nd.n; d++) { n.a[d] = nd.a[d]; n.step[d] = nd.step[d]; memcpy(n.at[d], nd.at[d], 12); }
                    n.a[nd.n] = top[i].second; n.n = nd.n + 1; n.step[nd.n] = (e.ok + e2.ok) / 2; memcpy(n.at[nd.n], e.at, 12); n.score = nd.score * n.step[nd.n]; n.time = nd.time + e.time; n.level = e.lv; n.s = std::move(e.s); if (n.s.size() > 3) out[id].push_back(std::move(n)); }
            } total += cnt; });
        std::vector<Node> A; for (auto& o : out) for (auto& n : o) (n.level == 8 ? best : A).push_back(std::move(n));
        int hist[9] = {}; for (auto& n : A) hist[n.level]++;
        // 段の違う候補が混ざるので、段ごとに枠を分けて残す
        std::vector<Node> K; for (int lv = 7; lv >= 1; lv--) { std::vector<Node> L; for (auto& n : A) if (n.level == lv) L.push_back(std::move(n)); if (L.empty()) continue; int keep = beam; std::swap(keep, beam); beam = std::max(8, keep / 2); cut(L); beam = keep; for (auto& n : L) K.push_back(std::move(n)); }
        for (size_t i = 0; i < K.size() && i < 4; i++) { Node& n = K[i]; const Act& a = n.a[n.n - 1]; const Koopa& k = n.s[0]; fprintf(stderr, "   段%d %.2f (%.2f) 着地(%.0f %.0f %.0f) 速さ(%.0f %.0f %.0f) press%d hold%d h0 %.0f h1 %.0f t1 %d h2 %.0f atk%d\n", n.level, n.score, n.step[n.n - 1], n.at[n.n - 1][0], n.at[n.n - 1][1], n.at[n.n - 1][2], k.v.x, k.v.y, k.v.z, a.press, a.hold, a.h0, a.h1, a.t1, a.h2, a.atk); }
        B = std::move(K); std::sort(best.begin(), best.end(), [](const Node& a, const Node& b) { return a.score * std::exp(-gFast * a.time) > b.score * std::exp(-gFast * b.time); }); if (best.size() > 400) best.resize(400);
        fprintf(stderr, "%d回目の跳び: 段ごとの候補", stage); for (int i = 1; i < 8; i++) fprintf(stderr, " %d段:%d", i, hist[i]); float bs = 0; for (auto& n : B) bs = std::max(bs, n.score);
        fprintf(stderr, " | 途中の最高 %.3f | 登り切り %zu 最高 %.3f | 計 %.1f百万回\n", bs, best.size(), best.empty() ? 0 : best[0].score, total / 1e6);
    }
    if (best.empty()) for (auto& n : B) best.push_back(n);
    for (size_t i = 0; i < best.size() && i < 40; i++) { Node& n = best[i]; printf("{\"time\":%.1f,\"score\":%.4f,\"level\":%d,\"hops\":[", n.time, n.score, n.level);
        for (int d = 0; d < n.n; d++) { Act& a = n.a[d]; auto w = [](float x) { x = std::fmod(x + 720, 360.f); return x; }; printf("%s{\"p\":%.2f,\"press\":%d,\"hold\":%d,\"h0\":%.1f,\"h1\":%.1f,\"t1\":%d,\"h2\":%.1f,\"atk\":%d,\"at\":[%.0f,%.0f,%.0f]}", d ? "," : "", n.step[d], a.press, a.hold, w(a.h0), w(a.h1), a.t1, w(a.h2), a.atk, n.at[d][0], n.at[d][1], n.at[d][2]); }
        puts("]}"); }
}
