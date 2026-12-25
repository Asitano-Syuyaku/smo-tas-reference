// 2DSS のモデル: キャプチャしたクッパの動きと、al::Collider の球の当たり判定(SMO 1.0.0 のコードどおり、float で計算)。
// 当たり判定のデータは export_mesh.py が romfs から作る。
#pragma once
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>

struct V3 {
    float x = 0, y = 0, z = 0;
    V3 operator+(V3 o) const { return {x + o.x, y + o.y, z + o.z}; }
    V3 operator-(V3 o) const { return {x - o.x, y - o.y, z - o.z}; }
    V3 operator*(float s) const { return {x * s, y * s, z * s}; }
    float dot(V3 o) const { return x * o.x + y * o.y + z * o.z; }
    float len() const { return std::sqrt(dot(*this)); }
    float& at(int i) { return i == 0 ? x : i == 1 ? y : z; }
};
inline bool nearZero(V3 v, float e = .001f) { return std::fabs(v.x) < e && std::fabs(v.y) < e && std::fabs(v.z) < e; }
inline V3 unit(V3 v) { float n = v.len(); return n > 0 ? v * (1 / n) : V3{}; }

struct Part {
    std::string name;
    V3 pos;
    float rot[9];                    // 行: 世界の x,y,z
    std::vector<uint8_t> kcl;
    V3 center; float radius;
    int leaf = 0;                    // 八分木のいちばん小さいマスの大きさ(2の何乗か)
    V3 toLocal(V3 w) const { V3 d = w - pos; return {rot[0]*d.x+rot[3]*d.y+rot[6]*d.z, rot[1]*d.x+rot[4]*d.y+rot[7]*d.z, rot[2]*d.x+rot[5]*d.y+rot[8]*d.z}; }
    V3 dirWorld(V3 l) const { return {rot[0]*l.x+rot[1]*l.y+rot[2]*l.z, rot[3]*l.x+rot[4]*l.y+rot[5]*l.z, rot[6]*l.x+rot[7]*l.y+rot[8]*l.z}; }
};
struct Part; int minLeaf(const Part& p);
struct Mesh {
    std::vector<Part> parts;
    bool load(const char* path) {
        FILE* f = fopen(path, "rb"); if (!f) return false;
        uint32_t n; bool ok = fread(&n, 4, 1, f) == 1;
        for (uint32_t i = 0; ok && i < n; i++) {
            Part p; char nm[64]; uint32_t sz;
            ok = fread(nm, 64, 1, f) && fread(&p.pos, 12, 1, f) && fread(p.rot, 36, 1, f) && fread(&p.center, 12, 1, f) && fread(&p.radius, 4, 1, f) && fread(&sz, 4, 1, f);
            if (!ok) break;
            p.name = nm; p.kcl.resize(sz + 8); ok = fread(p.kcl.data(), 1, sz, f) == sz; if (ok) p.leaf = minLeaf(p); parts.push_back(std::move(p));
        }
        fclose(f); return ok;
    }
};

struct Hit { V3 n, center, at; float pen; bool face; int part, prism; };   // loc 1 = 面の内側

inline float gEps = .001f;   // 三角形の辺・角に触れたとみなす最小の深さ。面は 0 でも触れる。ゲームとは float の丸めが少し違うので、0 でも流して結果が変わらないかを見る
struct Prism { float len; uint16_t pos, face, e1, e2, e3, attr; uint32_t id; };

// KCHitSphere。loc: 0 なし、1 面、2-4 辺、5-7 角
inline int hitPrism(const uint8_t* m, const Prism& t, V3 c, float r, float& pen, V3& at) {
    uint32_t h[4]; memcpy(h, m, 16); float thick; memcpy(&thick, m + 16, 4);
    auto vec = [&](uint32_t o, uint16_t i) { V3 v; memcpy(&v, m + o + 12u * i, 12); return v; };
    V3 q = vec(h[0], t.pos), v = c - q, a = vec(h[1], t.e1); float d1 = v.dot(a); if (r <= d1) return 0;
    V3 b = vec(h[1], t.e2); float d2 = v.dot(b); if (r <= d2) return 0;
    V3 e = vec(h[1], t.e3); float d3 = v.dot(e) - t.len; if (r <= d3) return 0;
    V3 n = vec(h[1], t.face); float hh = v.dot(n); pen = r - hh; if (pen < 0) return 0;
    float D[3] = {d1, d2, d3}; V3 N[3] = {a, b, e};
    int i = d2 < d1 ? (d1 <= d3 ? 2 : 0) : (d3 < d2 ? 1 : 2);
    if (D[i] <= 0) { if (thick < pen) return 0; at = c - n * hh; return 1; }
    int j = (i + 1) % 3, k = (i + 2) % 3; if (D[k] > D[j]) j = k;     // 2番目に遠い辺
    float cs = N[i].dot(N[j]);
    if (D[i] * cs <= D[j]) {                                          // 角
        float s = (D[i] * cs - D[j]) / (cs * cs - 1), u = D[i] - cs * s;
        V3 w = N[j] * s + N[i] * u; float d = w.len();
        if (!(d < r) || !(d * .707106f < hh)) return 0;
        pen = std::sqrt(r * r - w.dot(w)) - hh; at = c - n * hh - w;
        return pen >= 0 ? 5 : 0;
    }
    if (hh < D[i]) return 0;
    pen = std::sqrt(r * r - D[i] * D[i]) - hh; at = c - n * hh - N[i] * D[i];
    return pen >= 0 ? 2 : 0;
}

