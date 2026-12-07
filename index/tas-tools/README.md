# TAS tool・入力注入

Vector Calculator、LunaKit（speedup・TAS frame対応・TP）、STAS input injection（controller・motion）、Absolute Joystick、TSV-TAS-2、Gyro。

[← 索引のトップ（全カテゴリー）](../../README.md) ／ [本文 MASTER](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md)

MASTERは長いので、下の表のリンクから該当する節だけを読む。「RE裏付け」列は、**済** = ゲームコードで確認済み / **部分** = 一部だけ確認済み・定数の一致のみ・差異あり / **未RE** = まだゲームコードで確認していない / **—** = RE対象外。

## 用語


| 用語・略語 | 正式名と説明 | 内部名 | MASTERの節 | RE裏付け | 元ソース |
|---|---|---|---|---|---|
| TAS | Tool-assisted speedrun | — | [§1 TAS環境](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#1-tas環境)、[§29 実際のTAS workflow](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#29-実際のtas-workflow) | — | [Wiki略語一覧](https://smo.wiki/List_of_common_abbreviations) |
| VC | Vector Calculator（Wiki略語一覧に無し。MASTERでの略称）。空中physicsの計算・入力設計tool | — | [§1.2 現行TAS toolの役割](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#12-現行tas-toolの役割)、[§23 Vector Calculator](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#23-vector-calculator)、[§23.2.1 v2.2の変更とSpeedrun solver mode](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#2321-v22の変更とspeedrun-solver-mode) | — | Current code |
| LunaKit / hakkun | in-gameのTAS player・debug tool | — | [§24 LunaKit / hakkun](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#24-lunakit--hakkun)、[§24.1 Current TAS Tools UI](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#241-current-tas-tools-ui) | — | Current code |
| Speedup | LunaKitの倍速。1 host frameで1回しか走らない処理がある | — | [§24.2 LunaKit speedupの仕組み](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#242-lunakit-speedupの仕組み)、[§24.3 TAS frameも倍率分進む](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#243-tas-frameも倍率分進む)、[§24.7 Speedupとdesyncの可能性](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#247-speedupとdesyncの可能性)、[§30.5 Speedupとの関係](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#305-speedupとの関係) | 部分 | [LunaKitのpause・speedupとゲーム側の時間][ss-lk] |
| Stage Pause / Speed Until Frame | LunaKitのpause・コマ送り。pause中もhitstop残りが減る | — | [§24.6 Speed Until Frame](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#246-speed-until-frame) | 部分 | [LunaKitのpause・speedupとゲーム側の時間][ss-lk] |
| TAS frame対応 | scriptの `FRAME F` が開始後 F+1 回目のscene更新で適用される | — | [§24.8 TAS frameとgame更新回数の対応](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#248-tas-frameとgame更新回数の対応) | 済 | [script frameとactor更新回数の対応][fl-map] |
| TP | teleport（Wiki略語一覧に無し）。demo puppet経由で位置を書く | `startDemoPuppetable` / `endDemoPuppetable` | [§24.9 TP後のMarioの状態](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#249-tp後のmarioの状態) | 部分（capture対象側は未RE） | [TP（demo puppet経由）後の状態][pp-tp] |
| STAS | LunaKitのTAS script formatと入力注入 | — | [§25 STAS input injection](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#25-stas-input-injection)、[§25.1 Controller](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#251-controller)、[§25.2 Motion](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#252-motion)、[§27.5.1 既知の不具合と仕様の議論（2026-08〜10）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#2751-既知の不具合と仕様の議論2026-0810) | — | Current code |
| controller処理の差 | 実機のstick clamp・release等とSTASの違い | `sead::Controller::calc` | [§25.1.1 ゲーム本来のcontroller処理とSTASとの差](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#2511-ゲーム本来のcontroller処理とstasとの差) | 済 | [実機入力とSTAS注入の比較][in-tas]、[trigger / release / repeat / stick方向bitの作り方][in-3] |
| JoyPadAccelPoseAnalyzer | ゲームの振り判定（Mario用はpeak 1.3 / rise 0.2） | `al::JoyPadAccelPoseAnalyzer` | [§25.2.1 ゲームの振り判定（JoyPadAccelPoseAnalyzer）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#2521-ゲームの振り判定joypadaccelposeanalyzer) | 済 | [振り判定（JoyPadAccelPoseAnalyzer）の解説][jpa]、[振り解析器の関数索引][an] |
| Joy-Con legality | 物理Joy-Conで実現できる入力か | — | [§25.3 物理Joy-Con legality](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#253-物理joy-con-legality) | 未RE | Discord |
| Absolute Joystick | cameraに依存しない絶対方向のstick入力 | `PlayerFunction::getPlayerViewMtx` へのhook | [§26 Absolute Joystick](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#26-absolute-joystick)、[§26.1 現行実装](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#261-現行実装) | — | Current code |
| TSV-TAS-2 | TSV形式からSTASへ変換するtool | — | [§27 TSV-TAS-2 / STAS format](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#27-tsv-tas-2--stas-format)、[§27.1 current pipeline](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#271-current-pipeline)、[§27.2 current commands](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#272-current-commands) | — | Current code |
| `/demo` | demo puppetを直接切り替えるcommand。Marioを動かさずに入力をbufferできる | `startDemoPuppetable` / `endDemoPuppetable` | [§27.3 /demo](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#273-demo) | 部分 | [デモとdemo puppetの仕組み][ss-demo] |
| Gyro / Orientation | 姿勢行列・ロール角がゲームで使われる場所 | — | [§28 Gyro / Orientation](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#28-gyro--orientation) | 部分 | [振り・姿勢を使うゲーム側の処理一覧][an-users] |
| Brute Force / OdysseyPhysics | 総当たり探索と、partial physics simulator | — | [§31 Brute Force / OdysseyPhysics](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#31-brute-force--odysseyphysics)、[§31.3 OdysseyPhysics](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#313-odysseyphysics) | — | Discord |

## 質問→参照先

| 知りたいこと | MASTERの節 | 元ソース |
|---|---|---|
| Coyote（足場外の猶予）は何frameか | [§3.4 Running Coyote](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#34-running-coyote)、[§3.5 Crouch Coyote / Long Jump前の猶予](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#35-crouch-coyote--long-jump前の猶予)、[§3.6 Moonwalk Coyote（VC上の別state）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#36-moonwalk-coyotevc上の別state)、[§3.7 Waiting-state Coyote](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#37-waiting-state-coyote)、[§23.5 VC Coyote model](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#235-vc-coyote-model) | Wiki / VC |
| Vectoringで最適なstick角は | [§5.1 基本](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#51-基本)、[§5.2 一般acceleration式](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#52-一般acceleration式)、[§5.5.3 Low-speedからのVectoring最適化](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#553-low-speedからのvectoring最適化)、[§23.2 Calculate / Solve](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#232-calculate--solve)、[§23.3 Initial Velocity Angle +90°](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#233-initial-velocity-angle-90) | [Wiki「Vectoring」](https://smo.wiki/Vectoring) |
| CBが復活（refresh）する条件 | [§10.3.1 Refresh flags](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#1031-refresh-flags)、[§3.8 First Grounded Frameの特殊性](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#38-first-grounded-frameの特殊性)、[§24.9 TP後のMarioの状態](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#249-tp後のmarioの状態) | [TP（demo puppet経由）後の状態][pp-tp] |
| STASの `FRAME F` は何回目のゲーム更新に当たるか | [§24.8 TAS frameとgame更新回数の対応](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#248-tas-frameとgame更新回数の対応) | [script frameとactor更新回数の対応][fl-map] |
| TP後のMarioの状態（速度・CB・WJ履歴） | [§24.9 TP後のMarioの状態](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#249-tp後のmarioの状態) | [TP（demo puppet経由）後の状態][pp-tp] |
| Speedupでdesyncする可能性 | [§24.7 Speedupとdesyncの可能性](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#247-speedupとdesyncの可能性)、[§30.5 Speedupとの関係](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#305-speedupとの関係) | [LunaKitのpause・speedupとゲーム側の時間][ss-lk]、[RNGのseed・消費のtiming][rng-timing] |
| STASのstickが実機と違う点（clamp・release） | [§25.1.1 ゲーム本来のcontroller処理とSTASとの差](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#2511-ゲーム本来のcontroller処理とstasとの差) | [実機入力とSTAS注入の比較][in-tas] |
| STASのmotion macroが振りとして成立するか | [§25.2 Motion](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#252-motion)、[§25.2.1 ゲームの振り判定（JoyPadAccelPoseAnalyzer）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#2521-ゲームの振り判定joypadaccelposeanalyzer) | [振り判定（JoyPadAccelPoseAnalyzer）の解説][jpa]、[振り解析器の関数索引][an] |
| ヒットストップ中の入力はどうなるか | [§29.6 ヒットストップ（scene stop）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#296-ヒットストップscene-stop)、[§24.8 TAS frameとgame更新回数の対応](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#248-tas-frameとgame更新回数の対応) | [hitstop（SceneStopCtrl）の仕組み][ss-hit] |
| ロード時間でTASの入力位置がずれるか | [§29.9 stage遷移とロードのframe構造](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#299-stage遷移とロードのframe構造)、[§24.8 TAS frameとgame更新回数の対応](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#248-tas-frameとgame更新回数の対応) | [1フレームの呼び出し順と状況別の更新][fl-main]、[script frameとactor更新回数の対応][fl-map] |
| Vector Calculatorの計算はゲームと合っているか・注意すべき差異 | [§23.7 VCの物理定数とゲームコードの照合](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#237-vcの物理定数とゲームコードの照合)、[§23.8 VCとゲームコードの差異（注意点）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#238-vcとゲームコードの差異注意点) | [VCの検証メモ](../../research/vector-calculator-accuracy.md)、[VCのrepo](https://github.com/xiivler/vector-calculator) |
| VCのCoyote・旋回のmodel | [§23.5 VC Coyote model](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#235-vc-coyote-model)、[§23.6 rotation model](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#236-rotation-model) | [VCの検証メモ](../../research/vector-calculator-accuracy.md) |
| VCの空中CT・CT後の落下・Grounded CTの15fはゲームと合っているか | [§23.8 VCとゲームコードの差異（注意点）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#238-vcとゲームコードの差異注意点)、[§5.4 Initial Angleのreset](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#54-initial-angleのreset)、[§9 Grounded Cap Throw / Cap Throw Redirect](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#9-grounded-cap-throw--cap-throw-redirect) | [1.0.0 Ghidra decompile（`re100_all.c`）][g100] |
| VCが解くyank（真後ろをhold）とは | [§23.1 役割](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#231-役割)、[§5.5.5 Yank（動きの終わりに真後ろをhold）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#555-yank動きの終わりに真後ろをhold) | Discord |
| 振りの向きが (0, 0) になる角速度の閾値（6 sample平均の長さ < 0.001） | [§25.2.1 ゲームの振り判定（JoyPadAccelPoseAnalyzer）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#2521-ゲームの振り判定joypadaccelposeanalyzer)、[§8.0 帽子投げの種類](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#80-帽子投げの種類) | [MathUtil（`tryNormalizeOrZero`）][odm-mathutil]、[振り判定（JoyPadAccelPoseAnalyzer）の解説][jpa] |
| Vector Calculator v2.2の変更とSpeedrun solver mode | [§23.2.1 v2.2の変更とSpeedrun solver mode](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#2321-v22の変更とspeedrun-solver-mode) | Discord |
| STAS・TSV-TAS-2の既知の不具合と仕様の議論（entrance名・crash・空行・gyro構文） | [§27.5.1 既知の不具合と仕様の議論（2026-08〜10）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#2751-既知の不具合と仕様の議論2026-0810) | Discord |
| 公開TAS動画のload調整とinput displayの作り方 | [§29.9 stage遷移とロードのframe構造](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#299-stage遷移とロードのframe構造) | Discord |
| seed固定modはTASとして正当か | [§30.4 System Tick control](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#304-system-tick-control) | Discord |

## 元ソース

ゲームコード解析の元ソースは、LunaKit RE（private、commit `0d3eb30`、SMO 1.0.0）と smo-practice-3（private、commit `b8da10a`、大半はSMO 1.3.0）。全体の一覧は[索引トップの元ソース一覧](../../README.md#元ソース一覧)。

[an]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/analyzer/README.md
[an-users]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/analyzer/users.md
[fl-main]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/frame-loop/frame-loop.md
[fl-map]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/frame-loop/tas-frame-mapping.md
[in-3]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/input/03_Controller_calc.md
[in-tas]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/input/06_tas_injection_comparison.md
[jpa]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/JoyPadAccelPoseAnalyzer.md
[pp-tp]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/teleport.md
[rng-timing]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/rng/02_timing.md
[ss-demo]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/scene-stop/demo.md
[ss-hit]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/scene-stop/hitstop.md
[ss-lk]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/scene-stop/lunakit-frame-control.md
[g100]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c
[odm-mathutil]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Math/MathUtil.cpp
