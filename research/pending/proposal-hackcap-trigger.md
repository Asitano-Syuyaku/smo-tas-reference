# OdysseyDecomp未マージPR → MASTER反映案（HackCapの残り・PlayerTrigger・AirMoveControl）

`proposal-decomp-prs.md` の「5. 未着手」のうち、次の3つを照合した。MASTERは未編集。

- PR #1415 HackCap の残り（`exeReturn` / `exeRebound` / `tryCollideWallReaction*` / `changeThrowParamInWater` / `calcThrowMove` / `exeThrowRolling` / `isEnablePreInput`）。投げの直線部分・カーブ・Spiral・HCTは反映済みなので扱わない。
- PR #1386 / #1411（PlayerTrigger）。
- PR #1327 の `PlayerActionAirMoveControl.h` / `PlayerTrigger.h` 差分（`get_64()` の正体と、§4.1 のメンバー名との照合）。

リンクの基点: `https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/`（以下 `PRS/`）。master decomp は `https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/`（`696db2f`）。既存のLunaKit RE資料は MASTER の既存リンクと同じ `https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/`（対象ファイルが `0d3eb30` にあることは確認済み）。

---

## 0. 今回のPR・関数の状態

`pr.json` の `statusCheckRollup` と `pr.diff` 内 `data/file_list.yml` の差分から。

| PR | CI | 今回使った関数の状態 |
|---|---|---|
| #1327 PlayerStateJump | SUCCESS | PlayerStateJump の関数はすべて Matching。`PlayerActionAirMoveControl.h` / `PlayerTrigger.h` はヘッダ差分だけ（AirMoveControl の .cpp は PR にも master にも無い） |
| #1386 PlayerTrigger isOn系 | SUCCESS（全ジョブ） | 9関数すべて Matching |
| #1411 PlayerTrigger cap-throw getters | **compile_verify FAILURE** | `isOnAnyDamage` だけ Wip、他8関数は Matching。中身は #1386 と同じ（enumの表記だけ違う。§5「名前の対応」） |
| #1415 HackCap | **compile_verify FAILURE** | Matching: `exeRebound`・`exeThrowRolling`・`exeThrowRollingBrake`・`tryReflectThrow`（無名helper）・`stayWallHit`・`tryCollideReflectReaction`・`tryCollideWallReactionStay`・`tryCollideWallReactionSpiral`・`calcThrowReflect`・`calcThrowRollingDirection`・`calcReturnTargetPos`・`prepareLockOn`・`control`。**Wip**: `exeReturn`・`tryCollideWallReaction`・`tryCollideWallReactionReflect`・`tryCollideWallReactionRollingGround`・`trySendAttackCollideAndReaction`・`rollingGround`・`calcThrowMove`・`changeThrowParamInWater`・`updateWaterArea`・`exeThrow`・`exeThrowBrake`・`exeThrowStay`・`receiveMsg`。**NonMatchingMajor**: `isEnablePreInput`・`isRequestableReturn` |

`get_64()` の正体（案A-1）は、PR #1327 の Jump 側の呼び方（Matching）と、**既存の** LunaKit RE 資料に保存されている `PlayerActionAirMoveControl::setup` / `update` の注釈付き逆アセンブル（`re-batch2/player-physics/s/state/AirMove_setup.s`・`AirMove_update_isHold.s`）を読み合わせて決めた。新しいRE（Ghidra等）はしていないが、RE資料の本文（`states.md` §3.5）はこの部分を説明していないので、この読みは RE 側での確認を勧める（§7）。

---

## 1. PR #1327: Jump の空中速度上限 `get_64()`

### 案A-1 (a)+(b) `get_64()` = そのjumpの水平速度cap。着地frameに合計をcapへ切り詰める（§3.8・§5.1・Appendix）

