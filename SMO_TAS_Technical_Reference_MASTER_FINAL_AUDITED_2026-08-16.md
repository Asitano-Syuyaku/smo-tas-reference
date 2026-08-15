# Super Mario Odyssey TAS Technical Reference — Master Draft

**状態:** 暫定 master / source audit + Discord 6-channel re-audit + 2D audit 2026-08-16  
**目的:** Super Mario Odyssey（SMO）のTAS制作で後から参照するために、現在までに集めた mechanic・数値・tool仕様・Discord研究を一か所へ集約する。短い「まとめ」ではなく、既知情報をできるだけ落とさず残す。  
**基準:** 確立したmechanicは現行SMO Wiki、tool/format/実装は現行GitHub/code、Wiki未整理の研究はDiscordログ、数値表は `Odyssey Movement Data v2.xlsx` を優先する。

## 情報の状態ラベル

| ラベル | 意味 |
|---|---|
| **[Wiki]** | 現行SMO Wikiで整理されている内容。本文の基準にする。 |
| **[Movement Data]** | `Odyssey Movement Data v2.xlsx` の数値・式。Wikiの数値補完として使う。 |
| **[Current code]** | 2026-08時点のLunaKit / hakkun / TSV-TAS-2等の現行codeで確認した内容。 |
| **[Discord観測]** | 実験・TASで再現された観測。一般式まで確定していない場合がある。 |
| **[Discord仮説]** | 研究途中の理論。後の反例・codeで覆る可能性がある。 |
| **[Discord + decomp]** | Discord上でdecomp/code断片まで提示された研究。current game codeと完全照合済みとは限らない。 |
| **[User-supplied / 要code確認]** | ユーザー提供式・値。計算自体は確認しても、game code起源をまだ確認していない。 |
| **[棄却]** | 後続実験で否定された古い説。歴史としてだけ残す。 |
| **[要再検証]** | 現行code / Wiki / decompで最後の確認が必要。 |
| **[旧仕様]** | 古いtool・Practice Mod・旧branch等の挙動。現行仕様として使わない。 |

> **注意:** Discordでは同じテーマについて「初期仮説 → 実験 → 反例 → 後期理論」と更新される。本文ではなるべく後期の結論を採用し、古い説は研究メモへ隔離する。


## 2026-08-16 source audit note

この版では、現行SMO Wiki、`Odyssey Movement Data v2.xlsx`、現行GitHub（LunaKit/hakkun・TSV-TAS-2 `stas-dev`）に加え、更新版Discord **6 channel** を監査対象にした。名前付き更新export 5本は計 **14,523 messages**。さらに、このchatへ別途uploadされた channel `829262320114466816` の `discord_messages.json` も独立sourceとして追加監査した。後者は手元の名前付き5 exportとは別channelであり、message総数・全期間はこの版では未集計なので、14,523には含めない。

- `strategy-routing.json` — 4,430 msg, 2024-05-20〜2026-07-17, channel `838451180890751006`
- `smo-research.json` — 3,643 msg, 2024-07-12〜2026-08-15, channel `1261383466910748783`
- `tas-tool-development.json` — 2,250 msg, 2024-04-16〜2026-08-11, channel `829267357776085012`
- `wip-showcase.json` — 2,370 msg, 2026-06-16〜2026-08-15, channel `838448652531138560`
- `smo-related-help.json` — 1,830 msg, 2024-07-14〜2026-07-12, channel `829263827727286292`
- additional `discord_messages.json` — channel `829262320114466816`。少なくともCappy timing / Edge CT / TAS workflowの補完に使用。既存4 archiveの更新版ではない。

旧ローカル`discord_messages.json`, `(1)`, `(2)`, `(3)`の4本は、対応する`strategy-routing` / `tas-tool-development` / `smo-research` / `wip-showcase`へ完全包含されているため重複検索から外してよい。ただし**channel `829262320114466816` の追加uploadは独立sourceなので削除対象ではない**。

今回の再監査で特に更新したのは **2D movement / 2D crouch boost / 2D aerial recovery / 2D state & collision / Waiting-state Coyote / first Grounded frame / low-speed Vectoring最適化 / Dive 20.0004 edge / moving-platform velocity inheritance / Angular Velocity Storage / Surface-water Dive CB / Roll restart decomp / Roll-skew CT direction / RNG initialization / LunaKit speedup caveat / STAS motion macro**。加えてPivot、RC/Motion RC、Roll slope式、HCT、Cap Return Spin、CRJ、Surface Clipを現行Wikiで再照合した。

- WikiとDiscordが競合する確立mechanicはWikiを本文の基準へ変更。
- Movement Dataは数値表として保持するが、Wikiでより詳細なcomponent-wise処理が判明している場合はWikiを優先。
- Discordでは同topicの後続messageまで追い、後期説・decomp・current codeが存在する場合は初期仮説を本文から降格する。
- `DSWC`、Jumpfire系の一部略号は手元資料に展開形が書かれていないため、**意味を推測して正式定義しない**。
- Triple Jump thresholdは現行Wiki `13.84` と2025-07 decomp-derived `13.86 (=14×0.99)`が0.02だけ不一致。未解決として両方残す。

## 全体の流れ

1. **0. 略語・基本用語** — 本文で使う略語とMovement Data用語。
2. **I. 基礎** — TAS環境、座標、Facing/Velocity等。
3. **II. 基本物理** — Running、Jump、Vectoring、Pivot、Quickturn、Spin、Cappy、Cap Bounce。
4. **III. 高度なMovement** — Roll、RC/RCV/RCJ、QT Roll、RCB、Shirane、Slope/Jumpfire、Water、2D。
5. **IV. Glitch / Collision / Skew** — Classic Skew、Slope Skew、RCC、各Clip、Upwarp、CRC。
6. **V. TAS制作 / Tool** — Vector Calculator、LunaKit/hakkun、STAS、Absolute Joystick、workflow、RNG、bruteforce。
7. **VI. Version Differences / 研究中** — version差、未解明事項。
8. **Appendix** — Movement Dataの詳細表、CT/CB timing、Regaining Control、Motion Throw、旧sheet raw data、source map。

---

# 0. 略語・基本用語

基準: <https://smo.wiki/List_of_common_abbreviations>

| 略語 | 意味 |
|---|---|
| 1P / 2P | One-player / Two-player |
| CB | Cap Bounce |
| CDB | Compact Dive Bounce（本文では偽シラネと同一視しない） |
| CRC | Cappy Return Cancel |
| CRJ | Cap Return Jump |
| CT | Cap Throw |
| DT | Downthrow |
| GP | Ground Pound |
| GPJ | Ground Pound Jump |
| HCT | Homing Cap Throw |
| IRC | Instant Roll Cancel |
| KFR | Koopa Freerunning |
| LJ | Long Jump |
| MCCT | Motion-Controlled Cap Throw。文脈によってforward motion throwを特に指す場合がある。 |
| OCRC | Odyssey Cappy Return Cancel |
| OOB | Out of Bounds |
| QT | Quickturn |
| RB | Roll Boost |
| RC | Roll Cancel |
| RCB | Roll Cancel Bounce |
| RCC | Roll Cancel Clip |
| RCCRJ | Roll Cancel Cap Return Jump |
| RCJ | Roll Cancel Jump |
| RCV | Roll Cancel Vector。本来はvectored Edge RCを指す。 |
| RNG | Random Number Generator / random state |
| SB | Shirane Bounce |
| SCRC | Sloped Cappy Return Cancel |
| SJ | Spin Jump |
| SP | Spinpound |
| SPJ | Spinpound Jump |
| S2W | Shake-to-win（CRC timing approach） |
| ST | Spinthrow |
| TAS | Tool-assisted speedrun |
| TJ | Triple Jump |
| TT | Triple Throw |
| TTRCB | Triple Throw Roll Cancel Bounce |
| UT | Upthrow |
| WJ | Wall Jump |
| u | game内distance unit |
| u/fr | units per frame |
| u/fr² | units per frame squared |

### この資料だけの仮称

**偽シラネ** — 2024年にXiivlerが示した「Cap Throw直後にGround Poundへ移行し、通常より早くCappyへ落ちてCap Bounceする」tech。Discord内で固有名が定着しなかったため、この資料内だけ暫定的に「偽シラネ」と呼ぶ。**Shirane Bounceとは別物**で、CDBとも現時点では同一視しない。

### Movement Dataの基本用語

- **Initial Direction**: actionの最初のframeでMarioが進む方向。neutral stickなら直前frameの進行方向と同じ。
- **Joystick Direction**: camera-relative表示ではなく、game内absolute方向。
- **Force Angle**: `|Initial Direction - Joystick Direction|`。
- **Joystick Magnitude**: 0〜1。Movement Dataでは **0.1以下はgame内効果なし**。
- **Forward Velocity**: vectorable actionではInitial Direction成分。non-vectorableでは実質そのactionの速度。
- **Sideways Velocity**: Initial Directionに垂直な成分。
- **Total Velocity**: vectorableなら `sqrt(F² + S²)`。
- **v₀**: action開始frameのforward velocity。`v₁`は直前frameのhorizontal velocityとして表記されることがある。
- **Velocity Cap**: forward/backward cap。sideflip以外のvectorable actionではsidewaysにも同じcapが使われる。

---

# I. 基礎

## 1. TAS環境

### 1.1 推奨する情報源の使い分け

1. **SMO Wiki** — 現在確立したmechanicの基準。
2. **GitHub / decomp / current code** — LunaKit、hakkun、STAS、TSV-TAS-2、Vector Calculatorなど実装仕様。
3. **Odyssey Movement Data v2** — horizontal/vertical/water/CT/RC/upwarp等の具体数値。
4. **Discord JSON** — Wiki未整理の研究、反例、設計意図、数値実験。

### 1.2 現行TAS toolの役割

- **LunaKit / hakkun**: game内でTAS script再生、pause、speedup、teleport、debug、Absolute Joystick、STAS input注入等を担当。
- **TSV-TAS-2**: 人間が編集しやすいTSV-like scriptをSTAS binaryへcompileする側。
- **STAS**: controller / motion / command stateをframe列として保持する再生format。literal HID dumpではなく、LunaKitがgameのcontroller stateへ注入するevent/state streamとして理解する。
- **Vector Calculator (VC)**: Marioの空中physicsを計算し、vectoring、Initial Angle、Coyote、RCV等の入力列を設計する補助tool。

### 1.3 pseudo-savestate的workflow

[旧仕様/Discord 2024] SMO TASにはlibTASのような完全savestateを前提にしたworkflowがなく、長い区間ではPractice Mod / TPで開始positionを再現してpseudo-savestateとして使うことが多かった。結局は「入力を少し変える → 最初/区間頭から再生」の繰り返しが基本だった。現在はspeedup、TP、reload、STAS commandが改善されているため、当時より反復は速い。

---

## 2. 座標・入力・速度

### 2.1 座標

- Position: **X / Y / Z**。通常Yを高さとして扱う。
- 水平方向を扱うときはX/Z planeを使う。
- DiscordでXiivlerが用いたrotation conventionの一例: **+Z = 0°、+X = 90°、angleはcounter-clockwise増加**。TP rotationではZXY Eulerを使う実装議論があった。current command syntaxを使う際は現行compiler/codeを確認する。

### 2.2 Internal Velocity と Observed Velocity

[Discord観測 2026-04-12]

LunaKit等が表示する内部velocityが、実際のposition変化と常に同じとは限らない例がある。必要なら

`Observed Velocity = Position[n] - Position[n-1]`

も同時に見る。Slopeではspherical / surface-relativeなvelocity表示が役立つ。**内部velocityがなぜズレるかの一般原因は未確定**なので、「表示値が誤り」と単純化しない。

### 2.3 Facing / Velocity / Initial Angleを分離する

SMO TASでは以下を別々に追う。

- Marioが見ている方向 = **Facing**
- Marioが実際に進んでいる方向 = **Velocity Angle**
- vectoringのbasis = **Initial Angle / Initial Direction**
- Joystickがgame内で指す方向

QT Roll、RCV、Moving Pivot、TJ direction condition、RCCはいずれもこの分離が重要。

---

# II. 基本物理

## 3. Running / Crouching / Coyote / Jump

### 3.1 Running

[Wiki] <https://smo.wiki/Running>

- flat/upward slopeのrunning speed capは joystick radius `r` に対して **`11r + 3`**。full radiusでは **14 u/fr**。
- speedがcap未満ならjoystick radiusに関係なく加速し、capへ到達した時点で止まる。14超では **7/60 ≈ 0.1166667 u/fr²**で減速。
- standingからstickがFacingの約95°以内なら1f静止後Runningへ。より大きく離れるとPivot側へ入る。
- brakeして逆方向へRunへ入った直後は`RunAfterTurn`によりspeed capが一時 **17 u/fr**になる。Speedwalking Glitchではこれを維持できる。
- iceでは通常と違い、Facingに関係なくacceleration **0.233 u/fr²**。brakeはせずrunning decel 0.1167も同時にかかり得るため、横入力等で14を超えられる。
- Run開始frameとJump/Crouchが同時の場合、action priorityによりJump/Crouchが1f遅れる。CTはRunningを上書きする。

#### Running中のrotation

現行WikiではFacing rotationもかなり定量化されている。

- angular speed capはforward velocity依存で概ね **6.5〜8.5°/fr**。
- `14〜16 u/fr`域ではWiki記載式が `22.5 - forwardVelocity`。
- stickがFacingから **0.5°以内**ならrotationなし。
- **0.5〜45°**差ではangular accelerationはcapの **1/20**。
- **45〜95°**差ではcapの **1/5**。
- 前frameと逆向きにstick angleを回した場合、まずそのstick-angle change量だけMarioのangular speedから差し引き、その後angular accelerationが適用される。
- Velocity AngleはFacingに少し遅れて追従する。両者の完全な関係式はWikiでもunknown。

> Wikiのangular-speed capの境界記述には値の並びが直感的でない箇所があるため、厳密なsimulator実装ではdecomp/codeも確認する。

### 3.2 Walking accelerationの厳密式

[User-supplied formula / 要code確認]

Marioがbrakeして逆方向へ入り始める場合を除き、walking accelerationは一定ではなく直前speed依存の非線形式として観測されている。

`a_t = 7/800 + (7/20) * sqrt(1/4 + v_(t-1)/7)`

- `v_(t-1)` = 直前frameのMario velocity。
- 例: `v=0 -> a≈0.18375`、`v=7 -> a≈0.400062`、`v=14 -> a≈0.53375`。
- TASで毎回式を手計算する必要は薄いが、physics simulator / brute force / exact walking setupには重要。

### 3.3 Crouching

[Wiki] <https://smo.wiki/Crouching> / [Movement Data]

- CrouchはZL/ZRを押した**1f後**に開始。内部stateは`PlayerStateSquat`。
- ground-parallel speedが **<=14 u/fr**なら開始時にvelocity **+20%**。ただし同じframeのdecayも受けるので、全velocityがFacing方向なら `1.20×0.95 = 1.14`、net **+14%**。
- Marioは以前のrotationを保つが、通常groundではbackward velocityを失う。

**Crouch Slide (`Brake`)** — ground-parallel speedが **>3.5 u/fr**の間。

- forward velocity: **5%/fr decay**。ただしcoyote time中はforward decayなし。
- sideways velocity: **7%/fr decay**。これはcoyote中も適用。
- stickをVelocityに対して90°へ入れるとsideways accel **0.25 u/fr²**。
- neutral stickならsideways velocityは**uncapped**。non-neutralならsidewaysはforwardの**半分でhard cap**。
- gravity **1.5 u/fr²**。ground上ではinto-ground velocity **3 u/fr**。Running coyoteの-7からCrouchへ入れば最初は-8.5の例。
- speedが **<=3.5**になるとCrouch Waitへ入り、horizontal velocityは即0。
- slide中にJumpでLJ。Crouchをreleaseするとspeedを即失い、その直後JumpならBackflip側になる。

**Crouch Walk (`Walk`)**

- fixed speed **3.5 u/fr**。
- angular accel **3°/fr²**、angular speed cap **30°/fr**。
- Velocity AngleはFacingへ一致。

**Uncrouch (`StandUp`)**

- horizontal velocityを即0。
- neutralなら14f、direction stickありなら1f後にwalkingへ移れる。

**Ice**

- forward/back decay **1.5%/fr**、sideways decay **2.5%/fr**。
- sideways accel **0.1 u/fr²**。
- sideways cap=forwardの半分はhardではなくsoft cap。

Movement Dataの単純な「Crouching cap 3.5 / 5% decay」はscalar summaryであり、**QT Roll等では上記のforward/sideways別処理を使う**。

### 3.4 Running Coyote

[Wiki/VCで確認したworking model]

- Runningからledgeを出た後、代表的に **6f** のcoyote。
- Running coyote中のverticalは **-7 u/fr一定**としてVCで扱われる。
- speedが14超ならcoyote中にもrunning decelが関係する。
- VC表示では最初のcoyote frameが元speedを保つため、`n` frame表示に対してdecay適用回数が`n-1`になる形に注意。

### 3.5 Crouch Coyote / Long Jump前の猶予

TASではRunning CoyoteとCrouchingを組み合わせ、Long Jump直前のledge外滞在を伸ばせる。VCでの既知modelでは **Running最大5f + Crouch 1〜4f** の組み合わせで、LJ前に実質最大約9fのsetupを取れるケースがある。通常Running coyoteの6f表記とはaction開始frameの数え方が異なるため、最終scriptはVC/gameで確認する。

### 3.6 Moonwalk Coyote（VC上の別state）

[VC実装確認 / game実行条件は要再検証]

VCのCoyote Timeには `Running` と別に `Moonwalk` がある。

- horizontal acceleration / vectoringなし。
- horizontal speed保持。
- gravity **3 u/fr²**。
- Y変化例: f1 -3, f2 -9, f3 -18, f4 -30, f5 -45。
- 最大5fとして実装。
- generated inputは最初1f neutral、その後full radiusでinitial angle方向。

専用Wiki説明が十分ではないため、実戦投入時は実行条件を再確認する。

#### 3.6.1 Moonwalk時のledge geometryとMario rotation

[Discord観測 / Xiivler 2026-01-09]

Moonwalkでledgeからどこまでfeet centerを外へ出せるかは、horizontal speedだけでなく**Mario model / collisionのrotation**に依存する。XiivlerのDesmos検証では:

- rotation **60° / 180° / 300°**が最もdistanceを取りやすく、feet centerを約 **30u ledge外**まで置けた。
- **0° / 120° / 240°**が最も不利。
- backwards moonwalkでもexact backward Facingからずれるとdistanceを失う。

これはMoonwalkの加速度式というより、**足元collision geometryの向き依存**として扱う。特定ledge形状に対するgraphなので、30uを全ledgeの固定値にはしない。

### 3.7 Waiting-state Coyote

[Discord観測 / Xiivler 2024-10-22]

platformのedgeぎりぎりへlandingし、**Marioがlandしたそのframeにはfeetがすでにplatform外**になるようにすると、通常のWalking/Running系ではなくWaiting stateのままcoyoteへ入れる例がある。

