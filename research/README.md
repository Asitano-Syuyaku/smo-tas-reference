# 調査メモ・再現入力・検証ツール

技の定義と成立条件は[カテゴリー索引](../README.md)、ゲームコードで未確認の項目は[未RE作業リスト](re-todo.md)から探せる。ここでは、どの入力を試し、何を観測したかを辿る。yuzu の計測とシミュレーターの予測は区別し、別の走行を比べるときは各資料の版と frame の基準を確認する。

## 入力と移動

| 確認したいこと | 記録と読み方 |
|---|---|
| 偽シラネ（fs）を通常 CB や Shirane Bounce と比較する | [壁距離・GP の時期・小ジャンプ・TJ の入力と実測](fs/README.md)。1.0.0 の DevTestShapesStage と改造 BikeSteelExStage の条件を分けて読む。 |
| Moving Pivot から QT Roll に入る角度を探す | [1.0.0 の試走と入力テンプレート](qt-roll/README.md)に、横ずれを制限した[進路計算](qt-roll/route.py)の例がある。 |
| Framethrow の着地判定を調べる | [調査時の Discord 発言とコード根拠](framethrow.md)から経緯を、[MASTER §8.12](../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#812-framethrowft)から判定順と速度処理を確認できる。 |
| Vector Calculator の計算値を照合する | [VC `0fa6d00` の計算例と差異](vector-calculator-accuracy.md)。1.0.0 のコード既定値と 1.3.0 の romfs 実値を区別する。 |

## Any% と森の国

[砂・森のムーン取得順](anyp-tas-route/README.md)と[取得位置の一覧](anyp-tas-route/moons.tsv)は 1P Any% 1.3.0 の再生記録。演出から抜ける条件は[ムーン取得中の死亡](moon-get-death.md)、別区間の候補は[RTA 向け短縮案](rta-glitch-candidates.md)と[版や場面が限られる技](side-techniques.md)にまとまっている。

| 場面 | 比較できる記録 |
|---|---|
| [Moon Clip](moon-clip-forest.md) | 森の別地点を含む 2 例と、1.3.0 再走時の直立・下降中のセンサー |
| [RCC](rcc-forest.md) | Roll Cancel 前後の姿勢と 1.3.0 のセンサー切り替え |
| [Triple Moon Clip](tmc-forest.md) | 森での横移動、Moon の接触リスト、水中ステージとの比較。CTの猶予、FJ・SJ・TJの長さの総当たり、引いてからCTまでの条件 |
| [2DSS](dss2.md) | 月の国の地下。1段目から最上段まで、パンチ1回で登る操作（人間のルートと横の壁のルート）、ジャンプボタンの長さと猶予。クッパの空中の式、見えない床・天井の正体、当たり判定つきモデル、TAS「Escape」を1.0.0と1.3.0で再生する手順 |
| [Moonwalk TJ](moonwalk/forest.md) | 着地付近をそろえた森と BikeSteelExStage の比較 |
| [森の塔への入場とセノビー](forest-tower-entry.md) | 初回は版未確認。再走で 1.0.0 と 1.3.0 の停止・接触を比較。[出現中の攻撃受付と 6f 差の解釈](forest-tower-entry.md#セノビーの出現と6f差)は内部 step の推定を含む。 |

## 滝の国 KFRCascade5

[レース開始から fs 後の足場まで](kfr-cascade/README.md)の[共通モデル](../tools/smo_physics/README.md)では、[F772着地の入力](kfr-cascade/results/find-772.tsv)と[実測](kfr-cascade/results/find-772.csv)を `python3 -m tools.smo_physics.sim_check` で照合できる。

岩までの基準走は、[2026-12-21 の比較](kfr-cascade/results/dec21/README.md)で右 DT の air133 と右 UT の ru10 がともに F668 に TJ 上昇。1.3.0 の watch F にそろえるため、1.0.0 の 10.31 の元の F には 12 を足している。

[保存済みの通過点](kfr-cascade/results/dec21/checkpoints.csv)の時刻・速度・先行量はリポジトリのルートから[検算](kfr-cascade/results/dec21/check.py)できる。ゲーム再生も RomFS も不要。

```sh
python3 research/kfr-cascade/results/dec21/check.py
```

| 目的 | 参照先 |
|---|---|
| 試走を取り出す | [走行一覧](kfr-cascade/index.csv)から選び、[保存データ](kfr-cascade/trials.json.gz)を[展開スクリプト](kfr-cascade/unpack.py)で空ディレクトリに展開する。[初期モデルの再計算と照合](kfr-cascade/verify.sh)には展開済み RomFS が必要。 |
| 区間ごとの探索を追う | [SJ で接地が続く条件](kfr-cascade/jumpfire-re.md) → [Jumpfire から岩まで](kfr-cascade/jumpfire-to-rock.md) → [坂の連続振り](kfr-cascade/roll-grid.md)。[VC の探索コード](kfr-cascade/vc/)と[個別の試走用スクリプト](kfr-cascade/experiments/)も残っている。 |
| 旧試作モデルの精度を判断する | [試作シミュレーター](kfr-cascade/simulator/README.md)の[検証結果](kfr-cascade/simulator/STATUS.md)では QT 区間の 3 本が合格。入力だけで通し計算する厳格な基準は未達。[検証方法](kfr-cascade/simulator/VALIDATION.md)・[比較ツール](kfr-cascade/simulator/validation/README.md)・[探索条件](kfr-cascade/simulator/SEARCH.md)を参照。 |
| 接地のずれを調べる | [1.3.0 の計測資料](kfr-cascade/simulator/trace130/README.md)から、[6 走の入力・カメラ](kfr-cascade/simulator/trace130/routes/README.md)、[着地時の衝突](kfr-cascade/simulator/trace130/landing/README.md)、[追加の Collider 計測](kfr-cascade/simulator/trace130/capture_1221/README.md)へ進める。 |

## RE の補足と用語の照合

[2026年12月のRE補足](re-findings-2026-12.md)に、乱数消費・キャプチャ解除・国の進行についての調査結果がある。

[独自名と OdysseyDecomp 名の対応表](pending/name-map.md)には更新済みの関数名、未マージPR由来の別名、未照合の範囲を分けて記載した。
