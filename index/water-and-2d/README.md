# 水中・2D

Surface swim・水中GP・Underwater CB・水面走り、2D areaの移動と振り入力。

[← 索引のトップ（全カテゴリー）](../../README.md) ／ [本文 MASTER](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md)

MASTERは長いので、下の表のリンクから該当する節だけを読む。「RE裏付け」列は、**済** = ゲームコードで確認済み / **部分** = 一部だけ確認済み・定数の一致のみ・差異あり / **未RE** = まだゲームコードで確認していない / **—** = RE対象外。

## 用語


| 用語・略語 | 正式名と説明 | 内部名 | MASTERの節 | RE裏付け | 元ソース |
|---|---|---|---|---|---|
| カエル / Frog | Yの押下と解放を毎F交互に入れて水面の速さを保つ | `CapWorldTowerStage` | [§8.11.7 カエルの水面泳ぎと速度維持](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#8117-カエルの水面泳ぎと速度維持) | 済（1.3.0、実測あり） | [泳ぎの切り替え](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/a125532/docs/re/anyp-search-2026-12-24/astra-extras.md#L3-L5) |
| Water movement | 水泳全般 | `Swim` | [§16 Water Movement](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#16-water-movement) | 済（入水の分岐・各nerveの式・初速・減衰frame数は1.0.0で確認、[§16.10.1](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#16101-入水の処理100-code)） | Movement Data、[PlayerConst全615項目の既定値表][pp-const-tsv] |
| Surface CT | 水面でのCap Throw | `SwimSurfaceSpinCapSpeedMaxH`, `SwimSurfaceSpinCapFrame` | [§16.1 Surface Cap Throw](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#161-surface-cap-throw)、[Appendix B-2. PlayerConst既定値とMovement Data / Wikiの照合](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#b-2-playerconst既定値とmovement-data--wikiの照合) | 部分（2.5% = `SwimBrakeRateH` は1.0.0で済。frame数の1f差は未） | [PlayerConst全615項目の既定値表][pp-const-tsv] |
| Quick Swim / Power Swim | 水泳の加速テク | — | [§16.8 Quick Swim](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#168-quick-swim)、[§16.9 Power Swim](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#169-power-swim) | 未RE | Movement Data / Discord |
| Underwater GP / CB | 水中でのGP・GPJ・CB | — | [§16.6 Underwater GP / GPJ](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#166-underwater-gp--gpj)、[§16.7 Underwater CB](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#167-underwater-cb)、[§16.7.1 Surface-water Dive Cap Bounce](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#1671-surface-water-dive-cap-bounce) | 部分: GP・GPJは定数が一致（Appendix B-2）、CBは未RE（[§16.7.1](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#1671-surface-water-dive-cap-bounce)はエミュ実測1.3.0で `Swim` 1f経由・`20.00 / vy 24.0` を観測） | Discord |
| 水面走り | RF等の強制dash中に水面へ下降すると水面を走る | `PlayerJudgeStartWaterSurfaceRun` | [§16.13 Water surfaceからJump](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#1613-water-surfaceからjump)、[§4.10 Rocket Flower中の連続Triple Jump](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#410-rocket-flower中の連続triple-jump) | 部分 | [Rocket Flower中の連続Triple JumpとHosui][pp-rf] |
| 2D | 2D area（8-bit）の移動 | — | [§16A 2D Area Movement](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#16a-2d-area-movement)、[§16A.2 Internal state / collision](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#16a2-internal-state--collision)、[§16A.11 TAS optimization summary](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#16a11-tas-optimization-summary) | 未RE | [Wiki「2D moon」](https://smo.wiki/2D_moon)、[Wiki「8-Bit Galaxy」](https://smo.wiki/8-Bit_Galaxy) |
| 2Dの振り | 2Dでは振り = Jump trigger。hold counterが15から減る間はJump hold扱い | — | [§16A.12 2Dでの振り入力](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#16a12-2dでの振り入力) | 済 | [PlayerInputの判定関数一覧（ボタン / 振り）][pi-pi] |
| ICRC | Instant CRC（Wiki略語一覧に無し。MASTERのCRC節での表記） | — | [§16A.10 2D exit / ICRC](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#16a10-2d-exit--icrc)、[§22.1 CRCの概念](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#221-crcの概念)、[§22.2 Return teleport causes / timing](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#222-return-teleport-causes--timing) | 未RE | [Wiki「Cappy return cancel」](https://smo.wiki/Cappy_return_cancel) |
| 着水硬直（DamageLandWater） | 空中で被弾して水面へ落ちたときの硬直。step 41から泳ぐボタンで抜けられる（水中のDamageSwimはstep 51から） | `PlayerStateDamageSwim::isEnableCancel` | [§2.8 Marioのcode上のstate名と通称](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#28-marioのcode上のstate名と通称) | 済（nerveの対応は推定） | [1.0.0 一括decompile `re100_bulk.c`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c) |

## 質問→参照先

| 知りたいこと | MASTERの節 | 元ソース |
|---|---|---|
| カエルで着水後も14.57u/Fを維持するには | [§8.11.7 カエルの水面泳ぎと速度維持](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#8117-カエルの水面泳ぎと速度維持) | [泳ぎの切り替え](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/a125532/docs/re/anyp-search-2026-12-24/astra-extras.md#L3-L5) |
| Rocket Flower中にTJを連続させるには | [§4.10 Rocket Flower中の連続Triple Jump](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#410-rocket-flower中の連続triple-jump)、[§16.13 Water surfaceからJump](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#1613-water-surfaceからjump) | [Rocket Flower中の連続Triple JumpとHosui][pp-rf] |
| 水中・水面での移動 | [§16 Water Movement](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#16-water-movement) | Movement Data |
| 2Dで振るとどうなるか | [§16A.12 2Dでの振り入力](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#16a12-2dでの振り入力) | [PlayerInputの判定関数一覧（ボタン / 振り）][pi-pi] |
| Rollで入水して水面CTすると減衰が5%から2.5%になる理由、入水後9fのJumpとneutral | [§16.10 Falling / Rolling into Water](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#1610-falling--rolling-into-water)、[§16.13 Water surfaceからJump](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#1613-water-surfaceからjump)、[§16.1 Surface Cap Throw](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#161-surface-cap-throw) | [PlayerConst全615項目の既定値表][pp-const-tsv]、[stateごとに読むPlayerConst][pp-stateconst] |
| Lake・Seasideの波の高さはMarioが触れる水面に入るか | [§30.1.3 Seaside・Lakeの潮（OceanWave）とAirswim](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#3013-seasidelakeの潮oceanwaveとairswim) | [OceanWave][odm-oceanwave] |
| 入水したframeの分岐（FallIn / HeadIn / DiveIn）と初速13.65 / 13.8 / 14.805の出どころ | [§16.10.1 入水の処理（1.0.0 code）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#16101-入水の処理100-code) | [1.0.0 一括decompile `re100_bulk.c`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c) |
| 入水したframeにstickが無いと水平速度が0になるか | [§16.10.1 入水の処理（1.0.0 code）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#16101-入水の処理100-code)、[§16.13 Water surfaceからJump](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#1613-water-surfaceからjump) | [1.0.0 一括decompile `re100_bulk.c`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c) |
| 水面CTの2.5%減衰はどの定数か | [§16.10 Falling / Rolling into Water](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#1610-falling--rolling-into-water)、[§16.1 Surface Cap Throw](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#161-surface-cap-throw) | [1.0.0 一括decompile `re100_bulk.c`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c) |
| 入水後9fでJumpできる理由と、無効中に押したJumpの持ち越し | [§16.13 Water surfaceからJump](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#1613-water-surfaceからjump) | [1.0.0 一括decompile `re100_bulk.c`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c) |
| 水中の旋回 7.5 と Underwater Walking の 5.625 | [§16.14 underwater turn](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#1614-underwater-turn) | [1.0.0 一括decompile `re100_bulk.c`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c) |
| 潮の高さがNaNのとき、Marioは水中と判定されるか（Airswim） | [§30.1.3 Seaside・Lakeの潮（OceanWave）とAirswim](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#3013-seasidelakeの潮oceanwaveとairswim) | [1.0.0 グループ別decompile `re100_player.c`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c) |
| 被弾して水へ落ちた硬直から何frameで泳げるか | [§2.8 Marioのcode上のstate名と通称](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#28-marioのcode上のstate名と通称) | [1.0.0 一括decompile `re100_bulk.c`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c) |

## 元ソース

ゲームコード解析の元ソースは、LunaKit RE（private、commit `0d3eb30`、SMO 1.0.0）と smo-practice-3（private、commit `b8da10a`、大半はSMO 1.3.0）。全体の一覧は[索引トップの元ソース一覧](../../README.md#元ソース一覧)。

[pi-pi]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/PlayerInput.md
[pp-const-tsv]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst_table.tsv
[pp-rf]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/rocket-flower-continuous-triple-jump.md
[pp-stateconst]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/state_const_usage.tsv
[odm-oceanwave]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Play/Graphics/OceanWave.h
