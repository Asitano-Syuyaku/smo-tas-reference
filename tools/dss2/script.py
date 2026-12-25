"""2DSS の実験用STASを作る。1試行ごとにステージを読み直し、橋を出してから岩→1段目へ登る(LunaKit a9bd672 以降)。

LunaKit の Settings → Always Manually Skip Cutscenes を ON にして流す(OFF だと、見たことのある演出で + の回数が変わる)。

使い方: from script import build; build([dict(...), ...], 'out.stas')
"""
import math
import struct

A, B, X, Y, R, PLUS = 0, 1, 2, 3, 7, 10
TPF, YF, PF, T, JB, RUN = 5, 25, 61, 165, 545, 620   # 理論値ではなく、通ると確かめた値
N = 1030                                             # 1試行の長さ


def _cmd(kind, data):
    return struct.pack('<H', kind) + len(data).to_bytes(6, 'little') + data


def _pad(buttons=(), x=0.0, y=0.0):
    return _cmd(1, bytes(1) + sum(1 << b for b in buttons).to_bytes(7, 'little')
                + struct.pack('<4i', int(32767 * x), int(32767 * y), 0, 0))


def _tp(x, y, z, deg):
    a = math.radians(deg) / 2
    return _cmd(0xC002, struct.pack('<7f', x, y, z, 0, math.sin(a), 0, math.cos(a)))


def _go(stage, scenario):
    s = stage.encode() + b'\0'
    return _cmd(0xC001, struct.pack('<IH', scenario, len(s)) + s + bytes.fromhex('000000010000'))


def stick(deg):
    """世界の向き(270 = -X、360 = +Z)を絶対スティックにする"""
    return math.sin(math.radians(deg)), -math.cos(math.radians(deg))


# TAS のスティックの向き。FJ を押したFを 0 とする(記録から逆算)
TAS = [(48, 282), (52, 283), (54, 285), (57, 287), (60, 291), (63, 295), (66, 298), (69, 301),
       (72, 304), (75, 308), (78, 311), (80, 331), (81, 352), (88, 360)]


def flick(frame, deg=352):
    """岩から壁までは TAS と同じで、奥へ倒すのを frame にする"""
    return [(f, d) for f, d in TAS if f < 80 and f < frame] + [(frame, deg)]


def attempt(turn=148, turn2=215, jump=240, sticks=None, sj=50, hold=25, aj=84, ahold=20, more=(), punch=(), length=None):
    """more: (押すF, 長さ) の並び(ジャンプ)。punch: Y を押すFの並び。どちらも FJ を押したFが 0"""
    # 演出のスキップは + (表示) → + (確認画面) → A。間隔は TAS「Escape」の324〜328行目と同じ
    ev = {YF: ([Y],), YF + 2: ([],), PF: ([PLUS],), PF + 1: ([],), PF + 9: ([PLUS],), PF + 10: ([],), PF + 32: ([A],), PF + 33: ([],)}
    for i in range(6):                               # 岩を壊して橋を出す
        ev[T + 30 + i * 30], ev[T + 34 + i * 30] = ([Y],), ([],)
    ev[JB], ev[JB + 15] = ([B],), ([],)              # 橋に乗る
    for f in (T + 8, RUN - 20):
        ev[f], ev[f + 4] = ([R],), ([],)
    go = stick(270)
    ev.update({RUN: ([], *go), RUN + 50: ([R], *go), RUN + 54: ([], *go),
               RUN + turn: ([], *stick(240)), RUN + turn2: ([], *stick(257))})
    plan = sorted([(0, 257)] + list(sticks or flick(84)))
    push = [(0, 7), (sj, hold), *(more or [(aj, ahold)])]
    for g in range((length or N) - RUN - jump - 2):
        on = any(a <= g < a + n for a, n in push)
        ev[RUN + jump + g] = ([B] * on + [Y] * any(a <= g < a + 3 for a in punch), *stick([d for f, d in plan if f <= g][-1]))
    return ev


def build(cases, path, speed=4, watch=(40, 135), length=N):
    """watch: FJ を押したFから数えて、この区間だけ等速にする(毎F記録するため)"""
    out = []
    still = [_cmd(2, struct.pack('<2B2x6f', 0, hand, *[0.0] * 6)) for hand in (0, 1)]
    for i, case in enumerate(cases):
        ev = attempt(**case, length=length)
        for f in range(length):
            out.append(_cmd(0, struct.pack('<I', i * length + f)))
            if f == 0:
                out += [_go('MoonWorldBasementStage', 1), _cmd(0xC004, b'\1'), _pad(), *still, _cmd(0xC005, bytes([speed]))]
            if f == TPF:
                out.append(_tp(-3450, -530, 100450, 180))
            if f == T:
                out.append(_tp(-2014, 5400, 59046, 270))
            if f in (YF - 10, T):                    # 演出の間は等速にする
                out.append(_cmd(0xC005, bytes([1 if f < T else speed])))
            go = RUN + case.get('jump', 240)
            if watch and f in (go + watch[0], go + watch[1]):
                out.append(_cmd(0xC005, bytes([1 if f == go + watch[0] else speed])))
            if f in ev:
                out.append(_pad(*ev[f]))
    head = b'STAS' + struct.pack('<3H2xQ', 1, 0, 0, 0x0100000000010000)
    head += struct.pack('<3I8B', 0, len(cases) * length, 0, 2, 0, 0, 0, 0, 0, 0, 0)
    head += struct.pack('<H2x', 1) + struct.pack('<I4x', 1) + struct.pack('<I4x', 1)   # 作者・題名・説明は空
    open(path, 'wb').write(head + b''.join(out))
