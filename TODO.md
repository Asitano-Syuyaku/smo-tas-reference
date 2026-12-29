# TAS 総当たりツールの改善案

Cascade KFR の 10.18 を見たプレイヤーからのフィードバックを基に、[探索ツール](tools/search.md)で次に試すことをまとめた。未チェックの項目は検証または実装が残っている。まず、同じ走りを少ない入力で再現できるか確かめる。ルート変更の効果は別に測る。

## 1. Roll 中の不要なスティック操作を減らす

- [x] **空中の Roll で不要なスティック操作を減らす。** [整理ツールと再現手順](tools/smo_physics/README.md#空中rollの入力整理)を追加した。[10.18 の整理版](tools/smo_physics/examples/cloud_run/goal909-clean.tsv)は全944Fで左スティックの変更が304回から257回に減った。3区間で計算結果が整理前と一致した。
- [ ] **整理版をゲームで通し再生する。** 元の走りと毎 F の位置・速度・Facing・状態を比較し、差があれば最初の F を記録する。3投目とその後の Cap Bounce、ゴールの停止 F まで確認する。
- [ ] **結果が同じ候補では操作の少ない方を残す。** 方向を変えた回数、次に角度変化の合計で比べる。簡略化の前後で位置・速度・Facing・状態を毎 F 照合し、最初に差が出た F を表示する。後続の帽子投げとゴールまで一致する入力だけを再現用に採用する。
- [ ] **探索する F を絞る。** [Roll の計算](tools/smo_physics/native/player.hpp#L1000-L1093)と再生の両方で無影響と確認した区間は、スティック角の列挙から外す。同じ範囲を探索して、候補数・所要時間・最速 F がどう変わるか記録する。

## 2. 初速と走行ラインを一緒に比較する

- [ ] **序盤の Roll Boost に短縮の余地があるか調べる。** 振りの開始 F と間隔を変え、最初の RC（F403）での位置・速度・向き、雲からの TJ（F468）、上段着地（F520）を比較する。序盤だけ速くても雲に乗れない候補は分けて記録する。
- [ ] **上段で Pivot なし・1F・2F を比較する。** 着地前のスティックの強さと向き、しゃがむ F を振り、曲がりの浅い QT Roll と通常の Crouch Roll も試す。Pivot に入るときの減速は実測する。今の走りは次の RC までの 21F で直線より約 84u 長い。速度のほか、岩までの残距離（F612）、岩の TJ（F660）、ゴール F で順位がどう変わるかを見る。
- [ ] **2回目の Roll と RC の役割を切り分ける。** 転がり直す位置と角度を変え、坂での接地と次の Roll Boost のタイミングを比較する。RC を省く案では、3投目（Triple Throw）直後に Ground Pound を入れる早い Cap Bounce が成立するかを確認する。成立しない場合は別ルートとしてゴールまで比較する。

## 3. 入力表示と速度変化を照合できるようにする

- [ ] **入力と状態を同じ F に並べる。** スティックの角度・強さ、ボタン、振り、接地、TurnPoint、Facing、水平速度の向きと大きさ、前方・横方向の成分を表示する。記録にない値は未取得とし、シミュレーターの推定値と区別する。
- [ ] **Roll 開始と後続の Boost を別々に集計する。** 下表を回帰テストに使い、TurnPoint の有無と、[Roll 開始時に前方成分を 20 まで引き上げる処理](tools/smo_physics/native/player.hpp#L991-L997)の有無を別々に判定する。角度の比較には [Quickturn Roll Visualization](https://www.desmos.com/geometry/jp921xkloz) も使える。

### 比較基準となる 10.18 の走り

[実行log 1.3.0] yuzu での [入力 TSV](tools/smo_physics/examples/cloud_run/goal909.tsv) と [実測 CSV](tools/smo_physics/examples/cloud_run/goal909.csv)。F はログの frame 番号。水平速度は `sqrt(vx² + vz²)`、角度差は Facing と水平速度方向のなす角。

| 区間 | 水平速度（u/F） | 見分けるポイント |
|---|---|---|
| [上段着地から1回目の Roll](tools/smo_physics/examples/cloud_run/goal909.csv#L222-L226) | F520 で 30.00 → F521 で 29.88 → F522 で 33.18 | F521 の角度差は 72.25°。F522 で前方成分が 9.11 から 20.00 に上がる。記録上は Run → Squat → Rolling。 |
| [2回目の Roll](tools/smo_physics/examples/cloud_run/goal909.csv#L268-L271) | F565 で 32.44 → F566 で 32.35 → F567 で 30.78 → F568 で 31.78 | F566 の角度差は 7.27°。Roll 開始時は減速する。 |
| [その後の Roll Boost](tools/smo_physics/examples/cloud_run/goal909.csv#L289-L292) | F586 で 31.78 → F587 で 32.03 → F588 で 33.75 | 33.75 に達するのは2回目の Roll 開始から 21F 後。 |

[区間ごとの比較とゴールまでの記録](research/kfr-cascade/cloud/README.md)で、足場への着地（F763）とゴール停止（F909）まで確認できる。
