# KFRCascade5 レース開始から QT Roll までの引き継ぎ

[Jumpfire から fs 前の岩までの入力条件と yuzu 試走結果](jumpfire-to-rock.md) に最新の比較を記載。

対象は SMO 1.3.0 の WaterfallWorldHomeStage、scenario 5 のノコノコレース。このコースの最初の QT Roll までを高速に探索し、yuzu と LunaKit で上位候補を確認する。

**現在できること**　SJ 直前の実測状態から岩の接触候補と TJ 着地を試算し、実測に基づく候補をレース開始前から再生できる TSV にする。初動・RCJ の物理、接地の持続、Run の厳密な移動、QT Roll 初速予測は未完成。QT は実測との比較と入力生成まで。[次の実装順と判定基準](#次の実装順) を参照。

[接地継続の条件と476Fの成功・失敗比較](jumpfire-re.md) に、モデルで見落としている足の支持判定と、次の検証に使う実測6本をまとめた。空中の計算は [VCの精度調査](../vector-calculator-accuracy.md) を参照。

## 最初に実行するもの


```sh
python3 -m unittest tools.romfs.test_cascade tools.romfs.test_kfr
d=$(mktemp -d)
python3 research/kfr-cascade/unpack.py "$d"
ls "$d"/{g15.tsv,race0.json,v19.tsv,v19.json,base8.json}
```

別送の KFRCascade5-romfs.zip を使う場合は次のとおり。ZIP 直下に StageData と ObjectData がある。検証は新しい一時ディレクトリ内で行う。

```sh
r=$(mktemp -d)
python3 -m zipfile -e KFRCascade5-romfs.zip "$r"
bash research/kfr-cascade/verify.sh "$r"
```

[検証スクリプト](verify.sh) は [地形探索](../../tools/romfs/cascade.py)、[SJ〜TJ](../../tools/romfs/kfr.py)、[試走TSV出力](../../tools/romfs/kfr_tsv.py) を実行する。[比較処理](compare_results.py) は保存済みの4表と行ごとに突き合わせる。結果は実装の回帰確認に用いる。ゲームと同じ挙動であることを示す精度試験は別途必要。

| 別送する 1.3.0 RomFS の相対パス | 使用箇所 |
|---|---|
| `StageData/WaterfallWorldHomeStageMap.szs` | BYML の scenario 5、配置・角度 |
| `ObjectData/WaterfallWorldHomeGround000.szs` | 岩と進入路の KCL |
| `ObjectData/WaterfallWorldBreakParts006.szs` | 破壊前の着地点の KCL。Y=1000 の上面が含まれる |

ZIP の SHA-256 は `8d43307f09d49ec3cd80e308f0f713d07d3b00cda51520f0c8cf6fcaebc69e65`。これは現行モデルの最小構成。今後、開始地点からの全衝突を検証する際には不足する配置物や PlayerConst の実値を別途確認する。

## 目標と基準走

- watch 518F（3.68）までの着地を優先。519F（3.70）は右 QT Roll の初速とその後の進みが良い場合に残す。520F は3.71。速度は u/F。岩の左側の目印は X=10173.074、Y=493.477、Z=2509.394。できるだけ左に着地し、QT Roll で右へ曲がって次の足場へ向かう。カメラに対する左右を world X の大小だけで決めない。
- 基準は右岩の `g15.tsv`。入力ファイルの1行目から流す。411Fまでの通常入力 `lsx`、gyro、開始操作を残す。412F の `/absStick on` 以降だけ AB。全区間に AB を掛けると初動が変わる。ゲーム内のレース開始は298F付近。watch のフレーム番号とレースタイマーを区別する。
- `race0.json` は g15 と整合する通し実測。読み込まれていたバイト列自体は未取得。ディスク上の KFRCascade5.stas と g15.stas の SHA-256 はともに `e342c28322712f69f4d54853ba6ed2bba05bdd434434091b3f391764199bdcd7`。g14 と最初に軌道が変わるのは685F。race0 の519F・525F・535Fには欠測がある。519F は v19 のログで確認する。
- 後続の制約も残す。坂加速などの理由がなければ最速振り転がり。Jumpfire 後の RCJ は FJ の B を1F、SJ は4か5F。小足場の TJ 踏切と fs の位置・角度は10.31の参考走に寄せる。fs 前の TJ は最高高度に近い位置で FJ。目標足場の目安は X=6244、Y=1200、Z=−811。参考動画・ゲーム素材は同梱しない。

| watch F | 観測または入力 |
|---|---|
| 437 / 442 | RC / FJ（B 1F） |
| 473 / 474 | SJ 入力（この岩では B 1F） / vY 21 |
| 475 / 476 | 前足の推定面 42553 / 上昇中 vY 18 |
| 477 / 478 | Run で水平26.93 / 30.41 |
| 479 / 480 | TJ 入力（B 8F） / vY 25、水平24 |
| 519 | v19 の着地 (9449.55, 1000, 1762.24)、水平24.68 |
| 522 | QT Roll 水平27.5774、進行角259.5°付近 |
| 628 / 637 / 663 / 685 | g15 の次の RC / FJ / SJ / TJ 入力。686F に vY 25 |

## QT Roll の直前旋回と最速振りの試走

[実行log 1.3.0] [通し入力 qt527-tj673](results/qt527-tj673.tsv)・[watch 実測 F479〜675](results/qt527-tj673.csv)。小足場で TJ の vY 25 が出たのは F674。g15 より12F、hill32a-tj678 より5F早い。

F478 までは hill32a と同じ。岩で TJ を F480 に延ばし B を9F保持。F479〜480 は ls(200)、F481〜504 は ls(230)、F505〜520 は ls(173)。着地直前に F521〜523 は ls(0.11;20)、F524〜525 は ls(0.11;24) を入れる。F520 から F524 まで速度方位は 259.55° → 259.54°、Facing は 276.82° → 188.33°。F524 の着地位置は (9150.47, 1000, 2008.35)。F526 に ZL + ls(133.1)、F527 に ZL + Y で水平28.72u/F、速度方位222.01°に変わる。

F528〜614 は ZL + ls(210)。最初の3回は15F間隔。4回目は坂を飛び越えて落下が続くため、F595 まで待つ。初回と4回目はそれぞれ1F早い振りも別走で比較した。

| 右振り入力 | ホップの観測 F | vY | 水平速度 u/F |
|---|---|---:|---:|
| 543 | 545 | 10.50 | 28.67 |
| 558 | 560 | 10.50 | 27.22 |
| 573 | 575 | 10.50 | 29.00 |
| 595 | 597 | 11.73 | 30.43 |

F542 に振った場合は F545 の vY が −7、F594 に振った場合は F597 が −10.97 で、どちらも跳ねない。この入力列での比較。F527〜600 の最低は27.22、最高は30.43u/F、28未満が15Fあり、坂の速度条件は未達。F600 の目標までの水平距離は1902.44u。

F615 に左振りで RC。F616 は B + ls(132.5)、F617 は ls(42.5)、F618〜672 は ls(132.5)。F624 に FJ の B を1F、F649 に SJ の B を4F。F672 に小足場に着地し、F673 から B + ls(130) を15F保持する。TJ 頂点付近の FJ、fs、完走は未検証。

## hill32a から小足場の TJ まで

[実行log 1.3.0] [通し入力 hill32a-tj678](results/hill32a-tj678.tsv) を yuzu の滝の国 scenario 5 のレース中に先頭から再生。冒頭のリトライ操作を含む。[watch 実測](results/hill32a-tj678.csv) は F600〜680 の81件。2回の再生で位置・速度・Facing・状態名の断片が全件一致した。

[hill32a](simulator/STATUS.md) の F604 までを維持し、F605〜619 に ZL + ls(140) で進入する。F620 に左振りで RC、F621 に B + ls(128.5)、F622 だけ ls(38.5)、F623〜677 は ls(128.5)。F629 に FJ の B を1F、F654 に SJ の B を4F入れる。F677 に小足場の Y=1200 に着地し、F678 から B + ls(130) を15F保持する。

| watch F | 観測 |
|---|---|
| 630 / 655 | FJ の vY 17 / SJ の vY 21 |
| 678 | (6242.01, 1200, −792.38)、Facing 218.80°。目標の目安まで水平18.73u |
| 679 | TJ の vY 25、(6227.06, 1225, −811.15)。g15 の F686 より7F早い |

短縮は TJ の上昇開始まで。F522〜600 の水平速度は最低25.81、最高29.94u/F で、28未満が37Fあり、坂の速度条件は未達。入力は F692 で終わる。TJ 頂点付近の FJ、fs、完走タイムは未検証。

## データ

[索引](index.csv) と [実測・入力一式](trials.json.gz) を [展開ツール](unpack.py) で復元する。118本の watch JSON、計27,674サンプル、134 TSV、VC の設定 XML と出力 frames 各10本、37〜42F の VC 探索表6本を収録。TSV には生成途中のものと VC 出力も含む。同名の JSON がない TSV もある。索引の input 空欄は同名入力なし。sj_input と tj_input は vY 21 / 25 の初出から1F戻した推定、roll_watch は510〜534Fで最初に Rolling 断片が出たフレーム。欠測や初動失敗に注意する。

- JSON は watch の生サンプル順。qtf はF、qtx/y/z は位置、qtu/v/w は速度、qta は Facing（+Z が0°、+X が90°）。qts は状態名の一部を little endian の8バイト整数で記録。重複Fは現行コードで最後の観測を採用。欠測をゼロで埋めない。
- [左岩の実測抜粋](results/left-rock.csv) と [B長・QT比較](../qt-roll/cascade.csv) はすぐ読める。右の成功例は base8、sj1、rc232。近接した失敗例は sj5、rc138、rcL。v1〜v19 は TJ 後の調整、g1〜g14 は後続足場までの試走。g15 は入力のみで、通し実測は前述の race0。
- [地形候補](results/finalgrid.csv) は396行、踏切と接触の両方で球の重なりを除くと41行。すべて面42556、進行角248〜251°、前足1F目。これは入力から逆算した到達保証を含まない。[計算条件](../../tools/romfs/README.md)。
- [左の結果](results/left.csv) は10本の実測踏切を結ぶ451点×角度補正161個、計72,611件で通過0。入力の全探索ではなく、左側が不可能とは結論できない。[右の結果](results/right.csv) は695行。[実測速度を使う結果](results/meas.csv) は91行、全件519F。異なる試走の成功回数ではなくモデルからの出力行数。
- 出力の weight は2本目の重み、steer は踏切速度と SJ 初速の角度差で AB 角そのものとは異なる。face / hit は面番号と推定接触F、boost は投影速度の見積もり。tj と x/y/z は TJ 入力Fと推定踏切、switch は左右の切替、land と lx/ly/lz と speed は推定着地F・座標・水平速度。speed は QT 初速ではない。

## 次の実装順

1. **初動と RCJ**　現状は SJ 入力Fの直前までを実測から取り、近いログの状態を線形内挿する。まず race0 の298〜412Fを固定リプレイとして扱い、412Fの位置・速度・Facing・状態を照合する。初動失敗は同一入力の複数ログで最初の差を探す。乱数の影響は未確認。続いて RC 開始F、AB、FJ、SJ の入力からこの区間を前進計算できるようにする。
2. **接触継続を再現**　現在は SJ の vY=21、重力1.5、前後3脚、体球と静的三角形の押し戻し、面法線速度の符号変化を使用。上昇中に接地が続くと仮定している。右の成功3本を拾うが前述の失敗3本も拾う。30u 刻みの掃引、前回姿勢からの補間、接地支持、頭球、押し戻しの再判定、連続接地Fと Run 遷移、法線の選択を実装し、475〜477Fの位置・速度で比較する。最初の判定目標は成功3本の維持と失敗3本の除外。
3. **TJ**　Run の向き・移動量・高度は右の実測から近似。地形が異なる左岩への外挿は不確実。現状は水平24から左右の横加速を1回切り替え、下降時に3脚が足場上面を横切るか判定。側壁、弱入力と Facing の変化は要改善。`--measured` は SJ 1F目の速度を使用。`--v19` は v19 の TJ 速度と Facing を使うので v19 自身との一致は独立検証にならない。枝分かれ前の同一軌道を学習用・検証用に重複させない。
4. **QT Roll**　着地前の弱入力角と長さ、最後の強入力、ZL、Y のタイミングを探索する。着地時の Facing と速度方向の差、Pivot / Squat / Rolling のF、初速、522〜538Fの位置、水平速度、次の足場への進みを評価する。[平地モデル](../qt-roll/route.py) と [実測](../qt-roll/README.md) は1.0.0が中心。1.3.0の v 系ログで再調整する。現状の TSV 生成は QT 付近を v19 の固定入力にしているため、着地がずれる候補は要調整。

## 実装と資料の所在

- [VC探索](vc/Sweep.java) は [公開Vector Calculator](https://github.com/xiivler/vector-calculator/tree/0fa6d00b850138378597e3ff4dccd3723caf7008) の Triple Jump で水平24・B 8F、入力角2区間を各−90°〜90°、0.5°刻みで列挙する。横移動0.1u単位で終速最大を保存。表の列は F数、角1、角2、切替F、前進、横移動、終速。展開先の pub に保存済み。[518F](vc/rank.py) と [519F](vc/rank519.py) の比較は展開先 pub を作業ディレクトリにして実行する。衝突は含まない。
- [試作一式](experiments/) は開発途中の補助スクリプト。オフライン解析は `unpack.py` に `--romfs "$r"` を追加し、展開先に experiments の Python と [finalgrid.csv](results/finalgrid.csv) をコピー、PYTHONPATH に tools/romfs の絶対パスを入れ、展開先で [validate.py](experiments/validate.py) を実行する。ログの探索順で重複の代表名は変わりうる。末尾の Run 延長試験は地面の支持を無視した到達距離の目安。
- **yuzuに接続する試作に注意**　[watch](experiments/qtwatch.py)、[通し計測](experiments/racewatch.py)、[連続試走](experiments/scan.py)、[復元](experiments/finalcheck.py) などはローカルの yuzu MCP 用 control / lunakit、TSV-TAS-2-GUI に依存する。再生、速度、watch、作業ファイル、yuzu の STAS を変更する。接続なしの開発は上の verify.sh だけでよい。元環境固有の保存先は KFR_STAS（ファイル）と KFR_SCRIPTS（親ディレクトリ）に置換した。試走時は専用のコピーで使用し、元の入力と録画を保つ。配布物には本体、MOD、認証情報、解析バイナリ、動画、RomFS は含めていない。

## TSV の生成例

上の展開先を使う。出力先は新規ファイル。候補2番の数値は [meas.csv](results/meas.csv) の2データ行目で確認できる。変換後の STAS を自動配備する処理はない。

```sh
python3 tools/romfs/kfr_tsv.py research/kfr-cascade/results/meas.csv 2 "$d" "$d/candidate2.tsv"
```

[生成処理](../../tools/romfs/kfr_tsv.py) は `measured-v19` 専用。同じ通常入力・同じボタン列の2本を使い、AB 角だけを内挿する。実測状態の内挿と入力の内挿が同じ軌道になる保証はない。生成例は TJ 479F、QT 522F 周辺までの短い試走用で、g15 の後半は含まない。
