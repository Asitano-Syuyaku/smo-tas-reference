# g15 518〜520F と sj1 474〜477F の Collider ログ（SMO 1.3.0）

yuzu 上の LunaKit 1.3.0 の診断フックで記録した `[実行log 1.3.0]`。実機計測ではない。フレーム番号は watch の `qtf`。
今回から、`CollisionMultiShape::callbackFromServer` で新しく登録された当たり結果を1件ずつ記録している（どの足か、通常か支持か、深さ、面）。

## 再現性

g15 は race0 と重なる 518・520F で、sj1 は sj1 の watch と 474〜477F で、位置・速度・Facing の差は 0.0。519F は race0 に欠けており、race0 とは照合していない。今回の生ログの519Fの位置・速度・Facingは、別の既存記録 v19 の対応フレームとビット一致した。

## g15 519F：実際の初接地

| 項目 | 値 |
|---|---|
| 要求移動（`updateCollider` / `collide` の引数） | (−17.1056442, −7, −17.7880383) |
| 開始位置 | (9466.65625, 1006.00586, 1780.0321) |
| 掃引 | 1回、`findCollidePos` は当たり（step 1.1695、curr 1.0） |
| 当たり | **LegRight だけ**、通常当たり、面 triIndex 9（着地用 KCL）、深さ 20.9919434、交点 (9437.192, 1000.000, 1734.908) |
| LegFront / LegLeft | 結果なし。519F の終点姿勢での矢印の下端は (9432.054, 979.006, 1786.614) / (9479.401, 979.003, 1765.209) |
| 押し戻し（静止床の max） | (0, 0.9919, 0) |
| 戻り値（補正後の移動） | (−17.1055, −6.00806, −17.7881)、終点 Y 999.997803 |
| 接地 | 床深さ 20.9919、連続接地 1、flag `0x240`、床法線 (0, 1, 0) |
| 次の520F | 519Fの生レコードにはRun初期化・法線更新がない。520Fの `ColIn` より前に `calcInitBrakeOnCounter` と `updateNormalAndSnap` の前後イベントが記録される。法線更新の作業速度は (−16.630, 0, −17.304)。 |

518F は当たりなし（床深さ −99999）。520F は LegFront が通常当たり（深さ 27.0009）、LegRight は支持当たり（深さ 19.9999981、表示上20.0000）、
押し戻し (0, 7.0009, 0)、連続接地 2。

519F の着地は、3本のうち LegRight 1本が着地面の内側にかかり、深さが margin 20 を 0.99 超えたことで成立している。
入力だけの隔離試作では、深さが足りても LegRight の交点が実際の有限な面から約1.319u外れる。記録した開始位置・姿勢と要求移動でColliderを局所検証すると518〜520Fの座標と接地が一致した。着地面やしきい値は変更していない（[検証結果](../../STATUS.md)）。

## sj1 474〜477F

| F | 掃引 | 当たり（足・種類・面・深さ） |
|---|---|---|
| 474 | 1 | LegFront 支持 35869 8.473 / LegFront **通常 42519 20.011** / LegLeft 支持 35869 8.996 / LegRight 支持 35870 7.917 / LegRight 支持 42525 13.733 |
| 474 | 2 | LegRight 支持 42525 0.715 |
| 475 | 1 | LegFront **通常 42553 31.352** |
| 475 | 2 | LegFront 支持 42550 14.034 / LegFront **通常 42553 20.004** |
| 476 | 1 | LegFront 支持 42550 14.029 / LegFront **通常 42553 20.00036** |
| 476 | 2 | LegFront 支持 42571 10.165 |
| 477 | 1 | LegFront 支持 42571 10.165 |

476F の最初の掃引で LegFront が面 42553 に通常当たり（20.00036）し、ほかの成功例と同じ形で Run に入る。
474F で既に LegFront が面 42519 に通常当たりしている点が、base8 との違い（連続接地数は 474・475・476・477F の順に 6・7・8・0）。

## ファイル

| ファイル | 内容 |
|---|---|
| `*_leg_hits.csv` | 当たり結果1件ごと。`collide` は区間内での collide 呼び出しの番号（Mario 以外の collider も数える）、`sweep` はその中の `findCollidePos` の番号、`face_triIndex` は KCL の triIndex（地形ツールの面番号と同じ）、`depth`、`hit_x`（結果の値）と、矢印から求めた交点（`hit_*_from_arrow`）、`kcl_header`（どの KCL か） |
| `*_collide.csv` | collide 呼び出しごと。要求移動、開始位置、前回姿勢 `prev_pose`、今回姿勢 `pose`、各掃引の当たり・step・掃引姿勢、押し戻し（静止床/移動床の min・max）、戻り値、終点、床深さ、連続接地、flag、床法線 |
| `*_summary.txt` | `summary.py` の出力（矢印の始点・終点も含む） |
| `*.trace.bin.gz` | 生ダンプ。`decode.py` / `summary.py` / `leg_hits.py` / `collide_steps.py` で読む |

- 行列は行優先 3×4（`mIJ` は I 行 J 列、第4列が平行移動）。`pose` は `PlayerCollider+0x10` が指す行列で、平行移動は collide 開始時の位置のまま。
- 面番号は、`callbackFromServer` に渡る `KCPrismData` の `+0x10`（u32 triIndex）。g15 の着地面は Ground000 とは別の KCL（`kcl_header` が異なる）で、その中の triIndex 9。
- 当たり結果の構造は元の HitInfo と途中からずれていて、深さは `+0x78`、交点 x は `+0x7c`。y・z は記録範囲外なので、矢印から求めた値を載せた（x は結果の値と 0.001 以内で一致）。
- 支持当たりの「深さ」も記録した（margin 20 未満）。

元ソース: 非公開の LunaKit `port/smo130` の [KfrTrace130.cpp（92ab40b）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/92ab40b/src/smo-tas/KfrTrace130.cpp)。
