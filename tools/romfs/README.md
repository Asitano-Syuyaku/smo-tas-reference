# 滝の国の Jumpfire 候補探索

[探索スクリプト](cascade.py)は SMO 1.3.0 の展開済み RomFS と Python 3、NumPy を使う。scenario 5 の StageData から WaterfallWorldHomeGround000 の配置を読み、ObjectData 内の KCL を world 座標に変換する。動く物体や他の配置物は含めない。RomFS と出力 CSV は手元に置く。

```sh
python3 -m unittest tools.romfs.test_cascade
python3 tools/romfs/cascade.py "$ROMFS" probe "$TRACE" 474 475 476
python3 tools/romfs/cascade.py "$ROMFS" search > /tmp/cascade-grid.csv
awk -F, 'NR==1 || (!$14 && !$16 && !$18 && !$20)' /tmp/cascade-grid.csv
```

## LunaKit との照合

`probe` の入力は LunaKit watch をフレーム単位にまとめた JSON 配列。各要素にフレーム番号 `qtf`、位置 `qtx qty qtz`、速度 `qtu qtv qtw`、Facing 角度 `qta` を数値で入れる。角度は +Z が 0°、+X が 90°。

- Prims の Collision に合わせ、Y+30 から下と正面へ 3000u のレイを飛ばす。面の頂点は KCollisionServer の計算 に基づく。
- 足は Facing から 0°、120°、240° の半径 30u、Y+40 から下へ 60u。体と頭の球は Y+65、Y+105、半径 55u。[MASTER](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md) §20.9 の 1.0.0 Normal 寸法を仮定した。1.3.0 での同一性は未確認。
- `id` は推定交点の triIndex、`gap` は交点Y−MarioのY、`vn` は速度と面法線の内積。球は最大の重なり量と対応する面を示す。交点や重なりはゲーム内部で採用された接触を保証しない。

右側の成功ログでは 475F の前足が面 42553 に当たり、計算上 gap +0.57u、vn +0.57u/F。実測の水平速度は 477F に 26.93、478F に 30.41u/F になった。

## 探索条件と限界

`search` は指定した XZ 正方形と各面の外接矩形が重なる範囲の下限から格子を作る。中心は足のレイの交点に対して指定する。`dist_xz` は接触時の Mario 中心と指定中心との水平距離。踏切候補は `start_x start_y start_z`、`frame` は踏切からの経過F、`angle` は水平速度の角度。Facing との差は `--facing-delta` で指定する。

SJ の初速 Y=21、重力 1.5、水平等速を仮定し、1〜14F の位置から踏切を逆算する。法線Yが 0.5 以上、gap が 0〜40u、法線方向速度が正で次の 1F の重力で非正に変わる面を残す。これは候補を絞る仮説。次のフレームで別の面に移る場合もある。球は踏切と接触候補時の2点で判定し、途中の壁衝突、押し戻し、足の支持、Run 遷移、入力からの到達可能性は yuzu で別途確認する。

既定値は X=10173.074、Z=2509.394 の各軸 ±80u、2u 刻み、230〜255° の 1° 刻み、水平速度 23.8 / 24、踏切Y 444 / 452。396 行すべてが面 42556 で、上の awk で球の重なりを除くと 41 行。いずれも前足、1F、248〜251°。入力の総当たりや成功数を表すものではない。
