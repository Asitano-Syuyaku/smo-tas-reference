# 1.3.0 Collider 計測（base8 / rc138、472〜480F）

[次に必要な LunaKit 計測](../TRACE_CAPTURE.md) の B を、成功例 `base8` と近接した失敗例 `rc138` で取った結果。
SMO 1.3.0、yuzu 上の LunaKit（`port/smo130`）に診断用フックを入れて計測した `[実行log 1.3.0]`。実機計測ではない。
モデルへの組み込みは別途行う。ここに置くのは観測値と読み方だけ。

## 再現性

フックを入れた状態で、`base8` と `rc138` の 472〜480F の位置・速度・Facing は、
[実測・入力一式](../../trials.json.gz) にある同名の watch JSON と **差 0.0（ビット一致）** だった。
計測によって挙動は変わっていない。入力は同梱の `base8.tsv` / `rc138.tsv` を
TSV-TAS-2-GUI で STAS に変換したもの（元の `KFRCascade5.stas` は変更していない）。

## 結論（記録値）

476F の最初の `findCollidePos` で、LegFront の Arrow が **通常当たり**（深さ ≥ margin 20）になるかどうかで分かれる。

| | 475F 掃引1 LegFront 深さ | 475F 押し出し（静止床 max） | 476F 最初の掃引 | 476F 結果 | 477F |
|---|---:|---|---|---|---|
| base8（成功） | 27.8955 | (3.8788, 4.5337, 0.8022) | `hit=1`、通常 +1・支持 +1、LegFront 深さ **20.0004** | 床あり、連続接地 2F | Run |
| rc138（失敗） | 28.2752 | (4.0653, 4.7517, 0.8408) | `hit=0`、通常 0・支持 +2 | 床なし（-99999）、連続接地 0 | 空中のまま（vY 16.5） |

- 両者とも採用床法線は (0.64429, 0.75308, 0.13325)。475F は LegFront の通常当たりで床に乗り、押し出しで深さが margin 付近まで戻る。
- 476F 開始時の LegFront の深さが 20 をわずかに上回るか（base8: 20.0004）、下回るか（rc138: 支持当たりのみ）が、Run への移行を決める。
  rc138 側の支持当たりの深さそのものは今回の記録に含まれない（`Legs` は通常当たりで更新された値だけを持つ）。
- 2本目の `PlayerCollider`（半径 60、開始 (10694.4, 926.9, 2998.8)、移動 0）は Mario 以外。比較では無視する。
- `isOnGround` の呼び出し結果は、476F に base8 で末尾3回が真、rc138 で1回だけ真だった。どの呼び出し元かは未記録 `[要再検証]`。
- base8 の Run 初回（478F）は `calcInitBrakeOnCounter` 1回と `updateNormalAndSnap` 2回。477F は `calcInitBrakeOnCounter` 1回と `updateNormalAndSnap` 1回。
  [Run 初回の法線追従](../test/SEAM_SNAP_DIAGNOSTICS.md) の「法線だけ1回先に更新」と、法線の値を照合できる。

## ファイル

| ファイル | 内容 |
|---|---|
| `base8.trace.bin.gz` / `rc138.trace.bin.gz` | 計測バッファの生ダンプ（gzip）。7,398 件 / 6,350 件、取りこぼし0 |
| [decode.py](decode.py) | 読み込み。`load(path)` → (ヘッダー, レコードのリスト) |
| [summary.py](summary.py) | `python3 summary.py base8.trace.bin.gz 475 476` でフレームごとの要約 |

ヘッダー 0x40 バイト: magic `LKKFRTR1`、version、recSize=128、count、cap、lo、hi、enable、dropped、seq、installed（フックのビットマスク）。
レコードは 128 バイト: `u32 frame`（STAS の frame = watch の qtf）、`u16 kind`、`u16 depth`（collide の入れ子）、`u32 seq`、`u32 pad`、
`u64 obj`（this）、続いて `w[26]`（f32 / u32）。

