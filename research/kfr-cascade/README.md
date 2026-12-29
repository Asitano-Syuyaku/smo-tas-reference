# KFRCascade5 レース開始から fs 後の dss の足場まで

**2026-12-29 の完走**　[スタートからゴールまでの入力](../../tools/smo_physics/examples/cloud_run/goal909.tsv)を1.3.0のyuzuで再生し、**10.18**（停止F909、10.31の換算F916より7F早い）。足場着地は **F763**（10.31は換算F768）。最初のRollの振り、雲の乗り方、上の段のRCの進路、帽子の呼び戻しで稼いだ。[区間の比較と入力の理由](cloud/README.md#完走-1018足場f763着地2026-12-29)。

**2026-12-29 の更新**　[雲ルートでTTのfsからF765着地](cloud/README.md)。[Sideflip](../../tools/smo_physics/examples/cloud_run/platform765.tsv)も[Backflip](../../tools/smo_physics/examples/cloud_run/platform765-backflip.tsv)も、1.3.0のyuzuで各2回、F769にvY=31で上昇した。[足場までの実測](../../tools/smo_physics/examples/cloud_run/platform765.csv)・[着地から頂点までの比較](../../tools/smo_physics/examples/cloud_run/platform765-jumps.csv)。10.31の参考走より着地が約3F早い。完走タイムは未計測。

**2026-12-29 の到達点**　[雲ルートでTTのfsを使う入力](../../tools/smo_physics/examples/cloud_run/platform766.tsv)を1.3.0のyuzuで2回再生し、**dssの足場にF766で着地**した。10.31（1.0.0）の換算F768より約2F早い。[実測468F](../../tools/smo_physics/examples/cloud_run/platform766.csv)では岩のTJがF663、壁がF726。着地の次のF767に `Wait`、無操作のままだとF772に縁から落ちる。[区間ごとの入力・比較と失敗例](cloud/README.md)。完走タイムは未確認。

**2026-12-28 の到達点**　[共通モデル](../../tools/smo_physics/README.md)で静止状態のF298から計算し、[F772に足場に載る入力](results/find-772.tsv)をyuzuで確認した。[実測](results/find-772.csv)ではF772の状態表示は `Head`、F773に `RunH`。10.31の参考走（換算約F768）との差は約4F。完走タイムは未確認。

**2026-12-21 時点の基準**　[air133（右 DT）](results/air133-rock666-tj668.tsv) と [ru10（右 UT）](results/dec21/ru10.tsv) は F524 に上段へ接触し、F527 に QT Roll、F668 に岩で TJ 上昇。10.31 の参考走と上昇 F は同じで、F667 の踏切は 230° 方向に 58.4 u 遅れる。[入力・速度・10.31 との差と失敗候補](results/dec21/README.md) と [実測の比較表](results/dec21/checkpoints.csv) を起点にする。この比較の終点は岩のTJ。

**2026-12-28**　[共通の物理モデル](../../tools/smo_physics/README.md)で air133 の F413〜700 が全F一致した（`python3 -m tools.smo_physics.kfr_check`）。以前のモデルが外していた F475〜477 の接触と上段の縁も合う。3段Jumpfire → QT Roll の探索はこのモデルで行う。静止した開始状態からの別入力 [ab1](results/ab1.tsv) も F299〜520 が全F一致した。

### fs の成立（2026-12-28）

[実行log 1.3.0] air133 の岩のTJ（F668）から続けて fs が出た。斜め投げを295°（壁の正面）へ向けた入力で、右手（[TSV](results/fs-tt-right295.tsv)）と左手（[TSV](results/fs-tt-left295.tsv)）が各1回成功。[実測](results/fs-tt.csv)。

| 投げ | 空中CT | Cappyが止まる位置 | GP | 結果 |
|---|---:|---|---:|---|
| 斜め（右・左とも同じ） | F708 | (5379, 1806, −1345)、F710 | F711 | **F713 に Cap Bounce、vY 24** |
| Y（[TSV](results/fs-tt-y295.tsv)） | F707 | (5379, 1815, −1331)、F709 | F711 | 出ない |

跳ねたのは体（Body）が帽子に触れる経路。足で踏む経路はGP時の仰角が斜め約11°、Y約14°で、条件の20°に届かない。Body の中心から帽子までの距離は、斜めが約131 u、Yが約155 uで、触れる条件の150 u未満と成否が合う（条件は [MASTER §10.2.1](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#1021-cap-bounceの判定100-code)）。

**Cappyの計算**（[cappy.py](../../tools/smo_physics/cappy.py)）[Game code 1.3.0] [実行log 1.3.0]。上の3走と、250°へ投げた3走の計6走で、発射・停止・跳ねるかどうかの予測が全て合った。止まる位置の差は各成分0.0005 u以内。

1. TTは空中CTの3F目に発射される。発射点は、Marioの足元からSkewの残り（3F目は `0.7D`）を引き、上へ70 u。
2. 発射点の5 u後ろから投げる向きへ210 uの間に壁があると、発射されずに戻る（250°の斜め投げが失敗した理由）。
3. 壁がなければ150 u先に現れ、同じFに速さ64（連続投げの1投目は32）で動く。当たり判定は半径60 uの球（中心は10 u上）で、現れた瞬間だけ20 uに縮んでいる。計算はMarioと同じ当たり判定の処理でできる。
4. 壁の**面**に当たり、法線との角度が30°以内なら、その場で止まって `ThrowStay` になり、跳ねる判定が有効になる。30°を超えると壁沿いに向きを変える。面の辺や角に当たったFは反応せず、飛び続ける。
5. 空中CT中は跳ねないので、GPでCTを終わらせる。GPの最初のFに Body が150 u未満なら、次のFに跳ねる。

辺や角に当たる場合は位置に最大約0.5 uの差が残り、その後の動きは未対応。床・天井で投げる向きが変わる場合も未対応。

- **3投目（TT）にする:** Y を F673 に離すと帽子が F703 ごろ戻り、F707 の投げが連続扱いになって発射まで2F。F668 に離すと F696 ごろ戻り、連続の受付を過ぎて発射まで約8Fになった。
- **向き:** 250°・260°では壁に斜めに当たって滑る（Y）か、発射できずに手元へ戻った（斜め）。
- 投げる前の F704〜706 は強さ0.11のスティックで向きを回す（10.31の参考走の F689〜691 に合わせた向き）。
- 投げた瞬間に位置が飛ぶ量（Skew）は [skew.py](../../tools/smo_physics/skew.py) で計算できる。式は [MASTER §17.2](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#172-skewの位置補正とrotation-decay)。[実行log 1.3.0] 空中CTがF707・F708・F709の3通りの実測と、各成分0.001 u以内で一致。
  - 本体の計算にも組み込み、F413の転がりから、斜め投げ、fsで跳ねて壁に触れたあとのF737まで、途中の実測を入れずに1本で通した。位置と速度は、比べられた323F全てで最後の桁まで一致（[入力](results/fs-tt-right295.tsv)。左手の走りも325F全て一致）。CTだけの2走も306F・308F全て一致。GPと跳ねるFは記録から与えている。確認は `python3 -m tools.smo_physics.kfr_check`、入力は [ct708](results/ct708.tsv) と [ct710](results/ct710.tsv)。
  - TJ上昇のF668が `Jump3` アニメの1F目で、CTの1F前の骨の姿勢を使う。
  - Cappyを F696 に受け取った走り（ct708・ct710）では、F704から5Fかけて、F703で止めた姿勢から今のアニメの姿勢へ0.2ずつ補間される。F703 に受け取った走り（fs-tt）では、CTまでに補間は起きない。受け取りの8F後に始まるように見えるが [推定]、確かめたのはこの2通りだけ。
  - 投げる向きは、投げ入力の**次のF**のスティック（この例では250.4°）。

### dssの足場と、fsから足場までの動き（2026-12-28）

終点は、10.31の参考走が反転ジャンプしている足場。smo-practice-3 の「滝の国 DSS」（崖の角 (5403, 2666, −1569)）と同じ角で、参考走は (5438〜5445, 2649〜2635, −1550) に載っている。

[実測 1.0.0] 参考走（`cascade-kfr-v2-1031` の毎F記録、F は元の番号）:

| F | 動き |
|---|---|
| 693〜697 | TTのSkewが約113 u残ったままGPし、fs。Y 1905、vY 24 |
| 714〜716 | 壁すべり。直前までvYは+7で上昇中。張り出した岩に当たってvYが0に戻され、次のFで下向きになって入ったとみられる [推定] |
| 717 | 壁キック（vY 22.05、水平8.56）、Y 2183 |
| 736〜744 | 投げ（Skewなし）→ GP |
| 745 | Dive（vY 26、水平20） |
| 756〜759 | 角に着地 |
| 760 | 反転ジャンプ（vY 31） |

- **壁すべりと壁キックは計算できる**（`player.hpp` の `wallKeep`・`slideStart`・`wallJump`）。[実行log 1.3.0] [fs-wj738](results/fs-wj738.tsv) で、壁すべりに入るFから壁キックの17F後まで完全一致。Aは壁すべりに入るFに押し、2F後に壁キックになる。
- 壁すべりを壁キックせずに離れたあとの落下は、水平に最大0.5 u/Fずれる（未解決。この経路では使わない）。
- 帽子を受け取ってから10F以内でも壁すべり中は Cap Catch Pop が出ない。[持ち替えの試行](../../tools/smo_physics/examples/blind/findab.tsv)では、F735にAで壁キックし、F736にBへ替えると[Popが出た](../../tools/smo_physics/examples/blind/watch.csv)。Popは約31F続き、投げが可能になる正確なFは未確認。fsの帽子は跳ねた約21F後に戻る。
- **足場への着地に成功**（2026-12-28）。[実行log 1.3.0] 探索で見つけた2本を yuzu で流し、[F775](results/dss-775.tsv) と [F776](results/dss-776.tsv) に着地して `Wait` になった（[実測](results/dss-landing.csv)）。F701から着地までの位置と速度は、計算と0.0015 u以内で一致。参考走の着地は、こちらの番号でF769ごろ。
- 投げはF705（以前のfsより2F早い）。Skewで上に約158 uずれ、fsはY 1865から始まる。足で踏む経路で跳ねる。壁すべりは張り出しに当たって上昇中の731に始まり、733に壁キック、2投目、GP、Diveと続く。
- Cappyが壁の**面と面の境目**に当たると、計算では止まってもゲームでは滑ることがあった（2本で確認）。当初は境目から離れた候補に絞った。共通モデルでは境目を滑る処理を修正し、失敗した入力も再現できた。

### 共通の探索で見つけた着地 F776→F775→F772（2026-12-28）

[実行log 1.3.0] コース専用の条件を持たない[共通の探索](../../tools/smo_physics/README.md)に、静止からF779に着地する[入力](results/rest-dss-779.tsv)とコースの設定だけを渡し、T4で約4分（約10億F）探した。**スタートの静止（F298）からF776に着地する[入力](results/find-776.tsv)**が見つかり、yuzuで着地を確認した（[実測](results/find-776.csv)）。F299〜776の477Fで、計算との差は最大0.00025 u。

続けてF776の入力から約17億F探し、**F775の着地**も確認した（[入力](results/find-775.tsv)、[実測](results/find-775.csv)、475Fで最大0.0008 u）。

**F772の着地（2026-12-28）**　F775の入力を基に約881億Fを探索した。乱数を変えた5回のうち2回でF772が出て、[1本](results/find-772.tsv)をyuzuで確認した（[実測](results/find-772.csv)、472Fで最大0.0004 u）。この時点でゲーム確認済みの最速。F773の2本を出発点にした4回は縮まなかった。もう1つのF772は、A→Bの持ち替えの扱いが違っていて失敗した（計算は修正済み）。10.31の参考走は、同じ数え方で約F768。

それまでの候補3本はゲームで失敗した。帽子が三角形の境目で滑る動き、GPを選んだFに帽子を踏む条件と減速、2F続く振りの扱いが計算と違っていたため。前の2つは計算を直して実測と一致し、2F続く振りは計算できないものとして候補から外した。

### F773着地（2026-12-28）

[実行log 1.3.0] 正しい条件で後半をT4で探し直し（4回、約1,275万候補）、**F773着地**を2本 yuzu で確認した（[1本目](results/dss-773.tsv)、[2本目](results/dss-773b.tsv)、[実測](results/dss-773.csv)）。着地まで各76Fを照合し、位置・速度の成分差は1本目で最大0.001343、2本目で最大0.000977（小数第6位まで切り上げ）。1本目は着地後に `Wait`、2本目は `Run` の状態になる。

F775の走りと比べると、壁キック（F733）までは同じで、2投目が1〜2F、GPとDiveが2F早い。参考走の着地はF768相当で、この2本との差は約5F。岩のTJの状態を固定した探索なので、これより縮めるには前半を速くする必要がある見込み。

### 静止から足場までの通し（2026-12-28）

[実行log 1.3.0] スタートの静止（F298）から足場への着地（F779）までを、途中の実測なしで計算した [入力](results/rest-dss-779.tsv) を yuzu で流し、同じ位置に着地した（[実測](results/rest-dss-779.csv)）。初期状態のF298を含めると478F中466Fが完全一致。共通モデルの検算では初期状態を除く477F中465Fが完全一致し、残り12Fの位置・速度の成分差は最大0.000855。台本はリトライのあとから `/absStick on` で、カメラに左右されない。

この走で確認できたのは静止から着地までの経路。敵との接触や2F続く振りを含む経路には未対応の部分がある。前半と後半の探索は [smo_physicsのREADME](../../tools/smo_physics/README.md) を参照。

対象は滝の国 WaterfallWorldHomeStage、scenario 5 のノコノコレース。基準走は SMO 1.3.0 の yuzu / LunaKit。10.31 の記録だけは SMO 1.0.0 での別計測。以下は特記しない限り watch F。

| 調べたいこと | 読む資料 |
|---|---|
| 切り株手前の雲を使う回転投げ RC → TJ、岩のTJ F659、シラネで足場F784、TTのfsで足場F765からSideflip・Backflip | [Cloud boost の試走データと区間モデル](cloud/README.md) |
| 2 段＋Dive と 3 段＋QT の差、Jumpfire 位置、B 保持、岩の縁 | [10.31 の実測と進路比較](jumpfire-to-rock.md) |
| 坂で速度を保つ振り、QT 初速、空中 133° で岩に乗る条件 | [連続振りと角度の探索](roll-grid.md) |
| 右 UT の成立確認、F525 の QT が通しで遅くなる理由 | [12月21日の試走](results/dec21/README.md) |
| 上昇中に Run へ移る条件、足の支持と通常接触の差 | [1.0.0 の RE と 1.3.0 の試走](jumpfire-re.md)・[前脚の深さと t1 の誤判定](simulator/src/jumpfire-notes.md) |
| コース形状、入力だけの計算、実測から始める区間計算 | [C++ の使い方](simulator/README.md)・[検証結果](simulator/STATUS.md)・[探索の種類](simulator/SEARCH.md) |
| 初期の地形候補・g15・左岩・VC の再現 | [データ](#データ)・[VC の精度](../vector-calculator-accuracy.md)・[解析ツール](../../tools/romfs/README.md) |

## 判定と次の課題

上段の Y≈1000 への接触、Run、Squat、Rolling を別々に記録する。坂の目標は QT 後から RC 前までの水平速度が最低 28、最高 32 u/F 以上。air133 は F528〜614 に 28.159〜32.336。岩では最初の Y=1200、踏切 XZ、TJ の vY 25 初出を別々に比較する。早い QT だけでは後続のタイムを判定できない。

1. **経路**　F525 の [u1](results/dec21/u1.tsv) は F569 被ダメージ。[u1k12](results/dec21/u1k12.tsv) は初速 28.557 を保って回避したが、F579 に 23.745、岩 TJ は F680 推定。次は F518 より前の TJ 中の角度と切替も動かし、坂の進入位置と速度を比較する。
2. **モデル**　[木探索](simulator/validation/tree_search.cpp) は開始から QT までを試算できる。F475〜477 の接触や上段の縁で予測が外れるため、上位候補を yuzu で確認する。[必要な追加計測](simulator/src/jumpfire-notes.md) は前脚の通常接触と再掃引、次 F への接地の持ち越し。
3. **比較の境界**　[旧 Python 探索](../../tools/romfs/kfr.py) は SJ 直前の実測から内挿する。C++ の通し計算、実測を与えた区間計算、ゲームでの通し再生を区別する。旧試作モデルは入力だけの厳格な精度判定に未合格。共通モデルの通し計算は `python3 -m tools.smo_physics.sim_check` で照合できる。

## 最初に実行するもの

以下は保存した試走と初期の地形探索の再現手順。旧試作モデルの再現には [C++ の手順](simulator/README.md)、現在の軌道計算には[共通モデル](../../tools/smo_physics/README.md)を使う。

リポジトリのルートで Python 3.11 以降、NumPy 1.26.4、bash を使用。オフラインで動く。yuzu、GPU は不要。

```sh
python3 research/kfr-cascade/results/dec21/check.py
python3 -m unittest tools.romfs.test_cascade tools.romfs.test_kfr
d=$(mktemp -d)
python3 research/kfr-cascade/unpack.py "$d"
ls "$d"/{g15.tsv,race0.json,v19.tsv,v19.json,base8.json}
```

別送の KFRCascade5-romfs.zip を使う場合は次のとおり。ZIP 直下に StageData と ObjectData がある。検証は新しい一時ディレクトリ内で行う。

```sh
r=$(mktemp -d)
python3 -m zipfile -e KFRCascade5-romfs.zip "$r"
bash research/kfr-cascade/verify.sh "$r"
```

[検証スクリプト](verify.sh) は [地形探索](../../tools/romfs/cascade.py)、[SJ〜TJ](../../tools/romfs/kfr.py)、[試走TSV出力](../../tools/romfs/kfr_tsv.py) を実行する。[比較処理](compare_results.py) は保存済みの4表と行ごとに突き合わせる。結果は実装の回帰確認に用いる。ゲームと同じ挙動であることを示す精度試験は別途必要。

| 別送する 1.3.0 RomFS の相対パス | 使用箇所 |
|---|---|
| `StageData/WaterfallWorldHomeStageMap.szs` | BYML の scenario 5、配置・角度 |
| `ObjectData/WaterfallWorldHomeGround000.szs` | 岩と進入路の KCL |
| `ObjectData/WaterfallWorldBreakParts006.szs` | 破壊前の着地点の KCL。Y=1000 の上面が含まれる |

ZIP の SHA-256 は `8d43307f09d49ec3cd80e308f0f713d07d3b00cda51520f0c8cf6fcaebc69e65`。これは初期の地形探索用の最小構成。今後、開始地点からの全衝突を検証する際には不足する配置物や PlayerConst の実値を別途確認する。

## 目標と基準走

以下は g15 の再現・モデル検証用に残した初期の目標。岩到達の比較は [air133 と ru10](results/dec21/README.md) を使う。

- watch 518F（3.68）までの着地を優先。519F（3.70）は右 QT Roll の初速とその後の進みが良い場合に残す。520F は3.71。速度は u/F。岩の左側の目印は X=10173.074、Y=493.477、Z=2509.394。できるだけ左に着地し、QT Roll で右へ曲がって次の足場へ向かう。カメラに対する左右を world X の大小だけで決めない。
- 基準は右岩の `g15.tsv`。入力ファイルの1行目から流す。411Fまでの通常入力 `lsx`、gyro、開始操作を残す。412F の `/absStick on` 以降だけ AB。全区間に AB を掛けると初動が変わる。ゲーム内のレース開始は298F付近。watch のフレーム番号とレースタイマーを区別する。
- `race0.json` は g15 と整合する通し実測。読み込まれていたバイト列自体は未取得。ディスク上の KFRCascade5.stas と g15.stas の SHA-256 はともに `e342c28322712f69f4d54853ba6ed2bba05bdd434434091b3f391764199bdcd7`。g14 と最初に軌道が変わるのは685F。race0 の519F・525F・535Fには欠測がある。519F は v19 のログで確認する。
- 後続の制約も残す。坂加速などの理由がなければ最速振り転がり。Jumpfire 後の RCJ は FJ の B を1F、SJ は4か5F。小足場の TJ 踏切と fs の位置・角度は10.31の参考走に寄せる。fs 前の TJ は最高高度に近い位置で FJ。目標足場の目安は X=6244、Y=1200、Z=−811。参考動画・ゲーム素材は同梱しない。

| watch F | 観測または入力 |
|---|---|
| 437 / 442 | RC / FJ（B 1F） |
| 473 / 474 | SJ 入力（この岩では B 1F） / vY 21 |
| 475 / 476 | 前足の推定面 42553 / 上昇中 vY 18 |
| 477 / 478 | Run で水平26.93 / 30.41 |
| 479 / 480 | TJ 入力（B 8F） / vY 25、水平24 |
| 519 | v19 の着地 (9449.55, 1000, 1762.24)、水平24.68 |
| 522 | QT Roll 水平27.5774、進行角259.5°付近 |
| 628 / 637 / 663 / 685 | g15 の次の RC / FJ / SJ / TJ 入力。686F に vY 25 |

## QT Roll の直前旋回と最速振りの試走

ここからは過去の比較走。g15 の岩 TJ は F686、hill32a は F679、qt527-tj673 は F674。その後の [連続振りと空中角度の調整](roll-grid.md) で F668 に到達した。

[実行log 1.3.0] [通し入力 qt527-tj673](results/qt527-tj673.tsv)・[watch 実測 F479〜675](results/qt527-tj673.csv)。小足場で TJ の vY 25 が出たのは F674。g15 より12F、hill32a-tj678 より5F早い。

F478 までは hill32a と同じ。岩で TJ を F480 に延ばし B を9F保持。F479〜480 は ls(200)、F481〜504 は ls(230)、F505〜520 は ls(173)。着地直前に F521〜523 は ls(0.11;20)、F524〜525 は ls(0.11;24) を入れる。F520 から F524 まで速度方位は 259.55° → 259.54°、Facing は 276.82° → 188.33°。F524 の着地位置は (9150.47, 1000, 2008.35)。F526 に ZL + ls(133.1)、F527 に ZL + Y で水平28.72u/F、速度方位222.01°に変わる。

F528〜614 は ZL + ls(210)。最初の3回は15F間隔。4回目は坂を飛び越えて落下が続くため、F595 まで待つ。初回と4回目はそれぞれ1F早い振りも別走で比較した。

| 右振り入力 | ホップの観測 F | vY | 水平速度 u/F |
|---|---|---:|---:|
| 543 | 545 | 10.50 | 28.67 |
| 558 | 560 | 10.50 | 27.22 |
| 573 | 575 | 10.50 | 29.00 |
| 595 | 597 | 11.73 | 30.43 |

F542 に振った場合は F545 の vY が −7、F594 に振った場合は F597 が −10.97 で、どちらも跳ねない。この入力列での比較。F527〜600 の最低は27.22、最高は30.43u/F、28未満が15Fあり、坂の速度条件は未達。F600 の目標までの水平距離は1902.44u。

F615 に左振りで RC。F616 は B + ls(132.5)、F617 は ls(42.5)、F618〜672 は ls(132.5)。F624 に FJ の B を1F、F649 に SJ の B を4F。F672 に小足場に着地し、F673 から B + ls(130) を15F保持する。TJ 頂点付近の FJ、fs、完走は未検証。

## hill32a から小足場の TJ まで

[実行log 1.3.0] [通し入力 hill32a-tj678](results/hill32a-tj678.tsv) を yuzu の滝の国 scenario 5 のレース中に先頭から再生。冒頭のリトライ操作を含む。[watch 実測](results/hill32a-tj678.csv) は F600〜680 の81件。2回の再生で位置・速度・Facing・状態名の断片が全件一致した。

[hill32a](simulator/STATUS.md) の F604 までを維持し、F605〜619 に ZL + ls(140) で進入する。F620 に左振りで RC、F621 に B + ls(128.5)、F622 だけ ls(38.5)、F623〜677 は ls(128.5)。F629 に FJ の B を1F、F654 に SJ の B を4F入れる。F677 に小足場の Y=1200 に着地し、F678 から B + ls(130) を15F保持する。

| watch F | 観測 |
|---|---|
| 630 / 655 | FJ の vY 17 / SJ の vY 21 |
| 678 | (6242.01, 1200, −792.38)、Facing 218.80°。目標の目安まで水平18.73u |
| 679 | TJ の vY 25、(6227.06, 1225, −811.15)。g15 の F686 より7F早い |

短縮は TJ の上昇開始まで。F522〜600 の水平速度は最低25.81、最高29.94u/F で、28未満が37Fあり、坂の速度条件は未達。入力は F692 で終わる。TJ 頂点付近の FJ、fs、完走タイムは未検証。

## データ

[索引](index.csv) と [実測・入力一式](trials.json.gz) を [展開ツール](unpack.py) で復元する。118本の watch JSON、計27,674サンプル、134 TSV、VC の設定 XML と出力 frames 各10本、37〜42F の VC 探索表6本を収録。TSV には生成途中のものと VC 出力も含む。同名の JSON がない TSV もある。索引の input 空欄は同名入力なし。sj_input と tj_input は vY 21 / 25 の初出から1F戻した推定、roll_watch は510〜534Fで最初に Rolling 断片が出たフレーム。欠測や初動失敗に注意する。

- JSON は watch の生サンプル順。qtf はF、qtx/y/z は位置、qtu/v/w は速度、qta は Facing（+Z が0°、+X が90°）。qts は状態名の一部を little endian の8バイト整数で記録。重複Fは現行コードで最後の観測を採用。欠測をゼロで埋めない。
- [左岩の実測抜粋](results/left-rock.csv) と [B長・QT比較](../qt-roll/cascade.csv) はすぐ読める。右の成功例は base8、sj1、rc232。近接した失敗例は sj5、rc138、rcL。v1〜v19 は TJ 後の調整、g1〜g14 は後続足場までの試走。g15 は入力のみで、通し実測は前述の race0。
- [地形候補](results/finalgrid.csv) は396行、踏切と接触の両方で球の重なりを除くと41行。すべて面42556、進行角248〜251°、前足1F目。これは入力から逆算した到達保証を含まない。[計算条件](../../tools/romfs/README.md)。
- [左の結果](results/left.csv) は10本の実測踏切を結ぶ451点×角度補正161個、計72,611件で通過0。入力の全探索ではなく、左側が不可能とは結論できない。[右の結果](results/right.csv) は695行。[実測速度を使う結果](results/meas.csv) は91行、全件519F。異なる試走の成功回数ではなくモデルからの出力行数。
- 出力の weight は2本目の重み、steer は踏切速度と SJ 初速の角度差で AB 角そのものとは異なる。face / hit は面番号と推定接触F、boost は投影速度の見積もり。tj と x/y/z は TJ 入力Fと推定踏切、switch は左右の切替、land と lx/ly/lz と speed は推定着地F・座標・水平速度。speed は QT 初速ではない。

## 旧試作モデルの実装順

[現行の課題](#判定と次の課題) と、[初期の Python モデル](../../tools/romfs/kfr.py) から進んだ点を区別する。

1. **初動と RCJ**　Python 版は SJ 入力直前を実測から内挿した。C++ 版は開始から前進計算し、[カメラと入力](simulator/trace130/routes/README.md) を照合できる。F430 の速度差と F472〜473 の位置差が残る。
2. **接触の継続**　Python 版は上昇中の接地を仮定し、成功 3 本に加え失敗 3 本も拾った。C++ 版では 30 u 刻みの掃引、姿勢補間、接地支持、押し戻し後の再判定、連続接地と Run 遷移を実装した。[前脚の 20 u 境界](simulator/src/jumpfire-notes.md) は未解決。
3. **TJ**　初期の左岩探索は右岩の Run から外挿した。`--measured` は SJ 1F 目の速度、`--v19` は v19 の TJ 速度と Facing を使う。v19 自身や分岐前の同じ軌道を独立の検証例に数えない。
4. **QT Roll**　初期の TSV 生成は QT 付近が v19 固定。[平地モデル](../qt-roll/route.py) と [実測](../qt-roll/README.md) は 1.0.0 が中心。1.3.0 での弱入力・旋回・斜面の結果は [坂の試走](roll-grid.md) を参照。
5. **本番検証**　最終判定は yuzu / LunaKit の再生で行う。保存済み入力と比較し、未検証の候補で動作中のスクリプトを置き換えない。

## 実装と資料の所在

- [OdysseyDecomp 保存版](https://github.com/Asitano-Syuyaku/Lunakit-private/tree/a3c56f170dc1a642e23fc5445960f7a8618743f6/research/OdysseyDecomp) と [未マージPR 14件・作業枝2件](https://github.com/Asitano-Syuyaku/Lunakit-private/tree/a3c56f170dc1a642e23fc5445960f7a8618743f6/research/OdysseyDecomp-prs) は非公開の Lunakit にある。公開元は [本体](https://github.com/MonsterDruide1/OdysseyDecomp/tree/696db2f)、[Jump](https://github.com/MonsterDruide1/OdysseyDecomp/pull/1327)、[Collision](https://github.com/MonsterDruide1/OdysseyDecomp/pull/1404)、[Run関連](https://github.com/MonsterDruide1/OdysseyDecomp/pull/1205)、[Collider](https://github.com/MonsterDruide1/OdysseyDecomp/tree/c4e882f9c7691f13a9b1de0a63087c31a2d78125)。保存版は参照用。未マージ箇所の一致は保証されない。資料は [MASTER](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md) §13、§15.2、§20.9 と [RE手順](../re-todo.md)。
- [VC探索](vc/Sweep.java) は [公開Vector Calculator](https://github.com/xiivler/vector-calculator/tree/0fa6d00b850138378597e3ff4dccd3723caf7008) の Triple Jump で水平24・B 8F、入力角2区間を各−90°〜90°、0.5°刻みで列挙する。横移動0.1u単位で終速最大を保存。表の列は F数、角1、角2、切替F、前進、横移動、終速。展開先の pub に保存済み。[518F](vc/rank.py) と [519F](vc/rank519.py) の比較は展開先 pub を作業ディレクトリにして実行する。衝突は含まない。
- [ビルド](vc/build.sh) は上記の VC clone を引数に取り、JDK 25、Maven キャッシュの Lombok と Jakarta XML Bind API を使う。
- [試作一式](experiments/) は開発途中の補助スクリプト。オフライン解析は `unpack.py` に `--romfs "$r"` を追加し、展開先に experiments の Python と [finalgrid.csv](results/finalgrid.csv) をコピー、PYTHONPATH に tools/romfs の絶対パスを入れ、展開先で [validate.py](experiments/validate.py) を実行する。ログの探索順で重複の代表名は変わりうる。末尾の Run 延長試験は地面の支持を無視した到達距離の目安。
- **yuzuに接続する試作に注意**　[watch](experiments/qtwatch.py)、[通し計測](experiments/racewatch.py)、[連続試走](experiments/scan.py)、[復元](experiments/finalcheck.py) などはローカルの yuzu MCP 用 control / lunakit、TSV-TAS-2-GUI に依存する。再生、速度、watch、作業ファイル、yuzu の STAS を変更する。接続なしの開発は上の verify.sh だけでよい。保存先は KFR_STAS（ファイル）と KFR_SCRIPTS（親ディレクトリ）で指定する。試走時は専用のコピーで使用し、元の入力と録画を保つ。配布物には本体、MOD、認証情報、解析バイナリ、動画、RomFS は含めていない。
- [一括試走](experiments/batch_run.py) は `KFR_YUZU_SERVER` に yuzu-mcp の server.py、`KFR_TSV_TAS` に tsv-tas.py、`KFR_SCRIPTS` に SD の smo/tas/scripts を指定して使う。`python3 experiments/batch_run.py OUTDIR a.tsv b.tsv` で各走の watch を JSON に保存する。試走時は kfr_qt.stas を上書きする。[VC 連携](experiments/landingvc.py) は `KFR_VC_JAR` に vector-calculator.jar を指定する。

## TSV の生成例

上の展開先を使う。出力先は新規ファイル。候補2番の数値は [meas.csv](results/meas.csv) の2データ行目で確認できる。変換後の STAS を自動配備する処理はない。

```sh
python3 tools/romfs/kfr_tsv.py research/kfr-cascade/results/meas.csv 2 "$d" "$d/candidate2.tsv"
```

[生成処理](../../tools/romfs/kfr_tsv.py) は `measured-v19` 専用。同じ通常入力・同じボタン列の2本を使い、AB 角だけを内挿する。実測状態の内挿と入力の内挿が同じ軌道になる保証はない。生成例は TJ 479F、QT 522F 周辺までの短い試走用で、g15 の後半は含まない。
