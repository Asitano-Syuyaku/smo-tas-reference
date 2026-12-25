# 保存しているSTAS

LunaKitで再生するTASスクリプトの控え。使うときは yuzu の `sdmc/smo/tas/scripts` にコピーし、LunaKitの `Refresh Directories` を押す。すべて1.3.0で使ったもの。

| ファイル | 内容 | 始め方 |
|---|---|---|
| `2dss-human.stas` | 2DSS。人間のルートで1段目から最上段まで | どこからでも（自分でステージを読み込む）。`Always Manually Skip Cutscenes` をON |
| `2dss-side.stas` | 2DSS。4・6段目を横の壁で踏むルートで最上段まで | 同上 |
| `lab_d_door.stas` | 月の国の大聖堂の扉を帽子で開ける | セーブ「Moon first visit w chapel checkpoint」を読み込む |
| `lab_d_esc_full.stas` | PlacidMinkのTAS「Escape」をLunaKit用に変換したもの（等速） | `lab_d_door` が終わってから |
| `lab_d_esc_fast.stas` | 同じTASで、一部を10倍速にしたもの | 同上 |
| `kfr_qt527_tj673.stas` | KFR。[結果](../../research/kfr-cascade/results/qt527-tj673.tsv) | 滝の国 |
| `kfr_hill32a_tj678.stas` | KFR。[結果](../../research/kfr-cascade/results/hill32a-tj678.tsv) | 滝の国 |
| `kfr_hill32c.stas`、`kfrtr_g15.stas`、`kfrtr_sj1.stas` | KFRの当たり判定を記録したときのスクリプト。[記録](../../research/kfr-cascade/simulator/trace130/capture_1221/README.md) | 滝の国 |
| `lab_mas6_ctl.stas` | [TMCの道具](../tmc/README.md)の `gen.py` が読み込む | - |

- `2dss-*.stas` は、ゲームで登れた操作（[人間のルート](../../research/dss2-climb-human-130.csv)、[横の壁のルート](../../research/dss2-climb-1y-130.csv)）から作り直したもの。このファイル自体はまだ流していない。
- 2DSSのTASの再生手順は [research/dss2.md](../../research/dss2.md#tasの再生)。