// KCollisionServer::checkSphere: 八分木の、球の箱に重なるマスに載っている三角形だけを調べる
template <class F> inline void eachPrism(const Part& p, V3 c, float r, F&& fn) {
    const uint8_t* d = p.kcl.data(); uint32_t tab, cnt; memcpy(&tab, d + 8, 4); memcpy(&cnt, d + 12, 4);
    uint16_t seen[512];
    for (uint32_t mi = 0; mi < cnt; mi++) {
        uint32_t off; memcpy(&off, d + tab + 4 * mi, 4); const uint8_t* m = d + off;
        uint32_t h[4]; memcpy(h, m, 16); V3 mn; memcpy(&mn, m + 0x14, 12);
        uint32_t mask[3], sh, ys, zs; memcpy(mask, m + 0x20, 12); memcpy(&sh, m + 0x2c, 4); memcpy(&ys, m + 0x30, 4); memcpy(&zs, m + 0x34, 4);
        int lo[3], hi[3]; V3 cc = c;
        bool empty = false;
        for (int k = 0; k < 3; k++) {
            lo[k] = std::max(0, (int)(cc.at(k) - r - mn.at(k))); hi[k] = std::min((int)~mask[k], (int)(cc.at(k) + r - mn.at(k))); empty |= lo[k] > hi[k];
        }
        if (empty) continue;
        int ns = 0;
        for (uint32_t z = lo[2]; (int)z <= hi[2];) { uint32_t sz = 1000000;
            for (uint32_t y = lo[1]; (int)y <= hi[1];) { uint32_t sy = 1000000;
                for (uint32_t x = lo[0]; (int)x <= hi[0];) {
                    uint32_t s = sh, i = 0;
                    if ((ys & zs) != 0xffffffffu) i = ((z >> s) << zs | (y >> s) << ys | x >> s) * 4;
                    const uint8_t* q = m + h[3]; uint32_t v; memcpy(&v, q + i, 4);
                    while (!(v >> 31)) { s--; q += v; memcpy(&v, q + 4 * ((z >> s & 1) << 2 | (y >> s & 1) << 1 | (x >> s & 1)), 4); }
                    uint32_t w = 1u << s;
                    for (const uint8_t* l = q + (v & 0x7fffffff) + 2;; l += 2) {
                        uint16_t id; memcpy(&id, l, 2); if (id == 0xffff) break;
                        bool dup = false; for (int k = 0; k < ns; k++) dup |= seen[k] == id;
                        if (dup || ns == 512) continue;
                        seen[ns++] = id; Prism t; memcpy(&t, m + h[2] + 20u * id, 20); if (t.len > 0) fn(m, t, id);
                    }
                    sz = std::min(sz, w - (z & (w - 1))); sy = std::min(sy, w - (y & (w - 1))); x += w - (x & (w - 1));
                }
                y += sy;
            }
            z += sz;
        }
    }
}

