# 反映案: GP・Dive・Long Jump・壁（Wall Slide / Wall Jump / Ledge Grab）

- 作成: 2026-12-07。MASTERは編集していない。この案を人が確認してからMASTERへ貼る。
- 照合先: OdysseyDecomp master `696db2f`（LunaKit `research/OdysseyDecomp/`、LunaKit commit `3e71f89` で固定）。関数の状態は `data/file_list.yml` で確認した。
- PlayerActorHakoniwa（state遷移の本体）は decomp 未実装なので、遷移の順序は既存の LunaKit RE（`re-batch2/player-physics/exe_flows.md`、全命令から作った遷移トークン列、commit `0d3eb30`。このファイルは `3e71f89` まで変更なし）を使った。
- ラベル: decomp master の `Matching` 関数から読んだ挙動は `[Game code 1.0.0]`。ND（NotDecompiled）の関数に頼る意味づけ・frame境界の推定は `[Game code推定]`。PlayerConst の値はすべて**コード上の既定値**（romfs BYML `PlayerConst` / `PlayerConstMoon` の実値とは別）。
- 使った関数の状態: `PlayerStateHipDrop`・`PlayerJudgeStartHipDrop`・`PlayerStateLongJump`・`PlayerContinuousLongJump`・`PlayerJudgeDirectRolling`・`PlayerStateHeadSliding`・`PlayerJudgeWallHitDown`・`PlayerJudgeWallKeep`・`PlayerJudgeWallCatch`・`PlayerJudgeWallCatchInputDir`・`PlayerWallActionHistory`・`PlayerStateWallAir`・`PlayerStateNormalWallJump`・`PlayerJudgeLongFall`・`PlayerJudgeStartRolling`・`PlayerInput::isTriggerHipDrop / isTriggerHeadSliding / isTriggerRollingCancelHipDrop` は全関数 **Matching**。
  ND のまま: `PlayerStateNormalWallSlide`（全関数）、`PlayerStateWallCatch`、`PlayerStateSpinCap`、`PlayerActorHakoniwa`、`PlayerActionAirMoveControl`、`rs::moveDivingJump`・`rs::setupLongJumpVelocity`・`rs::calcAlongSkyFront`・`rs::judgeEnableWallKeepHistory`・`rs::findWallCatchPos`・`rs::findWallCatchPosWallHit`・`rs::isCollidedWallFace`、`PlayerInputFunction::isTriggerSubAction / isHoldSubAction`、`PlayerInput::isHoldSquat / isMoveDeepDown`、`PlayerColliderHakoniwa::getFallDistance`。
- 注意: MASTERは並行作業で行番号がずれているので、挿入先は節と既存文で示す。

リンクの省略記法（下の本文ではそのまま展開済み）:
`D/` = `https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/`、`RE/` = `https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/`

---

## 案1. LJで壁に当たったときの分岐（WallHitDownとwall slide、Wikiの「約55°」）

**疑問**: §3.10「1.0.0 codeではLJ中の壁接触にWallHitDown判定が入ることまでは確認済みだが、WallHitDownとwall slideの分岐条件（角度等）は未RE。両記述を併記し、角度条件はRE時に確認する。」／§7.7 表「LJ中の壁 | wall slideではなく激突bonk（§3.10）」

**挿入先**: §3.10 の `> **差異:**` ブロックの直後。あわせて §7.7 の表の「LJ中の壁」行を下の「§7.7表の置き換え案」に変える。

**追記本文**:

[Game code 1.0.0]（`PlayerJudgeWallHitDown::judge`、Matching）LJ中の壁接触は、空中共通の遷移（`tryChangeNerveFromAir`）で **WallHitDown（bonk）→ WallCatch（ledge grab）→ WallKeep（wall slide）** の順に判定される。bonkになるのは次をすべて満たすときだけ。

- 壁に触れている。壁のcollision codeが `NoActionWall` でない。
- 壁の法線を水平面へ射影したもの `n` と、Marioの前方向を水平にしたもの `f`（`rs::calcAlongSkyFront`、中身はND）について、**`n` と `−f` のなす角 ≤ `CollisionHitDownAngleH` 55°**（既定値）。つまり Marioの水平の向きが「壁へ正対する向き」から55°以内。

```cpp
// PlayerJudgeWallHitDown::judge（核心）
nH = 水平化(壁法線); f = calcAlongSkyFront(Mario);
return angleDeg(nH, -f) <= CollisionHitDownAngleH;   // 既定 55
```

55°より斜めに当たるとbonkせず、そのframeは続けてledge grab、wall slideの判定に進む。wall slide側（`PlayerJudgeWallKeep`、案11）は「Marioの向きと壁へ正対する向きのずれ ≤ `WallKeepDegree` 60°」を要求するので、**LJからwall slideに入れるのは、壁へのずれ角 θ が 55° < θ ≤ 60° のとき**（既定値）。さらにwall slideには**下降中であること**が要る（案11）ので、LJの上昇中（LJ開始から約24fまで）にこの角度で当たっても、その瞬間はslideせず壁に沿って動くだけ。θ ≤ 55° ならLJのどの時点でもbonk。

Wikiの「Long JumpでもMarioが壁に約55°で当たるとwall slideを始められる」は、この55°（`CollisionHitDownAngleH`）と一致する。`f` がFacingを水平にしたものと同じかは `calcAlongSkyFront` がNDなので [Game code推定]。壁法線が水平でない（斜めの壁）場合、bonk側は法線を水平化してから比べるが、wall slide側は法線をそのまま使うので、窓の幅は55〜60°からずれる。

RE裏付け: 一致（Wikiの「約55°」= `CollisionHitDownAngleH` 55°）。