- 通常のwalking/running coyoteではspeedが約 **0.117 u/fr**ずつ減るが、このWaiting coyoteではそのhorizontal slowdownがない。
- verticalはRunning coyoteの**定速 -7 u/fr**ではなく、**gravity -3 u/fr²**。
- Facingがedgeへ向きすぎるとledge grabになるためrotation constraintがある。
- backwards Facingならledgeからより外側まで立てるgeometryを利用でき、そこからTJも可能。
- Xiivlerのbackwards-TJ比較例では通常coyote TJより **18.5u前、10u低い、0.5 u/fr速い**状態になった。これはそのsetup固有の差で、Waiting coyote一般の固定bonusではない。

通常の「Running Coyote」と別stateとして扱う。VCの`Moonwalk` optionとも同一とは断定しない。

### 3.8 First Grounded Frameの特殊性

[Discord観測 2026-07-09]

`grounded flag == true`になった最初のframeを、通常のground stateと完全に同じものとして扱わない。

- Jump landing後の最初のgrounded frameでは、まだ通常どおりRunへ入っていない例がある。
- Jumpをbufferするとそのgrounded frame自体は発生する一方、**Cap Bounce refreshを得ない**例がある。
- Roll -> `RollingStandUp`等でも「grounded flag」とaction transitionの成立frameが一致しない例がある。

したがってTASで「groundedになったからrefresh / Run / ground actionが全部成立する」と推論しない。action固有のfirst-grounded処理を確認する。

---

## 4. Vertical Jump Physics

### 4.1 A/B hold

[Movement Data]

Single / Double / Triple / CRJでは、A/Bをholdしている間（最大10f）はvertical velocityが一定。**releaseした時点、または10f経過後からgravityが開始**する。

したがって「button holdでgravityが弱くなる」より、**最初の1〜10fはvY固定**と理解する方が正確。

### 4.2 Single Jump

`v`はjump開始時にMarioがFacingしている方向へのhorizontal velocity成分で、total horizontal speedではない。

- `v > 14`: initial vY **19.5**、height max312 / min136.5。
- `3 < v < 14`: `vY = 17 + 5/22(v-3)`、height max258〜312 / min105〜136.5。
- `v < 3`: initial vY **17**、height max258 / min105。

### 4.3 Double Jump

- `v >=14`: vY **21**、height max346.5 / min157.5。
- `3 < v <14`: `vY = 19.5 + 3/22(v-3)`。
- `v <=3`: vY **19.5**、height max312 / min136.5。

### 4.4 Triple Jump

[Movement Data]

- initial vY **25 u/fr**。
- max height **550u**、min **325u**。
- gravity: A/B hold中0、終了後1。
- peak frame `24 + x`（`x`=A/B hold 1〜10f）。

[Movement Data] TJ上昇中にenemy bounceすると、**もう一度TJ扱いのbounceを得る**例があり、vYは元TJより低くなり、**19.5 u/frまで**落ち得る。

### 4.5 Triple Jump成立条件

[Wiki] <https://smo.wiki/Triple_jump>

通常のTJ chainでは次の条件を分けて考える。

- Singleの最後のframeでMarioがmoving。
- **Single最終Velocity Angle ↔ Double最終Velocity Angle <=45°**。
- TJ入力時のFacingが **Double最終Velocity Angleから<=45°**。
- Backwards TJの場合はFacingがDouble最終Velocityに対して **135〜225°**でも成立。
- Facing軸上のspeedが約 **13.84 u/fr以上**。速度成分はFacingと反対向きでもよい。
- CRJ / Sideflip等の優先条件に引っかからないこと。
- 失敗してFalse Tripleになっても3回目のjumpは消費される。
- 地上で動く/待つ時間が長すぎる（代表的に9f超）とchainが切れる。

TJ chainのSingle枠には通常SJのほかVault、CRJ、CB、GPJ、Backflip、Spin Jump、entity bounce等が入り得る。Double枠にもVault、CRJ、Spin Jump等が入る。

### 4.6 TJはSingle方向から約90°まで曲げられる

[Discord観測 2025-07-02]

重要なのはDouble Jumpを**出した瞬間の方向**ではなく、各jumpの最後のvelocity。

例:

- Single末尾 0°
- Double末尾 45°
- TJ時Facing 90°

なら45°判定を2段階とも満たすため、Single末尾からほぼ直角方向へTJできる。Xiivlerの「direction you double jump doesn't matter」は、Double開始時Facing/入力自体が直接criterionではない、という意味に読む。

### 4.7 Moon上のTriple Jump条件

[Discord + decomp 2025-07 / 現行Wiki未記載]

MonsterDruideが提示した修正版codeでは:

- normal `normalMaxSpeed * 0.99`
- Moonでは`normalMaxSpeed *= 0.5`
- normal dot threshold `0.70711 ≈ cos45°`
- Moon dot threshold `6.123e-17 ≈ cos90°`

`normalMaxSpeed=14`ならcode計算は:

- normal speed threshold **13.86**
- Moon **6.93**
- normal angle **45°**
- Moon angle **90°**

現行Wikiの通常値は **13.84** なので0.02差がある。実用上は小さいが、referenceでは **Wiki 13.84 / decomp式 13.86** と分けて残す。Moon例外は現行Wikiに整理されていないため、final化時にcurrent decompで再確認する。

### 4.8 Backwards TJと`mVelocityFront`

decompの`parallelizeVec`はFacing軸へのprojectionであり、Facingと逆向きのvelocityもsigned projectionとして残り、`length()`では正の量として扱える。これによりBackwards TJが「Facing軸speed条件」と矛盾しないと考えられる。

### 4.9 Dive vertical timingの実用目安

[Discord practical / PlacidMink 2024-08-18]

通常Diveのvertical timingをroute比較する際の目安:

- Dive開始から **13fでpeak**。
- 開始時と同じheightまで戻るのは約 **26f**。
- terminal downward velocity自体はnormal Fallingと同じという回答だが、**Diveの方がgravityが強いためterminalへ早く到達する**。

これは2024の実用Q&A値。exact vertical table / state constantが必要な場合はMovement Data・decompを優先する。

---

## 5. Vectoring

[Wiki] <https://smo.wiki/Vectoring>

### 5.1 基本

Action開始時のInitial Directionを基準に、horizontal velocityをForwardとSidewaysへ分解する。一般的なvectorable actionでは:

- max forward accel **0.5 u/fr²**
- backward inputはforward velocityが0になるまでは **1.0 u/fr²**で減速し、0を越えて逆向きへ加速する段階では **0.5 u/fr²**
- max sideways accel **0.3 u/fr²**

Sideflipなど例外あり。

### 5.2 一般acceleration式

[Movement Data]

`θ = Force Angle`、`m = joystick magnitude` とすると:

- `θ <=90°`: `a_forward = m * a_fwd_max * cosθ`
- `θ >90°`: `a_forward = m * a_back_max * cosθ`
- `a_side = m * a_side_max * sinθ`

`m <=0.1`ではgame内効果なし。

### 5.3 √2 speed

ForwardとSidewaysが同じcapまで上がると:

`V_total = sqrt(F² + S²)`

`F=S`なら `sqrt(2)` 倍、実進行方向はInitial Angleから45°。そのため表の「fully vectored total」はforward capの約1.414倍になる。

### 5.4 Initial Angleのreset

現行Wikiが明記するreset actionは **Cap Throw / Cap Bounce / Cap Return Spin**。途中からvector basisを作り直せる。初稿の`CRJ`表記は誤りだったため修正した。RCVもこの考え方とGrounded CT redirectを組み合わせて理解する。

### 5.5 vectorableでない代表action

- Long Jump
- Dive
- Backflip

これらもdirection/velocity自体は変化し得るが、通常の「Initial Directionに対して独立sideways velocityを蓄積するVectoring」とは別。

### 5.5.1 Initial Angleの追加注意

[Wiki]

- Moon取得後のfallingでは、MarioのFacingがInitial Angleになるケースがありcamera/landing setupへ影響する。
- cloud boostやmoving platform由来のjump等ではaction開始時点からSideways componentを持つ場合があり、「最初はForwardだけ」と仮定しない。

### 5.5.2 Moving platform velocity inheritance

[Discord観測 / Xiivler 2025-06-10 / 要code確認]

moving platformと**同じ方向へJump**するtestで、Marioがplatform speedの約 **0.7倍**を引き継ぐと報告された。platform種類・jump state・逆方向/横方向componentへの一般化は未確認なので、`0.7×`を全moving-platform actionの固定式にはしない。

### 5.5.3 Low-speedからのVectoring最適化

[Discord実用説明 / Xiivler 2024-08-25]

0 horizontal speed付近から最終total speedを早く作る場合、最初から45°へstickを固定するより、通常は:

1. **まずInitial Directionへforward入力**してforward cap近くまで加速。
2. その後stickをInitial Directionから**約90° sideways**へ切り替え、既存forward componentを保ちながらsidewaysを増やす。

代表actionではmax forward accel **0.5 u/fr²**、sideways **0.3 u/fr²**なので、低速域ではforwardへaccelerateする方が効率がよい。例外としてforward speedがcap直前（Xiivler例: **13.8 u/fr**、forward accel .5 / sideways .3）のような場合は、forward余地を使い切りつつsidewaysも得る**中間角**がoptimalになり得る。

「stickを90°へ入れる」と「Marioの実Velocity Angleが90°曲がる」は別。ForwardとSidewaysが同量ならresultantはInitialから45°になる。

### 5.5.4 Dive 20 u/fr capの微小edge

[Discord観測 / Xiivler 2026-07-17]

通常Diveはvectorable actionではないが、horizontal計算の順序に関する精度上のedgeがある。Xiivlerのgame testでは、**20 u/fr capが計算の初めに適用された後にsideways accelerationが加わる**ため、特定入力で各frame約 **20.0004 u/fr**まで出せる。

実用上のDive capは20のままでよいが、Vector Calculator / simulatorをsub-milliu精度で合わせる場合は「final resultを20へclamp」と実装すると微差が出る。

### 5.6 Sideflip / Speedflip

Sideflipはsideways accel **0.075** と小さいが、Sideways Velocityが**uncapped**。長い時間vectorするとtotalが伸び続け、極端なlong fall等ではSpeedflipがoptimalになる場合がある。

---

## 6. Facing / Pivot / Quickturn / Rotation

### 6.1 Pivot

[Wiki] <https://smo.wiki/Pivot>

standingでstickがFacingから **>=95°**離れると、すぐRunへ入らず**2f待ってからPivot**する。Pivot中のangular velocityは現行Wikiで:

`angular velocity = 0.1 * pivotFrame * (stickDirection - MarioRotation)`

と整理されている（最短回転方向を使う）。したがって1f目は残り角の1/10、10f目なら残り角を全て回すため**Pivotは最大10f**。angular velocity適用後にstick方向との差が **<=5°**ならFacingをstickへsnapし、次frameからRunへ入る。

- Pivotは **Crouch / Jump / CT / Spin** でinterrupt可能。
- **IceではPivotが発生せず**、held stick方向へそのままRunningを開始する。
- stick方向をPivot中に変えると新しいtargetへ回り、neutralにしても最後にheldしていた方向をtargetとして回り続ける。

### 6.2 Moving Pivot

landing particlesのframeで:

- FacingがVelocityから **>=95°**
- Facingがheld stick directionから **>=95°**

ならMoving Pivotへ入り得る。

- particles直後の最初のframeはvelocity direction不変で **-1.4 u/fr**。
- その後Pivot中はspeed/directionを保ち、MarioのFacingだけがstick方向へ回る。
- Facingがstick方向へ到達するとvelocityがその方向へshiftしRunningへ。

QT RollでFacing/Velocityを分離する代表setup。

### 6.3 Quickturn

[Wiki] <https://smo.wiki/Quickturn>

- midair等でstickがFacingから **>=135°**離れるとangular velocityが **25°/fr**へ即上昇。
- angle差が135°未満になった後、stickを固定するとangular velocityは通常 **2.5°/fr²**で減衰。
- joystickをMarioの回転に合わせて回し続け、常に135°以上を保つのがRevolving Quickturn。
- TASでは最後だけstickをcounter-rotateし、回転量を細かく調整できる。
- significant skew中にはQuickturnが使えない例があり、exact criterionは未整理。

[Discord 旧tip] Intralは「turn中stickをturn方向へ約3°/frameずつ動かす」と説明したことがある。これはRevolving QTの実用近似として扱い、現行Wikiの135°/25°/fr modelを基準にする。

### 6.4 Angular Velocity Storage

[Discord観測 2026-08-07〜11 / Xiivler]

後期testでは「storage」と呼べる挙動がかなり具体化している。

- Marioがstick targetへ到達すると**見た目のFacing rotationはtargetでclamp**されるが、内部angular velocityは即0にならない。
- 例: Marioが118°、CCW angular velocity 3°/frでtarget 120°をholdすると、次frameのFacingは120°で止まるが内部angular velocityは **3.3°/fr**まで通常ruleで更新される。
- そこで次frame180°へtargetを変えると **3.6°**回って123.6°へ進む例。
- target 120°をもう1f維持した場合、Mario自身はそのframe回らないが内部angular velocityだけ **0.6°/fr²**減少する。その次frameの例が `3.3 - 0.6 + 0.3 = 3°`。
- **neutral 1f**でもangular velocityを保持できる場合がある。
- 通常counterrotationで逆向き **0.3°/fr**から始まるケースを回避できる。2026-08-11のfollow-upでは、counterrotate前にFacing angleを2f holdする形でstored angular velocityを利用できると確認された。

VCへrotation algorithmを実装中に見つかった観測で、現象自体の信頼度は高い。ただしstate別のangular-acceleration constantや、すべてのground/air actionへ同じruleが適用されるかはcurrent decompで要確認。

---

## 7. Spinning / Spin Jump / Spindrill / Spinpound

### 7.1 Spin判定

[Wiki] <https://smo.wiki/Spinning>

Spin validationは単純な「stickを2周」ではなく、過去のleft-stick trajectoryの**signed area**で判定する。

- 毎frame、直近 **31f, 32f, ... 70f** の各windowを検査。
- valid windowのfirst/last stick angle差が **`acos(0.7) ≈ 45.57°`以内**。
- consecutive stick positionsとoriginで作るtriangleのsigned areaを足し合わせ、absolute totalが **>=5**。
  - CCWは加算、CWは減算。
  - neutralまたは同angle維持なら0。
- 通常movementではradius `<=0.1`がneutral扱いだが、**Spin validationではnon-zero radiusなら対象**。
- full-radiusで90°ずつ変えると各stepのtriangle areaは0.5。area 5自体は11 framesのstick positionsで作れるが、validation window自体は最低31fでfirst/last angle条件も必要。
- Dive中に後ろ入力を避けるTAS patternとして `Right -> Forward -> Left` を繰り返すと、15f程度で必要areaを作れる。
- 2 angle + neutralだけでもSpin validation可能な例がある。

Validation後は**30f buffer**。このwindow内でMarioが通常Run / Brake / Turn / Pivotへ入る最初のframeにSpin開始。途中でCrouch/SJ等にinterruptしてもbufferが残っていれば再Spin可能。Spin自体はinterruptionがなければ **91f**。

**Spin horizontal physics**

- start speed >8なら **5%/fr decay**で8へ近づく。
- それ以外は `v_t = 0.95 v_(t-1) + 0.5j`（`j`=stick radius）、cap **8 u/fr**。
- Spin中Facingは毎frameVelocity Angleへsnapする。

### 7.2 Spin Jump

[Movement Data]

- horizontal forward cap **8**、fully vectored total **11.3137**。
- initial `min(v1,8)`。
- accel 0.5 / 1 / 0.3。
- fully vectorまで27f。
- TJ chainでJump1またはJump2になり得る。
- vertical: vY **19.6**、gravity **0.4**、height **490u**、peak49f。

### 7.3 Spindrill

[Wiki/Movement Data]

- 1f目 horizontal velocity **0**。
- initial vY **-36.5 u/fr**。
- gravity **1.5**。
- terminal **-45**。
- Spindrill中Facingは基本固定。

[Wiki] crouch release / CTでcancel可能だが、**最初の6fはSpin Jumpへ戻れない**。この6f以内にreleaseしても6f Spindrillになる。以後cancelするとSpin Jumpへ戻り、downward velocityは **35 u/fr**。cancel後はDouble Jumpへ繋いでTJ setupにもできる。

### 7.4 Perfect Spinpound

代表的に4fまたは5f。1〜2fのSpindrill timing差で変わり、flat groundでは通常4f setupが不可能なことが多い。Spinを別animation中にbufferし、SP → Roll等を最短化する。

Spinpoundは通常GPと異なり**Downthrowができない**ため、そのwindow待ちなしでRollへ入れる。

### 7.5 Soft / Silent Spinpound

[Wiki]

- **Soft Spinpound**: Spindrillがgroundへ当たるframeにJumpをbuffer。GP判定が必要なobject等には作用するが、後のJumpはGPJではなく通常Jump/Double Jump。soft-SP Doubleの後はhorizontal velocityがないためTJへは繋がらない。
- **Silent Spinpound**: landingと同時にCappyがreturn。音/particleが消えるだけでfunctional differenceはなく、GPJも可能。

---

## 8. Cappy / Cap Throw / Homing

### 8.1 `home-able` と `fully thrown`を分ける

[Movement Data + Discord]

- **Frames Until Fully Thrown**: throw animation開始からCappyが最初に最大distanceへ到達するframe。
- **Frames at Max Length**: 最大distance最初のframeからreturn開始直前/開始まで。
- **Frames Until Home-able**: throw開始からhoming可能になるまで。

Discordのstate対応ではhome-able付近を`ThrowBrake`、fully-thrown/max stayを`ThrowStay`と見る説明があるが、**state名は要current code確認**。

Downthrowはhome-ableがfully thrownよりかなり早い。capture等では早homingせず、Cappyをさらに遠くへ伸ばしてからhomingした方が有利な場合がある。

### 8.2 Cap Throw frame table

| Throw | Fully Thrown | Max Length | Home-able | Jump/GP可能 | Ground throw anim | Hook→Falling | Floatiness | Horizontal lost |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Single | 34 | 22–122 | 24 | 13 | 24 | 9 | 754.5 | -1.05 |
| Single (air) | 30 | 22–122 | 20 | 9 | N/A | N/A | N/A | N/A |
| Double | 29 | 22–122 | 19 | 8 | 34 | 19 | 1034.5 | -2.2167 |
| Triple | 16 | 22–122 | 6 | 3 | 44 | 29 | 1314.5 | -3.3833 |
| Motion | 29 | 22–122 | 19 | 8 | 19 | 4 | 614.5 | -0.4667 |
| Up | 24 | 22–122 | 19 | 8 | 28 | 13 | 866.5 | -1.5167 |
| Down | 57 | 22–122 | 27 | 8 | 28 | 13 | 866.5 | -1.5167 |
| Spin | N/A | N/A | N/A | 8 | 46 | 31 | 1370.5 | -3.6167 |
| 2P Fakethrow | N/A | N/A | N/A | 11 | 34 | 19 | 1034.5 | -2.2167 |

`Floatiness`は同じ時間Rollを続ける場合とのvertical/position差を距離として比較するためのMovement Data側指標。

### 8.3 Rocket Flower中のCap Throw

