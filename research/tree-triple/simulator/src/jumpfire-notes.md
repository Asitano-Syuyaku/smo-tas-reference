# KFRCascade5 の接地 / Jumpfire: 判定と精度の境界

## 何を実装したか

実行側（`jumpfire.{hpp,cpp}`）はフレーム番号・試走名・軌道ログ・成否ラベルを受け取らない。前後の姿勢、開始位置、要求移動量、前回までの接地状態と、ローカルで展開したコースの KCL だけで掃引する。Normal は脚3本・体と頭、Mini は脚3本と体。静的な通常の3D地形専用。

* 1回の掃引は開始点→30u間隔→最後の順。現在姿勢と前回姿勢を補間し、ローカルの脚（高さ40、半径30、120度おき）から長さ60の矢印を下す。生の KCL prism の面・辺で交差を計算する。`depth=(1.f-arrow_fraction)*world_arrow_length` が20未満なら支持だけ、20**以上**なら通常接触。正の押し戻しの有無と床接触は別である。
* **2つの時間範囲を区別する。** `CollisionMultiShape::check` の通常/支持リストは**各刻みで**空になる。一方、`PlayerCollider::collide` の脚3枠は**フレームの頭**でリセットされ、通常結果が1本以上あった刻みでだけ、各脚の最大深さを厳密な `>` で更新する。支持だけの刻みからは何も持ち越さない。脚の平均法線は同方向を1回だけ数える（内積が負でなく、外積の3成分がすべて絶対値0.01以下なら同方向）。最大深さの床面IDと、この平均法線は同じものではない。
* 推し戻されたら残りの移動から押し込み成分を引き、押す前の位置から掃引を再開する（開始点を二重判定しない）。離れる成分なら押し量を超えて引かない。最後の刻みの押し戻しはそこで終わる。位置だけを直し、入力された速度を上書きしない。
* 中間で床に当たれば、最後が非接触でもそのフレームに接触は残る。床があれば連続回数を1つ増やし（最大100000）、無ければ0。翌フレームの着地確認は空中制御前の `dot(normalizedVelocity, normal) < 0.001`。`forceRun` はさらに下向き速度が必要。連続1回は旧法線=真上、2回以上は記録した法線を使う。
* `sweepShifted` は前回の衝突後位置と今の判定開始位置が違う場合の予備掃引（静止地形・一定スケール）も実装する。姿勢のみを与えても、外から設定された判定位置、形のスケールやリセットトリガーは復元できない。実行側は通常の掃引を呼ぶ。
* 球の押し戻しは幾何学的な近似。ゲームの prism 厚・辺/頂点の area code、部品の moving reaction、全ての wall border/filter/press の印、結果バッファが満杯のときの順番、複数の候補面が全く同じ深さの場合の順番、ARMとの演算・丸め一致は未保証。`Mesh::arrow` は最初の面を返すため、同じ脚で重なった複数の面すべてを処理するエンジンとは一般には同値でない。コースでの `iteration_limit` は正常な正解と見なさない。

### RE の根拠（動作を参照。ゲームの実装コードは同梱していない）

