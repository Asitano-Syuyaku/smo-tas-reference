# 滝の国 KFR・切り株手前の Cloud boost

2026-12-27。WaterfallWorldHomeStage scenario 5 の `CapAppearTargetStepA` obj1819（10394.47, 600, 3323.40）。転がり → 回転投げ RC → FJ → SJ → 雲から TJ で、CB・Dive を使わず Y=1000 の上段を狙う。**雲から TJ は実測できた。Cloud boost による速度の増加と上段着地は未確認。** 速度の増加は、雲の国では確認できた（2026-12-29、TJの横速度42.4。[詳細](../../../tools/smo_physics/README.md)）。滝の国では未確認。

## RCを2回挟んでTTのfsで足場F772（2026-12-29）

[実行log 1.3.0] [足場に載る入力](../../../tools/smo_physics/examples/cloud_run/platform772.tsv)をyuzuで再生し、F299〜772の位置と速度が共通モデルと0.01以内で一致した。**10.31（F768）より4F遅く、find-772と同じ、シラネ経由（F784）より12F早い。** 着地後の入力は無く、そのままだとF779に縁から落ちる。

| 区間 | F |
|---|---|
| 雲からTJ → 上の段に着地 → QT Roll | F469 → F521 → F523 |
| RC①（1投目、左上へ斜め投げ） → 転がり直し | F545 → F566 |
| 転がり中の振りで帽子を呼び戻す → 回収 | 回収 F604 |
| RC②（2投目） → 岩のTJ | F609 → F664 |
| fs（3投目 = TT） → CB → 足場 | F701 → F706 → F772 |

- RC①の帽子を10F以内の間隔でRC②とfsへつなぐので、fsが3投目になり、CBの高さがY1896〜1905まで上がる。
- 帽子は何もしないと投げてから約60F戻らない。減速中か静止中に振ると、振った向きへ300u動いてから戻る。横だけの振り（`ar(3;3;0)` `gr(0;0;0;0;±3;0)`）で帽子をMarioの進む側へ寄せると早く戻り、次のFのスティックをニュートラルにすると進行方向の成分が混ざらずさらに早い。F545〜547に投げ、転がり直した直後に左へ振ると、回収はF605 → F586。
- 早く戻しすぎると、10F以内にRC②を出せず連続が切れる。転がりを加速する振りと呼び戻しの振りは同じ1回で兼ねられる。
- 足場の縁は、ダイブの向きが約245°ならそのまま載り、約240°だと弾かれた。

## 岩のTJ F659と足場F784までの通し入力（2026-12-29）

[実行log 1.3.0] レース開始の静止から岩のTJまで、[F659で踏み切る入力](../../../tools/smo_physics/examples/cloud_run/rock659.tsv)をyuzuで再生し、F299〜669の位置と速度が共通モデルと0.01以内で一致した。[参考走の踏切位置に合わせた入力](../../../tools/smo_physics/examples/cloud_run/rock665.tsv)（F665、F299〜697が一致）も同様。今の最速（[find-772](../results/find-772.tsv)）と10.31の参考走はどちらもF668。

| 区間 | rock659 | find-772 |
|---|---|---|
| RC | F403 | F438 |
| 雲に命中 → 雲の上からTJ | F460 → F469（水平33.3） | 雲なし。TJ F481（24.0） |
| 上の段に着地 | F521（水平30.0） | F525（24.0） |
| QT Roll | F523（33.1） | F527（28.7） |
| 岩のTJ | F659 | F668 |

- QT Rollは、着地直前の弱いスティックで顔を進行方向の横に向けて入ると、速度30の着地から33になる。顔が前向きのままだと普通のしゃがみ転がりで28.4に落ちる。
- 岩へのRCJは FJ のB 1F、SJ のB 4〜5F。上昇中に岩の角へ触れただけの接触ではTJを打てない。
- 参考走の軌道上の同じ場所で比べた先行は、rock659が約5.4F、rock665が約2.7F。rock659の踏切は参考走より右・手前で、進行角も約10°違う。

