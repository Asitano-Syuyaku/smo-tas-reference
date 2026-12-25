# Tree Triple（Lost KFR）の最適化 — 引き継ぎ

2026-12-26時点。別のエージェントがここから再開できるようにまとめた。応答は日本語（[AGENTS.md](../../AGENTS.md)）。

## いまの到達点

- **393Fで着地、本物のST**（2026-12-26、[tt_393.tsv](tt_393.tsv) / [tt_393.csv](tt_393.csv)、yuzu SD `tt_s393c.stas`、seed 3444758928）。FJ 243F・SJ 250F・TJ 262F（踏切）、ST 312F、GP 329F、CB 354F、2回目のGP 376F。予測との差は最大 0.83 u。
- **訂正: 下の394Fと395Fの投げは本物のSTではない。** 394Fはユーザーが見て指摘。TJの踏切でYを離していたので、Cappyが早く戻りすぎていた。下の表からの推定では、戻ってから投げまで394Fの台本で約11F、395Fの台本で約10F空いていて、猶予（下）の外か境目。395Fの台本は推定だけで、見て確かめてはいない。

  斜め投げRC（150F）のCappyの戻り [実行log 1.3.0]（motionを先入れし、投げが出たFで測定）:

  | Yを離すF | 266 | 269 | 274 |
  |---|---|---|---|
  | STが出るF | 306 | 310 | 318 |

  上投げRCより約5F早い。STが早く出ると、スティックがまだTJの横入力のままで、帽子が進行方向に飛ばない。

- **394Fで着地**（2026-12-26、[tt_394.tsv](tt_394.tsv) / [tt_394.csv](tt_394.csv)、yuzu SD `tt_s394_263.stas`、seedは下の395Fと同じ 3444758928）。395Fの入力からFJ 243F・SJ 250Fはそのままで、TJの踏切を約40 u奥の263F（x=2572）に遅らせたもの。ST 313F、GP 331F、CB 356F、2回目のGP 376F。TJ初速は23.6。予測との差は踏切で0.05 u、着地まで最大1.28 uで、着地Fは予測どおり。
- TJの踏切を奥にするほど葉の上で減速する。同じFJ・SJ・seedのモデル計算（1条件20秒の探索）では、261〜263F踏切が394F着地、265F以降は397F以上。

- **崖上（2つの岩の間）に395Fで着地**（2026-12-26、[tt_395.tsv](tt_395.tsv) / [tt_395.csv](tt_395.csv)、yuzu SD `tt_s395b.stas`、SMO 1.3.0、Fix Leaf Wind オン、**seed 3444758928**）。モデルの探索で見つけた入力をそのまま再生したもので、395Fまで予測との差は最大0.03 u。RC 150F（斜め投げ）、木の上のFJ 243F・SJ 250F・TJ 261F（踏切F）、ST 309F、GP 327F、CB 352F、2回目のGP 377F。17.68の動画の着地（約405F相当）より約10F早い。
- **RCは斜め投げを使う**（ユーザー、同日）。この助走ではRCからFJの入力まで9Fで、上投げにするとFJ直後の161FにCap Throwが出て失敗した。斜め投げでは出ない。
- 未解決: 助走によっては、転がりからRCに移るF（急な坂）で1〜2 uずれる（`s400`）。その助走は風の開始Fも154Fではない（161F以降）。探索は、確認済みの助走（241Fで木に着く `tt_x` と同じもの）に絞っている。