* [LunaKit: collide、予備掃引・結果保存](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f170dc1a642e23fc5445960f7a8618743f6/research/re/ghidra100/re100_all.c#L3086-L3157)、[moveCollide](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f170dc1a642e23fc5445960f7a8618743f6/research/re/ghidra100/re100_all.c#L3360-L3450)、[SpherePoseInterpolator](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f170dc1a642e23fc5445960f7a8618743f6/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/SpherePoseInterpolator.cpp)。
* [各刻みの支持・通常を区別](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f170dc1a642e23fc5445960f7a8618743f6/research/re/ghidra100/re100_bulk.c#L14474-L14519)、[フレーム内の脚ごとの最大深さ](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f170dc1a642e23fc5445960f7a8618743f6/research/re/ghidra100/re100_bulk.c#L42298-L42403)、[calcGroundArrowAverage・calcResultVecArrow](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f170dc1a642e23fc5445960f7a8618743f6/research/re/ghidra100/re100_all.c#L4178-L4556)。
* [rs::slerpUpFront: up の補間後に前方を組み直す](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f170dc1a642e23fc5445960f7a8618743f6/research/re/ghidra100/re100_all.c#L10689-L10756)。姿勢は水平射影したFacing角1個ではない。
* 所有者資料 `research/kfr-cascade/jumpfire-re.md` と `SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md` §20.9。上のREは1.0系、持込ログは1.3系。版別を実装するものではなく、差が原因との主張もしていない。

## どこまで再現できたか（入力だけの本判定とは別の切り分け）

次は**診断専用**。各試走の474Fの実測位置、475Fへの実測速度とFacingなどをシードするので、レース開始→QTの再現実績としては使えない。476Fの位置・速度・補正・正解ラベルは代入しない。476Fの要求速度は474/475Fの速度から等加速度で推定し、Facingも473–475Fから外挿する。スコアは予測終了後にだけ照合。`four_contact_history` はさらに469–474Fに観測した移動/位置で接触面を再計算し、その後のupを0.15で真上に戻す診断上の仮説。ソルバーの初期条件やチューニング・テーブルにはしない。

| 仮説、シード条件 | 475Fの位置誤差（6本） | 476Fの連続接地から予測した成功 | 477F判別 |
|---|---|---|---:|
| 直立、474Fから475F→476Fは自走 | 0.427–0.883u | base8, sj1, **sj5（誤）** | 4/6 |
| 直立、実測475F位置で再開 | 上と同じ（476F前に実測で位置だけリセット） | 6本すべて | 3/6 |
| 直前1回の地面の押し戻し方向をupとみなす、474Fから自走 | 1.01–2.10u | base8, sj5, rc138, rcL | 1/6 |
| 直前4回の接地姿勢をKCLから推定、474Fから自走 | **0.00496–0.01359u** | **rc232のみ** | **4/6** |
| 同じ姿勢推定、実測475F位置で再開 | 上と同じ（リセット） | 成功なし | 3/6 |

`four_contact_history/free_from_F474` の476F補正のベクトル誤差（u）：base8 0.64873、sj1 0.63643、rc232 0.00015、sj5 0.00003、rc138 0.00025、rcL 0.00003。面42553に475Fで当たること自体は6本に共通。最も位置誤差の小さい仮説でも base8・sj1 の次フレームの接触を失うため**不合格**。位置を実測に戻しても姿勢・刻み粒度・丸め方は補えない。単一の法線速度閾値や判例に依存した補正を追加しない。

再実行（実行ファイルは任意の一時ディレクトリへ）：

```sh
c++ -std=c++17 -O2 -ffp-contract=off -I src test/jumpfire_test.cpp src/jumpfire.cpp -o /tmp/kfr-contact
python3 test/test_jumpfire.py --exe /tmp/kfr-contact
python3 test/jumpfire_localize.py /tmp/kfr-contact /path/to/private_course.kclcache /path/to/unpacked/trials --grounded-seed
```

### 位置が完全一致しても姿勢で結果が変わるか

VMで、469–475Fの情報だけから推定したup付近の傾き2軸を各91点（片軸幅±0.001125、隅まで約0.092°）微小に振った。これは**既知6入力の局所感度試験**で、ルートの入力候補探索ではない。各試走で475Fの要求速度・水平Facingは固定し、474Fから475Fを掃引。実測475FのXYZと3軸すべて**binary32のビット列が同じ**ものだけを保持した。その姿勢、同じ推定速度・同じ推定Facingのまま476Fを計算。476F以降の観測をスクリプトの冒頭で捨て、正解ラベルを使っていない。

| 試走 | 同一XYZを出した姿勢の数 / 8281 | うち476Fで接地なし | うち476Fで接地あり |
|---|---:|---:|---:|
| base8 | 8 | 5 | 3 |
| sj1 | 9 | 7 | 2 |
| rc232 | 1 | 0 | 1 |
| sj5 | 5 | 4 | 1 |
| rc138 | 8 | 6 | 2 |
| rcL | 7 | 4 | 3 |

したがって**このモデルでは**、475Fの位置・速度・Facingを正確に合わせても、5本では別々の未観測姿勢が同じ記録を満たし、次の判定は両方出る。実際のゲームがランダムという意味ではない。表の割合に確率としての意味はなく、グリッドを細かくした場合の全解を数えたものでもない。通しモデルは改めて入力から正しい姿勢を出す必要がある。

```sh
python3 test/jumpfire_ambiguity.py /tmp/kfr-contact /path/to/private_course.kclcache /path/to/unpacked/trials/{base8,sj1,rc232,sj5,rc138,rcL}.json
```

## 次に必要なキャプチャ（少量でよい）

まず6本全部ではなく、結果が違うのに向きと速度が近い **base8（成功）と rc138（失敗）** で 473–477F。可能なら次に rc232 と sj5。座標の丸めが成否を変えるので、浮動小数はバイナリ32・16進bit列、または往復可能な9桁以上。下記は**関数名と値**で、1.0オフセットを1.3に流用する依頼ではない。

1. `PlayerActorHakoniwa::updateCollider`/`PlayerCollider::collide` 入口：actorの判定位置・要求速度、前回保存した衝突後位置、前回/今回の collider 姿勢行列（全3×4）と scale/radius・form・`onInvalidate` 有無。`PlayerStateJump::exeJump` の trigger 21/3（地上姿勢の置き直し/前回補間の無効化）と、`rs::slerpUpFront` 前後のup/front。
2. `moveCollide`/`findCollidePos` 各呼び出し：pre-sweepとskip-firstフラグ、前後位置・姿勢、各 `SpherePoseInterpolator` の t、move、残り変位。とくに475Fの最終採用刻みと476Fの最初の2刻み。
3. `CollisionShapeInfoArrow::calcWorldShapeInfo` と `CollisionMultiShape::callbackFromServer`：3本の脚ごとに名称、rayの原点・変位、parts/model/prism/面ID、`KCHitArrow` の生rate、深さ・margin、通常/支持への登録、他の通常の球ヒット。物理面は決め打ちしない。
4. `calcGroundArrowAverage`/`calcResultVec`：脚ごとの保持枠深さ・法線、最終選択法線、押し戻し、射影前後の残り移動、連続接地カウンタ。`rs::isOnGround` の評価直前の速度・床法線・結果。

まず (1)+(2) と前脚の (3) があれば、姿勢を代入した部品テストで過不足を分けられる。最終のレース通し検証には代入せず、同じTSVだけを与える。

## Scenario 5 の区間シード検証（SMO 1.3.0）

以下の追加モデルは **[推定]**。1.3.0 の yuzu watch と静的 KCL の照合に基づく。上記の RE で確認した判定と区別する。

* Mini は剛体回転後も脚長を 60 として深さを計算する。KCL 内積は binary32 の X+(Y+Z) 順。押し戻し長が 0.0001u 以下なら残り変位の射影を省く。脚の通常接触は引き続き深さ 20u 以上。掃引開始点のごく小さい押し戻しで残り変位を射影すると、次の刻みで脚が拾う面が変わり、Roll Boost で使う法線と翌 tick の hop に影響する。演算順と微小量の閾値は実測への適合で選んだ。c08、c17 は依然として傾いた面で踏み切り、実測の vY=10.5 を再現できない。
* Normal は前回接地時の掃引開始点だけ、床脚の深さが 20u に 0.001u 未満足りない場合も接触を保持する。連続接地 2 回以上かつ前後の front の内積が正なら、押し戻しがほぼゼロでも平均法線へのめり込みを残り変位から除く。上昇中の SJ はこの接触を次の着地判定へ渡す。段差の座標や高さによる吸着は行わない。
* 球の側方反応があり、水平補正が 5u を超えて水平速度に逆らう接地では、次の Run 更新、ジャンプ初動または着地時の水平速度を 1/4 にする。衝突 tick の記録速度は保持する。複数の壁に連続して当たる場合の減速と面選択は未確定。Run の後方入力（95°以上）は強度 0.15 未満なら neutral 扱い。Run が床を失った後に跳ぶ場合、空中制御の初期軸には Facing を使う。
* F430 の watch には姿勢と前回法線がない。直前の Roll 着地から地上制御が 2 回進んだと仮定し、位置から速度を引いた地点の床と鉛直を重み 1−0.85² と 0.85² で混ぜて up を推定する。現位置の Mini 掃引（下向き 2u）から接触だけを得る。この初期化は同じ進入条件の探索用。F527 のシード検証とは独立で、通しの精度保証はない。

シミュレータのディレクトリで `make` 後に `python3 validation/compare_sections.py` を実行する。実測の欠測は補間せず比較から除く。jfv1 の F430 は欠測のため、そこまでの TSV が同じ他の走行で実測値が一意のときだけ共有する。後半は実測 F527 と一致する高精度シードを seeds.txt から選ぶ。比較処理はシミュレーション外で行う。

任意の同条件の TSV を評価する場合は次のように実行できる。標準入力は F430 の `x y z vx vy vz facing` の 7 値。出力の Jump は状態遷移、上昇初速は次の tick。landed は下降中の初回床接触、jumpfire は上昇中の SJ からの連続接地による Run 遷移を示す。

```sh
c++ -O2 -std=c++20 -ffp-contract=off -Isrc validation/front_half.cpp .build/obj/{input,motion,jumpfire}.o -o validation/front_half
validation/front_half .build/course.kclcache INPUT.tsv < SEED.txt
```

### t1 と air133tj667 の F477（1.3.0、未解決）

F430 実測シードでは t1 は F477 で Jump のままだが、TSV の通し再生では Run になる。通しでは既に F443 で t1 の Z 誤差が +0.0234u から +0.2468u に増え、F444 の vY 誤差は +0.9212u/F。以下は **シミュレータ内の診断値**。ゲーム側の脚の観測値ではない。

| 通し再生 | F475 前脚の深さ（30u 刻み → 再掃引終点） | F476 開始時の前脚の生深さ | F476 の Y 補正（sim / 実測差分から推定） |
|---|---:|---:|---:|
| t1 | 27.720697 → 20.006374 | 20.000864 | +0.06421 / −0.00003 |
| air133tj667 | 28.651972 → 20.006598 | 20.000135 | +0.46954 / +0.47003 |

どちらも F476 開始時に前脚が面 42553 で通常接触し、法線への残り移動の射影が起きる。球ヒットはなく、その後の脚は支持だけ。F477 はこの接触と空中制御前の速度から着地する。両方とも 20u 以上なので、推定の 0.001u の許容幅を外しても通しの誤判定は消えない。逆に F430 シードの base は深さ 19.999809u でこの許容幅に依存する。

F475 の XYZ と水平 Facing を実測に置き換え、up だけ通しの推定値を残して前脚を再計算すると t1 19.99609u、base 19.99851u で両方とも支持のみ。別の切り分けとして t1 の通しで F476 開始点の接触だけを無視すると Jump が続き、F490 の位置誤差は 186.915u から 0.387u になる（F486 は欠測）。これは原因箇所の診断に限る。実行側の分岐・閾値は変更していない。

次はこの2本で F475 の 30u 刻みと再掃引終点、F476 の開始点・後続刻みを binary32 で比較する。上記キャプチャ項目 (1)–(3) のうち前後の判定姿勢・位置、要求変位、予備掃引と開始点スキップ、補間 t、前脚の原点・変位・面・rate・深さ・通常/支持区分、押し戻し前後の位置と残り変位を優先する。F476 終了時の床法線・連続接地数と F477 空中制御前の速度・isOnGround も記録する。開始点が検査されるか、脚が通常接触するか、接触が着地判定まで残るかを分ける。
