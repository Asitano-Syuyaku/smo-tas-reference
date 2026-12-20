# KFRCascade5 の6本：入力とカメラ（296〜480F）、Collider（472〜480F）（SMO 1.3.0）

yuzu 上の LunaKit 1.3.0 に診断フックを入れて計測した `[実行log 1.3.0]`。実機計測ではない。
フレーム番号は watch の `qtf`（STAS の frame）と同じ。成功は base8・sj1・rc232、失敗は sj5・rc138・rcL。

## 再現性

- 6本とも、記録した位置・速度・Facing は同名の watch JSON（[実測・入力一式](../../../trials.json.gz)）と重なるフレームで **差 0.0**。
  フックによって挙動は変わっていない。
- 296〜412F の入力記録は、base8・rc232・rc138 が g15（`KFRCascade5.stas`）と全件バイト一致。sj1・sj5・rcL は 412F から異なる（412F の入力が違う）。
  296〜411F は6本とも同じ。

## 476F の接地分岐（6本）

| ルート | 結果 | 475F 終了時の床深さ | 連続接地 | 476F 最初の掃引 | 通常/支持 | LegFront 深さ | 477F vY |
|---|---|---:|---:|---|---|---:|---:|
| base8 | 成功 | 27.8955 | 1 | 当たり | 1 / 1 | 20.0004 | 12.6215 |
| sj1 | 成功 | 31.3517 | 7 | 当たり | 1 / 2 | 20.0004 | 12.6114 |
| rc232 | 成功 | 27.9186 | 1 | 当たり | 1 / 1 | 20.0003 | 12.7624 |
| sj5 | 失敗 | 30.5733 | 1 | なし | 0 / 2 | — | 16.5000 |
| rc138 | 失敗 | 28.2752 | 1 | なし | 0 / 2 | — | 16.5000 |
| rcL | 失敗 | 31.0745 | 7 | なし | 0 / 2 | — | 16.5000 |

成功3本は 476F の最初の掃引で LegFront が通常当たり（深さ ≥ margin 20、いずれも 20.0003〜20.0004）になり、477F に Run へ入る。
失敗3本は同じ掃引で支持当たりだけになり（深さ < 20。値そのものは記録外）、床なしのまま空中で vY 16.5 になる。
475F 終了時の床深さや連続接地数の大小では分かれない。

## RC 中の入力の経路

- `PlayerActionSlopeSlideControl::update(f32×10, bool)`（1.3.0 0x3bbce0）は RC 中の 300〜438F に毎フレーム呼ばれ（6本とも）、入力を使う bool は毎フレーム true、
  `PlayerInput+0x98`（`calcMoveInput` がゼロを返す条件）は 0 だった。引数の10個の float は6本・全フレームで (0.6, 0.998, 0.5, 30, 35, 0.4, 0.985, 10, 5, 1.5)。
- それでも 296〜412F で `calcMoveInputImpl` が呼ばれたのは 299・315・316・332・333・351・371・391・412F の9回だけ。
  1.3.0 の命令では、`update` 内の2か所の `calcMoveInput` 呼び出し（0x3bbe80、0x3bc050）は、どちらも `rs::isOnGround` が真の分岐の中にある。
  空中の分岐（0x3bbf34〜）には呼び出しがない。したがって RC 中のスティックがワールド方向に変換されるのは接地フレームだけ `[Game code 1.3.0]`。
  9フレームが接地フレームと一致することは、`isOnGround` を同時に記録していないので未照合 `[要再検証]`。
- 413F 以降は `calcMoveInputImpl` がほぼ毎フレーム呼ばれる（429F〜。各ルート52回）。`calcMoveDirection` は各ルート 0〜2 回。

## ファイル

`input/<ルート>_*.csv`（296〜480F）:

| ファイル | 行 |
|---|---|
| `_frames.csv` | 毎フレーム。位置・速度・Facing と、その時点の `getPlayerViewMtx` 行列（`view_mIJ` は I 行 J 列、行優先 3×4、第4列が平行移動） |
| `_calcMoveInputImpl.csv` | 呼び出しごと。返したワールド方向 `out`、引数 `up`、bool 3つ、呼び出し時の行列 |
| `_slopeSlideUpdate.csv` | 呼び出しごと。float 引数10個、入力を使う bool、`PlayerInput+0x98`、保持中の床法線（`this+0x2c`） |
| `_calcMoveDirection.csv` | 呼び出しごと。`out`、`up`、戻り値、`PlayerInput+0x98` |
| `_input_trace.bin.gz` | 生ダンプ |

`collider/<ルート>.trace.bin.gz`（472〜480F）: Collider の生ダンプ。`python3 summary.py collider/sj5.trace.bin.gz 475 477` で要約。
base8・rc138 は前回（`4c37b75`）と同じ内容。レコードの形式は [1.3.0 Collider 計測](../README.md) の表、kind 18 以降は次のとおり。

| kind | フック | w の中身 |
|---|---|---|
| 18 MoveInput | `PlayerInput::calcMoveInputImpl` 0x3ee0f0 出口 | out 0–2、up 3–5、bool 6（8ビットずつ）、actor 7–8、行列 9–20 |
| 19 SlopeIn | `PlayerActionSlopeSlideControl::update` 0x3bbce0 入口 | float 0–9、bool 10、`+0x98` 11、`this+0x2c` 12–14 |
| 20 MoveDir | `PlayerInput::calcMoveDirection` 0x3f05d0 出口 | out 0–2、up 3–5、戻り値 6、`+0x98` 7 |
| 17 Frame | mailbox 更新時 | 位置 0–2、速度 3–5、Facing 6、行列 7–18 |

行列（Frame）は、記録の開始後に最初の `PlayerColliderHakoniwa::updateCollider` で `getPlayerViewMtx(player)` を呼んで得たポインターの中身を、
毎フレームコピーした値（mailbox 側からはゲーム関数を呼ばない）。`calcMoveInputImpl` のあったフレームでは両者が一致した。
412F（`/absStick on`）以降は単位行列。

## 元ソース

フック: 非公開の LunaKit `port/smo130` の [KfrTrace130.cpp（998e16e）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/998e16e/src/smo-tas/KfrTrace130.cpp)。
1.3.0 のアドレスは 1.0.0（OdysseyDecomp の名前）との命令照合による。