// 同じ範囲のマスは同じ一覧になるので、覚えておく(スレッドごと)。戻り値は三角形の番号
inline int minLeaf(const Part& p) {
    const uint8_t* d = p.kcl.data(); uint32_t tab, off; memcpy(&tab, d + 8, 4); memcpy(&off, d + tab, 4); const uint8_t* m = d + off;
    uint32_t oc, mask[3], sh; memcpy(&oc, m + 12, 4); memcpy(mask, m + 0x20, 12); memcpy(&sh, m + 0x2c, 4); int best = (int)sh;
    struct R { static void go(const uint8_t* q, uint32_t s, int& b) { b = std::min(b, (int)s); for (int i = 0; i < 8; i++) { uint32_t v; memcpy(&v, q + 4 * i, 4); if (!(v >> 31)) go(q + v, s - 1, b); } } };
    uint32_t n = ((~mask[0] >> sh) + 1) * ((~mask[1] >> sh) + 1) * ((~mask[2] >> sh) + 1);
    for (uint32_t i = 0; i < n; i++) { uint32_t v; memcpy(&v, m + oc + 4 * i, 4); if (!(v >> 31)) R::go(m + oc + v, sh - 1, best); }
    return best;
}
struct Cell { const uint8_t* model; std::vector<Prism> t; std::vector<int> id; };
inline const Cell& cells(const Part& p, int pi, V3 c, float r) {
    thread_local std::unordered_map<uint64_t, Cell> memo;
    const uint8_t* d = p.kcl.data(); uint32_t tab, off; memcpy(&tab, d + 8, 4); memcpy(&off, d + tab, 4); const uint8_t* m = d + off;
    V3 mn; memcpy(&mn, m + 0x14, 12); uint32_t mask[3]; memcpy(mask, m + 0x20, 12); uint64_t key = pi;
    for (int k = 0; k < 3; k++) { int lo = std::max(0, (int)(c.at(k) - r - mn.at(k))), hi = std::min((int)~mask[k], (int)(c.at(k) + r - mn.at(k))); if (lo > hi) { lo = hi = -1; } key = key << 10 | (uint64_t)((lo >> p.leaf) & 1023); key = key << 10 | (uint64_t)((hi >> p.leaf) & 1023); }
    auto it = memo.find(key); if (it != memo.end()) return it->second;
    Cell x; x.model = m; eachPrism(p, c, r, [&](const uint8_t*, const Prism& t, int id) { x.t.push_back(t); x.id.push_back(id); });
    return memo.emplace(key, std::move(x)).first->second;
}

struct Interp {   // al::SphereInterpolator(半径は一定)
    V3 a, m; float step, t, prev;
    void start(V3 s, V3 e, float l) { a = s; m = e - s; float d = m.len(); step = d > 0 ? l / d : 1; t = prev = 0; }
    void next() { prev = t; t = std::min(t + step, 1.f); }
    V3 pos() const { return a + m * t; }
    bool end() const { return prev == 1 && t == 1; }
};

struct Collider {
    const Mesh* mesh; float r = 225, offY = 225, eps = gEps;
    bool ground = false, wall = false, wallFace = false, ceil = false; int since = -1; float gp, wp, cp; V3 gn, wn;
    std::vector<Hit> hits;
    std::vector<int> near;                    // 近くの部品(gather で更新)
    void gather(V3 c, float range) { near.clear(); for (size_t i = 0; i < mesh->parts.size(); i++) if ((mesh->parts[i].center - c).len() < mesh->parts[i].radius + range) near.push_back((int)i); }

