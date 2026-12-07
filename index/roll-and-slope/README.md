# Roll・Roll Cancel・Slope

Roll・Roll Boost・Sand Effect・Goldfire、RC・IRC・RCJ・RCV・Motion RC、QT Roll、RCB・Shirane Bounce、Slope・Jumpfire。

[← 索引のトップ（全カテゴリー）](../../README.md) ／ [本文 MASTER](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md)

MASTERは長いので、下の表のリンクから該当する節だけを読む。「RE裏付け」列は、**済** = ゲームコードで確認済み / **部分** = 一部だけ確認済み・定数の一致のみ・差異あり / **未RE** = まだゲームコードで確認していない / **—** = RE対象外。

## 用語


| 用語・略語 | 正式名と説明 | 内部名 | MASTERの節 | RE裏付け | 元ソース |
|---|---|---|---|---|---|
| Roll | Crouch Roll、GP / SP Roll | `Rolling` | [§11 Roll / Roll Boost / Sand Effect / Goldfire](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#11-roll--roll-boost--sand-effect--goldfire)、[§11.1 Crouch Roll](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#111-crouch-roll)、[§11.2 GP / SP Roll](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#112-gp--sp-roll)、[§11.1.1 Rolling stateの内部（nerveとcounter）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#1111-rolling-stateの内部nerveとcounter) | 済（坂のRoll処理へ渡す引数は未RE） | [Wiki「Roll」](https://smo.wiki/Roll)、[Wiki「Rolling」](https://smo.wiki/Rolling)、[PlayerConst全615項目の既定値表][pp-const-tsv] |
| RB | Roll boost。slope上の速度段階 | — | [§11.3 Roll Boost floors](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#113-roll-boost-floors) | 済 | [Wiki「Roll」](https://smo.wiki/Roll)、[PlayerConst全615項目の既定値表][pp-const-tsv] |
| Roll restart | 連続Rollの再加速。振りは常に「charged」側に分類される | `SlopeRollingReStartInterval` / `…Swing` / `…Force` | [§11.6 Consecutive Roll restartのdecomp model](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#116-consecutive-roll-restartのdecomp-model) | 済 | [Cap Throwの種類・向き・投げフレーム・先行入力][pi-capthrow] |
| Roll 1f目 / tilt補間 | Roll初frameとslope上の傾き補間 | — | [§11.4 Roll 1f目の特殊性](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#114-roll-1f目の特殊性)、[§11.5 Slope中のRoll tilt interpolation](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#115-slope中のroll-tilt-interpolation) | 済（補助関数1つは推定。着地frameのBoostの式は済、結果の大きさは推定） | [Wiki「Roll」](https://smo.wiki/Roll) |
| Sand Effect | 急slope上の大speed Roll（grounded QT-like Roll） | — | [§11.7 Sand Effect / Grounded QT-like Roll](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#117-sand-effect--grounded-qt-like-roll) | 部分（推定） | Discord |
| Goldfire | 空中RollからのStand-up着地でslope平行の速度を保持する | — | [§11.8 Goldfire](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#118-goldfire) | 部分 | [Wiki「Roll」](https://smo.wiki/Roll) |
| RC | Roll cancel。RollをGrounded CTでcancelする | — | [§12 Roll Cancel / IRC / RCJ / RCV / Motion RC](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#12-roll-cancel--irc--rcj--rcv--motion-rc)、[§12.1 RC](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#121-rc)、[§12.6 Long-fallでのoptimal RC](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#126-long-fallでのoptimal-rc) | 部分（hook = 地上CTのstep 15で地上移動へ切り替わる、は1.0.0で済。hook・81°との対応は推定） | [Wiki「Roll cancel」](https://smo.wiki/Roll_cancel) |
| IRC | Instant roll cancel | — | [§12.2 IRC](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#122-irc) | 未RE | [Wiki「Roll cancel」](https://smo.wiki/Roll_cancel) |
| Edge RC / RCV | Roll cancel vector。本来はvectored Edge RCを指す | — | [§12.3 Edge RC / RCV](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#123-edge-rc--rcv) | 部分（hookの切り替えは済、最初15fの旋回 `moveInertiaTurn` は未RE） | [Wiki「Roll cancel」](https://smo.wiki/Roll_cancel) |
| RCJ | Roll cancel jump | — | [§12.4 RCJ](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#124-rcj)、[§9.3 RCJ原理](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#93-rcj原理) | 部分（§9.3は一致） | [Wiki「Roll cancel」](https://smo.wiki/Roll_cancel)、[Cap Throwの種類・向き・投げフレーム・先行入力][pi-capthrow] |
| Motion RC / UTRC | 振り投げでのRC / Upthrow roll cancel。Motion RCJが5f早いのは投げフレーム7 vs 12の差 | — | [§12.5 Motion RC](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#125-motion-rc) | 部分 | [Cap Throwの種類・向き・投げフレーム・先行入力][pi-capthrow] |
| QT Roll | Quickturn roll | — | [§13 Quickturn Roll](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#13-quickturn-roll) | 部分（開始処理は済） | [Wiki「Quickturn roll」](https://smo.wiki/Quickturn_roll) |
| RCB | Roll cancel bounce | — | [§14.1 Roll Cancel Bounce](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#141-roll-cancel-bounce) | 未RE | [Wiki「Roll cancel bounce」](https://smo.wiki/Roll_cancel_bounce) |
| TTRCB | Triple throw roll cancel bounce | — | [§0 略語・基本用語](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#0-略語基本用語) | 未RE | [Wiki略語一覧](https://smo.wiki/List_of_common_abbreviations) |
| SB / Shirane | Shirane bounce（Wiki略語一覧では Snapshot buffer の意味もある） | — | [§14.2 Shirane Bounce](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#142-shirane-bounce) | 未RE | [Wiki「Shirane bounce」](https://smo.wiki/Shirane_bounce)（Snapshot bufferは [Wiki「Snapshot buffering」](https://smo.wiki/Snapshot_buffering)） |
| Jumpfire | 上昇中にslopeへ接地して速度を得る技 | — | [§15 Slope Movement / Jumpfire / Divefire](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#15-slope-movement--jumpfire--divefire)、[§15.2 Jumpfire](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#152-jumpfire)、[§15.6 Jumpfire -> QT Roll](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#156-jumpfire---qt-roll) | 部分（Run側の変換は済、速さの増分は未RE） | Discord |
| Divefire / Vaultfire / SJF・DJF・TJF・CRJF・RCJF | Jumpfire系の変種とDiscordの略号。**展開形は未確認なので推測で展開しない** | — | [§15.3 variants / Discord shorthand](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#153-variants--discord-shorthand)、[§15.4 観測speed（setup-specific）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#154-観測speedsetup-specific)、[§15.5 35.3°説は一般則ではない](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#155-353説は一般則ではない) | 未RE | Discord（Wiki略語一覧に無し） |

## 質問→参照先

| 知りたいこと | MASTERの節 | 元ソース |
|---|---|---|
| どの角度の坂なら走れるか・滑るか | [§2.7 接地・着地・坂角度のcode上の定義](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#27-接地着地坂角度のcode上の定義)、[§15.1 slopeでは速度とrotationを分ける](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#151-slopeでは速度とrotationを分ける) | [接地・壁・天井の判定][pp-collision] |
| Roll Boostの速度段階 | [§11.3 Roll Boost floors](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#113-roll-boost-floors)、[§11.6 Consecutive Roll restartのdecomp model](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#116-consecutive-roll-restartのdecomp-model)、[§11.9 Roll steering / ledge / exit](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#119-roll-steering--ledge--exit) | Movement Data |
| RC / RCV / RCJの仕組み | [§9 Grounded Cap Throw / Cap Throw Redirect](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#9-grounded-cap-throw--cap-throw-redirect)、[§12 Roll Cancel / IRC / RCJ / RCV / Motion RC](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#12-roll-cancel--irc--rcj--rcv--motion-rc) | [Wiki「Roll cancel」](https://smo.wiki/Roll_cancel) |
| Motion RCJが5f早いのはなぜか | [§12.5 Motion RC](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#125-motion-rc)、[§8.2.1 投げフレーム・種類・先行入力（game code）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#821-投げフレーム種類先行入力game-code) | [Cap Throwの種類・向き・投げフレーム・先行入力][pi-capthrow] |
| Jumpfireの条件 | [§15.2 Jumpfire](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#152-jumpfire)、[§15.3 variants / Discord shorthand](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#153-variants--discord-shorthand)、[§15.4 観測speed（setup-specific）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#154-観測speedsetup-specific)、[§15.5 35.3°説は一般則ではない](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#155-353説は一般則ではない) | Discord |
| RC後の着地で速度を保つには（Framethrow） | [§8.12 Framethrow（FT）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#812-framethrowft)、[§12.1 RC](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#121-rc) | Discord |
| 上り坂・下り坂のRollの加速と、stickで減速を半分にできる理由 | [§11.2.1 坂の上のRollの式](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#1121-坂の上のrollの式) | [PlayerActionSlopeSlideControl][odm-slopeslide] |
| Roll中のsteering（0.4·r·sin）とFacing追従5°/fr | [§11.9 Roll steering / ledge / exit](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#119-roll-steering--ledge--exit) | [PlayerActionSlopeSlideControl][odm-slopeslide] |
| slope slideの開始・速度・終了 | [§15.0 slope slide（Slope state）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#150-slope-slideslope-state) | [PlayerStateSlope][odm-slope] |
| Rollのnerveとcounter（Boostの間隔、Stand-up、減速終了の待ち） | [§11.1.1 Rolling stateの内部（nerveとcounter）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#1111-rolling-stateの内部nerveとcounter) | [1.0.0 Ghidra decompile（`re100_all.c`）][g100] |
| Roll 1f目・2f目の速度（Facing方向を床値へ、hop +10.5） | [§11.4 Roll 1f目の特殊性](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#114-roll-1f目の特殊性) | [1.0.0 Ghidra decompile（`re100_all.c`）][g100] |
| Roll Boostの式とcharged判定 | [§11.6 Consecutive Roll restartのdecomp model](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#116-consecutive-roll-restartのdecomp-model)、[§11.3 Roll Boost floors](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#113-roll-boost-floors) | [1.0.0 Ghidra decompile（`re100_all.c`）][g100] |
| Stand-upまでのframe（33 / 46 / 47）と、17以下でCrouchに戻る仕組み | [§11.9 Roll steering / ledge / exit](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#119-roll-steering--ledge--exit) | [1.0.0 Ghidra decompile（`re100_all.c`）][g100] |
| slope slideが始まる角度（>26°）と終わる角度（≤10°） | [§15.0 slope slide（`Slope` state）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#150-slope-slideslope-state)、[§2.7 接地・着地・坂角度のcode上の定義](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#27-接地着地坂角度のcode上の定義) | [1.0.0 Ghidra decompile（`re100_all.c`）][g100] |
| coyote中にRollを始められないのはなぜか | [§11.1 Crouch Roll](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#111-crouch-roll)、[§3.5 Crouch Coyote / Long Jump前の猶予](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#35-crouch-coyote--long-jump前の猶予) | [PlayerJudgeStartRolling][odm-startrolling] |
| 着地したframeのRoll Boostが速い理由と、frame perfectなBoostでも横へずれる理由 | [§11.4 Roll 1f目の特殊性](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#114-roll-1f目の特殊性)、[§11.2.1 坂の上のRollの式](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#1121-坂の上のrollの式) | [1.0.0 Ghidra decompile（`re100_all.c`）][g100]、[PlayerActionSlopeSlideControl][odm-slopeslide] |
| RCのhookとは何か（約5°・約81°横へ投げる理由） | [§12.3 Edge RC / RCV](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#123-edge-rc--rcv)、[§12.6 Long-fallでのoptimal RC](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#126-long-fallでのoptimal-rc)、[§3.11 Backflip / Sideflip](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#311-backflip--sideflip) | [1.0.0 Ghidra decompile（`re100_all.c`）][g100] |
| RCの線取り（坂の途中からRC、Bowser'sのstair） | [§12.3 Edge RC / RCV](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#123-edge-rc--rcv) | Discord |
| Goldfire Detachに要る坂の条件 | [§11.8 Goldfire](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#118-goldfire) | Discord |
| 速度上限（落下30・Roll 35）がQT rollの実用を決める例 | [§13.2 代表setup](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#132-代表setup) | Discord |

## 元ソース

ゲームコード解析の元ソースは、LunaKit RE（private、commit `0d3eb30`、SMO 1.0.0）と smo-practice-3（private、commit `b8da10a`、大半はSMO 1.3.0）。全体の一覧は[索引トップの元ソース一覧](../../README.md#元ソース一覧)。

[pi-capthrow]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/CapThrow.md
[pp-collision]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/collision.md
[pp-const-tsv]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst_table.tsv
[odm-slopeslide]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerActionSlopeSlideControl.cpp
[odm-slope]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateSlope.cpp
[g100]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c
[odm-startrolling]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeStartRolling.cpp
