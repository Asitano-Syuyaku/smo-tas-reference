# 1.3.0 Collider 計測（2026-12-21）

SMO 1.3.0、yuzu 上の LunaKit `port/smo130` の診断フック（[KfrTrace130.cpp](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/92ab40b/src/smo-tas/KfrTrace130.cpp)）で採った `[実行log 1.3.0]`。実機計測ではない。形式とデコードは [trace130/README.md](../README.md)、読み込みは [landing/decode.py](../landing/decode.py)。

| ファイル | 入力 | 区間 | 件数 | 計測なしの記録との照合 |
|---|---|---|---:|---|
| `g15_426-432.trace.bin.gz` | `kfrtr_g15.stas` | F426〜432 | 7,464 | race0 と位置・速度がビット一致 |
| `sj1_469-474.trace.bin.gz` | `kfrtr_sj1.stas` | F469〜474 | 5,846 | sj1.json とビット一致 |
| `hill32c_540-604.trace.bin.gz` | `kfr_hill32c.stas` | F540〜604 | 2,324 | 照合用の watch なし。CbIn/CbOut は除外（kindMask） |

取りこぼしはすべて0。`*_collide.csv` は [collide_steps.py](../landing/collide_steps.py) の出力、`hill32c_540-604_frames.csv` は Frame 記録（位置・速度・Facing）。

## hill32c の予測との差（現行 kfr_sim）

- F540〜570 は速度差 0.01u/F 以内、位置差 0.25〜0.49u。
- F573 に位置だけ 4.78u ずれる（速度差 0.002u/F）。押し戻しの違い。
- F588 の再接地で分かれる。実測は vY −12.26、水平 26.74 のまま。F589 以降も vY が −10 前後から下がり続け、水平速度は F600 に 24.45 まで落ちる。予測は F588 に水平 29.00、F589 に vY +9.42・水平 30.34 となり、再接地で振りの加速と跳ね（rolling_hop）が起きたことになっている。