    int strike(V3 c) {                        // 止まっている部品だけを扱う(動いた直後の部品は、離れる向きの面を除く別の処理になる)
        int got = 0;
        for (int pi : near) {
            const Part& p = mesh->parts[pi]; if ((p.center - c).len() > p.radius + r) continue;
            V3 l = p.toLocal(c);
            const Cell& x = cells(p, pi, l, r); const uint8_t* m = x.model;
            for (size_t j = 0; j < x.t.size(); j++) {
                const Prism& t = x.t[j]; int id = x.id[j]; float pen; V3 at; int k = hitPrism(m, t, l, r, pen, at); if (!k || (k != 1 && pen < eps)) continue;
                uint32_t no; memcpy(&no, m + 4, 4); V3 n; memcpy(&n, m + no + 12u * t.face, 12);
                hits.push_back({p.dirWorld(n), c, p.dirWorld(at) + p.pos, pen, k == 1, pi, id}); got++;
            }
        }
        return got;
    }
    static int kind(V3 n) { return n.y >= .34202015f ? 0 : std::fabs(n.y) < .34202015f ? 1 : 2; }   // 床・壁・天井
    void fix(size_t from, V3& f, V3& dir) {   // obtainMomentFixReaction: 軸ごとに最大と最小を足す
        bool face[3] = {}; for (size_t i = from; i < hits.size(); i++) if (hits[i].face) face[kind(hits[i].n)] = true;
        V3 hi{-1e9f, -1e9f, -1e9f}, lo{1e9f, 1e9f, 1e9f}, dh = hi, dl = lo;
        hi = lo = dh = dl = V3{};             // 0 から始まる
        for (size_t i = from; i < hits.size(); i++) {
            Hit& h = hits[i]; V3 a = h.n * h.pen, b = h.n; int k = kind(h.n);
            if (k != 0 && !face[k]) { V3 u = unit(h.center - h.at); if (!h.face) { a = u * (u.dot(h.n) * h.pen); b = u * u.dot(h.n); } }
            for (int j = 0; j < 3; j++) { hi.at(j) = std::max(hi.at(j), a.at(j)); lo.at(j) = std::min(lo.at(j), a.at(j)); dh.at(j) = std::max(dh.at(j), b.at(j)); dl.at(j) = std::min(dl.at(j), b.at(j)); }
        }
        f = hi + lo; dir = dh + dl;
    }
    bool find(Interp& s) { while (!s.end()) { if (strike(s.pos())) return true; s.next(); } return false; }
    V3 collide(V3 foot, V3 v) {               // 移動して、足の位置を返す
        V3 off{0, offY, 0}, c = foot + off; hits.clear(); gather(c, r + v.len() + 300); gp = wp = cp = -1;
        Interp s; s.start(c, c + v, std::min(35.f, r * .9f));
        if (!find(s)) c = c + v;
        else {
            size_t from = 0;
            for (int guard = 0; guard < 64; guard++) {
                V3 f, d; fix(from, f, d); V3 rem = s.m * (1 - s.t); c = s.pos() + f; from = hits.size();
                V3 u = unit(nearZero(f) ? d : f); float x = rem.dot(u); if (x < 0) rem = rem - u * x;
                if (v.dot(rem) < 0) break;
                s.start(c, c + rem, std::min(35.f, r * .9f)); s.next();
                bool got = find(s);
                if (got && s.t < 1) continue;
                c = s.pos(); if (got) { fix(from, f, d); c = c + f; }
                break;
            }
            for (Hit& h : hits) { int k = kind(h.n); float& p = k == 0 ? gp : k == 1 ? wp : cp; if (h.pen > p) { p = h.pen; if (k == 0) gn = h.n; if (k == 1) { wn = h.n; wallFace = h.face; } } }
        }
        ground = gp >= 0; wall = wp >= 0; ceil = cp >= 0;
        if (ground) since = 0; else if (since != -1) since++;
        return c - off;
    }
};

// sx,sz はカメラの向きだけを直した、補正前のスティック
struct Input { float sx = 0, sz = 0; bool hold = false, press = false, attack = false; };   // 世界の向き(長さ1まで)
enum Nerve { MOVE, JUMP_START, JUMP, FALL, JUMP_END };

// PlayerInput::updateWallAlong / snapWallAlongInput: 壁に触れていると、入力を壁沿いに寄せる
struct WallAlong {
    float w = 0; int timer = 0; V3 n; float px = 0, pz = 0;
    void update(bool face, V3 wn, float sx, float sz) {
        if (timer > 0) timer--;
        if (!face) { if (timer < 1) { w += (0 - w) * .05f; if (w < .005f) w = 0; return; } }
        else { if (timer == 0 || wn.dot(n) > .087155744f || sx * px + sz * pz < .9848077f) { n = wn; px = sx; pz = sz; } timer = 5; }
        w += (1 - w) * .1f;
    }
    void apply(float& sx, float& sz) const {
        float l = std::hypot(sx, sz); if (w <= 0 || l < .001f) return;
        V3 a = unit({n.x, 0, n.z}), t{-a.z, 0, a.x}; float pi = (float)M_PI, c = std::max(-1.f, std::min(1.f, sx * t.x + sz * t.z)), g = std::acos(c), o = sx * a.x + sz * a.z;
        float d = (o <= 0 ? 50.f : 25.f), lo = d * pi / 180, hi = (180 - d) * pi / 180, r = 0;
        if (g > lo) r = g < 1.3962635f ? std::min(pi / 2, (g - lo) * pi * .5f / (1.3962635f - lo)) : g <= 1.7453293f ? pi / 2 : g < hi ? pi / 2 + (g - 1.7453293f) * pi * .5f / (hi - 1.7453293f) : pi;
        float q = l * std::sin(r) * (o >= 0 ? 1 : -1), x = l * std::cos(r) * t.x + q * a.x, z = l * std::cos(r) * t.z + q * a.z;
        sx = x * w + sx * (1 - w); sz = z * w + sz * (1 - w);
    }
};