- **上投げRCからの加速三段で、崖方向へ向いたまま TJ 初速 `h = 24.000072`、`vy = 25` を実測達成**（[tt_h24_cliff.tsv](tt_h24_cliff.tsv) / [tt_h24_cliff.csv](tt_h24_cliff.csv)、SMO 1.3.0、yuzu SD `tt_h24_cliff.stas`）。Fix Leaf Wind オン、seed 1。2回再生して276Fの位置・速度と葉6枚の角度が完全一致した。詳細は [加速三段の踏切・葉の位相・比較](mechanism.md)。
- **TJ空中45F（276〜320F）を Vector Calculator で最適化し、ゲーム実測と照合済み**（[tt_tj_vc.tsv](tt_tj_vc.tsv) / [tt_tj_vc.csv](tt_tj_vc.csv)、yuzu SD `tt_tj_vc.stas`、[TreeTJ.java](scripts/TreeTJ.java)）。
  - 320F（最初の Cap Throw 直前）で `(1336.545, 1959.392, 7636.427)`、水平速度 `24.334`、進行方位 `246.83°`、Facing `247.00°`。
  - 276〜320F の全45Fで VC 予測との3次元位置誤差は最大 `0.0285 u`。
  - **最初の Cap Throw 以降（Dive → CB → 2回目のDive → 崖上 `Y = 2400`）は未調整**。`tt_tj_vc.tsv` の末尾55Fは計測用の無入力。詳細は [SJのタイム比較とTJの45F](vc.md)。
