# SMOの空中区間をTSVから再計算する

Python 3.11以上で動く。地形や足場に触れる区間は、C++17コンパイラと make、手元のRomFS（`SMO_ROMFS`。省略時は [romfs.py](romfs.py) の既定値）も使う。離陸時の状態を一度読み、以後は入力と足場の時系列から位置と速度を積分する。比較用のwatchから途中の位置や速度を取り込まない。既存の[KFR探索器](../../research/kfr-cascade/cloud/)とは独立している。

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

## 滝の国の雲と Tree Triple の照合

SMO 1.3.0、yuzu。計算を終えてから比較CSVを読む。数字は float32 で一致したフレーム数。

| 確認コマンド | 位置 | 速度 | 向き | 内容 |
|---|---:|---:|---:|---|
| `python3 -m tools.smo_physics.cloud_check` | 1,718 / 1,718 | 1,718 / 1,718 | 1,682 / 1,682 | 滝の国シナリオ5、SJから雲に入る41入力。throw のCT以降36Fは向きの比較対象外 |
| `python3 -m tools.smo_physics.tree_check` | 348 / 348 | 348 / 348 | 348 / 348 | 失われた国の[16.97秒の走り](../../research/tree-triple/tt_goal_1697.tsv)のF242〜853のうち空中9区間。葉の上のFJ・SJ・TJ、Dive、Cap Bounce、Vault、Ground Pound Jump、CT、最後のCap Bounceで壁に触れるまで |
| `python3 -m tools.smo_physics.route_check` | 最大のずれ 0.0004 u / 0.0001 u未満 / 0.0001 u未満 | — | — | 失われた国の崖上の着地まで、**入力と風のseedだけ**で通した3本（F156からの382F着地・381F着地、最初のRollのF2からの375F着地）。葉が動き出すFだけは実測。葉の上のRun、葉の揺れと沈み込みも計算する。どちらも式の調整に使っていない |
| 同上（スタート〜ゴール） | 6550/6550 | 6550/6550 | — | 6走を最初のRollのF2からゴールまで通す。途中で実測の状態は入れない。沈むスイッチ、演出中の待機、壁登り、ゴール判定も計算する。与えるのはTSV、風のseedと開始F、Cappyに触れるFなど技が切り替わるF（`route_check.moves`）。式の修正にも使った走り |
| `python3 -m tools.smo_physics.kfr_check` | 285/285 | 285/285 | — | 滝の国のノコノコレース、[air133](../../research/kfr-cascade/results/air133-rock666-tj668.tsv) のF413〜700。転がり、RC、3段のJumpfire、QT Roll、坂、RC、岩からのTJ。F412の状態だけを与える。**式の調整に使っていないコースと入力**。技が切り替わるFは与える |
| 同上（[ab1](../../research/kfr-cascade/results/ab1.tsv)） | 221/221 | 221/221 | — | 静止しているF298から、最初の転がり、RC、Jumpfireを経てF520まで。**先に計算してからゲームで再生した**入力。`/absStick on` のF299だけはスティックを中立として計算する（予測時は倒した扱いで、0.001 uからずれた。理由は未確認） |
| 同上（壁登り〜ゴールだけ） | 1565/1565 | 1565/1565 | — | 後半の6走（別々の台本5本と、16.81秒の再実測1本）。F845（1689だけF846）の位置とTSV入力から、壁キック、CT、Dive、Roll Boost、ゴールで止まるFまで計算する。ゴールFは6走とも一致 |

- 雲の[25入力](examples/cloud_sj.json)と、入力を混ぜた[16入力](examples/cloud_mixed.json)は計算式の修正にも使った。作成後に、修正に使っていない別の16入力でも485Fが全て一致した（このデータは収録していない）。
- Tree Triple も Dive と Cap Bounce の式の修正に使った。修正に使っていない走りでは確かめていない。
- `/absStick on` でも、カメラが回っている間は入力の向きがTSVの角度からずれる（Ground Pound Jump直後のF743で約0.6°、カメラが止まると0）。この間はゲーム内で測った入力を `controls` で渡している。カメラ自体は計算しない。

衝突だけの照合は `python3 -m tools.smo_physics.collider_check`。滝の国の静止地形で[記録した PlayerCollider::collide の入出力](../../research/kfr-cascade/simulator/trace130/README.md) 139回と、位置・床の深さが全て一致する。この記録は計算式の作成に使っていない。

### 実装と根拠の範囲

