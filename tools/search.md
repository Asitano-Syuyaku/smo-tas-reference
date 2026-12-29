# TAS入力の総当たり

## 入力だけ作る

Python 3.11 以降の標準ライブラリで動く。以下はリポジトリのルートから実行する。Windows では `python3` を `py -3` に読み替える。出力先には新しいフォルダ名を指定する。

```sh
python3 tools/tas_grid.py tools/examples/jump.tsv tools/examples/jump.json --out .tas-runs/jump
```

[入力例](examples/jump.tsv)の助走を14〜16F、ボタンをAとB、角度を110°・112.5°・115°に変えた18本ができる。試したいTSVをコピーし、変更する箇所だけを `{{run}}`、`{{button}}`、`{{angle}}` のように書き換える。[候補のJSON](examples/jump.json)には同じ名前で値を並べる。

- 同じ変数を複数行に書くと、各行に同じ値が入る。別々に振る場合は名前を分ける。
- 空欄は `""`、複数セルは `"b\tls(115)"` と書く。長さを変えると後続の入力もずれる。全体を一定にするには、たとえば `"14\tzl\n2\tb"` と `"15\tzl\n1\tb"` を同じ変数の候補にする。
- UTF-8 のテキストを置換し、改行、BOM、拡張子を保つ。入力の有効性は再生側で確認する。バイナリの STAS は直接編集できない。
- JSON のキー順で右端の変数から変える。全件数が `--budget`（既定1000）を超えると、出力前に止まる。

## シミュレーターで順位を付ける

