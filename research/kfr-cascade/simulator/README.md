# KFRCascade5 軽量物理シミュレーター（試作）

**入力だけの厳格ゲートは未合格。** g15・v16・v17 での QT 区間の合格範囲、および通し計算とゲームの差は [検証結果](STATUS.md) を参照。

成果・最短の実行手順・残件は [実装と検証の引き継ぎ](STATUS.md) にまとめている。

滝の国 WaterfallWorldHomeStage scenario 5 専用の CPU シミュレーター。
**近似モデルであり、実機と同じ結果を保証しない。** リプレイ入力から順方向に状態を計算する。
通常の replay と [木探索](SEARCH.md#開始から-qt-roll-までの木探索) は実測座標を入力に取らない。[実測 F527 からの坂の区間計算](../roll-grid.md#区間モデル) は別の診断。
ビルドには RomFS、KCL キャッシュ、実測ログ、元の TSV を同梱しない。ROM資産と元の入力一式は手元で用意する。リポジトリの [計測資料](trace130/README.md) は検証用で、予測器の入力ではない。

## Linux

C++20 コンパイラ (GCC 14 で検証)、make、Python 3.11+。実機、エミュレーター、GPU は不要。
以下の `ROMFS`、`HANDOFF` は手元に展開したユーザー提供 ZIP の場所。RomFS のルートには `StageData/` と
`ObjectData/` が必要。データは展開先でのみ使い、生成キャッシュも共有しない。

```sh
make
mkdir -p .build
python3 src/geometry_export.py "$ROMFS" .build/course.kclcache \
  --romfs-tools "$HANDOFF/tools/romfs"
python3 "$HANDOFF/research/kfr-cascade/unpack.py" .build/trials
./kfr_sim replay --mesh .build/course.kclcache --tsv .build/trials/g15.tsv --out .build/g15.csv
python3 validation/compare_trace.py --trace .build/g15.csv --watch .build/trials/race0.json
python3 validation/compare_trace.py --watch .build/trials/v19.json --qt-seed
./kfr_sim bench --mesh .build/course.kclcache --tsv .build/trials/g15.tsv --repeat 100
```

`replay` の既定出力は watch 規約の F298–538（TSV が短ければ末尾まで）。`--end` で短区間専用の
デバッグも可能。`--profile` は固定初期条件の実験用で、数値5個（開始位置 x y z、Facing、
通常入力のカメラ上方向）を1行に書く。試走別の観測座標・速度は渡さない。
`batch` は入力TSVパス・タブ・出力CSVパスを標準入力で受け取り、同じメッシュを一度だけ読み込む。

### フレームと出力

- TSV は1始まり。保存走は F411 まではカメラ相対の `Normal`、F412 から `Absolute`。現在の [パーサ](src/input.cpp) は F411 以前の Absolute も受け付ける。F412 以降の Absolute は必須。カメラの向きは `view_yaw` 列。
  `/absStick on` は次の入力行から適用。途中から撮ったログや異なるモードの TSV は検証に転用しない。
- 通し再生はレース開始時点のシナリオ固有座標から始める。シーンロード、カウントダウン前の
  プレイヤー操作、完全なカメラ更新・モーション認識の再実装ではない。
- 観測速度とフレーム変位は衝突補正で異なる。F476 は両者の差と床接触を照合する。
  着地は足場の初回接触、Run 遷移とは別。検証用 g15 は接触 F519、Run F520、QT Roll F522。[岩までの基準走](../results/dec21/README.md) は F524、F525、F527。
- `physical_valid` はゲーム成立を示さない。現段階の近似出力を成功として集計しない。
  どの検索結果も、採用前に別途ゲームで再生・確認する。

### 根拠

[依頼元](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/tree/036afabcb811fc282989725111620b33961c407f/research/kfr-cascade) の
README、jumpfire-re、tools/romfs/cascade.py、tools/romfs/kfr.py、research/qt-roll/README と添付を参照。
元の model は主に実測 SJ 状態からの部分試算。この実装とは入出力の境界が異なる。
KCL は静的 Ground000 と BreakParts006 のみ。アクターやコース状態変更、バージョン違いは対象外。
接地処理は OdysseyDecomp/LunaKit の照合資料を参照するが、実ゲームの数値・分岐の同一性はまだ未確認。

検証の実行結果と残件: [VALIDATION.md](VALIDATION.md)。追加計測: [TRACE_CAPTURE.md](TRACE_CAPTURE.md)。評価方法: [SEARCH.md](SEARCH.md)。
