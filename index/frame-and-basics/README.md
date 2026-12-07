# 基礎・フレーム処理・判定

座標と速度の扱い、1フレームの処理順と入力が効くframe、actor更新順、接地・坂の判定、Marioのstate名、先行入力、damage・即死床の判定。

[← 索引のトップ（全カテゴリー）](../../README.md) ／ [本文 MASTER](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md)

MASTERは長いので、下の表のリンクから該当する節だけを読む。「RE裏付け」列は、**済** = ゲームコードで確認済み / **部分** = 一部だけ確認済み・定数の一致のみ・差異あり / **未RE** = まだゲームコードで確認していない / **—** = RE対象外。

## 用語


| 用語・略語 | 正式名と説明 | 内部名 | MASTERの節 | RE裏付け | 元ソース |
|---|---|---|---|---|---|
| u / u/fr / u/fr² | Units / Units per frame / Units per frame squared。距離・速度・加速度の単位 | — | [§0 略語・基本用語](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#0-略語基本用語) | — | [Wiki略語一覧](https://smo.wiki/List_of_common_abbreviations) |
| Internal Velocity / Observed Velocity | 内部の速度と、位置の差分から見える速度。外力・押し出しがあるframeでは一致しない | velocity, `trans` | [§2.2 Internal Velocity と Observed Velocity](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#22-internal-velocity-と-observed-velocity)、[§2.6 1 frame内のMarioの処理順と位置の積分](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#26-1-frame内のmarioの処理順と位置の積分)、[§29.3 Observed Velocityを使う](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#293-observed-velocityを使う) | 部分 | [Marioのメンバ配置とframe内の処理順][pp-layout] |
| Facing / Initial Angle | Marioの向きと、action開始時の速度方向（Vectoringの基準） | — | [§2.3 Facing / Velocity / Initial Angleを分離する](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#23-facing--velocity--initial-angleを分離する)、[§5.4 Initial Angleのreset](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#54-initial-angleのreset)、[§5.5.1 Initial Angleの追加注意](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#551-initial-angleの追加注意) | 未RE | [Wiki「Vectoring」](https://smo.wiki/Vectoring) |
| Force Angle / Joystick Magnitude 等 | Movement Dataで使う基本用語 | — | [§0 Movement Dataの基本用語](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#movement-dataの基本用語) | — | Movement Data |
| frame loop | 1フレーム = 入力更新 → scene更新 → 描画。frame skipは無い | `al::GameFrameworkNx::procFrame_`, `sead::ControllerMgr::calc`, `al::Scene::movement` | [§2.4 1フレームの処理順](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#24-1フレームの処理順) | 済 | [1フレームの呼び出し順と状況別の更新][fl-main]、[TAS向け早見表（入力から行動までのframe）][pi-quick] |
| nerve / exe | state machineの状態と毎frame処理。exe中に遷移した新stateのexeは次frameから | `tryChangeNerve`, `exe*`, `appear()` | [§2.4 1フレームの処理順](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#24-1フレームの処理順)、[§2.9 1フレーム内の入力処理順](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#29-1フレーム内の入力処理順) | 済 | [1フレームの呼び出し順と状況別の更新][fl-main] |
| actor更新順 / sensor | 固定の実行表によるactor更新順と、hit判定（距離² < (r1+r2)²） | `ExecuteDirector`, `LiveActor::movement`, `receiveMsg` | [§2.5 1 frame内のactor更新順とsensor判定（1.0.0 code）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#25-1-frame内のactor更新順とsensor判定100-code) | 済 | [actor更新順（実行表）とsensor判定][actor-exec]、[actorの構成要素（clipping等）][actor-comp] |
| Marioの1frame / 位置の積分 | 入力 → 割り込み → exe → control → 移動と衝突の順 | `PlayerActorHakoniwa::movement`, `updateCollider` | [§2.6 1 frame内のMarioの処理順と位置の積分](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#26-1-frame内のmarioの処理順と位置の積分) | 済 | [Marioのメンバ配置とframe内の処理順][pp-layout] |
| 接地 / 着地 / 坂の角度 | 接地判定と、速度で変わる走れる坂の上限角（60°〜70°） | `isCollidedGround`, `rs::isOnGround`, `isJustLand`, `HillAngleSpeedMin/Max`, `StandAngleMin/Max` | [§2.7 接地・着地・坂角度のcode上の定義](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#27-接地着地坂角度のcode上の定義) | 済 | [接地・壁・天井の判定][pp-collision] |
| code state名 | Marioのnerve 31個と通称の対応 | `Wait`, `Run`, `Squat`, `Rolling`, `SpinCap`, `Jump`, `HeadSliding`, `HipDrop`, `WallAir` 等 | [§2.8 Marioのcode上のstate名と通称](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#28-marioのcode上のstate名と通称) | 済 | [Marioの各stateの遷移条件と数値][pp-states] |
| buffer（先行入力） | Jumpは5f、Cap Throwは10f入力を保持する | `PlayerJudgePreInputJump`, `ContinuousJumpPreInputFrame`, `PreInputFrameCapThrow` | [§3.9 先行入力・入力無効・state遷移の優先順](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#39-先行入力入力無効state遷移の優先順) | 部分 | [Marioの各stateの遷移条件と数値][pp-states]、[Cap Throwの種類・向き・投げフレーム・先行入力][pi-capthrow] |
| 入力無効タイマー | 一部の遷移の直後、1fだけ全入力判定がfalseになる | — | [§3.9 先行入力・入力無効・state遷移の優先順](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#39-先行入力入力無効state遷移の優先順)、[Appendix D. Regaining Control](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#appendix-d-regaining-control) | 部分 | [PlayerInputの判定関数一覧（ボタン / 振り）][pi-pi] |
| PlayerConst / BYML | Marioの物理定数。コード上の既定値とromfs BYMLの実値は別 | `PlayerConst`, `PlayerConstMoon` | [Appendix B-2. PlayerConst既定値とMovement Data / Wikiの照合](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#b-2-playerconst既定値とmovement-data--wikiの照合) | 部分（照合していない項目あり） | [PlayerConstの解説][pp-const]、[PlayerConst全615項目の既定値表][pp-const-tsv] |
| damage床 / 即死床 / 吹き飛ばし | 溶岩・毒・damage床と被弾messageの判定順。液状の溶岩は床ではなく流体 `Fire` として判定され、毒の汚れは毒で死ぬときだけ付く | `checkDamageFromCollision`, `rs::isTouchDeadCode`, `al::isInFire`, `receiveMsg` | [§2.10 damage・即死床・吹き飛ばしの判定経路](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#210-damage即死床吹き飛ばしの判定経路)、[§2.10.1 おたすけモード（Assist mode）で変わる処理（1.0.0 code）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#2101-おたすけモードassist-modeで変わる処理100-code) | 部分（1.3.0 code） | [smo-practice-3 No Damage関連のtriage](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/re_review_reset_stage_triage_nodamage_2026-11-24.md) |
| 押し（push） | 物・敵・Cappy・植物がhit sensorの押しのmessageでMarioを押す処理。位置ではなく移動量の押しの向きの成分を置き換える。壁に5以上めり込むと壁の法線方向の押しが減る | `PlayerPushReceiver`, `rs::calcPushTrans`, `calcPushedVelocityWithCollide`, `PushPower` | [§2.6.1 物に押される処理（PlayerPushReceiver、1.0.0 code）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#261-物に押される処理playerpushreceiver100-code) | 部分（押しの上限の値は未RE） | [PlayerPushReceiver][odm-push] |
| おたすけモード（Assist mode / Kids mode） | おたすけモードでコードが変わる所: Cap Throwの向きの補正の幅、泡の復帰が常に可、強制復帰エリア、HPの自然回復、ledge grab。溶岩の扱いは未RE | `rs::isKidsMode`, `PlayerRecoverySafetyPoint::isEnableRecovery`, `ForceRecoveryKidsArea`, `updateKidsModeLifeRecovery` | [§2.10.1 おたすけモード（Assist mode）で変わる処理（1.0.0 code）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#2101-おたすけモードassist-modeで変わる処理100-code) | 部分（溶岩・即死床の分岐は未RE） | [HackCap（Decomp PR #1415）][dpr-1415]、[PlayerRecoverySafetyPoint][odm-recovery]、[PlayerDamageKeeper][odm-damagekeeper] |

## 質問→参照先

| 知りたいこと | MASTERの節 | 元ソース |
|---|---|---|
| 入力したframeの何frame後に行動が出るか | [§2.4 1フレームの処理順](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#24-1フレームの処理順)、[§2.9 1フレーム内の入力処理順](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#29-1フレーム内の入力処理順) | [TAS向け早見表（入力から行動までのframe）][pi-quick]、[1フレームの呼び出し順と状況別の更新][fl-main] |
| 1 frameの中で何がどの順に処理されるか | [§2.4 1フレームの処理順](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#24-1フレームの処理順)、[§2.5 1 frame内のactor更新順とsensor判定（1.0.0 code）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#25-1-frame内のactor更新順とsensor判定100-code)、[§2.6 1 frame内のMarioの処理順と位置の積分](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#26-1-frame内のmarioの処理順と位置の積分) | [1フレームの呼び出し順と状況別の更新][fl-main]、[actor更新順（実行表）とsensor判定][actor-exec]、[Marioのメンバ配置とframe内の処理順][pp-layout] |
| 溶岩・毒・damage床に触れると何が起き、どの順で判定されるか | [§2.10 damage・即死床・吹き飛ばしの判定経路](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#210-damage即死床吹き飛ばしの判定経路) | [smo-practice-3 No Damage関連のtriage](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/re_review_reset_stage_triage_nodamage_2026-11-24.md) |
| 表示されるvelocityと位置の差分が一致しないのはなぜか | [§2.2 Internal Velocity と Observed Velocity](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#22-internal-velocity-と-observed-velocity)、[§2.6 1 frame内のMarioの処理順と位置の積分](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#26-1-frame内のmarioの処理順と位置の積分)、[§29.3 Observed Velocityを使う](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#293-observed-velocityを使う) | [Marioのメンバ配置とframe内の処理順][pp-layout] |
| 接触判定は前frameと今frameのどちらの位置で行われるか | [§2.5 1 frame内のactor更新順とsensor判定（1.0.0 code）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#25-1-frame内のactor更新順とsensor判定100-code)、[§2.6 1 frame内のMarioの処理順と位置の積分](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#26-1-frame内のmarioの処理順と位置の積分) | [actor更新順（実行表）とsensor判定][actor-exec] |
| LunaKitのstate表示名が通称の何に当たるか | [§2.8 Marioのcode上のstate名と通称](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#28-marioのcode上のstate名と通称) | [Marioの各stateの遷移条件と数値][pp-states] |
| 着地frameで何が起き、着地後どのstateへ移るか | [§3.8 First Grounded Frameの特殊性](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#38-first-grounded-frameの特殊性)、[§3.9 先行入力・入力無効・state遷移の優先順](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#39-先行入力入力無効state遷移の優先順)、[§2.7 接地・着地・坂角度のcode上の定義](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#27-接地着地坂角度のcode上の定義) | [各stateのexe処理の流れ][pp-exe] |
| どの角度の坂なら走れるか・滑るか | [§2.7 接地・着地・坂角度のcode上の定義](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#27-接地着地坂角度のcode上の定義)、[§15.1 slopeでは速度とrotationを分ける](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#151-slopeでは速度とrotationを分ける) | [接地・壁・天井の判定][pp-collision] |
| 床・壁・天井は何度で分かれるか（StandAngleMaxを70°より大きくしても70°が上限な理由） | [§2.7 接地・着地・坂角度のcode上の定義](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#27-接地着地坂角度のcode上の定義)、[§20.9 Marioの衝突処理（PlayerCollider, 1.0.0 code）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#209-marioの衝突処理playercollider-100-code)（Marioの分類角） | [Angle.cpp（Decomp PR #1404）][dpr-1404-angle]、[1.0.0 Ghidra decompile（`re100_all.c`）][g100] |
| 地面法線（複数の接触点の平均）はどう取られるか | [§2.7 接地・着地・坂角度のcode上の定義](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#27-接地着地坂角度のcode上の定義) | [1.0.0 Ghidra decompile（`re100_all.c`）][g100] |
| 足場に乗っているときの運搬はどこで足されるか（velocityは書き換わるか） | [§2.6 1 frame内のMarioの処理順と位置の積分](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#26-1-frame内のmarioの処理順と位置の積分)、[§20.9 Marioの衝突処理（PlayerCollider, 1.0.0 code）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#209-marioの衝突処理playercollider-100-code) | [1.0.0 Ghidra decompile（`re100_all.c`）][g100] |
| 坂の角度を見る判定（`isOnGroundLessAngle`・slope slideの開始 >26° / 終了 ≤10°）の共通形、`isJustLand` | [§2.7 接地・着地・坂角度のcode上の定義](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#27-接地着地坂角度のcode上の定義) | [1.0.0 Ghidra decompile（`re100_all.c`）][g100] |
| 物・敵・植物に押されると速度はどう変わるか（壁際で押しが弱まる条件） | [§2.6.1 物に押される処理（PlayerPushReceiver、1.0.0 code）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#261-物に押される処理playerpushreceiver100-code)、[§18 Slope Skewという広い研究用語](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#18-slope-skewという広い研究用語) | [PlayerPushReceiver][odm-push] |
| おたすけモード（Assist mode）で何が変わるか（Cap Throwの補正・泡の救済・HP回復） | [§2.10.1 おたすけモード（Assist mode）で変わる処理（1.0.0 code）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#2101-おたすけモードassist-modeで変わる処理100-code)、[§29.15 落下死（DeathArea）と即死床の処理順（1.3.0 code）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#2915-落下死deathareaと即死床の処理順130-code) | [HackCap（Decomp PR #1415）][dpr-1415]、[PlayerRecoverySafetyPoint][odm-recovery]、[PlayerDamageKeeper][odm-damagekeeper] |

## 元ソース

ゲームコード解析の元ソースは、LunaKit RE（private、commit `0d3eb30`、SMO 1.0.0）と smo-practice-3（private、commit `b8da10a`、大半はSMO 1.3.0）。全体の一覧は[索引トップの元ソース一覧](../../README.md#元ソース一覧)。

[actor-comp]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/actor-system/03_components.md
[actor-exec]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/actor-system/02_execute.md
[fl-main]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/frame-loop/frame-loop.md
[pi-capthrow]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/CapThrow.md
[pi-pi]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/PlayerInput.md
[pi-quick]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/TAS-quickref.md
[pp-collision]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/collision.md
[pp-const]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst.md
[pp-const-tsv]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst_table.tsv
[pp-exe]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/exe_flows.md
[pp-layout]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/layout_and_frame.md
[pp-states]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/states.md
[dpr-1404-angle]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/Angle.cpp
[g100]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c
[odm-push]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerPushReceiver.cpp
[odm-recovery]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerRecoverySafetyPoint.cpp
[odm-damagekeeper]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerDamageKeeper.cpp
[dpr-1415]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp
