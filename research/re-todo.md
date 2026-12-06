# 未RE作業リスト（SMO 1.0.0）

MASTERの記述をすべてRE結果で裏付けるために、まだゲームコードを解析していない項目の一覧。MASTER本文では該当箇所に `[未RE]` が付いている（`grep -n '未RE' SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md`）。

- 既存のRE結果: [LunaKit RE（commit `0d3eb30`）](https://github.com/Asitano-Syuyaku/Lunakit-private/tree/0d3eb30/research/re)。関数名・アドレスの索引は [RE README](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/README.md)。
- 優先度は、TASへの効き具合とMASTER内で参照される頻度からの目安。
- 「Wiki」列は、SMO Wiki（2026-12-07時点）で答えが得られるか。Wikiの記述だけで埋められる部分は既にMASTERへ `[Wiki]` として入っている。ここに残っているのはコード解析が必要なもの。
- 関数名の後のアドレスは、既存RE資料に記載があるものだけ。

## 優先度A（高）

| 項目 | MASTERの節 | 関係する関数・クラス | 現状 | Wiki |
|---|---|---|---|---|
| 地上の加減速・旋回（Walking accelerationの厳密式、Run中rotation、brake） | §3.1, §3.2, §3.4, §3.7, §6 | `PlayerStateRunHakoniwa`、`PlayerActionGroundMoveControl::updateNormalMove`（`0x41776c`） | 使う定数だけ判明 | Brakingの観測値（95°、1.4 u/fr²、11f、13f）のみ |
| jump初速の `v` の定義（`mVelocityFront` か水平速度か） | §4.3, §4.5.1, §4.8 | `PlayerActionVelocityControl`、`PlayerStateJump::appear` の速度の出どころ | RE資料は水平速度と書き、[推定] | 記載なし |
| Cappyの軌道（種類ごとの速度・距離・高さ、カーブ角6〜70°の効き方、10.332uの横ずれ、Spinthrowの軌道、Downthrow後の再投げ不可期間） | §8.0, §8.1〜8.5, §8.11, §10, §14, Appendix E | `HackCap` の投げnerve（`exeThrowSpiral` `0x403a1c` ほか） | hackcapは抽出データのみ [未検証] | 定性的な説明のみ（forward motion throwは「わずかにカーブ」） |
| HCTの可能期間・距離・斜めhoming、Spinthrowでhomingできない理由 | §8.7 | `HackCapStateThrowStay::isEnableAppendAttack`（`0x40bd74`）、`isEnableReThrowCap`（`0x481f98`） | 未解析 | 記載なし |
| Grounded CTのredirectと最初15fの5% decay | §9 | `PlayerStateSpinCap`（地上exe） | 未解析 | 定性的な説明のみ |
| Roll（1f目、tilt補間、坂の加速、再加速カウンタ） | §11.1, §11.2, §11.4, §11.5, §13 | `PlayerStateRolling`、`PlayerActionSlopeSlideControl` | 未解析 | 一部の観測値のみ |

## 優先度B（中）

| 項目 | MASTERの節 | 関係する関数・クラス | 現状 | Wiki |
|---|---|---|---|---|
| Sideflipの条件（最低速度、Turn中の受付frame） | §3.11 | `PlayerStateRunHakoniwa2D3D::tryTurnJump` | 未解析 | 95°・1.4・13fまで |
| LJで壁に当たったときの分岐（WallHitDownとwall slide、Wikiの「約55°」） | §3.10, §7.7 | LJ stateの壁判定 | WallHitDown判定が入ることまで確認 | 「約55°でwall slide」 |
| LJの補足（DirectRollingの全条件、連続LJ counterの効果、Dive着地のRoll/fall stun条件） | §3.10, §4.9 | `PlayerContinuousLongJump`、`PlayerJudgeDirectRolling` | 定数のみ | 閾値の数値なし |
| ledge grabの全条件、WJの連続制限、wall slide tracking | §7.7, §3.7 | `PlayerJudgeWallCatch`、`PlayerStateWallCatch`、`PlayerWallActionHistory` | 定数のみ | trackingは観測則のみ |
| CB refresh flagを戻す条件（first grounded frameでrefreshしない理由） | §3.8, §10.3.1 | `PlayerCapActionHistory`（`clearLandLimit` 以外） | 未解析 | 記載なし |
| GP（入力から空中停止までのframe、25f停止の定数、CT中のGP受付、早押しdownthrowの範囲） | §7.6, §8.5 | `PlayerStateHipDrop`、`PlayerStateSpinCap::isEnableCancelHipDrop` | 未解析 | 定性的な説明のみ |
| Spin判定 | §7.1 | `al::SpinInputAnalyzer` | 未解析 | — |
| 空中の水平vectoring | §5 | `PlayerActionAirMoveControl`（水平部分） | 縦方向だけ解析済み | — |
| collision・skew・clip | §15, §17〜§21 | `PlayerCollider::collide`、`calcResultVec*`、CollisionParts / Octree | 未解析 | — |

## 優先度C（低）

| 項目 | MASTERの節 | 関係する関数・クラス | 現状 |
|---|---|---|---|
| 入力無効タイマーを各stateが立てる条件と、Regaining Controlの各値との対応 | Appendix D | PlayerActorHakoniwa の各exe | 書き込み位置のみ |
| デモの細部（DemoTalkの更新範囲、skip guideのstep数、210 step待ちの条件、OCRC） | §29.5, §29.8, §29.9, §29.11 | StageScene のデモnerve、HakoniwaSequence | 未解析 |
| capture側のpuppet挙動 | §24.9 | `sendMarioDemo`、`sendTransferHack` | 未解析 |
| 2P Cappy | §22 | — | 未解析 |
| RNGのexampleと抽選処理の対応、outfit依存の経路 | §30.1, §30.3 | — | 未解析 |
| Moon上のTJ条件（6.93 / 90°）の実値 | §4.7 | `PlayerConstMoon` | コード上の倍率のみ |
| STAS中にゲームが認識する加速度センサーの個数 | §8.0, §25.2.1 | `getPadAccelerationDeviceNum` | 未確認 |
| 1.3.0以降のロードのframe構造 | §29.9 | — | 1.0.0のみ解析 |

## コードではなくデータ（romfs）の確認が必要なもの

| 項目 | MASTERの節 |
|---|---|
| `PlayerConst` / `PlayerConstMoon` の実値（WJのMoon 30f、Surface CTの1f差など。MASTERの値はコード上の既定値） | Appendix B-2, §7.7, §16.1 |
| どのreactionが何frame止めるか（`StopSceneFrame`） | §29.6 |
| Uncapture / Rainbow Spin / Ledge Release の定数 | Appendix B |
