# MASTER反映案: Ghidra decompile（air / spincap グループ、SMO 1.0.0）

作成 2026-12-07。MASTERは未編集。資料は LunaKit `hakkun` の `research/re/ghidra100/re100_all.c`（Ghidra 12.1.2、SMO 1.0.0）。
以下のリンクの `R` は `https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c`。

読んだ関数と行範囲（re100_all.c）:

| 関数 | 行 |
|---|---|
| `PlayerActionAirMoveControl::setup` | L43–L187 |
| `PlayerActionAirMoveControl::verticalizeStartMoveDir` | L236–L285 |
| `PlayerActionAirMoveControl::update` | L286–L484 |
| `PlayerActionAirMoveControl::isHoldJumpExtend` | L485–L505 |
| `rs::calcJumpInertia` / `rs::calcJumpInertiaWall` | L10635–L10688 / L10759–L10796 |
| `rs::moveDivingJump` | L11290–L11347 |
| `al::addVectorLimit` / `al::alongVectorNormalH`（run・roll グループで同時に出力されたもの） | L11529–L11587 / L11588–L11679 |
| `HackCapStateThrowStay::isEnableAppendAttack` | L2–L42 |
| `PlayerJudgePreInputCapThrow::update` / `judge` | L5949–L6046 / L6047–L6070 |
| `PlayerStateSpinCap::appear` / `kill`・`update`・`control` | L8929–L9006 / L9007–L9068 |
| `PlayerStateSpinCap::isEnableCancelHipDrop` / `isEnableCancelAir` / `isEnableCancelGround` / `isEnableReThrowCap` | L9149–L9181 / L9182–L9213 / L9234–L9260 / L9296–L9337 |
| `PlayerStateSpinCap::exeSpinGround` / `updateSpinGroundNerve` | L9357–L9422 / L9423–L9638 |
| `PlayerStateSpinCap::exeSpinAir` / `updateSpinAirNerve` / `exeFall` | L9665–L9750 / L9751–L9984 / L10009–L10054 |

意味づけの照合に使ったもの:

- PlayerConst の getter（vtable slot → 名前・既定値）: LunaKit RE `re-batch2/player-physics/PlayerConst_table.tsv`。例: slot `0x600/0x608/0x610` = `JumpAccelFront/Back/Turn` 0.5 / 1.0 / 0.3、`0x880` = `FallSpeedMax` 35、`0x1d0` = `NormalMinSpeed` 3、`0x388` = `SpinBrakeFrame` 15、`0x3b0` = `SpinBrakeRate` 0.95、`0x3d0` = `SpinRoundLimitDegree` 5、`0x390/0x398/0x3a0` = `SpinAirJumpPower` 6 / `SpinAirSpeedMax` 7 / `GravitySpinAir` 0.3、`0x5e0/0x5f0/0x5f8` = `JumpGravity` 1.5 / `JumpMoveSpeedMin` 11 / `JumpMoveSpeedMax` 30。
- `setup` の引数の意味: Decomp PR #1327 `PlayerStateJump.cpp` L614–618（`setup(mMoveSpeedMax, NormalMaxSpeed, mExtendFrame, mJumpPower, mJumpGravity, 0, JumpInertiaRate)`）と、Ghidra上での各引数の使われ方（第5引数→重力として `addVelocityToGravity`、第6引数→毎frame減る入力無効カウンタ）を突き合わせた。
- SpinCap の nerve 名: decomp `data/file_list.yml` L128342–L128362 の定義順（Fall, SpinGroundSeparate, SpinGround, SpinAirSeparate, SpinAir）と、`appear` の分岐（接地なら `isSeparateSingleSpin ? 0x…78 : 0x…80`、空中なら `? 0x…88 : 0x…90`）が一致するので、`…70`=Fall、`…78`=SpinGroundSeparate、`…80`=SpinGround、`…88`=SpinAirSeparate、`…90`=SpinAir と対応づけた [Game code推定]。Separate は 2P（おすそわけ）用。
- `this[0x10]` は `al::NerveStateBase::mIsDead`（`NerveExecutor` の `mKeeper` が 0x8、続く `bool mIsDead = true` が 0x10。master `NerveStateBase.h`）。
- `PlayerSpinCapAttack::isCapSpinAttack()` は `HackCap::isSpinAttack()`（HackCap の nerve が `SpinAttack` か）を返すだけ。`HackCap::startSpinAttack` が `SpinAttack` nerve に入れ、`startCapSpinAttack(Air)` が投げ始め（step 0）にそれを呼ぶ。つまり **`isCapSpinAttack` = Cappy がまだ手を離れていない（投げフレーム前）** [Game code推定。根拠の逆アセンブル `re-batch2/hackcap/s/` は作業途中の資料で [未検証] 扱い]。

---

## 案1 §3.8 jumpの水平cap: 式の確定と [要再検証] の解除

**疑問**（§3.8）: 「LunaKit RE に保存された … 注釈付き逆アセンブルを読んだもの。レジスタと引数の対応はRE資料の本文に無いので、RE側での確認が残る [要再検証]」。cap は `max(v0, min(|inertia| + baseCap, moveSpeedMax))` でよいか。

**挿入先**: §3.8 の擬似コード（```cpp // AirMoveControl::setup(...)```）の直後、「- Jump state の通常jumpでは …」の箇条の前。

**追記本文**:

> [Game code 1.0.0]（Ghidra decompile、`PlayerActionAirMoveControl::setup` / `update`）上の式は引数の対応も含めて decompile で確認できた。`setup(moveSpeedMax, baseCap, extendFrame, jumpPower, gravity, noInputFrame, inertiaRate)` の順で、
>
> ```cpp
> // setup（jump開始frame）
> h   = |velocity を接地面法線（無ければ重力）に垂直な面へ射影し、さらに重力に垂直にした成分|;
> dir = normalize(その水平成分);  if (dir == 0) dir = 水平Facing;   // Initial Direction
> if (setMaxJumpSpeed済み) h = clamp(h, minJumpSpeed, maxJumpSpeed);
> moveVel = (h >= NormalMinSpeed 3) ? h * dir : 0;                 // 慣性の向きの判定にだけ使う（案2）
> inertia = calcJumpInertia(moveVel, inertiaRate);                  // 壁jumpは calcJumpInertiaWall
> v0  = min(moveSpeedMax, h);
> cap = max(min(moveSpeedMax, |inertia| + baseCap), v0);            // get_64()
> velocity = v0 * dir + 上 * jumpPower + inertia;                   // inertia は cap と無関係に全量入る
> ```
>
> 毎frameの `update` の最後は「`dir` 軸と横軸のそれぞれで、成分の長さを `cap` に切る（`al::limitVelocityDir` を2回、正負とも）」→「下向きに動いているときだけ、重力方向の成分を `FallSpeedMax` 35 に切る」の順。加速を足した**後**に切るので、各軸の成分はそのframeの終わりに必ず `cap` 以下になる。`inertia` が横向きを含むと、jump開始frameから横軸の成分を持つ（§5.5.1 の Wiki「moving platform由来のjumpはaction開始時点からSideways componentを持つ」と一致）。第6引数 `noInputFrame` は「この数のframeは空中の入力加速をしない」カウンタで、Jump state は0を渡す。

