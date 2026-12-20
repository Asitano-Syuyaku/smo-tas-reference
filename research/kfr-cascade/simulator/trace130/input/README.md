# g15 / base8 の 296〜413F：カメラ行列と calcMoveInput のワールド方向（SMO 1.3.0）

yuzu 上の LunaKit 1.3.0 に診断フックを入れて計測した `[実行log 1.3.0]`。実機計測ではない。
フレーム番号は watch の `qtf`（STAS の frame）と同じ。

## 再現性

- g15（`KFRCascade5.stas` と同一。SHA-256 `e342c283…`）と base8 を別々に流した。296〜413F の記録は**全件バイト一致**
  （412F までの入力が共通なため）。下の CSV は g15 の分。
- 位置・速度・Facing は race0 の watch と118フレームとも差 0.0。フックによって挙動は変わっていない。

## ファイル

| ファイル | 内容 |
|---|---|
| `g15_frames_296-413.csv` | 毎フレーム。mailbox で公開された位置・速度・Facing と、その時点のビュー行列 |
| `g15_calcMoveInputImpl_296-413.csv` | `PlayerInput::calcMoveInputImpl` が呼ばれたときだけ。返したワールド方向 `out`、引数の `up`、bool 3つ、呼び出し時のビュー行列 |
| `g15_input_trace.bin`（リポジトリでは `.gz`） | 生ダンプ。`decode.py`（リポジトリでは [1つ上の decode.py](../decode.py)） の `load()` で読める（kind 17 = Frame、18 = MoveInput） |

浮動小数点は `%.9g`（float32 を往復できる桁数）。

## 何を記録したか

- **ワールド方向**：1.3.0 の `PlayerInput::calcMoveInputImpl(sead::Vector3f* out, const sead::Vector3f& up, bool, bool, bool)`
  （0x3ee0f0、1.0.0 の 0x44b44c と命令照合）の出口で `*out` と `up` を記録した。
  1.0.0 の `PlayerInput::calcMoveInput` は、`this+0x98` が立っていれば 0 を返し、そうでなければ `calcMoveInputImpl(out, up, false, false, false)` へ tail call する
  だけの関数。今回の記録では bool は3つとも false だったので、`calcMoveInput` の結果と同じものとみてよい `[Game code推定]`。
  1.3.0 の `calcMoveInput` 本体は照合していない。
- **ビュー行列**：`PlayerFunction::getPlayerViewMtx`（1.3.0 0x3ea500。player の vtable +0xf0 への tail call）が返す `sead::Matrix34f`。
  `view_mIJ` は I 行 J 列（行優先 3×4、第4列が平行移動）。
  - MoveInput の CSV：`calcMoveInputImpl` の出口で `getPlayerViewMtx(*(PlayerInput+0x0))` を呼んで読んだ値。
  - frames の CSV：mailbox を更新する時点で、同じポインターの中身をコピーした値（ゲーム関数はこの時点では呼んでいない）。
    ポインターは最初の `calcMoveInputImpl` 呼び出し（299F）で覚えるため、**296〜298F は空**（`view_valid=0`）。
    `calcMoveInputImpl` のあったフレームでは、両 CSV の行列は一致した。

## 気づいた点

- 296〜413F で `calcMoveInputImpl` が呼ばれたのは **299、315、316、332、333、351、371、391、412F の9回だけ**（各1回）。
  RC 中はこの経路で毎フレームのスティックを使っていない。依頼の 350・370・390・411F には呼び出しがなく、その次のフレームに呼ばれる。
  ロール中の毎フレームの入力が、別の関数経由かどうかは未確認 `[要再検証]`。
- 412F（`/absStick on` の行）から、ビュー行列が単位行列になる。412F の `out` は (−0.4064, −0.0014, −0.9137)。
- `up` はフレームごとに変わる（299F (0.0182, 0.9998, −0.0091)、315F (0.0020, 1.0000, 0.0017)、351F (−0.0990, 0.9946, −0.0322)、
  391F (−0.1774, 0.9840, −0.0134) など）。`out` は `up` に垂直になっている（`out·up` ≈ 0）。

## 元ソース

フック: 非公開の LunaKit `port/smo130` の
[KfrTrace130.cpp（658cabc）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/658cabc/src/smo-tas/KfrTrace130.cpp)。
1.3.0 のアドレスは 1.0.0（OdysseyDecomp の名前）との命令照合による。