- **挿入先:**
  1. §3.8 の段落「[Decomp PR #1327 / Matching] Jump stateが着地で終わるframeには、水平速度を `min(現在の水平速度, AirMoveControlの上限値)` に切り詰めてから state を終える（上限値のメンバーはdecompで未命名 `get_64()`）。何の値が入るかは `PlayerActionAirMoveControl` 側の解析が必要で [未RE]。」を下の本文で置き換える。
  2. §5.1 の「[未RE] 空中の水平方向の処理（`PlayerActionAirMoveControl` の水平部分、Initial Directionの保持・reset）はRE資料では未解析（縦方向の延長と重力のみ解析済み）。」の直後に、§5.1用の短い本文を追加。
  3. Movement Data 表（§「Action | Forward max | Total max | Initial v0 | Velocity cap …」）の直後と、Appendix の照合表「Jump系 cap / accel」行の後に `RE裏付け` を1行。
- **追記本文（§3.8、置き換え）:**

> [Game code 1.0.0]（LunaKit RE に保存された `PlayerActionAirMoveControl::setup` / `update` の注釈付き逆アセンブルを読んだもの）+ [Decomp PR #1327 / Matching]（Jump側の引数）: Jump の水平速度の上限 `cap`（decompで未命名の `get_64()`）は、jump開始時（各nerveの最初のframeの `setup`）に次のように決まる。
>
> ```cpp
> // AirMoveControl::setup(moveSpeedMax, baseCap, extendFrame, jumpPower, gravity, _, inertiaRate)
> h        = |開始時velocityを接地面と重力に垂直な面へ射影した成分|   // 水平速度の大きさ
> h        = clamp(h, minJumpSpeed, maxJumpSpeed);   // setMaxJumpSpeed。通常 [0, JumpBaseSpeedMax 24]、RF中 [RF速度, max(24, RF速度)]
> v0       = min(h, moveSpeedMax);                   // 開始時の水平初速。向き = 開始時の水平velocityの向き（0ならFacing）
> inertia  = calcJumpInertia(..., inertiaRate);      // 足場の慣性など [未RE]
> velocity = 向き * v0 + 上 * jumpPower + inertia;
> cap      = max(v0, min(|inertia| + baseCap, moveSpeedMax));   // ← get_64()
> ```
>
> - Jump state の通常jumpでは `moveSpeedMax = max(JumpMoveSpeedMax 30, maxJumpSpeed)`、`baseCap = NormalMaxSpeed 14`（2Dモデルは `NormalMaxSpeed2D`）。Spin Jump（`exeJumpSpinGround`）は `moveSpeedMax = SpinJumpMoveSpeedMax 8` なので `cap = 8`。数値はPlayerConst既定値（romfsの実値は別）。
> - 空中（`update`）では、入力加速（`JumpAccelFront` 0.5 / `JumpAccelBack` 1.0 / `JumpAccelTurn` 0.3）を加えた後、**開始時の水平移動方向の軸と、その横軸のそれぞれで、その軸方向の速度成分を `cap` 以下に制限**する（`al::limitVelocityDir` を2回）。軸ごとの制限なので、水平速度の合計は最大 `cap·√2`。
> - **着地frame**（Jump state が接地で終わるframe。通常jump・Spin Jump・2D Hovering jump）には、水平速度の**合計**を `min(合計, cap)` に切り詰めてから state を終える。
>
> 既定値・静止した足場（`inertia` = 0）では `cap = max(min(h, 24), 14)`。これは Movement Data の Single/Double/Triple Jump「Initial v0 = `min(v1,24)`、Velocity cap = `max(v0,14)`、Forward max 24、Total max 33.9411（= 24√2）」とそのまま一致し、Spin Jump「cap 8、Total 11.3137（= 8√2）」、Rocket Flower Jumps「38 / 53.7401（= 38√2）」（RF中は `h` が RF速度 38 に固定され `moveSpeedMax` も38）も同じ式で出る。
>
> **TASで効く点:** 斜めにvectorして水平速度の合計が `cap` を超えた分（最大 `cap·(√2 − 1)`）は、**着地frameで失われる**。例: 14以上で踏み切った Single Jump で Forward 24・Sideways 24（合計33.94）のまま着地すると、着地直後の水平速度は24になる。踏み切り速度が14未満なら `cap` は14なので、空中でForward 14まで加速でき、着地も14まで保たれる。
>
> - 縦の初速に効く `v`（§4.2〜§4.3、Facing軸への射影 `|mVelocityFront|`）と、ここでの水平初速 `h`（水平速度の大きさ）は別の量。
> - `inertia` は `cap` の第2項に足されるので、動く足場からのjumpでは `cap` が `14 + |inertia|` まで上がり得る。Movement Data の Bouncy Object Bounce「moving objectのvelocityを加算しcapも+14、taxi 7なら21」と同じ形 [Game code推定: Bouncy Object Bounce が同じ `setup` を通るかと、`calcJumpInertia` の中身は [未RE]]。
>
> 元ソース: [PlayerStateJump.cpp L78–80（ctor）、L84–93（`setMaxJumpSpeed`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L78-L93) / [L175（`mMoveSpeedMax`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L175) / [L614–618（`setup` の引数）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L614-L618) / [L654–661（着地の切り詰め）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L654-L661) / [L941–949（Spin Jumpの着地）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L941-L949) / [PlayerActionAirMoveControl.h L26–49（`setMaxJumpSpeed`・`get_64`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerActionAirMoveControl.h#L26-L49) / [LunaKit RE `AirMove_setup.s` L99–163（cap の計算）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/s/state/AirMove_setup.s#L99-L163) / [LunaKit RE `AirMove_update_isHold.s` L203–215（軸ごとの制限）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/s/state/AirMove_update_isHold.s#L203-L215)

- **追記本文（§5.1、追加）:**

> [Game code 1.0.0]（§3.8 と同じ根拠）Jump state の空中移動では、Initial Direction は **jump開始時の水平velocityの向き**（水平速度が0なら Facing）で、Forward / Sideways の各軸の速度成分をそれぞれ `cap` 以下に制限する。`cap` の式と、Total max が Forward max の√2倍になる理由は§3.8。加速の符号ごとの使い分け（Back 1.0 と Front 0.5 の切り替え条件）と、空中で軸が入力で回るかは [未RE]。

- **追記本文（Movement Data 表の後 / Appendix「Jump系 cap / accel」行の後）:**

> RE裏付け: 一致（Jump系の `Initial v0 = min(v1,24)`・`Velocity cap = max(v0,14)`・`Total max = cap·√2`、Spin Jump 8、RF 38）— `PlayerActionAirMoveControl::setup` / `update`（§3.8）。

- **ラベル操作:** §3.8 の `[未RE]`（`get_64()` の中身）を消す。§5.1 の `[未RE]` は「水平部分のcapは解消、加速の切り替え条件と軸の更新は [未RE]」に縮める。`calcJumpInertia` を `research/re-todo.md` へ追加。

### 案A-2 (a) §4.1 の `counter` / `holding` / `extendFrame` との照合（本文変更なし）

- PR #1327 の `PlayerActionAirMoveControl.h` は、§4.1 の疑似コードにある `holding`・`forceHold`・`extendFrame`・`counter` を**名前を付けずに埋め草（padding）のまま**にしている。名前が付いたのは `_33`（`set_33`、Jumpでは `isIn2DAreaModel`）、`_40`（`set_40`、Jumpでは `true`）、`_42/_44/_48`（`setMaxJumpSpeed(min, max)`）、`_64`（`get_64()`）だけで、§4.1 の名前と衝突するものは無い。
- `setExtendFrame()`（master・PRとも宣言あり）は、既存RE資料で `setup` が `extendFrame` を書くのと同じメンバーへ書く（`AirMove_setExtendFrame.s`）。§4.1 の `extendFrame` という呼び方は decomp のメソッド名と整合する。
- **提案:** §4.1 の本文・疑似コードは変えない。名前を decomp に寄せる対象は無い（decomp側が未命名）。必要なら疑似コードの下に「メンバー名はLunaKit REの呼び方。decomp（PR #1327）では未命名」と1行。

### 案A-3 (b・小) 通常jumpの開始時に Mario の上方向を接地姿勢へ合わせる（参考。本文反映は見送り推奨）

- [Decomp PR #1327 / Matching] 通常jump（段数を使う種別）で action trigger の bit 21 が立っていると、jump開始時に接地姿勢の上方向（`calcGroundPoseUp`）を記録し、最初のframeで Mario の上方向をそこへ一気に合わせる（`slerpUp(…, 1.0, 180°)`）。合わせる角度が `CollisionResetLimit` 以上なら bit 3（`isOnCollisionExpandCheck`）を立てる。bit 21 を立てる側と意味は [未RE]。— 元ソース: [PlayerStateJump.cpp L387–389](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L387-L389) / [L604–612](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L604-L612)
- 意味が分からない bit 頼みなので、MASTER本文へは入れず `re-todo.md` に「EActionTrigger 21 を立てる側」として残すのを勧める。

---

## 2. PlayerTrigger（PR #1386 / #1411）

### 案B-1 (a) Spin後投げ・GP cancel投げの trigger bit（§8.0）

- **挿入先:** §8.0「未解明」の後の段落「[未RE] 上の項目はいずれもRE資料で未解析: …、Spin後投げ・GP cancel投げを立てる側（`PlayerTrigger`）、…」の直後。
- **追記本文:**

> [Decomp PR #1386 / Matching]（PR #1411 も同じ内容をマスク値表記で実装。CI失敗）Spin（スティック回し）後の投げと GP cancel 投げは、Mario の action trigger の bit で HackCap 側へ伝わる:
>
> | 判定 | 条件 | 投げの型（LunaKit RE `PlayerSpinCapAttack::setupAttackInfo`） |
> |---|---|---|
> | `isOnSpinMoveCapThrow()` | action trigger の bit 27 **または** 28 | bit 27 → 型 (−1, 0) = `DoubleLeft`、それ以外（bit 28）→ (1, 0) = `DoubleRight`（Spin throw） |
> | `isOnHipDropCancelThrow()` | action trigger の bit 18 | 型 (0, −1) = `DoubleDown`（Down throw） |
>
> Spin後投げの左右が2つの bit で渡されることは確定した（RE資料の「bit 27 は回転の向きと推測」を、判定の側から裏付け）。ただし **bit を立てる側**（スティック回しの向きと bit 27/28 の対応、GP cancel のどの時点で bit 18 が立つか）は PR #1386 / #1411 にも master にも無く、依然 [未RE]。
>
> 元ソース: [PR #1386 PlayerTrigger.cpp L121–127](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1386/files/src/Player/PlayerTrigger.cpp#L121-L127) / [PR #1386 PlayerTrigger.h L46–51](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1386/files/src/Player/PlayerTrigger.h#L46-L51) / [PR #1411 PlayerTrigger.cpp L125–131](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1411/files/src/Player/PlayerTrigger.cpp#L125-L131) / [LunaKit RE `CapThrow.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/CapThrow.md) §2.1

- **ラベル操作:** §8.0 の該当 `[未RE]` を「判定側（bit）は Decomp PR #1386 で確認。立てる側は [未RE]」に変更。`re-todo.md` の項目名を「Spin後投げ（bit 27/28）・GP cancel投げ（bit 18）を立てる側」に具体化。
- 参考（本文に入れなくてよい）: 同じPRで `isOnUpperPunchHit()`（§4.1・§4.5.1 で使う、jump中の頭突き）= collision trigger bit 0 または `isOnUpperPunchHitToss()`（attack sensor trigger bit 4）、と分かった。bit の意味は [未RE]。

---

## 3. HackCap（PR #1415、CI FAILURE）

前提（本文の各所で使う）: PR では `PlayerSeparateCapFlag` の「byte 0 が立ち byte 2 が立っていない」状態を separate-throw と呼んでいる。同じ PR に `おすそわけStay状態からのリターン` というヒット反応名があり、これは **2人プレイ（おすそわけプレイ）で2P が Cappy を操作する状態**と読める [Game code推定]。以下で「1P」と書くのはこの状態でない通常プレイ。

### 案C-1 (a)+(b) 壁での早期stop（30°）と、浅い角度での壁すべり（§8.4）

- **挿入先:** §8.4 の「[未RE] Cappyの壁停止（30°）はHackCapの衝突処理で、RE資料では未解析。」を下で置き換え。
- **追記本文:**

> [Decomp PR #1415 / Matching（判定の `tryReflectThrow`・停止処理の `stayWallHit`）、呼び出し側の `tryCollideWallReaction` は Wip] [要再検証] 通常の投げ（`Throw`・`ThrowBrake`）は毎frame、移動の前に壁との衝突を次の順で調べる:
>
> 1. 壁の法線を重力に垂直な面へ射影して正規化する（以下「水平法線」）。
> 2. 壁の sensor が「Cappyが壁に触れた」message を受け取る壁（仕掛けのある物）なら `Rebound`（案C-3）。
> 3. 壁の**面**に当たったときだけ以下を行う（辺・角は対象外と読める [Game code推定: `isCollidedWallFace` の名前から]）。
> 4. `|投げ方向 · 水平法線| ≥ sin 60°`、つまり**投げ方向が壁の法線から30°以内**なら反射せず `stayWallHit` → **速度0で即 `ThrowStay`**（`ThrowBrake` を経ない）。このとき 3投目フラグ・片手の向き・両手の型・カーブの情報を消す。効果 `コリジョン衝突停止` と SE `HitWall`。
> 5. 30°より浅い角度なら止まらずに**壁に沿って滑る**: velocity を壁面へ射影した向きへ、**元の速さのまま**向け直し、投げ方向・上方向も更新する（角度が5°を超えれば効果 `コリジョン衝突方向転換` と SE `HitCol`）。カーブの基準距離を0にするので、**以後のカーブ（横ずれ）は止まる**。
> 6. HCT（`ThrowAppend`）中に壁で止まった場合は `ThrowStay` ではなく `Return`。
>
> ```cpp
> // tryReflectThrow（Matching）
> if (|dir · wallNormalH| >= sin(60°)) return false;   // 法線から30°以内 → 呼び出し側が stayWallHit（停止）
> vel = normalize(verticalize(velocity, wallNormalH)) * |velocity|;   // 壁面に沿って同じ速さで進む
> ```
>
> Wiki の「perpendicular から30°以内で wall stop、通常より早く fully-extended」は 4 と一致する（fully extended = `ThrowStay`、§8.1）。Wiki（Forward motion throw）の「カーブは壁に当たると途切れる」も 4・5 で説明できる。
>
> - 判定は3Dの投げ方向と水平法線の内積なので、投げ方向に上下成分があると内積が小さくなり、水平面上の角度が30°以内でも止まらないことがある [Game code推定]。
> - PR の `tryCollideWallReaction`（Wip）では、4 で止める前に「壁面が投げの上方向から60°以内、かつ上向きに5°を超えて傾いた面（床に近い面）なら止めない」という条件を、**水平化した後の法線**で判定しているため常に止める側になる。`calcThrowMove` 側（案C-5）に同じ条件の裏返し（床に近い面には沿って進む）があるので、元のコードは水平化前の法線で判定していると推定。急な坂のような面で止まるか乗り上げるかの境目は [要再検証]。
>
> 元ソース: [HackCap.cpp L257–296（`tryReflectThrow`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L257-L296) / [L3356–3411（`tryCollideWallReaction`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L3356-L3411) / [L5397–5441（`stayWallHit`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L5397-L5441) / [L1698–1793（`exeThrow` / `exeThrowBrake` からの呼び出し）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L1698-L1793) / [L3085–3119（`addCurveOffset`、基準距離0で横ずれなし）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L3085-L3119)

- **ラベル操作:** §8.4 の [Wiki] 本文に `RE裏付け: 一致（30° = tryReflectThrow の sin60° 判定、Decomp PR #1415 / Matching）` を付け、`[未RE]` を消す。停止と滑りの境目（床に近い面）だけ [要再検証] で残す。

### 案C-2 (b) Return（帰還）中のCappyの速さと向き（§8.8・§8.9・§8.11）

- **挿入先:** §8.11 の nerve 一覧（`[Decomp PR #1415 / Matching（nerve実行関数）] nerveは22個…`）の後に新しい段落。§8.8 の `[未RE]` 段落の後と §8.9 末尾にそれぞれ1行の参照。
- **追記本文（§8.11）:**

> [Decomp PR #1415 / Wip（`exeReturn`）] [要再検証] `Return` 中のCappy:
>
> - 目標は Mario の頭の位置（`rs::getPlayerHeadPos`）。
> - 速さは `Return` に入るたびに **0から始まり**、毎frame `戻り強さ` を足して `戻り最高速度`（水中は `[水中]戻り最高速度`）で頭打ちになる。目標までの水平距離が200u未満のときは、足す前の速さを `距離 × 0.8` 以下に抑える（この「水平」はワールドのY成分を除いた距離で、重力方向ではない）。
> - 向きは毎frame最大 `ターン限界角度` だけ目標方向へ回る（`turnFrontSpherical`）。Cappyが向いている方向以外の速度成分は、`Return` 開始から10frameで easeIn しながら0になる。
> - `Return` が180frameを超える、または目標方向と逆向きの面（法線と目標方向の内積 < −sin5°）に45frameを超えて押し付けられ続けると、Cappyは消えて Mario の頭へ戻る（`hide`）。
> - 速さの決め方は投げの種類に依存しない（水中かどうかだけ）。Wiki の「Upthrowは戻りが速い」は `Return` 自体ではなく、Up throw の距離・ブレーキ時間（`[転がし投げ]…[上]`）が短く `Return` に早く入るためと推定 [Game code推定: romfsの値は未確認]。
>
> 値（`戻り強さ`・`戻り最高速度`・`ターン限界角度`）は HackCap の ActorParam（romfs）で [未RE: romfs]。
>
> 元ソース: [HackCap.cpp L2372–2516（`exeReturn`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L2372-L2516) / [HackCapThrowParam.h](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCapThrowParam.h)

- **追記本文（§8.8、`[未RE]` 段落の後）:** 「Cappy側の `Return` の速さ・向きは §8.11（Decomp PR #1415、Wip）。Cap Return Spin を成立させる Mario 側の処理は PR #1415 に無く、依然 [未RE]。」
- **追記本文（§8.9 末尾）:** 「Cappy側でキャッチが成立する条件（Mario が触れたとき。投げ始め20frameは不可など）は §8.11 の案C-4。壁で早期stopした Cappy はすぐキャッチできる状態（`ThrowStay`）になるので、wallでの instant-ish CRJ setup と整合する [Game code推定]。」

### 案C-3 (b) Rebound（跳ね返り）: 1Pでは3frame止まってから Return（§8.11、§8.0 の Down throw 行）

- **挿入先:** 案C-2 の段落の後（§8.11）。§8.0 の表「Down throw」行の [Discord仮説 aspyn]「物に当たるとすぐ戻ることがある」の後に1行。
- **追記本文（§8.11）:**

> [Decomp PR #1415 / Matching（`exeRebound`・`tryCollideReflectReaction`・`tryCollideWallReactionStay` / `Spiral`）、Wip（`trySendAttackCollideAndReaction`）] `Rebound` は1Pでは**速度0でその場に3frame（step 0〜2）止まり、step 3 で `Return`** へ移る（アニメ `ReboundStart`）。2P（おすそわけ）では跳ね返り方向へ速度を持つ。`Rebound` に入るのは:
>
> | きっかけ | 対象のnerve | 結果 |
> |---|---|---|
> | 当たった床・壁・天井の sensor が「Cappy反射」message を受け取る（毎frame最初に判定） | `Throw`・`ThrowBrake`・`ThrowRolling`・`ThrowRollingBrake` | `Rebound` |
> | 攻撃を受け付ける物（`CapAttackCollide`）の**床・天井側の面**に当たる | 投げ全般 | `Rebound` |
> | 同じく**壁側の面**に当たる | Spin throw | **止まらず通過**（攻撃は当たる） |
> | 〃 | 転がし投げ（Up/Down） | 転がし投げ自身の壁処理へ（案C-7） |
> | 〃 | 通常の投げ | 案C-1 と同じ30°判定。浅ければ壁に沿って滑り、30°以内なら `Rebound` |
> | 壁の sensor が「Cappyが壁に触れた」message を受け取る | `Throw`・`ThrowBrake`・`ThrowStay`・`ThrowSpiral` | `Rebound` |
>
> - Y/X を hold していて、当たった物が「stay rolling」攻撃（`CapAttackStayRollingCollide`）を受け付けると、`Rebound` ではなく壁停止（`ThrowStay`）になる [Wip]。
> - 竜巻投げ中の `Rebound` は1frame後に、竜巻の中心から `[竜巻投げ]最高到達距離` 以内なら `ThrowTornado` へ戻る。
>
> 元ソース: [HackCap.cpp L2292–2370（`exeRebound`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L2292-L2370) / [L2922–2996（`tryCollideReflectReaction`・`…Spiral`・`…Stay`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L2922-L2996) / [L3121–3203（`trySendAttackCollideAndReaction`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L3121-L3203)

- **追記本文（§8.0 Down throw 行の後）:** 「[Decomp PR #1415 / Wip] 攻撃を受け付ける物の床・天井側の面に当たると `Rebound`（3frame停止）→ `Return` になる経路があり、『物に当たるとすぐ戻る』と整合する [Game code推定]（§8.11）。」
- **ラベル操作:** §8.11 注の「`isFlying` が参照するのは `Return` だけで…」の後に「`Rebound` の中身は Decomp PR #1415（Matching）で確認」を追加。

### 案C-4 (b) Mario が Cappy をキャッチできる条件（§8.11、§8.9 から参照）

- **挿入先:** 案C-3 の後（§8.11）。
- **追記本文:**

> [Decomp PR #1415 / Wip（`receiveMsg` の `Catch` sensor）] [要再検証] Mario が Cappy に触れても**キャッチにならない**のは次のとき:
>
> - capture 中（`Hack`）。
> - `Throw`・`ThrowRolling`・`Rethrow`・`ThrowTornado` の**開始から20frame未満**。
> - `ThrowSpiral`（Spin throw）中は常に（Spin throw は105frameで `Return` になるまで捕まえられない）。
> - `ThrowStay` で Y/X を hold していて、「stay rolling」攻撃が当たってから20frame以内。
>
> それ以外の飛行中（`ThrowBrake`・`ThrowStay`・`ThrowRollingBrake`・`ThrowAppend`・`Return`・`Rebound` など）は触れたframeでキャッチする（`ThrowStart` 中は不可）。等速の `Throw` が20frameより短い投げは、`ThrowBrake` に入った時点からキャッチできる（`ThrowBrake` には frame の制限が無い）。壁で早期stopして `ThrowStay` に入った Cappy もすぐキャッチできる。
>
> 元ソース: [HackCap.cpp L1443–1499（`receiveMsg` の Catch 分岐）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L1443-L1499) / [L4174–4194（`isThrow` の対象nerve）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L4174-L4194)

### 案C-5 (b) `calcThrowMove`: 床・坂に沿って進む処理と、投げる高さの補正（§8.1）

- **挿入先:** §8.1 の「直線の投げの運動」表と「速度・距離・時間の選び方」表の間、または速度表の後。
- **追記本文:**

> [Decomp PR #1415 / Wip（`calcThrowMove`）] [要再検証] `Throw`・`ThrowBrake` は毎frame、壁判定（§8.4）の後に `calcThrowMove` で向きを補正する:
>
> - **床・坂に当たったとき**（地面との衝突、または「投げの上方向から60°以内で、上向きに5°を超えて傾いた」壁面）: velocity を面に沿った向き（投げ方向を面へ倒した向き）へ向け直し、投げ方向に沿った速さを保つ。投げの上方向はその面の法線になる。つまり通常の投げも**床や坂には止まらず沿って進む**（止まるのは §8.4 の壁）。
> - **地面からの高さ**: Cappy の下200u以内に地面があり、Cappy が地面から `投げる高さ` より上にいて、いくつかの角度条件を満たすと、数frame（最大5frameかけて easeOut）で `投げる高さ` まで下げる処理がある。また投げの上方向を重力の上方向へ徐々に戻す処理もある。どちらも条件が込み入っており、PR の定数にも疑わしい所（`cos(0.0871557)` のように、sin5° の値を角度として渡している）があるので、挙動は [要再検証]。
>
> `投げる高さ` は ActorParam（romfs）で [未RE: romfs]。[Discord観測 Xiivler] の「転がるCappyのYは地面+60」がこの値と関係するかは未確認。
>
> 元ソース: [HackCap.cpp L2091–2180（`calcThrowMove`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L2091-L2180) / [L215–253（地面を探す helper）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L215-L253)

### 案C-6 (c) 投げ途中の水の切り替えは「入るとき」だけ（§8.1 の既存文の訂正）

- **挿入先:** §8.1 の「値はHackCapのActorParam（romfs）で…投げの途中で水に入る/出ると `changeThrowParamInWater` でparamを切り替え、ブレーキ中なら `Rethrow` へ移る。」の該当文を置き換え。
- **追記本文:**

> [Decomp PR #1415 / Wip（`changeThrowParamInWater`・`updateWaterArea`）] [要再検証] 投げ途中の切り替えは**水に入るとき**だけ行う。水中の判定は「水エリア内で、かつ水面が見つからないか水面から30u以上下」。そのframeまで水中でなかった Cappy が水中になったframeに:
>
> 1. 元の計画の残り距離（等速距離 + ブレーキ距離 − 進んだ距離）を求め、`[水中]到達距離` で頭打ちにする。
> 2. `[水中]最高速度`・`[水中]ブレーキ時間` で等速frame数を計算し直し、速度を投げ方向に揃えて水中の速度で制限する。
> 3. 等速中（`Throw` / `ThrowRolling`）ならそのまま続ける。ブレーキ中（`ThrowBrake` / `ThrowRollingBrake`）で等速frameが残るなら `Rethrow`（転がし投げは `ThrowRolling`）へ戻って等速からやり直す。
>
> 一度水中になった後は計算し直さない（水から出ても等速frame数は戻らない。水中フラグ自体は毎frame更新されるので、速度などを読む getter の値は変わる）。水中でないときに水面が見つかると、Cappy の位置を重力と逆向きへ `max(0, 水面までの距離 + 50) × 0.25` だけずらす（距離の符号の定義は未確認で、水面へ寄せる処理かは [要再検証]）。
>
> 元ソース: [HackCap.cpp L4472–4681（`changeThrowParamInWater`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L4472-L4681) / [L1795–1800（`updateWaterArea` の水中判定）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L1795-L1800)

- **ラベル操作:** 既存文の「水に入る/出ると」を「水に入るときだけ」に直す（既存の文は消さず、訂正であることを `RE裏付け: 差異（出るときの切り替えは無い）` で示してもよい）。

### 案C-7 (b) Down / Up throw（転がし投げ）の転がり方（§8.0）

- **挿入先:** §8.0 の Wiki 段落「Cappyが**fully extendedになる前に地面へ当たると、地面に沿って前進を続ける**。**先に壁へ当たるとMarioへ戻る**。」の後。
- **追記本文:**

> [Decomp PR #1415 / Matching（`exeThrowRolling`・`exeThrowRollingBrake`）、Wip（`rollingGround`・`tryCollideWallReactionRollingGround`）] [要再検証] 転がし投げ（Up = 型 (0, +1)、Down = (0, −1)）:
>
> - `ThrowRolling`: 等速frame数だけ進み（投げ方向以外の成分は毎frame×0.94）、`ThrowRollingBrake` へ。`ThrowRollingBrake` は毎frame `−v/T` で減速し、速度0・逆向きになると `ThrowStay`。ブレーキ中は HCT 可能（`tryAppendAttack` を呼ぶ）。
> - **接地中**（床・壁・天井のどれかに触れている）: 進む向きを面に沿った向きへ直し、速さは保つ。姿勢は `[転がし投げ]姿勢追従[接地]` の率で面へ合わせ、効果 `FlyRollingGrounding` を出す。
> - **空中**: Down throw は進む向きを毎frame重力方向へ、Up throw は重力と逆方向へ、残り角度 × `[転がし投げ]姿勢追従[空中]` × 0.5 ずつ回す。つまり**空中の Down throw は地面へ向かって曲がり、Up throw は上へ曲がる**。速さは保つ。
> - **壁**: 床扱いでない面に当たると、角度条件（60°）によって `Return` するか、面に沿って向きを変えて進むかが分かれる。Wiki の「先に壁へ当たるとMarioへ戻る」に当たる処理と読めるが、角度の基準になる「投げの横軸」が転がし投げでは自明でなく、どの角度で戻るかは [要再検証]。
> - 投げ中のスティック操作で向きを変える処理（`calcThrowRollingDirection`）は2P（おすそわけ）専用で、1Pでは何もしない。
> - Down throw 後に再投げできない期間は HackCap 側には無く、Mario 側（`PlayerStateSpinCap::isEnableReThrowCap`）の処理と考えられる。PR #1415 では未確認 [未RE]。キャッチ側では `ThrowRolling` 開始から20frameはキャッチ不可（案C-4）。
>
> 元ソース: [HackCap.cpp L2886–2901（`exeThrowRolling`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L2886-L2901) / [L991–1021（`exeThrowRollingBrake`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L991-L1021) / [L3205–3276（`rollingGround`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L3205-L3276) / [L3278–3354（`tryCollideWallReactionRollingGround`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L3278-L3354) / [L2851–2884（`calcThrowRollingDirection`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L2851-L2884)

- **ラベル操作:** §8.0「未解明」の「Down throw後に再投げできない期間の長さ」は残し、「HackCap側には無い（Decomp PR #1415）。Mario側 `isEnableReThrowCap` が [未RE]」と補足。

### 案C-8 (b) Cappy の状態で CT 先行入力が消える条件（§8.2.1）

- **挿入先:** §8.2.1「先行入力:」の箇条書き「物を投げた、Cappyが呼び戻し可能、Cappyが先行入力を受け付けない状態、のいずれかで先行入力は消える。…」の直後。
- **追記本文:**

> [Decomp PR #1415 / NonMatchingMajor（`isEnablePreInput`・`isRequestableReturn`）] [要再検証] 1P では、Cappy が飛んでいる・戻っている最中でも先行入力は消えない。消えるのは:
>
> - 「Cappyが先行入力を受け付けない」（`!isEnablePreInput`）: capture 対象に lock-on したとき、その対象の設定（`CapTargetInfo` のフラグ、意味は未確認）が立っていると、キャッチ・解除されるまで。2P（おすそわけ）では、投げ中・`Rebound` 中も受け付けない（`Return` 中は受け付ける）。
> - 「Cappyが呼び戻し可能」（`isRequestableReturn`）: Cappy が capture 対象に `LockOn` してから5frameを超え、対象側が呼び戻しを許しているとき。通常の飛行中は該当しない。
>
> 元ソース: [HackCap.cpp L4403–4415（`isEnablePreInput`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L4403-L4415) / [L899–907（`isRequestableReturn`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L899-L907) / [L972（lock-on時にフラグを写す）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L972) / [LunaKit RE `CapThrow.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/CapThrow.md) §1（先行入力を消す条件）

### 案C-9 (c) `ThrowBrake` の終わり方（1P）（§8.1 の表の訂正）

- **挿入先:** §8.1 の表の `ThrowBrake` 行「速度が0・逆向きになるか、step ≥ ブレーキ時間（…）で `ThrowStay`」。
- **追記本文（行の置き換え）:**

> 毎frame `−v/T` を投げ方向に足す（×0.94も同じ）。1P では**速度が0・逆向きになったframeに** `ThrowStay`（`v − T·(v/T) = 0` なので通常は `T` frame目）。「step ≥ ブレーキ時間」で打ち切る分岐は2P（おすそわけ）専用。

- 元ソース: [HackCap.cpp L1768–1792](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L1768-L1792)
- **ラベル操作:** 表の [Decomp PR #1415 / Wip] [要再検証] はそのまま。結果のframe数は同じなので、Fully Thrown − Home-able = ブレーキ時間 という §8.1 の推定には影響しない。

### 案C-10 (b) 1Pでは効かない分岐の整理（§8.1 の速度表への注）

- **挿入先:** §8.1「速度・距離・時間の選び方」表の直後。
- **追記本文:**

> [Decomp PR #1415] 次の分岐は2P（おすそわけ）の投げ専用で、1P の TAS では効かない [Game code推定: 状態名は PR の注釈と `おすそわけStay状態からのリターン` から]: 到達距離 700u（水中 550u）、最大端点停止時間 120f、`ThrowBrake` の step 打ち切り、壁・物での反射方向（`calcThrowReflect`）、`Rebound` 中の速度、転がし投げのスティック操作。逆に**カーブ（`addCurveOffset`）は2Pでは無効で、1P だけで効く**。表の「2P協力系のフラグ（意味未確定）」（速度60・距離1200・ブレーキ2・stay 3）はこれとは別のフラグで、意味は依然未確定。

- 元ソース: [HackCap.cpp L4247–4283（getter）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L4247-L4283) / [L106（`sThrowRange`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L106) / [L1012–1018](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L1012-L1018) / [L3085–3089](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L3085-L3089) / [PlayerSeparateCapFlag.h](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/PlayerSeparateCapFlag.h)

---

## 4. 一覧

| 案 | 分類 | MASTER § | ラベル | 確度 |
|---|---|---|---|---|
| A-1 | a+b | §3.8, §5.1, Movement Data表, Appendix | §3.8 `[未RE]` を消す、§5.1 を縮める、RE裏付け 一致 | 高（Jump側 Matching + 既存逆アセンブル。逆アセンブルの読みはRE側で要確認） |
| A-2 | a | §4.1 | 変更なし（任意で注1行） | 高 |
| A-3 | b（見送り推奨） | — | `re-todo.md` へ | 中（意味不明のbit） |
| B-1 | a | §8.0 | 判定側は確認、立てる側は `[未RE]` のまま | 高（#1386 Matching・CI成功） |
| C-1 | a+b | §8.4 | `[未RE]` → RE裏付け 一致。境目は [要再検証] | 中〜高（判定・停止はMatching、呼び出しはWip） |
| C-2 | b | §8.11, §8.8, §8.9 | 新規。Cap Return Spin は `[未RE]` のまま | 低〜中（Wip） |
| C-3 | b | §8.11, §8.0 | 新規 | 中（exeRebound Matching、入口の一部Wip） |
| C-4 | b | §8.11（§8.9から参照） | 新規 | 低〜中（Wip） |
| C-5 | b | §8.1 | 新規（高さ補正は [要再検証]） | 低（Wip、疑わしい定数あり） |
| C-6 | c | §8.1 | 既存文の訂正 | 低〜中（Wip） |
| C-7 | b | §8.0 | 新規。再投げ不可期間は `[未RE]` のまま | 中（nerve実行はMatching、転がりはWip） |
| C-8 | b | §8.2.1 | 新規 | 低（NonMatchingMajor） |
| C-9 | c | §8.1 | 表の1行を訂正 | 低〜中（Wip） |
| C-10 | b | §8.1 | 注を追加 | 中（getterはMatching） |

件数: 全14件。(a) 2件（A-2, B-1）、(b) 8件（A-3, C-2, C-3, C-4, C-5, C-7, C-8, C-10）、(a+b) 2件（A-1, C-1）、(c) 2件（C-6, C-9）。

### MASTERの `[未RE]` 等で消せる / 残る

消せる・部分解消:
- §3.8 `get_64()` の中身 `[未RE]` → 消せる（A-1）。
- §5.1「空中の水平方向の処理（AirMoveControl の水平部分、Initial Directionの保持）」`[未RE]` → capと軸は解消、加速の切り替え条件と軸の更新は残る（A-1）。
- §8.4「Cappyの壁停止（30°）」`[未RE]` → 消せる（C-1）。床に近い面での境目だけ [要再検証]。
- §8.0「Spin後投げ・GP cancel投げを立てる側（PlayerTrigger）」→ 判定側（bit 27/28・18）は確認。立てる側は残る（B-1）。
- §8.11 の Rebound / Return の中身 → 構造は判明（C-2, C-3。Return は Wip）。

残る:
- §8.8 Cap Return Spin の Mario 側の処理（`tryActionCapReturn` 後）。
- §8.0 Down throw 後の再投げ不可期間（Mario 側 `PlayerStateSpinCap::isEnableReThrowCap`）。
- §8.0 Spin後投げ（bit 27/28）・GP cancel投げ（bit 18）を立てる側。
- `calcJumpInertia`（足場の慣性）、AirMoveControl の加速切り替え条件と、空中で軸が回るか。
- HackCap の ActorParam（`戻り強さ`・`戻り最高速度`・`ターン限界角度`・`投げる高さ`・`[転がし投げ]姿勢追従[接地/空中]` 等）の romfs 値。
- §8.3 RF中の投げ値。

---

## 5. 名前の対応（PR と MASTER / LunaKit RE で呼び方が違うもの）

| 対象 | PR の名前 | MASTER / LunaKit RE の呼び方 | 備考 |
|---|---|---|---|
| AirMoveControl | （未命名。padding） | `holding`・`forceHold`・`extendFrame`・`counter`（§4.1、`states.md` §3.5） | 衝突なし。`setExtendFrame` は同じメンバーを書く |
| AirMoveControl | `_64` / `get_64()` | （未記載） | この提案で「jumpの水平速度cap」。decomp側で命名されたら置換 |
| AirMoveControl | `setMaxJumpSpeed(min, max)`（`_42/_44/_48`） | （未記載） | 開始時の水平速度 `h` の clamp 範囲 |
| AirMoveControl | `_33`（`set_33`） / `_40`（`set_40`） | （未記載） | Jumpでは `isIn2DAreaModel` / `true`。`_40` は setup で使う面の法線を「接地面法線 or 上方向」にする選択 |
| PlayerTrigger | #1386: `EActionTrigger_val18` / `val27` / `val28`（bit番号） | `CapThrow.md` の `EActionTrigger(27)` | #1386 と master は bit 番号表記 |
| PlayerTrigger | #1411: `EActionTrigger_val262144`（= 1<<18）/ `val402653184`（= bit 27 と 28 のマスク）、`ECollisionTrigger_val1024` 等 | 同上 | #1411 はマスク値を enum 値にしている。#1386 / master の表記と食い違うので、#1411 の enum 名は採らない |
| HackCap | `PlayerSeparateCapFlag` の separate-throw 状態、`_299` | （MASTERは「2P協力系」と1か所だけ） | おすそわけプレイと推定。MASTER の「2P協力系のフラグ（意味未確定）」は別フラグ `_29f` |
| HackCap | `_29a` | 水中 | `updateWaterArea` で毎frame更新 |
| HackCap | `_29e` | 3投目（連続投げ）フラグ（`CapThrow.md` の `mContinuous`） | 前回案2-8と同じ |
| HackCap | `_268` | 両手の型 `dirDouble`（`CapThrow.md` §2.4 の `+616`） | x≠0 = Spiral、y≠0 = Rolling |
| HackCap | `_264` | 片手の向きの符号（`CapThrow.md` §2.4 の `+612`） | |
| HackCap | `_270` / `_274` | カーブの基準距離 `R` / 進んだ距離 `s`（§8.0 カーブの式） | `_270 = 0` でカーブ停止 |
| HackCap | `_27c` / `_280` | 等速frame数 `N` / 減速 `−v/T`（§8.1） | |
| HackCap | `_288` / `_284` | Return の速さ / 押し付けframe数 | |
| HackCap | `_2a8` | 「Cappyが先行入力を受け付けない」 | lock-on 時に `CapTargetInfo` から写す |
| HackCap | `tryReflectThrow`（PRが付けた無名helperの名前、Matching） | — | 本文では関数名として引用 |

---

## 6. PR 側の疑問点（本文には入れない）

- `tryCollideWallReaction` / `tryCollideWallReactionReflect`（Wip）: 水平化した後の壁法線で「`法線·重力 ≥ −sin5°`」を判定しているので常に真になる。`calcThrowMove` の対になる条件から見て、元は水平化前の法線と推定（C-1）。
- `calcThrowMove`（Wip）: `cos(0.08715574f)` は sin5° の値をラジアンとして渡しており、意図は `cos(5°)` ではないかと思われる（C-5）。
- `startThrow`（Wip）の通常分岐の遷移先が `Rebound` になっている件は前回指摘どおり未完成。今回の `Rebound` の解析（C-3）は `exeRebound`（Matching）と各衝突関数からの遷移だけに基づき、`startThrow` からの遷移は使っていない。
- `exeReturn`（Wip）の「水平距離200u」はワールドのY成分を0にして測っており、重力方向を使っていない。重力が変わる場所で挙動が違う可能性があるが、PRの写し間違いかは不明。

## 7. `research/re-todo.md` へ追加を勧める項目（このファイルでは編集していない）

- `PlayerActionAirMoveControl::setup` / `update` の水平部分（A-1 の式の確認、`calcJumpInertia`、加速の Front/Back 切り替え条件、空中で軸が回るか、`setupTurn`）。1.0.0 の出力先は LunaKit `research/re/`。
- Spin後投げ（action trigger bit 27/28）・GP cancel投げ（bit 18）を立てる側。
- action trigger bit 21（通常jump開始時の上方向合わせ）を立てる側。
- `PlayerStateSpinCap::isEnableReThrowCap`（Down throw 後の再投げ不可期間）。
- HackCap ActorParam の romfs 値（`戻り強さ`・`戻り最高速度`・`ターン限界角度`・`投げる高さ`・`[転がし投げ]姿勢追従[接地/空中]`）。