- [Game code 1.3.0] [衝突](native/collider.hpp)は PlayerCollider と KCollisionServer の手順を再現する。足の矢印3本と体・頭の球、床・壁・天井の分類（70°）、足場の移動の分割、固定地形と動く足場の押し出しの合成を含む。地形と足場の三角形はRomFSのKCLをそのまま読む。円盤（2D）と `Press` の挟み込み判定は未実装。
- [Game code 1.0.0] 壁に触れた次のFの減速は rs::scaleVelocityInertiaWallHit。**水平速度の向きと壁の法線の内積が −0.5 未満（正面から60°以内）のときだけ**、水平速度を1/4（下限1、上限14）にする。斜めに押されただけでは減速しない。
- 1.3.0の既存解析に基づき、[旋回](air.py)は PlayerActionTurnControl の入力の再正規化、内積と外積、回転量の制限を扱う。[姿勢](pose.py)は al::alongVectorNormalH と rs::slerpUpFront の通常重力下の処理を使う。
- [実行log 1.3.0] 雲の国のcloud boost（[入力](examples/cloud_boost.tsv) / [実測](examples/cloud_boost.csv)、`test_cloud_boost`）は、2段目のジャンプの踏切から82Fのうち記録できた81Fで差0.001未満、75Fは位置・速度ともビット一致。広がる雲に1Fで最大約140 u運ばれ、TJの横速度は42.4になる。雲の出現Fと、開始姿勢の0.01°の傾きは記録になく、実測に合うように選んだ。傾きを0にすると、足のめり込み量（しきい値20）が丸め1回分だけ足りず、雲に運ばれない。
- [Game code 1.0.0] 当たりの記録は、矢印と球の合計で64個、支持だけの矢印が32個まで（`PlayerColliderHakoniwa::init` の `CollisionShapeKeeper(5, 64, 32)`）。超えた分は捨てて計算を続ける。照合用の版はこれに従う。探索用の版（`SMO_NO_OCTREE`、GPU）はメモリのため上限が小さく、超えると `full` で止まる。
- **回転投げ（Spinthrow）と雲の出現** [Game code 1.0.0 / 実行log 1.3.0]: コース設定の `clouds` に書いた雲（`CapAppearTargetStepA`・`StepC`、3つまで）は、Cappyが目印に当たったときに出る。出現Fは入力から計算し、与えなくてよい（[例](examples/course_cascade_cloud.json)）。
  - 目印（`CapAppearTarget`、中心は雲の位置）の半径は120、Cappyの攻撃は本体と、回転投げの10F目からの尾5個で、どれも半径100・中心は20 u上。中心どうしが220未満で当たり、**次のFに雲が出る**。大きさは `(経過F − 2) / 7` を0.2〜1に制限した値。Cappyはその場で4F止まってから戻る。
  - 軌道は `HackCap::exeThrowSpiral` と `calcThrowMove`。右の両手振り（`m-rr`）は、[記録した2本](examples/spinthrow.csv)と、記録が続く間は0.003 u以内で一致。左（`m-ll`）は未確認。
  - 当たるFは9走（滝の国8、雲の国1）で実測の出現Fの1つ前と一致。うち7走はRollからの入力だけで計算した（`test_cloud_from_input`）。
  - 計算しないもの: 空中での回転投げ、葉・スイッチのあるコースとの併用、雲が消えるとき（出てから約1000F後）、Marioが目印に触れて6F以上たってから当たる場合。該当したら止まる。
  - ゲームで試すときは、雲が残らないよう毎回 `reload scene` を挟む。
- 開始直前の位置・速度・姿勢・足元の法線と、SJから続ける場合は前回着地の水平速度を与える。`cloud_check` では雲の出現時刻も入力条件で、Cappyとの接触からは予測しない。**出現した足場は、出現した次のFから当たる。** throw のCT開始と姿勢補正も与える。
- 木の上のRunは [ground の処理](native/player.hpp)（`Action::Run`）で、スティックを倒し続けて進む場合だけ計算する。ブレーキ・折り返しに入る入力はそこで打ち切る。式は1.0.0の解析で読み、1.3.0の命令と照らし、1.3.0の実測で確かめた。
- Rollは [roll と spin の処理](native/player.hpp)（`Action::Roll`・`SpinGround`）で、振りでの加速、坂、RC、RCからのジャンプまで計算する。RollからRCに入るFの形の拡大と、姿勢と地面が離れているときのやり直しも含む。やり直しの境目15°は実測からの推定（12.9°では起きず15.7°で起きた）。
- 計算しないもの: 崖つかまり、壁キック（Tree Triple の壁登りだけは `route_check.py` の `climb` で計算する）、Cappyを空中で取ったときの動き、カメラ、帽子に届くかどうか。Dive中に壁へ正面から当たる場合は未確認。

## 滝の国KFRの静止からの通し探索

[前半](native/kfr.hpp)はF298の静止から岩のTJ上昇開始+32Fまでを計算する。[入力例](examples/kfr.txt)の94整数は、振り・QT・Xの18時刻、Bの開始と長さ8組、スティックの開始と向き30組（0.1°、弱入力0.11は3600を加算、−1は中立）。[kfr_scene.tsv](kfr_scene.py) の第2引数はTJ上昇開始F。QTは地上のRunから指定し、空中で壁すべりの判定が必要な前半の経路は除く。敵の被ダメージと帽子の戻りは判定しない。

リポジトリ直下で次の例を実行する。地形ファイルは公開しない。GPU版は各 `.cu` 冒頭のnvccコマンドを使う。

```sh
T=$(mktemp -d)
P=tools/smo_physics
python3 -m tools.smo_physics.kfr_scene "$T/k.bin"
python3 -m tools.smo_physics.dss_scene "$T/d.bin"
C="-x c++ -O2 -std=c++17 -ffp-contract=off -DSMO_NO_OCTREE -pthread"
g++ $C "$P/native/kfr.cu" -o "$T/kfr"
g++ $C -DSMO_GRID_WIDE=260 -DSMO_GRID_TALL=300 -DSMO_NEAR=220 "$P/native/dss.cu" -o "$T/dss"
"$T/kfr" "$T/k.bin" "$P/examples/kfr.txt" ends "$T/ends" > "$T/front"
echo '5 3 2294 2793 2255 1933 1975 1371 2091 29 19 10 1 1675 790 1 1474 0' > "$T/gene"
"$T/dss" "$T/d.bin" "$T/gene" check --ends "$T/ends" > "$T/best"
python3 -m tools.smo_physics.dss_scene verify "$T/kfr" "$T/k.bin" "$T/front" "$T/dss" "$T/d.bin" "$T/ends" "$T/best" "$T/run.tsv"
```

`ends` の標準出力とバイナリは対で保存する。後半の18番目の整数はその0始まりの行番号。YをTJ+4Fで離し、投げはTJ+35〜40F、JointRootは36〜41を使う。`verify` は先頭候補の位置と速度が静止から着地まで全Fで一致したときだけ通しTSVを書く。

