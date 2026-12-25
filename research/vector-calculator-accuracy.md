# Vector Calculator（VC）の物理計算の正確性検証

対象: [xiivler/vector-calculator](https://github.com/xiivler/vector-calculator) commit `0fa6d00`（2026-10-14 23:35 −0400）。読んだのは物理部分（`Movement` / `SimpleMotion` / `SimpleVector` / `ComplexVector` / `ComplexNonvector` / `CoyoteTime` / `GroundedCapThrow` / `DiveTurn` / `VectorMaximizer` の速度受け渡し部分 / `MovementNameListPreparer`）と `readme.md` / `explanation.md`。VCのビルド・実行はしていない（値と式はソースを読んで確認し、影響量は同じ式をPythonで再計算した）。

照合先: [MASTER](../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md)（§番号で参照）、PlayerConst既定値（[LunaKit RE `PlayerConst_table.tsv`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst_table.tsv)）、PlayerConstMoon・ActorParam の romfs 実値（MASTER Appendix B-2・§8.1、[romfs 1.3.0]）、OdysseyDecomp（master と未マージPR、LunaKit commit `3e71f89` に保存）。対象versionはSMO 1.0.0（romfs値は1.3.0）。

VC側のリンクは `https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/<ファイル>#L<a>-L<b>`。以下では `VC:Movement.java L226–256` のように書き、表では主要なものだけリンクにする。

---

> **この文書は2026-12-07時点の照合記録。** その後、下の項目はMASTERで解決した。`[未RE]`・`[要再検証]` と書いてあっても、次の節を優先する: #5 hold延長（§4.1）、#23 月のFall重力（Appendix B-2）、#34 前後加速の切り替え（§5.1）、#38 CT→Fallingの軸（§5.4）、#40・#41 Dive等の合計cap（§4.9）、#44 旋回上限は `≥`（§6.5）、#51 Running Coyote（§3.4・§23.5）、#54 地上CTの最初の15f（§9.0.1）、#55 地上CTの旋回（§23.6）、#57 Cappyの到達位置（§23）。Dive CBの定数の対応も確定した（Appendix B-2）。

## 1. 要約

**結論:** VCの空中物理の中心部分（Jump系の初速・hold延長・重力、水平初速 `min(h,24)`・cap `max(v0,14)`・軸ごとの制限、加速度 0.5 / 1.0 / 0.3、各actionの定数、月面重力）は、ゲームコード（1.0.0 decomp・RE）・PlayerConst既定値・PlayerConstMoon実値・Movement Data と**ほぼ全面的に一致**する。空中旋回の式（0.3°/fr²・上限6°/fr・θ≥135°で25°/fr・2.5°/fr²の減衰・θ<1°と入力なしで0.6°/fr²・逆回しで `δ` だけ減速）も、作業ブランチ `PlayerActionTurnControl` の読みと一致した。VCはMovement Dataと実測から作られたモデルで、コードと独立に一致しているので、双方の裏付けになる。

照合した項目は **60**。内訳は 一致 **41** / 差異 **8**（うち計算結果に効くもの4）/ VC側にしか無い・コード未RE **7** / VCの対象外 **4**（詳細は §2 末尾の集計）。

**TASで影響が大きい差異（上位）:**

1. **Facingが速度と逆向き（|rotation| > 90°）のjump初速**（D1）。VCは `v = h·cos(rotation)` を符号付きで使うので、Backwards TJ等では `v ≤ 3` 扱いになり最小初速になる。ゲームは `|mVelocityFront|`（射影の長さ）。速さ14の後ろ向きTJ（hold 10f）で **高さ 550 → VC 375.5（−174.5u）、元の高さへ戻るまで 68f → VC 57f（−11f）**。
2. **月面の GP Object/Enemy Bounce の初速**（D2）。VCは月面でも35だが、PlayerConstMoon の `TrampleHipDropJumpPower` は **30**。VCは頂点 **+404u**（1513.8 vs 1110）、滞空 **+25f**（175f vs 150f）を過大に見積もる。
3. **月面の Flip Forward（WJ/Pole系）の入力解禁後の縦速度**（D3、VC内部の不整合）。30f目で本来 vY = 23 − 0.3×30 = **+14** なのに、後半の `Flip Forward Vector` は地上用の **−0.75** から始まる。解禁後20fで高さが **295u** 低く、元の高さへ戻るまでの約 **93f** の滞空が消える。

ほかに、着地frameの水平速度の切り詰め（VCは着地を扱わず、最終速度は最大 `cap·√2` のまま表示される）、Grounded CT（RCV）で最初15fの5% decayを入れていない点、軸ごとの制限が正方向だけである点がある。月面のTriple Jump成立条件（6.93 / 90°）とTJ chainの成否はVCでは判定しない（ユーザーが選んだjump種別をそのまま使う）。

VC README の「Current Limitations」は Skew を扱わないこと、地面・液体上のjump（月面・水上など）の計算が常に最適・確実ではないことを挙げている（[readme.md L191–197](https://github.com/xiivler/vector-calculator/blob/0fa6d00/readme.md#L191-L197)）。2D area・動く足場の慣性は扱わない。

---

## 2. 照合表

判定: **一致** / **差異** / **VCのみ**（VC側にしか無い、またはゲーム側が [未RE]）/ **対象外**（VCが扱わない）。

### 2.1 縦方向（jump力・重力・hold延長）

| # | 項目 | VC（値・式 / 場所） | ゲーム側（値・式 / 根拠） | 判定 | 影響 |
|---|---|---|---|---|---|
| 1 | Single Jump | `calcVerticalVelocity(h, 17, 19.5, 3, 14)`、重力1.5、月0.4（[Movement.java L226–234](https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/Movement.java#L226-L234)、補間式 [L135–146](https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/Movement.java#L135-L146)） | `calcJumpSpeed(v, 3, 14, JumpPowerMin 17, JumpPowerMax 19.5)`、`JumpGravity` 1.5 / 月0.4（§4.2–4.3、B-2） | 一致 | — |
| 2 | Double Jump | 19.5〜21、重力1.5、月0.4（L236–244） | `ContinuousJumpPowerMin` 19.5 / `JumpPowerMax2nd` 21、`JumpGravity2nd` 1.5 / 月0.4 | 一致 | — |
| 3 | Triple Jump | 19.5〜25、重力1、月0.3（L246–256） | `JumpPowerMax3rd` 25、`JumpGravity3rd` 1 / 月0.3 | 一致 | — |
| 4 | jump初速の `v` | `v = min(h,24)·cos(initialRotation)`（符号付き）。`initialRotation` は初期速度方向から見たFacing（既定0、custom時 −180〜180） | `v = |mVelocityFront|`（Facing軸への射影の**長さ**、§4.3 [Decomp PR #1327 / Matching]） | \|rot\| ≤ 90°で一致、**\|rot\| > 90°で差異（D1）** | 後ろ向きTJで −174.5u・−11f |
| 5 | hold延長 | `framesJump = min(n,10)` frameの間 vY一定、その後重力（`framesAtMaxVerticalSpeed`、[SimpleMotion.java L156–178](https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/SimpleMotion.java#L156-L178)） | `counter ≤ ExtendFrame(10)` かつ hold中は重力なし（§4.1）。TJ: hold x で peak 24+x、max 550 / min 325（Movement Data） | 一致（VCの式で 550 / 325 / peak 34 を再現）。A/Bを押したframe数と「重力なしframe数」の対応（n か n+1 か）は [要再検証] | — |
| 6 | Rocket Flower jump | vY 18、重力1、月0.35、水平38固定・cap 38（L208–218、L966–973） | `JumpPowerForceRun` 18 / `JumpGravityForceRun` 1 / 月0.35、RF 38（§3.8、§4.3） | 一致 | — |
| 7 | CRJ | 22、重力1.3、月0.6、hold延長あり（L281–291） | `JumpPowerCapCatch` 22 / `JumpGravityCapCatch` 1.3 / 月0.6、延長10 | 一致 | — |
| 8 | GPJ | 40（月32）、重力1.5、水平0（L293–303） | `JumpHipDropPower` 40 / 月32、観測38.5 | 一致 | — |
| 9 | Backflip | 32 / 重力1 / 月0.45、後方5、cap 9、accel 0.2 / 0.2 / 0.2、直前にCrouch 1f（L324–339） | `SquatJumpPower` 32、`SquatJumpGravity` 1 / 月0.45、`SquatJumpBackPower` 5、`MoveSpeedMax` 9、`MovePowerFront/Side` 0.2（§3.11） | 一致 | — |
| 10 | Sideflip | 32 / 1 / 月0.45、初速9、accel 0.25 / 0.5 / 0.075、sideways上限なし（L357–370、[SimpleVector.java L44–48](https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/SimpleVector.java#L44-L48)） | `TurnJump*` 32 / 1 / 0.45、9、0.25 / 0.5 / 0.075（§3.11、§5.6） | 一致 | — |
| 11 | Vault | 32（月30）、重力1、月0.4、延長なし（L341–355） | `CapLeapFrogJumpPower` 32 / 月30、`CapLeapFrogJumpGravity` 1 / 月0.4 | 一致 | — |
| 12 | 2P Midair Vault | 26（月25）、重力1（L643–651） | `CapLeapFrogJumpPowerAir` 26 / 月25 | 一致 | — |
| 13 | Long Jump | 水平 `min(v+4, 14)`（下限7.5）、vY 12、重力0.48 / 月0.2、accel 0.25 / 0.5 / 0.25、cap 23（L372–391） | `LongJumpMovePow` 4 / `InitSpeed` 14、`JumpPow` 12、`Gravity` 0.48 / 月0.2、`Speed` 23（§3.10） | 一致（下限7.5は「LJには≥3.5必要」のVC側の前提） | — |
| 14 | Spin Jump | 20 / 0.4 / 月0.18、cap 8（L488–495） | `SpinJump*` 20 / 0.4 / 0.18、`SpinJumpMoveSpeedMax` 8（§7.2） | 一致 | — |
| 15 | Dive | vY 28 / 重力2、水平20固定、brake 0.5、side 0.125、月 17 / 18 / 0.8（L466–486） | `HeadSlidingJump` 28 / 月17、`HeadSlidingSpeed` 20 / 月18、`GravityAir`ではなく `HeadSlidingGravityAir` 2 / 月0.8、`Brake` 0.5、`SideAccel` 0.125（§4.9） | 一致 | — |
| 16 | Dive Cap Bounce / Dive NPC Bounce | 22 / 重力1 / 月0.6、水平 `min(v,16)`（L585–598、L628–633） | 候補 `CapHeadSpringJumpPowerHigh` 22 / `GravityHigh` 1 / 月0.6、`CapHeadSpringSpeedMax` **16**（B-2では「値一致・対応未確認」） | 一致（**月0.6と水平16もこの候補と一致**し、対応づけの傍証が増える。対応自体は [Game code推定]） | — |
| 17 | Cap Bounce | 25 / 1 / 月0.4（L577–583） | `TrampleHighJumpPower` 25 / `TrampleHighGravity` 1 / 月0.4（B-2 [Game code推定]） | 一致 | — |
| 18 | Large / Small NPC Bounce | 25 / 1、20 / 1.75 / 月0.5（L613–626） | `TrampleHigh*` 25 / 1、`TrampleJumpPower` 20 / `TrampleGravity` 1.75 / 月0.5 | 一致 | — |
| 19 | GP Object/Enemy Bounce | 35、重力1.5 / 月0.4、**月でも35**（L635–641） | `TrampleHipDropJumpPower` 35 / **月30**、`TrampleHipDropGravity` 1.5 / 月0.4（B-2） | 地上一致、**月で差異（D2）** | 月: +404u・+25f |
| 20 | Bouncy Object Bounce | 57、重力1.5、水平0（L832–836） | `TrampleJumpCodePower` 57、観測55.5 | 一致 | — |
| 21 | 空中Cap Throw | vY 6 / 重力0.3（月も0.3）、cap 7、24fで Falling へ分割（L727–775、[MovementNameListPreparer.java L240–248](https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/MovementNameListPreparer.java#L240-L248)） | `SpinAirJumpPower` 6 / `GravitySpinAir` 0.3（月の上書きなし）/ `SpinAirSpeedMax` 7、Movement Data「24f後Falling」 | 一致 | — |
| 22 | Rainbow Spin | vY 10 / 重力0.8 / 月0.6、cap 7、31fでFalling（L778–786） | Movement Data 9.2 / 0.8、31f後Falling。定数は [未RE] → [Game code 1.0.0] + [romfs 1.3.0]（2026-12-08）: Rainbow Spin は `PlayerStateCapCatchPop`（跳躍力10・重力0.8・水平上限7、MASTER §8.8・Appendix B）。月面は `PlayerConstMoon` の `CapCatchPopGravity` 0.6（`CapCatchPopPower` は上書きされず10） | 一致（Movement Data）/ 月0.6とコード定数はVCのみ → 一致（10・0.8・7・月0.6） | — |
| 23 | Falling | cap `max(v0,11)`・上限30、落下上限 −35、直前movementの最終vYを継承（L788–795、[VectorMaximizer.java L1674–1677](https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/VectorMaximizer.java#L1674-L1677)） | `JumpMoveSpeedMin` 11 / `JumpMoveSpeedMax` 30、`FallSpeedMax` 35。月のFall重力がどのキー（`GravityAir` 月1 か `JumpGravity` 月0.4 か）かは [未RE] | 一致（値）。月の重力0.4はVCのみ | — |
| 24 | GP（Dive前） | 25f vY 0（`frameOffset 25`）の後 −45、水平0、月は 0 から重力1.5（L512–528） | Movement Data 25f停止、`HipDropSpeed` 45 / 月0、`HipDropGravity` 月1.5、`HipDropSpeedMax` 45 | 一致（25fの定数自体は [未RE]） | — |
| 25 | Reverse Bonk | vY 12 / 0.95 / 月0.7、cap 2（L797–808） | `HopPowerDamage` 12、`GravityDamage` 0.95 / 月0.7、Bonk cap 2 | 一致 | — |
| 26 | Flip Forward（WJ / Pole系） | 23 / 0.95 / 月0.3、水平8.6、最初25f（月30f）入力なし → 以後 `Flip Forward Vector`（vY **−0.75** 固定から）（L547–575、[MovementNameListPreparer.java L171–176](https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/MovementNameListPreparer.java#L171-L176)） | `WallJumpPower` 23、`WallJumpGravity` 0.95 / 月0.3、`WallJumpHSpeed` 8.6、`WallJumpInvalidateInputFrame` 25 / 月30 | 地上一致、**月で差異（D3、VC内部の不整合）** | 月: 解禁後20fで −295u |
| 27 | Uncapture | vY 20 / 1.5、既定水平5（L823–830） | Movement Data 18.5 / 1.5、default 5。定数は [未RE] | 一致（Movement Data）/ コード未RE | — |
| 28 | Flower Bounce（Spin Flower） | 移動加速1、cap 9、Part 2 は80f・重力0.1・落下上限1、Part 3 は落下上限8（L839–877） | `SpinFlowerJumpMovePower` 1、`VelMax` 9、`StayFrame` 80、`StaySpeedMax` 1、`Gravity` 0.1、`FallSpeedMax` 8 | 一致（値。名前からの対応 [Game code推定]）。初速60 / 月50と最初の40f（月125f）はVCのみ | — |
| 29 | Roll系の空中 | Crouch Roll 20・GP Roll 30・Roll Boost上限35、vY 12 → 重力1.5（L394–464） | `SlopeRollingSpeedStart` 20 / `SpeedBoost` 30 / `MaxSpeed` 35、`StartJumpPower` 12（§11、B-2） | 一致（値）。空中で 0.2%/fr の減衰が掛かるかは [未RE]（VCは掛けない） | — |
| 30 | Pole/Fork Flick、Swinging Jump | 39.385849 / 43.324432 / 61.27、15 u/fr 11f 等（L895–964） | コード未RE → [Game code 1.0.0]（2026-12-08、MASTER Appendix B）: Pole capture（`HackFork::shoot`）の発射の速さは定数で通常 55.7・Swinging Jump 61.27。39.385849 / 43.324432 は 55.7 / 61.27 × cos45°（45°に引いたときの成分、float32）と一致。「15 u/fr 11f」と capture でない Pole（`PoleClimb`）側は未RE | VCのみ → 一部一致（61.27・39.385849・43.324432） | — |

### 2.2 水平方向（初速・cap・軸・加速度）

| # | 項目 | VC | ゲーム側 | 判定 | 影響 |
|---|---|---|---|---|---|
| 31 | jump開始時の水平初速と cap | 初速 `min(h, trueSpeedCap 24)`、cap = `max(初速, defaultSpeedCap 14)`（[SimpleMotion.java L66–69](https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/SimpleMotion.java#L66-L69)、Movement.java L104–105、L976） | `v0 = min(clamp(h,0,24), 30)`、`cap = max(v0, min(|inertia|+14, 30))`（§3.8、[PR #1327 PlayerStateJump.cpp L614–618](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L614-L618)） | 一致（静止した足場） | — |
| 32 | 軸ごとの制限 | 開始時の速度方向の軸と横軸を別々に cap で制限（[ComplexVector.java L50–91](https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/ComplexVector.java#L50-L91)） | `al::limitVelocityDir` を2軸に（§3.8、§5.1） | 一致（合計 `cap·√2`） | — |
| 33 | 軸の制限の符号 | 各軸の速度を**上側だけ** `> cap` で切る（負側は切らない） | `limitVelocityDir` は軸方向成分の**長さ**を `limit` 以下にする（正負とも）（[master ActorMovementFunction.cpp L609–619](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/LiveActor/ActorMovementFunction.cpp#L609-L619)） | 差異（D4、軽微） | VCの最適化入力では到達しない |
| 34 | 加速度 F / B / S | 0.5 / 1.0 / 0.3。stickが90°超なら常に1.0×cosθ（[ComplexVector.java L74–91](https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/ComplexVector.java#L74-L91)） | `JumpAccelFront/Back/Turn` 0.5 / 1 / 0.3。Wikiは「forward速度が0を越えて逆向きに加速する段階は0.5」。切り替え条件は [未RE]（§5.1） | 値は一致。0越え後の0.5はVCに無い（D5、VC対Wiki） | 方向反転時のみ最大0.5 u/fr²/frame |
| 35 | stickの倒し具合 | 加速度は `m` 倍（最小半径 `MIN_RADIUS = 0.11`、ComplexVector.java L13） | Movement Data `a = m·a_max`、`m ≤ 0.1` は無効（§5.2） | 一致 | — |
| 36 | 着地frameの切り詰め | VCは着地を扱わず、最終速度は `√(F²+S²)`（最大 `cap·√2`）のまま | Jump stateの着地frameで水平速度の合計を `min(合計, cap)` に切る（§3.8、[PR #1327 L654–661](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L654-L661)） | 対象外（D6） | VCの最終速度を次のjumpに流用すると最大 −9.94 u/fr |
| 37 | 動く足場の慣性 | 無し | `JumpInertiaRate` 0.7、`cap` に `|inertia|` が入る（§5.5.2、§3.8） | 対象外 | 足場依存 |
| 38 | movement間の受け渡し | 次movementの初速 = 前movementの最終速さ `min(|v|, 次の trueSpeedCap)`、軸 = 前movementの最終速度方向（[VectorMaximizer.java L1217–1222, L1264](https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/VectorMaximizer.java#L1217-L1264)） | CT / CB / Cap Return Spin で軸がreset（§5.4 [Wiki]）。Air CT `min(v1,7)`・Dive CB `min(v1,16)`・Falling `min(v1,30)`（Movement Data）。Air CT → Falling の24f目にも軸が作り直されるか（Fall stateの `setup`）は [未RE] | 一致（CT・CB）/ CT→Fallingの軸resetはVCのみ | — |
| 39 | Dive（GP経由）の向きと速さ | GPで水平0 → Diveは20固定。向きは直前の速度方向、またはsolverが選ぶDive角（Marioのrotationを別に追跡し、Dive角へ回す入力を作る） | GPで速度0 → Diveの向き = Facing、水平は常に20に置き直す（§4.9 [Game code 1.0.0]） | 一致（向きはVCのrotation追跡が正しい限り） | — |
| 40 | Dive中の横加速と20 cap | 毎frame、20へ正規化した後に横0.125を加える（[DiveTurn.java L48–93](https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/DiveTurn.java#L48-L93)） | Discord観測「capが先、横加速が後」で約20.0004（§5.5.4）。`moveDivingJump` の中身は [未RE] | 一致（Discord観測）/ コード未RE | sub-mu単位 |
| 41 | Backflip / LJ / Dive の合計cap | `ComplexNonvector` で速度の大きさを cap（9 / 23 / 20）へ正規化（[ComplexNonvector.java L61–106](https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/ComplexNonvector.java#L61-L106)） | Movement Data の Total max = Forward max（9 / 23 / 20）。各stateの処理（`moveParallelJump` / `moveDivingJump`）は [未RE] | 一致（Movement Data）/ コード未RE | — |

### 2.3 旋回（空中 `PlayerActionTurnControl`）

VCの実装は [SimpleVector.java L149–240 `calcRotationStep`](https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/SimpleVector.java#L149-L240)。ゲーム側は §6.3–§6.5（定数は [Game code 1.0.0]、毎frameの式は [Decomp branch PlayerActionTurnControl / Wip] [要再検証]）。

| # | 項目 | VC | ゲーム側 | 判定 |
|---|---|---|---|---|
| 42 | 通常の加速と上限 | 0.3°/fr²、上限6°/fr（Movement.java L81–82） | `JumpTurnAngleLimit 6 / JumpTurnAccelFrame 20` = 0.3、上限6 | 一致 |
| 43 | Quickturn | 入力とrotationの差 ≥ 135°で角速度 = 25°/fr（SimpleVector.java L183–185。solverは安全側に137°、VectorMaximizer.java L13–15） | `JumpTurnAngleFast` 135、`FastLimit` 25、`AccelFrameFast` 1 | 一致 |
| 44 | 上限超過の減衰 | `ω ≥ 上限 − 0.001` なら −2.5°/fr²（L202–204）。**空中CT中だけ `ω > 上限` に限る**（「CTでは上限に届き切らない」とのコメント） | `FastLimit / BrakeFrame` = 2.5。ブランチの読みは `≥`（上限付近で鋸歯状に振れる）で、MASTERは「実際は `>` の可能性」と注記（§6.5） | 一致。**VCは実測合わせで `≥`（鋸歯状）を採用しており、ブランチの読みの傍証**になる。CT中の例外はVCのみ |
| 45 | 向きが合っている / 入力なし | 差 < 1°で −0.6°/fr²、入力なしも −0.6（回転は適用しない）（L197–201、L230–235） | `Start` 1°、`Limit / BrakeFrame` = 0.6、入力なしも同じでstick履歴を消す | 一致 |
| 46 | 逆回し（counter-rotate） | stickを回転と逆向きに `δ` 回すと `ω −= δ`（0未満は0）、加減速の前（L189–194） | `δ < max(Start, ω)` なら `ω −= δ`、そうでなければ `ω = 0`、加減速の前 | 一致（`ω < δ < 1°` の端だけ形が違う） |
| 47 | 回し続け（Revolving） | 前frameと同じ向きにstickを **≥ 3°** 回していれば前の回転方向を維持（L177–180） | `δ̄ > 10°` か `δ > 3°` で回している向きへ回り続ける | ほぼ一致（境界の等号と平均 `δ̄` の条件だけ違う） |
| 48 | stick長の係数 `k` | 通常範囲の旋回には掛けない（コメント「半径1未満は考慮しない」）。最小半径を使うのはQuickturnのframeだけ。非標準turnaroundで `rotation −= 0.075°` という値が現れる（VectorMaximizer.java L541） | `k = clamp(|入力|/0.8, 0.25, 1)` で通常の加速・上限を `k` 倍、Quickturnは `k` に依らない | 差異だがVCの出力には効かない（D7）。0.075 = 0.3 × 0.25 は `k` の下限0.25と同じ値 [推定] |
| 49 | Facingの大きな傾き（85°超で即一致） | 無し | ブランチの読み（§6.5） | 対象外（Skew非対応と同じ） |
| 50 | 逆回し量のsolver内の値 | `TURN_COUNTERROTATION = 0.35°`（「本当は0.3だがこの方が結果が合う」）、`TRUE_TURN_COUNTERROTATION = 0.3°`（VectorMaximizer.java L17–18） | 加速0.3（上記） | VCのみ（solverの調整値。物理の式ではない） |

### 2.4 Coyote・地上・Grounded CT

| # | 項目 | VC | ゲーム側 | 判定 | 影響 |
|---|---|---|---|---|---|
| 51 | Running Coyote | vY −7 定速、速さ > 14 なら毎frame −14/120（= 7/60）、下限14、`n` frameで減速 `n−1` 回、最大6f（[CoyoteTime.java L20–49](https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/CoyoteTime.java#L20-L49)） | Wiki running decel 7/60。−7 は `GravityMove` 7 と値一致 [Game code推定]。Run stateの中身は [未RE]（§3.4、§3.7） | VCのみ（**MASTER §3.4 自体がVC由来**なので循環。コード裏付けなし） | — |
| 52 | Moonwalk Coyote | 水平加速なし・速さ保持、重力3（月も3）、最大5f（L258–266） | Waiting-state coyote: 減速なし・重力 −3 u/fr²（§3.7 [Discord観測]）、`Gravity` 3（月の上書きなし）と値一致 [Game code推定] | 一致（観測）。VC README は Moonwalk を「Marioのcoyote timeがidle animation中」と説明しており（[readme.md L63](https://github.com/xiivler/vector-calculator/blob/0fa6d00/readme.md#L63)）、**§3.7のWaiting-state coyoteと同じものと読める** | — |
| 53 | Crouch（LJ・Backflip前） | Running coyote後は −7 → 重力1.5（−8.5…）、Moonwalk後は −3n、水平は速さ保持（+20%・5% decayなし）（L305–322） | −7 → −8.5 の例（§3.3）。開始時 +20%（≤14）、coyote中はforward decayなし | 縦は一致。+20%が無いのは差異だが、LJ初速は `min(v+4,14)`、Backflipは5固定なので**結果に影響しない** | — |
| 54 | Grounded CT（RCV）の最初15f | 速さ一定（**5% decayなし**）、1f目に速度方向を最大5°だけ投げ方向へ回し、以後0°へ戻す。vY −1.5（月−1）（[GroundedCapThrow.java L27–34, L87–165](https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/GroundedCapThrow.java#L87-L165)） | Movement Data「最初15f、Facing方向成分に5%/fr decay」（§9.2）。`PlayerStateSpinCap` の地上処理は [未RE] | 差異の可能性（D8）。15fは一致 | Facingが直交から10°ずれると 15fで −25u、速さ −0.36 |
| 55 | Grounded CT の hook後 | −14/120 u/fr²（下限14）、旋回 加速1.3°（小さい角度では0.325°）・上限6.5°/fr、摩擦 `0.01°·n²`、vY −7（GroundedCapThrow.java L167–283） | Movement Data −0.1167 u/fr²。Wiki Running rotation: 上限 6.5（16 u/fr以上）、差45〜95°で上限/5 = 1.3、0.5〜45°で上限/20 = 0.325（§3.1） | 減速・加速度はWiki / Movement Dataと一致。摩擦項はVCのみ。コードは [未RE] | — |

### 2.5 Cappy・月面・2D

| # | 項目 | VC | ゲーム側 | 判定 |
|---|---|---|---|---|
| 56 | 投げフレーム・Fully Thrown | 発射 9（Single空中）/ 8（MCCT・DT）/ 3（TT）、Fully Thrown 30 / 29 / 16（Movement.java L37–38、Throwの `minFrames` L727–769） | 投げフレーム+1 = 9 / 8 / 3（§8.2.1）、Fully Thrown 30 / 29 / 16（§8.1の検算表: `ブレーキ時間` 10、速度32 / 64、距離500） | 一致 |
| 57 | Cappyの到達位置 | 発射frameのMario位置から前方 678（TT 694）、上 70、横は MCCT ±6.988、上下MCCT 横 −10.332・縦 ∓2.181、TT系 ±10.641 / −6.447・∓8.78（Movement.java L15–36、[ComplexVector.java L264–368](https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/ComplexVector.java#L264-L368)） | 直線部分の到達距離 480（TT 448）、`投げる高さ` 70（§8.1 [Decomp PR #1415 / Wip] + [romfs 1.3.0]）。発射位置のMarioからのoffset、横ずれ（`addCurveOffset`）の実際の量は [未RE] | 高さ70は一致。前方・横はVCのみ（下の詳細） |
| 58 | 2P Cappy | 2P移動速度35、速い方64、Cappy jumpの縦18、GP 28f（Movement.java L54–57） | `連続投げ速度` 64（§8.1）。他は [未RE] | 64は一致（値）、他はVCのみ |
| 59 | 月面の重力・跳躍力 | Movement の `moonGravity` と月用の初速 | PlayerConstMoon の44項目（B-2） | GP Object/Enemy Bounce（D2）と Flip Forward Vector（D3）以外は一致（表 2.1 の各行） |
| 60 | TJ成立条件・月面TJ（6.93 / 90°）・2D area | 判定しない / 2Dなし | §4.5.1、§4.7、§16A | 対象外 |

**集計:** 60項目。各行を主な判定1つに数えた。

- 一致 41: #1–3, #5–18, #20, #21, #23–25, #27–29, #31, #32, #35, #38–47, #52, #56, #59
  - 2026-12-08 追記: #22 はコード・romfs で一致に変わった（一致 42）。#30 は一部一致（61.27・39.385849・43.324432）
- 差異 8: #4, #19, #26, #33, #34, #48, #53, #54（計算結果に効くのは #4, #19, #26, #54。#33・#34・#48・#53 はVCの出力には効かない）
- VCのみ・コード未RE 7: #22, #30, #50, #51, #55, #57, #58
  - 2026-12-08 追記: #22 は一致へ、#30 は一部一致へ移った。残りは #50, #51, #55, #57, #58 の5件と #30 の「15 u/fr 11f」
- 対象外 4: #36, #37, #49, #60

一致の中にも、コード側が [未RE] で Movement Data・Wiki・Discord との一致にとどまるもの（#24の25f停止、#27, #40, #41）と、行の一部がVCのみのもの（#23の月重力、#28の初速、#38のCT→Falling軸reset）がある。

**VC内の未使用定義**（UIから選べず、Templates・Sample Jumpsからも参照されない）: `Ground Pound Cap Bounce`（地上30 / 月35。コード既定 `TrampleHipDropJumpPower` 35 / 月30 と逆、Movement Data 33.5 とも合わない）、`Wall Jump`（入力無効25fが無く1f目からvector可能。40fで横に225u動ける計算だが、本来は36u）、`Flower Spinpound`（初速 **+15**。`SpinFlowerJumpDownFallInitSpeed` 15 が下向きなら −15 のはずで、10fで約291uの差）、`Spinpound`。いずれも現状の計算結果には効かないが、将来UIに出す場合は直す必要がある。

---

## 3. 差異の詳細と計算例

### D1. 後ろ向きFacingのjump初速（#4）

VCは `initialForwardSpeed = min(h,24) * cos(initialRotation)` を `calcJumpSpeed` と同じ補間に入れる（[Movement.java L135–146](https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/Movement.java#L135-L146)）。`initialRotation` は初期速度方向から見たFacing（−180〜180°、`VectorCalculator.java` L812）。ゲームは `v = |mVelocityFront|`（Facing軸への射影の長さ）なので、`|rotation| ≤ 90°` では `h·|cos|` で一致し、`|rotation| > 90°` ではVCだけが負になって `v ≤ 3` 扱いになる。

```text
VC:   v = h·cos(rot)          // rot = 180° → v = −h → 下限
game: v = |h·cos(rot)|        // rot = 180° → v = h
```

計算例（速さ14、Facingが真後ろ、hold 10f、静止地面）:

| jump | ゲーム（v=14） | VC（v≤3扱い） | 差 |
|---|---|---|---|
| Triple（重力1） | 初速25、頂点550u（34f目）、元の高さまで68f | 初速19.5、頂点375.5u（29f目）、57f | −174.5u、−11f |
| Double（1.5） | 21、346.5u | 19.5、312u | −34.5u |
| Single（1.5） | 19.5、312u | 17、258u | −54u |

滞空が11f短いと、水平24〜33.9 u/frで約260〜370u分の距離をVCが過小に見積もる。Backwards TJ（§4.8）やWaiting coyoteからの後ろ向きTJ（§3.7）をVCで計算するときに当たる。直し方は `Math.abs(Math.cos(...))`。

### D2. 月面の GP Object/Enemy Bounce（#19）

VCは `initialVerticalSpeed = 35`（月も同じ）、重力は地上1.5・月0.4（[Movement.java L635–641](https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/Movement.java#L635-L641)）。PlayerConstMoonは `TrampleHipDropJumpPower` を **30** に、`TrampleHipDropGravity` を0.4に上書きする（Appendix B-2 [romfs 1.3.0]）。重力はVCと一致し、初速だけが違う。

| | 初速 | 頂点 | 開始高さへ戻るまで |
|---|---|---|---|
| ゲーム（月） | 30 | 1110u（74f目） | 150f |
| VC（月） | 35 | 1513.8u（87f目） | 175f |

VCは頂点を約404u、滞空を25f多く見積もる。水平は初速0・cap 14（合計19.8まで）なので、25f分で最大約500uの距離を過大に見積もり得る。地上（35 / 1.5、観測33.5）は一致。GP Bounceに `TrampleHipDropJumpPower` が使われるという対応はB-2の照合（値一致）に基づく。

### D3. 月面の Flip Forward → Flip Forward Vector（#26）

VCは Flip Forward を「最初の `framesAtInitialHorizontalSpeed` frame（地上25f・月30f）は入力なし」と「以後vector可能な `Flip Forward Vector`」に分ける（[MovementNameListPreparer.java L171–176](https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/MovementNameListPreparer.java#L171-L176)）。後半の初速は `initialVerticalSpeed = -.75` に固定されていて（[Movement.java L566–575](https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/Movement.java#L566-L575)）、前半の最終vYを継承する処理は `Falling` にしか無い（VectorMaximizer.java L1674–1677）。

- 地上: 23 − 0.95×25 = −0.75 で連続（一致）。
- 月: 23 − 0.3×30 = **+14** のはずが −0.75 から始まる。解禁後1f目の vY は本来 13.7、VC −1.05（差14.75 u/fr）。20f後の高さの差は **295u**。本来は元の高さへ戻るまで約93f上下するが、VCではすぐ落ち始める。

これはゲームコードとの差ではなくVC内部の不整合（25f/30fの分割は月を考慮しているが、後半の初速は地上の値）。同じ形の `Swinging Jump Vector`（初速9）も前半の最終vY（地上で10）と1 u/fr不連続だが、Swinging Jump自体のゲーム側の挙動は [未RE] なので判定しない。

### D4. 軸の制限の符号（#33）

VCは `if (forwardVelocity > forwardVelocityCap)` / `if (sidewaysVelocity > forwardVelocityCap)` と上側だけを切る（[ComplexVector.java L59–60, L88–89](https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/ComplexVector.java#L50-L91)）。ゲームの `al::limitVelocityDir` は軸方向成分の長さ（`parallel.squaredLength() > limit²`）で切るので、逆向きにcapを超える成分も切られる。VCの最適化は前・横を正方向に貯める入力しか作らないので、通常の出力には効かない。手動でComplexVectorに逆向きの長い入力を与えたときだけずれる。

### D5. 後ろ入力の加速度（#34）

VCは stickが速度軸から90°を超えると常に `JumpAccelBack` 1.0 を使う。Wiki（§5.1）は「forward速度が0になるまでは1.0、0を越えて逆向きに加速する段階は0.5」。VCが後ろ入力を使うのは最終frameの「yank」（最大1.0）と、Quickturn用の最小半径frameなので、forwardが0を下回る場面は通常無い。コード上の切り替え条件は [未RE]。

### D6. 着地frameの切り詰め（#36）

VCの最終速度は `√(F²+S²)` で、Jump系なら最大33.94（= 24√2）になる。ゲームは着地frameに合計を `min(合計, cap)` へ切るので、着地直後は24（踏み切り14未満なら14）。VCの計算は着地で終わるので位置には効かないが、VCの最終速度をそのまま次の地上・jumpの初速に使うと、最大9.94 u/fr過大になる。

### D7. stick長の係数 `k`（#48）

ゲームの空中旋回は、通常範囲（θ < 135°）の加速と上限が `k = clamp(|入力|/0.8, 0.25, 1)` 倍になる（§6.5、[要再検証]）。VCは半径1未満を旋回に反映しないが、VCが最小半径（0.11）を使うのはQuickturnのframe（θ ≥ 135°、`k` に依らず25°/fr）なので、VCの出力では差が出ない。非標準turnaroundの処理（VectorMaximizer.java L531–551）に `rotation -= Math.toRadians(.075)` があり、0.075 = 0.3 × 0.25 は最小半径時の `k` の下限0.25と同じ値になる [推定: VCのコメントは「frames−4 のframeの回転」のみ]。

### D8. Grounded CT（RCV）の最初15fの5% decay（#54）

Movement Data（§9.2）は「Groundedから始まるCTは、最初15fの間 Facing方向成分に5%/fr decay」。VCのRCVモデルは最初15fの速さを一定にしている（[GroundedCapThrow.java L140–165](https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/GroundedCapThrow.java#L140-L165)）。これはFacing成分が0（CT方向が速度と直交）の理想条件と同じで、それ以外ではVCが速さを過大評価する [推定: VCがFacingを速度と直交とみなしているかはコードから断定できない]。

計算例（速さ29.94、Facingが速度との直交から ε ずれる。Facing成分 `29.94·sinε` が毎frame×0.95）:

| ε | Facing成分 | 15f後の速さ | 速さの差 | Facing軸方向の位置の損失（15f） |
|---|---|---|---|---|
| 5° | 2.61 | 29.85 | −0.09 | 12.5u |
| 10° | 5.20 | 29.58 | −0.36 | 25.0u |
| 20° | 10.24 | 28.53 | −1.41 | 49.2u |

ゲーム側の地上CT（`PlayerStateSpinCap` の地上exe）は [未RE] なので、どちらが正しいかはコードで判断できない。VCのRCVは実測で調整されているので、実際のRCVのFacingがほぼ直交しているなら差は小さい。

### 補足: Cappyの到達位置（#57）

VCはCappyの位置を「発射frame（`CT_FRAMES − 1`）のMario位置 + 投げ方向に678（TT 694）、上に70、横にoffset」で求める（[ComplexVector.java L264–368](https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/ComplexVector.java#L264-L368)）。

- 上70はActorParam `投げる高さ` 70 と一致。
- 直線部分の到達距離はコードで 480（Single・MCCT・DT）/ 448（TT）なので、VCの値との差は 198 / 246u。これが発射位置のMarioからのoffsetなのか、Mario側の速度が加わるのかは [未RE]。差が投げの種類で48u違うので、単純な固定offsetでは説明できない。
- 横ずれ: `addCurveOffset`（[Decomp PR #1415 / Wip]）を素直に計算すると、最後まで飛んだ場合の残りは `40·sin(π·32/500)` ≈ 7.99u、直線の到達点480で止まる場合は `40·(sin(0.96π) − sin(0.064π))` ≈ −2.98u で、VCの左右MCCT 6.988u とは合わない。上下MCCTのVC値（横10.332・縦2.181）は、MASTERの [Game code推定]「カーブ角70°は横ずれの面を傾ける」（なら縦成分の方が大きい）とも合わない。MASTERの「通常の投げでカーブ角が本当に入るかは未確定」と整合する観測で、横ずれは実測値（VC・Discord）を優先し、コードは [未RE] のまま。

---

## 4. MASTER §23 への反映案

現在の本文は [§23.7 物理定数の照合](../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#237-vcの物理定数とゲームコードの照合) と [§23.8 ゲームコードとの差異](../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#238-vcとゲームコードの差異注意点)を参照。以下は調査時の案。

（§23.5・§23.6 を置き換え、§23.7 以降を追加する案。既存の §23.1〜23.4 は変えない。）

```markdown
### 23.5 VC Coyote model

[Current code: VC 0fa6d00]

VCは jump前のcoyoteを3種類の別movementとして扱う。

| 種類 | VCの式 | ゲーム側との照合 |
|---|---|---|
| Running | vY −7 定速。速さ > 14 なら毎frame −7/60（下限14）。`n` frameで減速は `n−1` 回。最大6f | 7/60 は [Wiki] のrunning decel と一致。−7 は `GravityMove` 7 と値一致 [Game code推定]。§3.4 の記述自体がVC由来で、Run stateは [未RE] |
| Moonwalk | 水平は速さ保持・加速なし、重力3（月も3）。最大5f | VC README は「idle animation中のcoyote」と説明しており、§3.7 の Waiting-state coyote（減速なし・−3 u/fr²）と同じものと読める。3 は `Gravity` 3（月の上書きなし）と値一致 [Game code推定] |
| Crouching（LJ前） | Running後は −7 → 重力1.5、Moonwalk後は −3n から。水平は速さ保持（+20%なし）、最大4f | 縦は §3.3 の −8.5 の例と一致。+20% を入れないが、LJ初速は `min(v+4, 14)` なので結果は変わらない |

Moonwalkの詳細は §3.6、Waiting-state coyoteは §3.7。

### 23.6 rotation model

[Current code: VC 0fa6d00] 空中の旋回（`SimpleVector.calcRotationStep`）は §6.5 の `PlayerActionTurnControl` の読みとほぼ同じ形になっている。

- 加速 0.3°/fr²、上限 6°/fr。入力とrotationの差 ≥ 135° で 25°/fr（solverは安全側に137°）。
- `ω ≥ 上限` で −2.5°/fr²（上限付近で鋸歯状に振れる）。§6.5 の注意にある「`≥` か `>` か」について、実測に合わせて作られたVCは `≥` を採用しており、ブランチの読みの傍証になる。ただしVCは空中Cap Throw中だけ `>` にしている（「CT中は上限に届き切らない」とのコメント。理由は [未RE]）。
- 差 < 1° と入力なしで −0.6°/fr²。stickを逆回しすると、加減速の前に `ω` を回した角度だけ減らす（0未満は0）。前frameと同じ向きに 3° 以上回し続けると回転方向を保つ（ゲームは `δ > 3°` または5frame平均 > 10°）。
- stick長による `k` 倍（§6.5）は通常範囲の旋回に入れていない。VCが最小半径（0.11）を使うのはQuickturnのframeだけ（`k` に依らない）なので、出力には影響しない。
- RCVのhook後の旋回は地上用で、加速 1.3°/fr²（小さい角度では 0.325）、上限 6.5°/fr。[Wiki] の Running rotation（上限6.5、差45〜95°で上限/5、0.5〜45°で上限/20）と一致する。VCはさらに摩擦項 `0.01°·n²` を入れている（VCのみ）。地上の旋回は [未RE]。

### 23.7 VCの物理定数とゲームコードの照合

[Current code: VC 0fa6d00] + [Game code 1.0.0] / PlayerConst既定値 / [romfs 1.3.0]

VCは Movement Data と実測から作られたmodelだが、主要な定数と式はゲームコードと独立に一致する。

- **Jump系の初速**: `calcJumpSpeed(v, 3, 14, pMin, pMax)` と同じ補間（Single 17〜19.5、Double 19.5〜21、Triple 19.5〜25、RF 18、CRJ 22）。hold延長は最大10f（`ExtendFrame`）で、その間 vY 一定。TJ max 550 / min 325 を再現する。
- **水平**: 初速 `min(h, 24)`、cap `max(初速, 14)`、前・横の各軸を cap で制限（合計 `cap·√2`）。§3.8 の `PlayerActionAirMoveControl::setup` / `update` と一致（静止した足場のとき）。加速 0.5 / 1.0 / 0.3、stickの倒し具合 `m` で比例。
- **各action**: Backflip、Sideflip、LJ、Spin Jump、Dive（20固定・横0.125・後ろ0.5）、Vault、2P Midair Vault、CB、NPC bounce、Bouncy Object、空中CT（6 / 0.3、cap 7、24fでFalling）、Falling（cap `max(v0,11)`、上限30、−35）、Reverse Bonk が PlayerConst既定値と一致。Dive CB の初速22・重力1（月0.6）・水平16は `CapHeadSpringJumpPowerHigh` / `CapHeadSpringJumpGravityHigh` / `CapHeadSpringSpeedMax` と値が一致する（Appendix B-2 の候補を補強。対応は [Game code推定]）。
- **月面**: 各actionの月重力・跳躍力（Jump 0.4 / 0.4 / 0.3、RF 0.35、CRJ 0.6、GPJ 32、Vault 30、LJ 0.2、Backflip・Sideflip 0.45、Dive 17 / 18 / 0.8、Spin Jump 0.18、WJ 0.3・入力無効30f など）は PlayerConstMoon（Appendix B-2）と一致する。
- **Cappy**: 発射frame（9 / 8 / 3）と Fully Thrown（30 / 29 / 16）、高さ70は §8.1–8.2.1 と一致。前方の到達位置（678 / 694）と横ずれ（MCCT ±6.988、上下MCCT 10.332）はVCの実測値で、コード側は [未RE]。

### 23.8 VCとゲームコードの差異（注意点）

[Current code: VC 0fa6d00] と ゲームコード / PlayerConst の照合で見つかった差。

| 項目 | VC | ゲーム | 影響の例 |
|---|---|---|---|
| Facingが速度と逆向き（\|rotation\| > 90°）のjump初速 | `v = h·cos(rotation)` を符号付きで使い、負なら最小初速 | `v = |mVelocityFront|`（§4.3） | 速さ14の後ろ向きTJ（hold 10）で頂点 550 → 375.5u、滞空 −11f。Backwards TJ（§4.8）をVCで計算するときは注意 |
| 月面の GP Object/Enemy Bounce | 初速35 | `TrampleHipDropJumpPower` 月30 | VCが頂点を約404u、滞空を25f多く見積もる |
| 月面の Flip Forward（WJ / Pole系）の入力解禁後 | vY −0.75 から再開（地上の値） | 23 − 0.3×30 = +14 から続く | 解禁後20fで高さ −295u。VC内部の不整合 |
| 着地frame | 最終速度は `√(F²+S²)`（最大 `cap·√2`） | 着地frameに合計を `min(合計, cap)` へ切る（§3.8） | VCの最終速度を次の初速に流用すると最大 9.94 u/fr 過大 |
| Grounded CT（RCV）の最初15f | 速さ一定 | Facing成分に 5%/fr decay（§9.2 [Movement Data]） | Facingが直交から10°ずれると15fで約25u・速さ0.36の差。地上CTは [未RE] |
| 軸ごとの制限 | 正方向だけ切る | 成分の長さで切る（正負とも） | VCの最適化入力では到達しない |

VC README の既知の制限: Skewを扱わない、地面・液体の上のjump（月面・水上など）の計算は常に最適・確実ではない、Solveはcustom midairに非対応で距離だけを最適化する。2D area、動く足場の慣性（`JumpInertiaRate`）、Triple Jump成立条件（13.86 / 45°、月 6.93 / 90°）は判定しない。

詳細と計算例: [research/vector-calculator-accuracy.md](vector-calculator-accuracy.md)

元ソース: [VC Movement.java（各actionの定数）](https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/Movement.java#L182-L977) / [VC SimpleVector.java L149–240（旋回）](https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/SimpleVector.java#L149-L240) / [VC ComplexVector.java L50–91（軸ごとの加速と制限）](https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/ComplexVector.java#L50-L91) / [VC CoyoteTime.java](https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/CoyoteTime.java#L20-L49) / [VC GroundedCapThrow.java](https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/GroundedCapThrow.java#L27-L283) / [VC readme.md L191–197（Current Limitations）](https://github.com/xiivler/vector-calculator/blob/0fa6d00/readme.md#L191-L197) / [PlayerStateJump.cpp L614–618・L654–661（PR #1327）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L614-L661) / [master ActorMovementFunction.cpp L609–619（`limitVelocityDir`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/LiveActor/ActorMovementFunction.cpp#L609-L619) / [PlayerActionTurnControl.cpp L36–344（作業ブランチ）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/branch-PlayerActionTurnControl/files/src/Player/PlayerActionTurnControl.cpp#L36-L344) / [LunaKit RE `PlayerConst_table.tsv`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst_table.tsv)
```

あわせて、§3.4・§3.7・§6.5 に次の1行を足す案:

- §3.4 末尾: `VCとの関係: この節の −7 定速・7/60 減速・n−1 回の数え方はVCの実装（[CoyoteTime.java L20–49](https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/CoyoteTime.java#L20-L49)）由来で、VCとの一致はコードの裏付けにならない。`
- §3.7 末尾の「VCの`Moonwalk` optionとも同一とは断定しない」の後: `VC READMEはMoonwalkを「idle animation中のcoyote」と説明し（[readme.md L63](https://github.com/xiivler/vector-calculator/blob/0fa6d00/readme.md#L63)）、式（減速なし・重力3）も一致するので、同じものを指している可能性が高い [推定]。`
- §6.5 の「注意: ブランチの読みのまま（比較が `≥`）だと…」の後: `[Current code: VC 0fa6d00] 実測に合わせたVCの旋回は `ω ≥ 上限 − 0.001` で 2.5°/fr² の減衰に入る（`≥`）。空中Cap Throw中だけ `>`。ブランチの読みの傍証。`

---

## 5. 未確認で残る項目（`research/re-todo.md` への追加案）

優先度B（中）の表へ追加する案:

| 項目 | MASTERの節 | 関係する関数・クラス | 現状 | Wiki |
|---|---|---|---|---|
| Fall stateの重力キー（`GravityAir` 月1 か `JumpGravity` 月0.4 か）と、Air CT → Falling で vectorの軸が作り直されるか | §5.1, Appendix B, §23 | `PlayerStateFall`、`PlayerActionAirMoveControl::setup` | VCは月0.4・軸resetで計算 | 記載なし |
| 空中Cap Throw中の旋回の設定値（VCは上限6°/fr に届き切らないとして減衰を外している） | §6.5, §23.6 | `PlayerStateSpinCap`（空中）と `PlayerActionTurnControl` | 未解析 | 記載なし |
| Grounded CTの最初15fの減衰が Facing成分だけに掛かるか（VCは減衰なしで計算） | §9.2, §23.8 | `PlayerStateSpinCap`（地上exe） | 既存の優先度A「Grounded CTのredirect」と同じ対象。VCとの差の確認を追記 | 定性的な説明のみ |
| Cappyの発射位置（Marioからのoffset）と Mario の速度が Cappy に加わるか（VC: 前方678 / TT 694、直線到達480 / 448 との差198 / 246u） | §8.1, §23.7 | `HackCap::startThrow`、`exeThrowStart` | 未解析 | 記載なし |
| hold延長の「A/Bを押したframe数」と「重力なしframe数」の対応（n か n+1 か） | §4.1 | `PlayerActionAirMoveControl::update`、Jump stateの最初のframe | 上限10は確認済み | Movement Dataは hold 1〜10 |
| `limitVelocityDir` を空中でどちらの軸に何回呼ぶか（負側も切ることの確認） | §3.8, §5.1 | `PlayerActionAirMoveControl::update` | master の `limitVelocityDir` は正負とも切る | — |

「コードではなくデータ（romfs）の確認が必要なもの」への追加案:

| 項目 | MASTERの節 |
|---|---|
| Spin Flower jumpの初速（VC 60 / 月50）、最初のframe数（VC 40f / 月125f）、Flower Spinpoundの初速の向き（`SpinFlowerJumpDownFallInitSpeed` 15 が下向きか） | §23（VC未使用定義）、Appendix B |
| Rainbow Spin の月重力（VC 0.6）と Swinging Jump・Pole/Fork Flick の定数 | Appendix B |

「次にやること（RE以外）」の Vector Calculator の行は、この検証で完了として次のように置き換える案:

- Vector Calculator の計算の正確性を検証した（2026-12-07、[research/vector-calculator-accuracy.md](vector-calculator-accuracy.md)）。差異3件（後ろ向きFacingのjump初速、月面GP Bounce、月面Flip Forward）はVC作者へ報告するかをユーザーが判断する。