**ラベル操作**: 該当段落の `[要再検証]` を削除し、出典を `[Game code 1.0.0]（Ghidra decompile）+ [Decomp PR #1327 / Matching]（Jump側の引数）` に置き換える。末尾に `RE裏付け: 一致（cap の式・軸ごとの制限・引数の対応）` を付ける。元ソース追加: [`setup` の cap 計算 L115–L170](R#L115-L170) / [`update` の軸ごとの制限 L424–L429](R#L424-L429)。

---

## 案2 §5.5.2 / §3.8 足場の慣性 `calcJumpInertia` の中身

**疑問**（§5.5.2）: 「観測された約0.7×はこの `JumpInertiaRate` と値が一致する。どの成分（同方向のみか、横・逆方向も含むか）に掛かるかは、Jump stateの該当処理が未解析のため未確定。 [未RE]」／§3.8「`calcJumpInertia` の中身は [未RE]」。

**挿入先**: §5.5.2 の最後の `[Game code推定] 観測された約0.7×は…[未RE]` の段落の直後。

**追記本文**:

> [Game code 1.0.0]（Ghidra decompile、`rs::calcJumpInertia`）Jump state など `PlayerActionAirMoveControl::setup` を通るjumpの開始frameに、足場の慣性 `inertia` は次のように作られ、velocityへ**直接**足される（§3.8 の式）。
>
> ```cpp
> if (!isCollidedGround) return 0;                         // 地面に触れていなければ慣性なし
> g    = verticalize(calcMovePowerGround(接地点), 重力);    // 足場の1frameの移動量の水平成分
> rate = JumpInertiaRate;                                  // 既定値 0.7
> if (Marioの水平速度 h >= NormalMinSpeed 3)               // moveVel が0でないとき
>     rate *= max(0, dot(normalize(g), dir));              // dir = Marioの水平移動方向
> inertia = g * rate;
> ```
>
> | Marioの状態 | 足場の動きとの向き | 引き継ぐ量 |
> |---|---|---|
> | 水平速度 3以上 | 同じ向き | 足場速度 × 0.7（Xiivler 2025-06-10 の約0.7×と一致） |
> | 水平速度 3以上 | 斜め（角 α） | 足場速度 × 0.7 × cos α（**向きは足場の向きのまま**） |
> | 水平速度 3以上 | 直交〜逆向き | 0 |
> | 水平速度 3未満（ほぼ静止） | 向きに関係なく | 足場速度 × 0.7 |
>
> - 例: 速度10で動く足場の上を同じ向きに14で走ってjump → `inertia` = 7、初速 = 14 + 7 = 21、`cap` = max(min(30, 7+14), 14) = **21**。直交方向へ走ってjumpすると `inertia` = 0、`cap` = 14。
> - 静止してjumpすると、足場の向きに0.7倍が入り、Facing（Initial Direction）と足場の向きがずれていれば横軸の成分になる。
> - 壁から蹴るjump（AirMoveControl の壁フラグ）は `rs::calcJumpInertiaWall` を使い、壁の動きの水平成分 × rate を**向きの判定なし**で足す。
> - `calcMovePowerGround`（足場の移動量そのもの）の中身と、`PlayerExternalVelocity` の「離陸後1 frameの外力」（上の段落）が同じjumpで二重に効くかは [未RE]。

**ラベル操作**: 既存の `[Game code推定] … [未RE]` の段落はそのまま残し、直後に上を追加し、`RE裏付け: 一致（Xiivler 2025-06-10「同方向jumpで約0.7×」= JumpInertiaRate 0.7 × cos 0°）` を付ける。§3.8 の「[Game code推定: … `calcJumpInertia` の中身は [未RE]]」は「`calcJumpInertia` は§5.5.2（案2）。Bouncy Object Bounce が同じ `setup` を通るかは [未RE]」に縮める。元ソース: [`rs::calcJumpInertia` L10635–L10688](R#L10635-L10688) / [`rs::calcJumpInertiaWall` L10759–L10796](R#L10759-L10796) / [`setup` の `moveVel`（NormalMinSpeed判定）L128–L143](R#L128-L143)。

---

## 案3 §4.1 hold延長: 重力なしframe数は `n`（= holdしたframe数、上限10）

**疑問**（re-todo「hold延長の『A/Bを押したframe数』と『重力なしframe数』の対応（n か n+1 か）」）と、§4.1 の `[Game code推定] 延長0のjumpでは初frameから重力が掛かる`。

**挿入先**: §4.1 の擬似コード（```cpp // PlayerActionAirMoveControl::update（Jump stateの縦方向）```）の直後、「メンバー名（…）はLunaKit REの呼び方」の段落の前。

**追記本文**:

> [Game code 1.0.0]（Ghidra decompile、`setup` / `update`）+ [Decomp PR #1327 / Matching]（Jump state は最初のframeに `setup` → 同じframeに `update`）: `setup` は `counter = 0`、`holding = (extendFrame > 0)` にする。jump の step 0 から `update` が走るので、step k の `counter` は k+1 になり、**重力を足さないのは step 0 〜 extendFrame−1 の最大 `extendFrame` frame**（既定10）。holdの確認はそのframeの判定に使われ、離したframe自身はまだ重力なし（1 frame 遅れ）。
>
> | ボタンの状態 | 重力なしのframe（step） | 重力の開始 |
> |---|---|---|
> | jump の step 0 で既に離している | step 0 だけ（1 frame） | step 1 |
> | step r で初めて離れた（1 ≤ r ≤ 9） | step 0〜r（r+1 frame） | step r+1 |
> | step 9 まで押し続けた | step 0〜9（10 frame） | step 10 |
>
> Jump の step 0 は入力frame F の次のframe（§8.2.1 と同じ）なので、**F から k frame（1 ≤ k ≤ 10）押すと、vY一定のframeは k frame**（初速のframeを含む）になる。Movement Data の「hold 1〜10」「最大10f」と1対1で対応し、`n+1` にはならない。延長0のjump（`holding` が最初から false）は step 0 から重力が掛かる。

**ラベル操作**: §4.1 の `[Game code推定] 延長0のjumpでは初frameから重力が掛かるため、…` の `[Game code推定]` を `[Game code 1.0.0]` に上げる（`setup` が `holding = extendFrame > 0` にすることを decompile で確認）。`RE裏付け: 一致（Movement Data「holdしている間（最大10f）はvY一定」、hold k frame = vY一定 k frame）` を追加。元ソース: [`setup` の `holding` / `counter` L172–L177](R#L172-L177) / [`update` のhold延長 L321–L342](R#L321-L342) / [PlayerStateJump.cpp L585–L652（setup の後に同じframeで update）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L585-L652)。

---

## 案4 §5.1 Vectoring: Front / Back の切り替え条件と、空中で軸が回らないこと

**疑問**（§5.1）: 「加速の符号ごとの使い分け（Back 1.0 と Front 0.5 の切り替え条件）と、空中で軸が入力で回るかは [未RE]」。

**挿入先**: §5.1 の `[Game code 1.0.0]（§3.8 と同じ根拠）Jump state の空中移動では、…` の段落を置き換える（または直後に追加し、その段落の末尾「→ … 加速の切り替え条件と軸の更新は [未RE]」を削除）。

**追記本文**:

> [Game code 1.0.0]（Ghidra decompile、`PlayerActionAirMoveControl::update`）`PlayerActionAirMoveControl` を使う空中action（Jump系、空中CT、CT後の落下など）の水平加速は、毎frame次の順で計算される。
>
> ```cpp
> // update（入力無効カウンタが0のframeだけ）
> dir = verticalize(dir, 重力);                       // Initial Direction（setup で決めた軸）
> if (dot(velocity, dir) < 0) dir = -dir;             // 軸の「前」を今の速度の向きへ合わせる（符号だけ反転）
> f = dot(dir, input);                                // input = stick（長さ0〜1、水平）
> a = (f > 0 || |dot(velocity, dir)| < 0.001) ? JumpAccelFront /*0.5*/ : JumpAccelBack /*1.0*/;
> velocity += a * f * dir;                            // 前後成分
> velocity += JumpAccelTurn /*0.3*/ * (input - f * dir); // 横成分（inputのdirに垂直な部分すべて）
> limitVelocityDir(dir, cap); limitVelocityDir(side, cap); // 軸ごとに長さで切る（§3.8）
> ```
>
> - **Front / Back の切り替え**: 「stickの前後成分が、その時点の速度の向き（軸に沿った成分の符号）と同じ側なら 0.5、逆側なら 1.0」。軸方向の速度がほぼ0（|v·dir| < 0.001）のときは向きに関係なく 0.5。
> - 減速が0をまたぐframeは、そのframeの加速がまだ Back 1.0 で計算される（例: 前0.4・stick真後ろ → そのframeで −0.6）。次のframeで軸の符号が反転し、同じ真後ろ入力が「前」扱いになって 0.5 で加速する。Wiki §5.1「0を越えて逆向きへ加速する段階では 0.5」と一致し、またぐframeだけ 1.0 が掛かる点が追加。
> - **空中で軸は回らない**。軸 `dir` は jump開始（`setup`）時の水平速度の向き（0ならFacing）で固定され、`update` では符号の反転しかしない。Facingの旋回（`PlayerActionTurnControl`、§6.5）は姿勢だけを回し、加速の軸には効かない。軸が作り直されるのは、新しいstate / nerve が `setup` を呼んだとき（空中CT、CT後の落下、Cap Bounce など、案6）と、2D areaで `verticalizeStartMoveDir` が固定方向へ射影するときだけ。
> - 横成分は「stickのうち軸に垂直な部分 × 0.3」なので、Movement Data §5.2 の `a_side = m · 0.3 · sinθ`、`a_forward = m · (0.5 or 1.0) · cosθ` と一致する（θは今の速度の向きから測ったstick角）。

**ラベル操作**: §5.1 の `[未RE] 空中の水平方向の処理（…）はRE資料では未解析` の行に「→ 案4（Ghidra decompile）で解消」を追記。§5.1 冒頭の `RE裏付け: 一致（定数のみ）` を `RE裏付け: 一致（定数と切り替え条件。0をまたぐframeは1.0）` に更新。元ソース: [`update` の軸の反転と加速 L390–L422](R#L390-L422) / [`verticalizeStartMoveDir` L236–L285](R#L236-L285)。

---

## 案5 §4.9 / §5.5.4 / §33 Dive: `moveDivingJump` の構造（cap計算順は1段深い関数）

**疑問**（§4.9）: 「`moveDivingJump` の中身（cap と side accel の計算順、§33「Dive cap calculation order」の約20.0004）はNDで [未RE]」。

**挿入先**: §4.9 の `RE裏付け: 一致（PlacidMink …）。moveDivingJump の中身 … [未RE]。` の文を次に置き換える。

**追記本文**:

> [Game code 1.0.0]（Ghidra decompile、`rs::moveDivingJump`）Diveの毎frameは、水平と縦を完全に分けて計算する。
>
> ```cpp
> vH = verticalize(velocity, 重力);
> controlDirectionalVelocity(&vH, input, accel 0, brake 0.5, max 20, min 2.5, side 0.125);  // 水平はすべてここ
> vV = parallelize(velocity, 重力);
> addVectorLimit(&vV, 重力 * HeadSlidingGravityAir(2), FallSpeedMax(35)); // 下向き成分が35に達するまで足す
> velocity = vH + vV;
> Facing を vH の向きへ SlerpQuatGrav(0.4) で近づける;
> ```
>
> - 縦の `addVectorLimit` は「足す向きの成分が上限未満なら、上限までの差と足す量の小さい方だけ足す」で、既に35を超えている成分を減らしはしない。
> - **20 u/fr の cap と横加速 0.125 の順序は `rs::controlDirectionalVelocity` の中にあり、この関数は今回の decompile に含まれない** [未RE]。Xiivler の約20.0004（cap が先、横加速が後）の確認はこの関数待ち。

**ラベル操作**: §4.9 の `[未RE]` は残し、範囲を `rs::controlDirectionalVelocity`（`0x55cbc0`）に絞る。§5.5.4 の末尾に「→ 計算順は `rs::controlDirectionalVelocity` の中（§4.9、[未RE]）」を追記。§33 表「Dive cap calculation order」の行に同じ注記。元ソース: [`rs::moveDivingJump` L11290–L11347](R#L11290-L11347) / [`al::addVectorLimit` L11529–L11587](R#L11529-L11587)。

---

## 案6 §5.4 / §5.5.1 / §23.8 / Appendix 空中CT（SpinAir）の水平・縦と、CT後の落下

**疑問**: §5.4「Cap Throw で vector basis を作り直せる」のコード裏付け。re-todo「Fall stateの重力キー … Air CT → Falling で vectorの軸が作り直されるか」「空中Cap Throw中の旋回の設定値」。§4.10系の Air CT「24f後Falling」。

**挿入先**: §5.4 の末尾（「RCVもこの考え方と…」の後）に新しい段落として。§23.8 の表にも1行追加（下記）。

**追記本文**:

> [Game code 1.0.0]（Ghidra decompile、`PlayerStateSpinCap::updateSpinAirNerve` / `exeSpinAir` / `exeFall`）空中CTは、Jump と同じ `PlayerActionAirMoveControl` を **CT開始frameに `setup` し直す**ので、Initial Direction・cap・重力がすべて作り直される。
>
> | 区間 | `setup` の値（PlayerConst既定値） | 結果 |
> |---|---|---|
> | CT開始（SpinAir の step 0） | moveSpeedMax = baseCap = `SpinAirSpeedMax` 7、延長0、jumpPower = `SpinAirJumpPower` 6、重力 `GravitySpinAir` 0.3、慣性0 | 水平初速 = min(h, 7)（**向きはCT直前の水平速度の向き**。Facingや投げ方向ではない）、`cap` = 7、vY = +6（初frameに重力で 5.7） |
> | SpinAir 中（step 0〜23） | — | 前後・横とも 0.5 / 1.0 / 0.3 の加速、各軸7（合計 7√2 ≈ 9.90）。重力 0.3 |
> | step 23 で Cappy が手を離れていれば SpinCap 内の `Fall` nerve へ（24 frame 後） | moveSpeedMax = `JumpMoveSpeedMax` 30、baseCap = `JumpMoveSpeedMin` 11、jumpPower = その時点の縦速度（そのまま保つ）、重力 `JumpGravity` 1.5 | 軸を**その時点の水平速度の向きで作り直す**。`cap` = max(11, min(h, 30))。SpinAir 中は h ≤ 9.90 なので通常 `cap` = 11 |
>
> - Movement Data の Air CT「cap 7、Total 9.8995、`min(v1,7)`、vY 5.7 / 0.3、24f後Falling」、Falling「`max(v0,11)`、上限30」と全項目一致する。
> - CT後の落下の重力キーは `JumpGravity`（1.5）。月面の値は `PlayerConstMoon` 側（VCは月0.4で計算）。
> - Jump 中に24で飛んでいても、空中CTの瞬間に水平速度は7へ切り詰められる（`v0 = min(h, 7)`）。
> - 空中CT中の Facing は `PlayerActionTurnControl` で stick の方へ回り、姿勢の補間率は `SlerpQuatRate` 0.15（Marioが大きく傾いた姿勢から投げたときだけ `SlerpQuatRateSpinAir` 0.1、stick が無ければ投げ方向へ）。旋回の角速度の設定（`setupTurn` の値）は SpinCap の constructor にあり [未RE]。

§23.8 の表に追加する行:

> | 空中CT / CT後の落下 | （VCの既定どおりなら一致） | CT開始で水平 = min(h,7)・軸 = 直前の速度の向き、24f後の落下で軸を作り直し cap 11・重力1.5（§5.4） | VCが「CT後の落下で軸をresetする」計算はコードと一致 |

**ラベル操作**: 新規段落に `[Game code 1.0.0]`。旋回角速度の設定は `[未RE]`。Appendix B-2 の Air CT 行と Falling 行に `RE裏付け: 一致（SpinCap が setup に渡す値）` を追記。re-todo「Fall stateの重力キー … 軸がresetされるか」は空中CT後については解消（PlayerStateFallHakoniwa 側の通常Fallは wall グループ）。元ソース: [`updateSpinAirNerve` の `setup` L9948–L9963](R#L9948-L9963) / [`exeSpinAir` の Fall 遷移 L9741–L9747](R#L9741-L9747) / [SpinCap `exeFall` の `setup` L10025–L10040](R#L10025-L10040) / [`setup` L43–L187](R#L43-L187)。

---

## 案7 §8.5 CT中のGP受付区間（`isEnableCancelHipDrop`）と、空中CT中の着地

**疑問**（§8.5）: 「受付区間 `isEnableCancelHipDrop` がCTの何frame目から開くかは `PlayerStateSpinCap`（ND）にあり [未RE]」、末尾の `[未RE] CT中のGP受付（…）の区間はRE資料・decompとも未解析`。

**挿入先**: §8.5 の末尾の `[未RE] CT中のGP受付…` の行を置き換える。

**追記本文**:

> [Game code 1.0.0]（Ghidra decompile、`PlayerStateSpinCap::isEnableCancelHipDrop` / `isEnableCancelAir` / `exeSpinAir`）CT中のGP受付は次のとおり（1P、`step` は SpinCap nerve の step。step 0 = CT入力frame F の次のframe）。
>
> ```cpp
> isEnableCancelAir     = nerve == Fall || (nerve == SpinAir && (mIsDead || step > 22));  // 地上nerveでは常にfalse
> isEnableCancelHipDrop = isEnableCancelAir || (nerve == SpinAir && !Cappyが手元で回転中);
> // 「Cappyが手元で回転中」は投げフレームN（ボタン8・振り7・3投目2）の step で Cappy を発射すると false になる
> ```
>
> - **空中CTのGP受付は、Cappyを発射した step N から**（N = §8.2.1 の空中の投げフレーム）。`exeSpinCap` はstateの更新の後にGP判定をするので、発射した step そのものでGPのtriggerが通る。入力frameで数えると **ボタン F+9、振り・2投目 F+8、3投目 F+3**。§8.2 表の「Jump/GP」列（Single(air) 9、Motion/Up/Down/Spin 8、Triple 3）と一致する。
> - それより前（Cappyが手元にある間）に押したZL/ZRは評価されない（triggerのみ、§8.5上の段落）。
> - 地上CT（SpinGround）は `isEnableCancelHipDrop` の対象外（GPは高さ40以上が必要なので地上からは出ない）。
> - **GP以外の空中遷移（崖つかまり・wall slide・Cap Return など `tryChangeNerveFromAir`）と着地処理は、`isEnableCancelAir` が真になる step 23 以降**。空中CTの step 0〜22 に着地しても、SpinCap はそのまま SpinAir の処理（重力0.3・各軸cap 7）を続け、`setNerveOnGround` へ進むのは step 23（入力frameから F+24）から [Game code 1.0.0。実際の着地挙動の観測は無い [要再検証]]。

**ラベル操作**: `[未RE] CT中のGP受付…` を削除して上に置き換え。§8.5 の「受付区間 … [未RE]」の文の `[未RE]` を「→ 下の [Game code 1.0.0] で解消」に。`RE裏付け: 一致（§8.2 Jump/GP列 = 投げフレーム+1）`。元ソース: [`isEnableCancelHipDrop` L9149–L9181](R#L9149-L9181) / [`isEnableCancelAir` L9182–L9213](R#L9182-L9213) / [`exeSpinAir` L9665–L9750](R#L9665-L9750) / [LunaKit RE `exeSpinCap.s` L16–L94（stateの更新の後にGP判定・cancelAir・cancelGround）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/s/exe/exeSpinCap.s#L16-L94) / [`PlayerSpinCapAttack.s` L824–L826（`isCapSpinAttack` = `HackCap::isSpinAttack`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/hackcap/s/PlayerSpinCapAttack.s#L824-L826)。

---

## 案8 §8.7 / §8.1 HCT可能期間（`isEnableAppendAttack`）

**疑問**（§8.7、§8.1 L2131付近、§8.0 の未解明）: 「`tryAppendAttack` は最初に `HackCapStateThrowStay::isEnableAppendAttack()`（未実装）を見るので、追加の条件があり得る [未RE]」。

**挿入先**: §8.1 の「**home-able / fully thrownとnerve**」段落の末尾、および §8.7 の最後（「HCT可能期間のframe・Cappyの移動距離もWiki記載なし。」の後）に1行の参照。

**追記本文**（§8.1 側）:

> [Game code 1.0.0]（Ghidra decompile、`HackCapStateThrowStay::isEnableAppendAttack`）追加の条件は1Pでは無い。
>
> ```cpp
> bool isEnableAppendAttack() {
>     if (mIsDead) return true;                    // ThrowStay state がまだ始まっていない（ThrowBrake・ThrowRollingBrake 中）
>     if (isNerve(Stay)) return true;              // 1P の ThrowStay
>     if (isNerve(SeparateMove)) return |vec| <= 2000;  // 2P（おすそわけ）だけ。vec の意味は [未RE]
>     return false;                                // 2P の SeparateJump / HipDrop 系など
> }
> ```
>
> したがって1PのHCT可能期間は **`ThrowBrake`（転がし投げは `ThrowRollingBrake`）の開始から、`ThrowStay` が終わるまで全部**で、`tryAppendAttack` を呼ぶ3つのexe（Decomp PR #1415、Wip）の範囲がそのまま可能期間になる。入力は振りのみ（`isTriggerAppendCapAttack`）。

§8.7 側:

> HCT可能期間: Cappyの `ThrowBrake`（Up/Down throw は `ThrowRollingBrake`）開始から `ThrowStay` の終わりまで（§8.1、[Game code 1.0.0]）。§8.2 の Home-able 〜 Fully Thrown 以後の stay がこれに当たる。

**ラベル操作**: §8.1・§8.0 未解明・§8.7（L2309付近）の「`isEnableAppendAttack` の中身は [未RE]」を削除し「→ 1Pは追加条件なし（案8）」。2Pの `SeparateMove` の距離2000の意味だけ `[未RE]`。元ソース: [`isEnableAppendAttack` L2–L42](R#L2-L42) / [master `NerveStateBase.h` L12–L23（`mIsDead` の既定値 true）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Nerve/NerveStateBase.h#L12-L23) / [LunaKit RE `HackCap.s`（`tryAppendAttack` を呼ぶのは `exeThrowBrake` L10046・`exeThrowRollingBrake` L12360・`exeThrowStay` L12471）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/hackcap/s/HackCap.s#L10227-L10240)。

---

## 案9 §8.2.1 CT先行入力: 一致の確認と、ボタンは両手振りの種類を上書きする点

**疑問**（§8.2.1）: 既存の擬似コード（LunaKit RE の逆アセンブルの読み）が decompile と一致するか。

**挿入先**: §8.2.1 の「先行入力:」の箇条の3つ目「両手同方向の振りの後10fは、片手の振りで種類を上書きしない。」の直後に子箇条として。

**追記本文**:

> - [Game code 1.0.0]（Ghidra decompile、`PlayerJudgePreInputCapThrow::update`）この保護（10f）は**片手の振りにだけ**効く。ボタン（Y/X、振りなし）はこの間でも種類を「ボタン」に上書きし、先行入力を10fに戻す。保護が立つのは種類が「両手」になったとき（両手同方向、または加速度センサー1個で片手の横・上振りを両手扱いにしたとき）だけ。残りframeと保護は毎frameの最初に1ずつ減るので、入力frame F から F+9 の10 frame judge が真になる（既存の記述と一致）。

**ラベル操作**: `RE裏付け: 一致（先行入力10f、片手振りの保護、消える3条件）` を §8.2.1 の先行入力の箇条の末尾に追加。元ソース: [`PlayerJudgePreInputCapThrow::update` L5949–L6046](R#L5949-L6046) / [`judge` L6047–L6070](R#L6047-L6070)。

---

## 案10 §8.12 Framethrow: 地上 / 空中の選び方、着地frameの速度（斜面の cos θ）、上限

**疑問**（§8.12 未解明）: 「地上SpinCap（`appear` / `exeSpinGround`）が着地frameの速度をどう扱うか（斜面での `cos θ`、上限の有無、15f decay）[未RE]」「`exeFall` がPlayerTriggerに入れる1 / 2 … がSpinCap側で何に使われるか、急斜面FTの後に何が起きるか [未RE]」「SpinCapが地上 / 空中のどちらで始まるかを決める処理（`appear`）は [未RE]」。

**挿入先**: §8.12「#### ゲームコード（なぜ着地frameだけCTが勝つのか）」の箇条の後、「#### 数値・速度」の前に新しい小見出し「#### 着地frameのCTの速度処理（`PlayerStateSpinCap::appear`）」。

**追記本文**:

> #### 着地frameのCTの速度処理（`PlayerStateSpinCap::appear`）
>
> [Game code 1.0.0]（Ghidra decompile、`PlayerStateSpinCap::appear`、`al::alongVectorNormalH`）SpinCap が地上 / 空中のどちらで始まるかと、FTの速度は `appear` で決まる。
>
> ```cpp
> bool ground = trigger.isOn(EActionTrigger 33)                 // 水面走り中の再投げ（exeSpinCap が立てる）
>            || (isOnGround && !trigger.isOn(EActionTrigger 2)); // exeFall: 着地で走れる角度の床なら1、それ以外2
> if (ground) {
>     if (trigger.isOn(EActionTrigger 1))                       // Fall の着地frameのCT（= FT）
>         velocity = alongVectorNormalH(velocity, 上, 地面法線);
>     → SpinGround（地上CT）
> } else → SpinAir（空中CT、案6）
> ```
>
> `alongVectorNormalH(v, up, n)` は「v の**水平成分だけ**を取り出し（縦の落下速度は捨てる）、それを `up × n`（斜面の等高線方向）を軸に斜面の傾き θ だけ回して斜面の面内へ倒す」関数で、**長さ（＝着地直前の水平速度）は保つ**。平らな床では単に縦成分を捨てる。
>
> | 着地面と速度の向き | FT直後の velocity | 水平成分 |
> |---|---|---|
> | 平らな床 | 水平速度そのまま | **35 → 35** |
> | 傾きθの斜面を真っすぐ上る / 下る向き | 長さ35のまま斜面に沿う | **35·cos θ**（30°で 30.31）。上りと下りで同じ |
> | 傾きθの斜面を等高線方向（横切る向き） | 変化なし | 35 |
> | 等高線から45°の向き、θ = 30° | 等高線成分24.75は保ち、勾配成分だけ cos θ 倍 | √(24.75² + (24.75·cos30°)²) ≈ **32.74** |
>
> - Xiivler 2025-06-02 の「平らなら35のまま、30°の斜面なら 35·cos30° = 30.31、下りも同じだけ悪い」は、斜面を上下方向に横切る向きの値として完全に一致する。斜面での損は「勾配方向の成分だけが cos θ 倍」なので、**斜面を斜め・横に横切るFTほど損が小さい**。
> - `appear` に速度の上限は無い（着地前の水平速度がそのまま入る）。その後の最初の15 frameは地上CTの処理（§9、案12）に入る。
> - **急斜面（走れない角度）への着地frameのCTは、`exeFall` が trigger 2 を立てるので、接地していても空中CT（SpinAir）として始まる**。すなわち vY = +6、水平速度 = min(h, 7)、各軸cap 7（案6）。急斜面FTで「すべり落ちずにCTになる」（wyatt_theg0at / Parxio 2026-06-17）は、坂すべりより先に空中CTの上昇速度 +6 が入るためと説明できる。ただし「地上CTになる」という表現とは異なり、水平速度は7に切られる [Game code 1.0.0。急斜面FTの速度の実測は無い [要再検証]]。
> - `EActionTrigger` 1 / 2 の意味: 1 = 「Fallの着地frameに走れる角度の床でCTした（FT）」、2 = 「それ以外（空中、または急斜面）」。読むのは SpinCap の `appear` だけ（今回の範囲）。

**ラベル操作**: §8.12 未解明の「地上SpinCap … 速度をどう扱うか（斜面での `cos θ`、上限の有無、15f decay）[未RE]」を「→ 斜面の cos θ と上限なしは解消（案10）。15f decay は §9（案12）」に。「`exeFall` がPlayerTriggerに入れる1 / 2 … [未RE]」を解消。「`PlayerStateSpinCap::appear`、decomp未着手）は [未RE]」の文を削除。数値表の「傾き θ の斜面でFT」行に `RE裏付け: 一致（alongVectorNormalH で長さを保って斜面へ倒す → 水平は cos θ）` を追加。表の下の「斜面での `cos θ` 倍は … [未RE]」の文は削除。元ソース: [`appear` L8929–L9006](R#L8929-L9006) / [`al::alongVectorNormalH` L11588–L11679](R#L11588-L11679) / [LunaKit RE `exeFall.s` L7–L24・L71–L72（trigger 1 / 2）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/s/exe/exeFall.s#L7-L72)。

---

## 案11 §8.12 訂正: 空中CTの後の落下は PAH の Fall ではない（着地frameのCTはFTにならない）

**疑問・既存文**（§8.12）: 入力と成立条件の表「直前のstate | **Fall（落下）からの着地**であること。Fallになるのは、…空中CT（RC後の空中CTを含む）が終わったとき、など | [Game code 1.0.0]（判定順）」、および「空中CTの最中（SpinCap state中）に着地した場合: `exeSpinCap` は『再投げ可能（`isEnableReThrowCap`）でCT入力があれば再投げ』を着地処理より先に調べ … RC → 空中CT → 落下 → 着地、という流れでは通常Fallの着地frameがFTのframeになる」。

**挿入先**: §8.12「#### ゲームコード」の最後の箇条（「空中CTの最中（SpinCap state中）に着地した場合: …」）を置き換え、表の「直前のstate」行の「空中CT（RC後の空中CTを含む）が終わったとき、」を削除。

**追記本文**（置き換える箇条）:

> - 空中CTの後: SpinCap state は空中で終わらない。SpinAir は24 frame後に **SpinCap の中の `Fall` nerve** へ移り（案6）、Marioの nerve は `SpinCap` のまま着地まで続く。この間の `exeSpinCap` は `isEnableCancelAir` の分岐（Cap Return → `tryChangeNerveFromAir` → 走れる角度の床への着地なら `setNerveOnGround` → それ以外でCT入力があれば `tryStartCapSpinAirMiss`）だけを通る。`tryChangeNerveFromAir` は SpinCap 中はCTを試さない。したがって [Game code 1.0.0]:
>   - 空中CTの後の落下中にCTを押すと、**Cappyを投げない空振り（`SpinCapAirMiss`）**になり、先行入力も消費される。
>   - 着地frameにCTを押しても着地処理（`setNerveOnGround`）が先に成立し、CTは**先行入力として次のframeの Run / Wait 等で普通の地上CT**になる（trigger 1 が立たないので `alongVectorNormalH` も通らない）。つまり**空中CTの後の着地frameはFTにならない**。
>   - 再投げ（`isEnableReThrowCap`）は地上の SpinGround nerve でしか真にならず、空中CT中・その後の落下中には関係しない（案13）。
>   - FTの直前stateとして使える Fall（PAH の `Fall`）は、足場から歩いて・走って出たとき、地上CT（RC を含む）の state がアニメ終了で終わって空中にいたとき（`setNerveOnGround` が非接地なら Fall にする）など。Discordの「RC後の空中 → FT」は、RCの地上CTのまま空中へ出て、そのstateが終わって Fall になった場合と読める [Game code推定]。「RC後に空中CT → 落下 → 着地frameのCTで速度を保つ」（§12系 L3000付近の記述）はコードと合わない [要再検証]。

**ラベル操作**: 置き換えた箇条は `[Game code 1.0.0]`。§12 の「RC後に空中CT → 落下 → 着地frameにCTして速度を保つ使い方は Framethrow（§8.12）」（L3000付近）と §8.12「関連技との関係」表の RC 行「RC後の空中CTが終わって落下 → 着地でFT、という組み合わせが多い。」に `[要再検証]（空中CT後の落下は SpinCap 内の Fall で、着地frameのCTは通らない。§8.12）` を付ける（文は消さない）。元ソース: [`exeSpinAir` の Fall 遷移 L9741–L9747](R#L9741-L9747) / [`isEnableCancelAir` L9182–L9213](R#L9182-L9213) / [`kill`・`update`・`control` L9007–L9068（空中で state を終える処理が無い）](R#L9007-L9068) / [LunaKit RE `exeSpinCap.s` L43–L94・L118–L127（cancelAir 分岐と `tryStartCapSpinAirMiss`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/s/exe/exeSpinCap.s#L43-L127) / [LunaKit RE `tryChangeNerveFromAir.s` L40–L50（SpinCap 中はCTを試さない）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/s/exe/tryChangeNerveFromAir.s#L40-L50)。

---

## 案12 §9 Grounded CT: 15f の5% decay の正体と、その後の -0.1167

**疑問**（§9）: 「[未RE] Grounded CT中のvelocity redirect・15fの5% decay（`PlayerStateSpinCap` の地上処理）はRE資料では未解析」。§9.2「Facing方向成分に5%/fr decay」はコードでもFacing成分だけか。

**挿入先**: §9 冒頭の `[未RE] Grounded CT中の…` の行の直後。

**追記本文**:

> [Game code 1.0.0]（Ghidra decompile、`PlayerStateSpinCap::updateSpinGroundNerve` / `exeSpinGround`）地上CT（SpinGround nerve）の毎frameは次のとおり（通常の床。氷は§9.4）。
>
> ```cpp
> if (step == 0) {
>     throwDir = (投げ方向を計算);                        // 内部関数（未命名）、[未RE]
>     Facing を throwDir へ即座に向ける;                   // slerpUpFront(rate 1.0)
> }
> if (step < SpinBrakeFrame /*15*/ && !強制Run && !水面走り) {
>     rs::moveInertiaTurn(..., normalize(stick),
>         SpinBrakeRate 0.95, SpinRoundLimitDegree 5, GravityMove 7, GravityAir 1.5, FallSpeedMax 35);
>     Facing を moveInertiaTurn が返す回転で回す（補間 SlerpQuatRate 0.15）;
> } else {
>     if (step == 15) GroundMoveControl.setup(NormalMaxSpeed 14, NormalMinSpeed 3, NormalAccelFrame 40,
>                                             StickOnBrakeFrame 120, NormalBrakeFrame 10, GravityMove 7, ...);
>     GroundMoveControl.update();                         // 走行と同じ地上移動
> }
> // exeSpinGround: アニメ終了かつCappyが手を離れていれば state を終える → setNerveOnGround
> ```
>
> - Movement Data の「最初 **15f**」は `SpinBrakeFrame` 15（step 0〜14）、「**5%/fr**」は `moveInertiaTurn` に渡す `SpinBrakeRate` 0.95 と一致する。
> - 「以後 **−0.1167 u/fr²**」は、step 15 から通常の地上移動（Run と同じ `PlayerActionGroundMoveControl`）に切り替わり、14超の速度が `NormalMaxSpeed` 14 ÷ `StickOnBrakeFrame` 120 = 0.11667 ずつ落ちるため、と読める（§3.4 の Run の 7/60 と同じ）[Game code推定: GroundMoveControl の中身は run グループ]。
> - 最初の15 frameは stick の**向きだけ**（正規化した入力）が `moveInertiaTurn` に渡る。0.95 が Facing 方向の成分だけに掛かるか、redirect の角度制限 5°（`SpinRoundLimitDegree`）がどう効くかは `rs::moveInertiaTurn` の中にあり、今回の decompile に含まれない [未RE]。
> - 投げ方向（Facing）を決める内部関数も [未RE]。

**ラベル操作**: §9 冒頭の `[未RE]` を「redirect の中身（`rs::moveInertiaTurn`、`0x564da8`）と投げ方向の計算（`0x4831b8`）は [未RE]」に縮める。§9.2 に `RE裏付け: 一致（15f = SpinBrakeFrame 15、5% = SpinBrakeRate 0.95、−0.1167 = 14/120 [推定]）。Facing成分だけかは [未RE]`。元ソース: [`updateSpinGroundNerve` L9423–L9638（15f の分岐 L9522–L9575、GroundMoveControl の setup L9586–L9619）](R#L9522-L9619) / [`exeSpinGround` L9357–L9422](R#L9357-L9422)。

---

## 案13 §8.12 / §8.0 再投げ（`isEnableReThrowCap`）・Double FT の最短間隔・Down throw 後の再投げ

**疑問**: §8.12「Double FTの2投目を最短何frameで投げられるか（`isEnableReThrowCap` / `isEnableCancelGround` の条件）[未RE]」。§8.0 / §8.1「Down throw 後に再投げできない期間は … Mario 側（`PlayerStateSpinCap::isEnableReThrowCap`）の処理と考えられる … [未RE]」。

**挿入先**: §8.12 の「#### 効果・用途」の Double framethrow の箇条の直後。§8.0 の Down throw の箇条（L1983付近）には1行。

**追記本文**（§8.12）:

> [Game code 1.0.0]（Ghidra decompile、`isEnableCancelGround` / `isEnableReThrowCap` / `exeSpinGround`）地上CTの中からの2投目:
>
> ```cpp
> isEnableCancelGround = (nerve == SpinGround && !Cappyが手元で回転中);   // 1投目の発射stepから
> isEnableReThrowCap   = isEnableCancelGround && step >= 20;             // 2Pの Separate は接地角の条件付き
> // exeSpinCap: isEnableCancelGround → isEnableReThrowCap && CT判定 → SpinCap をやり直す
> ```
>
> - 地上CT state の中での再投げは **1投目の step 20（入力frameから F+21）以降**。それより前でも、アニメが終わって state が終われば Run / Wait に戻り、そこから普通にCTできる。
> - どちらの経路でも、CT判定（`tryActionCapSpinAttackImpl`）は Cappy が投げられる状態（戻っている）を要求するので、実際の最短は「step 20 / アニメ終了」と「Cappyが戻る時刻」の遅い方。
> - 地上CT中の Jump などの地上遷移は `isEnableCancelGround`、つまり発射stepから（§8.2「Jump/GP」列と一致）。

§8.0 の Down throw の箇条への追記:

> → Mario 側の `isEnableReThrowCap` には投げの種類による条件は無い（step ≥ 20 と発射済みだけ、案13）。Down throw 後に再投げできない期間は、Cappy が投げられる状態に戻らない側（`HackCap::isEnableSpinAttack` 等）にある [未RE]。

**ラベル操作**: §8.12 未解明の Double FT の行を「→ Mario 側の条件は解消（step 20 / アニメ終了）。Cappyが戻る時刻は種類ごとに §8.2」に。§8.0・§8.1・re-todo の「Down throw 後の再投げ不可期間（`isEnableReThrowCap`）」は対象を `HackCap::isEnableSpinAttack`（`0x3fd210`）に移す。元ソース: [`isEnableCancelGround` L9234–L9260](R#L9234-L9260) / [`isEnableReThrowCap` L9296–L9337](R#L9296-L9337) / [`exeSpinGround` のstate終了 L9413–L9420](R#L9413-L9420)。

---

## 案14 §9.4 Ice: 氷の上の Grounded CT の redirect 式

**疑問**（§9.4）: 「Iceではredirect規則が異なる。backward / near-backwardを除いて入力方向へより直接redirectしやすく…」のコード裏付け（MASTERに[未RE]表記は無いが根拠が無い）。

**挿入先**: §9.4 の段落の直後。

**追記本文**:

> [Game code 1.0.0]（Ghidra decompile、`PlayerStateSpinCap::updateSpinGroundNerve`）氷（`isOnGroundSkateCode`）の上では、地上CTの最初のframe（step 0）に速度を投げ方向へ**一度に**向け直し、最初15fの `moveInertiaTurn` は使わず step 0 から通常の地上移動（氷の `GroundMoveControl`）になる。
>
> ```cpp
> s = |地面に沿った速度|;  d = dot(throwDir, 地面に沿った速度);   // d = s·cos α（α = 速度と投げ方向の角）
> if (d >= 0)            speed = s;          // α ≤ 90°: 全部を投げ方向へ
> else if (-d <= s - (-d)) speed = s + d;    // 90° < α ≤ 120°: s(1 + cos α) を投げ方向へ
> else                   speed = d;          // α > 120°: 後ろ向き s·cos α（負）のまま、投げ方向の逆へ進む
> velocity = speed * throwDir;               // 地面法線方向の成分は捨てる
> ```
>
> | 速度と投げ方向の角 α | CT後の速度 |
> |---|---|
> | 0〜90° | 速さ s を**そのまま**投げ方向へ |
> | 90〜120° | s(1 + cos α)（120°で s/2）を投げ方向へ |
> | 120〜180° | |s·cos α|（180°で s）で**投げ方向と逆**へ |
>
> Wiki の「backward / near-backward を除いて入力方向へより直接 redirect」と一致し、境目が **120°** であることが追加。角度が15°以内か速さが3.5（`NormalMaxSpeed` × 0.25）未満かで出す効果（hit reaction）だけが変わる。

**ラベル操作**: `[Game code 1.0.0]`、`RE裏付け: 一致（Wiki「backward / near-backward を除いて直接redirect」。境目120°）`。元ソース: [`updateSpinGroundNerve` の氷の分岐 L9465–L9521](R#L9465-L9521)。

---

## 案15 §23.8 VCとの差: RCV の最初15f と空中CT中の旋回

**疑問**（§23.8 表）: 「Grounded CT（RCV）の最初15f | 速さ一定 | Facing成分に 5%/fr decay（§9.2 [Movement Data]）| … 地上CTは [未RE]」。re-todo「空中Cap Throw中の旋回の設定値」。

**挿入先**: §23.8 の表の該当行の「ゲーム」列と「影響の例」列を更新、案6の行を追加。

**追記本文**（該当行の差し替え）:

> | Grounded CT（RCV）の最初15f | 速さ一定 | 15f（`SpinBrakeFrame`）の間 `moveInertiaTurn` に 0.95（`SpinBrakeRate`）と stick の向きを渡す。step 15 から通常の地上移動で14超は −14/120（§9、案12） | Facingが直交から10°ずれると15fで約25u・速さ0.36の差（Movement Dataの「Facing成分だけ」を仮定）。どの成分に0.95が掛かるかは `moveInertiaTurn` [未RE] |

空中CT中の旋回（§23.8 本文または §6.5 への注記）:

> 空中CT中の Facing の旋回は `PlayerActionAirMoveControl` の `PlayerActionTurnControl` で行われ（案6）、水平加速の軸には効かない（案4）。旋回の角速度の上限（VCの6°/fr）を決める `setupTurn` の値は SpinCap の constructor（`0x481704`）にあり [未RE]。

**ラベル操作**: 行内の「地上CTは [未RE]」を「0.95 が掛かる成分は [未RE]（`rs::moveInertiaTurn`）」に縮める。元ソース: 案6・案12と同じ。

---

## 未解決のまま残すもの（理由1行）

| 項目 | §  | 理由 |
|---|---|---|
| Dive の20 cap と横加速の順序（約20.0004） | §4.9, §5.5.4, §33 | 水平はすべて `rs::controlDirectionalVelocity`（`0x55cbc0`）の中で、今回の decompile に無い |
| Grounded CT の 0.95 が Facing 成分だけか、5° の効き方 | §9.2, §23.8 | `rs::moveInertiaTurn`（`0x564da8`）が今回の decompile に無い |
| Grounded CT の投げ方向（Facing）の決め方 | §9.1, §12 | 未命名の内部関数 `0x4831b8`（352 B）が無い |
| Down throw 後の再投げ不可期間の長さ | §8.0, §8.1 | Mario 側に条件は無く、Cappy 側 `HackCap::isEnableSpinAttack`（`0x3fd210`）が無い |
| Spin後投げ・GP cancel投げを立てる側 | §8.0 | `PlayerTrigger` の bit を set する呼び出し側は今回の範囲外 |
| 空中CT中の旋回の角速度上限 | §6.5, §23.6, §23.8 | `setupTurn` の値は SpinCap の constructor（`0x481704`、596 B）にある |
| `EActionTrigger` 0 の意味（投げ方向計算に渡る） | §8.12 | 読む側 `0x4831b8` が無い |
| 2P の ThrowStay `SeparateMove` で比べる長さ2000の意味 | §8.7 | 2P 専用、対象ベクトルを書く側が範囲外 |
| `calcMovePowerGround` の中身と PlayerExternalVelocity との二重適用 | §5.5.2 | `rs::calcMovePowerGround`（`0x568644`）と呼び出し側の順序が無い |

---

## 一覧

| 案 | § | 疑問 | 結果 | ラベル |
|---|---|---|---|---|
| 1 | §3.8 | cap の式と引数の対応 | 解決（式どおり、一致） | `[要再検証]` 解除 → `[Game code 1.0.0]` |
| 2 | §5.5.2, §3.8 | `calcJumpInertia` の中身・0.7×の成分 | 解決（同方向 cos 倍、逆・直交0、静止なら全方向0.7） | `[Game code 1.0.0]`、`calcMovePowerGround` は `[未RE]` |
| 3 | §4.1 | hold延長 n か n+1 か、延長0の初frame重力 | 解決（hold k frame = 重力なし k frame、上限10） | `[Game code推定]` → `[Game code 1.0.0]` |
| 4 | §5.1 | Front/Back の切り替え条件、軸が回るか | 解決（速度の向き基準。軸は回らず符号だけ反転） | `[未RE]` 解除 |
| 5 | §4.9, §5.5.4, §33 | Dive の cap と横加速の順序 | 部分解決（水平と縦の分離のみ。順序は1段深い関数） | `[未RE]` を `controlDirectionalVelocity` に絞る |
| 6 | §5.4, §23.8, App.B | 空中CTと CT後の落下の軸・cap・重力 | 解決（旋回の角速度上限だけ未） | `[Game code 1.0.0]` |
| 7 | §8.5 | CT中のGP受付区間 | 解決（発射stepから。他の空中遷移と着地は step 23 から） | `[未RE]` 解除、着地の実挙動 `[要再検証]` |
| 8 | §8.7, §8.1 | HCT可能期間 `isEnableAppendAttack` | 解決（1Pは追加条件なし） | `[未RE]` 解除（2Pの2000のみ残す） |
| 9 | §8.2.1 | 先行入力の確認 | 解決（一致＋ボタンは保護中も上書き） | `RE裏付け: 一致` |
| 10 | §8.12 | FTの地上/空中の選び方・斜面 cos θ・上限 | 解決（急斜面は空中CTになる） | `[未RE]` 解除、急斜面の速度は `[要再検証]` |
| 11 | §8.12, §12 | 空中CT後の落下 → 着地でFTになるか | 解決（訂正: ならない） | 既存文に `[要再検証]` |
| 12 | §9 | 15f 5% decay と以後 −0.1167 | 部分解決（15f・0.95・14/120 は一致。Facing成分だけかは未） | `[未RE]` を `moveInertiaTurn` に絞る |
| 13 | §8.12, §8.0 | Double FT の最短、Down throw 後の再投げ | 部分解決（Mario側は step 20 / アニメ終了。Down throw 固有の期間は Cappy 側） | 対象を `HackCap::isEnableSpinAttack` へ |
| 14 | §9.4 | 氷の redirect | 解決（≤90° 全量、≤120° s(1+cosα)、それ以上は後ろ向き） | `[Game code 1.0.0]` 追加 |
| 15 | §23.8 | RCV の15f、空中CT中の旋回 | 部分解決 | 行の `[未RE]` を縮める |
| — | §8.0 | Spin後投げ・GP cancel投げを立てる側 | 未解決 | `[未RE]` のまま |

集計: **解決 11**（案1, 2, 3, 4, 6, 7, 8, 9, 10, 11, 14。案11は既存記述の訂正）／**部分解決 4**（案5, 12, 13, 15）／**未解決 1**（§8.0 Spin後投げ・GP cancel投げを立てる側）。上の「未解決のまま残すもの」表の9項目は、部分解決の残りを含む細目。

---

## `research/re-todo.md` の更新案

### 「Ghidraでまとめて解析する関数」の `air` / `spincap` 節

各節の見出しの直後に1行追加:

> **2026-12-07 解析済み**（`re100_all.c`）。反映案は [`research/pending/proposal-ghidra-air-spincap.md`](pending/proposal-ghidra-air-spincap.md)。残りは下の「次のGhidra対象（air / spincap の続き）」。

### 優先度A の表

- 「HCTの可能期間・距離・斜めhoming…」行の現状: 「`isEnableAppendAttack` の中身は未」→「`isEnableAppendAttack` は1Pで追加条件なし（ThrowBrake 開始〜ThrowStay 終了、2026-12-07 Ghidra）。斜めhomingは未」。
- 「Grounded CTのredirectと最初15fの5% decay」行の現状: 「未解析」→「15f = `SpinBrakeFrame`、0.95 = `SpinBrakeRate`、step 15 から GroundMoveControl（14/120）を確認。0.95 が掛かる成分と redirect は `rs::moveInertiaTurn`（`0x564da8`）、投げ方向は `0x4831b8`。氷は解決（§9.4）」。
- 「Cappyの軌道…」行の「Down throw後の再投げ不可期間（`PlayerStateSpinCap::isEnableReThrowCap`）も未」→「Down throw後の再投げ不可期間は Mario 側に条件なし（`isEnableReThrowCap` は step ≥ 20 のみ）。Cappy 側 `HackCap::isEnableSpinAttack`（`0x3fd210`）が未」。

### 優先度B の表

- 「GPの残り」行: 「CT中のGP受付区間 `isEnableCancelHipDrop`」を削除（解決: 発射stepから）。
- 「Dive cap計算順（約20.0004）」行: 関数を `rs::controlDirectionalVelocity`（`0x55cbc0`, 488 B）に変更、現状「`moveDivingJump` は水平と縦を分けるだけ（2026-12-07）」。
- 「空中の水平vectoring」行と「空中の水平移動（AirMoveControl）の残り」行: 削除（解決。§3.8・§5.1）。
- 「足場慣性の呼び出し元」行: 現状に「Jump系は `calcJumpInertia`（同方向 cos 倍、静止は全方向、`JumpInertiaRate`）で解決。`PlayerExternalVelocity` の1 frame外力と重なるかと `rs::calcMovePowerGround`（`0x568644`）は未」を追記。

### Framethrow（§8.12）関連の表

- 「FTの速度処理」行: 解決（`appear` の `alongVectorNormalH`、上限なし、急斜面は空中CT）。15f decay は優先度A の Grounded CT 行へ統合。
- 「`exeFall` がPlayerTriggerに入れる `EActionTrigger` 1 / 2 の意味」行: 解決（1 = 走れる床への着地でFT、2 = それ以外 → 空中CT）。
- 「Double FTの最短間隔」行: Mario 側は解決（step 20 / アニメ終了）。残りは Cappy が戻る時刻（§8.2 の値）だけ。
- 追加: 「空中CT後の落下中・着地frameのCT（SpinCap 内の Fall nerve、`tryStartCapSpinAirMiss`）がゲーム内でもFTにならないことの実機確認」— 優先度B、`[要再検証]`、Discord の「RC → 空中CT → FT」の再確認。

### Vector Calculator検証で出た残り の表

- 「Fall stateの重力キー … Air CT → Falling で vectorの軸が作り直されるか」行: 空中CT後は解決（SpinCap の Fall nerve: `JumpGravity`、軸を作り直す、cap `max(11, h)`）。通常の `PlayerStateFallHakoniwa` は wall グループの結果待ち。
- 「空中Cap Throw中の旋回の設定値」行: 関数を「`PlayerStateSpinCap` の constructor（`0x481704`, 596 B）の `setupTurn`」に変更。
- 「Grounded CTの最初15fの減衰が Facing成分だけに掛かるか」行: 関数を `rs::moveInertiaTurn`（`0x564da8`, 832 B）に変更。
- 「hold延長 … n か n+1 か」行: 削除（解決: hold k frame = 重力なし k frame、上限10）。
- 「`limitVelocityDir` を空中でどちらの軸に何回呼ぶか」行: 削除（解決: 前後軸・横軸の2回、正負とも、下降中だけ重力方向を35）。

### 新しい節「次のGhidra対象（air / spincap の続き）」

| 関数 | アドレス | サイズ | 解く疑問 |
|---|---|---:|---|
| `rs::moveInertiaTurn` | `0x564da8` | 832 | Grounded CT 15f の 0.95 が掛かる成分、redirect、`SpinRoundLimitDegree` 5 の効き方（§9.1, §9.2, §23.8） |
| `rs::controlDirectionalVelocity` | `0x55cbc0` | 488 | Dive の20 cap と横加速0.125の順序（約20.0004）（§4.9, §5.5.4, §33）。LJ も同じ関数 |
| （未命名）SpinCap の投げ方向 | `0x4831b8` | 352 | Grounded CT / 空中CT の投げ方向・Facing の決め方、`EActionTrigger` 0 の意味（§9, §12） |
| `PlayerStateSpinCap::PlayerStateSpinCap` | `0x481704` | 596 | 空中CTの `setupTurn`（旋回の角速度上限）と AirMoveControl のフラグ（§6.5, §23.6） |
| `HackCap::isEnableSpinAttack` | `0x3fd210` | 184 | Down throw 後などに再投げできない期間（§8.0, §8.12 Double FT） |
| `rs::calcMovePowerGround` | `0x568644` | 108 | 足場の移動量の定義（§5.5.2） |