| Throw | Fully Thrown | Max Length |
|---|---:|---:|
| Single | 35 | 5–122 |
| Double | 30 | 5–122 |
| Triple | **3** | 5–122 |
| Motion | 30 | 5–122 |
| Up | **8** | 5–122 |
| Down | **8** | 5–122 |

通常状態と大きく違う。特にTTが3fでfully thrownになる。

### 8.4 Wallでの早期stop

[Wiki] <https://smo.wiki/Cap_bounce>

Cappyをwallへ**perpendicularから30°以内**で当てるとwallにstopし、通常より早くfully-extended / bounce可能状態へ入れる。fully extendedはCappyが視覚的に大きくなることで確認できる。2026 Discordの「30°だと思う」という観測は、現在はWiki側で確立事項として整理されている。

### 8.5 Edge CT / Ground Pound timing

[Discord観測 + 仮説 / additional channel `829262320114466816`, 2026-08-05]

旧Movement Dataにある「Edge CT / Edge RC後のGP/Dive可能frame」がCrouch/Spinより1f遅い理由について、PlacidMinkは**GPはinput後にさらに1fかかる**こと、かつ**throw animation終了まではGP input自体を受け付けない一方、Crouch/Spinはanimation中からholdできる**ことを説明している。これはtiming差の有力説明。

Xiivlerは続けて「GP前に **Fallingを1f**踏む必要があると思う」と述べたが、表現自体が`I think`でありcurrent code照合も未完。したがって**Falling 1f必須は確定条件にしない**。

### 8.6 Cap Throw -> Dive -> CBのhorizontal optimization

[Discord practical / PlacidMink 2024-08-28]

一般的なCap Diveを短距離で詰める時、horizontal speedが弱いphaseはまず**Cap Throw中**なので、height/CB timingを壊さない範囲で**Diveへできるだけ早く移る**のが基本。その次に低速になりやすいのがCap Bounce phase。Appendix CのCT→Dive→CB timing tableと合わせてframe削減候補を決める。

### 8.7 Homing Cap Throw (HCT)

[Wiki] <https://smo.wiki/Homing_cap_throw>

Cappyがextended中にcontrollerをshakeするとHCT。**Spinthrow以外のCap Throwから可能**。shake方向に応じてup/down/left/rightのhoming方向が決まる。

Target selectionは概ね:

1. 指定homing方向にlatch可能objectがあれば、その中のnearest target。
2. 指定方向に無いが別方向にtargetがあれば、nearby object全体のnearest target。
3. targetが無ければCappyは指定方向へ短く動いた後Marioへreturn。

target無しmidair HCTはCappyを早くreturnさせ、**Cap Return Spinへ繋いで追加distance**を得る代表用途。Capture Warpでも重要。

### 8.8 Cap Return Spin

[Wiki] <https://smo.wiki/Cap_return_spin>

midairでCappyがMarioへreturnする瞬間にA/B。fall speedをresetして短くstallし、入力次第でhorizontal distanceも少し増やせる。

- ground / ledge grab / wall slideまで**1回だけ**。
- CB後にも使える。
- target無しHCT -> Cappy return -> Cap Return Spinを挟むと、単純なCB後Return Spinより追加distanceを得られる。
- 通常gravityではわずかにheightを失うが、moon gravityではごく小さくheight gainする。
- Vectoring上は**Initial Angle reset action**の一つ（CT / CB / Cap Return Spin）。CRJと混同しない。

### 8.9 Cap Return Jump (CRJ)

[Wiki] <https://smo.wiki/Cap_return_jump>

CappyがMarioへreturnするtimingでJumpを成立させるjump。heightはhold量により **197.2〜395.2u**、momentumを保持する。

- Triple Jump chainのDouble / Tripleと同frameにreturnすると**CRJが優先**する。Doubleをoverrideすると通常Doubleより高く、Tripleをoverrideすると通常Tripleより低くなる。
- Rocket Flower中はDoubleをCRJでoverrideしても、その後Tripleへ繋げられる。
- water surfaceでは通常の高いJumpが制限される状況でもCRJを使えるため、surfaceからheightを得る重要手段。
- wallでCappyを早期stop/returnさせるとinstant-ish CRJ setupを作れる。RC後のwall-return CRJはcommunityでRCCRJと呼ばれる。

---

## 9. Grounded Cap Throw / Cap Throw Redirect

[Wiki] <https://smo.wiki/Grounded_cap_throw>

### 9.1 RCだけの性質ではない

Grounded Cap ThrowはMarioのmomentumをredirectできる。Roll Cancelは「RollからGrounded CTへ遷移する方法」であり、redirect ruleそのものは通常Grounded CTと同じ。

通常surfaceでは、velocityに対してroughly **80〜130°**離れたCT方向でmomentumを大きくredirectしつつ保持できる範囲がある。

### 9.2 最初15fの5% decay

[Movement Data]

Groundedから始まる全Cap Throw（RC含む）は:

- 最初 **15f**: Marioの**Facing方向成分**に **5%/fr decay**。
- 以後、throw animationの残り: **-0.1167 u/fr²**。

これがRCV理解の核心。velocityとFacingをほぼ90°にすると、5% decayが「Marioがほとんどvelocityを持っていない軸」にかかり、total momentumを保ちやすい。

### 9.3 RCJ原理

Grounded CT直後にJumpすると、CTで変えたFacingに対してではなく、**元のmomentum方向を保ったままairborne actionへ入る**性質を利用できる。RCJはこの応用。

Motion CTは同じredirect ruleを使う。現行Wikiでは**motion throw後のRCJはstandard throwより5f早くJump可能**と整理されている。

### 9.4 Ice

Iceではredirect規則が異なる。backward / near-backwardを除いて入力方向へより直接redirectしやすく、angled Grounded CT後のJumpもredirect後方向を持つ。このため通常groundと同じRCJ setupをそのまま使わない。

---

## 10. Cap Bounce

[Wiki] <https://smo.wiki/Cap_bounce>

### 10.1 基本requirements / fully extended

[Wiki] <https://smo.wiki/Cap_bounce>

- midairでCappyへ接触し、**X/Yをhold**しているとCB。holdしていなければCappyがreturnする。
- Cappyは原則**fully extended**である必要があり、視覚的にCappyが大きくなる。
- wallへperpendicularから30°以内で当てると早期stopし、通常より早くbounce可能になる。

### 10.2 Exact hit-sensor geometry

[Wiki]

Marioがuprightな通常caseではCB判定に`Foot / Body / Head`の3 sphere sensorを使う。

| Sensor | radius | Mario feetからのcenter高さ |
|---|---:|---:|
| Foot | 40u | 40u |
| Body | 50u | 75u |
| Head | 40u | 110u |

Cappy側`Catch` centerはCappy originから **+20u**。

CB成立は次のいずれか。

1. `Body`または`Head`が、Cappy origin中心 **radius 100u sphere**とintersection。
2. `Foot` centerが`Catch` centerより上へ **<=70u**、かつ`Catch -> Foot` elevation angleが **>=20°**。

**GP Cap BounceはFoot/Catch conditionを満たす必要がある**。Body/Head条件で当たるとnormal CBになり、高さが低くなる。

> 2026-04 Discord debug forkで出た`Body <150 / Head <140`等のrough diagnosticは、このWiki geometryより優先しない。literal branchかderived diagnosticか未確認なのでhistorical/debug note扱い。

### 10.3 代表vertical / horizontal

- Normal CB: vY **24**、height **300u**、horizontal forward cap **24**、fully vectored total約**33.94**。
- Dive CB: vY **21**、height **231u**、forward cap **16**、fully vectored total約**22.63**。
- GP CB: vY **33.5**、height **390.5u**、forward cap **14**、fully vectored total約**19.80**。
- 2P CB: vY **25**、height **325u**、initial horizontal cap **24**。Dive中に2P JumpならDive CBになる。

### 10.3.1 Refresh flags

通常CB（およびcapture exit）で失うCB abilityと、WJで失うCB abilityは**別Boolean flag**。

- 通常CB/capture側: landing/ground movement、ledge、pole等でrefresh。buffered immediate Jumpではrefreshされない。Slope Vaultはfirst possible frameを避ければrefresh可能。GPからground接触直前last-frame Diveでもrefresh。
- WJ側flag: landing/ground movement/poleではresetされるが**ledgeではresetされない**。一方、trampoline/taxi/umbrella等のvery bouncy objectでresetされる。

### 10.4 偽シラネ（仮称）

[Discord 2024-06-21〜23]

**本質:** `Cap Throw -> 早期Ground Pound -> Cappyへ落下 -> Cap Bounce`。

通常、Cap Throw animation前半のreduced-gravity区間ではCappyへbounceできない。Cappyそのものが完全に非solidというより、Mario側のthrow state中にCBが許可されていないと説明された。そこでGround Poundへ早くtransitionすると、その制限を抜けてCappyへ早く接触できる。

- TTならCTから**3f後にGP可能**で特に強い。
- Xiivlerの後の要約は「通常より早くCappyへbounceするだけ」というもの。
- **Skewは必須ではない**。Moon等では単純に早CBとして使えるケースがある。
- Skewと組み合わせた2024-06-21の例では、near-perfect regular CB（max heightから1u以内）に対して**22f faster**、失う高さは約**10.1u**だけだった。
- 当時の命名候補: Quick Shirane / Early Shirane / GP Shirane / Xiivler Bounce / Xiivler Tech / Sprightly Shirane / new tech / xiiggleなど。定着しなかった。
- Xiivler自身は「ShiraneはDive上昇側でbounceするものという認識なので、これはShiraneではない」と説明。

[smo-related-help 2024-08 corroboration]

実用setupでは、**Cappyがthrow自体できないほどwall/targetへ近すぎてはいけない**一方、MarioはCappyへ早く落ちられる程度には近い必要がある。XiivlerはGPを「ASAPかその次frame」、その時点では**次frameの方がおそらく良い**と説明した。固定commandではなくgeometry依存の調整として扱う。

この資料では名称が見つかるまで**偽シラネ**と呼ぶ。

---

# III. 高度なMovement

## 11. Roll / Roll Boost / Sand Effect / Goldfire

[Wiki] <https://smo.wiki/Roll>

### 11.1 Crouch Roll

- Roll最初のframeではforward velocityをhorizontal扱いへ変換し、初速が **20未満なら20**。
- 次frameから **+10.5 u/fr vertical**が入る。
- gravity **1.5**。
- peak約42u / 7f。
- Roll Boost可能になるまで代表的に16f。

### 11.2 GP / SP Roll

- initial horizontal **30 u/fr**。
- boost windowはCrouch Rollより遅く、代表的に32f後。
- flat groundのRolling cap **35 u/fr**。
- flat decay **0.2%/fr**。
- ice decay **0.1%/fr**。
- flatでspeed <17程度になるとRoll終了。
- downhillでは現行Wiki上、加速度は **`0.02 * slopeAngle` u/fr²**、上限 **0.6 u/fr²**。ただしvery shallow slopeは挙動が異なる可能性が明記されている。
- uphillのexact deceleration式は現行Wikiでもunknown。joystickをslope方向へholdするとspeedをより保持できる。

### 11.3 Roll Boost floors

[Movement Data]

`s = Mario velocity along slope`

| Roll type | Initial / minimum |
|---|---:|
| GP/SP Roll | 30 |
| Crouch Roll | `max(s,20)` |
| Unboosted / mistimed | `max(s,20)` |
| Gray Boost (Movement Data名。現行WikiではWhite Roll Boost) | `max(s,23)` |
| Small Yellow | `max(s,26)` |
| Big Yellow motion | `max(s,29)` |

Unboosted以降の一般ground capは35（特殊slope transition等は別扱い）。

### 11.4 Roll 1f目の特殊性

[Discord観測 2025-11-30]

Xiivlerの重要観測:

- **全Rollにuniqueな最初の1fがある**。
- horizontal boostはそのframeに適用されるが、vertical boostはまだ入らない。
- slope上のRoll boost / Sand Effectはこの1f目で通常式と大きく違う。
- Bowser’sの一例: frame1 total **38.735 u/fr**、direction **26.55° downward**。frame2でもtotal38.735のままhorizontal化し、そこから**10.5 vertical**が入る。
- fixed 30° slopeでもXiivlerは当時exact first-frame roll-boost equationを特定できなかった。

### 11.5 Slope中のRoll tilt interpolation

[Discord観測]

Rollで新しいslopeへlandしてもMario rotationは即surfaceへsnapしない。観測modelでは、**毎frame surfaceとの差の約15%だけ近づく**。

30° slopeなら1f目のtiltは約4.5°。これはRCC/Slope Skew理解に重要。

### 11.6 Consecutive Roll restartのdecomp model

[Discord + decomp / MonsterDruide1 2025-12-11]

古い簡易式 `sqrt(26² + ((prev speed)*sin(slope))²)`（Big Boostなら29²）は一般式ではない。後の`restartRolling` decompでは少なくともconsecutive-roll restart coreが具体化した。

`charged`と何回目のconsecutive rollかで`multiplier`を決める:

- not charged: `0`
- charged + first consecutive roll: `1`
- charged + second consecutive roll: `2`
- charged + third consecutive roll **かつ motion-triggered**: `3`

その後:

```text
speedStart = SlopeRollingSpeedStart
maxAdd    = SlopeRollingReStartMaxAdd
accel     = SlopeRollingReStartAccel

sMax = max(speedH, speedStart + multiplier * maxAdd)
newSpeedH = clamp(speedH + multiplier * accel,
                  speedStart,
                  sMax)
```

さらに`frontH`（`calcGroundNormalExceptJustLandOrGravityDir`に対してhorizontal化したfront）方向の現velocityと`newSpeedH`を比較し、不足分をその方向へ加える。

重要なのは、**この式だけがSlope Roll全体ではない**こと。ground判定、surface normal、`PlayerActionSlopeSlideControl`、first-roll frame、landing時のtilt interpolation等が別に作用する。旧簡易式は本文のcurrent formulaとして使わない。

### 11.7 Sand Effect / Grounded QT-like Roll

急slope上では一見「Sand Effect」「grounded QT」のような大speed Rollが出る。surface angle、first-frame roll処理、tilt state、boost tierが絡む。Intralは18.9 speed程度から、roll angleがexact90°でなくてもfull roll speedへ達した例を報告したが、**sand/slope context固有**で通常QT Roll一般則にしない。

### 11.8 Goldfire

[Wiki] <https://smo.wiki/Roll>

**Goldfire**は、Marioがmidair Rolling中に**Rollからstand-upしながらlanding**したとき、slopeにparallelなvelocityをvertical component込みで保持する技。

- downward slopeならvertical componentをslope方向speedへ持ち込み、通常landingより速くなる。
- flat groundでも有用で、Fallingの30 u/fr capとgrounded Rollingの35 u/fr capの両方を避け、高speedをそのまま保持できる。

**Goldfire Detach / Double Goldfire**等はDiscord研究で応用例があるが、統一した現行mechanic名・一般条件はまだ整理中。歴史的motion input cooldown値を現行仕様へ混ぜない。

### 11.9 Roll steering / ledge / exit

[Wiki]

- Roll steering: sideways velocity additionは **`0.4 * stickRadius * sin(velocityAngle - stickAngle)` u/fr**。iceでは最大0.6。Velocity Angle変化へFacingが追従し、最大約 **5°/fr**。
- backward stickをholdしてもRoll自体のslowdownは発生しない。
- ledgeを出るとvY **-7 u/fr**を1または2f保持し、その後gravity **-1.5 u/fr²**。直前frameにfeet centerがまだledge上なら2f、より外なら1f。RC可能な最後のframeもこの区間に対応。
- Crouch releaseでRoll stand-up。stand-upは10fで、その間rotate / Jump / CT不可。speed decayはRoll同様0.2%/fr、into-ground velocityは7ではなく3。
- stand-up開始可能まで: GP/SP Roll **33f**、Crouch Roll **47f**、Roll Boost **46f**。
- flatでforward speed <17ならRollからCrouchへ戻る。
- Roll Boostは**button inputと同frame**に発生する珍しいaction。
- Motion Roll Boostはfailed boostにならず、Large Yellow（29 floor）はmotionでのみ取得。
- subsequent boost最短intervalは15fだが、flatではairtimeの都合で通常16〜17f。15fはupward slope等で可能。
- speedがboost floorより高い場合、perfect timingでもboost開始時に**1f分のforward decay**を受ける。flatでLarge Yellow floor 29より速いなら、その開始frameに0.2% decay。

### 11.10 Flat-ground TAS strategy

[Wiki] <https://smo.wiki/Roll>

- straight flatではPerfect SP RollはCrouch Rollより通常**1〜2fだけ速い**。setup costを含めるとCrouch Rollで十分な場面が多い。
- RunningからCrouch Rollへ入るなら、Mario speedが約 **36.84 u/fr**の時にCrouchするとlanding時ほぼ35となり、grounded Roll cap 35を無駄なく使える（ledgeへRoll offする場合は例外）。
- boostを遅らせてRoll durationを伸ばす必要があるならLarge Yellow後を優先。>29なら原則**最後のboost後だけ**遅らせる方がextra speed保持時間が長い。

## 12. Roll Cancel / IRC / RCJ / RCV / Motion RC

### 12.1 RC

[Wiki] <https://smo.wiki/Roll_cancel>

RollをGrounded Cap Throwへcancelする。mechanicとしては:

`Roll momentum + Grounded CT redirect + action transition`

として理解する。実行は**X/Yを押し、その直後にA/B**（同時押しも可）。1PではCT側をわずかにbufferできるが、**2PではCTをbufferできないため2 inputを同時に入れる必要がある**。

### 12.2 IRC

GP/SP Roll開始直後など、Rollへ入ったほぼ直後にRCするsetup。Roll開始初速とGrounded CT redirectを使う。

### 12.3 Edge RC / RCV

RCVという語はcommunityでEdge RC全般へ広く使われることがあるが、本来は**vectored Edge RC**。用語集ではこの意味を優先する。

RCVの核心:

1. Roll momentumを持つ。
2. ledge/ground境界でGrounded CT redirect。
3. FacingとVelocityを大きく分離。
4. airに出た後Vectoringでsideways speedを積む。

### 12.4 RCJ

RC後すぐJump。Grounded CTがFacingを変えても、Jumpが元momentum方向を保つ性質を利用。

### 12.5 Motion RC

[Wiki] <https://smo.wiki/Roll_cancel>

Motion ThrowもGrounded CT redirect ruleを使い、redirect physics自体はstandard RCと同じ。motion inputには**small input delay**があるため、A/Bより少し早めにmotionを入れる必要がある。2PではCT buffer不可とmotionのtiming不精度が重なり難しい。

- **Motion RCJはstandard RCJより5f早くJump可能**。
- **UTRC**はCappyが周囲objectへ不要interactionするのを避けたい時に有用。
- Movement Dataのgrounded motion throwではJump/GP可能が8fで、standard Singleより短い。

### 12.6 Long-fallでのoptimal RC

[Movement Data]

GP Roll後、falling distanceによってoptimal CT typeが変わる。

| Falling distance | optimal distance RC |
|---|---|
| [0,270) | varies |
| [270,2988) | Spinthrow RC |
| [2988,5326] | TT / STの間でvaries |
| [5326,5858) | varies |
| [5858,6558) | MCCT vs Up/Down RC |
| >6558 | Motion Control RC |

追加:

