# Glitch・Clip・Skew・CRC

Classic Skew・Slope Skew・RCC、各Clip・DSWC・見えない壁・地形collision、Upwarp、2P Cappy・CRC。

[← 索引のトップ（全カテゴリー）](../../README.md) ／ [本文 MASTER](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md)

MASTERは長いので、下の表のリンクから該当する節だけを読む。「RE裏付け」列は、**済** = ゲームコードで確認済み / **部分** = 一部だけ確認済み・定数の一致のみ・差異あり / **未RE** = まだゲームコードで確認していない / **—** = RE対象外。

## 用語


| 用語・略語 | 正式名と説明 | 内部名 | MASTERの節 | RE裏付け | 元ソース |
|---|---|---|---|---|---|
| Skew（Classic Skew） | 追跡されるMario positionがmodelに対してずれ、hit sensor群がその点の周りで回る現象 | — | [§17 Classic Skew](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#17-classic-skew)、[§17.1 定義](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#171-定義)、[§17.2 Skewの位置補正とrotation decay](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#172-skewの位置補正とrotation-decay)、[§17.3 2P Skew](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#173-2p-skew) | 未RE | [Wiki「Skew」](https://smo.wiki/Skew)、[actorの構成要素（clipping等）][actor-comp] |
| Roll Skew CT方向 | Roll Skew時のCT方向。一般則は未解明 | — | [§17.4 Roll SkewのCT方向は未解明](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#174-roll-skewのct方向は未解明) | 未RE | Discord |
| Slope Skew | 後期Discordでpitch / roll全般を指す研究用語 | — | [§18 Slope Skewという広い研究用語](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#18-slope-skewという広い研究用語) | 未RE | Discord |
| RCC | Roll cancel clip | — | [§19 RCC](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#19-rcc)、[§19.1 現行基本model](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#191-現行基本model)、[§19.3 後期RCC model](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#193-後期rcc-model)、[§32.2 RCC 1.2差](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#322-rcc-12差) | 未RE | [Wiki「Roll cancel clip」](https://smo.wiki/Roll_cancel_clip)、[actorの構成要素（clipping等）][actor-comp] |
| Surface Clip | 水と陸が壁に接する地点で行うclip | — | [§20.2 Surface Clip — current Wiki model](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#202-surface-clip--current-wiki-model) | 未RE | [Wiki「Surface clip」](https://smo.wiki/Surface_clip) |
| Seam / Ledge / Corner clip | 継ぎ目・崖・角のclip | — | [§20.3 Seam / Ledge / Corner](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#203-seam--ledge--corner) | 未RE | Discord |
| Cap Throw Clip | CTを使うclip | — | [§20.4 Cap Throw Clip](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#204-cap-throw-clip) | 未RE | [Wiki「Cap throw clip」](https://smo.wiki/Cap_throw_clip) |
| Rocket Flower Clip | RFを使うclip | — | [§20 Surface Clip / Rocket Flower Clip / DSWC / Seam / Ledge / Corner](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#20-surface-clip--rocket-flower-clip--dswc--seam--ledge--corner)、[§20.1 まとめて一mechanismにしない](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#201-まとめて一mechanismにしない) | 未RE | Discord |
| DSWC | thin-wall系clipのDiscord略号。**展開形は未確認なので推測で展開しない** | — | [§20.5 DSWC](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#205-dswc) | 未RE | Discord（Wiki略語一覧に無し） |
| OOB | Out of bounds | — | [§0 略語・基本用語](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#0-略語基本用語)、[§20.5 DSWC](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#205-dswc) | — | [Wiki略語一覧](https://smo.wiki/List_of_common_abbreviations) |
| Upwarp | Dive等で床の上へ押し上げられるwarp | — | [§21 Upwarp](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#21-upwarp)、[§21.1 Movement Data基準表](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#211-movement-data基準表)、[§21.2 high downward velocityの特殊test](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#212-high-downward-velocityの特殊test) | 未RE | Movement Data、[actorの構成要素（clipping等）][actor-comp] |
| 見えない壁（object由来） | Moon Kingdom地下の門 `MoonBasementFinalGate` の当たり判定が残る条件 | `MoonBasementFinalGate`, `BreakPillar4` | [§20.6 object由来の見えない壁（Moon Kingdom地下, 1.0.0 code）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#206-object由来の見えない壁moon-kingdom地下-100-code) | 済（1.0.0 code、エミュ未再現） | [smo-practice-3 月の国地下の見えない壁の解析](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/moon_basement_invisible_wall_opus.md) |
| 地形collision / KCL | octree・`CollisionParts`・KCL prismから三角形を戻す式 | `CollisionDirector`, `CollisionParts`, `KCollisionServer` | [§20.7 地形collisionのデータ構造（1.3.0 code）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#207-地形collisionのデータ構造130-code) | 部分（1.3.0 code） | [smo-practice-3 Collision View解析A](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/collision_view_sol_a.md) |
| CRC | Cappy return cancel。CappyがMarioの頭へteleportして戻る処理をcancelする | — | [§22 2P Cappy / CRC](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#22-2p-cappy--crc)、[§22.1 CRCの概念](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#221-crcの概念)、[§22.2 Return teleport causes / timing](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#222-return-teleport-causes--timing)、[§22.5 projection model](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#225-projection-model) | 未RE | [Wiki「Cappy return cancel」](https://smo.wiki/Cappy_return_cancel)、[PlayerInputの判定関数一覧（ボタン / 振り）][pi-pi] |
| OCRC | Odyssey Cappy return cancel。checkpoint warp後のforced returnで起きる | — | [§22.1 CRCの概念](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#221-crcの概念)、[§22.2 Return teleport causes / timing](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#222-return-teleport-causes--timing)、[§29.11 Checkpoint warpの条件とframe（1.0.0 code）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#2911-checkpoint-warpの条件とframe100-code) | 部分（OCRC自体はcode未確認） | [Checkpoint warpの条件とframe][sg-cp] |
| SCRC | Sloped Cappy return cancel | — | [§22.7 SCRC / distance generation](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#227-scrc--distance-generation) | 未RE | [Wiki「Cappy return cancel」](https://smo.wiki/Cappy_return_cancel) |
| S2W | Shake-to-win（CRCのtiming approach） | — | [§22.8 Timed vs S2W](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#228-timed-vs-s2w) | 未RE | [Wiki略語一覧](https://smo.wiki/List_of_common_abbreviations) |

## 質問→参照先

| 知りたいこと | MASTERの節 | 元ソース |
|---|---|---|
| Moon Kingdom地下の見えない壁はなぜ残るか | [§20.6 object由来の見えない壁（Moon Kingdom地下, 1.0.0 code）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#206-object由来の見えない壁moon-kingdom地下-100-code) | [smo-practice-3 月の国地下の見えない壁の解析](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/moon_basement_invisible_wall_opus.md) |
| RCCの現行model | [§19.1 現行基本model](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#191-現行基本model)、[§19.2 speed tunnelingだけではない](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#192-speed-tunnelingだけではない)、[§19.3 後期RCC model](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#193-後期rcc-model)、[§19.4 airborne 1f requirementは棄却](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#194-airborne-1f-requirementは棄却) | [Wiki「Roll cancel clip」](https://smo.wiki/Roll_cancel_clip) |
| Upwarpの条件 | [§21.1 Movement Data基準表](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#211-movement-data基準表) | Movement Data |
| CRCの種類とtiming | [§22 2P Cappy / CRC](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#22-2p-cappy--crc) | [Wiki「Cappy return cancel」](https://smo.wiki/Cappy_return_cancel) |
| 床・壁・天井は何度で分かれるか | [§2.7 接地・着地・坂角度のcode上の定義](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#27-接地着地坂角度のcode上の定義)、[§20.8 汎用actorの衝突処理（al::Collider）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#208-汎用actorの衝突処理alcollider-100-code) | [Angle.cpp（Decomp PR #1404）][dpr-1404-angle] |
| 動く足場が「動いている」と扱われる条件、乗っている物の運ばれ方 | [§20.7 地形collisionのデータ構造](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#207-地形collisionのデータ構造130-code)、[§5.5.2 Moving platform velocity inheritance](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#552-moving-platform-velocity-inheritance) | [CollisionParts.cpp（Decomp PR #1404）][dpr-1404-parts] |
| KCLの三角形の辺・角に球はどう当たるか | [§20.7 地形collisionのデータ構造](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#207-地形collisionのデータ構造130-code) | [KCollisionServer.cpp（Decomp PR #1404）][dpr-1404-kcl] |
| 縦横比を変えたobjectの当たり判定がずれる理由 | [§20.6 object由来の見えない壁](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#206-object由来の見えない壁moon-kingdom地下-100-code) | [CollisionParts.cpp（Decomp PR #1404）][dpr-1404-parts] |
| Marioの押し出し（Skew・clip）の仕組みはどこまで分かっているか | [§17 Classic Skew（冒頭のMarioの衝突の現状）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#17-classic-skew)、[§20.8 汎用actorの衝突処理（al::Collider）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#208-汎用actorの衝突処理alcollider-100-code) | [CollisionParts.cpp（Decomp PR #1404）][dpr-1404-parts] |

## 元ソース

ゲームコード解析の元ソースは、LunaKit RE（private、commit `0d3eb30`、SMO 1.0.0）と smo-practice-3（private、commit `b8da10a`、大半はSMO 1.3.0）。全体の一覧は[索引トップの元ソース一覧](../../README.md#元ソース一覧)。

[actor-comp]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/actor-system/03_components.md
[pi-pi]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/PlayerInput.md
[sg-cp]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/stage-gamedata/checkpoint.md
[dpr-1404-angle]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/Angle.cpp
[dpr-1404-parts]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/CollisionParts.cpp
[dpr-1404-kcl]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/KCollisionServer.cpp