両方ともモードを `same` にするとCPUと実行先を比較する。計測は `search 5 64 40 2026`（秒、本数、回数、乱数）で標準エラーのF/候補とF/秒を読む。後半では末尾の `--ends "$T/ends"` を残す。`dss` の `noise` は接続時、`kfr` の `noise "$T/perturbed"` で作ったファイルを渡す `dss` の `noise "$T/perturbed"` は静止時に各軸±0.004 uずらす。32回のうち同じ入力で壁すべりと着地のFを保つ割合を出す。通しではTJのFも一致させる。


## 滝の国KFRの岩から足場までの探索

[dss.hpp](native/dss.hpp) は、岩のTJの上昇（F700）から、投げ・fs・壁すべり・壁キック・2投目・GP・Diveを経て、崖の角へ着地するまでを1本で計算する。[dss.cu](native/dss.cu) で探索し、CPUとGPUの両方でビルドできる。

1. `python3 -m tools.smo_physics.dss_scene scene.bin` で地形とF700の状態を書き出す（ゲームの地形を含むので公開しない）。
2. `dss.cu` の先頭にあるコマンドでビルドし、`./dss scene.bin genes.txt search 秒 本数 回数 乱数` で探す。
3. `dss_scene.tsv(17個の数, 壁すべりのF)` でTSVにする。

fsが成立するか、壁すべりに入るF、Dive中の激突（体の向きと壁の角度55°以内、`CollisionHitDownAngleH`）も中で判定する。yuzuで1本流し、F701〜773の位置と速度が0.0005 u以内で一致した。

## 別のTASに使う

- [設定例](examples/lost.json)の `frame` は初期観測、`end` は比較終了。計算フレームFで読むTSV行の時刻は1始まりの `F + offset`。初期状態は設定ファイルからの相対パスで `initial.csv` を与えるか、`initial` に `position` と `velocity` をXYZ配列、`facing` を+Zから+X方向の度数で与える。
- `action` は成立済みの FJ / SJ / TJ / CRJ / SpinJump / CT / Fall / CapBounce / Vault / GroundPoundJump / Dive / Still。`CapBounce` はDiveから、`Vault` はRollから帽子を踏んだジャンプ。`Still` はGround Pound開始の静止で、次のFから `Dive` を始められる。離陸直後の最初の更新しか観測できない場合は通常ジャンプに `first_tick: true` を指定できる。横方向の慣性がない前提で軸を推定する。斜面には単位法線 `normal`、初速の指定には `power` を使う。
- TSVの `ls` と `lsx`、A/Bの押し続けを読む。絶対入力は `/absStick on`、相対入力は固定の `camera_yaw` が必要。途中で別の動作に変わるときは `events` に `frame` と `action` を書く。その動作が成立するかは判定しない。CT開始時の姿勢補正 `skew` はXYZ配列で外から指定する。
- [足場の例](examples/cascade.json)の `object` はRomFSのオブジェクト名、`center` は原点XYZ、`yaw` は+Xから+Z方向の度数。キー間は線形補間。初期の支持面は `support` で指定する。固定地形は `terrain` に `stage`・`scenario`・`objects` を書く。スイッチを押すと現れる地形は、押すまで存在しないので `switched` に `{"名前": [最初のF, 最後のF]}` で書く。地形を使わない区間に限り、水平天井を `ceiling` で与えられる。着地判定で区間を終了する。

[空中制御](air.py)はfloat32の演算順、スティックの整数化、軸ごとの制限を扱う。基礎資料は[技術リファレンス](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md)の§3.8、§4、§5、§6.5。各定数はモデルの既定値であり、全バージョンのBYML実値を保証しない。
- 初期姿勢を渡す場合は `pose` に右手系の3×3行列を行優先で指定する。各列は右・上・前。SJの `last_landing` に前回着地の [vx, vz] を指定すると、着地時のジャンプ先行入力を処理し、FJ / TJを判定する。省略時は最初の着地で終了する。

## 大量の入力を試す

[search.py](search.py) の `Batch` は、同じ開始状態から多数の入力列を計算する。1本は最大12個の「何F・スティックの角度・ジャンプの長押し・始める動作」。指定した範囲の外へ出た軌道は `status` が1になり、結果は使わない。

- 三角形を先に絞り込む高速版で、結果はゲームと同じ手順の版（`octree=True`）とビット単位で一致する。動作の切り替えを含む乱数入力16,000本で不一致0。乱数の飛び方では約11%が範囲外になった。
- 同じ計算を [cuda.cu](native/cuda.cu) でGPUに載せられる。`Batch.export` と `write_programs` でファイルを作り、`nvcc -O3 -std=c++17 -fmad=false cuda.cu -o batch` でビルドする。Blackwell世代は `-gencode arch=compute_120,code=sm_120` を付け、スレッド数（4番目の引数）は65,536以上にする。書き出したファイルはゲームの地形を含むので公開しない。

## 木を通るルートの探索

[route.hpp](native/route.hpp) は失われた国のレースの最初のRoll（F2）から崖上の着地までを、Rollの向きと振り・RC・助走の向き・風のseed・木の上の3段・投げ・Dive・Cap Bounceの入力でまとめて最適化する（焼きなまし）。[route.cu](native/route.cu) はCPUとGPUの両方でビルドでき、`compare` でGPUとCPUの1Fごとの一致を確かめる。

