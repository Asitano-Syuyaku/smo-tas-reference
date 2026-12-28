# Triple Moon Clip の計算と照合

水中ステージ（`ForestWorldWaterExStage`）の TMC を計算し、yuzu で確かめるための道具。結果の説明は [research/tmc-forest.md](../../research/tmc-forest.md)。

| ファイル | 内容 |
|---|---|
| `model.py` | ジャンプの高さ、天井と壁、Moonに触れる範囲、CTのずれの表、抜けるかの判定 |
| `search_core.py` / `tas_core.py` | 止まった状態からの助走 / 元の森TASの着地から先 |
| `stand.py` / `stview.py` | 助走なし（その場でFJ）の計算と照合 |
| `gen3.py` / `gen4.py` | yuzuで試すSTASの生成（足場から / 元のTASの続き） |
| `check3.py` / `ta2view.py` / `sk.py` | watchの記録との照合 |
| `geo.py` | romfsの当たり判定から天井と壁を読む |
| [前入力の集計](results_wide.json) | 引き戻し・助走なしの探索と [集計表示](report2.py) の入力 |
| [TJ 3f](results_three.json)・[引き戻し](results_pull.json)・[助走なし](results_stand.json) | 条件別の集計 |

- `SMO_SCRIPTS` に `start-end.stas` と `lab_mas6_ctl.stas` のあるディレクトリ、`SMO_LOGS` に照合用JSONLのディレクトリを指定する。既定はどちらもカレントディレクトリ。
- `SMO_ROMFS` にRomFSのルート、`SMO_DATA` に `placement/` と `input/` の親ディレクトリを指定する。既定はそれぞれ `./romfs` と `./data`。
- ムーンを取った次の回は、ステージへの入場が2f遅れる。入場から100fたたないうちに `/tp` すると、カメラが追従せずMoonを取れない。
- 記録は4倍速（4fおき）で足りる。位置の誤差は0.6以内。
- `model.py` で値を変えたら、過去の記録との照合をやり直す。速度14を超えて入る場合は `tas_core.py` を使う。

## 森TASの着地から続ける場合

探索で、踏切Zを±1.5ずらしても同じCTで抜けると[計算した条件](tas_core.py)をまとめた。1行は2段目の入力、待ち時間、TJの長さ、スティック半径の組み合わせ。候補数は各行の引き始めとCTの組を数えたもの。ゲームで確認した本数は[実測との比較](../../research/tmc-forest.md#元の森tasの着地から続ける場合)を参照。

| TJ | 条件の行数 | 候補数 | 踏切Z |
|---|---:|---:|---:|
| 2f | 12,484 | 15,340 | 1104.2〜1229.8 |
| 3f | 110 | 110 | 1195.1〜1286.4 |
| 4f | 17,118 | 49,331 | 1076.9〜1335.5 |
| 合計 | 29,712 | 64,781 | 1076.9〜1335.5 |