- **>=8238u fall**: GP Roll MCCT RCの方がTJよりdistanceを得る。
- **>=33069u fall**: Speedflipがoptimal。
- ~9000u fall（Bruncheon級）ではMCCT RCがSingle RCより約**72u**遠い。
- RC -> SpinpoundならCappyをMario forward velocityから **81°**へthrowするのがoptimalとMovement Dataに記載。

---

## 13. Quickturn Roll

[Wiki] <https://smo.wiki/Quickturn_roll>

### 13.1 原理

[Wiki] <https://smo.wiki/Quickturn_roll>

Quickturn Roll（= **sideways crouch roll**）の定義は、**Facingとhorizontal Velocityがずれた状態でCrouch -> Roll**すること。名前に反して**Quickturn actionそのものとは直接関係しない**。

Roll開始時、Facing方向forward componentが20未満なら20へbumpされ、Facingにperpendicularな既存velocityは維持される。そのため最大gainはFacingとVelocityが約90°のとき。

ただしRollまでに最低1f Crouch decayを受ける。

- normal: forward **-5%**、sideways **-7%**。
- ice: forward **-1.5%**、sideways **-2.5%**。
- non-iceでstick non-neutralならsideways velocityはforwardの半分へhard capされやすいので、通常はCrouch frameで**neutral**が必要。

### 13.2 代表setup

Moving PivotはlandでFacing/Velocity separationを安全に作る**代表的setupの一つ**であり、QT Rollの必須条件ではない。Ice、Edge CT landing、falling等からも作れる。

Moving Pivot例:

1. high speedでlanding。
2. Moving Pivot条件を満たし、entryで **1.4 u/fr** loss。
3. Velocityを保ったままFacingをdesired angleへ回す。
4. Crouchをneutralで入れる。
5. 即Roll。

Current Wiki example:

- max-speed Single Jump 24 -> Pivot entry 1.4 loss = **22.6** sideways。
- Crouch sideways 7% decay -> 約 **21.0**。
- Rollでnew forward componentが20へbump。
- totalはjust over **29 u/fr**、元Velocityから約44°redirect。
- RCV landing **30 u/fr** -> Pivot loss後からQT Rollすると最大約 **33.3 u/fr**の例。

### 13.3 近似式

normal ground / neutral前提のderived approximationとして:

`V_roll ≈ sqrt(max(20, 0.95 V cosθ)^2 + (0.93 V sinθ)^2)`

のようなモデルを使ってきた。これは「Crouch/transitionのcomponent lossを近似」したものなので、surface/ice/first-frame slope処理へそのまま適用しない。

### 13.4 TurnPoint visualizer note

[Discord 2025-10-19]

XiivlerのQT Roll Desmos: <https://www.desmos.com/geometry/jp921xkloz>

Visualizerの「velocity before Mario crouches」は**TurnPoint中のvelocity**を意味し、Moving Pivotに入る際の**1.4 u/frを手動で引く**必要があるという説明があった。Iceでは定数が違うため、1.4を全surfaceへ普遍化しない。

---

## 14. RCB / Shirane Bounce

### 14.1 Roll Cancel Bounce

[Wiki] <https://smo.wiki/Roll_cancel_bounce>

RC -> immediate Jump -> CB。Diveを挟まずCappyへ入るため、RC speedを保ちやすい。

典型:

- rolling directionから約45°へRC。
- same stick angleでimmediate Jump。
- Jumpは長holdせずtapし、Cappyをovershootしない。
- MarioがCappyへcontactする時点でX/YをholdしてCBを取得。

### 14.2 Shirane Bounce

[Wiki] <https://smo.wiki/Shirane_bounce>

- wall/ceilingなどへCappyを止める。
- MarioがFall/DiveでCappyへ入りCB。
- そのままWJへ。

GPJ/SPから高さを作るsetupが代表的。MoonではDiveせずfallしてCBへ入る方が高いケースがある。

**偽シラネとは別**。Shiraneはwall等でCappyを早期stopさせること自体が重要で、偽シラネはCT animationをGPで抜けて「早くbounce可能なMario stateへ移る」側が本質。

---

## 15. Slope Movement / Jumpfire / Divefire

### 15.1 slopeでは速度とrotationを分ける

Slope上では:

- internal velocity
- surface tangent direction
- Mario pitch/roll（slope skew）
- action transition frame

を別々に見る。単純に「verticalがhorizontalへ全部変換」としない。

### 15.2 Jumpfire

[Discord研究 2025-11-26〜30]

**条件の中心:** Marioがまだ**positive vertical velocity**を持っている状態でslopeへlanding/contactする。

Placidの説明では「vertical speedがslopeによってhorizontal speedへ変換される」。XiivlerはGoldfire/Jumpfire geometryを**slopeへのorthogonal projection**としてvisualizeした。

Visualizer: <https://www.desmos.com/geometry/ylevwozz2a>

重要な訂正:

- 「jump後の次frameにlanding必須」ではない。
- positive vYのまま後のframeにslopeへ当たっても成立し得る。ただしvYが減っているのでboostも小さくなる。
- shallow positive slopeでも理論上可能だが、collision geometry上upward中に当たりにくくboostも小さい。
- jumpをslope上から開始する必要はなく、slopeへ到達する時点のvYが重要。

### 15.3 variants / Discord shorthand

Discord logでは `SJF / DJF / TJF / CRJF / RCJF` 等の略号が使われるほか、Vaultfire / Divefireが区別される。**これらの略号の正式な展開形は手元Wiki abbreviation listにないため、この資料では推測して固定しない**。名称が確認できるまではraw Discord labelとして扱う。

- Vaultfire / Vault cancel系
- Divefire
- `SJF / DJF / TJF / CRJF / RCJF`（raw labels）

### 15.4 観測speed（setup-specific）

Intralの一連のtest:

- SJF **39.1**
- DJF **41.2**
- TJF **46.2**
- Vault Cancel **52.3**
- CRJF **42.5**
- RCJF **35.3**

これらは**そのsetupの結果**であり、actionの固定maxではない。

### 15.5 35.3°説は一般則ではない

Placidが初期に「35.3°がmax slopeかも」と推測したが、後にpositive-vY contactという一般化へ進んだため、35.3°をuniversal optimumとして使わない。

### 15.6 Jumpfire -> QT Roll

可能。Intralは一部setupでSPRCに近いQT speedを得た。ただしTurnPoint lossやpositionのため、常に速いわけではない。

### 15.7 RF Jumpfire等

Rocket Flower中はforward speedを保持しやすいが、あるtestではslope上を飛び越してJF成立しなかった。一般可否は未確定。「buffer jump + jumpfire」「perfect jumpfire」の完全条件も未整理。

---

## 16. Water Movement

数値基準: `Odyssey Movement Data v2.xlsx / Water Motion`

### 16.1 Surface Cap Throw

- horizontal soft cap **13**。
- accel **0.25**。
- decay **2.5%/fr**。
- effect 46f。
- land同様のframe数後にJump可能。
- underwater Double/Triple Throwは不可だが、throw chainのcountには入る。
- water landing後 **9f**で可能。

### 16.2 Surface Swimming

- soft cap **9**。
- accel0.25。
- decay2.5%/fr。

Neutralでsurface swimから離れるとFalling from Surface Swimmingへ。

### 16.3 Swimming (A/B)

- horizontal soft cap **7.5**。
- accel0.25。
- decay2.5%/fr。
- vY max7.5 / min-6.5。
- A/Bでupward accel **0.6 u/fr²を10f**、その後gravity0.25。
- stateは35f。
- **最大上昇ならA/Bを10fごとに押せばよい**。
- CT時vY **4.5 + accel**。
- NPC Bounce vY8。
- CTはSwimmingのvYへ**1fだけ**影響し、motion全体を変えるわけではない。
- Motion Throw後 **8f**でGP、button Single Throw後 **13f**。
- underwaterではDouble/Triple Throw不可。

### 16.4 Swim Falling

- soft cap6.5。
- accel0.25。
- decay2.5%。
- min vY -6.5。
- CT: vY4.25、max fallingなら3.25。
- gravity0.25。

### 16.5 Underwater Walking

- soft cap6.5。
- accel0.125。
- decay2.5%。
- vY0、gravity1。
- Cappyへbounce不可。
- A/BでSwimmingへ抜けるとhorizontal accel開始が1f遅れる。

### 16.6 Underwater GP / GPJ

Ground Pound:

- horizontal0。
- vY0を30f。
- その後-26.5を25f。
- 55f後から0.875 u/fr² decel。
- air GP/SP中にwaterへ入る場合、-26.5区間は24f。

GPJ:

- horizontal initial0 / cap3 / accel0.25。
- initial vY **26.26**。
- vertical 2% decay後、gravity0.2。
- waterから出るframeで+7 verticalが入り、その後normal gravity（結果として直前frame比+5.5の例）。

### 16.7 Underwater CB

- horizontal7.5。
- accel0.25 / decay2.5%。
- first vY11。
- 次10f vY7.5。
- その後gravity0.25。
- 36f。

### 16.7.1 Surface-water Dive Cap Bounce

[Discord観測 / Xiivler 2026-08-15]

通常、Dive speed **20 u/fr**からDive Cap Bounceへ入るとhorizontal speedは **16 u/fr**へ下がる。しかし**water surface上でCap Bounceした場合、この16 cap/reductionが発生せず20 u/frを保持**する例が確認された。

これは`Underwater CB`の7.5 soft-cap movementと同じ説明ではない。Lake KFR等のsurface-water routeで使われるspecial interactionとして分ける。

### 16.8 Quick Swim

`ZL + Y`

- initial horizontal **15**。
- 最初15f accelerationなし。
- その後 -0.111 u/fr²相当で10まで、-0.167で5まで。
- sideways accel0.125（speed<10で0）。
- speed10に達するとGP/CT/A/Bでbreak可能。

### 16.9 Power Swim

`A/B + ZL + Y` near surface。

- initial horizontal **20**。
- vertical initial7.5。
- 通常horizontal decay2.5%だが、Marioがwater surfaceより上にいるframeはdecayが適用されず、数f20を保持できる。
- 実質「surface直上でDive入力がwaterに食われる」movement。

[Discord Mar18] Placid/Xiivler系の研究でもPower Swimがsurface-water移動、cap-return setupに強いとされた。

### 16.10 Falling / Rolling into Water

- horizontal soft cap0、decay5%。
- initial vY -13.65、vertical 9% decay。
- low falling speed（roughly <15）では-6.5へcapされる。

### 16.11 Regular Dive into Water

- horizontal soft cap7.5、decay3%。
- initial vY -13.8、ascent max10。
- 8% decayを10f。
- ascentは0.6 u/fr²。
- decayからascentまでの中間式はsheetでもunknown。
- neutralなら上昇せずSwim Fallingへ遷移可能。

### 16.12 Long-Fall Water Dive

- horizontal soft cap7.5、decay3%。
- initial vY **-14.805**、ascent max3。
- 1.3% decayを63f。
- ascent0.5 u/fr²。
- waterより**1500u以上高い**場所から多くのJump stateで入るとautomatic。
- **Falling / Roll Vector / RCVはauto triggerしない**。
- 同じ高さからmanual Diveすれば同effect。

[Discord Mar18] forced diveはvisualだけでなくfunctionalで、通常より速く沈み、場合によってGP into waterの代替になる。

### 16.13 Water surfaceからJump

- waterへsideから入るとvYは7.5〜-6.5へcap。
- surface付近なら入水後 **9f**でnormal Jump（CRJも可能）。
- max horizontal speedを保つなら入水後Jumpまでneutral。
- direction stickをholdするとJumpが**1f遅れる**。

### 16.14 underwater turn

sharp turn angular velocity **7.5**。Underwater Walkingでは **5.625**。

### 16.15 discarded capture-direction hypothesis

[棄却 2026-03-19]

Xiivlerは一度、capture中にheld directionがslide speedへ影響する可能性を疑ったが、同script再実行で再現せず。Placidもpixelated→glowが両方33fで、fork側のbob等が原因らしいと確認。**capture slide direction controlとして使わない**。

---

## 16A. 2D Area Movement

### 16A.1 Source status / scope

2D一般movementの数値モデルは、2026-08時点のcurrent SMO Wikiには専用mechanic pageとしてまとまっていない。そのため**horizontal acceleration / crouch boost / aerial recoveryはDiscord実験を基準**とし、Wikiは2D stateが必要なcollectibleや特殊2D levelの確認に使う。`Odyssey Movement Data v2.xlsx / Extra stuff`には2D Jump/Hoverのraw rowがあるがheader対応が失われているため、意味を推測して列名を割り当てない。

### 16A.2 Internal state / collision

[Discord + decomp / tetra, MonsterDruide1]

2026-07の`RunHakoniwa2D3D`確認では、上位Nerveとして **`Run2D` / `Run3D` / `GroundSpin`** が挙げられている。Xiivlerが`Pivot`/`Brake`等を尋ねた際、tetraはそれらは`PlayerStateRunHakoniwa`側で、`Run3D`実行は`PlayerStateRunHakoniwa2D3D::exeRun3D`に対応すると説明した。したがって、3D側の細かなRun substate名をそのまま2D Nerve一覧だと解釈しない。

Collision側には通常形状とは別に少なくとも:

- `mShapeKeeper2DNormal`
- `mShapeKeeper2DMini`

が存在し、後のcode discussionでも`changeCollision2DNormal()` / `changeCollision2DMini()`が確認されている。**2Dは単にZ移動をlockした通常Mario collisionではなく、専用collision shape pathを持つ**。

### 16A.3 Ground horizontal acceleration

[Discord観測 / Xiivler・PlacidMink 2024-08-02〜03]

**full stick + Y hold**を前提に、Xiivlerの後期summaryは:

| 2D ground speed | acceleration / cap |
|---|---:|
| `<10 u/fr` | **+0.667 u/fr²** |
| `10〜17 u/fr` | **+0.233 u/fr²** |
| maximum | **17 u/fr** |

初期測定のPlacidMinkは0.666 / 0.233と報告しており、0.666と0.667の差は測定/丸め表記として扱う。TAS referenceではXiivlerの後期summary **0.667**を使う。

### 16A.4 Aerial acceleration / recovery

[Discord観測]

通常airborne accelerationは **0.5 u/fr²**。ただし「air中もそのまま17まで加速できる」という意味ではない。

- 通常、midairで10 u/frを越えて新規加速することはない。
- **Jump開始時が>10 u/frで、そのJump中にwall/block等で減速した場合**は、Jump開始時に持っていたspeedへ向かって0.5 u/fr²でrecoverでき、10を越えて戻れる。
- このrecoveryはgroundの10〜17帯0.233より速いので、意図的にairtimeを利用するoptimizationがあり得る。
- **Hoverは別Jumpとして扱われる**ため、前Jumpのrecovery targetをそのまま引き継がない。
- **2D Moon grabはvelocityをresetするが**、high-speed Jumpからmoonへ入った場合、grab後に元の高speedへ向かって速くrecoverする観測がある。

一般方針は「通常はgrounded時間を最大化、pre-jump high speed recoveryを意図的に使える時だけairtimeを利用」。

### 16A.5 2D Crouch boost / coyote cancel

[Discord観測 / Xiivler 2024-08-03]

2D ground Crouchは通常ground accelerationを**同frameで受けず**、代わりにspeedへ倍率処理が入る。

| condition | Crouch 1f目 |
|---|---:|
| grounded, speed `<=14` | **×1.14** |
| grounded, speed `>14` | **×0.95** |
| subsequent crouch frames | **×0.95 / fr** |
| coyote, speed `<=14` | **×1.20** |
| coyote, speed `>14` | **speed unchanged** |

Coyote中にCrouchすると、どちらのspeed帯でも**coyote自体をcancel**する。

重要なTAS例は **10 -> 11.4 u/fr**。ただし1f crouchを連打すれば常に速いわけではなく、Crouch frameは通常の+0.667/+0.233 accelerationをoverrideする。計画した最後のboost前に14を越えないよう**stick radiusを落として調整**したscript例もある。

### 16A.6 Fast turnaround / visual timing

[Discord観測 / PlacidMink 2024-08-02]

2DではCrouch入力frameに**反対方向へturn**するsetupが確認され、turnがCrouch animation表示より先に成立し、さらにMarioが見た目上crouchする前にJumpへ入れた例がある。これは「animation表示frame = state changeの最速frame」とみなさないための重要例。

またFacingと移動方向が逆のままlandすると、Marioを反転させるためspeedがわずかに落ちる観測がある。exact減衰式は未整理。

### 16A.7 Hover / block interaction

[Discord観測 / 未確定]

Hover中にblock breakへ入ると「fallが遅くなる」例があり、sknollは記憶ベースで**約2f slower**と述べた。定量再測定・code確認が無いため、routingで使う場合はsetup固有の実測を取る。

### 16A.8 Movement Data raw vertical rows

[Movement Data / column semantics unresolved]

`Extra stuff` sheetには:

- `2D Jump (put on separate 2D page)`: `196, 407.5, 23.5, 1.5, 16`, note `Stationary Jump`
- `2D Hover`: `90, N/A, 18, 2, 9`, note `Higher gravity only active while going up from the hover`

がある。ただしこのsheetには対応headerが無いため、**196=height等と推測して本文の確定値へ割り当てない**。元schemaまたはcodeを確認できるまでraw referenceのまま保持する。

### 16A.9 Wikiで確認できる2D-specific facts

[Wiki]

- **2D Moon**: 8-bit MoonはMarioが**2D state中でないとcollection不可**。通常MarioでOOBから触れても取れない。全 **28枚**。<https://smo.wiki/2D_moon>
- **8-Bit Galaxy (`Galaxy2DExStage`)**: 2D sectionとしては珍しく**planetary gravity**を使う。外周でalternating WJして上へ登る例、upper-right cornerの2D seam-clip analogue等がある。これは特殊levelであり通常2D physicsへ一般化しない。<https://smo.wiki/8-Bit_Galaxy>
- **Flooding Pipeway**: normally invisible barrierで2D planeへlockされるが、water中をleft/right端まで泳ぐとbarrier外へ抜けられる。外側でforward/backへ行き過ぎるとwaterから外れdeath areaへ落ちる。<https://smo.wiki/Flooding_Pipeway_(level)>

### 16A.10 2D exit / ICRC

[Discord実践知 / 要再検証]

2024-10のstrategy-routingでは、instant-return contextでも**2D section退出時はICRCできない**という実践知が出ているが、発言自体が`to my knowledge`で、その場でも理由は未確定。Uncaptureと同列に挙げられたものの、current CRC code/Wikiで2D exit専用branchまで確認できていないため、**「2D exitはICRC不可」を確定仕様として一般化しない**。

### 16A.11 TAS optimization summary

1. 通常はgroundedを長くし、`<10:+0.667`, `10〜17:+0.233`, cap17を使う。
2. speed <=14で1f Crouchを使うと×1.14。coyoteなら×1.20だがcoyoteを終了させる。
3. Crouch spamはnormal accelerationを失うため、各frame比較で決める。
4. >10でJump開始後に減速する区間があるなら、0.5 u/fr² aerial recoveryを利用できる。
5. Hoverはrecovery chainをresetする別Jumpとして扱う。
6. 2D-specific planetary gravity / plane escape / 2D RCC等はlevel固有で、通常2D horizontal modelと混ぜない。