- F2からの探索（2026-12-27）: **375F着地**。25種類の風のseedで見つかり、2種類をyuzuで確認した（[入力と実測](../../research/tree-triple/README.md)）。374F以下は出ていない。
- 候補は `./route scene.bin genes.txt noise` で選ぶ。木に入る位置を±0.004 u動かした32本のうち、同じFに着地する割合を出す。割合の低い候補はゲームで失敗した。
- `./route scene.bin genes.txt noise 128 27122026` は全候補に共通の128通りのずれを与える。末尾はずれを作る乱数のseedで、風のseedとは独立。今回の選別では、元の着地が375Fで、ずらしても77回以上375Fに着地するものを残した。これは境界への近さを調べるモデル上の試験で、yuzuでの成功率は分からない。
- `./mid scene2.bin starts.bin values.txt seeds.txt balanced 180 63360 64 2731` は着地ごとに同数の探索を割り当てる。探索本数は着地数の正の倍数にする。198本なら1回につき各320本を並列に探索し、各着地で上位48本までを次に引き継ぐ。最終的な比較には後半の所要Fを足す。通常の `search` は全体の上位を優先する。
- 葉が動き出すFは、位置から予測する近似（実測5本に合わせた）。ゲームで測った値があれば gene の最後の欄に `F − 100` で入れる。
- 375F着地から628Fでスイッチを押し、1108Fでゴールした（[16.83秒の入力](../../research/tree-triple/tt_goal_1683.tsv) / [実測](../../research/tree-triple/tt_goal_1683.csv)、yuzu 1.3.0、風のseed `599224189`）。スイッチを踏む位置はモデルで（−4327.1, 3834.3）、実測で（−4325.95, 3833.88）。
- 着地からスイッチまでの探索は [mid.cu](native/mid.cu) / [mid.hpp](native/mid.hpp)。
- F156からの探索（2026-12-27）: 52秒で約813万本（1本平均123F、毎秒約2,000万F）。**381F着地が8本**、全て風のseed 1686976496。yuzuで381F着地を確認した（[入力と実測](../../research/tree-triple/README.md)）。
- 最良の候補をそのまま流すと、壁まで約0.005 uのぎりぎりで激突した。探索の後に向きを少しずつ変え、381Fになる範囲（1.8度）の中央を選ぶこと。
- Cap Bounceの当たりは実測から求めた範囲を使う。2投目（ST）として扱われるかは計算しない。
- `nvcc` は `-Werror cross-execution-space-call` を必ず付ける。付けないと、GPU側に無い関数の呼び出しが警告だけで無視され、葉が動かないまま計算が進む。

## 空中Rollの入力整理

[find clean](find.py) は、既存の TSV から空中の Roll で不要な左スティックの変更を減らし、結果を標準出力に書く。`find search` と `find tsv` にも `--clean-roll COURSE` を付ければ、同じ処理を探索後の出力に適用できる。探索中の候補や採点は変わらない。元の TSV と出力先は分ける。

[10.18 の元入力](examples/cloud_run/goal909.tsv)から[整理済みの入力](examples/cloud_run/goal909-clean.tsv)を作る例。リポジトリのルートで、`SMO_ROMFS` を設定して実行する。

```sh
E=tools/smo_physics/examples
T=$(mktemp -d)
W="$E/cloud_run/goal909.csv"
python3 -m tools.smo_physics.find clean "$E/course_cascade_cloud_run.json" "$E/cloud_run/goal909.tsv" --end 763 --watch "$W" > "$T/a.tsv"
python3 -m tools.smo_physics.find clean "$E/course_cascade_goal909.json" "$T/a.tsv" --end 861 --watch "$W" > "$T/b.tsv"
python3 -m tools.smo_physics.find clean "$E/course_cascade_goal909.json" "$T/b.tsv" --start rock_roll --watch "$W" > "$T/clean.tsv"
cmp "$T/clean.tsv" "$E/cloud_run/goal909-clean.tsv"
```

[整理処理](roll_cleanup.py)は連続する空中 Roll の最初の F と接地 F を残す。間の左スティックを最初の値で保持する案、ニュートラルにする案の順に試す。変更回数が減るか、同数で方向の変化量が減る場合に限り再計算する。位置・速度・Facing・動作・接地・帽子の位置と状態・連投段数・スピン判定タイマーなど、再計算範囲の全 F の出力が元と一致した案だけ採用する。空中でもスピン入力の履歴は更新されるため、検証区間は次の着地や投げを含む長さにする。モデルが未対応の動作で止まった場合は出力せずに停止する。

`--watch` は元の走りの [CSV](examples/cloud_run/goal909.csv) による追加の絞り込み。連続する2Fがともに `Rolling` で、vx・vz が同じ、vy が 1.5 減った F に限定する。これだけで接地状態を断定せず、シミュレーターの接地判定も使う。`--end` はコースの F（その F を含む）。角度が小数5桁以上の `ls` は、TSV-TAS-2 の整数 X・Y がともに同じになる場合だけ小数4桁以内に短縮する。例えば `ls(0.44764)` は前後の4桁の角度で座標が変わるため保持する。

| 計算範囲 | 左スティックを変更した F 数 | 削減した変更回数 |
|---|---:|---:|
| F299〜763 | 39 | 30 |
| F804〜861 | 21 | 7 |
| F862〜909 | 21 | 10 |

[モデル上] 全944Fで左スティックの変更は304回から257回に減った。F764〜803の縁への着地はモデルの対応範囲外なので、その区間の入力は維持した。[終盤の開始状態](examples/course_cascade_goal909.json)は F803 の Dive 直前と、F861 の位置・F862 の跳ね始めの水平速度と向きからそれぞれ再構成した。区間を分けると、最後の RC と F909 の停止まで比較できる。整理後の入力はゲームでの通し再生が未確認。再現テストは `python3 -m unittest tools.smo_physics.test_roll_cleanup`。

## TSVから動作を決める共通モデル（検証中）