| kind | フック（1.3.0 offset、1.0.0 名） | w の中身 |
|---|---|---|
| UcIn / UcOut | `PlayerColliderHakoniwa::updateCollider` 0x3d7eb0 入口/出口 | In: 要求移動 0–2、開始位置 3–5、姿勢 Matrix34 6–17、状態 13–25。Out: 戻り値 0–2、状態 3–15 |
| ColIn / ColOut | `PlayerCollider::collide` 0x3d2f30 | In: 移動 0–2、開始位置 3–5、前回姿勢 Matrix34 6–17、keeper 半径 18、scale 19、fast/recovery flag 20、前回 size 21、連続接地 22、床深さ 23。Out: 戻り値 0–2、状態 3–15、今回姿勢の先頭10語 16–25（128バイトのレコードに収まる範囲。完全な終端姿勢は FcpOut を参照） |
| FcpIn / FcpOut | `PlayerCollider::findCollidePos` 0x3d3b30 | In: SpherePoseInterpolator 0x0–0x4c（19語）、curr/prev 19–20。Out: 結果 0、step/curr/prev 1–3、掃引姿勢 4–15、flag 16 |
| ArrowOut | `CollisionShapeInfoArrow::calcWorldShapeInfo` 0x39d900 出口（collide 中だけ） | leg 0、scale 1、world 始点/終点/ベクトル 2–10、margin 11、行列 12–23、名前 24–25（8文字） |
| CbIn / CbOut | `CollisionMultiShape::callbackFromServer` 0x39ca20（collide 中だけ） | In: KCPrismData 生 0–4、header ポインター 5–6、prism ポインター 7–8、header 生 9–16、通常/支持の結果数・shape index 17–19、scale 20。Out: 結果数 0–2 |
| CrvaIn / CrvaOut | `PlayerCollider::calcResultVecArrow` 0x3d4e30 | 状態 0–12、押し出し min/max（静止床 13–18、移動床 19–24） |
| Legs | collide 出口と CrvaOut の後 | 脚数 0、脚 i ごとに 8語（最大深さ、HitInfo 面法線 3、深さ、交点 3） |
| UnsIn / UnsOut | `PlayerActionGroundMoveControl::updateNormalAndSnap` 0x3bade0 | 速度 0–2、this+0x2c 法線 3–5、this+0xc8 前回の有効法線 6–8、レイ flag 9 |
| Cibc | `calcInitBrakeOnCounter` 0x3b95d0 入口/出口（w25=1 が出口） | this+0x2c 法線 0–2 |
| OnGround | `rs::isOnGround` 0x50cff0 出口 | 結果 0、collision ポインター 1–2 |
| Frame | 毎フレームの mailbox 公開値 | 位置 0–2、速度 3–5、Facing 6 |

「状態」は PlayerCollider の +0x28 前回位置・size（4語）、+0x70 床深さ、+0xbc 連続接地数、+0x108 flag、+0x198 床平均位置、+0x1a4 床法線。
HitInfo は前回の内容が残るので、`max=-99999` の脚の法線・深さは古い値。

面番号は CbIn の prism ポインターと header から `(prism − (header + header[2])) / 0x14` で出せる見込みだが、
KCL の添字の起点（0 か 1 か）はまだ照合していない `[要再検証]`。

元ソース: 1.3.0 の関数対応とメンバーオフセットは 1.0.0（OdysseyDecomp の名前、
[Collision PR](https://github.com/MonsterDruide1/OdysseyDecomp/pull/1404)）との命令照合と、
SMO 1.3.0 の Ghidra による解析結果に基づく。
フックは非公開の LunaKit `port/smo130` の [計測フック](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a1a2331/src/smo-tas/KfrTrace130.cpp)。

## 追加計測（6本）

6本（base8・sj1・rc232・sj5・rc138・rcL）の入力とカメラ（296〜480F）と、Collider（472〜480F）は [6本の計測](routes/README.md) にある。
成功3本は476Fの最初の掃引で LegFront が通常当たり（深さ20.0003〜20.0004）、失敗3本は支持当たりだけ。
RC 中のスティックがワールド方向に変換されるのは `rs::isOnGround` が真のフレームだけ（296〜412Fで9回）。

## g15 の着地と sj1

g15 の518〜520F（519F の初接地は LegRight だけ）と sj1 の474〜477F の、足ごとの当たり結果は [着地の計測](landing/README.md) にある。