---

# IV. Glitch / Collision / Skew

## 17. Classic Skew

[Wiki] <https://smo.wiki/Skew>

### 17.1 定義

Classic Skewは単なるMario modelの傾きではなく、**gameが追跡するMario positionがmodelに対してずれ、hit sensor群がその新しいpoint周囲へrotationする**現象として扱う。

Backflip / Sideflip / TJ / Vault / 2P CB / Roll / Pole Jump / Dive landing後のledge run-off等から作れる。upside-down / sideways状態でCTすると、tracked positionがfeet側へ移るような挙動がvertical upwarp等に使われる。

### 17.2 Skewの位置補正とrotation decay

[Discord観測 2025-12-07]

Xiivler:

- Skew first frameに追加height / displacementがある。
- position skew boostは**original amountの約1/10ずつlinearに減る**ように見える。
- decrementはfirst frameから適用。例: 90u boost -> next 80u。
- 最初「currentの1/9」と表現したが、後に「1/10 of originalの方が正しい」と訂正。
- visual/rotation errorは**残り差の約10%/frを戻す**、つまり `error_next≈0.9*error_current` のexponential-like。
- horizontal displacementにも同様の傾向。

位置補正のlinear-like decayとvisual rotationのexponential decayは別処理らしいという観測。

[棄却] 120° skewの一例から「total skewがほぼ160u」としたrough ruleは、大角度で合わず撤回された。

### 17.3 2P Skew

2PではCappyを独立操作できるため、Skewで得た高さをCBへ繋いで保持しやすい。2024当時Placidは「2Pではほぼ毎vertical jumpでSkewを使う」と表現した。1Pではtransition制約のため用途が限定され、偽シラネのような早CBが1P活用を増やした。

### 17.4 Roll SkewのCT方向は未解明

[smo-related-help + strategy-routing / 2024-06〜08 / 後続一般式未発見]

- `LJ skew`と呼ばれるsetupでも、Relaxmasの整理では**skew sourceはRoll animation中のupside-down姿勢**で、LJの役割はその状態からCap Throwを可能にすること。ここでは`Roll Skew`と呼ぶ方がmechanic的に明確。
- Placidの実用指示では、CT方向を効かせるため**Cap Throw frameの次frameまで同方向stickをhold**する必要があるsetupがある。
- それでもRoll Skew中のCT方向決定は2024時点で不明で、random-looking stick sequenceを試して成立させた例がある。
- 更新版6-channel logsの後続を検索した範囲でも、一般的な決定式・decomp解説は見つからなかった。

したがって「roll skew CTはheld stick方向へ必ず向く」とは書かない。再現scriptがある場合はstick history全体を保存する。

---

## 18. Slope Skewという広い研究用語

[Discord研究 2026-07]

後期Discordでは`skew`がClassic Skewより広く、**yawを除いたMarioのpitch/roll、つまりverticalからのrotation**を指すことがある。この資料では混同を避けるため:

- **Classic Skew**: Wikiのtracked-position / hit-sensor phenomenon。
- **Slope Skew / tilt state**: slopeによって持つpitch/rollと、そのinterpolation/snap。

と書き分ける。

後期観測:

- airborneではslope skewを保持し続けず、`(0,y,0)`=uprightへinterpolate。
- walking/runningでもslope skewを得られる。
- Rollはsurfaceへgradual interpolate。
- GPはsurfaceが持つskewを大きく取り込むのに役立つ。
- Spinpound landingで一気にfull slope skewを得る場合があるがexact mechanism不明。
- Spinningはuprightへ非常に速く戻すらしく、Rollより速い。
- slope landing直後のSpindrillではspindrill skewが残る例。
- Spinthrow clipではSpinでupright -> CTでdownward slopeへsnap、というskew changeでwallへ入ると説明された。

---

## 19. RCC

[Wiki] <https://smo.wiki/Roll_cancel_clip>

### 19.1 現行基本model

1. Roll等でsurface Aのtilt/stateを持つ。
2. 別surface Bへground contact。
3. Grounded CT / RCでMario tiltがBへ**即snap**。
4. sudden skew / sensor geometry changeが発生。
5. wallとの位置・speed・angleが十分ならwallを通過。

RCという名前だが、原理上**任意のGrounded CTでも成立し得る**。

Convexなsurface transitionが重要そうで、Bがflat / nearly flat / downwardなど大きいsnapを作る形が使われる。

### 19.2 speed tunnelingだけではない

[Discord June13–15 2026]

PlacidがLake outfitのRTA vs TASを比較:

- pre-roll x/zを0.001、angleを0.01程度まで合わせてもTASは失敗。
- successful RTAではgrounded pound animation中にslopeを少しslideしてからRoll。
- TASはslideせず。
- Spinpound inputを変えslideを再現すると、positionが数tenthsずれていても最初の有力attemptでclip。

つまりposition / yaw / speedだけでなく、**preexisting slope skew / rotation state**が必要。

IntralはIcicle Clipをslow rollでも成功させ、pure high-speed tunneling説を弱めた。

### 19.3 後期RCC model

- Rollはslope skewを保持/gradual transition。
- RCはnew surfaceへinstant snap。
- wall近くでpitch/rollが急変し、effective geometry / sensorがwall内部へ移る。
- Intral: RCCは「moon clipの小型版」「roll cancelがmoon grabのように働く」と表現。

### 19.4 airborne 1f requirementは棄却

[棄却]

一時「1f airborne -> 次framegrounded」がRCC条件ではと疑われたが、完全grounded成功例が出て否定。**RCC成立条件へ入れない**。

### 19.5 setup-specific numerical examples

- Icicle: 約**16° Euler snap**でも成功例。
- 別test: **12.66 skew + 27.42 speed -> 40.08u into wall**。perfectly flushなら37u必要だったというgeometry-specific結果。
- FMC: 一geometryでwall throughにroughly50〜53u。
- Uproot Dram RCC: positionにより36〜43u程度。

これらは**universal thresholdではない**。required skewはwall distance / velocity direction / yaw / collision shapeに依存。

### 19.6 Version

RCCは1.0/1.1より**1.2+でprecise**になったとWikiに整理されている。June researchの多くは1.0中心で、1.2で何のconstant/branchが変わったかは未解明。

---

## 20. Surface Clip / Rocket Flower Clip / DSWC / Seam / Ledge / Corner

### 20.1 まとめて一mechanismにしない

2026-07のPlacid/Intral議論では、RCC・Rocket Flower clip・Surface ClipなどをSlope Skewの広い観点で関連付けつつも、**speedが効く理由は同じではない**と整理された。

- RCC / Rocket Flower clip: speedが高いほど**必要skewが少なくて済む**。
- Surface Clip: speedは、別のsteeper surfaceで得たskewを目的surfaceまで持ち込むことを可能にするなど別の役割。Surface Clip自体がstrict high-speed requirementというわけではない。

### 20.2 Surface Clip — current Wiki model

[Wiki] <https://smo.wiki/Surface_clip>

Surface Clipは**waterとlandがwallに隣接する地点**で行うclip。典型は高speedでwallへCTしつつ同時にwaterへ入り、RCを使うことが多い。ただし**walkingだけで成立するlocationもある**。

見た目のinput motionはRCCに似るが、current Wikiではunderlying mechanismを別物として扱い、**swimming stateへのtransitionに起因するように見える**と整理している。RCCと違い、**全game versionでdifficultyは同じ**。したがって「speed-assisted RCCの一種」とは定義しない。

### 20.3 Seam / Ledge / Corner

Seam clip familyをRCCと同じにしない。

- convex seam
- horizontal seam / ledge clip
- vertical seam / corner clip

等、collision geometry固有のmechanismがある。単純な「collision meshにgapがある」だけで全てを説明しない。

### 20.4 Cap Throw Clip

[Wiki] <https://smo.wiki/Cap_throw_clip>

slanted surfaceとwallの境界でCTしclipするfamily。**<=1.1**で可能、1.2+ではpatchされた。よりpreciseなRCCとみなす説もあるが、完全同一mechanismは未確定。

### 20.5 DSWC

[Discord用語 / **展開形要確認**]

2026-07 logでは`DSWC`という略号がMetro outfit clip OOB等のthin-wall系clipについて使われ、Intralは「wallがthinだからDSWC」と説明している。別のWall Slide現象とは分けて議論されている。

ただし**手元のSMO Wiki abbreviation listにも、このDiscord断片にも`DSWC`の正式な展開形は書かれていない**。したがって「double-sided wall clip」等と推測して定義しない。正式名称が分かるまで`DSWC`のまま保持する。

## 21. Upwarp

### 21.1 Movement Data基準表

Condition: **Dive / horizontal 20 u/fr**。

| Rotation relative ledge | vY=0 max upwarp | vY=2 max upwarp |
|---:|---:|---:|
| 0° | 40 | 40 |
| 5° | 40 | 39.676 |
| 10° | 40 | 38.497 |
| 15° | 38.685 | 36.685 |
| 20° | 36.409 | 34.409 |
| 25° | 33.831 | 31.831 |
| 30° | 31.088 | 29.088 |
| 35° | 28.292 | 26.292 |
| 40° | 25.529 | 23.529 |
| 45° | 22.869 | 20.869 |

Movement Dataの注記: upwarp frameのvertical velocity changeは、**そのframeのMario vY + listed upwarp amount**として扱う。

### 21.2 high downward velocityの特殊test

[Discord観測 2025-12-22 / geometry-specific]

Xiivlerのledge test:

- vY -28: 17.45u awayから**43.58 upwarp**、-28 frameで近ければ**48.22**。
- -26: 18.3u awayから42.2。
- -24: 19.2u awayから40.95。
- -22: 通常distanceではnormal、4.4u awayで44。

「|vY| > horizontalだと特殊big upwarpかも」という仮説が出たが一般式未確定。route optimizationではbig upwarpを狙って減速するより、速いまま1f早くlandする方が速い場合が多い。

---

## 22. 2P Cappy / CRC

[Wiki] <https://smo.wiki/Cappy_return_cancel>

### 22.1 CRCの概念

CappyがMario頭へteleport returnする処理をcancelし、2P Cappyを別位置へ残す/teleportさせるglitch。

- normal/timed CRC
- ICRC (Instant CRC)
- OCRC
- SCRC / Sloped CRC

等。

### 22.2 Return teleport causes / timing

[Wiki]

**Manual return**

- obstructionにstuck: return開始後roughly **0.75 s**でteleport attempt。
- unstuckだがtoo far: **3 s**。
- too-far standard CRCではcancel windowはreturn開始から **180〜184f**の5f。
- standard timed CRC後はCappyが**flight mode**へ戻る。

**Automatic return / ICRC**

- Story Moon、boss start、same-stage loading transition等のforced head returnをcancel。
- windowは**1f**。
- ICRC後は通常**return mode**。ただしshake inputでcancelした場合はflight modeになる。
- OCRCはCheckpoint warp後、Cappyが一瞬Odyssey近くへinitialiseされた後のforced returnを使う特殊ICRC。

### 22.3 Mario側action requirement

return teleportをcancelする瞬間、MarioはCappyを頭へ戻すanimationを許さないactionにいる必要があり、capture中は不可。WikiではCrouch / Roll / Dive / Backflip / Sideflip / Spin Jump / Bonk / Wall Slide / slope slide / ledge states / pole states / damage / scooter / Jaxi等、多数のactionが列挙されている。通常はCrouchが最も扱いやすい。

### 22.4 Cancel input

- **A/B (Cappy jump)**: Cappyはほぼ元位置にkeep。OCRCでOdyssey近くへ残す`O-warp`等。
- **X/Y (flight)**: projection ruleで新位置へteleport。
- **Shake**: 基本X/Yと同じgeometry。ICRCではX/Yと違いCappyをflight modeへ置く。

### 22.5 projection model

`C_new = M + ((C_old - M) · F) F`

- `M`: Mario position
- `C_old`: return直前Cappy
- `F`: unit line-of-sight / Facing direction

すなわちMario→Cappy vectorをMarioのline of sightへorthogonal projectionする。CRC単体でMario-Cappy distanceを増やすことはない。

Cappy controllerのleft stickをholdしている場合、`F`は**そのstick directionをMarioが立つsurface planeへrotate/projectしたunit direction**になる。surface planeにparallelなので、Mario自身のslope orientationで到達できない方向を新しく作るものではない。

### 22.6 Blocked CRC

flight inputを使ってもjump-input CRCのようにCappyが元位置へ残る場合がある。exact causeはunknownだがMarioとtarget Cappy positionの間のcollisionと関係する。旧`reverse collision theory`は一部caseを予測するが反例があり、完全則ではない。

### 22.7 SCRC / distance generation

Cappyはhorizontal rangeには制限がある一方、Marioより下方向へは**voidへ繰り返しCappy GPしてarbitrarily large vertical separation**を作れる。これをslopeでdiagonal distanceへ変えるのがSCRC。

- ideal geometryでは**45° slope**がhorizontal conversion最大。
- first SCRCでvertical -> diagonalへ変換し、その後ほぼlevelな地面でsecond CRCを行い主にhorizontalへ変える`double CRC`が典型。

### 22.8 Timed vs S2W

- **Timed CRC**: cancel時にX/Yを一度だけ押す。Cappyはflight modeへ戻るため、Cappy GPや次CRC preparationに自由度が高い。
- **S2W (Shake-to-win)**: shake/X/Yを繰り返してwindowを自動的に拾う。teleport後すぐreturn/homing側へ入りやすくcapture/flag狙いに便利だが、Cappy GP等ができずmulti-CRC setupでは制約になる。

# V. TAS制作 / Tool

## 23. Vector Calculator

### 23.1 役割

- midair physics simulator
- Initial Angle設計
- vectoring input列
- Coyote Time
- RCV / falling / landing位置予測

### 23.2 Calculate / Solve

- **Calculate**: 入力列を与え、結果を追う。
- **Solve**: end condition等からinputを探索。

単純な一vector区間ではCalculateが速く扱いやすい場合がある。複数constraintではSolveが便利。

### 23.3 Initial Velocity Angle +90°

Xiivlerは「initial velocity angleから+90°へstickを入れるとほぼperfect vectorになる」と実用tipを出したが、より正確には**VCにInitial Angleをsolveさせ、その結果にMario angle/setupを合わせる**方がよい。

### 23.4 Absolute Joystickとの組み合わせ

Absolute Joystickを使うとcameraの微小差を気にせずabsolute game angleを指定でき、VCのnear-perfect vectorを再現しやすい。ただしphysical Joy-Con legality / spin validationとの問題がある。

### 23.5 VC Coyote model

- Running Coyote
- Moonwalk Coyote
- Crouching coyote

を別stateとして扱う。Moonwalkは本資料3.6参照。

### 23.6 rotation model

[要再検証]

2026-08のAngular Velocity Storage研究がVCへ反映されつつある可能性がある。最終referenceではcurrent VC codeのrotation state・initial angular velocity条件を確認する。

---

## 24. LunaKit / hakkun

Current source rechecked 2026-08-16: **MrKatzenGaming/smo-lunakit `hakkun` branch**, tip commit `735cb18e7d4869761750b03376d705ac4acceee4` (2026-08-11, `fix 2p playback for some scripts`).  
Repo: <https://github.com/MrKatzenGaming/smo-lunakit>

### 24.1 Current TAS Tools UI

`src/devgui/windows/WindowTASTools.cpp`

- Absolute Joystick checkbox。
- `TAS Speed Mult` slider **1〜10**。
- tooltipは現在も **“Breaks some cutscenes if multiple of 5”**。
- `Speed Until Frame`。

Discord 2026-08-03でMrKatzenGamingは、**5x/10xでcutsceneがfreezeする特定問題は修正済みでtooltipを消し忘れた**と明言している。ただし同日、**10xでgame crash**した例や**PG loading screenがspeedupで正常に動かない**問題も報告されている。したがって「multiple-of-5 freezeそのものはfix済みらしい」が、**Speedup全体をcutscene/loading含め完全安定とは扱わない**。

### 24.2 LunaKit speedupの仕組み

[Current code]

Speedupはgame内delta timeを変更していない。`HakoniwaSequence::update()`へhookし、**1 host/render iteration中にgame updateを倍率回数だけ呼ぶ**。

概念:

`for i = 1 .. speed-1: orig(seq)`  
`orig(seq)`

なので:

- 1x = total1 update
- 5x = extra4 + normal1 = **5 logical updates**
- 10x = **10 logical updates**

「physicsだけ」ではなく、`HakoniwaSequence::update()`以下で走るgame logic全体を複数回進めると表現する方が正確。

### 24.3 TAS frameも倍率分進む

LunaKitは`al::Scene::movement()`にもhookし、`runTas(scene)`からSTAS `updateNerve()`を呼ぶ。`STAS::exeUpdate()`は最後に`mCurFrame++`するので、active Stage Sceneで`Scene::movement()`が通常どおり呼ばれる限り、追加game updateごとに**STASも1 logical frame進む**。

つまり5xは同じinputを5tick保持するのではなく、1画面描画の間にscript frame 100→101→102→103→104のように進める。

### 24.4 Render

通常は追加updateごとにrenderしないため、理想化すると60Hz displayで:

| mode | game updates / render | logical fps相当 |
|---|---:|---:|
| 1x | 1 | ~60 |
| 5x | 5 | ~300 |
| 10x | 10 | ~600 |

CPUが処理に追いつかなければwall-clock speedは指定倍率未満になる。

### 24.5 Scene transitionの特殊draw

追加update loop中、新sceneがfirst stepの場合に`DrawMainHook.orig(...)`を明示的に呼ぶ処理がある。loading/scene transitionの安定化と関係しそうだが、**目的はcodeからの推定**。

### 24.6 Speed Until Frame

`runTas()`でcurrent TAS frameがtargetに一致するとStage Pauseをtoggleし、`mIsSpeedupDone=true`。追加update loopもこれを見てbreakする。

したがって「targetまで高速再生 -> exact frame付近でpause」のworkflow。

### 24.7 Speedupとdesyncの可能性

[実装からの推定]

HakoniwaSequence updateをN回進めても、async file I/O、別thread、GPU、audio、OS/system tick等が必ずN倍進むとは限らない。これによりloading付近でspeedup再生と1x再生がdesyncする可能性はmechanism上あり得る。各subsystemを個別に証明したわけではない。

---

## 25. STAS input injection

### 25.1 Controller

[Current code]

STAS `CONTROLLER` commandではinteger stickを:

`float = int / 32767.0f`

で`NpadController::mLeftStick / mRightStick`へ直接書く。

buttonsはSTAS bitflagからsead controller maskへ変換し、`Trig / Release / Hold`も再構成する。

STAS実行中はhookした`NpadController::calcImpl_()`のoriginalをskipするため、physical controller readingに上書きされにくい。

### 25.2 Motion

STAS `MOTION` commandはcurrent hakkunでaccelerometer valueとgyro angular velocityを書き、**gyro directionは任意orientationをscriptから注入せず`Matrix33f::ident`へ強制**している。したがってcurrent STAS motionを「実Joy-Conのorientation matrixまで完全再生」と解釈しない。

`JoyPadAccelerometerAddon::calc()` / `PadGyroAddon::calc()`もSTAS running中はoriginalをskip。

#### Motion macroとraw STAS MOTIONを分ける