入力ファイルと出力CSVのパスを引数で受け取れる再生コマンドを `--run` の後に置く。各入力につき1回起動する。次は滝の国でF538のZが小さい順に5本残す例。まず[ビルドと地形生成](../research/kfr-cascade/simulator/README.md#linux)で `kfr_sim` と `course.kclcache` を作る。

[air133](../research/kfr-cascade/results/air133-rock666-tj668.tsv) を `race.tsv` にコピーし、最初の `/absStick on` の直後の `ls(114)` を1か所だけ `ls({{angle}})` にする。`angles.json` には `{"angle":[110,112,114,116,118,120]}` と書く。

```sh
python3 tools/tas_grid.py race.tsv angles.json --out .tas-runs/race --jobs 2 \
  --where frame=538 --min z --top 5 --run \
  research/kfr-cascade/simulator/kfr_sim replay \
  --mesh research/kfr-cascade/simulator/.build/course.kclcache --tsv '{input}' --out '{csv}'
```

`{input}` と `{csv}` はそれぞれ独立した引数にする。再生先は候補ごとに別の一時ファイルを使う。同時に複数起動できない再生器では `--jobs 1` を使う。

- `--where state=Jump --max y` は Jump 中の最高点、`--where qt_roll=1 --min frame` は最初の QT Roll のFで比べる。複数の `--where` はすべて一致する行が対象。
- `results.csv` に全入力のID、得点、変数を記録する。条件に合う行がなければ得点は空欄。上位だけを `rank-順位-ID.tsv` に保存する。同点ではIDの小さい順。再生コマンドが失敗すると処理を中断する。
- 大規模な探索では、次の専用探索器の方が候補ごとのプロセス起動を省ける。

## KFR と Tree Triple の専用探索

Python 3.11 以降と C++20 対応の GCC または Clang を使う。手元の RomFS の `StageData` と `ObjectData` があるフォルダを指定すると、地形生成とビルドも行う。地形や属性ファイルは手元でのみ使う。

```sh
python3 tools/sim_search.py kfr --romfs "/path/to/romfs" --count 5 --jobs 2 --out .tas-runs/kfr
python3 tools/sim_search.py roll --mesh .tas-runs/kfr/course.kclcache --smoke --out .tas-runs/roll
python3 tools/sim_search.py roll2 --mesh .tas-runs/kfr/course.kclcache --smoke --out .tas-runs/roll2
python3 tools/sim_search.py tree --romfs "/path/to/romfs" --seconds 5 --count 2 --jobs 2 --out .tas-runs/tree
```

| モード | 探索範囲 | ranked.txt の順序 |
|---|---|---|
| [kfr](../research/kfr-cascade/simulator/SEARCH.md) | air133 を基準にレース開始から QT まで木探索。基準は `--base` で変更可能 | F540で基準より先に進んだ順 |
| [roll](../research/kfr-cascade/roll-grid.md) | F527の実測から坂の角度と振りを列挙 | 各指標の代表候補をF614での目標距離が小さい順に表示 |
| [roll2](../research/kfr-cascade/roll-grid.md) | 角度の切り替え時刻も列挙 | F624の推定目標距離が小さい順 |
| [tree](../research/tree-triple/simulator/src/opt.cpp) | 序盤の転がりから三段まで焼きなまし探索 | 評価値が小さい順。途中失敗の候補も含む |

`--start` は最初のID（tree は乱数seed）、`--count` はその個数、`--jobs` は並列数。既定は順に0、1、1。roll 系で同梱の [8件の初期状態](../research/kfr-cascade/results/roll-seeds.csv) をすべて試す場合は `--smoke` を外して `--count 32` にする。試運転は各区画16件。tree の `--seconds` はseedごとの目安で、反復の途中では止まらない。`--init` に前回の tree の ranked.txt を指定して再探索できる。

結果はID別の `run-*.txt`、一覧の `ranked.txt`、条件と候補数の `summary.json`。kfr と tree は候補があれば最上位のパラメータを再生して `best.csv` を作る。いずれも近似計算で、ゲームでの成立確認は別途必要。次回は `--mesh` と `--binary` で同じコースの地形と同じモードの実行ファイルを再利用できる。

探索後の TSV は [空中Rollの入力整理](smo_physics/README.md#空中rollの入力整理)で左スティックの余分な変更を減らせる。

## GPUを使う

`--gpu` はローカルの OpenCL 1.2 対応 GPU を使う。省略時は従来の CPU 版。どちらも入力の候補数と探索範囲は同じ。

| コマンド | GPU の担当 | 追加で必要なもの |
|---|---|---|
| `tas_grid.py --gpu` | テンプレートから候補の入力をまとめて生成 | GPU の OpenCL ドライバー、`python3 -m pip install pyopencl numpy` |
| `sim_search.py <モード> --gpu` | 地形から接触候補の表を作成。kfr、roll、roll2、tree に対応 | GPU の OpenCL ドライバー、C++ ヘッダー `CL/opencl.hpp` とリンク用の OpenCL ライブラリ。Debian/Ubuntu では `opencl-clhpp-headers ocl-icd-opencl-dev` |

```sh
python3 tools/tas_grid.py tools/examples/jump.tsv tools/examples/jump.json --gpu --out .tas-runs/jump-gpu
python3 tools/sim_search.py roll2 --gpu --mesh .tas-runs/kfr/course.kclcache --smoke --out .tas-runs/roll2-gpu
```

入力生成では数値を CPU 版と同じ文字列に変換してから、GPU が整数の候補 ID を使ってバイト列を組み立てる。`--run` で指定する外部の再生器、CSVの採点処理は従来どおり。

専用探索では地形を一辺128 uのセルに区切り、各セルで触れうる地形をGPUが列挙する。セル境界では余裕を取って広めに拾い、元の順序でCPUが接触を判定する。表の範囲外、候補が32個の葉ノードに収まらないセル、大きな問い合わせでは従来の木をたどる。物理演算の精度とコンパイル時の `-ffp-contract=off` は共通。tree は時間制限で反復数が変わるため、同じseedでも探索結果が変わりうる。

表の作成と転送はプロセスごとに発生する。短い試走やファイル書き込みが多い場合はCPU版の方が速いことがある。まず `--jobs 1` で比較する。`--binary` で実行ファイルを再利用する場合はビルド時の方式が使われるので `--gpu` を外す。

手元のGPUで合成地形と入力の一致を調べるには、リポジトリのルートで次を実行する。CPU上のOpenCL処理系で検証する場合は `SMO_TEST_CL=cpu` にする。

```sh
SMO_TEST_CL=gpu python3 -m unittest discover -s tools -p 'test_*.py' -v
```
