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

## 別のTASに使う

- [設定例](examples/lost.json)の `frame` は初期観測、`end` は比較終了。計算フレームFで読むTSV行の時刻は1始まりの `F + offset`。初期状態は設定ファイルからの相対パスで `initial.csv` を与えるか、`initial` に `position` と `velocity` をXYZ配列、`facing` を+Zから+X方向の度数で与える。
- `action` は成立済みの FJ / SJ / TJ / CRJ / SpinJump / CT / Fall。離陸直後の最初の更新しか観測できない場合は通常ジャンプに `first_tick: true` を指定できる。横方向の慣性がない前提で軸を推定する。斜面には単位法線 `normal`、初速の指定には `power` を使う。
- TSVの `ls` と `lsx`、A/Bの押し続けを読む。絶対入力は `/absStick on`、相対入力は固定の `camera_yaw` が必要。途中のCTやFallへの遷移は `events` に `frame` と `action` を書く。CT開始時の姿勢補正 `skew` はXYZ配列で外から指定する。
- [足場の例](examples/cascade.json)の `half` は拡大前のXZ半幅、`center` は上面中心XYZ、`yaw` は+Xから+Z方向の度数。キー間は線形補間。初期の支持面は `support` で指定する。水平天井は `ceiling` で高さを与える。着地判定で区間を終了する。

[空中制御](air.py)はfloat32の演算順、スティックの整数化、軸ごとの制限を扱う。[移送処理](platform_motion.py)は前フレームの逆変換と現フレームの変換を順に適用する。基礎資料は[技術リファレンス](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md)の§3.8、§4、§5、§6.5。各定数はモデルの既定値であり、全バージョンのBYML実値を保証しない。

向きは近似で、partialでは最大約3.92°ずれる。CTの補正量の自動推定、雲の出現判定、入力からの技の成立判定、任意の壁・地形への衝突は未対応。矩形足場の縁の押し出しと減速は近似。上段着地の成否、初動からの一致、GPUでの精度と速度はこのテストの対象外。