[Discord current-tool clarification / MrKatzenGaming 2026-08-11]

`m-u` / `m-d`等の**motion macroはgyroを触らず、accelerometerだけを変更**する実装だと説明されている。一方TSV/STAS format自体はaccel・gyro angular velocity・direction matrix fieldを持つ。

したがって:

- **raw STAS MOTION data** = formatとしてgyro/accelを保持できる。
- **current motion throw macro** = accelerometer preset中心で、gyro orientationを物理的に振るmacroではない。

両者を「motion input」と一括りにしない。

### 25.3 物理Joy-Con legality

[Discord]

- Joy-Con axisは細かいinteger-like値（up to32767）を返す。
- gameはfloatへconvert。
- old LunaKit float inputはhardwareより余分なprecisionを持ち得た。
- TSV-TAS-2/STASを-32767..32767 integerへ寄せることでhardware-like resolutionへ。
- `i -> i/32767 -> int(*32767)` roundtripで問題が出ないtestも行われた。

ただし**すべてのinteger pairがcalibrated real Joy-Conで物理的に到達可能**と証明したわけではない。deadzone/calibration/driftもある。

---

## 26. Absolute Joystick

### 26.1 現行実装

[Current code]

Current hakkunでは`PlayerFunction::getPlayerViewMtx`へtrampolineを入れ、STAS `mIsUseAbsJoystick=true`なら **`sead::Matrix34f::ident`**を返す。falseなら通常の`player->getViewMtx()`。

つまりcamera/view matrixをidentity化して、Mario move inputをabsolute world-like directionとして扱える。

### 26.2 global hookの副作用

[Discord + Current code]

2026-01頃のtetra調査では`getPlayerViewMtx`をglobalにpatchするとmove input以外にも複数callerへ影響し得ると指摘された。例として:

- `HackCap::tryAppendAttack`
- `PlayerInput::calcMoveInputImpl`
- `getInputViewMtx`
- `isPoleMoveInputReverseX`
- `updateInput2D`
- `updateInput3D`
- `PlayerStateAutoDash::exeDash/run`

current hakkunもfunction自体をhookしているため、**Absolute Joystick = move stickだけのcamera変換無効化**と単純化せず、side effect可能性を残す。

### 26.3 Camera precision / desync

[Discord観測 2026-04-04]

Placidの比較:

- 同じpost-camera inputsでもcamera angleが約**0.0005°**違うTAS。
- full-radius 16-bit gridのangle resolution rough estimate **0.00175°**、約205,881 directions。
- end position差約**0.049u**。
- aerial movementでは0.0005°以下の差にも反応している可能性。
- straight walkingでは同じようなdesyncが出なかった。

このtestはold float/absolute pathの影響も含む可能性がある。current integer STASでhardware legalityを論じる際は再testが必要。

### 26.4 Spinpound bufferとの相性

[Discord研究 + current implementation caveat]

**Spin validation自体はcamera transform後のmovement directionではなく、left-stick positionsのtrajectory/signed areaを使う**（7.1参照）。一方Absolute Joystickは`getPlayerViewMtx`をidentityへ置き換え、camera-dependent movement calculation側を変える。

このため、Absolute Joystick ONのworld-like stick列がraw Spin validationを満たしても、それが「同じworld movementをphysical camera-relative Joy-Conで行いながら同じspin trajectoryを作る」入力と一致するとは限らない。historical TASではSpin buffer区間だけAbsを切る/余分なbufferを取る案が出た。

これは**Spin validatorがcamera-relativeだから問題なのではない**。むしろvalidatorがraw stick軌跡を見ており、Absolute patchが別のcamera-dependent caller群へ効くことによる入力意味のズレが論点。current hardware-legalityの厳密評価は要再検証。

## 27. TSV-TAS-2 / STAS format

Current source: **xiivler/TSV-TAS-2 `stas-dev`**。  
Current branch rechecked 2026-08-16: tip remains 2026-08-08 commit `245d5600c8ccc5dd97857b135341e6ba2cbe86e6`, PR #3 merge “Add new commands and adhere to format spec”。  
Repo: <https://github.com/xiivler/TSV-TAS-2>

### 27.1 current pipeline

```bash
git clone https://github.com/xiivler/TSV-TAS-2.git
cd TSV-TAS-2
git switch stas-dev
python3 tsv-tas.py -s tas.tsv tas.stas
```

- current `main` READMEには`-s` STAS optionがなく、`stas-dev` READMEには`-s` optionが追加されている。current hakkun用STAS生成では`stas-dev`を基準にする。旧binary formatの内部magic/nameは必要時にcodeで確認する。
- `stas-dev`は`"STAS"` header、SMO title ID `0x0100000000010000`、version1系。
- scripts path: `sd:/smo/tas/scripts/`。

### 27.2 current commands

PR #3で追加/整理された代表command:

- `/absStick`
- `/speed`
- `/pause`
- `/loadFile`
- `/reloadFile`
- `/demo`
- TP系 `/tp`, `/ctp` 等

LunaKit current code側にもABSSTICK / SPEEDUP / PAUSE / DEMO command handlerがある。

PR #3ではcommandを処理しただけで**余分なlogical frameを自動追加しない**ようconverter側も変更された。旧converterの「command行が1fを消費する」前提でcurrent `stas-dev` scriptを読むとoff-by-oneを作り得る。

### 27.3 `/demo`

`/demo true`はMarioをdemo/puppetable stateへ置く。Kingdom start setup等で、Mario自身を動かさずにSpin input等をbufferする用途がある。disableするframeをaction開始直前に置く。

Cascadeのようにreload -> TP start -> demo -> B直前解除、というsync workflowが議論された。

### 27.4 2P switching

[Current code]

`tryStartScript()`はscriptのplayer count / 2P flagとsceneのSeparatePlay modeを比較し、必要ならcontroller connectionとSeparatePlay modeを切り替える処理を持つ。したがって**2024年の「1P/2PをTAS途中で切れない」認識はcurrent toolにはそのまま当てはまらない**。

ただし1 script内で任意frameに1P<->2P modeを何度もtoggleするfeatureとは別問題。script start時のauto setupとして理解する。

### 27.5 EOF edge

commandがlast durationの「直後index」にだけ置かれ、後続frameが存在しない場合にcommandが読まれないedgeが報告された。final frame commandにはfollow-up frameを置く方が安全な場合がある。

### 27.6 historical TSV syntax

[旧仕様 2024]

当時の説明:

- sheet左列にhold frames、右列にinput。
- `ls` = polar stick。
- `lsx` = cartesian。
- `/`等でloop。
- joystick coordinateをmanual入力。

syntaxは現在変化している可能性があるのでcurrent compilerを基準にする。

---

## 28. Gyro / Orientation

[Discord研究 2026-06]

- old TSVではangular velocity / gyroを明示的に持つ系統。
- game内部にはgyro angular velocityだけでなくorientation matrixがある。
- Xiivlerはpitch/roll/yawからmatrixへの変換を試した。
- future ideaとして「userはorientationを指定、compilerが必要gyro velocityを計算」が提案された。

未解決:

- real controllerで連続accelerometer / gyro sample列が物理的に可能か。
- capture時のgyro/orientation reset。
- exact orientation update equation。

current STAS injectionはgyro angular velocityとaccelを直接書き、direction matrix identityにするため、real HID reproductionと同一ではない。

---

## 29. 実際のTAS workflow

### 29.1 基本ループ

1. segment start stateを固定（reload / TP / demo / known camera等）。
2. まずmechanic上妥当なroute/inputを作る。
3. 1xで再現性確認。
4. speedup + Speed Until Frameで編集地点へ高速到達。
5. Position / Velocity / Facing / state / Cappyをdebug表示で比較。
6. VCが使えるair segmentならVCでinputをsolve/calculated。
7. small change → rerun。
8. 1 segmentを過剰に無限optimizeせず先へ進み、tool/mechanic理解が増えた後に戻る。

### 29.2 経験が効くところ

Xiivler/Placidは、各movementのtypical velocity / duration / transition frameを覚えることで「何回rerunすればよいか」が減ると説明していた。SMOではsavestateより**期待結果を先に予測する能力**が作業速度へ直結する。

### 29.3 Observed Velocityを使う

Slope / collision / transitionでinternal velocityが怪しい時:

- frame N position
- frame N+1 position
- difference

を取り、実移動を検証する。

### 29.4 optimization philosophy

TASを「1fも残さないまで完成させないと先へ進めない」状態にしない。Mechanic発見や新toolが後から数frame〜大幅な改善を生むことがある。まずrouteを通して比較可能なbaselineを作り、後から戻る。

---

## 30. RNG / Desync

### 30.1 known RNG-sensitive examples

- Goomba movement: RNG dependence。
- Mechawiggler:比較的controllable。
- Seaside tide。
- Lost Kingdom tree bob等。

### 30.2 RNG initializationは一系統ではない

[Discord + RE / tetra 2025-01〜2026-07]

以前の「stage nameからseedされるので同stage reloadはほぼ同じ」という説明は**一部だけ正しい**。

- stageが**fully initializedした後**にglobal/random stateを**stage name由来でseedし直す**系統がある。これにより同stage reloadで再現性を持つRNGは存在する。
- 一方、stage initialization前を含め**current system tickをseedへ使うRandom instanceが複数存在**する。
- 2026-02のREでは、**1つのIL内でも複数RNG instanceがsystem tickからinitializeされる**例が確認された（Seaside TASが例示）。
- realisticな再現には「run startのtick」だけでなく、**各instanceがtickを取得する時点の相対時間**も整合させる必要がある可能性。

したがって`same stage name => RNG完全固定`とは書かない。

### 30.3 Async call order / Outfit influence

stage-name seedで同じstateへ入った系統でも、async loading / resource timing等により**random callの順序**が変われば結果はずれ得る。Moon/Bowser fight等ではMario outfit変更に伴ってdesync/behaviorが変わった経験報告もある。

候補mechanism:

- mesh/resource loading timing
- async job ordering
- RNG call orderingの変化
- system-tick seeded instanceの初期値差

どのoutfit caseがどの原因かは未確定。

### 30.4 System Tick control

[Discord RE 2026-01〜02]

tetraはboot後system tickが0起点に見える箇所を調査し、TASでrealistic RNGを扱う案として**初期tickを実機であり得るrangeから選び、その後のtick取得も経過時間に合わせる**modelを提案した。

これはRNGを「好きなseedに直接固定」するより実機再現性を意識したarchitecture idea。まだ一般TAS workflowとして完成していない。

### 30.5 Speedupとの関係

LunaKit speedupはlogical updatesを多重実行する一方、async systemsがwall-clock依存ならcall orderingが1xと変わり得る。RNG desyncのpotential contributorだが、一般式は未解明。

---

## 31. Brute Force / OdysseyPhysics

### 31.1 TSV variable sweep

[Discord]

XiivlerのTSV系では `$A`, `ls($A)`, `$pos=($A;$B;$C)` のようなvariable利用でsimple angle/position sweepが可能。Placidは0〜360°を0.1°刻み=3600 runsで表へ出す案を出した。

Binary searchが有効なparameterもある。

### 31.2 full brute forceの問題

Game本体を何千回もreplayするのは遅い。VCはair physicsのfast simulatorに近いが、slope / skew / collisionが不足していた。

### 31.3 OdysseyPhysics

2026-06にMonsterDruide側のthesis/decomp由来とされるpartial physics simulator “OdysseyPhysics” が話題になった。Cappy / moons / actor interactionは未実装とされ、完全public toolとして扱わない。Slope/RCC brute forceに非常に有用になり得る研究lead。

IntralはRCCで「wallから最も離れる/回転が有利になるposition」をbruteforceする案を出した。

---

# VI. Version Differences / 研究中

## 32. 主要Version Differences

基準: <https://smo.wiki/List_of_notable_version_differences>

### 32.1 大きな境界 / TAS関連表

[Wiki] <https://smo.wiki/List_of_notable_version_differences>

| Feature / behavior | 1.0.0 | 1.0.1 | 1.1.0 | 1.2+ |
|---|:---:|:---:|:---:|:---:|
| First Moon Skipでearly Madame Broode | ✓ | ✗ | ✗ | ✗ |
| Chain Chomp displacement | ✓ | ✗ | ✗ | ✗ |
| Uproot early-capture ground clip | ✓ | ✗ | ✗ | ✗ |
| Capture Frame Teleportation | ✗ | ✓ | ✓ | ✓ |
| Cap Throw Clip | ✓ | ✓ | ✓ | ✗ |
| Turnip Clip | ✓ | ✓ | ✓ | ✗ |
| Glydon Corner Clip | ✓ | ✓ | ✓ | ✗ |
| Frog Airswim | ✓ | ✓ | ✓ | ✗ |
| Nut Jumping | ✓ | ✓ | ✓ | ✗ |
| Dog Hovering | ✓ | ✓ | ✓ | ✗ |
| Talkatoo Glitch | ✓ | ✓ | ✓ | ✗ |
| Gushen Noclip | ✓ | ✓ | ✓ | ✗ |
| Glydon Skew Clip | ✗ | ✗ | ✗ | ✓ |
| RCCがmore precise | ✗ | ✗ | ✗ | ✓ |

追加の大きなversion差:

- **1.2.0**: Luigi's Balloon World、新outfit等。上記多数の旧glitchがpatch。
- **1.3.0+**: loading time改善。1.3以降で有用glitchが新たにpatchされたとは現在知られておらず、主要speedrunではこのloading改善が大きい。
- **1.4.0 / 1.4.1**: Switch 2向けGameShare / resolution / HDR等。1.4.1は現在最も入手容易で主要speedrunにoptimalなversion群の一つ。
- `Airswim`（Frog Airswimとは別のrare loading error）は1.0〜1.1でtall variant、1.2+ではshort variant。

各mechanic本文にも`<=1.1` / `1.2+`等のlocal noteを置き、この章は横断referenceとして使う。

### 32.2 RCC 1.2差

Discord slope-skew研究の大半は1.0で行われた。1.2以降で「なぜprecisionが増したか」のexact constant / collision changeはまだ完全には解かれていない。

---

## 33. 研究中・未解明事項

| Topic | 現在の状態 |
|---|---|
| Walking exact acceleration | 式あり。braking/turn transitionを含むfull code modelは要確認。 |
| Moonwalk coyote | VC modelあり。gameでのexact trigger/commandを整理したい。 |
| Moonwalk ledge geometry | rotation 60/180/300°が有利、0/120/240°が不利というledge test。collision geometry依存の一般化は未完成。 |
| Waiting-state Coyote | Waiting stateでcoyoteを作れる観測あり。0.117 decayなし / gravity -3。trigger geometryとledge-grab条件の一般化は未完成。 |
| Angular Velocity Storage | target clamp後もinternal angular velocity保持を具体例で確認。state別constant/適用範囲をdecomp確認したい。 |
| First Grounded Frame | grounded flag初frameでRun未成立・buffer Jump時CB refreshなし等。action別統一model未完成。 |
| Observed vs Internal Velocity | discrepancy観測あり。原因一般化未完成。 |
| Moving-platform inheritance | same-direction Jumpでplatform speed約0.7×を保持する観測。platform/action別一般式は未確認。 |
| Dive cap calculation order | cap後side accelで約20.0004 u/frを確認。VC exact modelへ反映候補。 |
| Surface-water Dive CB | 通常20→16のDive CB reductionがwater中は起きず20保持。exact state/collision条件をcode確認したい。 |
| Jumpfire / Divefire | positive-vY slope contact + projection modelが有力。exact code式未完成。 |
| Slope Roll first frame | unique frame確定的観測。consecutive restart coreはdecomp済みだが、first-frame/slope-slideを含むfull equationは未完成。 |
| Roll tilt interpolation | ~15%/fr観測。code constant確認が必要。 |
| Slope Skew | RCC等を統一する有力model。Classic Skewとの用語分離が必要。 |
| Spinthrow / Surface / RF clips | skew changeとの関連有力。version/collision条件未完成。 |
| Upwarp | baseline tableあり。high-vY特殊caseのgeneral formulaなし。 |
| Motion Throw handedness | joystick left/right依存観測。current STAS motion macroで再検証。 |
| Absolute Joystick legality | integer STASはhardware-likeだが全inputの物理到達性未証明。 |
| Spinpound + Absolute Joystick | raw-stick Spin validationとAbsolute view-matrix patchを同時使用した際のhardware-equivalent input解釈が未確認。 |
| Gyro/orientation | injectionは可能。real orientation equation/legality未完成。 |
| RNG/desync | post-init stage-name seed系と複数system-tick instanceが併存。async/outfit/call-orderを含む再現modelは未完成。 |
| Roll Skew CT direction | 2024 logsではstick history依存らしいが決定則不明。後続6-channel auditでも一般式未発見。 |
| Goldfire Detach / Double Goldfire | Discordで応用あり。一般定義/code model未整理。 |
| RCC version 1.2 | harder/more preciseになる根本差を未特定。 |
| OdysseyPhysics | partial/private寄り研究lead。現行制作toolとしては扱わない。 |

---

# Appendix A. Horizontal Movement Data

数値は `Odyssey Movement Data v2.xlsx / Horizontal Motion`。`F/B/S` = max forward/backward/sideways acceleration。

| Action | Forward max | Total max | Initial v0 | Velocity cap | F/B/S accel | Vectorable | Fully vector | TJ chain | Notes |
|---|---:|---:|---|---|---|---|---|---|---|
| Ledge Grab Jump | 3 | 4.2426 | 1.5 | 3 | .5 / 1 / .3 | Yes | 10f | No | first11f accel不可 |
| Backflip | 9 | 9 | 5 | 9 | .2 / .2 / .2 | No | N/A | Jump1 | |
| Air CT | 7 | 9.8995 | min(v1,7) | 7 | .5 / 1 / .3 | Yes | 24f | No | 24f後Falling |
| Rainbow Spin | 7 | 9.8995 | min(v1,7) | 7 | .5 / 1 / .3 | Yes | 24f | No | 31f後Falling |
| Spin Jump | 8 | 11.3137 | min(v1,8) | 8 | .5 / 1 / .3 | Yes | 27f | Jump1/2 | |
| WJ / Pole Jump / Pole Flip | 8.6 | 12.1622 | 8.6 | 8.6 | .5 / 1 / .3 | Yes | N/A | No | first25f accel不可、Moon30f。WJ37f、Pole flip63f。fall cap8.6 |
| Ledge Release | 11 | 15.5563 | 0 | 11 | .5 / 1 / .3 | Yes | 37f | No | first frame ledgeから65u teleport、first9f accel不可 |
| GPJ / GP CB / GP enemy bounce | 14 | 19.7990 | 0 | 14 | .5 / 1 / .3 | Yes | 47f | Jump1 | |
| Bouncy Object Bounce | 14* | 19.7990* | 0* | 14* | .5 / 1 / .3 | Yes | 47f* | No | moving objectのvelocityを加算しcapも+14。taxi7なら21等 |
| Dive | 20 | 20 | 20 | 20 | 0 / .5 / .125 | No | N/A | No | pull back後にspeed再増加不可。min2.5。Roll可能threshold sheetでは? |
| Dive CB / enemy bounce | 16 | 22.6274 | min(v1,16) | max(v0,14) | .5 / 1 / .3 | Yes | 54f | Jump1 | neutralならinitial0 |
| Long Jump | 23 | 23 | min(v1+4,14) | 23 | .25 / .5 / .25 | No | N/A | No | neutral cap14、LJに>=3.5必要、min2.5 |
| Normal CB / enemy/NPC bounce | 24 | 33.9411 | min(v1,24) | max(v0,14) | .5 / 1 / .3 | Yes | 80f | Jump1 / repeat recent | neutral initial0 |
| 2P Midair Vault | 24 | 33.9411 | min(v1,24) | max(v0,14) | .5 / 1 / .3 | Yes | 80f | Jump1/repeat | |
| Vault / CRJ | 24 | 33.9411 | min(v1,24) | max(v0,14) | .5 / 1 / .3 | Yes | 80f | Jump1/2 | |
| Single/Double/Triple Jump | 24 | 33.9411 | min(v1,24) | max(v0,14) | .5 / 1 / .3 | Yes | 80f | varies | |
| Uncapture | ? | ? | default5 | max(v0,14) | .5 / 1 / .3 | Yes | ? | No | capture依存 |
| Falling | 30 | 42.4264 | min(v1,30) | max(v0,11) | .5 / 1 / .3 | Yes | 100f | No | |
| Rocket Flower Jumps | 38 | 53.7401 | 38 | 38 | .5 / 1 / .3 | Yes | 127f | | |
| Sideflip | 9 | unlimited | 9 | 9 forward | .25 / .5 / .075 | Yes | unlimited | No | sideways uncapped。0までdecel可、reverse不可 |
| Bonk/Damage | 2 | 2 | 2 | 2 | 0 / 0 / 0 | No | N/A | No | |