[sim.hpp](native/sim.hpp) は初期状態以降のスティック、ボタン、振りから動作を決める。[Cappy](native/cappy.hpp) の計算は [DSS](native/dss.hpp) と [Python版](cappy.py) も使う。旧ルートの `change` 列は読まない。コースは [滝の国](examples/course_cascade.json) と [失われた国](examples/course_lost.json) の例を参照。地形の範囲は `boxes` の各行が下限と上限のXYZ。動く足場は [replay.py](replay.py) と同じ `platforms` で指定する。葉の風、ボタンのアニメーションと暗転の区間はコース側の設定。目印を順に通り、ゴールの範囲と接地などの条件を満たしたFを評価する。

リポジトリのルートで実行する。書き出した地形は公開しない。

```sh
D=tools/smo_physics
T=$(mktemp -d)
C=$D/examples/course_cascade.json
I=research/kfr-cascade/results/rest-dss-779.tsv
make -C "$D/native" find
F="$D/native/.build/find"
python3 -m tools.smo_physics.find prepare "$C" "$I" "$T/map.bin"
"$F" "$T/map.bin" check
"$F" "$T/map.bin" trace > "$T/trace"
python3 -m tools.smo_physics.find verify "$F" "$C" "$I" "$T/map.bin"
python3 -m tools.smo_physics.find search "$F" "$T/map.bin" 12 30 7 > "$T/best.tsv"
```

### スティックの探索と計算量

[共通探索](native/find.hpp)の `search` は **`line` が既定**。引数は探索本数、1本あたりの試行回数、seed、繰り返し数（省略時1、`300s` なら秒数）。同じ入力・seed・回数で同じ順に試す。秒数を指定した場合は完了する反復数が変わる。1回ごとに動きの異なる上位64本までを次の出発点にする。実行ファイルを直接使うときは、最後にファイル名を足すと毎回の上位候補を保存できる。

- **通常の向き調整**　同じ左スティックを保持する区間をまとめて動かす。ボタン変更や `prepare` の区切りは保持の境界にしない。角度は0.1°刻みで、元の方向から左右に0.1°・0.3°・1°・3°を目安に試す。強さは固定。±3°は通常の微調整で使う探索幅で、ゲームの制約ではない。
- **着地とRollの準備**　直近に採用した軌道から、着地・地上でのRun開始、しゃがみ入力・Roll開始を検出する。該当Fとその手前4Fを対象に、進入としゃがみ・Roll開始を分けて試す。保持が長い場合もこの範囲だけを切り出せる。探索の半数（0番からの偶数番）は30試行ごとの先頭20試行で、1区間に対して45°間隔で8方向、その時点で最も良い向きの左右に15°、5°、1.7°、0.6°、0.2°、0.1°を順に試す。該当区間がなければ通常の調整に戻る。4Fと角度の配分は探索設定であり、QT Rollの成立判定ではない。
- **採用条件**　着地・Roll準備で大きく方向を変えるときはコースの `cost` が改善した場合だけ残す。通常の微調整では前後の角度差の合計を増やさず、同点なら隣と向きがそろうか角度差が減る場合に限り採用する。ニュートラル、`lsx`、カメラに対する相対入力は自動で振らない。ボタンの境界はスティックの時間配分を保って1Fずつ試す。
- **空中Roll**　直近に採用した軌道を使い、保持区間の再生中ずっと接地・壁接触のないRollで、Cappyが手元にあり、投げや次の動作の予約がない場合は角度の候補から外す。離着陸をまたぐ区間は残す。再生時は[スピンの入力履歴](native/sim.hpp)にも毎Fの値を渡す。
- **比較用の旧方式**　Pythonでは `search` の末尾に `--mode legacy`、実行ファイルでは `SMO_SEARCH_MODE=legacy` を指定する。旧方式は角度・長さ・入力の入れ替えを乱数で選び、一時的な悪化も許す。`sample` は引き続き乱数で作った入力を最初から検算する。

CPUでは変更点より前の状態を再利用する。直前の衝突判定が必要な地点は途中再開用の保存から外す。`line` では、同一ワーカー内の履歴に加え、ワーカー間でも各Fの変換後スティック・生スティック・ボタン・振りがすべて一致し不採用になる候補をキャッシュ（`SharedTrialCache`）で省く。変更した区間の後で残りの入力が同一なら、安全に再開可能な地点で状態を比較する。スピン履歴だけが異なる場合は、その後の判定タイマーと履歴の一致を検算する。同点なら不採用になる試行に限り、一致を確認した後半の物理計算を省く。`exact` では変更点までの共通前半をCPUで1回だけ再生し、安全な再開点を全レーンで共有する。CPUの並列スレッド数は環境変数 `SMO_THREADS` で指定できる（未指定時は `min(4, 論理コア数)`、`0` で全論理コア）。GPUでは64本ずつ再開点をそろえ、各反復の最後に評価結果を読み戻す。

標準エラーの `proposals` は試行数、`skipped` は入力が変わらない場合や重複により試行全体を省いた数、`frames` は実際に計算した総F数。[回帰テスト](native/test_find.cpp)は `make -C tools/smo_physics/native check-find` で実行できる。ゲームデータは不要。

#### 整数座標の総当たり

[`exact`](native/exact.hpp) は指定した1F、または同じ左スティックを保持する区間について、指定した強さの `ls` から作れる整数座標を1組ずつ評価する。たとえば、[雲のコース](examples/course_cascade_cloud_run.json)を `prepare` したファイルを `$T/cloud` とすると、次のように使う。

```bash
python3 -m tools.smo_physics.find exact "$F" "$T/cloud" 521 --angles 260 262 > "$T/arc.tsv"
python3 -m tools.smo_physics.find exact "$F" "$T/cloud" 518 --through 519 --angles 359.99 0.01 --radius 1 > "$T/hold.tsv"
python3 -m tools.smo_physics.find exact "$F" "$T/cloud" 521 > "$T/circle.tsv"
```