元ソース: [PlayerJudgeWallHitDown.cpp L18–37](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeWallHitDown.cpp#L18-L37) / [PlayerConst.cpp L34（`CollisionHitDownAngleH` 55）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L34-L34) / [PlayerJudgeWallKeep.cpp L58–84（下降中・向きの条件）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeWallKeep.cpp#L58-L84) / [LunaKit RE `exe_flows.md` L215–216（`tryChangeNerveFromAir` の判定順）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/exe_flows.md#L215-L216)

**§7.7表の置き換え案**（「LJ中の壁」行）:

| LJ中の壁 | 壁へのずれ角 ≤ 55°（`CollisionHitDownAngleH`）でbonk。55°超ならledge grab判定、次に下降中かつ ≤ 60°（`WallKeepDegree`）ならwall slide（§3.10） |

**ラベル操作**: §3.10 の「WallHitDownとwall slideの分岐条件（角度等）は未RE」を「→ 解決（上記）」に。§7.7表の旧記述「wall slideではなく激突bonk」は消さずに `[旧記述: 角度条件なしの要約]` として残すか、置き換え案の後ろに「（旧: wall slideではなく激突bonk — 55°以内の場合だけ正しい）」を併記する。

---

## 案2. 連続LJ counterの効果

**疑問**: §3.10「連続LJ用の定数（`ContinuousLongJumpCount` 3 / `Timer` 15）が存在し、毎frame更新されるが、何に効くかは未解明。 [未RE]」

**挿入先**: §3.10 の上記の行の直後。

**追記本文**:

[Game code 1.0.0]（`PlayerContinuousLongJump`、Matching）連続LJ counterは**LJのanimation名を選ぶだけ**で、速度・高さには効かない。

```cpp
// LJ開始frame（PlayerStateLongJump::exeJump の初frame）
anim = {"JumpBroad","JumpBroad2","JumpBroad3",…}[count];  // 選んでから
count = (count + 1) % ContinuousLongJumpCount;            // 3 → 0,1,2 を循環
timer = 0;
// 毎frame（update）
if (count != 0 && ++timer >= ContinuousLongJumpTimer) { count = 0; timer = 0; }  // 15
```

LJの初速は `setupLongJumpVelocity(JumpInertiaRate, LongJumpMovePow, LongJumpSpeedMin, LongJumpInitSpeed, LongJumpJumpPow)` で決まり、counterを引数に取らない。クラスにcounterを外へ渡す関数は `getLongJumpAnimName` しかないので、物理への影響は無い。

`update` はMarioの毎frameの後処理で呼ばれる（既存RE）。条件なしに毎frame呼ばれるなら、LJ開始から15fでcounterは0に戻り、滞空が約50fあるLJを着地後すぐ続けても2段目のanimation（`JumpBroad2`）にはならないことになる。`update` の呼び出し条件は PlayerActorHakoniwa（ND）側にあり [Game code推定]。

元ソース: [PlayerContinuousLongJump.cpp L7–30](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerContinuousLongJump.cpp#L7-L30) / [PlayerStateLongJump.cpp L42–55](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateLongJump.cpp#L42-L55) / [LunaKit RE `layout_and_frame.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/layout_and_frame.md) §2.1（毎frameの後処理で `update`）

**ラベル操作**: 「何に効くかは未解明。 [未RE]」→「animation名だけに効く（上記）。」。`update` の呼び出し条件だけ `[Game code推定]` を残す。§3.10末尾「未解明」から「連続LJ counterの効果」を外す。

---

## 案3. DirectRolling（着地から直接Roll）の全条件

**疑問**: §3.10「着地時、速度 ≥ 14.5（`DashJudgeSpeed`）などの条件で着地から直接Roll（DirectRolling）」「未解明: DirectRollingの全条件」

**挿入先**: §3.10 の「着地時、速度 ≥ 14.5 …」の行の直後。

**追記本文**:

[Game code 1.0.0]（`PlayerJudgeDirectRolling::update`、Matching）DirectRollingは次を**すべて**満たすと成立する。

| 条件 | 内容 |
|---|---|
| ForceRunでない | Rocket Flower中など強制dash中は**不成立** |
| 何も持っていない | 運搬中は不成立 |
| 接地している | |
| 3D | 2Dモデル中は不成立 |
| **ZL/ZRをholdしている**（`isHoldSquat`） | crouch hold が必須 |
| **水平速度 ≥ `DashJudgeSpeed` 14.5** | velocityから重力方向の成分を除いた**大きさ**（Facing方向の成分ではない） |

```cpp
if (ForceRun || 運搬中 || !接地 || 2D || !isHoldSquat) return false;
return |velocity − 重力方向成分| >= DashJudgeSpeed;   // 既定 14.5
```

LJでは**着地したframeだけ**判定される（LJ stateが接地で終わったとき。成立しなければ通常の着地遷移）。Dive（§4.9）では毎frame最初に判定されるが、接地が条件なので実質は着地frame。`isHoldSquat` はNDで、既存REでは「ZLまたはZRのhold（2D areaではstick下も可）」。

元ソース: [PlayerJudgeDirectRolling.cpp L25–33](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeDirectRolling.cpp#L25-L33) / [PlayerConst.cpp L68（`DashJudgeSpeed`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L68-L68) / [LunaKit RE `exe_flows.md` L83–84（LJの着地）・L74–75（Dive）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/exe_flows.md#L74-L84)

**ラベル操作**: §3.10「未解明」から「DirectRollingの全条件」を外す。

---

## 案4. Dive着地のRollとcrouch holdの関係

**疑問**: §4.9「着地時にZL/ZRをholdしていればRollになる。ただし十分な前方速度がある場合だけ（Rollingページ。閾値の数値はWiki記載なし）。code側の『速度 ≥ 14.5（`DashJudgeSpeed`）などの条件でDirectRolling』とcrouch holdの関係は未RE。」

**挿入先**: §4.9 の上記の行の直後。

**追記本文**:

[Game code 1.0.0] Dive着地のRollは案3のDirectRollingそのもので、**ZL/ZR hold と 水平速度 ≥ 14.5 の両方**が要る（§3.10）。Dive着地時の判定順は DirectRolling → 強制slope → 強制Roll → 砂 → 立てるならSquat → 水 → pole → 天井grab → bonk → 空中時間満了でFall。Wikiの「十分な前方速度」は水平速度14.5（既定値）にあたる。Diveの水平速度は通常20から始まり（案6）、stickを後ろに入れると減る（brake 0.5/f）ので、着地までに14.5未満へ落とすとZL holdしていてもRollにならず、Squatになる [Game code推定: brakeの効き方は `moveDivingJump`（ND）]。Rocket Flower中はZL holdと速度があってもDirectRollingは出ない。

RE裏付け: 一致（Wiki「ZL/ZR hold + 十分な速度」）。

元ソース: [PlayerJudgeDirectRolling.cpp L25–33](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeDirectRolling.cpp#L25-L33) / [LunaKit RE `exe_flows.md` L74–75（`exeHeadSliding` の判定順）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/exe_flows.md#L74-L75)

**ラベル操作**: 「crouch holdの関係は未RE」→「解決（§3.10 DirectRolling）」。

---

## 案5. 長い落下後のfall stun（Dive）

**疑問**: §4.9「長い落下の後、前方momentumが足りないとfall stunになる。」（Wiki、code上の条件の記載なし）／re-todo「Dive着地のRoll/fall stun条件」

**挿入先**: §4.9 の上記の行の直後。

**追記本文**:

[Game code 1.0.0]（`PlayerJudgeLongFall::judge`、Matching）長い落下の判定は「落下距離 ≥ `LongFallDistance` **3000**（既定値）」。死亡中・2D・Bind中・capture中は不成立。落下距離はcollider側（`PlayerColliderHakoniwa::getFallDistance`、ND）が数えるので、どこから測るか（最高点か、Dive開始点か）は [未RE]。このjudgeを着地のどこで使い、DirectRolling（案3）とどちらが先かは PlayerActorHakoniwa（ND）にあり [未RE]。Wikiの「前方momentumが足りないとstun」は、DirectRolling（ZL hold + 水平速度14.5以上）が成立すればstunの着地処理を通らない、という形なら説明できるが、確認していない [Game code推定]。

元ソース: [PlayerJudgeLongFall.cpp L18–32](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeLongFall.cpp#L18-L32) / [PlayerConst.cpp L279（`LongFallDistance`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L279-L279)

**ラベル操作**: 新規文は `[Game code 1.0.0]`（閾値）＋ `[未RE]`（使われ方）。re-todoへ「fall stun（`PlayerJudgeLongFall` の使用箇所と落下距離の起点）」を残す。

---

## 案6. Diveの初速の作り方と落下の速さ（PlacidMinkの回答）

**疑問**: §4.9「terminal downward velocity自体はnormal Fallingと同じという回答だが、Diveの方がgravityが強いためterminalへ早く到達する。」（[Discord practical]、code上の確認なし）

**挿入先**: §4.9 の `[Game code 1.0.0] Diveのcode stateは HeadSliding。…` の段落の直後。

**追記本文**:

[Game code 1.0.0]（`PlayerStateHeadSliding::exeDive`、Matching）Dive開始frameの速度は次のように作られる。

```cpp
(vV, vH) = 速度を重力方向と水平に分ける;
dir = normalize(vH);  if (vH == 0) dir = Facing;
if (vV が下向き) vV = 0;            // 上昇中の成分は残す
velocity = dir * HeadSlidingSpeed(20) + 上 * HeadSlidingJump(28) + vV;
// 以後毎frame: moveDivingJump(accel 0, brake 0.5, max 20, min 2.5, side 0.125,
//                             gravity HeadSlidingGravityAir 2, 落下上限 FallSpeedMax 35)
```

- **水平速度は常に20に置き直される**（それまでの速さは向きだけ使う）。Diveに入るのはGP（`HipDrop`）の Start / Fall からだけで、GP開始時に速度は0にされ、GP中は重力方向にしか速度が付かない（案7）。なのでDiveの向きは通常 **Facing** になる。Dive入力時にstickでFacingが回るかは PlayerActorHakoniwa（ND）側で [未RE]。
- 縦: GP Fall中（下向き45）でも0に戻してから28を足すので、**Dive初速vYは常に28**（初frameの重力2で観測26）。
- 前方への加速度は0（stick前で速くならない）。
- 落下の上限は通常落下と同じ `FallSpeedMax` **35**、重力は **2**（既定値。通常Jumpの `JumpGravity`・空中の `GravityAir` は1.5）。PlacidMinkの「terminalは通常と同じ、重力が強いので早く着く」と一致。peak 13f・開始高度へ戻るのが約26fは、28から2ずつ減る式（26, 24, …, 2, 0）と合う。
- Dive入力（`isTriggerHeadSliding`）は Y/X の押した瞬間、**または振り（どちらかの手）**。

RE裏付け: 一致（PlacidMink 2024-08-18、terminal同じ・重力が強い）。`moveDivingJump` の中身（cap と side accel の計算順、§33「Dive cap calculation order」の約20.0004）はNDで [未RE]。

元ソース: [PlayerStateHeadSliding.cpp L45–76](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateHeadSliding.cpp#L45-L76) / [PlayerConst.cpp L278（`FallSpeedMax`）・L399–404（`HeadSliding*`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L399-L404) / [PlayerInput.cpp L90–99（`isTriggerHeadSliding`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerInput.cpp#L90-L99)

**ラベル操作**: PlacidMinkの段落に `RE裏付け: 一致` を付ける。§33「Dive cap calculation order」は `[未RE]` のまま。

---

## 案7. Diveと壁（bonkの角度、wall slide・ledge grabしない）

**疑問**: §4.9「壁に当たるとbonk（一致）」、§7.7 Wiki「wall slideは…Roll中・Dive中を除く」。bonkの角度条件は未記載。

**挿入先**: §4.9 の「Dive animationは着地までcancel不可。壁に当たるとbonk（一致）。」の直後。

**追記本文**:

[Game code 1.0.0] Dive中の壁は `PlayerJudgeWallHitDown`（案1と同じjudge）だけで判定される。**壁へのずれ角 ≤ 55°（`CollisionHitDownAngleH`）ならbonk、それより斜めならbonkせず壁に沿って進む**。Diveの遷移にはledge grab（WallCatch）とwall slide（WallKeep）の判定が**無い**ので、Diveはどの角度でもwall slide・ledge grabにならない（Wikiの「Dive中を除く」と一致）。壁のcollision codeが `NoActionWall` ならbonkしない。

元ソース: [PlayerJudgeWallHitDown.cpp L18–37](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeWallHitDown.cpp#L18-L37) / [LunaKit RE `exe_flows.md` L74–75（`exeHeadSliding` の判定列に WallCatch / WallKeep が無い）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/exe_flows.md#L74-L75)

**ラベル操作**: 新規。Wikiの「Dive中を除く」に `RE裏付け: 一致` を付けてよい。

---

## 案8. GPの空中停止（25f）と落下

**疑問**: §7.6「未解明: … 25fの空中停止のcode定数」、表「空中停止 | vY 0 を25f | [Movement Data]」

**挿入先**: §7.6 の数値表の直後。

**追記本文**:

[Game code 1.0.0]（`PlayerStateHipDrop`、Matching）GPは3つのnerveで進む。

| nerve | 処理 | 終わり |
|---|---|---|
| `Start`（空中停止） | 初frameに**速度を0**にし、Marioの上方向を重力の逆へ揃える（傾きが `CollisionResetLimit` 20°を超えていたら姿勢resetのtriggerも立てる）。以後**速度も重力も加えない** | animation `HipDropStart` が終わったら `Fall` |
| `Fall` | 初frameに `HipDropSpeed` 45、毎frame `HipDropGravity` 45 を重力方向へ足し、`HipDropSpeedMax` 45 で止める → **Fall初frameから下向き45で一定** | 接地（`isOnGroundRunAngle`）で `Land` |
| `Land` | 着地反動。地面に立っている間は地面へ押し付ける | animation `HipDropLand` が終わるか、足場を失ったらstate終了 |

**空中停止の長さはPlayerConstではなく `HipDropStart` animationの長さ**で決まる（animationはromfs側のデータなので、Movement Dataの25fをコードから確かめることはできない [未RE]）。Start中は速度0のまま動かないので、GP開始時の水平速度はすべて失われる（WikiのGP/SPがmomentumを消すと一致）。

- GP中Diveの受付は `Start` と `Fall`（`isEnableHeadSliding`）、GP着地cancelは `Land` のstep 5〜30（`isEnableLandCancel`）、移動・CT・通常Jumpは `Land` のstep ≥ 24（`isEnableMove`）。既存の記述と一致。
- 入水判定は `Start` 中は無効、`Fall` の2frame目（step ≥ 1）から有効。
- `Fall` 中にZL/ZRをholdしたまま物に当たる（衝突trigger、decomp未命名）と `HipDropReaction` animationになり、GP攻撃判定は最大8f（`HipDropMsgInterval`）止まる [Game code推定: triggerの意味]。

元ソース: [PlayerStateHipDrop.cpp L102–122（`exeStart`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateHipDrop.cpp#L102-L122) / [L124–151（`exeFall`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateHipDrop.cpp#L124-L151) / [L153–179（`exeLand`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateHipDrop.cpp#L153-L179) / [L51–88（受付の判定）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateHipDrop.cpp#L51-L88) / [PlayerConst.cpp L390–398](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L390-L398)

**ラベル操作**: 表の「空中停止 | vY 0 を25f」に `RE裏付け: 一致（vY 0、重力なし）。長さはanimation依存で [未RE]` を付ける。「落下 −45」に `RE裏付け: 一致（Fall初frameから45）`。§7.6「未解明」の「25fの空中停止のcode定数」→「定数ではなく `HipDropStart` animationの長さ（romfs、[未RE]）」に書き換え。

---

## 案9. GP入力から空中停止までのframe、「Falling 1f必須」説、CT中のGP受付

**疑問**: §7.6「GP入力から空中停止開始までのframe（§8.5の『GPはinput後さらに1f』説）」／§8.5「GPはthrow animation終了まではGP input自体を受け付けない…」「Xiivlerは『GP前にFallingを1f踏む必要があると思う』」「[未RE] CT中のGP受付（`PlayerStateSpinCap::isEnableCancelHipDrop`）とGP開始までのframe」

**挿入先**: §8.5 の `[未RE] CT中のGP受付…` の段落の直前。

**追記本文**:

[Game code 1.0.0]（`PlayerJudgeStartHipDrop::judge`、Matching）GPの開始判定は「3D、**ZL/ZRを押した瞬間**（`isTriggerHipDrop`、holdではなくtrigger）、地面までの高さ ≥ `HipDropHeight` 40」だけ。Jumpの5f先行入力（`PreInputJump`）のようなGP用の先行入力judgeは、Marioの遷移列に現れない [Game code推定: 遷移列からの判断]。

[Game code 1.0.0]（既存REの遷移列）CT（SpinCap）中は、`isEnableCancelHipDrop` が真のframeにだけGP判定を評価し、成立すれば**SpinCapから直接HipDropへ**移る。

```cpp
// exeSpinCap（遷移の抜粋）
if (mStateSpinCap->isEnableCancelHipDrop() && updateJudge(StartHipDrop))   // GP判定はこの区間だけ
    setNerve(HipDrop);                                                       // Fallを経由しない
```

- このため、**GP受付区間より前に押したZLは捨てられる**（triggerはそのframeだけ有効で、溜めておく仕組みが無い）。PlacidMinkの「throw animation終了まではGP input自体を受け付けない」は、この「区間外のtriggerは評価されない」で説明できる。Crouch/Spin側がholdで受け付けるかは今回読んでいない。
- **Fallingを1f踏む必要はない**: コード上はSpinCap → HipDropの直接遷移がある。Xiivlerの「Falling 1f必須」説はこの遷移列と合わない。ただし受付区間 `isEnableCancelHipDrop` がCTの何frame目から開くかは `PlayerStateSpinCap`（ND）にあり [未RE]。
- 「input後さらに1f」: GPのnerveは入力frame F の遷移判定で切り替わるが、そのframeのMarioの移動は元のstateで済んでいる。`HipDrop` の `Start` 初frame（速度0）が走るのは F+1 [Game code推定: nerve切替の実行タイミング]。これはGPに限らずstate切替一般に当てはまるので、Crouch/Spinとの1f差の説明としては「GPだけtriggerを溜められない」方が主因と考えられる [推定]。

元ソース: [PlayerJudgeStartHipDrop.cpp L14–19](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeStartHipDrop.cpp#L14-L19) / [PlayerInput.cpp L83–88（`isTriggerHipDrop`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerInput.cpp#L83-L88) / [LunaKit RE `exe_flows.md` L110–111（`exeSpinCap`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/exe_flows.md#L110-L111)

**ラベル操作**: §8.5のXiivler説に `RE裏付け: 差異（コードはSpinCap→HipDropを直接遷移。Falling不要）` を付ける（説自体は消さない）。PlacidMinkの説明に `RE裏付け: 一致（GP判定はtriggerのみ・区間外は評価されない）`。`isEnableCancelHipDrop` の区間は `[未RE]` のまま。

---

## 案10. GP Rollの厳密条件

**疑問**: §7.6「GP Roll: GP着地中にRoll条件（crouch入力）でRollingへ」「未解明: … GP Rollの厳密条件」

**挿入先**: §7.6 「派生」の「GP Roll」の行の直後。

**追記本文**:

[Game code 1.0.0]（`PlayerJudgeStartRolling::judgeCancelHipDrop` / `PlayerInput::isTriggerRollingCancelHipDrop`、Matching）GP Rollは次を満たすと成立する。

- 何も持っていない、3D、**地面に触れている**、足元が強制slide床でない。
- 入力: **ZL/ZRをhold**（足元が強制Roll床なら不要）、かつ **Y/Xを押した瞬間、または振り（どちらかの手）**。

判定はGPの `Land` 中に、GPJ（先行入力Jump）の次に行われる。`Land` のstep 5〜30（`isEnableLandCancel`）の中だけか、Land全体かは遷移列の並びからは断定できない [Game code推定]。初速30（§11.2）は既存の記述どおり。

元ソース: [PlayerJudgeStartRolling.cpp L17–26](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeStartRolling.cpp#L17-L26) / [PlayerInput.cpp L129–142](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerInput.cpp#L129-L142) / [LunaKit RE `exe_flows.md` L77–78（`exeHipDrop`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/exe_flows.md#L77-L78)

**ラベル操作**: 「GP Rollの厳密条件」→ 入力と地面の条件は解決。受付区間だけ `[Game code推定]` を残す。Wikiの「着地後crouch hold + X/Y」に `RE裏付け: 一致（振りでも可）`。

---

## 案11. Wall Slide開始の全条件（WallKeep）

**疑問**: §7.7表「Wall Slide開始 | 壁に対して `WallKeepDegree` 60° 以内、`WallKeepFrame` 3f 押し付け」、Wikiのwall slide開始条件（空中で壁へ押し付ける）。

**挿入先**: §7.7 の表の直後（Wikiの段落の前）。

**追記本文**:

[Game code 1.0.0]（`PlayerJudgeWallKeep::update`、Matching）wall slideに入る判定は、毎frame次を**すべて**満たすと成立する（既定値）。

| # | 条件 |
|---|---|
| 1 | 3D、ForceRun（Rocket Flower等）でない |
| 2 | 下からブロックを叩いた（UpperPunch）後 `WallInhibitAfterPunch` **10f** 以上たっている [Game code推定: counterの意味] |
| 3 | 下に地面が見えているなら、その高さ ≥ `WallHeightLowLimit` **120** |
| 4 | 地面に触れていない、壁に触れている、壁のcollision codeが `NoWallKeepWall` でない、運搬物がwall slideを許す |
| 5 | **wall slide履歴の判定**（`judgeEnableWallKeepHistory`、案13）を通る |
| 6 | **下降中**（速度の向きが重力側） |
| 7 | 向き: **Marioの前方向が壁へ正対する向きから60°以内**（`WallKeepDegree`）。さらに、stickが壁から離れる側で、壁法線から60°〜90°の向き（斜め外向き）なら不成立。stickなし・壁へ向かうstick・壁から真っ直ぐ離れるstick（法線から60°以内）は通す（コードどおり。意図は不明） |
| 8 | 水平速度が0でない（> 0.001） |
| 9 | 足元から高さ120の位置から壁の方向へ77の線が壁に当たる（**壁がMarioの胸の高さまである**） |
| 10 | 壁の面に当たっているなら成立。辺・角に当たっている場合は、左右50の位置の壁の向きが今の壁から水平に20°（`WallFollowAngleH`）・縦に30°（`WallFollowAngleV`）以内であること（collisionの境界がある所は除く） |

7は、特定の行動trigger（decomp未命名）が立っているframeだけ「Facing」の代わりに「stickを深く倒した向き」で判定する [Game code推定: どの行動で立つかは未RE]。

**このjudgeは1frameの判定で、frame数を数えない**。`WallKeepFrame` 3 と `GravityWallSlide` 0.5 はjudgeでは使われておらず、wall slide本体（`PlayerStateNormalWallSlide`、`Keep` → `Slide` の2 nerve、全関数ND）で使われると推定される [Game code推定]。

TASで効く点:
- **上昇中はwall slideに入らない**（条件6）。壁に当たっても上昇中は壁沿いに動くだけで、下降に転じたframeから判定される。
- 低い壁・壁の上端付近（条件9）や、地面から120未満の高さ（条件3）ではslideしない。
- LJは条件7の60°とbonkの55°の間だけslideできる（案1）。Diveにはこの判定自体が無い（案7）。

RE裏付け: 差異（MASTER表の「3f押し付け」はjudgeには無い。3fの使われ方は [未RE]）。

元ソース: [PlayerJudgeWallKeep.cpp L37–152](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeWallKeep.cpp#L37-L152) / [PlayerConst.cpp L282–292](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L282-L292)

**ラベル操作**: §7.7表の「Wall Slide開始」行を「上の表（`PlayerJudgeWallKeep`）。`WallKeepFrame` 3f はjudge外で [Game code推定]」に。`GravityWallSlide` の [Game code推定] は維持（NormalWallSlideがND）。

---

## 案12. Wall Jumpの方向・速度・入力無効

**疑問**: §7.7 Wiki「WJは壁から直角に固定速度で離れる」、表「WJ後入力無効 25f（`WallJumpInvalidateInputFrame`）。[Movement Data] はMoonで30f」

**挿入先**: §7.7 の表の直後（案11の後）。

**追記本文**:

[Game code 1.0.0]（`PlayerStateNormalWallJump::exeJump`、Matching）WJの初frame:

```cpp
dir = −Facing;                            // 壁へ向かうflagは常にfalse → 必ず反転
velocity = dir * WallJumpHSpeed(8.6);     // それまでの速度を捨てて置き直す
Marioの向き = dir;                         // 壁と反対を向く
AirMoveControl.setup(100, WallJumpHSpeed 8.6, 延長0, WallJumpPower 23,
                     WallJumpGravity 0.95, WallJumpInvalidateInputFrame 25, 0);
```

- 水平速度は**slide中のFacingの逆向きに8.6固定**、縦23・重力0.95・hold延長なし（観測22.05と一致）。空中の水平cap 8.6（Movement Dataのfall cap 8.6と一致）。
- Wikiの「壁から直角に離れる」は、slide中にFacingが壁法線へ合わせられていれば成り立つ。slide中のFacingの扱いは `PlayerStateNormalWallSlide`（ND）で [未RE]。
- 25fの入力無効は `setup` の6番目の引数として渡される。`PlayerActionAirMoveControl`（ND）の中でどう効くか（stick無効か、加速だけ無効か）は [Game code推定]。
- WJ後に別の壁でslide条件（案11）を満たすと、WallAir stateの中で再びslideへ戻る（壁→壁の連続WJ）。
- wall slide中のCTでは、Marioが壁と反対を向き、**WJと同じように履歴へ記録される**（案13）。

元ソース: [PlayerStateNormalWallJump.cpp L34–78](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateNormalWallJump.cpp#L34-L78) / [PlayerStateNormalWallJump.h L37（`mIsJumpTowardsWall = false`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateNormalWallJump.h#L37-L37) / [PlayerStateWallAir.cpp L57–99](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateWallAir.cpp#L57-L99)

**ラベル操作**: 表の「Wall Jump」行に `RE裏付け: 一致（8.6固定・23/0.95）`。Wikiの「固定速度で離れる」に `RE裏付け: 一致（速度を置き直す）`、「直角」は `[未RE]`（slide中のFacing）。

---

## 案13. WJの連続制限（回数）とwall slide tracking、WJ履歴のreset条件

**疑問**: §7.7「WJ履歴 | 連続WJの制限は履歴で管理され…」「未解明: … WJ制限の具体的回数・条件」、Wikiのwall slide tracking（観測則、「仕組みはよく分かっていない」）、§10.3.1「WJ側flag: landing/ground movement/poleではresetされるがledgeではresetされない…very bouncy objectでreset」

**挿入先**: §7.7 の Wiki「wall slide tracking」の箇条の直後。

**追記本文**:

[Game code 1.0.0]（`PlayerWallActionHistory`、Matching）wall slideの履歴は**回数を数えない**。持っているのは次の2件だけ。

| 記録 | いつ書くか | 内容 |
|---|---|---|
| WJ記録 | WJした瞬間 | その時のMarioの位置と、触れている壁の法線 |
| 〃 | **wall slide中のCT** | Marioの位置より**20下**の点と、壁の法線（WJと同じ欄に上書き） |
| 離脱記録 | WJせずにslideが終わったとき（滑り落ち・壁が切れた等） | その時の位置と、slide開始時の壁法線 |

新しい記録は前の記録を上書きするので、「何回までWJできる」という上限は無い。次にslideできるかは、wall slide開始判定（案11の条件5）が `judgeEnableWallKeepHistory(Mario, 履歴, 今の位置, 今の壁法線, Tall 160)` で決める。Wikiの観測則（前回WJより高い位置ではslideできない、距離で減衰、壁の角度で変わる）はこの関数の中身にあたるが、関数がNDなので式は [未RE]。CTの記録が20下になるので、slide中CTの後は「前回WJより高い所」の基準が20厳しくなると考えられる [Game code推定]。

履歴を消す条件:
- **地面に触れたframe**（`update` が接地を見て消す）。
- 開始時に消すstate: **PoleClimb、GrabCeil（天井grab）、Swim、DamageSwim、Bind、Hack（capture）**。
- **WallCatch（ledge grab）では消さない**。

Wiki（§10.3.1）の「landing・poleでreset、ledgeではresetされない、trampoline/taxi/umbrella等のbouncy objectでreset」は、この消す条件と一致する（bouncy objectがBind stateを通るかは [Game code推定]）。ただしこのクラスが持つのはwall slide判定用の位置と法線だけで、Cap Bounceの可否を直接持つflagは無い。§10.3.1の「WJ側flag = `PlayerWallActionHistory`」という対応は、CB abilityとの関係まで含めると [要再検証]。

元ソース: [PlayerWallActionHistory.cpp L7–36](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerWallActionHistory.cpp#L7-L36) / [PlayerStateWallAir.cpp L57–89（記録する箇所）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateWallAir.cpp#L57-L89) / [PlayerJudgeWallKeep.cpp L48–50（履歴判定の呼び出し）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeWallKeep.cpp#L48-L50) / [LunaKit RE `exe_flows.md` L38–126（各stateの開始時の `reset`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/exe_flows.md#L38-L126)

**ラベル操作**: 「WJ制限の具体的回数」→「回数制限は無い（履歴は最後の1件）」で解決。wall slide trackingの式は `[未RE]`（`judgeEnableWallKeepHistory`）のまま。§10.3.1の `RE裏付け: 一致（別flagであること）` に「`PlayerWallActionHistory` はwall slide判定用の位置・法線で、CB flagそのものではない [要再検証]」を追記。

---

## 案14. Ledge Grab（空中）の条件

**疑問**: §7.7「未解明: ledge grab判定の全条件」、表「Ledge Grab | `WallCatchDegree` 43°、`WallCatchHeightBottom` 150、`WallCatchHeightEdgeTop` 120 等」

**挿入先**: §7.7 の「未解明」の行の直前。

**追記本文**:

[Game code 1.0.0] ledge grabの判定は2つある。

**(a) 空中で壁に当たったとき**（`PlayerJudgeWallCatch`、Matching。Jump・LJ・CT・WallAir などの空中遷移で使う）:
- 何も持っていない、3D、ForceRunでない、**風などの外力を受けていない**、壁に触れていて地面に触れていない、壁のcodeが `NoWallGrab` でない。
- 探す向きはMarioのFacing（特定の行動trigger中だけstickを深く倒した向き）。動く壁ならその移動量を足した位置から探す。
- 実際に掴める縁かは `findWallCatchPos` に `WallKeepDegree` 60°、`WallCatchDegree` 43°、`WallCatchHeightEdgeTop` 120、`WallCatchHeightBottom` 150、`CollisionRadius` 55 / `CollisionRadiusStand` 45 を渡して判定する。この関数はNDなので、角度・高さの具体的な意味（例: 60°が壁への向き、43°が縁の上面の傾き）は [Game code推定]。

**(b) 足場から出たとき**（`PlayerJudgeWallCatchInputDir`、Matching。Wait stateでは最初に、Fall stateでは `isValidWallCatch` のときに判定）:
- 何も持っていない、3D、ForceRunでない、外力なし、地面に触れていない、**下の地面が20以下の近さなら不成立**。
- 探す向き: **stickを入れていればstickの向き**。stickなしなら、壁に触れていれば壁の中へ向かう向き、触れていなければ**Facingの逆（背中側）**。その向きへ**75**。
- 最後に立っていた床が滑る床（collision codeの skate。氷などと推定 [Game code推定]）だった場合は、stickなしで壁にも触れていなければ判定しない。探す距離は、探す向きと逆へ動いている速さの分だけ短くなる（75 + min(探す向き・速度, 0)）。
- 掴める縁かは `findWallCatchPosWallHit`（ND）が `WallKeepDegree` 60°ほか(a)と同じ値で決める。
- おたすけモード（Kids mode）では追加で、空中5f以上・下の地面が600以上離れている（または無い）とき、最後に立っていた足場の方向へ200まで探す。

§3.7 Waiting-state Coyoteの「Facingがedgeへ向きすぎるとledge grabになる」は(b)で説明できる。stickなしでedgeの外へ向いて立つと、背中側（= 足場側）を探して縁が見つかるので掴む。足場の方を向く（backwards Facing）と背中側は空中なので掴まない。境目の角度は `findWallCatchPosWallHit` に渡す `WallKeepDegree` 60°と推定 [Game code推定]。

元ソース: [PlayerJudgeWallCatch.cpp L35–64](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeWallCatch.cpp#L35-L64) / [PlayerJudgeWallCatchInputDir.cpp L46–121](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeWallCatchInputDir.cpp#L46-L121) / [L131–150（足場と滞空の記録）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeWallCatchInputDir.cpp#L131-L150) / [PlayerConst.cpp L293–296](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L293-L296) / [LunaKit RE `exe_flows.md` L65–66（Fall）・L119–120（Wait）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/exe_flows.md#L65-L120)

**ラベル操作**: §7.7「ledge grab判定の全条件」→「入口の条件は解決（上記）、縁の幾何判定（`findWallCatchPos*`）は [未RE]」。§3.7の「Facingがedgeへ向きすぎるとledge grab」に `RE裏付け: 一致（背中側75を探す。閾値は [Game code推定] 60°）`。§33「Waiting-state Coyote」の追記にも同じ1行を足す。

---

## 対象範囲で解決できなかった疑問（理由）

| 疑問 | §  | 理由 |
|---|---|---|
| LJ前coyote（§3.5）のcode上の扱い | §3.10 | Run / Squat のcoyote処理は `PlayerStateRunHakoniwa`・PlayerActorHakoniwa（ND） |
| Dive cap計算順（約20.0004） | §33 | `rs::moveDivingJump` がND |
| CT中のGP受付区間（`isEnableCancelHipDrop`）・早押しdownthrowの範囲 | §8.5 | `PlayerStateSpinCap` がND |
| wall slide中の重力・`WallKeepFrame` 3f・slide中のFacing | §7.7 | `PlayerStateNormalWallSlide` が全関数ND |
| GP空中停止25fの実長 | §7.6 | `HipDropStart` animationの長さ（romfs） |
| Appendix D（Regaining Control）の各frame値 | App. D | GP・Dive・LJ・壁に関わる行は無く、該当する判定も今回の関数に無い（stun行は案5と同様にND） |

---

## 一覧表

| # | 疑問 | §（挿入先） | 結果 | 主な根拠（状態） |
|---|---|---|---|---|
| 1 | LJで壁: bonkとwall slideの分岐（約55°） | §3.10, §7.7表 | 解決 | `PlayerJudgeWallHitDown`（Matching）+ RE遷移列 |
| 2 | 連続LJ counterの効果 | §3.10 | 解決（update条件のみ推定） | `PlayerContinuousLongJump`（Matching） |
| 3 | DirectRollingの全条件 | §3.10 | 解決 | `PlayerJudgeDirectRolling`（Matching） |
| 4 | Dive着地Rollとcrouch hold | §4.9 | 解決 | 同上 + RE遷移列 |
| 5 | 長い落下後のfall stun | §4.9 | 部分解決（閾値3000のみ） | `PlayerJudgeLongFall`（Matching）、使用箇所ND |
| 6 | Diveの初速と落下（terminal同じ・重力強い） | §4.9 | 解決 | `PlayerStateHeadSliding`（Matching） |
| 7 | Diveと壁（bonk角度、slide/ledgeなし） | §4.9 | 解決 | `PlayerJudgeWallHitDown` + RE遷移列 |
| 8 | Dive cap計算順 | §33 | 未解決 | `moveDivingJump` ND |
| 9 | GP空中停止25fの定数 | §7.6 | 部分解決（animation依存と判明） | `PlayerStateHipDrop`（Matching） |
| 10 | GP入力→停止のframe、Falling 1f必須説 | §7.6, §8.5 | 部分解決 | `PlayerJudgeStartHipDrop`（Matching）+ RE遷移列 |
| 11 | CT中のGP受付区間 | §8.5 | 未解決 | `PlayerStateSpinCap` ND |
| 12 | GP Rollの厳密条件 | §7.6 | 部分解決（入力・地面は解決、受付区間は推定） | `PlayerJudgeStartRolling`（Matching） |
| 13 | Wall slide開始の全条件 | §7.7 | 解決（judge部分） | `PlayerJudgeWallKeep`（Matching） |
| 14 | wall slide中の重力・3f | §7.7 | 未解決 | `PlayerStateNormalWallSlide` ND |
| 15 | WJの方向・固定速度・入力無効 | §7.7 | 解決（入力無効の中身は推定） | `PlayerStateNormalWallJump`（Matching） |
| 16 | WJの連続制限の回数 | §7.7 | 解決（回数制限なし） | `PlayerWallActionHistory`（Matching） |
| 17 | wall slide trackingの仕組み | §7.7 | 部分解決（記録内容は解決、式はND） | 同上、`judgeEnableWallKeepHistory` ND |
| 18 | WJ履歴のreset条件（ledgeでresetしない等） | §7.7, §10.3.1 | 解決 | 同上 + RE遷移列 |
| 19 | 空中ledge grabの全条件 | §7.7 | 部分解決（入口条件のみ） | `PlayerJudgeWallCatch`（Matching）、`findWallCatchPos` ND |
| 20 | Waiting coyoteのledge grab閾値 | §3.7 | 部分解決（仕組みは解決、角度は推定） | `PlayerJudgeWallCatchInputDir`（Matching） |
| 21 | LJ前coyote | §3.10 | 未解決 | Run / Hakoniwa ND |

**集計**: 解決 10（#1, 2, 3, 4, 6, 7, 13, 15, 16, 18）/ 部分解決 7（#5, 9, 10, 12, 17, 19, 20）/ 未解決 4（#8, 11, 14, 21）。計21件。

---

## `research/re-todo.md` の行の更新案

| 現在の行 | 更新案 |
|---|---|
| LJで壁に当たったときの分岐（WallHitDownとwall slide、Wikiの「約55°」） | **削除**（解決: `CollisionHitDownAngleH` 55° でbonk、55〜60°かつ下降中でslide。§3.10） |
| LJの補足（DirectRollingの全条件、連続LJ counterの効果、Dive着地のRoll/fall stun条件） | 「fall stun（`PlayerJudgeLongFall`（`LongFallDistance` 3000）の使用箇所、落下距離の起点 `PlayerColliderHakoniwa::getFallDistance`）、LJ前coyote」に縮める。現状欄: 「DirectRolling・連続LJ・Dive着地RollはMatchingで解決（§3.10、§4.9）」 |
| ledge grabの全条件、WJの連続制限、wall slide tracking | 「ledge grabの縁の幾何（`rs::findWallCatchPos` / `findWallCatchPosWallHit`）、wall slide trackingの式（`rs::judgeEnableWallKeepHistory`）、wall slide本体（`PlayerStateNormalWallSlide`: `WallKeepFrame` 3・`GravityWallSlide` 0.5・slide中のFacing）、WJ後25f入力無効の効き方（`PlayerActionAirMoveControl`）」に置き換え。現状欄: 「入口の条件・履歴の記録内容とreset条件・回数制限なしは解決（§7.7）」 |
| GP（入力から空中停止までのframe、25f停止の定数、CT中のGP受付、早押しdownthrowの範囲） | 「GP（CT中のGP受付区間 `PlayerStateSpinCap::isEnableCancelHipDrop`、早押しdownthrowの範囲、`HipDropStart` animationの長さ（romfs））」に縮める。現状欄: 「Start/Fall/Landの処理、triggerのみ・先行入力なし、SpinCap→HipDrop直接遷移は解決（§7.6、§8.5）」 |
| （新規・優先度C程度） | 「Dive cap計算順（`rs::moveDivingJump`）」— §33から |

---

## 名前の対応（MASTER・RE資料の独自名とdecomp名）

| MASTER / RE資料の名前 | decompの名前 | 備考 |
|---|---|---|
| 激突bonk / WallHitDown | `PlayerJudgeWallHitDown`（→ Damage nerve） | 角度定数 `CollisionHitDownAngleH` |
| 空中停止 | `PlayerStateHipDrop` の `Start` nerve（animation `HipDropStart`） | 長さはPlayerConstでなくanimation |
| GP着地cancel中 / GPJ受付 | `PlayerStateHipDrop::isEnableLandCancel` | |
| GP着地硬直 | `PlayerStateHipDrop::isEnableMove` | |
| GP Roll | `PlayerJudgeStartRolling::judgeCancelHipDrop` / `PlayerInput::isTriggerRollingCancelHipDrop` | |
| 連続LJ counter | `PlayerContinuousLongJump`（`mCount` / `mTimer`） | animation名だけ |
| 着地から直接Roll | `PlayerJudgeDirectRolling` | |
| fall stun | `PlayerJudgeLongFall`（`LongFallDistance`） | 対応は [Game code推定] |
| WJ履歴 / WJ側flag | `PlayerWallActionHistory`（`mIsJumpStored`・`mJumpWallPosition`・`mJumpWallNormal`・`mIsLeaveStored`・`mLeaveWallPosition`・`mLeaveWallNormal`） | CB flagではない |
| slide中Spin attack | `PlayerStateWallAir::startSlideSpinAttack` | WJとして履歴に記録 |
| wall slide | `PlayerStateWallAir` の `Slide` nerve（中身 `PlayerStateNormalWallSlide`、`Keep` / `Slide`） | NDのまま |
| Ledge grab（空中） | `PlayerJudgeWallCatch` | |
| Ledge grab（足場から出たとき / Waiting coyote） | `PlayerJudgeWallCatchInputDir` | |
| Wall Jumpの「壁へ向かう」flag | `PlayerStateNormalWallJump::mIsJumpTowardsWall`（常にfalse） | |
| 特定の行動trigger（stickの向きで判定する場合） | `PlayerTrigger::EActionTrigger_val30`（decomp仮名） | 名前を作らず仮名のまま |
| UpperPunch後の抑止 | `PlayerCounterAfterUpperPunch` / `WallInhibitAfterPunch` | 意味は [Game code推定] |

RE資料側の差異（MASTER外、参考）: LunaKit RE `states.md` の定数表は「壁すべり開始（WallKeep） | `WallKeepDegree`, `WallKeepFrame` | decomp PlayerJudgeWallKeep」とするが、`PlayerJudgeWallKeep` は `WallKeepFrame` を読まない（`WallKeepDegree`・`WallHeightLowLimit`・`WallInhibitAfterPunch`・`WallFollowAngleH/V`・`Tall` のみ）。
