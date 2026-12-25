// climb の結果(跳びごとの操作)を、毎Fの入力に直す。ばらつきなしで1回流し、着地のFを決める
// 標準入力: 1行目 "x y z vx vy vz 向き"(岩を離れる直前のF)、以降 "press hold h0 h1 t1 h2 atk" を1段目へのSJから順に
// 出力: F スティックの向き 押しているか 攻撃が効くF x y z vy 段  (Fは離れるFを0とする)
#define main climb_main
#include "climb.cpp"
#undef main
int main(int c, char** v) {
    Mesh m; if (c < 2 || !m.load(v[1])) return 1; Koopa k; k.col.mesh = &m; float y; if (c > 2) k.col.eps = atof(v[2]);
    if (scanf("%f %f %f %f %f %f %f", &k.p.x, &k.p.y, &k.p.z, &k.v.x, &k.v.y, &k.v.z, &y) != 7) return 1;
    k.front = {std::sin(deg(y)), 0, std::cos(deg(y))}; k.stage = 1; k.set(JUMP_START); int t = 0; Act a; bool first = true; int fl = 0; V3 fx; if (const char* e = getenv("FIX")) sscanf(e, "%d %f %f %f", &fl, &fx.x, &fx.y, &fx.z);   // FIX: 段 dx dy dz(ゲームの着地とのずれを足す)
    while (scanf("%d %d %f %f %d %f %d", &a.press, &a.hold, &a.h0, &a.h1, &a.t1, &a.h2, &a.atk) == 7) {
        int air = first ? 0 : -1, pr = first ? 1 : a.press; if (!first && pr <= 0) k.buf = std::max(0, -pr);
        for (int f = 1; f < 160; f++, t++) {
            Input i; int q = f - pr; i.press = !first && pr > 0 && f == pr; i.hold = q >= 0 && q < a.hold; float h = air < 0 ? a.h0 : air < a.t1 ? a.h1 : a.h2;
            stick(i, h); i.attack = air >= 0 && a.atk && air == a.atk; k.update(i); if (k.nrv == JUMP_START && k.step == 0) air = 0; else if (air >= 0) air++;
            bool land = k.nrv == JUMP_END && k.step == -1 && air > 0;
            printf("%d %.1f %d %d %.1f %.1f %.1f %.2f %d %d\n", t, h, i.hold, i.attack, k.p.x, k.p.y, k.p.z, k.v.y, land ? level(k) : 0, !first && f == 1 ? pr : 99);
            if (land) { if (level(k) == fl) k.p = k.p + fx; t++; break; } if (k.p.y < 6500) return 0;
        }
        first = false;
    }
}
