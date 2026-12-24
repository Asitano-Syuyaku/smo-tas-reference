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
| `results_*.json` | 総当たりの結果 |

- `SMO_SCRIPTS` に `start-end.stas` と `lab_mas6_ctl.stas` のあるディレクトリ、`SMO_LOGS` に照合用JSONLのディレクトリを指定する。既定はどちらもカレントディレクトリ。
- `SMO_ROMFS` にRomFSのルート、`SMO_DATA` に `placement/` と `input/` の親ディレクトリを指定する。既定はそれぞれ `./romfs` と `./data`。
- ムーンを取った次の回は、ステージへの入場が2f遅れる。入場から100fたたないうちに `/tp` すると、カメラが追従せずMoonを取れない。
- 記録は4倍速（4fおき）で足りる。位置の誤差は0.6以内。
- `model.py` で値を変えたら、過去の記録との照合をやり直す。速度14を超えて入る場合は `tas_core.py` を使う。
