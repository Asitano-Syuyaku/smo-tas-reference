# Vectoring・向き・Spin・GP・壁

Vectoring・Initial Angle・√2 speed、Pivot・Quickturn・Angular Velocity Storage、Spin・Spinpound、Ground Pound・GPJ・Dive、Wall Slide・Wall Jump・Ledge Grab。

[← 索引のトップ（全カテゴリー）](../../README.md) ／ [本文 MASTER](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md)

MASTERは長いので、下の表のリンクから該当する節だけを読む。「RE裏付け」列は、**済** = ゲームコードで確認済み / **部分** = 一部だけ確認済み・定数の一致のみ・差異あり / **未RE** = まだゲームコードで確認していない / **—** = RE対象外。

## 用語


| 用語・略語 | 正式名と説明 | 内部名 | MASTERの節 | RE裏付け | 元ソース |
|---|---|---|---|---|---|
| Vectoring | 空中でstick方向により速度成分を調整すること | — | [§5 Vectoring](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#5-vectoring)、[§5.1 基本](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#51-基本)、[§5.2 一般acceleration式](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#52-一般acceleration式) | 済（定数・切り替え条件・軸の固定は1.0.0 Ghidra） | [Wiki「Vectoring」](https://smo.wiki/Vectoring)、[PlayerConst全615項目の既定値表][pp-const-tsv]、[1.0.0 Ghidra decompile（`re100_all.c`）][g100] |
| √2 speed | 斜め入力で長さ√2のstickが通る問題 | — | [§5.3 √2 speed](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#53-2-speed)、[§25.1.1 ゲーム本来のcontroller処理とSTASとの差](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#2511-ゲーム本来のcontroller処理とstasとの差) | 部分 | [実機入力とSTAS注入の比較][in-tas] |
| vectorableでないaction | Initial Angleがresetされる・Vectoringが効かないaction | — | [§5.5 vectorableでない代表action](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#55-vectorableでない代表action)、[§5.4 Initial Angleのreset](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#54-initial-angleのreset) | 未RE | [Wiki「Vectoring」](https://smo.wiki/Vectoring) |
| Moving platform inheritance | 動く足場からJumpすると速度の約0.7倍を引き継ぐ。向きがずれるとcos倍、逆・直交は0、ほぼ静止なら向きに関係なく0.7倍 | `JumpInertiaRate`, `rs::calcJumpInertia` | [§5.5.2 Moving platform velocity inheritance](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#552-moving-platform-velocity-inheritance) | 部分 | [Marioの各stateの遷移条件と数値][pp-states]、[Marioのメンバ配置とframe内の処理順][pp-layout] |
| Speedflip | Sideflipのuncappedなsideways速度を使う技 | — | [§5.6 Sideflip / Speedflip](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#56-sideflip--speedflip) | 未RE | Discord |
| Pivot / Moving Pivot | 切り返し | — | [§6.1 Pivot](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#61-pivot)、[§6.2 Moving Pivot](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#62-moving-pivot) | 済 | [Wiki「Pivot」](https://smo.wiki/Pivot) |
| QT | Quickturn | — | [§6.3 Quickturn](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#63-quickturn) | 済（空中。地上にQuickturnは無い） | [Wiki「Quickturn」](https://smo.wiki/Quickturn) |
| Angular Velocity Storage | 回転の角速度が保持される現象 | — | [§6.4 Angular Velocity Storage](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#64-angular-velocity-storage) | 部分 | Discord |
| Spinning | stick回しのspin判定 | — | [§7.1 Spin判定](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#71-spin判定) | 部分（開始frameの条件は未RE） | [Wiki「Spinning」](https://smo.wiki/Spinning)、[PlayerInputの判定関数一覧（ボタン / 振り）][pi-pi] |
| SJ | Spin jump | — | [§7.2 Spin Jump](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#72-spin-jump) | 済 | [Wiki「Spinning」](https://smo.wiki/Spinning)、[Marioの各stateの遷移条件と数値][pp-states] |
| Spindrill | spin中の急降下 | — | [§7.3 Spindrill](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#73-spindrill)、[§7.3.1 Moonの直前にSpindrillを始める](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#731-moonの直前にspindrillを始める) | 未RE | [Wiki「Spindrill」](https://smo.wiki/Spindrill) |
| SP / SPJ | Spinpound / Spinpound jump | — | [§7.4 Perfect Spinpound](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#74-perfect-spinpound)、[§7.5 Soft / Silent Spinpound](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#75-soft--silent-spinpound) | 未RE | [Wiki「Spindrill」](https://smo.wiki/Spindrill) |
| GP | Ground pound。空中停止 → 高速落下 → 着地 | `HipDrop`（Start / Fall / Land）, `HipDropHeight`, `HipDropLandCancelFrame` | [§7.6 Ground Pound / GPJ / GP中Dive](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#76-ground-pound--gpj--gp中dive) | 部分 | [Wiki「Ground pound」](https://smo.wiki/Ground_pound)、[Marioの各stateの遷移条件と数値][pp-states] |
| GPJ | Ground pound jump。Land step 5〜30の先行入力Jump | `JumpHipDropPower`, `JumpHipDropPermitBegin/EndFrame` | [§7.6 Ground Pound / GPJ / GP中Dive](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#76-ground-pound--gpj--gp中dive) | 部分 | [Wiki「Ground pound jump」](https://smo.wiki/Ground_pound_jump)、[Marioの各stateの遷移条件と数値][pp-states] |
| GP中Dive | GPのStart / Fall中にDive入力でDiveへ移る | — | [§7.6 Ground Pound / GPJ / GP中Dive](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#76-ground-pound--gpj--gp中dive) | 済 | [Marioの各stateの遷移条件と数値][pp-states] |
| Wall Slide / WJ / Ledge Grab | 壁張り付き / Wall jump / 崖つかまり | `WallAir`, `WallCatch`, `WallKeepDegree`, `WallCatchDegree`, `WallJumpInvalidateInputFrame` | [§7.7 Wall Slide / Wall Jump / Ledge Grab](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#77-wall-slide--wall-jump--ledge-grab) | 部分 | [Wiki「Wall sliding」](https://smo.wiki/Wall_sliding)、[Wiki「Wall jump」](https://smo.wiki/Wall_jump)、[Marioの各stateの遷移条件と数値][pp-states] |
| Yank | 動きの終わりに意図して真後ろをholdし、次の動きの初期速度角を横へ寄せる手法（Xiivlerの命名）。VCが解く | — | [§5.5.5 Yank（動きの終わりに真後ろをhold）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#555-yank動きの終わりに真後ろをhold)、[§23.1 役割](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#231-役割) | 未RE（Discord研究） | Discord、[Vector Calculator][vc] |

## 質問→参照先

| 知りたいこと | MASTERの節 | 元ソース |
|---|---|---|
| 動く足場から速度を何割引き継ぐか | [§5.5.2 Moving platform velocity inheritance](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#552-moving-platform-velocity-inheritance) | [Marioの各stateの遷移条件と数値][pp-states] |
| Vectoringで最適なstick角は | [§5.1 基本](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#51-基本)、[§5.2 一般acceleration式](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#52-一般acceleration式)、[§5.5.3 Low-speedからのVectoring最適化](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#553-low-speedからのvectoring最適化)、[§23.2 Calculate / Solve](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#232-calculate--solve)、[§23.3 Initial Velocity Angle +90°](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#233-initial-velocity-angle-90) | [Wiki「Vectoring」](https://smo.wiki/Vectoring) |
| GPの空中停止とGPJの受付frame | [§7.6 Ground Pound / GPJ / GP中Dive](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#76-ground-pound--gpj--gp中dive) | [Marioの各stateの遷移条件と数値][pp-states] |
| Wall Slide / WJ / Ledge Grabの条件 | [§7.7 Wall Slide / Wall Jump / Ledge Grab](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#77-wall-slide--wall-jump--ledge-grab) | [Marioの各stateの遷移条件と数値][pp-states] |
| 空中の旋回の式（Quickturn 135°・25°/fr、減衰2.5°/fr²、加速0.3°/fr²） | [§6.5 空中・Crouch Walkの旋回](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#65-空中crouch-walkの旋回playeractionturncontrol)、[§6.3 Quickturn](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#63-quickturn)、[§6.4 Angular Velocity Storage](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#64-angular-velocity-storage) | [PlayerActionTurnControl（作業ブランチ）][dbr-turn] |
| stickを逆回し・回し続けたときの旋回 | [§6.5 空中・Crouch Walkの旋回](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#65-空中crouch-walkの旋回playeractionturncontrol) | [PlayerActionTurnControl（作業ブランチ）][dbr-turn] |
| 足場から跳んだときの慣性はどう付くか | [§5.5.2 Moving platform velocity inheritance](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#552-moving-platform-velocity-inheritance) | [PlayerExternalVelocity（decomp master）][odm-extvel] |
| LJ・Diveが壁でbonkする角度とwall slideになる角度（55°/60°） | [§3.10 Long Jump（LJ）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#310-long-jumplj)、[§7.7 Wall Slide / Wall Jump / Ledge Grab](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#77-wall-slide--wall-jump--ledge-grab)、[§4.9 Dive vertical timingの実用目安](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#49-dive-vertical-timingの実用目安) | [PlayerJudgeWallHitDown][odm-wallhitdown]、[PlayerJudgeWallKeep][odm-wallkeep] |
| wall slideに入る全条件（下降中、胸の高さの壁、地面から120） | [§7.7 Wall Slide / Wall Jump / Ledge Grab](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#77-wall-slide--wall-jump--ledge-grab) | [PlayerJudgeWallKeep][odm-wallkeep] |
| WJは何回までできるか・履歴がリセットされる条件 | [§7.7 Wall Slide / Wall Jump / Ledge Grab](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#77-wall-slide--wall-jump--ledge-grab) | [PlayerWallActionHistory][odm-wallhistory] |
| GPの空中停止は何で決まるか・GPに先行入力はあるか | [§7.6 Ground Pound / GPJ / GP中Dive](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#76-ground-pound--gpj--gp中dive)、[§8.5 Edge CT / Ground Pound timing](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#85-edge-ct--ground-pound-timing) | [PlayerStateHipDrop][odm-hipdrop] |
| Diveの初速（水平20固定・縦28）と重力 | [§4.9 Dive vertical timingの実用目安](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#49-dive-vertical-timingの実用目安) | [PlayerStateHeadSliding][odm-headsliding] |
| ledge grabになる条件（空中・足場から出たとき） | [§7.7 Wall Slide / Wall Jump / Ledge Grab](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#77-wall-slide--wall-jump--ledge-grab)、[§3.7 Waiting-state Coyote](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#37-waiting-state-coyote) | [PlayerJudgeWallCatchInputDir][odm-wallcatchinput] |
| Spin判定の仕組み（31〜70f window、area 5、30f buffer） | [§7.1 Spin判定](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#71-spin判定) | [SpinInputAnalyzer][odm-spininput] |
| Spindrillの6fとcancel後の速度 | [§7.3 Spindrill](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#73-spindrill) | PR #1327 `PlayerStateJump` |
| 空中で加速0.5と1.0が切り替わる条件、空中でVectoringの軸は回るか | [§5.1 基本](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#51-基本) | [1.0.0 Ghidra decompile（`re100_all.c`）][g100] |
| 足場の向きと走る向きがずれているとき慣性はどれだけ入るか（cos倍・静止時） | [§5.5.2 Moving platform velocity inheritance](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#552-moving-platform-velocity-inheritance) | [1.0.0 Ghidra decompile（`re100_all.c`）][g100] |
| Diveの水平と縦の計算（20 capと横加速の順序） | [§4.9 Dive vertical timingの実用目安](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#49-dive-vertical-timingの実用目安)、[§5.5.4 Dive 20 u/fr capの微小edge](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#554-dive-20-ufr-capの微小edge) | [1.0.0 Ghidra decompile（`re100_all.c`）][g100] |
| Cap ThrowでInitial Angleが作り直される仕組み | [§5.4 Initial Angleのreset](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#54-initial-angleのreset) | [1.0.0 Ghidra decompile（`re100_all.c`）][g100] |
| Pivotの回り方（n/10回転、最大10f）とMoving Pivot | [§6.1 Pivot](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#61-pivot)、[§6.2 Moving Pivot](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#62-moving-pivot) | [1.0.0 Ghidra decompile（`re100_all.c`）][g100] |
| wall slideの3f静止・slide中のFacing・trackingの式 | [§7.7 Wall Slide / Wall Jump / Ledge Grab](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#77-wall-slide--wall-jump--ledge-grab) | [1.0.0 Ghidra decompile（`re100_all.c`）][g100] |
| ledge grabの縁の探し方と、Ledge Release後に掴み直せない期間 | [§7.7 Wall Slide / Wall Jump / Ledge Grab](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#77-wall-slide--wall-jump--ledge-grab) | [1.0.0 Ghidra decompile（`re100_all.c`）][g100] |
| Yank（動きの終わりに真後ろをhold）とは何で、いつ使うか | [§5.5.5 Yank（動きの終わりに真後ろをhold）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#555-yank動きの終わりに真後ろをhold) | Discord |
| 地上で素早く向きを変えるのに何frameかかるか（slow turn、4fで約17°） | [§6.3 Quickturn](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#63-quickturn) | [1.0.0 Ghidra decompile（`re100_all.c`）][g100] |
| Moonの直前にSpindrillを始めると取得の「warp」が縮むか | [§7.3.1 Moonの直前にSpindrillを始める](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#731-moonの直前にspindrillを始める) | Discord |
| GP Moon地点（DigPoint）でSpinpoundしてもMoonが出ないのはなぜか | [§7.5.1 GP Moon地点（DigPoint）でMoonが出ないことがある](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#751-gp-moon地点digpointでmoonが出ないことがある) | Discord |

## 元ソース

ゲームコード解析の元ソースは、LunaKit RE（private、commit `0d3eb30`、SMO 1.0.0）と smo-practice-3（private、commit `b8da10a`、大半はSMO 1.3.0）。全体の一覧は[索引トップの元ソース一覧](../../README.md#元ソース一覧)。

[in-tas]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/input/06_tas_injection_comparison.md
[pi-pi]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/PlayerInput.md
[pp-const-tsv]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst_table.tsv
[pp-layout]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/layout_and_frame.md
[pp-states]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/states.md
[dbr-turn]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/branch-PlayerActionTurnControl/files/src/Player/PlayerActionTurnControl.cpp
[odm-extvel]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerExternalVelocity.cpp
[odm-wallhitdown]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeWallHitDown.cpp
[odm-wallkeep]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeWallKeep.cpp
[odm-hipdrop]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateHipDrop.cpp
[odm-headsliding]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateHeadSliding.cpp
[odm-wallhistory]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerWallActionHistory.cpp
[odm-wallcatchinput]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeWallCatchInputDir.cpp
[odm-spininput]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Controller/SpinInputAnalyzer.cpp
[g100]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c
[vc]: https://github.com/xiivler/vector-calculator