- **動画とのタイム比較を確認済み**（下記「参考動画のタイム表」および [vc.md](vc.md)、レース時計は `(F − 1) / 60` 秒で対応づけ）。
  - 指定のTikTok解説動画（ID `6906475954248486146`、加速三段）と比べて、木の上の FJ（250F・4.15秒）はほぼ同時、SJ（258F・4.28秒）は約1〜5F先行、TJ（276F・4.58秒）は約9〜11F先行。[BusterDoggy の 17.68](https://youtu.be/A1ruqom09ks?t=8)（TJ 4.66〜4.70秒）と比べても TJ 時点で約5〜7F先行している。
  - **17.68・指定TikTok動画のどちらも、TJ 以降は `Cap Throw → Dive → CB → 直接2回目のDive → 崖上でRoll`**（CB直後の2回目の帽子投げはなく、戻ってきた帽子を被ってそのまま GP→Dive している）。崖上着地（Roll開始）は 17.68 が **6.73秒付近**、TikTok動画が **6.80〜6.86秒**。
- **斜め投げRC版で対岸（`Y = 2400`）到達も確認済み**（[tt_cross.tsv](tt_cross.tsv) / [tt_cross.csv](tt_cross.csv)）。452Fに `(238.32, 2400, 7267.74)` へ着地（453Fに Rolling、457Fで被弾）。ただし SJ で `h = 15.15`、TJ で `h = 12.835` に減速した走りであり、加速三段の比較用。
- **加速三段の仕組み・葉の位相を整理**（[mechanism.md](mechanism.md)）。
  - `tt_h24_cliff` で効いたのは、**SJ の蹴りで沈みきった `LeafB`（269Fに `-10.183°`）が戻り始めた先端（272Fに `-9.835°`）を走ってからの踏切**（273〜274Fの Run で `h = 24.770 → 24.649` を保ち、275F踏切）。
  - 葉の角度の最大・最小だけでは成否を決められず、最初の接地F・接地時の `vy`・次Fの足元の面・踏切直後の `h` を一組で比べる必要がある。先行入力を最速で通すほど速いとは限らない。
- **木の形と葉の更新をモデルに追加済み**。

### ユーザーの指定・方針

- VCを使うのはTJだけ。CB（STは斜め投げ）とDiveは最小限のFにする。着地は崖上の2つの岩の間。
- **RC は上投げ**（152F、両手とも加速度 `(0,3,0)`・角速度 `(-2,0,0)`）。当初の「回転投げにそろえる」方針から、斜め投げを経て上投げに変更済み。
- 木に届くまでの助走は FJ 1F、SJ 1F、TJ は木に届く最少のF数。
- カメラは動かさない。`/absStick on`、Fix Leaf Wind オン、seed 1。

## 動きの流れ

しゃがみ → `y` で転がり（加速の振り） → 上投げRC（152F） → FJ → SJ → TJ → 木の上で加速三段（FJ → SJ → `LeafB` で TJ） → TJ 空中45F（VC調整済み） → **【ここから未調整】** Cap Throw → Dive → CB →（Cap Throw →）Dive → 崖上（`Y = 2400`、`X ≈ 170〜300`、`Z ≈ 6800〜7320` 付近）に着地して Roll。

現行版（[tt_tj_vc.tsv](tt_tj_vc.tsv)）の主要F（`F = tf − 297`、転がり開始が1）:

| F（入力 / 初速） | 動き | 実測値 |
|---|---|---|
| 152F | 上投げRC | 両手 `al(0;3;0) gl(-2;0;0)` |
| 156F | 葉の風開始 | カメラ依存（他入力では154F・160Fの例あり） |
| 249F / 250F | 木の上の FJ | `ls(107)`、`h = 23.579`, `vy = 19.5`（4.15秒） |
| 257F / 258F | 木の上の SJ | `ls(227)`、`h = 24.001`, `vy = 21`（4.28秒） |
| 267F | 崖側へ向き変更 | `ls(120)`（273〜274Fに Run） |
| 275F / 276F | `LeafB` で TJ | `ls(155)`、`h = 24.000072`, `vy = 25`, `(vx, vz) = (-23.306, -5.730)`（4.58秒） |
| 276〜320F | TJ 空中45F（VC最適化） | 320F: `(1336.545, 1959.392, 7636.427)`, `h = 24.334`, Facing `247.00°` |
| 321F〜 | 未入力（55F分） | ここから Cap Throw 以降をつなぐ |

- 使う木: `(2850, 390, 8150)`。使う葉 `LeafB` はほぼ −X 方向。
- 参考: ユーザーの見本（[user_run.csv](user_run.csv)）では `(2470, 1459, 8038)` に着地（約270F）。旧241F版（[tt_x.tsv](tt_x.tsv)）は RC 150F、FJ 159F、SJ 186F、TJ 209F、木 241F。

## 参考動画のタイム表（レース時計）

動画を毎回見直さずに比較できるよう、画面のレース時計から読んだ各区切りをまとめる（30fps映像・スロー再生由来のため数Fの誤差あり。手元Fとの対応は `(F − 1) / 60` 秒）。

| 目印 | 現行版（`tt_tj_vc`） | BusterDoggy 17.68（WR） | 指定TikTok動画（`6906475954248486146`） | 備考 |
|---|---|---|---|---|
| 木の上の FJ | 250F（4.15秒） | 4.10〜4.16秒 | 4.13〜4.19秒 | 現行版は17.68とほぼ同時〜最大約3F遅れ |
| 木の上の SJ | 258F（4.28秒） | 4.23〜4.30秒 | 4.30〜4.36秒 | 現行版はTikTokより約1〜5F先行 |
| 木の上の TJ | 276F（4.58秒） | 4.66〜4.70秒 | 4.73〜4.76秒 | 現行版は17.68より約5〜7F、TikTokより約9〜11F先行 |
| Cap Throw 開始 | （321F〜未入力） | 5.50秒付近 | 5.50〜5.56秒 | 17.68は5.46秒までTJ空中、5.50秒で離脱 |
| 1回目の Dive 開始 | — | 5.66〜5.73秒 | 5.76〜5.83秒 | 17.68は5.66秒でGP煙、5.73秒でDive |
| CB（Cap Bounce） | — | 6.13〜6.16秒 | 6.20〜6.23秒 | 17.68は6.13秒で接触、6.16秒で上昇 |
| 2回目の Dive 開始 | — | 6.43〜6.46秒 | 6.50〜6.56秒 | **両動画とも2回目の帽子投げなし**（6.43秒でGP、6.46秒でDive） |
| **崖上着地 → Roll** | — | **6.73秒付近**（Roll Boost 6.76秒） | **6.80〜6.86秒** | 17.68は6.66秒まで崖縁Dive、6.73秒で接地・砂煙 |

- 17.68 の崖上着地位置は、崖上の2つの岩の間・草の三角形の右端付近。着地後はそのまま Roll Boost を挟んで奥（敵の横）へ抜ける。

## 次にやること


3. 上位を数本だけyuzuで再生して確かめる。

## TJ以降の実測（2026-12-26）


- **着地点は崖上の2つの岩の間**、`(478, 2400, 6643)` 付近（ユーザーが実演）。[tt_tj_vc.tsv](tt_tj_vc.tsv) と [vc.md](vc.md) の `(200, 2400, 7150)` は仮置きだったので、TJの向きは狙い直しになる。
- **TJ → CT → Dive → CB → Dive → 崖上の着地まで通った。** TJ 45F、CT入力321F、GP 341F、CB 366F、2回目のGP 385Fで、410Fに着地後のRunを確認（最適化前）。
- **ST（second throw）** は、上投げRCのCappyが戻ってきた直後に出す2投目。戻るFはYを1Fだけ離すFで決まる。motionは先に入れておける。

| Yを離すF | 275 | 274 | 270 | 266 | 262 | 260 | 252 |
|---|---|---|---|---|---|---|---|
| STが始まるF | 323 | 322 | 316 | 311 | 305 | 302 | 290 |

- Yを240F・230F・215Fで離すと、木の上のジャンプや着地のころの動きが変わった（例: 240Fでは276Fの `vy` が25ではなく22）。キャッチが重なったためと推定。247F・200F・185Fでは276Fまで基準と同じ。
- CTからCBまでのFは、GPまでのFで決まる。GPを早くすると早くCBになるが低くなる。ボタン投げでSpinCapの最初のFからGPまで17Fのとき、CBは42F後。
- 片手の斜め投げのmotionの直後にYを押すと、ボタン投げに上書きされる（左右どちらの振りでも軌道が同じになった）。
- **未解明**: SpinCapの最初のFが319〜320だった4本は、GPまでのFがほぼ同じでもCBにならなかった。321・323ではCBになった。

### 葉の上での押し出しの仕組み（2026-12-26に解明）


### モデルの精度（2026-12-26、確認用の写し）


- **境目の判定がある。** 幹の上に立つ248〜250Fは、足の深さがしきい値20とほぼ同じになり、触れる/触れないが座標の丸め（0.0001 u未満）で決まる。モデルでは当てられないので、枝ごとに両方計算し、最後はyuzuで確かめる。上の数字は、実測に一番合う枝を選んだ値。
- **枝はyuzuで1回流せば分かる。** 流したことのない seed 4・5・6 で、先に枝ごとの予測を出してから基準の入力を2回ずつ流した（[mktie.py](scripts/mktie.py)）。2回の結果は位置まで完全に一致し、どのseedも予測した枝の1つと一致した（いずれも「触れない」枝。249〜276Fの差は約0.3 u以内）。seed 5 は境目が無く1通り。枝は助走と風のseedで決まるので、FJを押すFが同じなら、助走とseedの組ごとに1回で足りる。
- 残るずれ: 踏み切り直後の1Fだけ約20〜30 uずれる走りが3本（seed 1の `sj=255` `sj=256` `tj=271`、速度は合う）。`sj=260`、seed 2の `sj=256`、seed 3の基準と `tj=274` も5〜9 uずれる。

### 風のseedを変えた確認用の実測（2026-12-26）


- 風だけの区間（150〜235F）の葉6枚の角度は、14本ともseedからの計算と一致した。合わないFは5つあり、4つは記録が前後のFとずれたもの。残る1つ（seed 3・`tj=274` の184F）は原因不明。
- 風の開始Fはseedによらず、上投げRCの助走では156F、`tt_x` と `tt_cross` では154Fだった。
- 木の上の基準の入力（seed 1でSJ・TJとも24.00）は、seedを変えると通用しない。seed 1と位置が分かれるのは244Fから。

| 入力 | seed 1 のSJ / TJ初速 | seed 2 | seed 3 |
|---|---|---|---|
| 基準 | 24.00 / 24.00 | 14.10 / 11.84 | 15.50 / TJなし |
| `fj=250` | 14.00 / 13.98 | 14.00 / 13.98 | 14.00 / 14.00 |
| `sj=256` | 18.10 / 16.70以上 | 14.00 / 11.79 | 14.00 / 12.59 |
| `sj=258` | 24.00 / TJなし | 21.82 / TJなし | 21.53 / TJなし |

## 葉の風

式は [MASTER §30.1.4](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#3014-lost-kingdomの木の葉の揺れtree-bobbendleaftree)。1Fごと: `vel -= 0.01*ang; if (抽選 < 0.05) vel -= 0.05; ang = 0.92*ang + vel`。

- **元のゲームでは、同じ入力でも風は毎回変わる** [実行 1.3.0]。共通の乱数を複数のスレッドが取り合うためと考えられる。
- **LunaKitの `Param Editor` → `Leaves` → `Fix Leaf Wind`**（[`987b8b4`](https://github.com/Asitano-Syuyaku/Lunakit-private/commit/987b8b4)、1.3.0と1.0.0）で固定できる。次のステージ読み込みから有効。固定対象は風のみ。
- 抽選の値（オンのとき）: `u = mix(seed + key + (count*8 + leaf) * 0x9E3779B9)`、値は `(u >> 9) / 2^23`。`key` はこの木では `0xC8AFDC84`。`mix` は [leafcmp.py](scripts/leafcmp.py) および [leaves.hpp](simulator/src/leaves.hpp) にある。ジャンプで1F止まる葉だけ抽選回数も止める。
- 木が動き出すFはカメラ依存（3500 u以内・半径1500 uの球が画面内）。**入力を変えると開始Fが変わりうる**（実測で154F・156F・160Fの例あり。現行版 `tt_h24_cliff` / `tt_tj_vc` は156F）。
- 風だけによる98%の範囲は −1.0°〜+0.2°（`LeafB` 先端で約8〜9 uの幅）。実測では SJ の蹴りによる沈み（約 −10°）の方がはるかに大きい。


滝の国KFRのモデル（[research/kfr-cascade/simulator](../kfr-cascade/simulator/README.md)）を写し、地形との接触をゲームのコード（`PlayerCollider`、`KCHitSphere`）どおりに移植し直したもの。

- [geom.hpp](simulator/src/geom.hpp): `KFRKCL2`（3×3回転行列）対応。
- [leaves.hpp](simulator/src/leaves.hpp) / [tests/leaves.cpp](simulator/tests/leaves.cpp): 6枚分の風・荷重・停止・蹴りの計算と単体試験。
- [opt.cpp](simulator/src/opt.cpp) / [step1.cpp](simulator/src/step1.cpp): 焼きなまし探索と1F誤差確認。`motion.cpp` の RC 受付（`jump_buffer && cap_buffer`）はゲーム記録合わせでコード裏付けは未確認。
- **滝の国のモデルへそのまま移さない。** カメラ相対の入力を近似しているため、あちらの通しの計算は悪化した。


## 作業の手順

### yuzu での再生・計測

- 現行の再生ファイル（yuzu SD）: `tt_tj_vc.stas`（TJ空中45Fまで）、`tt_h24_cliff.stas`（TJ踏切まで）。`yuzu_lunakit_start` で再生。
- スティックは `/absStick on`。`ls(θ)` の θ は「世界の向き − 90°」（向きは0=+Z、90=+X）。
- 記録に使うwatch（LunaKitの受け口の先頭 `B` は `yuzu_lunakit_status` の `address_hex`）: x,y,z = `B+0x2E0/2E4/2E8`、vx,vy,vz = `B+0x2EC/2F0/2F4`、ang = `B+0x2F8`（f32）、st = `B+0x31B`（u64）、tf = `B+0x1B4`（u32）、葉の角度 l0〜l5（f32）。
- 葉の角度の場所はゲームを起動し直すと変わる。木のオブジェクトは「葉の枚数6（u32）、長さ700.0（f32）」が `+0x108`、`LeafA` の付け根の座標が `+0x138`、角度の配列へのポインタが `+0x110`。
- 風の設定の場所（同じく変わる）: 潮のseed（u32、初期値4473966）の +4 が `fixLeafWind`（u8）、+8 が `leafWindSeed`（u32）。画面の `Leaves` タブからも変えられる。2026-12-26の時点で**オン、seed 1** のままにしてある。

### VC による TJ 空中入力の再計算

作業ディレクトリは `research/tree-triple/`（JDK 25、既存 VC jar を使用）。詳細は [vc.md](vc.md)。

```sh
jar="$HOME/vector-calculator/target/vector-calculator.jar"
classes=$(mktemp -d)
javac -proc:none -cp "$jar" -d "$classes" scripts/TreeTJ.java
java -Djava.awt.headless=true -cp "$classes:$jar" com.vectorcalculator.TreeTJ 45
```





## 守ること

- ユーザーが操作中でも、確認なしでゲームを使ってよい（2026-12-26）。ユーザーがお手本を見せるときは再生を止め、`/absStick` をオフに戻す。再起動は、その場で頼まれたときだけ。
- 計測（watch）をためすぎると重くなる。流し終えたら書き出して `yuzu_watch_clear`。

## ファイル

| ファイル | 内容 |
|---|---|
| [tt_tj_vc.tsv](tt_tj_vc.tsv) / [tt_tj_vc.csv](tt_tj_vc.csv) | **現行版**: 上投げRC・加速三段・TJ空中45F（VC最適化）の入力と実測照合（321F〜未入力） |
| [vc.md](vc.md) | 動画とのタイム比較（FJ/SJ/TJ・TJ以降）と VC 調整の記録 |
| [scripts/TreeTJ.java](scripts/TreeTJ.java) | [VC `ComplexVector`](https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/ComplexVector.java) を使った TJ 空中入力の探索スクリプト |
| [scripts/mkdata.py](scripts/mkdata.py) / [mktree.py](scripts/mktree.py) / [mkst.py](scripts/mkst.py) / [mkbest.py](scripts/mkbest.py) / [rdbatch.py](scripts/rdbatch.py) / [post.py](scripts/post.py) | モデル改善用の実測の台本作り・読み取りと、TJ以降の簡単な計算 |
| [tt_h24_cliff.tsv](tt_h24_cliff.tsv) / [tt_h24_cliff.csv](tt_h24_cliff.csv) | 上投げRC・崖方向へ TJ 初速 `h = 24.000072` の入力と実測（CB以降なし） |
| [tt_h24.tsv](tt_h24.tsv) / [tt_h24.csv](tt_h24.csv) | 同条件で方向違い（`vz = +9.337`）の TJ 初速 `h = 24.001` の入力と実測 |
| [mechanism.md](mechanism.md) | 加速三段の踏切・葉の位相・斜め投げ版との比較・根拠まとめ |
| [tt_cross.tsv](tt_cross.tsv) / [tt_cross.csv](tt_cross.csv) | 斜め投げRCで対岸（452F、`Y = 2400`）まで届いた比較用の入力と実測 |
| [tt_x.tsv](tt_x.tsv) / [tt_x.pred.csv](tt_x.pred.csv) | 旧241F版の入力と1Fごとの予測 |
| [optx_top40.txt](optx_top40.txt) | 旧241F版の上位40本。`点数 木に届くF FJ SJ TJ … \| パラメーター` |
| [user_run.csv](user_run.csv) | ユーザーの見本 |
| [simulator/src/geom.hpp](simulator/src/geom.hpp) / [leaves.hpp](simulator/src/leaves.hpp) | 3×3回転行列（`KFRKCL2`）と葉の毎F更新（[単体試験](simulator/tests/leaves.cpp)） |
