# 滝の国 KFR・切り株手前の Cloud boost

2026-12-27。WaterfallWorldHomeStage scenario 5 の `CapAppearTargetStepA` obj1819（10394.47, 600, 3323.40）。転がり → 回転投げ RC → FJ → SJ → 雲から TJ で、CB・Dive を使わず Y=1000 の上段を狙う。**雲から TJ は実測できた。Cloud boost による速度の増加と上段着地は未確認。**

## データ

[yuzu / LunaKit の watch](watch.csv) は10走、F390以降の1,543行。F はレースタイマーと別。今回の起動中のゲーム版は未照合。速度は u/F。位置差には押し戻しなども入るので速度欄と分ける。状態は文字列の断片。m419 F436、p157 F478、v65 F469 は欠測。重複した同値は1件にまとめた。参考動画は含めない。

| 走行 | 入力 | 観測 |
|---|---|---|
| m417〜420 | RC F417〜420、151°、FJ・SJ B 各1F | m417 で F473 に vY=25、水平23.60。F478 は1.62。m418〜420 は同じ TJ が出ない |
| p147・154・157 | m417 の投げと進入角を変更 | p154・157 は F473 に vY=25。p154 は水平23.70から F478 に1.24まで減速 |
| v135・65・95 | RC F395、FJ の B 入力11F（先行入力込み）、SJ 3F、TJ の角度だけ変更 | F470 に vY=25、最高 Y≈1150。F521 で Y≈997、いずれも上段に届かない |

[入力生成](inputs.py) は [air133](../results/air133-rock666-tj668.tsv) のリトライを含む冒頭を使用。10本とも元 TSV とバイト一致を確認した。m417 系は F426 に B を1F、F450 に B を1F、F472 から TJ 用の B 保持。F418 の Y+B+ZL は RC 操作で、FJ の保持には含めない。p154 などでは F459 にマリオの Y が約600に補正され、F460〜461 に座標差と速度がずれる。F471 の再接地までに雲が展開し切っている可能性がある。雲の scale と Cappy の実際の接触 F は未計測。

## オフライン探索

このディレクトリで Python 3 を使う。以下の duration 8F、全展開時の半幅 200 u、展開開始 F459 は感度を見る仮定。最初のコマンドはこの時刻を固定、2本目は展開の位相を総当たりする。

```sh
python3 search.py --duration 8 --half 200 --appear 459 --out /tmp/fixed.csv
python3 search.py --duration 8 --half 200 --phase-sweep --out /tmp/phases.csv
python3 search.py --duration 8 --half 200 --phase-sweep --free-sj --max-sj 3 --step 15 --min-stump 200 --top 100 --out /tmp/short.csv
python3 inputs.py /tmp/cloud-candidates --grid /tmp/short.csv --count 10
python3 inputs.py /tmp/cloud-measured
python3 -m unittest -q test_cloud
```

[区間モデル](search.py) は実測の転がり・回転投げ・FJ を固定する。通常は FJ・SJ とも B 1F の m417・p154・p157 について、上昇中の押し出し後の F462 実測から SJ の残り9Fを積分。Y=600 の接触 F471 と TJ 入力 F472 は実測に固定する。SJ 角度30〜270°、TJ 角度45〜195°を既定5°刻みで調べる。角度は absStick の ls。入力変更で接触条件も変わり得る。

- `--free-sj` は全短押し走の SJ 上昇1F目から始め、重力1.5、初速21で下降時の Y=600 通過を見積もる。上昇中の押し出しを省くので誤差が大きい。`--max-sj` で B 1F から順に延長し、`--reference` のみ長押しの v135 も含める。FJ 長を連続的には探索しない。
- `--phase-sweep` は TJ 入力時点の仮の経過 F（age）を1から duration まで振る。回転投げの軌道・周期から age を決める処理は未実装。age は操作できないため、同じ入力で異なる予測が出る。TSV 書き出し時は重複を除く。`--max-delay 3` は接地後1〜3Fの踏切を比較する。地上は等速近似。3F待つ試走では旋回で Z 速度の符号が変わったため既定1F。
- ground は接地点の移動量、inertia は引き継ぐ水平速度の大きさ。speed1・speed6 は TJ 上昇1・6F目の水平速度。miss は下降時の52F目に Y=1000 の4枚の足場のうち最寄りの正方形からどれだけ外れるか（足場座標の最大成分、内側は負）。低い1枚と壁・縁・足の支持は未判定。stump_distance は TJ 最初の8Fで切り株の推定中心（10126, 3019）へ最接近した水平距離。切り株の衝突は未実装。`--min-stump` は距離の下限を指定する粗い除外条件。
- 範囲内を先にし、各群で B 合計、FJ 保持、miss の順に小さいものを優先。`--top` は出力件数を制限する。固定時刻で3,844件、位相可変で11,594件の支持候補を調べ、範囲内は各0件。3本目の条件で距離制限と件数制限を外すと3,751件中9件が範囲内だが、全て切り株中心まで48〜67 uに入る。到達不能の証明にはならない。
- [照合テスト](test_cloud.py) で v 系3本の F470 実測位置・速度から F521 までを積分した水平誤差は5.9〜8.3 u。雲での加速や切り株衝突の予測精度は含まない。

## 物理式と未確認点

[Game code 1.0.0] [CapAppearMapParts::exeAppear](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f1/research/re/ghidra100/re100_mapobj.c#L30383-L30421) は Appear の最大 F と calcNerveRate から一様 scale を0.2〜1に制限する。モデルでは rate を (age−1)/(duration−1) と近似。固定中心から接地点までの水平ベクトルを r とし、行列差から g = r × (次の scale / 今の scale − 1) とした。足先の代わりにマリオの水平位置を使う。展開時の接触順・縁・移動床による接地中の移送は未再現。

[rs::calcJumpInertia](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L10635-L10730) と [空中速度設定](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L115-L170) に従い、水平速度3以上では g に 0.7 × max(0, cos α) を掛ける。α は移動方向と g のなす角。初速上限24、軸別上限 max(v0, min(30, 14 + |inertia|))。数値は PlayerConst の既定値で RomFS の実値との一致は未確認。TJ は初速25、10F維持後に毎F 1減速。上昇中に切り株で減速すると自由飛行の予測は成立しない。

追加計測には [batch_run.py](../experiments/batch_run.py) の環境変数 `KFR_RAW_WATCH=1` で時系列も保存し、[変換](capture.py) に走行別の .raw を渡す。変換は F520 以上の単一走が対象。複数再生が混ざった記録を拒否する。batch_run は yuzu のレース中に入力を再生し claude_qt.stas を上書きするため、オフライン探索には不要。
