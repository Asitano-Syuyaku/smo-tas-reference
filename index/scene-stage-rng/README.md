# Scene・時間停止・stage・save・RNG

pause・hitstop・demo・loadで何が止まるか、stage遷移・scenario・checkpoint・Moon取得・autosave、国間移動・初到着デモ・落下死、RNGとdesync、version差。

[← 索引のトップ（全カテゴリー）](../../README.md) ／ [本文 MASTER](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md)

MASTERは長いので、下の表のリンクから該当する節だけを読む。「RE裏付け」列は、**済** = ゲームコードで確認済み / **部分** = 一部だけ確認済み・定数の一致のみ・差異あり / **未RE** = まだゲームコードで確認していない / **—** = RE対象外。

## 用語


| 用語・略語 | 正式名と説明 | 内部名 | MASTERの節 | RE裏付け | 元ソース |
|---|---|---|---|---|---|
| 状況別の更新 | pause・map・demo・hitstop・load中に何が止まり何が進むか | `Scene::movement`, `StageScene::control` | [§29.5 状況別: 何が止まり何が進むか](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#295-状況別-何が止まり何が進むか) | 部分（DemoTalk等は未RE） | [時間停止・ポーズ・デモ資料の要点][ss]、[1フレームの呼び出し順と状況別の更新][fl-main]、[Wiki「Pause buffering」](https://smo.wiki/Pause_buffering)、[Wiki「Snapshot buffering」](https://smo.wiki/Snapshot_buffering)、[Wiki「Moon animation skip」](https://smo.wiki/Moon_animation_skip) |
| hitstop | scene stop。攻撃hit等でsceneを数frame止める。停止中のtriggerはMarioに読まれない | `al::SceneStopCtrl`, `StopSceneFrame` | [§29.6 ヒットストップ（scene stop）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#296-ヒットストップscene-stop) | 部分（停止frame数は実機未計測） | [hitstop（SceneStopCtrl）の仕組み][ss-hit] |
| menu / snapshotの開始判定 | ポーズ・マップ・スナップショットを開く判定の順序 | `StageScene::exePlay` | [§29.7 メニュー / スナップショット / デモの開始判定順](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#297-メニュー--スナップショット--デモの開始判定順) | 済 | [ポーズ・マップ・スナップショットの判定][ss-pause] |
| CS / demo | Cutscene。要求成立の次frameから動き、Marioはdemo puppetになる | `StageScene::tryChangeDemo`, `startDemoPuppetable` | [§29.8 デモ（cutscene）の仕組み](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#298-デモcutsceneの仕組み) | 部分 | [デモとdemo puppetの仕組み][ss-demo] |
| Regaining Control | デモ明けに操作できるようになるまで | `EDemoEndTrigger` | [Appendix D. Regaining Control](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#appendix-d-regaining-control) | 部分 | Movement Data、[デモとdemo puppetの仕組み][ss-demo] |
| LZ / load | Loading zone。stage遷移とロードのframe構造（ロードのframe数は固定でない） | `DemoChangeWorldScene`, `WorldWarpHoleScene` | [§29.9 stage遷移とロードのframe構造](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#299-stage遷移とロードのframe構造) | 部分 | [1フレームの呼び出し順と状況別の更新][fl-main] |
| scenario / stage遷移 | 次のstage・入口・scenarioの決まり方 | `changeNextStage`, `IsReturnPrevStage`, `GameDataFunction::reenterStage` | [§29.10 Stage遷移・scenarioの挙動（1.0.0 code）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#2910-stage遷移scenarioの挙動100-code) | 済 | [stage遷移とscenario決定][sg-st] |
| CP | Checkpoint。Checkpoint warpの条件とframe | — | [§29.11 Checkpoint warpの条件とframe（1.0.0 code）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#2911-checkpoint-warpの条件とframe100-code) | 済 | [Checkpoint warpの条件とframe][sg-cp] |
| Moon取得 / autosave | Moonの記録とautosave要求の契機 | `setRequireSave` | [§29.12 Moon取得の記録とautosave（1.0.0 code）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#2912-moon取得の記録とautosave100-code) | 済 | [Moon取得の記録][sg-shine]、[save dataとautosave][sg-save] |
| RNG | Random number generation | `sead::GlobalRandom`（xorshift128） | [§30 RNG / Desync](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#30-rng--desync)、[§30.1 known RNG-sensitive examples](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#301-known-rng-sensitive-examples)、[§30.2 RNG initializationは一系統ではない](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#302-rng-initializationは一系統ではない) | 部分（exampleと抽選処理の対応は未RE） | [Wiki「RNG」](https://smo.wiki/RNG)、[RNG資料の要点][rng] |
| RNGを進める処理 | 毎frame・状態遷移でGlobalRandomを消費する処理 | `DokanMazeDirector`, `al::RainTextureKeeper`, `BirdGatheringSpotDirector`, `al::turnQuat` | [§30.1.1 RNGを進める処理（1.0.0 code）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#3011-rngを進める処理100-code)、[§30.1.2 個別の抽選（1.0.0 code）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#3012-個別の抽選100-code) | 済 | [RNGを使う処理の一覧][rng-users] |
| stage-name seed | StageScene initでstage名のhashから再seedする | `al::initRandomSeedByString`, `StageScene::init` | [§30.2.1 1.0.0 codeで見たGlobalRandomとstage-name seed](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#3021-100-codeで見たglobalrandomとstage-name-seed) | 済（§30.2のDiscord説との差異は本文に記録） | [GlobalRandomのalgorithm・seed・変換式][rng-core]、[RNGのseed・消費のtiming][rng-timing] |
| tick seed Random | system tick（実時間）でseedする独立したRandom | `al::initRandomSeedByTick` | [§30.2.2 GlobalRandomとは別のtick seed Random](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#3022-globalrandomとは別のtick-seed-random)、[§30.4 System Tick control](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#304-system-tick-control) | 済 | [GlobalRandomのalgorithm・seed・変換式][rng-core] |
| Load中のRNG競合 | init thread中のBGM区間抽選がGlobalRandomを進める | `al::BgmLine::update` | [§30.3 Async call order / Outfit influence](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#303-async-call-order--outfit-influence)、[§30.3.1 Load中の競合とBGM区間抽選（1.0.0 code）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#3031-load中の競合とbgm区間抽選100-code) | 部分（outfit経路は未RE） | [RNGのseed・消費のtiming][rng-timing] |
| clipping | camera外のactorはmovement・sensor・音と乱数消費が止まる | `LiveActor::startClipped` | [§30.6 Camera / clipping依存の消費](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#306-camera--clipping依存の消費)、[§2.5 1 frame内のactor更新順とsensor判定（1.0.0 code）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#25-1-frame内のactor更新順とsensor判定100-code) | 部分 | [actorの構成要素（clipping等）][actor-comp]、[RNGを使う処理の一覧][rng-users] |
| 乱数値の変換式 | alの乱数APIが乱数をどう値へ変換するか | `getRandom`, `isHalfProbability` 等 | [§30.7 乱数値の変換式（予測用）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#307-乱数値の変換式予測用) | 済 | [GlobalRandomのalgorithm・seed・変換式][rng-core] |
| Version差 | 1.0 / 1.1 / 1.2 等のversion差 | — | [§32 主要Version Differences](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#32-主要version-differences)、[§32.1 大きな境界 / TAS関連表](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#321-大きな境界--tas関連表)、[§32.2 RCC 1.2差](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#322-rcc-12差) | 未RE | [Wiki「List of notable version differences」](https://smo.wiki/List_of_notable_version_differences) |
| 国間移動 / HomeStatus | Odyssey飛行の行き先決定、HomeStatus 3/6での差し替え、移動デモの選び方 | `HomeStatus`, `DemoChangeWorldScene` | [§29.13 国間移動（Odyssey飛行）とHomeStatus（1.3.0 code）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#2913-国間移動odyssey飛行とhomestatus130-code) | 部分（1.3.0 code） | [smo-practice-3 reset stage第2段](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/reset_stage_stage2.md) |
| 初到着デモ / scenario camera | 国に初めて着いたときのデモ、scenario start cameraが出る条件とskip | `StageSceneStateScenarioCamera`, `SequenceDemoSkipData` | [§29.14 初到着デモ・scenario camera・到着会話（1.3.0 code）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#2914-初到着デモscenario-camera到着会話130-code) | 部分（1.3.0 code） | [smo-practice-3 初到着の解析](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/reset_stage_first_arrivals_fable.md) |
| 落下死 / DeathArea | 奈落・即死床の処理順 | `DeathArea` | [§29.15 落下死（DeathArea）と即死床の処理順（1.3.0 code）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#2915-落下死deathareaと即死床の処理順130-code) | 部分（1.3.0 code） | [smo-practice-3 落下救済の調査](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/fall_rescue_sol.md) |
| NPCの初回会話 | 初回会話flagと進行flag | `Kakku` ほか | [§29.16 NPCの初回会話と進行flag（1.3.0 code）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#2916-npcの初回会話と進行flag130-code) | 部分（1.3.0 code） | [smo-practice-3 NPC会話の調査](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/npc-talk-refresh-research-2026-11-27.md) |
| clip timing cue | 60 FPSでのclipのtiming目安（外部資料の要約） | — | [§29.17 60 FPS clip timing cue（外部資料）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#2917-60-fps-clip-timing-cue外部資料) | — | [smo-practice-3 clip timing cue](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/CLIP_TIMING_CUES_ja.md) |

## 質問→参照先

| 知りたいこと | MASTERの節 | 元ソース |
|---|---|---|
| Moonを取った後、操作が戻ってからPlay扱いになるまで | [§29.12 Moon取得の記録とautosave（1.0.0 code）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#2912-moon取得の記録とautosave100-code)、[§29.8 デモ（cutscene）の仕組み](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#298-デモcutsceneの仕組み) | [smo-practice-3 ムーン取得後のnoclip調査](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/noclip_after_shine_get.md) |
| 国間移動の行き先とデモはどう決まるか | [§29.13 国間移動（Odyssey飛行）とHomeStatus（1.3.0 code）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#2913-国間移動odyssey飛行とhomestatus130-code) | [smo-practice-3 reset stage第2段](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/reset_stage_stage2.md) |
| 新しい国に着いたときの初到着デモ・scenario cameraが出る条件 | [§29.14 初到着デモ・scenario camera・到着会話（1.3.0 code）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#2914-初到着デモscenario-camera到着会話130-code) | [smo-practice-3 初到着の解析](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/reset_stage_first_arrivals_fable.md) |
| 表示されるvelocityと位置の差分が一致しないのはなぜか | [§2.2 Internal Velocity と Observed Velocity](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#22-internal-velocity-と-observed-velocity)、[§2.6 1 frame内のMarioの処理順と位置の積分](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#26-1-frame内のmarioの処理順と位置の積分)、[§29.3 Observed Velocityを使う](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#293-observed-velocityを使う) | [Marioのメンバ配置とframe内の処理順][pp-layout] |
| Speedupでdesyncする可能性 | [§24.7 Speedupとdesyncの可能性](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#247-speedupとdesyncの可能性)、[§30.5 Speedupとの関係](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#305-speedupとの関係) | [LunaKitのpause・speedupとゲーム側の時間][ss-lk]、[RNGのseed・消費のtiming][rng-timing] |
| ポーズ・マップ中に何が進むか | [§29.5 状況別: 何が止まり何が進むか](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#295-状況別-何が止まり何が進むか) | [ポーズ・マップ・スナップショットの判定][ss-pause] |
| ヒットストップ中の入力はどうなるか | [§29.6 ヒットストップ（scene stop）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#296-ヒットストップscene-stop)、[§24.8 TAS frameとgame更新回数の対応](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#248-tas-frameとgame更新回数の対応) | [hitstop（SceneStopCtrl）の仕組み][ss-hit] |
| ポーズを押したframeにMarioは動くか | [§29.7 メニュー / スナップショット / デモの開始判定順](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#297-メニュー--スナップショット--デモの開始判定順) | [ポーズ・マップ・スナップショットの判定][ss-pause] |
| デモ明けのstateとデモskip | [§29.8 デモ（cutscene）の仕組み](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#298-デモcutsceneの仕組み)、[Appendix D. Regaining Control](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#appendix-d-regaining-control) | [デモとdemo puppetの仕組み][ss-demo] |
| ロード時間でTASの入力位置がずれるか | [§29.9 stage遷移とロードのframe構造](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#299-stage遷移とロードのframe構造)、[§24.8 TAS frameとgame更新回数の対応](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#248-tas-frameとgame更新回数の対応) | [1フレームの呼び出し順と状況別の更新][fl-main]、[script frameとactor更新回数の対応][fl-map] |
| stage遷移でscenarioがどう決まるか | [§29.10 Stage遷移・scenarioの挙動（1.0.0 code）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#2910-stage遷移scenarioの挙動100-code) | [stage遷移とscenario決定][sg-st] |
| Checkpoint warpの条件とframe | [§29.11 Checkpoint warpの条件とframe（1.0.0 code）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#2911-checkpoint-warpの条件とframe100-code) | [Checkpoint warpの条件とframe][sg-cp] |
| autosaveはいつ起きるか | [§29.12 Moon取得の記録とautosave（1.0.0 code）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#2912-moon取得の記録とautosave100-code) | [save dataとautosave][sg-save] |
| 乱数のseedは何で決まるか | [§30.2 RNG initializationは一系統ではない](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#302-rng-initializationは一系統ではない)、[§30.2.1 1.0.0 codeで見たGlobalRandomとstage-name seed](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#3021-100-codeで見たglobalrandomとstage-name-seed)、[§30.2.2 GlobalRandomとは別のtick seed Random](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#3022-globalrandomとは別のtick-seed-random) | [GlobalRandomのalgorithm・seed・変換式][rng-core]、[RNGのseed・消費のtiming][rng-timing] |
| 毎frame乱数を進める処理は何か | [§30.1.1 RNGを進める処理（1.0.0 code）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#3011-rngを進める処理100-code) | [RNGを使う処理の一覧][rng-users] |
| cameraを動かすとRNGがずれるのはなぜか | [§30.6 Camera / clipping依存の消費](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#306-camera--clipping依存の消費) | [RNGを使う処理の一覧][rng-users]、[actorの構成要素（clipping等）][actor-comp] |
| 乱数値から結果を予測する式 | [§30.7 乱数値の変換式（予測用）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#307-乱数値の変換式予測用) | [GlobalRandomのalgorithm・seed・変換式][rng-core] |
| version差（1.0 / 1.2 等） | [§32 主要Version Differences](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#32-主要version-differences) | [Wiki「List of notable version differences」](https://smo.wiki/List_of_notable_version_differences) |
| 未解明事項の一覧 | [§33 研究中・未解明事項](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#33-研究中未解明事項)、[Appendix L-3. まだ「抜け」ではなく未解明として残すもの](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#l-3-まだ抜けではなく未解明として残すもの) | — |
| 土管などにBindされたままデモが入ると位置はどうなるか、Bind後のForceRun | [§29.8 デモ（cutscene）の仕組み](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#298-デモcutsceneの仕組み) | [PlayerPuppetFunction（Decomp PR #1316）][dpr-1316] |

## 元ソース

ゲームコード解析の元ソースは、LunaKit RE（private、commit `0d3eb30`、SMO 1.0.0）と smo-practice-3（private、commit `b8da10a`、大半はSMO 1.3.0）。全体の一覧は[索引トップの元ソース一覧](../../README.md#元ソース一覧)。

[actor-comp]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/actor-system/03_components.md
[fl-main]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/frame-loop/frame-loop.md
[fl-map]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/frame-loop/tas-frame-mapping.md
[pp-layout]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/layout_and_frame.md
[rng]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/rng/README.md
[rng-core]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/rng/01_rng_core.md
[rng-timing]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/rng/02_timing.md
[rng-users]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/rng/03_users.md
[sg-cp]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/stage-gamedata/checkpoint.md
[sg-save]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/stage-gamedata/savedata-autosave.md
[sg-shine]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/stage-gamedata/shine.md
[sg-st]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/stage-gamedata/stage-transition.md
[ss]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/scene-stop/README.md
[ss-demo]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/scene-stop/demo.md
[ss-hit]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/scene-stop/hitstop.md
[ss-lk]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/scene-stop/lunakit-frame-control.md
[ss-pause]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/scene-stop/pause-menus.md
[dpr-1316]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1316/files/src/Util/PlayerPuppetFunction.cpp