### Ground-state speed/decay

| Action | cap | decay / note |
|---|---:|---|
| Walking flat | 14 | above14: -7/60 ≈ -0.1167 u/fr² |
| Spinning | 8 | above8: 5%/fr |
| Crouching | 3.5 | above3.5: 5%/fr。<=14から開始時20% boost→同frame5% decay = net14% |
| Rolling | 35 | flat .2%/fr。>35でlandすると即35cap。<17でflat roll終了 |
| Rocket Flower Running | 38 | |
| Grounded CT | N/A | first15f Facing component 5%/fr、その後-0.1167 u/fr² |

---

# Appendix B. Vertical Movement Data

| Action | Max height | Min height | Initial vY | Gravity | Peak frame | Notes |
|---|---:|---:|---:|---|---|---|
| Bouncy Object Bounce | 1054.5 | | 55.5 | 1.5 | 38 | umbrella/awning等 |
| Triple Jump | 550 | 325 | 25 | 0 then1 | 24+x | x=A/B hold1–10。上昇中enemy bounceで別TJ、vY最低19.5例 |
| GPJ | 513 | | 38.5 | 1.5 | 27 | |
| Backflip / Vault / Sideflip | 496 | | 31 | 1 | 31 | |
| Spin Jump | 490 | | 19.6 | .4 | 49 | |
| CRJ | 395.2 | 197.2 | 22 | 0 then1.3 | 16+x | x=hold1–10 |
| GP CB / GP Enemy Bounce | 390.5 | | 33.5 | 1.5 | 22 | |
| Double v>=14 | 346.5 |157.5|21|0 then1.5|variable|v=Facing方向horizontal component |
| Double 3<v<14 |312–346.5|136.5–157.5|19.5+3/22(v-3)| | | |
| Double v<=3 |312|136.5|19.5| | | |
| 2P Midair Vault |325| |25|1|25| |
| Single v>14 |312|136.5|19.5|0 then1.5|variable| |
| Single 3<v<14 |258–312|105–136.5|17+5/22(v-3)| | | |
| Single v<3 |258|105|17| | | |
| RF Single/Double/Triple |333|171|18|1|17+x|hold1–10 |
| Normal CB / Large Bounce |300| |24|1|24|NPC bounceはA/B hold時 |
| WJ / Pole |267| |22.05|.95|24| |
| Dive CB |231| |21|1|21|2P Dive CBも |
| LJ |144| |11.52|.48|24| |
| Dive |182| |26|2|13| |
| Uncapture |123.5| |18.5|1.5|13| |
| Small Bounce |103.75| |18.25|1.75|10|NPC bounceはA/B not held |
| Roll/Dive Bonk |81.9| |12|.95|13| |
| Cappy GP Bonk / Damage |69.9| |11.05|.95|12| |
| Rainbow Spin |57.6| |9.2|.8|12|CT可能になるまでposition -103.1、31f後Falling |
| Air CT |57| |5.7|.3|19|24f後Falling |
| Ledge Release |54| |12|1.5|8|ledge topから160u下開始、first9f accel不可 |
| Roll Boost |42| |10.5|1.5|7| |

### Downward actions

- Falling: `vY_new = previous -1.5`、gravity1.5、cap **-35**。
- GP: **25f vY=0**、その後instant **-45**。
- Spindrill: initial **-36.5**、gravity1.5、cap **-45**。
- default downward capは-35だがGP/SPは超える。

---

# Appendix C. Cap Throw -> Dive -> Cap Bounce timing table

Condition: maximum CT speed7 u/fr、no skew、not against wall、no vectoring、down MCCTを使用したMovement Data収集。

| GPまでf | Dive f | CBまでtotal f | CB height | CB distance | note |
|---:|---:|---:|---:|---:|---|
|3|28|32|-11.8|581| |
|4|27|32|21|568| |
|5|27|33|25.5|575| |
|6|27|34|29.7|582| |
|7|27|35|33.6|589| |
|8|27|36|37.2|596| |
|9|27|37|40.5|603| |
|10|26|37|69.5|590| |
|11|26|38|72.2|597| |
|12|26|39|74.6|604| |
|13|26*|40|76.7|611|23 possible with up TT =142.7 |
|14|26*|41|78.5|618|23 possible with up TT =144.5 |
|15|25*|41|104|605|23 possible with vectoring =146 |
|16|23|40|147.2|572| |
|17|23|41|148.1|579| |
|18|23|42|148.7|586| |
|19|23|43|149|593| |
|20|23|44|149|600| |
|21|23|45|148.7|607| |
|22|23|46|148.1|614| |
|23|23|47|147.2|621| |
|24|23|48|146|628| |
|25|23|49|143.3|635.5| |
|26|23*|50|139.1|643.5|22 possible with vector+Single =157.1 |
|27|22|50|151.4|632| |
|28|22*|51|144.2|641|21 possible with vector+up MCCT =160.2 |
|29|21|51|151.5|630.5| |
|30|20|51|155.3|620.5| |
|31|20|52|143.6|631| |
|32|20*|53|130.4|642|17 possible with Single =160.4 |
|33|16|50|151.7|573| |
|34|18|53|121.5|624| |

---

# Appendix D. Regaining Control

`Odyssey Movement Data v2 / Regaining Control of Mario`

| after | Run/Spin | Turnaround | Crouch | Jump | CT | buffered CT type |
|---|---:|---:|---:|---:|---:|---|
| walking-out loading zone / horizontal pipe |0|1|0*|0|1|Grounded |
| respawn / immediate-move LZ (shop/slots) |1|2|1|2|2|Grounded |
| kingdom entry / NPC / hint art / boss start |2|3|1|1|1|Midair |
| KFR countdown |3|4|2|2|2|Midair |
| stun |0|1|0|0|0|Midair |
| landing from warp |1|2|0|0|0|Midair |

`*` walking-out LZでdirection stickをholdしているとCrouchが1f遅れる。

---

# Appendix E. Motion Throw Handedness

[Discord観測 2025-12-24]

- left/right-handed motion throwはjoystickがleft/rightへ動いているかに依存する観測。
- direct up/down inputは当時Practice Modではleft-handed。
- left-handed MCCT up/downでCappyが約**10.332u left**。
- tiny rightward joystick componentで約**10.332u right**へできる例。
- Xiivlerがmacro案として `m-ul`, `m-ur`, `m-dl`, `m-dr`, `m-l`, `m-r` の6 presetを提案。
- intermediate throw typeも存在。
- 左右どちらのJoy-Conでもleft/right throwを作れるように見え、Joy-Con side自体は大きい要因ではなかった。
- 2026-07にはm-uとm-dでCappyがwallを越える/越えない差が出るgeometry-specific例。

Current STASのmotion format/macro syntaxへそのまま移植できるとは限らないため、mechanic観測として保持。

---

# Appendix F. 古い/棄却された研究を誤って使わないためのメモ

1. **RCC = high-speed tunnelingだけ** → 不十分。slow RCC成功、slope skew stateの重要性が確認された。
2. **RCCは1f airborne必須** → grounded成功例で棄却。
3. **Jumpfireはjumpの次frame landing必須** → 棄却。positive vYでslopeへcontactが中心。
4. **Jumpfire最適slope 35.3°固定** → 初期setup仮説。一般則ではない。
5. **Slope Roll boost = simple Pythagorean formula** → first-frame/decompで不十分。
6. **Skew total height ≈160u universal** → one-case rough estimate、撤回。
7. **Capture slide speedをstick directionで制御** → 再現せず棄却。
8. **RCV = Edge RC全部** → 用語として広用されるが、本来vectored Edge RC。
9. **home-able = fully thrown** → 別timing。
10. **2024の1P/2P切替不可能** → current LunaKitはscript start時にmodeを自動合わせるcodeあり。
11. **speedupはdelta time倍率** → current codeではsequence update多重実行。
12. **Absolute Joystickはmove inputだけへ局所patch** → current hakkunは`getPlayerViewMtx` global hookなのでcaller side-effectを考慮。

---

# Appendix G. Extra Movement Data

元sheetの「Extra stuff」はcolumn headerが別sheetと対応していないため、意味を推測せずrawな形で保持する。2D horizontal mechanicsは**16A節**を参照。

- `2D Jump (put on separate 2D page)`: row data `196, 407.5, 23.5, 1.5, 16`, note `Stationary Jump`。各numeric columnの意味はこのsheet単体では曖昧なので、16Aでも列意味を確定していない。
- `2D Hover`: row data `90, N/A, 18, 2, 9`, note `Higher gravity only active while going up from the hover`。同様にraw rowとして保持。
- `Mech Knockback`: **-25 u/fr**, gravity **1.5**, initial **48.5** と記載。

---

# Appendix H. Source Map

## Wiki

- Abbreviations: <https://smo.wiki/List_of_common_abbreviations>
- Running: <https://smo.wiki/Running>
- Crouching: <https://smo.wiki/Crouching>
- Vectoring: <https://smo.wiki/Vectoring>
- Pivot: <https://smo.wiki/Pivot>
- Quickturn: <https://smo.wiki/Quickturn>
- Spinning: <https://smo.wiki/Spinning>
- Spindrill / Spinpound: <https://smo.wiki/Spindrill>
- Cap Throw: <https://smo.wiki/Cap_throw>
- Grounded Cap Throw: <https://smo.wiki/Grounded_cap_throw>
- Homing Cap Throw: <https://smo.wiki/Homing_cap_throw>
- Cap Return Spin: <https://smo.wiki/Cap_return_spin>
- Cap Return Jump: <https://smo.wiki/Cap_return_jump>
- Cap Bounce: <https://smo.wiki/Cap_bounce>
- Triple Jump: <https://smo.wiki/Triple_jump>
- Roll: <https://smo.wiki/Roll>
- Roll Cancel: <https://smo.wiki/Roll_cancel>
- Quickturn Roll: <https://smo.wiki/Quickturn_roll>
- Roll Cancel Bounce: <https://smo.wiki/Roll_cancel_bounce>
- Shirane Bounce: <https://smo.wiki/Shirane_bounce>
- Skew: <https://smo.wiki/Skew>
- RCC: <https://smo.wiki/Roll_cancel_clip>
- Surface Clip: <https://smo.wiki/Surface_clip>
- Cap Throw Clip: <https://smo.wiki/Cap_throw_clip>
- CRC: <https://smo.wiki/Cappy_return_cancel>
- 2D Moon: <https://smo.wiki/2D_moon>
- 8-Bit Galaxy: <https://smo.wiki/8-Bit_Galaxy>
- Flooding Pipeway: <https://smo.wiki/Flooding_Pipeway_(level)>
- Version Differences: <https://smo.wiki/List_of_notable_version_differences>

## Movement Data

Local source: `Odyssey Movement Data v2.xlsx`

Sheets:

1. Vertical Motion
2. Horizontal Motion
3. Water Motion
4. Term Definitions
5. Cap Throws and Roll Cancels
6. Upwarps
7. Regaining Control of Mario
8. Slope AccelerationDecay (Old)
9. MCCT Data (Old)
10. Extra stuff

`Slope AccelerationDecay (Old)` / `MCCT Data (Old)`は名前通りold。現行Wiki/codeで一致する部分以外はcurrent factにしない。

## Current GitHub

- LunaKit / hakkun: <https://github.com/MrKatzenGaming/smo-lunakit/tree/hakkun>
  - checked branch tip 2026-08-11 `735cb18e7d4869761750b03376d705ac4acceee4`
  - relevant: `src/main.cpp`, `src/smo-tas/STAS.cpp`, `src/devgui/windows/WindowTASTools.cpp`
- TSV-TAS-2: <https://github.com/xiivler/TSV-TAS-2/tree/stas-dev>
  - checked tip 2026-08-08 `245d5600c8ccc5dd97857b135341e6ba2cbe86e6`
  - PR #3 adds current STAS commands / format changes

## Discord JSON archives used in this project

2026-08-16時点のDiscord audit set。名前付き5 export + additional independent channelの計6 channel:

| file | channel_id | range (UTC) | messages | 主な用途 |
|---|---|---|---:|---|
| `strategy-routing.json` | `838451180890751006` | 2024-05-20〜2026-07-17 | 4,430 | routing、古いmovement研究、偽シラネ、CRC、実戦setup |
| `smo-research.json` | `1261383466910748783` | 2024-07-12〜2026-08-15 | 3,643 | mechanic/decomp研究、TJ、Roll、RNG、Angular Velocity、latest movement |
| `tas-tool-development.json` | `829267357776085012` | 2024-04-16〜2026-08-11 | 2,250 | LunaKit、STAS、TSV-TAS-2、Absolute Joystick、gyro/tool implementation |
| `wip-showcase.json` | `838448652531138560` | 2026-06-16〜2026-08-15 | 2,370 | 最新TAS実験、RCC/Skew、first-grounded、setup実例 |
| `smo-related-help.json` | `829263827727286292` | 2024-07-14〜2026-07-12 | 1,830 | 実践Q&A、失敗条件、Roll Skew、Vectoring、Dive timing、tool使用 |
| additional `discord_messages.json` (chat upload) | `829262320114466816` | **未集計** | **未集計** | Cappy timing、Edge CT/GP timing、TAS workflow/help。既存4 archiveとは別channel |

旧ローカル`discord_messages.json`, `discord_messages(1).json`, `discord_messages(2).json`, `discord_messages(3).json`（4 channelの旧短期export）は各名前付き更新exportに完全包含されているためprimary重複検索から外す。一方、**channel `829262320114466816` の追加uploadは独立sourceであり保持する**。

High-trust referenceとしてXiivler、Intral、PlacidMinkを優先しつつ、decomp/code提示ではMonsterDruide1、tetra、MrKatzenGaming等も重要。`smo-related-help`は質問者側の推測も多いため、回答者・後続検証・Wiki/code corroborationを確認してから本文へ昇格する。

---

# Appendix I. 今後sourceを見直す優先順位

1. **Slope Skew / RCC**: June〜July Discordとcurrent decompを統合し、15% interpolation / snap処理のexact codeを探す。
2. **Jumpfire / Divefire**: slope projection式、collision frame、vertical→surface velocity retentionをdecompで確定。
3. **Mario rotation**: Angular Velocity Storageの現象は強く確認済み。state別constantとVC/current decompの一致を詰める。
4. **Goldfire family**: Goldfire Detach / Double Goldfireを現行mechanicへ整理。
5. **Absolute Joystick**: current global hookのcaller impactとSpin validation legalityを再test。
6. **Gyro**: orientation matrix updateとreal Joy-Con feasibility。
7. **RNG/desync**: post-init stage-name seed系 / 複数system-tick instance / async call order / outfit / speedup差を切り分け。
8. **Upwarp**: Movement Data baselineとhigh-vY testを統一するformula。
9. **TJ Moon condition**: current decompで6.93 / 90°例外を再確認しWikiとの差を確定。
10. **Walking acceleration**: brake/turnを含むfull functionをdecompで確認。
11. **Waiting-state Coyote / First Grounded**: exact state transitionとrefresh/action eligibilityをdecomp確認。
12. **Dive / water edge**: 20.0004 calculation order、surface-water Dive CBの20保持をcode確認。
13. **Roll Skew CT direction**: stick historyからdirectionが決まる関数をdecompで探索。
14. **2D movement**: horizontal modelは強い実験summaryあり。`Run2D`内部処理、aerial recovery target、Crouch multiplierのcurrent decomp確認。
15. **偽シラネ**: 正式/定着名称が見つかれば置換。mechanic自体は早期GP Cap Bounceとして保持。

---

## 文書更新ルール

- 新しいDiscord発見を追加する時は、同topicの**後続messageまで検索**する。
- Discordの数値を一般maximum/thresholdとして書く前にsetup dependencyを確認する。
- Tool command / branch / hookはfinal release前にGitHubを再確認。
- Wikiとdecompで数値が微妙に違う場合、勝手に平均せず両方記録する（例: TJ 13.84 vs 13.86）。
- 古い説を消す必要はないが、必ず`[棄却]` / `[旧仕様]`へ移し、current mechanicの本文へ混ぜない。
- 「技のコマンド」より、できる限り**基礎mechanicの合成**として説明する。


---

# Appendix J. Old Sheet Data（current factとして使わない）

このappendixは「情報を失わない」ために旧sheetの内容をそのままreference化したもの。**本文のcurrent mechanicより優先しない**。

## J-1. Slope Acceleration/Decay (Old)

`Odyssey Movement Data v2 / Slope AccelerationDecay (Old)`

- Flat walking: `v(x) = -0.11666x + c`。
- Flat rolling: `v(x) = c * 0.998^x`。noteでは0〜10° inclinationのgroundへ適用。
- Sloped uphill rolling: `a(x) = c * 0.998^x` と旧sheetに記載（notation自体や意味は再検証が必要）。
- Sloped downhill rolling: `a(x) = 0.02*k + c`, `k <30°`。
- 30°以降はacceleration **0.6 u/fr² cap**と旧sheetに記載。
- Uphill/Downhill with joystick等はUnknown。
- key: `x` frame、`c` starting velocity/acceleration、`k` slope angle。

Flat Roll 0.998^x等は現行Wiki/Movement Dataの0.2% decayと整合するが、Slope全体の旧式は2025-26のfirst-frame / skew研究より粗いのでgeneral modelにはしない。

## J-2. MCCT Data (Old) — trajectory samples

### MCCT Up

start `(x,y)=(2000,-1050)`。Cappy hitbox50u前提の旧測定。

