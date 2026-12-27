# SMOの空中区間をTSVから再計算する

Python 3.11以上の標準ライブラリで動く。離陸時の状態を一度読み、以後は入力と足場の時系列から位置と速度を積分する。比較用のwatchから途中の位置や速度を取り込まない。既存の[KFR探索器](../../research/kfr-cascade/cloud/)とは独立している。

リポジトリ直下で次を実行する。出力には未使用のパスを指定する。

```sh
python3 -m unittest -v tools.smo_physics.test_physics
python3 -m tools.smo_physics tools/smo_physics/examples/cascade.json \
  --tsv tools/smo_physics/examples/switch.tsv --out /tmp/cascade-air.csv \
  --watch tools/smo_physics/examples/cascade.csv --run switch
python3 -m tools.smo_physics tools/smo_physics/examples/lost.json \
  --tsv research/tree-triple/tt_580_upper_rc.tsv --out /tmp/lost-air.csv \
  --watch research/tree-triple/tt_580_upper_rc.csv
```

## 実測との比較

XYZの3成分、速度の3成分をそれぞれfloat32にしたwatch値と比較する。初期フレームは集計から外す。以下は[テストに収録した区間](test_physics.py)に限った結果。

| 区間 | 位置一致 | 速度一致 | 与えた条件 |
|---|---:|---:|---|
| 滝の国 F470–521、switch / partial / brake | 156/156 | 156/156 | F469の状態、雲の支持と拡大時刻、各走の入力 |
| 滝の国 F470–521、throw | 52/52 | 52/52 | 上記に加え、F486のCT開始とGDBで計測した姿勢補正量 |
| 失われた国 [Tree Triple](../../research/tree-triple/tt_580_upper_rc.tsv) F529–563 | 35/35 | 35/35 | F528の状態と入力 |

滝の国はSMO 1.3.0のyuzu実行ログ。[入力断片](examples/switch.tsv)は既存の[入力生成器](../../research/kfr-cascade/cloud/inputs.py)で作る `build('v135')` の末尾の75Fを置き換えたもの。断片の1F目がF469に対応する。雲の位置と拡大はGDB観測に基づく。[比較CSV](examples/cascade.csv)には位置・速度・向きのみを保存した。

## SJから雲に入る25入力の照合

`python3 -m tools.smo_physics.cloud_check` で全入力の一致数・最初にずれた位置と速度のフレーム・向きの最大差を表示する。[初期状態とTSV断片](examples/cloud_sj.json)から計算を終えてから、[比較CSV](examples/cloud_sj.csv)を読む。SMO 1.3.0、yuzu、滝の国のシナリオ5。8種類の初期状態を共有し、同じ入力の前半も各走ごとに数える。上の比較と区間が重なるため、件数は合算しない。

| 比較対象 | float32で一致 | 不一致 |
|---|---:|---|
| 位置XYZ | 1,048 / 1,053F | 3入力、5F |
| 速度XYZ | 1,050 / 1,053F | 3入力、3F |
| LunaKitの向き | 986 / 1,017F | m420系の2入力で最大0.000214°。throw のCT以降36Fは比較対象外 |

位置・速度が全フレーム一致したのは22入力。以下の3入力は不一致を含めたまま保存した。`new-初期状態-B保持F-角度` はSJの入力を変えた追加試行。v65 の F469 と new-m417-1-126 の F457 は同じ入力を再生し、前後のフレームが一致する実測から補った。

| 入力 | 位置の初回差 | 速度の初回差 | 残る検証 |
|---|---:|---:|---|
| new-m417-1-126 | F474 | F474 | 雲の縁で横に押されても次のFで減速しない場合がある |
| new-p157-2-154 | F472 | F473 | 切り株の2面に上下の判定球が同時接触した。静止地形は計算対象外 |
| new-v135-2-149 | F467 | F468 | 展開初期の雲に対し、モデルが実測より1F早く押し戻す |

### 実装と根拠の範囲

- 1.3.0の既存解析に基づき、[旋回](air.py)は PlayerActionTurnControl の入力の再正規化、内積と外積、回転量の制限を扱う。[姿勢](pose.py)は al::alongVectorNormalH と rs::slerpUpFront の通常重力下の処理を使う。初期行列を保ち、前方向を水平に戻して回してから傾きを補間する。LunaKitの表示角は別に計算する。弱入力 partial はSJからの76Fで向きも一致した。
- [接触処理](collision.py)は足の3本の判定、上下2球、足場による移送と自力移動の順に対応する。雲の形状は矩形上面と上縁に限定した近似。側面の反応、速度の1/4補正、複数面の競合は全条件をREで確認したものではない。旧探索器の結果はこの変更で再計算していない。
- SJ成立直前の位置・速度・姿勢・足元法線と前回着地の水平速度を与える。雲の出現・拡大は観測と推定に基づく入力条件で、Cappyとの接触からは予測しない。throw のCT開始と姿勢補正も与える。SJ以前、離陸後の全アクション、上段着地はこの照合の対象外。

## 別のTASに使う

- [設定例](examples/lost.json)の `frame` は初期観測、`end` は比較終了。計算フレームFで読むTSV行の時刻は1始まりの `F + offset`。初期状態は設定ファイルからの相対パスで `initial.csv` を与えるか、`initial` に `position` と `velocity` をXYZ配列、`facing` を+Zから+X方向の度数で与える。
- `action` は成立済みの FJ / SJ / TJ / CRJ / SpinJump / CT / Fall。離陸直後の最初の更新しか観測できない場合は通常ジャンプに `first_tick: true` を指定できる。横方向の慣性がない前提で軸を推定する。斜面には単位法線 `normal`、初速の指定には `power` を使う。
- TSVの `ls` と `lsx`、A/Bの押し続けを読む。絶対入力は `/absStick on`、相対入力は固定の `camera_yaw` が必要。途中のCTやFallへの遷移は `events` に `frame` と `action` を書く。CT開始時の姿勢補正 `skew` はXYZ配列で外から指定する。
- [足場の例](examples/cascade.json)の `half` は拡大前のXZ半幅、`center` は上面中心XYZ、`yaw` は+Xから+Z方向の度数。キー間は線形補間。初期の支持面は `support` で指定する。水平天井は `ceiling` で高さを与える。着地判定で区間を終了する。

[空中制御](air.py)はfloat32の演算順、スティックの整数化、軸ごとの制限を扱う。[移送処理](platform_motion.py)は前フレームの逆変換と現フレームの変換を順に適用する。基礎資料は[技術リファレンス](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md)の§3.8、§4、§5、§6.5。各定数はモデルの既定値であり、全バージョンのBYML実値を保証しない。
- 初期姿勢を渡す場合は `pose` に右手系の3×3行列を行優先で指定する。各列は右・上・前。SJの `last_landing` に前回着地の [vx, vz] を指定すると、着地時のジャンプ先行入力を処理し、FJ / TJを判定する。省略時は最初の着地で終了する。
- 足場の `sides` は上縁の側面判定を有効にする。`diagonal` はローカル座標の対角線 (−X, −Z) から (+X, +Z) に垂直な単位法線 [nx, nz]。指定時は上面を構成するもう一方の三角形との接触も調べる。