- Fはコースのframe番号。`--through` は終端Fを含み、その間は全Fで1組の座標を使う。ボタン・振り・区間外の入力は維持する。各Fの全組み合わせや、強さの違う入力を一度に探索する機能は含まない。
- `--angles` は0〜360°で両端を含む。開始が終了より大きければ0°をまたぎ、同値なら1方向、省略すると全周。`--radius` は0より大きく1以下。省略時は元の `ls` の強さを使う。ニュートラル・`lsx`・強さが混在する区間には明示する。`/absStick on` または `camera_yaw` が180°の入力が対象。旧版で `lsx` を含むシーンを作った場合は再度 `prepare` する。
- `ls` は各軸を `32767 × 強さ × cos(角度)` と `32767 × 強さ × sin(角度)` から0方向に切り捨てる。角度の間隔は一定にならない。[QT Rollの実測](../../research/qt-roll/README.md#f102-の入力角を二分探索)には、0.0001°刻みでも抜ける座標がある。総当たりは円周が整数の境界を通る順にXかYを1ずつ動かし、重複を除く。強さ1で全周262,132組。採用した座標は `lsx(X;Y)` で保存する。
- 標準エラーの `supported` はモデルで最後まで評価できた組数と列挙した組数を示す。同点なら元の各Fの整数座標との距離の二乗和が小さい方、さらに同点なら列挙順で決める。評価できた入力が0件ならTSVを出力せずに終了する。モデルで未対応の動きがあるので、全座標の列挙とゲームでの最速保証は区別する。

[最適化の要件と計測手順](OPTIMIZATION.md)に、共通モデルの検証条件と今回の測定値をまとめた。

#### CPUでの比較

以下は着地・Roll準備の全方向探索と `exact` の追加前の測定値。現在の `line` は[最適化の要件と計測手順](OPTIMIZATION.md)を参照。

2026-12-30にCPU 4スレッド、`-O3 -ffp-contract=off`、雲ありのビルドで各3回測った中央値。滝は[雲のコース](examples/course_cascade_cloud_run.json)と[入力](examples/cloud_run/goal909.tsv)を `prepare --end 763` で準備し、`search 128 40 7 2` で岩までを計測。Lostは[コース](examples/course_lost.json)と[入力](../../research/tree-triple/tt_goal_1683.tsv)で `search 128 20 7 2` を使った。探索は実行ファイル内の計測値、全体は地形の読み込みと上位の再検算を含む実行時間。どちらも `prepare` は含まない。

| 区間 | 方式 | 試行 / 省略 | 計算したF数 | 探索 | 全体 | 到達F |
|---|---|---:|---:|---:|---:|---:|
| 滝 | 変更前 | 記録なし | 1,147,830 | 1.276秒 | 1.732秒 | 656 |
| 滝 | `legacy` | 7,680 / 3,925 | 264,749 | 0.283秒 | 0.717秒 | 656 |
| 滝 | `line` | 10,240 / 2,340 | 634,698 | 0.610秒 | 1.038秒 | 658 |
| Lost | 変更前 | 記録なし | 2,296,503 | 1.993秒 | 2.571秒 | 1107 |
| Lost | `legacy` | 5,120 / 598 | 978,086 | 0.717秒 | 1.257秒 | 1107 |
| Lost | `line` | 5,120 / 1,201 | 1,674,786 | 1.465秒 | 2.083秒 | 1108 |

変更前と `legacy` は両区間で上位64本の出力が一致した。`line` でCPUの途中再開点の追加・初回再生の共有・不採用候補の再利用をまとめて無効にすると、同じ64本を得るのに滝は2.146秒、Lostは4.308秒かかった。探索方式を変えると試す入力も変わる。今回の `line` は旧方式より到達がそれぞれ2F・1F遅かった。いずれもモデル上の区間比較で、実機の記録やT4での性能は未確認。

### 探索結果の照合

評価はゴールのFを第一にし、同じFの中では、着く1F前の目標への近さと、途中の目印に着いた早さで差をつける。出力の `cost` にはこの差が入るので、Fそのものは標準エラーの `F…` を見る。最良の候補と残りの候補は、最初からCPUで計算し直して同じ結果になったものだけを出力する。`stage` が分母に達したときだけゴール成立。GPU版は `nvcc -O3 -std=c++17 -fmad=false -Werror cross-execution-space-call "$D/native/find.cu" -o "$T/gpu"` でビルドし、`"$T/gpu" "$T/map.bin" same` で各Fの位置と速度をCPUと比較する。計算を速くするときは、変更前後（またはCPUとGPU）で `"$F" "$T/map.bin" sample 4000 4 9` を流し、出力を `diff` で比べる。元の入力に4か所の変更を加えた4,000本を、途中で失敗するものも含めて最初から計算し、終了F・理由・全Fの位置と速度のハッシュを1行ずつ出す。

旧方式のT4計測（2026-12-28）では、`sample 4096 4 77` の全行がCPUと一致した（滝の国、失われた国とも違い0行）。`search 256 10 5` の最良の出力も両コースで一致。GPUの探索は、64本ごとに再開点を共有し、1回の起動で全員が候補を1つずつ計算する。候補ごとにばらばらに進めると、同じ本数で約4分の1の速さになる。三角形の並びの圧縮、帽子の当たりの木構造、動かない部品の省略を入れた版（2026-12-28）は、`search` で滝の国 2,048本が毎秒254万F、16,384本が438万F、失われた国 2,048本が272万F。前の版と `sample` 4,096本ずつの全行、`search 2048 6 5` の全出力が一致した。準備した一覧は丸めの余裕を固定の幅で取っているので、座標が262,144を超える地形は読み込みで断る。

上のCPU用ビルドは雲に対応している。手動でビルドする場合、雲のあるコースには `-DSMO_CLOUDS=3` を付ける。雲の状態と、接触を記録する枠をゲームと同じ大きさ（64・32）で持つ。付けないビルドは雲のあるコースを受け付けない。雲ありのビルドで雲のないコースを探しても、T4で遅くなるのは1〜2%だった（毎秒439万F → 433万F）。

`SMO_FIRST=F` はFより前の入力を固定する。たとえば `SMO_FIRST=521` ならF520までは元の入力を再生する。`line` の着地・Roll準備と `exact` は長い保持の途中でもF521から変更できる。`legacy` と `sample` ではF520〜521が同じ区間なら両方固定される。こちらでF521から必ず区切るには `prepare --longest 1` を使う。`exact` で指定した区間が `SMO_FIRST` より前から始まるか `SMO_LAST` を超える場合はエラーになる。

`SMO_LAST=F` を付けると、候補をF番目で打ち切る。目標に届かない段階で「そのFでどこまで近づいたか」を比べるときに使う。Playerの大きさが変わったら `prepare` で場面（`.bin`）を作り直す（`bad scene` で止まる）。 `-DSMO_MARGIN=3.f` を付けると、踏みつけの範囲の端から3u以内のCBを捨てる（端の0.3u内側のCBがゲームで出なかったため）。

[雲ルートのF765着地](../../research/kfr-cascade/cloud/README.md)は、`test_cloud_run` で静止したF298から接地までの467Fを照合する。次の入力で `dive landing on edge or slope` を返すため、[Sideflip](examples/cloud_run/platform765.tsv)・[Backflip](examples/cloud_run/platform765-backflip.tsv)の分岐はゲームで再生した。`test_cascade_platform_jumps` は両入力が着地まで共通であること、分岐の操作、[yuzuで記録した初速と上昇量](examples/cloud_run/platform765-jumps.csv)を検査する。

[ゴールまでのコース設定](examples/course_cascade_goal.json)は、[10.24の走](examples/cloud_run/goal912.tsv)のDive直前（F805）の実測から始まり、着地・Roll・ゴール判定（水平290u）まで計算する。`test_cascade_goal` は停止がF912になることと、位置の差が3.1u以内であることを検査する。

**2026-12-29の修正**（滝の国の雲ルートをyuzuで再生して見つけた。記録は [cloud_run](examples/cloud_run)、照合は `test_cloud_run`）:

- 地上の帽子投げは16F目から走りと同じ移動制御になる（速度が顔の向きに揃い、横の成分は残らない）。この間だけ、曲がる強さ×20度、体が進行方向を軸に傾き、坂との当たりが変わる。姿勢を直接記録して一致を確認した。
- 走りからしゃがみに変わるFは、もう転がりの小さい形で当たりを見る。しゃがみ中は斜面に沿った顔の向きに対して横向きのスティック成分に不感帯0.1を適用し、残りの0.9を0〜1に引き伸ばすと、転がり直し前の速度が合う。
- Wall Slideの最終Fに天井との接触が残っていると、壁キックで上昇初速を消し、重力でvY=−0.95になるとした。[F766着地の成功例と、張り出しの下で失敗する例](../../research/kfr-cascade/cloud/README.md)で照合した。
- 転がりは、始まりと加速の直後の7Fは投げ（RC）に移れない。
- 空中で帽子が手元にないときの片手の横・縦振りは、帽子を呼び戻す入力として扱う。10F以内に帽子が戻り、覚えた振りが投げに変わる場合は未確認なので打ち切る（[F764着地](examples/cloud_run/goal910.tsv)のF658で照合）。
- 減速中か静止中の帽子は、振ると32で9F飛んでから戻る（`Append`）。向きは振りの縦横の強い方の軸（同じなら縦）で、スティックが倒れていれば進行方向も足す。地面に当たっても終わらない。上振りと左右の振りで、帽子の位置の記録と照合した（戻りの経路には最大で約80u、回収には約1Fの差が残る）。

- 帽子が戻ってから10F以内に地上から跳ぶと、段に関係なくCRJ（上昇22）。未対応なので打ち切る。
- 着地した最初のFのRunはしゃがみに移るだけで、そのFのY/XはRollでなく帽子投げになる。QT Rollは着地の次のFにZL、その次のFにX。
- 転がり中のY/Xは振りより1F早く効き、段は2まで。前の入力から40F、前の段つきから60F空いていないと段なし。
- 何Fも続けた振りは、最後のFの次に1回だけ効く。2F空けて振り直しても認識されず、7F空ければ認識される。間は未確認で、4F以上を有効とした。
- RCからのジャンプは、振りか2投目なら9F後、Y/Xの1投目なら14F後から。以前はどれも9F後としていた。
- 着地したFのZLではヒップドロップに入らない。先行入力のジャンプが出る。

コースの `objects` には、通り道にある物をすべて入れる。滝の国では `WaterfallWorldBreakParts003`（(8350, 1000, 550) の岩）が抜けていて、転がりが岩に押される場面を計算できなかった。`boxes` から1500以上離れた同じ物は読み込まない。

探索の候補はゲームで再生して確かめること。最初の2本はゲームで失敗し、帽子が境目で滑る動き、GP直後に踏むFとその種類、上昇中に踏んだときの減速、の誤りが見つかった。その後、AからBへの持ち替えを新しい押下と数える点も直した（[findab](examples/blind/findab.tsv)）。直した計算はどれも記録と一致する（[find778](examples/blind/find778.tsv)、[find2](examples/blind/find2.tsv)）。

失われた国では `C=$D/examples/course_lost.json` と `I=research/tree-triple/tt_goal_1683.tsv` に替える。MarioとCappyはそれぞれの位置から地形の範囲を選ぶ。いずれかの判定が範囲を外れたり、三角形のリストがあふれたりした候補は棄却する。以前の地形ファイルと入力表は `prepare` から作り直す。

[15走の照合](sim_check.py) は `python3 -m tools.smo_physics.sim_check` で実行する。表の `samples` はMarioの位置・速度を比較できたFの数。実測の欠損と、[従来の照合](route_check.py)で読み取り誤りと確認された1681のF425・F469を除く。ゴールの `capture` が有効な場合は、センサーが入った次の更新で移動後に速度を0にする。

[投げと帰還](native/cappy.hpp) は片手の振りの向きと速さからカーブを計算し、投げ方向が壁に沿って変わるとカーブを終える。通常投げの減速開始は発射から12F後、3投目は4F後。RCも1投に数え、受け取って10F以内に次の投げが始まると連続する。3投目の次は1投目に戻る。[入力判定](native/sim.hpp)は先行入力と投げ開始を区別する。投げの振りが2F以上続く入力は、投げが始まるFが分かっていないので停止する。振りの方向を保持するのは[入力形式](inputs.py)で判別できる単発の振りに限る。

### 動作ごとの対応範囲

計算できない場面に来たら、その直前のFまでの結果と理由（`reason`）を返して止まる。間違った値を返し続けることはない、というのが設計の目標で、実測と照らして確かめた範囲は下の「確認」のとおり。

| 動作 | 計算する | 理由を返して止まる |
|---|---|---|
| FJ・SJ・TJ・CRJ | 上昇と落下、着地と次のジャンプ、壁での減速、CT、GP | 投げと同時の未分類の振り、倒立したまま投げる未検証の姿勢 |
| Spin Jump・Spinpound | 直後に接地するSpinpoundまで | 投げ、振り、A / B、接地しないSpinpound |
| CT（空中の投げ） | 姿勢のずれと戻り、23F後のFall、受け付けた後のGP。早すぎるGPは無視して続ける | 途中の振り |
| GP | 25F静止、下へ45の落下、Diveへの移行 | 着地、静止中や落下中の振り、A / B |
| Dive | 着地して停止・Roll開始、壁への激突 | 崖の角や坂への着地、着地前の振り |
| Diveの激突 | スティックなしの空中の動き | 着地、何かの入力 |
| Cap Bounce・Vault | 上昇と落下、GP、投げ、壁すべり | 地面への着地 |
| Cap Catch Pop | 最初の31F | 31F以降、着地、GP、振り |
| Fall | 落下、GP、投げ、壁すべり | 着地 |
| 壁すべり・壁キック | 開始、静止、すべり、壁キック | 壁キックせずに離れた後、すべり中の投げ・GP |
| Run | 倒し続ける助走、ジャンプ | 停止、投げ、しゃがみ |
| Roll・RC | 振りでの加速、坂、RC、RCからのジャンプ | ZLを離して終わる場合、投げなしのジャンプ |
| 静止・しゃがみ | 最初のジャンプ、しゃがみからのRoll | 歩き出し、投げ |
| 全部の空中の動作 | | 天井（壁と同時に当たった場合の一部を除く）、60°より急な床 |

**崖つかまりは計算しない。** 下降中に、壁の上端が掴める高さにあれば `possible ledge grab` で止める。条件は MASTER §7.7 の「縁を調べる中心部分」のうち、壁への向き60°、縁の高さ、上面の傾き43°だけを見る。縁の上の空間と、下150以内の床は調べないので、**ゲームでは掴まない場面でも止まることがある**。実測した崖つかまりとの照合はまだしていない。

確認: 滝の国で、モデルを作るときに使っていない失敗を含む入力（激突、Cap Catch Pop、GPの落下、早すぎるGP、壁すべり）と比べ、間違った値を返した走りは0本。一部を [examples/blind](examples/blind/) と [テスト](test_physics.py)に収めた。敵、コイン、水、扉など、コース設定にない物との接触は判定しない。

確認できていない範囲もある。

- 滝の国の最初の下投げは発射位置から実測と差があり、F495の停止位置で最大約2.92 uの成分差がある。2回目のRCではF626の位置は一致し、帰還中には小さな丸め差が残る。Marioの照合は帽子の全軌道の一致を保証しない。
- 帽子が三角形の辺や角に当たったFは、押されるだけで反応しない（ゲームの記録と一致）。壁に沿って向きを変えた後の軌道には、最大約6 uのずれが残る。帰り道にもずれがある。
- Rollからの投げの着地で、水平速度に最大0.0003 u/Fのずれが出る走りがある。原因は不明で、Goalまでに位置が0.01 uほどずれる。
- 発射時の障害物、天井、未分類の振り、2P、Spin Throw、追加のHomingや敵へのReboundの開始判定は未対応。Cap Bounceを使い切っていて帽子が移動に関与しない間は、[再生結果](sim.py)の各行末に `Issue` を残してMarioだけを進める。再び帽子が必要になると停止する。
- [JointRoot](skew.py) はJump3で確認したSkewを使う。未検証の傾き、ほかの動作での倒立姿勢は停止する。通常姿勢のほかの動作では骨による変位を確認できていない。
- 地上で静止から歩き出す処理、通常の地上投げ、GroundSpinの継続、SpinPoundがすぐ接地しない場合、Dive後にそのまま歩き出す場合は、速度と姿勢の更新が未確認。Dive後は停止、しゃがみ中の方向転換、Roll開始を入力で判定する。Roll開始時のVaultが成立しない場合の継続は未対応。