| f | x | y | dx | dy | note |
|---:|---:|---:|---:|---:|---|
|0|2000|-1050|||starting values |
|1|1818|-980|182|70| |
|2|1786|-980|32|0| |
|3|1754|-986.8973|32|-6.8973| |
|4|1722|-993.2063|32|-6.3090| |
|5|1690|-998.6710|32|-5.4647| |
|6|1658|-1000|32|-1.3290|Cappy hits ground (hitbox50) |
|7|1626|-1000|32|0| |
|8|1594|-1000|32|0| |
|9|1562|-1000|32|0| |
|10|1530|-999.0539|32|0.9461| |
|11|1498|-996.7994|32|2.2545| |
|12|1466|-993.3683|32|3.4310| |
|13|1437.2000|-989.4286|28.8000|3.9398| |
|14|1411.6000|-985.3949|25.6000|4.0337| |
|15|1389.2000|-981.5740|22.4000|3.8209| |
|16|1370|-978.1718|19.2000|3.4022| |
|17|1354|-975.3103|16|2.8615| |
|18|1341.2000|-973.0466|12.8000|2.2637| |
|19|1331.6000|-971.3922|9.6000|1.6544| |
|20|1325.2000|-970.3287|6.4000|1.0634| |
|21|1322|-969.8203|3.2000|0.5085| |

### MCCT Down

| f | x | y | dx | dy | note |
|---:|---:|---:|---:|---:|---|
|0|2000|-1050||||
|1|1818|-980|182|70||
|2|1786|-980|32|0||
|3|1754|-973.1027|32|6.8973||
|4|1722|-966.7937|32|6.3090||
|5|1690|-961.3290|32|5.4647||
|6|1658|-956.9258|32|4.4032||
|7|1626|-953.7528|32|3.1730||
|8|1594|-951.9225|32|1.8303|旧note: wall hit optimal timing / wallから438u |
|9|1562|-951.4863|32|0.4362||
|10|1530|-952.4324|32|-0.9461||
|11|1498|-954.6870|32|-2.2545||
|12|1466|-958.1180|32|-3.4310||
|13|1437.2000|-962.0577|28.8000|-3.9398||
|14|1411.6000|-966.0914|25.6000|-4.0337||
|15|1389.2000|-969.9124|22.4000|-3.8209||
|16|1370|-973.3145|19.2000|-3.4022||
|17|1354|-976.1760|16|-2.8615||
|18|1341.2000|-978.4398|12.8000|-2.2637||
|19|1331.6000|-980.0942|9.6000|-1.6544||
|20|1325.2000|-981.1576|6.4000|-1.0634||
|21|1322|-981.6661|3.2000|-0.5085|旧sheet末尾 -678 note |

### Triple Throw trajectory sample

start `(-1220,-300)`。

| f | x | y | dx | dy |
|---:|---:|---:|---:|---:|
|0|-1220|-300||| 
|1|-942|-230|278|70|
|2|-878|-230|64|0|
|3|-814|-230|64|0|
|4|-756.4|-230|57.6|0|
|5|-705.2|-230|51.2|0|
|6|-660.4|-230|44.8|0|
|7|-622|-230|38.4|0|
|8|-590|-230|32|0|
|9|-564.4|-230|25.6|0|
|10|-545.2|-230|19.2|0|
|11|-532.4|-230|12.8|0|
|12|-526|-230|6.4|0|
|13|-526|-230|0|0|
|14|-526|-230|0|0|
|15|-526|-230|0|0|
|16|-526|-230|0|0|
|17|-526|-230|0|0|
|18|-526|-230|0|0|
|19|-526|-230|0|0|
|20|-526|-230|0|0|
|21|-526|-230|0|0|

旧sheetのtrajectoryはcurrent Cap Throw state/timingを説明する基準にはせず、特定geometryを再現したい時のraw historical referenceとして使う。


# Appendix K. Discord 6-channel re-audit — 2026-08-16

このappendixは、名前付き更新export 5本にadditional channel `829262320114466816`を加えた**6 channel**を横断し、本文へ反映した新規知見・訂正・未解決事項をtraceするaudit log。Discord message自体をcurrent factへ自動昇格する表ではない。

## K-1. Canonical file set

| file | messages | first UTC | last UTC | channel_id |
|---|---:|---|---|---|
| `strategy-routing.json` | 4,430 | 2024-05-20 | 2026-07-17 | `838451180890751006` |
| `smo-research.json` | 3,643 | 2024-07-12 | 2026-08-15 | `1261383466910748783` |
| `tas-tool-development.json` | 2,250 | 2024-04-16 | 2026-08-11 | `829267357776085012` |
| `wip-showcase.json` | 2,370 | 2026-06-16 | 2026-08-15 | `838448652531138560` |
| `smo-related-help.json` | 1,830 | 2024-07-14 | 2026-07-12 | `829263827727286292` |
| additional `discord_messages.json` | 未集計 | 未集計 | 未集計 | `829262320114466816` |

名前付き5 exportのTotalは **14,523 messages**。additional channelはこの合計に含めない。

`smo-related-help.json`は以前の4 archiveの更新版ではなく独立channel。さらにchannel `829262320114466816`も別source。旧ローカル4 archiveは対応する名前付き新exportへ完全包含されるため重複検索から外すが、additional channelは外さない。

## K-2. 今回本文へ昇格/追加したDiscord知見

| Topic | status | distilled result | trace |
|---|---|---|---|
| 2D movement core | Discord観測 | full stick + Y: ground <10で+0.667 u/fr²、10〜17で+0.233、cap17。ground Crouch <=14は×1.14、>14は×0.95、coyote Crouch <=14は×1.20かつcoyote cancel。 | `smo-research`, Xiivler/PlacidMink, 2024-08-02〜03, msg `1269004692940263445`, `1269144036426645505` |
| 2D aerial recovery | Discord観測 | aerial accel 0.5。Jump開始>10から途中減速した時のみpre-jump speedへ10超でもrecover。Hoverは別Jump、Moon grab reset後もhigh pre-grab speedへrecover例。 | `smo-research`, PlacidMink, 2024-08-02, msg `1268835768730648650`〜`1268868364189827102` |
| 2D state/collision | Discord + decomp | `RunHakoniwa2D3D`上位Nerveは`Run2D/Run3D/GroundSpin`。collisionに`mShapeKeeper2DNormal/2DMini`系が別途存在。 | `smo-research`, tetra/MonsterDruide1, 2024-07 / 2026-07 |
| Additional-channel Edge CT timing | Discord仮説 | GPはthrow animation終了後にしかinputできず、input後さらに1fという説明。Falling 1f必須説は未確定。 | channel `829262320114466816`, PlacidMink/Xiivler, 2026-08-05, msg `1534668340373754099`〜`1534676297492598854` |
| Moonwalk ledge geometry | Discord観測 | Mario rotationでledge外へ出せるfeet-center distanceが変化。testでは60/180/300°がbest、0/120/240°がworst、bestは約30u外。 | `smo-related-help`, Xiivler, 2026-01-09, msg `1459188036649750631`〜`1459188322374123541` |
| Waiting-state Coyote | Discord観測 | landing frameで既にplatform外になるgeometryによりWaiting state coyote。walking coyoteの約0.117減速なし、gravity -3。backwards TJ比較例 +18.5u forward / 10u lower / +0.5u/fr。 | `smo-research`, Xiivler, 2024-10-22, msg `1298421083807940683` |
| Moving platform inheritance | Discord観測 / 要code | platform進行方向へJumpするとplatform speedの約0.7×を保持するtest。 | `smo-research`, Xiivler, 2025-06-10, msg `1381808923077640242` |
| Dive cap calculation order | Discord観測 | speed capがbeginningに適用され、その後side accel。約20.0004 u/frを維持可能。 | `smo-research`, Xiivler, 2026-07-17, msg `1527700790003765308`〜`1527701887934009414` |
| Angular Velocity Storage | Discord観測 / 高信頼 | target Facingでvisual rotationがclampされてもinternal angular velocity継続。118→120例で内部3.3、次target変更で3.6。target hold時は0.6減衰、neutral storage可、counterrotation回避。 | `smo-research`, Xiivler, 2026-08-07〜11, msg `1535110274594377781`〜`1536793697499353229` |
| Surface-water Dive CB | Discord観測 | 通常Dive 20→Dive CB 16だが、water中/surface bounceではreductionせず20保持。 | `smo-research`, Xiivler, 2026-08-15, msg `1538207479727398983`〜`1538207537613115422` |
| First Grounded Frame | Discord観測 | grounded flag最初のframeは通常ground stateと同等でない。Run未成立例、buffer Jumpでgrounded frameを踏んでもCB refreshなし。 | `wip-showcase`, Xiivler, 2026-07-09, msg `1524872371415158884`〜`1524872523936825365` |
| Roll restart core | Discord + decomp | `charged`/consecutive countからmultiplier 0〜3、`SlopeRollingSpeedStart`, `ReStartMaxAdd`, `ReStartAccel`でrestart speedを計算。Slope Roll全体式ではない。 | `smo-research`, MonsterDruide1, 2025-12-11, msg `1448767477252096072` |
| Vectoring from low speed | Discord practical | 0 speed付近ではforward (.5)を先に稼ぎ、cap近くから90°sideways (.3)。13.8等cap直前では中間角がoptimalになり得る。 | `smo-related-help`, Xiivler, 2024-08-25, msg `1277324826872385698`〜`1277325255165083752` |
| Dive vertical timing | Discord practical | peak 13f、開始heightへ戻る約26f。terminal vYはnormal fallと同じだがDiveのgravityが強い。 | `smo-related-help`, PlacidMink, 2024-08-18, msg `1274785422576451697`, `1274785401860522064`, `1274789658651263137`〜`1274789703929036810` |
| 偽シラネ practical timing | Discord practical | Cappyが投げられないほど近づかず、GPはASAPか次frame。Xiivlerは次frameがbetterかもと回答。 | `smo-related-help`, Xiivler, 2024-08-19, msg `1275133351824457800`〜`1275133646822576220` |
| Cap Dive optimization | Discord practical | horizontal lossの大きいCap Throw phaseを短くするためDive ASAP。その次にCB phaseが低速。 | `smo-related-help`, PlacidMink, 2024-08-28, msg `1278350238809325712`〜`1278350291326075002` |
| Roll Skew naming/mechanism | Discord clarification | skew sourceはRollのupside-down animation、LJはCTを可能にする役割。`Roll Skew`と呼ぶ方がmechanic的。 | `smo-related-help`, relaxmas, 2024-08-21, msg `1275901084283568300` |
| Roll Skew CT direction | unresolved | CT frame後もdirection holdが必要なsetupあり。ただしdirection決定則自体は不明でrandom input search例。後続6 channelでも一般式未発見。 | `smo-related-help`, PlacidMink/relaxmas, 2024-08-22, msg `1276165719800807537`, `1276247497085288539` |
| RNG architecture | Discord + RE | post-init stage-name seed系だけでなく、system-tick seeded Random instanceが複数。1 IL内にも複数instance。 | `smo-research`, tetra, 2025-01〜2026-02, msg `1324770935554703380`, `1472146689841303766`〜`1472150969008783435` |
| LunaKit 5x/10x cutscene | current-tool Discord | specific freezeはfix済み・tooltip消し忘れ。ただし10x crash/PG loading-screen issueあり。 | `tas-tool-development`, MrKatzenGaming, 2026-08-03, msg `1533930721960267956`, `1533933156124852325`, `1533938617024647178` |
| Motion macro | current-tool clarification | current MCCT-style macroはgyroを触らずaccelerometerのみmodify。raw STAS MOTION formatとは分ける。 | `tas-tool-development`, MrKatzenGaming, 2026-08-11, msg `1536883046911975425` |

## K-3. 旧説明から修正したもの

### RNG

旧いworking modelの「stage nameでseedされるのでreloadはほぼ同じ」を一般則から削除。現在は:

`post-init stage-name seeded RNG` **と** `system-tick seeded multiple RNG instances` が併存し、さらにasync call orderingがdesyncへ寄与し得る、という形に分離する。

### Angular Velocity Storage

「neutralで何か残るかもしれない」という弱い仮説から、target clamp後のinternal angular velocityを数値例で追える**再現観測**へ格上げ。ただしfull code modelは未完成。

### Slope Roll

古い`sqrt(26² + ...)`仮説をcurrent formula扱いしない。consecutive restart coreはdecompへ置換し、first frame / slope slide / tilt interpolationは別処理として残す。

### LunaKit speedup

`multiple of 5` tooltipをそのまま「現行既知bug」と解釈しない。specific cutscene freezeはDiscordでfix報告。ただしloading/crashを含むspeedup caveatは維持。

### STAS motion

`raw MOTION packet fields`と`motion macro`を分離。macroを「gyro orientationを回す入力」と説明しない。

## K-4. 新sourceから見つかったがcurrent factへ昇格しない項目

- **Water-entry CRJ**: 2024-08にXiivlerが「current heightから始まると思う」「入水直後数fは不可かもしれない」と回答。言い回しが仮説的で後続確定を見つけていないため本文factにはしない。
- **Roll Skew CT direction**: 未解明。random-looking joystick historyが効く実例はあるが一般則なし。
- **Moving-platform 0.7×**: 強い単発testだがplatform/action別一般化なし。
- **Dive 20.0004**: game testあり。実用routeよりsimulator precision向け。code orderはdecompで最終確認したい。
- **Surface-water Dive CB**: 最新2026-08-15観測で強いが、Wiki未整理。exact water-state / contact conditionはcode確認余地あり。

## K-5. Current GitHub recheck

2026-08-16時点で確認したbranch tip:

- LunaKit/hakkun: `735cb18e7d4869761750b03376d705ac4acceee4` — 2026-08-11 `fix 2p playback for some scripts`
- TSV-TAS-2/stas-dev: `245d5600c8ccc5dd97857b135341e6ba2cbe86e6` — 2026-08-08 PR #3 merge

PR #3の重要点:

- `/absStick`, `/speed`, `/pause`, `/loadFile`, `/reloadFile`, `/demo`等を追加。
- commandが**余分なframeを追加しない**ようconverter behaviorを変更。

LunaKit current `WindowTASTools.cpp`ではAbsolute Joystickが`getPlayerViewMtx`をidentityへ置換し、speed slider tooltipはなお`Breaks some cutscenes if multiple of 5`のまま。

## Source auditで確認した主要現行source（2026-08-16）

- Running: <https://smo.wiki/Running>
- Crouching: <https://smo.wiki/Crouching>
- Vectoring: <https://smo.wiki/Vectoring>
- Pivot: <https://smo.wiki/Pivot>
- Roll Cancel: <https://smo.wiki/Roll_cancel>
- Homing Cap Throw: <https://smo.wiki/Homing_cap_throw>
- Cap Return Spin: <https://smo.wiki/Cap_return_spin>
- Cap Return Jump: <https://smo.wiki/Cap_return_jump>
- Spinning: <https://smo.wiki/Spinning>
- Spindrill/Spinpound: <https://smo.wiki/Spindrill>
- Cap Bounce: <https://smo.wiki/Cap_bounce>
- Rolling: <https://smo.wiki/Roll>
- Quickturn Roll: <https://smo.wiki/Quickturn_roll>
- Skew: <https://smo.wiki/Skew>
- Surface Clip: <https://smo.wiki/Surface_clip>
- 2D Moon / special 2D levels: <https://smo.wiki/2D_moon>, <https://smo.wiki/8-Bit_Galaxy>, <https://smo.wiki/Flooding_Pipeway_(level)>
- CRC: <https://smo.wiki/Cappy_return_cancel>
- Abbreviations: <https://smo.wiki/List_of_common_abbreviations>
- LunaKit/hakkun: <https://github.com/MrKatzenGaming/smo-lunakit/tree/hakkun>
- TSV-TAS-2 stas-dev: <https://github.com/xiivler/TSV-TAS-2/tree/stas-dev>
- Discord audit raw: `strategy-routing.json`, `smo-research.json`, `tas-tool-development.json`, `wip-showcase.json`, `smo-related-help.json` + additional channel `829262320114466816` upload

# Appendix L. Second-pass consistency audit — 2026-08-16

このpassでは「前回のsource audit自体に抜けがないか」を再検査し、Discord、current Wiki、current GitHubの三方向から本文を再照合した。

## L-1. このpassで実際に見つけて修正した抜け

1. **2D Area Movementが本文に無かった**。Appendix Gにraw 2D rowsだけ存在していたため、16A節としてhorizontal acceleration / aerial recovery / crouch boost / turnaround / Hover / internal state / collision / Wiki special casesを追加。
2. **Discord sourceが実際には6 channelだった**。名前付き5 exportの他にchannel `829262320114466816`の追加uploadがあり、以前の「canonical 5本だけ」という記述は不完全だった。source mapとaudit scopeを訂正。
3. **Pivot exact current model**（`0.1 * pivotFrame * angleDiff`, max10f, <=5° snap, interrupt actions, no Pivot on ice）が本文で不足していたため追加。
4. **RC/Motion RC**の2P simultaneous requirement、motion input delay、UTRC用途、Motion RCJ **5f earlier**をcurrent Wikiから補完。
5. **Roll slope**の`0.02*slopeAngle`, cap0.6、shallow-slope caveat、uphill formula unknown、boost開始時1f decay、36.84 flat strategyを補完。
6. **HCT / Cap Return Spin / CRJ**がCappy章で薄かったため専用subsectionを追加。
7. **Surface Clip**のcurrent Wiki model（water→swimming transition系、walkingでも可能例、全version同difficulty、RCCとは別mechanism）を追加。
8. **Edge CT / GP timing**へadditional Discord channelの後期説明を追加し、Falling 1f必須説は仮説のまま維持。

## L-2. 再検査してcurrent扱いを維持したもの

- Running / Crouching / Vectoring / Spinning / Cap Bounce / Roll / QT Roll / RCC / CRCの現行Wikiベース説明。
- LunaKit/hakkun branch tip `735cb18e7d4869761750b03376d705ac4acceee4`、TSV-TAS-2/stas-dev tip `245d5600c8ccc5dd97857b135341e6ba2cbe86e6`。このaudit時点で前回確認から変更なし。
- `Initial Angle` resetを**CT / CB / Cap Return Spin**とする説明。CRJ resetとは書かない。
- `DSWC`は正式展開形を推測しない。
- Walking acceleration式は`[User-supplied / 要code確認]`のまま。`v=7`の計算例は約`0.400062`。

## L-3. まだ「抜け」ではなく未解明として残すもの

- 2D `Run2D`内部のfull decomp、aerial recovery targetを保持するfield、Crouch multiplierのcurrent code位置。
- 2D Jump/Hover raw rowのcolumn semantics。
- 2D exit ICRC不可のexact reason / current reproducibility。
- Jumpfire/Divefireのexact projection/collision式。
- Roll tilt interpolation約15%/frのexact constant。
- Angular Velocity Storageのfull state-independent model。
- First Grounded Frameのaction別統一model。
- RNG async/outfit/system-tick instanceを含む完全再現model。
- Motion Throw handedness / real Joy-Con legal input / gyro orientation。
- Upwarp high-vYのgeneral formula。
- Goldfire Detach / Double Goldfireの統一定義。

**監査結論:** 今回確認したsource set内では、上記未解明事項を確定仕様へ誤昇格させる新しい矛盾は見つからなかった。ただし「全SMO code・全Discord会話に対して絶対に抜けがない」とは保証せず、未解明項目は明示的に残す。