struct Koopa {
    WallAlong snap;
    Collider col; V3 p, v, front{-1, 0, 0}; Nerve nrv = MOVE; int step = 0;
    int stage = 0, gndF = 0, buf = -1; bool rise = false; int count = 0, g = 0;   // 段数・着地からのF・先行入力・溜め
    int jumpEndLen = 30;                      // 倒していない時の JumpEnd の長さ(アニメの長さ。未確認の仮の値)
    int jumpStartLen = 20;                    // JumpStart の長さ。この間は床に触れても着地にならない(ゲームで、離陸の19F後は着地せず、20F後は着地した)
    static constexpr float V0[4] = {0, 60, 67.5f, 75};
    void set(Nerve n) { nrv = n; step = -1; }
    void turn(float dx, float dz, float rate, float maxDeg) {
        float a = std::atan2(front.x, front.z), d = std::atan2(dx, dz) - a; while (d > M_PI) d -= 2 * (float)M_PI; while (d < -M_PI) d += 2 * (float)M_PI;
        float q = d * rate, lim = maxDeg * (float)M_PI / 180; q = std::max(-lim, std::min(lim, q)); front = {std::sin(a + q), 0, std::cos(a + q)};
    }
    void scale() { v.x *= .9f; v.z *= .9f; v.y *= .975f; }
    void air(const Input& in) {
        bool grav = true;
        if (rise) { int n = count++; if (n > 5 || !in.hold) rise = false; else { g = 0; grav = false; } }
        if (grav) { float d = (float)(count * 10), t = d > 0 ? std::min(1.f, g / d) : 1.f; v.y -= 1 + 3 * ((-.5f * t * t + 1.5f) * t); }
        float m = std::hypot(in.sx, in.sz);
        if (m > .001f) { float dt = (front.x * in.sx + front.z * in.sz) / m; turn(in.sx, in.sz, .11f, 180); if (dt >= 0) { v.x += in.sx * 3.5f; v.z += in.sz * 3.5f; } }
        if (in.attack && v.y < 10) { v.y = 10; rise = false; stage = 0; count = 6; g = 0; }
        if (col.ceil && v.y > 0) v.y = 0;
        scale();
    }
    void ground(const Input& in) {
        float m = std::hypot(in.sx, in.sz);
        if (m > .001f) {
            float dt = (front.x * in.sx + front.z * in.sz) / m, a = std::acos(std::max(-1.f, std::min(1.f, dt))) * 180 / (float)M_PI; a = std::min(1.f, a / 105);
            turn(in.sx, in.sz, 1, 2 + 14 * a * a); v.x += in.sx * 3.5f; v.z += in.sz * 3.5f;
            if (col.wall && v.dot(col.wn) < 0) { float into = -v.dot(col.wn); if (into > 3) v = v + col.wn * (into - 3); }
        }
        V3 d = col.ground ? col.gn * -1 : V3{0, -1, 0}; v = v + d; scale(); if (col.ground && v.y < -8) v.y = -8;
    }
    bool onGround(int n) const { return (col.ground || (col.since != -1 && col.since <= n)) && v.dot(col.since >= 0 ? col.gn : V3{0, 1, 0}) <= 0; }
    void update(const Input& raw) {
        Input in = raw; snap.update(col.wallFace && col.wall, col.wn, raw.sx, raw.sz); snap.apply(in.sx, in.sz);
        buf = in.press ? 0 : buf < 0 ? -1 : buf + 1; if (buf > 9) buf = -1;
        step++;
        if (nrv == JUMP_START || nrv == JUMP || nrv == FALL) {
            if (nrv == JUMP_START && step == 0) {
                int n = std::hypot(v.x, v.z) > 31.5f * .8f ? 3 : 2; stage = stage % n + 1; rise = true; count = 0; v.y = V0[stage]; buf = -1;
            }
            if (nrv == FALL && step == 0) stage = 0;
            air(in);
            if (nrv == JUMP_START && step >= jumpStartLen) set(JUMP);
        } else if (nrv == JUMP_END) {
            ground(in);
            if (step >= 3 && buf >= 0) set(JUMP_START);
            else if ((step >= 3 && std::hypot(in.sx, in.sz) > .001f) || step >= jumpEndLen) set(MOVE);   // スティックを倒していると3stepで終わる
        } else {
            if (buf >= 0) set(JUMP_START); else if (!onGround(4)) set(FALL);
            else ground(in);
        }
        if (onGround(4)) { g = 0; if (++gndF > 14) stage = 0; } else { g++; gndF = 0; }
        p = col.collide(p, v);
        if ((nrv == JUMP || nrv == FALL) && onGround(0)) set(JUMP_END);
    }
};