**足場まではF784（10.31はF768、find-772はF772）**　[実行log 1.3.0] [足場に載る入力](../../../tools/smo_physics/examples/cloud_run/platform784.tsv)をyuzuで再生し、F299〜784が共通モデルと0.03以内で一致した。岩のTJで9F先行していても、足場では10.31より16F、find-772より12F遅い。

- 雲に投げた帽子が空中で戻って連続が切れ、TTのfsが使えない。TJの頂点で投げる1投目または2投目のfsは、CBの高さが約1815〜1828で、find-772の1905より80〜90u低い。約15分の探索では足場に載らなかった。
- 代わりに、投げ → GP → Dive → 壁で止まった帽子へのCB（シラネ）なら載る。F696に斜め振り、F705にDive、F708にCB（Y1915、vY 21）。CB後の頂点は約2135で、fsより高いが find-772 の約2192より約57u低い。
- 不足分は、壁ジャンプ後の投げ（F755）で空中に長くとどまって補う。find-772は投げから8FでGP、この入力は16F。これが遅れの主因。
- 投げを振りにしてCBをF714 → F710 → F708と早めても、早いぶん低くなり、着地はどれもF784だった。
- 共通モデルではF783の入力も出たが、ゲームではF730の壁スライドに入れず落ちた。モデルとの差の原因は未調査。

## 雲TJの実測再現と探索の再開点（2026-12-27）

