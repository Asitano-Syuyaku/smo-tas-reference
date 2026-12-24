"""キャプチャしたクッパの空中の動き(ゲームコード 1.0.0 の Koopa::exeJumpStart / exeJump / exeFall / control)。

1Fの処理: 重力(または溜め) → 攻撃 → スティック → 横×0.9、縦×0.975 → 位置に足す
"""
import math

V0 = {1: 60.0, 2: 67.5, 3: 75.0}          # 段数ごとの初速
STICK, DRAG_H, DRAG_V = 3.5, 0.9, 0.975
SPEED_MAX = STICK * DRAG_H / (1 - DRAG_H)  # 31.5。最高速の 0.8 倍を超えていないと3段目にならない


def ease_out(t):
    t = min(max(t, 0.0), 1.0)
    return 1.5 * t - 0.5 * t ** 3          # 記録との照合で求めた形(関数の中身は未RE)


class Air:
    def __init__(self, pos, vel_h, stage=None, vy=None):
        self.p, self.vx, self.vz = list(pos), *vel_h
        self.vy = V0[stage] if stage else vy
        self.stage = stage or 0            # 0: 落下。攻撃しても 0 に戻る
        self.rise, self.count, self.g = bool(stage), 0, 0

    def step(self, stick=(0.0, 0.0), hold=False, attack=False):
        """stick は世界の (x, z)、長さ 1 まで。1F 進めて位置を返す"""
        if self.rise:
            n, self.count = self.count, self.count + 1
            if n > 5 or not hold:
                self.rise = False
            else:
                self.g = 0
        if not self.rise:
            t = self.g / (self.count * 10) if self.count else 1.0
            self.vy -= 1.0 + 3.0 * ease_out(t)
        self.vx += STICK * stick[0]
        self.vz += STICK * stick[1]
        if attack and self.vy < 10.0:      # パンチ・炎が出たF
            self.vy, self.rise, self.stage, self.count, self.g = 10.0, False, 0, 6, 0
        self.vx, self.vz, self.vy = self.vx * DRAG_H, self.vz * DRAG_H, self.vy * DRAG_V
        self.g += 1                        # 空中にいる間、毎F 増える
        self.p[0] += self.vx
        self.p[1] += self.vy
        self.p[2] += self.vz
        return tuple(self.p)


def heading(deg, r=1.0):
    """世界の向き(270 = -X、360 = +Z)をスティックの (x, z) にする"""
    return r * math.sin(math.radians(deg)), r * math.cos(math.radians(deg))