[実行log 1.3.0] [SJ直前からの41入力の照合](../../../tools/smo_physics/README.md#滝の国の雲と-tree-triple-の照合)では、雲の出現時刻を与え、位置・速度とも1,718Fすべてが一致した。以前ずれていた雲の上縁・切り株の壁・展開直後の接触も含む。[入力と初期状態](../../../tools/smo_physics/examples/cloud_sj.json)と[実測](../../../tools/smo_physics/examples/cloud_sj.csv)を収録した。以下のF469始点の結果とは一部が重複する。

[実行log 1.3.0] yuzu で `v135` の末尾を差し替えた [switch](../../../tools/smo_physics/examples/switch.tsv) では、F470 に vY=25 で上昇を開始する。[実測CSV](../../../tools/smo_physics/examples/cascade.csv) の F470→471 で水平変位から F471 の水平速度を引くと、XZ に (+7.599, −1.472) u、長さ約7.74 u が残る。[GDB観測に基づく雲の設定](../../../tools/smo_physics/examples/cascade.json) では、この更新で scale が 0.2 から 2/7 に増える。前の雲に対するローカル位置を拡大後の座標に移してから速度を足すと位置が一致する。この変位を次のFへ持ち越す速度加算として数えると、飛距離を過大評価する。

[共通のfloat32再計算と再現手順](../../../tools/smo_physics/README.md#実測との比較) では F469 の支持状態を与え、F470–521 の位置と速度が switch・partial・brake の計156Fで一致した。throw の52Fは F486 のCT姿勢補正を実測から指定して一致。別コースの35Fを合わせた243Fの照合には、雲に乗るまでの誤差も上段着地も含まれない。

次に調べるのは **SJからF469の支持を再現できるか**。下記の m418–420 で縁の接触と踏切位置を実測に照らし、支持が成立した候補のTJを共通計算で再評価する。下記の415万通りとT4でのCPU比較は別実装の探索器による結果で、共通計算での再探索・GPU照合は未実施。

## 縁の接触とCUDAでの空中計算

[推定] 上昇中に足元が天面より20 u以上低い場合でも、足の矢印の始点（足元+40）が天面より上にあり、移動前後で支持があれば、天面まで押し上げる。下の球の中心が天面から30 u未満で水平距離が14.5 uを超える場合は、縁から球中心に向かう反応の水平成分も残す。30 uでの切り替えと速度の1/4補正は近似。実測に合わせた3走の比較で、他のステージでの精度は未検証。

| 走行 | F469 水平誤差の変更前 → 後（u） | 着地F（計算・実測一致） |
|---|---:|---:|
| m418 | 52.2 → 1.8 | 473 |
| m419 | 6.3 → 6.3 | 474 |
| m420 | 4.9 → 4.5 | 476 |

[再探索](results/rim-summary.csv) はCPUで4,151,060通り、約19.7秒、上段内0件。[最小 miss の入力](results/dynamic-best.csv) は前回と同じ。下記の旧集計は各変更時点のもの。

[空中積分](air_batch.py) は地形や角度の単位に依存しない。初期位置、軸別速度、単位軸、上限、前入力、横加速度を9行×軌道数の倍精度配列で渡す。CPU は NumPy、CUDA は CuPy で FMA の縮約を禁止。三角関数・支持・切り株・最終採点はどちらも CPU。TJ の8F目の状態を再利用し、9〜52F の44回を一括積分する。GPU 指定は [turn_grid.py](turn_grid.py) のみに適用。

```sh
python3 turn_grid.py --gpu --mesh ../simulator/.build/course.kclcache --out /tmp/turn-gpu.csv
KFR_CUDA=1 python3 -m unittest -q test_cloud
python3 air_batch.py
```


|---:|---:|---:|
| 20,480 | 15.137 | 2.189 |
| 262,147 | 232.154 | 27.659 |
| 1,048,576 | 1283.782 | 102.749 |

## 動く足場を含むSJの再計算

[足場の計算](platform_motion.py) は標準ライブラリのみで動く。別のTASでは前後フレームの `Top(center, height, half_x, half_z, yaw)` を作り、`step(previous, top, supported, p, y, v, vy, facing)` に渡す。水平位置・速度は X+iZ、yaw は +X から +Z へのラジアン、facing は水平単位ベクトル。戻り値は水平位置、足の高さ、次フレームに持ち越す支持、縁への深い接触。速度の管理は呼び出し側が行う。水平な矩形1枚に限り、並進・回転・各軸の拡縮に対応する。

[Game code 1.0.0] MASTER §20 の PlayerCollider に沿い、前回支持時に旧足場のローカル位置を新しい足場の座標へ変換する。上向きの移送成分を除いてから速度を積分する。ジャンプ時の [慣性](#物理式と未確認点) は別計算。通常姿勢の3本の足と中心から14.5 u以内の支持、半径55・高さ65の下側の球を使う。三角形の連続掃引、複数面の反応、側壁は未再現。

[推定] `--free-sj --spiral`、[CPU探索](worker.py)、[空中入力の切り替え](turn_grid.py) で有効。SJ 初速から元入力の横加速を逆算して1F目から入力を変更する。雲の拡大は `--lag 2` とした。m417・p154・p157 で位置差から速度を引いた残りが F460 で中心からの距離の1/5、F461 で1/6に近いため。足の向きの変化は毎F 0.3°ずつ加速、深く縁に当たった次Fは速度を1/4にしてから加速する近似。いずれもゲーム定数として未確認。TJ 直前の地上移動は等速近似を維持する。

[実測](watch.csv) の m417・p154・p157・p147 は SJ 開始から着地までの水平誤差0.1 u未満、高さ誤差0.5 u未満。[turnBest](results/turn-watch.csv) の F469 は水平誤差約2.9 u、雲を外す。これらは調整にも使用した走行である。深く縁に当たる m418・m419・m420 は F469 の水平誤差が順に約52、6、5 u、高さの誤差は最大約15 u残る。

下記の turn_grid.py で同じ入力範囲を再探索し、[集計](results/dynamic-summary.csv) は4,175,180通り中、上段内0件。[最小 miss](results/dynamic-best.csv) は p154、FJ・SJ とも B 1F、463.097 u、慣性0。新候補の yuzu 再生は未実施。着地・切り株の判定を通過する件数が変わるため旧集計とは母数が異なる。

## 旧モデルでのTJ 中の切り替えを含む105万通り（2026-12-27）

**上段内への投影は0件。** [集計](results/turn-summary.csv) は最初の7走を固定し、FJ は B 1F、SJ は B 1〜3F。SJ 上昇1F目からの角度30〜270°と TJ の初期角45〜195°は1°刻み。雲に乗ると予測され、TJ の最初の8Fに切り株接触がない52,622軌道について、9F目からの角度を初期角に対し ±10, ±20, …, ±100°の20通りに切り替えた。前回の一定角は件数から除外。軸と速度上限を維持し、Y=1000を下回る52F目の水平位置で比較する。初動の転がり・回転投げの変更、CB・Dive は探索外。

| SJ の B | 軌道数 | 最小 miss（u） |
|---|---:|---:|
| 1F | 503,120 | 348.725 |
| 2F | 296,740 | 859.408 |
| 3F | 252,580 | 841.718 |

[最も近い候補](results/turn-best.csv) は m417 の SJ 入力 F450、F451 から65°、F469 から195°、F477 から205°。計算上は既に展開が終わり、慣性0。[yuzu 再生](results/turn-watch.csv)では F469 の (X,Z) が予測 (10480.30,3113.93) に対し (10536.01,3127.73)。F470 で Y=592.84、vY=−7.5 のまま落下し、TJ 自体が出なかった。上昇中の雲による押し出しを省く自由飛行モデルに限った結果であり、到達不能の証明にはならない。

同じ実測 CSV の c164-472-rr は別途試した進入。p147 の RC・FJ・SJ の147°を164°、直後の57°を74°に変更し、F472 の TJ から70°。F473 に vY=25、水平23.45、F480 も水平23.57で切り株を通過した。F524 に (9189.5, 997.0, 2590.6) で上段の外を通る。7走の探索件数には含めていない。

[探索スクリプト](turn_grid.py)は NumPy と下記の地形キャッシュを使用する。CSV は最初の8Fが同じ候補ごとに最小 miss の1件を残し、そのうち上位100件を出力する。集計には全件を含む。

```sh
make
python3 turn_grid.py --mesh ../simulator/.build/course.kclcache --out /tmp/turn.csv
python3 inputs.py /tmp/turn-check --grid results/turn-best.csv
```

## 回転投げと切り株の接触を計算する（2026-12-27 追試）

[回転投げ](spiral.py)と[地形判定](contact.cpp)を使う。初回は[地形キャッシュの生成](../simulator/README.md)を済ませる。以下のコマンドはこのディレクトリで実行する。

```sh
make
mesh=../simulator/.build/course.kclcache
KFR_MESH="$mesh" python3 -m unittest -q test_cloud
python3 search.py --spiral --duration 8 --half 200 --margin 20 --mesh "$mesh" --keep-hits --reference --out /tmp/contact.csv
python3 worker.py --jobs 1 --out /tmp/cpu.csv
python3 worker.py --screen /tmp/cpu.csv --mesh "$mesh" --out /tmp/screened.csv
python3 inputs.py /tmp/candidates --grid /tmp/screened.csv --count 10
```

**実測とモデルの対応**　yuzu でリトライ後にシーンを停止し、1F ずつ進めて画面上の変化と LunaKit の F を記録。白い煙が出る時点と足場が四角く見える時点を区別した。接触そのものの時刻は未計測。小さい雲にも着地できるため、見た目だけで接地可能 F は決まらない。

| 入力 | 帽子の接触予測 hit_F | 煙が見える F の目安 | 四角い足場が見える F の目安 | TJ 入力 |
|---|---:|---:|---:|---|
| p154・m417 | 451（本体） | 454 | 459 | 472、展開後 |
| v135 | 467（尾2） | 469〜470 | 474 | 469、展開前 |
| p147（照合用） | 459（尾5） | 462 | 467 | 472、直後に失速 |

p147 の TJ 用 B を F469 に早めた試走では F469 で状態断片が `ateCapCa` となり、vY=25 の上昇には移らなかった。FJ・SJ 各 B 1F のまま、Cappy の戻りとジャンプ連鎖の成立も確認する必要がある。

- [Game code 1.0.0] [HackCap::exeThrowSpiral](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L21418-L21638) の2つの目標点と速度上限200、[easeOut](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f1/research/OdysseyDecomp/lib/al/Library/Math/MathUtil.cpp#L465-L467)、step 9 で有効になる尾5個を使う。尾は前 F のひとつ前のセンサー位置からマリオへ40 u進む。[CapAppearTarget::receiveMsg](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f1/research/re/ghidra100/re100_mapobj.c#L30765-L30801) は CapAttack 受信時に足場の出現を要求する。
- [推定] 右回転投げに限定。step 0 を RC+10、水平初期角を 90°−入力角、投げの高さを70とした。地形に沿う Cappy の姿勢・壁反応は未実装。合成半径 `--radius 220`、F462 固定時の接触から拡大計算までの遅れ `--lag 5`、初期の支持余裕を含む `--margin 20` は実測を説明する仮定で、ゲーム定数ではない。sensor 0 が本体、1〜5 が尾。SJ 中に接触しなかった軌道は除外する。分岐以後の帽子の計算には予測したマリオの位置を使う。
- [切り株の判定](contact.py) は [KFR の Mesh](../simulator/src/geom.hpp) で Ground000 に対して、TJ 踏切から8F目までマリオの高さ65・105、半径55の球を調べる。wall_tick は最初の接触、−1 は接触なし、−2 は未計算。`--mesh` を付けると接触候補を除き、`--keep-hits` で比較用に残す。接触後の押し戻し、姿勢、脚の支持は未計算。実測の初速から再計算した m417・p154 は2F目、p157 は3F目に接触し、各々その翌Fに実測水平速度が7未満へ落ちた。v 系3本は接触なし。
- F462 分岐の上記コマンドでは B 各1F の4,557件すべてで切り株接触、v135 の1,271件では接触なし。どちらも上段への投影は0件。下の旧探索値は `--spiral`・`--mesh` を使わない比較用。

### CPU 並列探索

[worker.py](worker.py) は `--free-sj` 相当、RC F417〜420 を含む7走の実測を起点とし、FJ B 1F、SJ B 1〜3F、角度1°刻み。起動時の仮定は上記と同じ。最大64プロセス。1°刻みの64並列設定では7走の進入角を427タスクに分ける。1プロセスのローカル試走は約34秒で395,922軌道。全ての範囲内候補と、同じ踏切・切り株距離25 u幅ごとに最小の miss を残す。4,375件が残り、ローカルの地形判定後は633件。上段の投影内は絞り込み前から0件。距離別に間引くので衝突なしの全件数を表す値ではない。10°刻みで1プロセスと64プロセスを比較し、4,384軌道から選んだ467件の CSV がバイト一致した。


## データ

[yuzu / LunaKit の watch](watch.csv) は10走、F390以降の1,543行。F はレースタイマーと別。今回の起動中のゲーム版は未照合。速度は u/F。位置差には押し戻しなども入るので速度欄と分ける。状態は文字列の断片。m419 F436、p157 F478、v65 F469 は欠測。重複した同値は1件にまとめた。参考動画は含めない。

| 走行 | 入力 | 観測 |
|---|---|---|
| m417〜420 | RC F417〜420、151°、FJ・SJ B 各1F | m417 で F473 に vY=25、水平23.60。F478 は1.62。m418〜420 は同じ TJ が出ない |
| p147・154・157 | m417 の投げと進入角を変更 | p154・157 は F473 に vY=25。p154 は水平23.70から F478 に1.24まで減速 |
| v135・65・95 | RC F395、FJ の B 入力11F（先行入力込み）、SJ 3F、TJ の角度だけ変更 | F470 に vY=25、最高 Y≈1150。F521 で Y≈997、いずれも上段に届かない |

[入力生成](inputs.py) は [air133](../results/air133-rock666-tj668.tsv) のリトライを含む冒頭を使用。10本とも元 TSV とバイト一致を確認した。m417 系は F426 に B を1F、F450 に B を1F、F472 から TJ 用の B 保持。F418 の Y+B+ZL は RC 操作で、FJ の保持には含めない。p154 などでは F459 にマリオの Y が約600に補正され、F460〜461 に座標差と速度がずれる。F471 の再接地までに雲が展開し切っている可能性がある。雲の scale と Cappy の実際の接触 F は未計測。

## オフライン探索

このディレクトリで Python 3 を使う。以下の duration 8F、全展開時の半幅 200 u、展開開始 F459 は感度を見る仮定。最初のコマンドはこの時刻を固定、2本目は展開の位相を総当たりする。

```sh
python3 search.py --duration 8 --half 200 --appear 459 --out /tmp/fixed.csv
python3 search.py --duration 8 --half 200 --phase-sweep --out /tmp/phases.csv
python3 search.py --duration 8 --half 200 --phase-sweep --free-sj --max-sj 3 --step 15 --min-stump 200 --top 100 --out /tmp/short.csv
python3 inputs.py /tmp/cloud-candidates --grid /tmp/short.csv --count 10
python3 inputs.py /tmp/cloud-measured
python3 -m unittest -q test_cloud
```

[区間モデル](search.py) は実測の転がり・回転投げ・FJ を固定する。通常は FJ・SJ とも B 1F の m417・p154・p157 について、上昇中の押し出し後の F462 実測から SJ の残り9Fを積分。Y=600 の接触 F471 と TJ 入力 F472 は実測に固定する。SJ 角度30〜270°、TJ 角度45〜195°を既定5°刻みで調べる。角度は absStick の ls。入力変更で接触条件も変わり得る。

- `--free-sj` は全短押し走の SJ 上昇1F目から始め、重力1.5、初速21で下降時の Y=600 通過を見積もる。固定時刻・位相探索では上昇中の押し出しを省く。`--max-sj` で B 1F から順に延長し、`--reference` のみ長押しの v135 も含める。FJ 長を連続的には探索しない。
- `--phase-sweep` は TJ 入力時点の仮の経過 F（age）を1から duration まで振る。回転投げの軌道・周期から age を決める処理は未実装。age は操作できないため、同じ入力で異なる予測が出る。TSV 書き出し時は重複を除く。`--max-delay 3` は接地後1〜3Fの踏切を比較する。地上は等速近似。3F待つ試走では旋回で Z 速度の符号が変わったため既定1F。
- ground は接地点の移動量、inertia は引き継ぐ水平速度の大きさ。speed1・speed6 は TJ 上昇1・6F目の水平速度。miss は下降時の52F目に Y=1000 の4枚の足場のうち最寄りの正方形からどれだけ外れるか（足場座標の最大成分、内側は負）。低い1枚と壁・縁・足の支持は未判定。stump_distance は TJ 最初の8Fで切り株の推定中心（10126, 3019）へ最接近した水平距離。地形を指定しない場合は切り株の衝突を計算しない。`--min-stump` は距離の下限を指定する粗い除外条件。
- 範囲内を先にし、各群で B 合計、FJ 保持、miss の順に小さいものを優先。`--top` は出力件数を制限する。固定時刻で3,844件、位相可変で11,594件の支持候補を調べ、範囲内は各0件。3本目の条件で距離制限と件数制限を外すと3,751件中9件が範囲内だが、全て切り株中心まで48〜67 uに入る。到達不能の証明にはならない。
- [照合テスト](test_cloud.py) で v 系3本の F470 実測位置・速度から F521 までを積分した水平誤差は5.9〜8.3 u。雲での加速や切り株衝突の予測精度は含まない。

## 物理式と未確認点

[Game code 1.0.0] [CapAppearMapParts::exeAppear](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f1/research/re/ghidra100/re100_mapobj.c#L30383-L30421) は Appear の最大 F と calcNerveRate から一様 scale を0.2〜1に制限する。[calcNerveRate](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f1/research/OdysseyDecomp/lib/al/Library/Nerve/NerveUtil.cpp#L98-L101) の正規化に合わせ、rate を (age−1)/(duration−1) とする。固定中心から接地点までの水平ベクトルを r とし、行列差から g = r × (次の scale / 今の scale − 1) とした。足先の代わりにマリオの水平位置を使う。TJ 踏切の支持判定では展開時の縁・地上移送を省く。

[rs::calcJumpInertia](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L10635-L10730) と [空中速度設定](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L115-L170) に従い、水平速度3以上では g に 0.7 × max(0, cos α) を掛ける。α は移動方向と g のなす角。初速上限24、軸別上限 max(v0, min(30, 14 + |inertia|))。数値は PlayerConst の既定値で RomFS の実値との一致は未確認。TJ は初速25、10F維持後に毎F 1減速。上昇中に切り株で減速すると自由飛行の予測は成立しない。

追加計測には [batch_run.py](../experiments/batch_run.py) の環境変数 `KFR_RAW_WATCH=1` で時系列も保存し、[変換](capture.py) に走行別の .raw を渡す。変換は F520 以上の単一走が対象。複数再生が混ざった記録を拒否する。batch_run は yuzu のレース中に入力を再生し claude_qt.stas を上書きするため、オフライン探索には不要。
