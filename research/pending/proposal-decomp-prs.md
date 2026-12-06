# OdysseyDecomp未マージPR → MASTER反映案（途中で打ち切った版）

使用枠の都合で途中で止めた。照合できたのは PR #1327（PlayerStateJump）、#1415（HackCap、一部）、#1205、#1410 だけ。残りは末尾の「未着手」にまとめた。

リンクの基点: `https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/`（以下 `PRS/`）。master decompは `https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/`（以下 `ODM/`、`696db2f`）。

---

## 0. ラベル定義案（MASTER「情報の状態ラベル」表に追加）

| ラベル | 意味 |
|---|---|
| **[Decomp PR #番号]** | OdysseyDecomp（MonsterDruide1/OdysseyDecomp）の**未マージPR**のソース（head commit時点。保存場所は LunaKit `research/OdysseyDecomp-prs/`）で確認した挙動。**バイナリとの一致（Matching）とは限らない**。確度はPRのCIと、その関数の `data/file_list.yml` 上の状態で書き分ける（下表）。PlayerConst・ActorParamの値は既定値扱い。 |

確度の書き分け（本文ではラベルの後ろに付ける）:

| 表記 | 条件 | 扱い |
|---|---|---|
| `[Decomp PR #n / Matching]` | 該当関数が `status: Matching`、かつCIのcompile系が SUCCESS | [Game code 1.0.0] とほぼ同等。名前・意味づけに推測が入る部分は別に [Game code推定] |
| `[Decomp PR #n / Matching・CI失敗]` | 関数は Matching だがPR全体のCI（compile_verify等）が FAILURE | 関数単体は信用してよいが、周辺ヘッダの型・名前が変わる可能性あり |
| `[Decomp PR #n / Wip]`・`[Decomp PR #n / NonMatching]` | 関数が `Wip` / `NonMatchingMinor/Major` | 処理の形は参考になるが、分岐・定数・呼ぶnerveの取り違えがあり得る。数値・条件は **[要再検証]** を併記 |

今回のPRの状態（`pr.json` の `statusCheckRollup` と `pr.diff` 内 `data/file_list.yml` の差分から集計）:

| PR | CI | 関数の状態 |
|---|---|---|
| #1327 PlayerStateJump | SUCCESS（reviewable PENDING） | 43関数すべて Matching |
| #1415 HackCap | **compile_verify FAILURE** | Matching 146 / **Wip 41** / NonMatchingMajor 2（`isRequestableReturn`・`isEnablePreInput`）。投げの中核（`startThrow`・`exeThrowStart`・`exeThrow`・`exeThrowBrake`・`exeThrowSpiral`・`exeThrowTornado`・`exeThrowAppend`・`addCurveOffset`・`tryAppendAttack`・`calcThrowMove`・`changeThrowParamInWater`・`exeReturn`）は **Wip**。getter（`getThrowSpeed`・`getThrowRange`・`getThrowBrakeTime`・`getThrowSpeedAppend`・`getThrowRangeAppend`・`getThrowStayTime(Max)`・`getFlyingSpeedMax`）、`exeThrowRolling(Brake)`、`exeRebound`、`tryCollideWallReactionStay` 等は Matching |
| #1205 PlayerStateRun2D3D | SUCCESS | 8関数 Matching |
| #1410 PlayerStateWait / DamageFire | SUCCESS（一部未実行） | 22関数 Matching（中身はnerve実行関数とgetterだけ） |

---

## 1. PlayerStateJump（PR #1327）

### 案1-1 (c→解消) `v` の定義: `mVelocityFront` で確定

- **挿入先:** §4.3 末尾の「RE裏付け: 差異（v の定義）— RE資料は踏み切り時の速度を…」の段落を置き換え。§4.2 の「`v`はjump開始時にMarioがFacingしている方向へのhorizontal velocity成分…」の直後にも1行追加。
- **追記本文:**

> [Decomp PR #1327 / Matching] + [Game code 1.0.0]（master `PlayerActionVelocityControl` ctor、Matching）: 通常jumpの初速に渡す `v` は `calcVelocityFrontSpeed()` = `PlayerActionVelocityControl(actor, collider).getVelocityFront().length()`。ctorは「Facing（`calcFrontDir`）を、接地中なら地面法線・非接地なら −gravity に垂直な面へ沿わせて正規化した軸」へ velocity を `parallelizeVec` で射影し、その射影ベクトルを `mVelocityFront` に入れる。したがって **`v = |mVelocityFront|`（Facing軸への符号付き射影の長さ）** で、水平速度の大きさではない。Facingと逆向きの速度も長さとして効き、Facingに直交する横速度は効かない。斜面上では軸が斜面に沿うので、斜面方向の速度成分（重力方向成分を含む）がそのまま入る。
> - 射影の前に、`appear()` で (1) 着地直後（`isJustLand`）なら velocity を地面に沿わせ直す、(2) 2Dしゃがみjump（種別15）の天井すべり処理、(3) `scaleVelocityInertiaWallHit(0.25, 1.0, NormalMaxSpeed)`（壁接触時の慣性減衰）の順で velocity が加工される。`v` はこの加工後の値。
> - `rs::calcGroundNormalOrGravityDir` 自体は master 未実装で、「接地なら地面法線、そうでなければ −gravity」は同名の `al::calcGroundNormalOrGravityDir`（master `ActorCollisionFunction.cpp:354`）と同じ形と推定 [Game code推定]。
>
> 差異: LunaKit RE `re-batch2/player-physics/states.md` §3.3 の「hSpeed は水平速度（重力方向を除いた成分）[推定]」は退ける（decompでは Facing軸射影）。
>
> 元ソース: [PlayerStateJump.cpp L50–53, L382–384](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L50-L53) / [master PlayerActionVelocityControl.cpp L10–32](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerActionVelocityControl.cpp#L10-L32) / [PlayerStateJump.cpp L98–120（前処理）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L98-L120)

- **ラベル操作:** §4.3 の「RE裏付け: 差異（v の定義）」を「RE裏付け: 一致（Decomp PR #1327。RE資料の水平速度[推定]は退けた）」に変更。

### 案1-2 (a) 3段目判定も `mVelocityFront`（§4.5.1・§4.8）

- **挿入先:** §4.5.1 末尾「RE裏付け: 差異（表記）— RE資料の踏み切り判定は `hSpeed` / `normalize(hVel)`…」を置き換え。§4.8 の `[未RE] parallelizeVec / mVelocityFront による…` を置き換え。
- **追記本文（§4.5.1）:**

> [Decomp PR #1327 / Matching] 3段目の踏み切り判定は `count >= 2` のとき、`frontSpeed = |mVelocityFront|`、向き = `normalize(verticalizeVec(mVelocityFront, gravity))`（Facing軸射影の水平成分の向き、±Facing）で、`frontSpeed ≥ NormalMaxSpeed × (flag ? 0.5 : 1) × 0.99` かつ `dot(向き, mLastJumpDir) ≥ (flag ? cos90° : cos45°)` なら3段目。本節の `|mVelocityFront|`・「±Facingの向き」の記述はこのソースと一致する。flagのdecomp名は `mIsEnableCapJumpSlowly`（RE資料では配置引数 `IsMoon` から渡ると [検証済み]）。— 元ソース: [PlayerStateJump.cpp L130–161](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L130-L161)

- **追記本文（§4.8）:** 「[Decomp PR #1327 / Matching] `mVelocityFront` は Facing軸への `parallelizeVec`（符号付き射影）で、3段目判定は長さ（速度）と水平成分の向き（±Facing）の両方を使う（§4.3・§4.5.1）。Backwards TJ が速度条件と矛盾しないという本節の説明はソースで裏付けられた。」
- **ラベル操作:** §4.8 の `[未RE]` を外し `RE裏付け: 一致（Decomp PR #1327）`。§4.5 の「Facingとの関係（`mVelocityFront`）はRE資料では未確認」も「Decomp PR #1327で確認」に変更。§4.5.1 コードブロックの `hSpeed` / `normalize(hVel)` を `|mVelocityFront|` / `normalize(verticalize(mVelocityFront))` に置換。

### 案1-3 (b) False Tripleは次のchainの1段目にもならない

- **挿入先:** §4.5.1「codeで新たに分かった条件:」の箇条書きに追加。
- **追記本文:**

> - [Decomp PR #1327 / Matching] 3段目条件に失敗したjump（False Triple）は `mIsContinuousJump = false` のまま進むので、その着地では `tryCountUpContinuousJump` が chain を clear するだけで、`count` は 0 のまま。**False Triple自体は次のchainの1段目に数えられない**（次のjumpが1段目、その着地で `count = 1`）。種別 1（jump-code床）/ 13（Spin Flower）/ 16（Sideflip）と Mini も同じ扱い。— 元ソース: [L132–161, L468–472](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L468-L472)

### 案1-4 (b) 天井に当たるとchainが切れる

- **挿入先:** §4.5.1「codeで新たに分かった条件:」に追加。§4.1 にも1行（延長打ち切り）。
- **追記本文:**

> - [Decomp PR #1327 / Matching] Jump中（最初のframe以外）に**天井に当たる**、または下からの頭突き（`isOnUpperPunchHit`）が起きると、`reflectCeiling` に加えて hold延長を0にし（以後すぐ重力）、`mIsContinuousJump = false` にする。**そのjumpの着地でchainはclearされる**（2段目なら3段目へ進めない）。Spin Jump・Backflip・Sideflip・Spin Flowerの各nerveも同じ。— 元ソース: [L621–643](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L621-L643)

- §4.1 追記: 「[Decomp PR #1327 / Matching] 天井接触・頭突きのframeで `setExtendFrame(0)` されるので、hold中でも延長はそこで終わる。」

### 案1-5 (a)+(b) 踏みつけjumpの分岐の詳細（§4.4）

- **挿入先:** §4.4 の「[Game code 1.0.0]（`PlayerStateJump::appear`、踏みつけjump種別）」の箇条書きの後。
- **追記本文:**

> [Decomp PR #1327 / Matching] 種別 4（通常の踏みつけ）/ 11（高い踏みつけ）の分岐は `velocity · gravity < 0`（= 上昇中）かどうか:
>
> | | 上昇中（vel·g < 0） | 下降中・水平（vel·g ≥ 0） |
> |---|---|---|
> | 速度の前処理 | 移動入力あり: 重力方向以外を ×`TrampleRisingBrakeVelH`（0.3）/ **入力なし: velocity全体を0** | 入力なし: velocity全体を0（入力ありはそのまま） |
> | 種別4 | 通常jumpの式（`calcJumpSpeed(|mVelocityFront|, …)`、段数・RFの規則どおり）、延長 `ExtendFrame`（10） | hold: `TrampleHighJumpPower` / `TrampleHighGravity`、非hold: `TrampleJumpPower` / `TrampleGravity`（2Dは各2D値）、延長0 |
> | 種別11 | `TrampleHighJumpPower` / `TrampleHighGravity`、延長0 | 同左（holdに関係なく高い方） |
>
> - 3段目かどうかの判定（案1-2）は、この減速より**前**の velocity で行われる。初速の計算は減速**後**の `|mVelocityFront|`。したがって上昇中踏みつけで3段目に入っても、×0.3 で `v` が下がり TJ初速は下限 19.5 側へ寄る（本節の [Game code推定] を裏付け）。入力なしなら `v = 0` で初速は各段の下限。
> - 種別 7（NPC等の踏み台、`ObjLeapFrogJumpPower(High)`）、6（GP踏みつけ）、8/9（帽子ジャンプ 地上/空中）、10（帽子ばね）も延長0。
>
> — 元ソース: [L237–293](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L237-L293)

- **ラベル操作:** §4.4 の `[Game code推定]`（vYが19.5まで落ちる説明）に「RE裏付け: 一致（Decomp PR #1327）」を付ける。

### 案1-6 (c) 種別13の意味（RE資料の誤り）

- **挿入先:** §4.5.1「踏み切り時」の1行目「jump種別が jump-code床 / Sideflip / 一部の特殊jump」の直後。
- **追記本文:** 「[Decomp PR #1327 / Matching] 数えない種別は 1（`JumpObjectReaction`、jump-code床）・13（**Spin Flower**、`JumpSpinFlower` nerve）・16（Sideflip、`JumpTurn`）。差異: LunaKit RE `states.md` §3.2 は種別13を「しゃがみ系 `SquatJumpPower`」[推定] としているが、decompでは13はSpin Flowerで `SquatJumpPower` を使うのは14（Backflip）だけ。RE側の意味付けを退ける。」— 元ソース: [L122–133, L177–213](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L177-L213)

### 案1-7 (a) Backflip / Sideflip の初速（§3.11）

- **挿入先:** §3.11 表の直後。
- **追記本文:**

> [Decomp PR #1327 / Matching] Backflip（`exeJumpBack`）: 初frameに velocity = −(水平Facing × `SquatJumpBackPower` + gravity × `SquatJumpPower`)（= 後方5・上32）、以後 `moveParallelJump(SquatJumpMovePowerFront ×2, Side, SquatJumpMoveSpeedMax, SquatJumpGravity, FallSpeedMax)`。Sideflip（`exeJumpTurn`）: 初frameに向きを `turnJumpAngle`（Run側が渡す）へ回し、velocity = その水平方向 × `TurnJumpVelH` − gravity × `TurnJumpPower`、以後 `moveDivingJump(TurnJumpAccel, TurnJumpBrake, TurnJumpVelH, 0, TurnJumpSideAccel, …)`。表の数値はこの経路と一致。Sideflipになる切り返し条件はRun側（`PlayerStateRunHakoniwa`、未実装）で、依然 [未RE]。— 元ソース: [L864–901, L1004–1049](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L864-L901)

- **ラベル操作:** §3.11 に `RE裏付け: 一致（Decomp PR #1327）`。Sideflip条件の `[未RE]` は残す。

### 案1-8 (b) 着地時の水平速度の頭打ち（§4.5.1 or §3.8）

- **挿入先:** §3.8 の [Game code 1.0.0] 段落の後。
- **追記本文:** 「[Decomp PR #1327 / Matching] Jump stateが着地で終わるframeに、水平速度を `min(現在の水平速度, AirMoveControl の上限値)` に切り詰めてから kill する（上限値のメンバーはdecompで未命名 `get_64()`）。何の値が入るかは `PlayerActionAirMoveControl` 側の解析が必要で [未RE]。」— 元ソース: [L654–661](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L654-L661)

注（PR側の疑問点、本文には入れない）: 無名helper `getNormalMaxSpeed` が `is2DModel() ? NormalMaxSpeed : NormalMaxSpeed2D` と逆に見える（Matchingなので命名か意図の問題）。壁接触減衰の第5引数に効く。

---

## 2. HackCap（PR #1415、CI FAILURE・中核はWip）

### 案2-1 (b) 投げの直線部分の運動（§8.0「効果」/ §8.1）

- **挿入先:** §8.1 の「RE裏付け: 名前のみ一致…」の後。
- **追記本文:**

> [Decomp PR #1415 / Wip（getterはMatching）] [要再検証] 通常の投げ（`ThrowStart` → `Throw` → `ThrowBrake` → `ThrowStay`）:
> - `ThrowStart`: 初速 `v = getThrowSpeed()`、到達距離 `R = getThrowRange()`、減速frame数 `T = getThrowBrakeTime()` から、減速度 `v/T` と等速frame数 `N = (int)((R − (v·T − ½·(v/T)·T²)) / v)` を計算し、`velocity = 投げ方向 × v`。
> - `Throw`: step < N の間は等速。毎frame「投げ方向以外の成分 ×0.94」。step ≥ N で `ThrowBrake`。
> - `ThrowBrake`: 毎frame `−v/T` を投げ方向に足す（×0.94も同じ）。速度0・逆向き、または step ≥ `BreakTime`（水中 `[水中]ブレーキ時間`、転がし系は `[転がし投げ]ブレーキ時間[上/下]`）で `ThrowStay`。
> - `ThrowStay`: `EndpointStopTime`（端点停止時間）の間は必ず留まる。その後 Y/X（`isHoldSpinCap`）を離していれば `Return`、holdし続けても `MaxEndpointStopTime`（最大端点停止時間）で `Return`。
>
> 速度・距離・時間の選び方（Matchingのgetter）:
>
> | 条件（上から優先） | 速度 | 距離 | 減速frame |
> |---|---|---|---|
> | 2P協力系フラグ（`_29f`、意味未確定） | 60 | 1200 | 2（stay 3） |
> | 竜巻投げ（`_4d0`、外部ベクトル≠0） | `連続投げ速度` | `[竜巻投げ]到達距離` | 通常 |
> | 転がし投げ（両手・縦優位） | `[転がし投げ]速度` | `[転がし投げ]到達距離[上]`/`[下]` | `…ブレーキ時間[上]`/`[下]` |
> | 水中（水面から30u以上下） | `[水中]最高速度` | `[水中]到達距離` | `[水中]ブレーキ時間` |
> | 3投目（連続投げ） | `連続投げ速度` | `到達距離` | `ブレーキ時間` |
> | 通常 | `最高速度` | `到達距離` | `ブレーキ時間` |
>
> 値はHackCapのActorParam（romfs）で、codeに既定値は無い [未RE: romfs]。投げ途中で水に入る/出ると `changeThrowParamInWater` でparamを切り替え、ブレーキ中なら `Rethrow` へ移る。
>
> — 元ソース: [HackCap.cpp L1022–1198（exeThrowStart）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L1022-L1198) / [L1698–1793（exeThrow / exeThrowBrake）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L1698-L1793) / [L1200–1375（exeThrowStay）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L1200-L1375) / [L4196–4287（getter）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L4196-L4287) / [HackCapThrowParam.h](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCapThrowParam.h)

- **ラベル操作:** §8.11 の「各stateの持続frame・速度・軌道の数値はcode未確認 [未RE]」を「式はDecomp PR #1415（Wip）、数値はromfs ActorParamで [未RE]」に変更。§8.0「未解明」の1項目目（軌道の生成式）を部分解消に。

### 案2-2 (b) Home-able = `ThrowBrake` 開始、Fully Thrown = `ThrowStay` 開始 [推定]

- **挿入先:** §8.1「Discordのstate対応ではhome-able付近を`ThrowBrake`…state名は要current code確認」の直後。
- **追記本文:**

> [Decomp PR #1415 / Wip] HCTの処理 `tryAppendAttack()` を呼ぶのは `exeThrowBrake`・`exeThrowStay`・`exeThrowRollingBrake` だけで、等速の `exeThrow` と `exeThrowSpiral`・`exeThrowTornado` からは呼ばれない。したがって **HCT可能になるのは早くても `ThrowBrake` の開始から**で、Discordの「home-able ≈ ThrowBrake、fully thrown ≈ ThrowStay」という対応と合う。§8.2の Fully Thrown − Home-able は Single 10 / Double 10 / Motion 10 / Triple 10 / Up 5 / Down 30 で、通常投げの `ブレーキ時間` が10、転がし[上]5・[下]30 なら説明できる [Game code推定: romfs値は未確認]。ただし `tryAppendAttack` は最初に `HackCapStateThrowStay::isEnableAppendAttack()`（未実装）を見るので、追加の条件があり得る [未RE]。

- **ラベル操作:** §8.1 の「各nerveとhome-able / fully thrownの対応は [未RE]」→「Decomp PR #1415（Wip）で構造を確認、romfs値と `isEnableAppendAttack` は [未RE]」。§8.7「HCTが可能な期間…未解析 [未RE]」も同様に部分解消。

### 案2-3 (b) カーブ（斜め投げ）の効き方

- **挿入先:** §8.0「片手の振り（MCCT）の左右とカーブ角」の `[Game code推定] カーブ角と左右の値はCappyの発射処理へ渡されるが、軌道への効き方…[未RE]` を置き換え。
- **追記本文:**

> [Decomp PR #1415 / Wip] [要再検証] `addCurveOffset()`（`Throw`・`ThrowBrake`・`ThrowTornado` で毎frame）が横ずれを足す:
> - 投げ始めからの移動距離を `s`（毎frame `|velocity|` を加算）、到達距離を `R` として、毎frame `40·sin(180°·min(1,(s+v)/R)) − 40·sin(180°·min(1,s/R))` だけ位置を直接ずらす（velocityは変えない）。最初の1frameはずらさない。**横ずれの形は振幅40uの半波（`R/2` で最大40u、`R` で0へ戻る）**。累積は `40·[sin(π·min(1,s_end/R)) − sin(π·v₁/R)]`（`v₁` = 1frame目の速度）になり、最後まで飛べば最初の1frame分だけ逆側に残る [Game code推定: 式からの計算]。
> - ずらす向き: 投げ方向 × 上方向 の横ベクトルを、投げ方向を軸に `−mRotateZ` 度回したもの。符号 `_264` = 片手の向き `x > 0` なら −1、それ以外 +1。**ボタン投げ（片手の向きなし）は `_264 = 0` で横ずれなし**。
> - カーブ角（6〜70°、§8.0）は `startThrow` の引数 `paramF` として渡り、`HackCapJointControlKeeper::mRotateZ` に入ると読める。つまり**カーブ角は横ずれの量ではなく、横ずれの面を投げ方向まわりに傾ける角度**（0°なら水平に40u、70°なら水平成分 40·cos70° ≈ 13.7u・垂直成分 ≈ 37.6u）[Game code推定]。ただしPRの `startThrow`（Wip）では `mRotateZ = paramF` が片方の分岐（2P系フラグ `_2a0[1]` 側）にしか無く、通常投げで本当に入るかは未確定 [未RE]。
> - Discordの「上下MCCTが左右に約10.332uずれる」との数値対応は、`R`・`v₁`（romfs）が分からないので未確認 [未RE]。
>
> — 元ソース: [HackCap.cpp L3085–3119（addCurveOffset）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L3085-L3119) / [L595–694（startThrow）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L595-L694)

### 案2-4 (b) 投げの種類とnerveの対応（Up / Down / Spin / 竜巻）

- **挿入先:** §8.0「種類一覧」直後の `[Game code推定] Up/Down/Spin throwとアニメ名…の対応は…推定（軌道は未解析）。[未RE]` を置き換え。§8.2.1 末尾の同種の `[Game code推定]` も。
- **追記本文:**

> [Decomp PR #1415 / Wip（`isThrowTypeSpiral/Rolling` はmaster Matching）] `startThrow` は両手の向き（型）を `_268` に入れ、`exeThrowStart` が次のnerveへ振り分ける:
>
> | 型（両手の向き） | Cappy側 | 動き |
> |---|---|---|
> | 横優位（Spiral、`DoubleRight/Left`） | `ThrowSpiral` | Mario周囲の回転（案2-5） |
> | 縦優位・上（Rolling[上]、`DoubleUp`） | `ThrowRolling` → `ThrowRollingBrake` | 投げ方向を**上**に向け直して投げる。`[転がし投げ]…[上]` のparam |
> | 縦優位・下（Rolling[下]、`DoubleDown`、GP cancel投げ） | 同上 | 投げ方向を**下**にし、地面を転がる（`rollingGround`）。地面が近い（`groundHeight ≥ 半径`）ときはMarioの位置から開始。`[転がし投げ]…[下]` のparam |
> | 外部ベクトル≠0（RE資料の `vec52`） | `ThrowTornado` | 竜巻投げ。`[竜巻投げ]到達距離`/`最高到達距離`/`反射時間`。どの入力で立つかは [未RE] |
> | それ以外（ボタン・片手） | `Throw` | 案2-1、片手は案2-3のカーブ |
>
> これでUp = 転がし[上]、Down = 転がし[下]、Spin = Spiral の対応は推定からソース裏付けへ上がる（ただしWip）。

### 案2-5 (b) Spin throwの軌道とHCT不可

- **挿入先:** §8.0 の [Wiki] Spinthrow 段落の後。
- **追記本文:**

> [Decomp PR #1415 / Wip] [要再検証] `exeThrowSpiral`: 中心は毎frame「Marioの位置 + 上方向×投げる高さ」（Marioに追従）。step 0〜9 は半径 `min(60·(step+1)+175, 750)` の目標点へ向かい、step 9 以降は半径 `min(50 + 6·k, 450)`・角速度 19°/frame（k = step−9）の円へ8frameかけて easeOut で移る。速度は1frame最大200u。step 9 で尾の当たり判定 `SpiralTail1〜5`（各40u間隔でMarioへ向かって並ぶ）を有効化。**step+1 ≥ 105 で `Return`**（2P系の条件では `ThrowStay`）。`tryAppendAttack` を呼ばないので**HCT不可**（Wiki・§8.7と一致）。Wikiの「楕円で1周した後、半径が徐々に広がる円」と形は整合する。— 元ソース: [L1980–2089](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L1980-L2089)

- **ラベル操作:** §8.0「未解明」の「Spin throwでHCTできない理由」を解消（Wip付き）。

### 案2-6 (b) HCTの方向・距離

- **挿入先:** §8.7 の [Game code 1.0.0] 箇条書きの後。
- **追記本文:**

> [Decomp PR #1415 / Wip（`getThrowRangeAppend` はMatching）] [要再検証] `tryAppendAttack`: 振り方向（`getCapThrowDir`）の縦成分を「投げの上方向」、横成分を「投げ方向×上」の軸に割り当て、カメラ向きで左右を反転補正した方向へ、まず距離250u・角度条件(90°/80°)、なければ(180°/180°)で最も近いtargetを探す。targetがあればその位置へ、無ければ**縦横のうち大きい方の成分だけの方向**（上下左右の4方向）へ、さらに**スティック入力中なら元の投げ方向を足した斜め前**へ向ける。`ThrowAppend` では速度 `getThrowSpeedAppend()`（通常は `最高速度`、3投目・竜巻は `連続投げ速度`）で `floor(距離/速度)` frame進み、`Return`。距離は**target有り 500u / 無し 300u**（`sThrowRangeAppend`）。— 元ソース: [L4772–4864](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L4772-L4864) / [L2710–2753](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L2710-L2753) / [L106–113（テーブル）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L106-L113)

### 案2-7 (a)+(b) HackCapのnerve一覧（§8.11）

- **挿入先:** §8.11 の nerve列挙の後。
- **追記本文:** 「[Decomp PR #1415 / Matching（nerve実行関数）] nerveは22個: Catch, ThrowStay, Hide, Return, LockOn, Rebound, Hack, SpinAttack, **ThrowStart**, Rescue, **TrampleReturn**, **ThrowTornado**, **ThrowSpiral**, ThrowRolling, Throw, ThrowBrake, Rethrow（実行関数は Throw と共用）, ThrowAppend, ThrowRollingBrake, **Trample**, TrampleLockOn, **Blow**（太字が本節に無かったもの）。`getFlyingSpeedMax`（Matching）は `isThrow() || Return || Rebound` の間、投げ速度と同じ選び方の値を返す。」
- **ラベル操作:** §8.11 注「nerve名は…[未検証]」を「Decomp PR #1415 で確認」に変更。

### 案2-8 (c) `startThrow` 第1引数の意味

- PRは第1引数を `isSeparate` と命名しているが、RE資料 `CapThrow.md` §2.4（[検証済み]）は `mContinuous`（3投目）を渡すとしている。PR内でもこのフラグ（`_29e`）が立つと `連続投げ速度` と `FlyingWaitCapCatch` アニメを使うので、**内容はRE資料（3投目フラグ）を採用**。名前の統一は別担当へ。本文には「3投目（連続投げ）フラグ」と書く。

---

## 3. その他（照合済みだが本文変更は小さい）

### 案3-1 (a) PR #1205 はMarioのRunではない

- PR #1205 の `PlayerStateRun2D3D` は `PlayerStateRun`（Pivot/Run/Brake/Turnのnerveと `tryTurnJump`）を包むだけのwrapper。Marioの `PlayerActorHakoniwa` が持つのは `PlayerStateRunHakoniwa2D3D`（master `PlayerActorHakoniwa.h:282`）で別クラス。**§3.1・§3.2・§3.11 への反映は無し**。Sideflip条件・brakeは引き続き [未RE]。

### 案3-2 (a) PR #1410 Wait: nerve一覧だけ

- **挿入先:** §3.7 末尾の `[未RE]` の後に1行。
- **追記本文:** 「[Decomp PR #1410 / Matching] `PlayerStateWait` のnerveは Wait / LandStiffen / Land / WaitConnect2D / Snooze系 / Sleep系 / Relax系 / AreaAnimWait / AreaAnimTurn / RequestAnimWait。着地の硬直（Land / LandStiffen）がWait state内のnerveであることは確認できたが、exe本体は未実装で、Waiting-state coyoteの処理は依然 [未RE]。」— 元ソース: [PlayerStateWait.cpp](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1410/files/src/Player/PlayerStateWait.cpp)

---

## 4. 一覧

| 案 | 分類 | MASTER § | ラベル | 確度 |
|---|---|---|---|---|
| 1-1 | c（解消） | §4.2, §4.3 | 差異 → 一致 | 高（Matching + master Matching） |
| 1-2 | a | §4.5, §4.5.1, §4.8 | §4.8 `[未RE]` 外す | 高 |
| 1-3 | b | §4.5.1 | 新規 | 高 |
| 1-4 | b | §4.5.1, §4.1 | 新規 | 高 |
| 1-5 | a+b | §4.4 | [Game code推定] に裏付け | 高 |
| 1-6 | c | §4.5.1 | RE資料の種別13を退ける | 高 |
| 1-7 | a | §3.11 | 裏付け（Sideflip条件は未RE） | 高 |
| 1-8 | b | §3.8 | 新規（上限値は未RE） | 中 |
| 2-1 | b | §8.1, §8.11 | 部分解消 | 低〜中（Wip、getterはMatching、CI失敗） |
| 2-2 | b | §8.1, §8.7 | 部分解消 | 低〜中 |
| 2-3 | b | §8.0 | 部分解消（mRotateZ経路は未確定） | 低 |
| 2-4 | b | §8.0, §8.2.1 | 推定 → 裏付け | 中 |
| 2-5 | b | §8.0, §8.7 | 部分解消 | 低〜中 |
| 2-6 | b | §8.7 | 部分解消 | 低〜中 |
| 2-7 | a+b | §8.11 | [未検証] → 確認 | 中〜高 |
| 2-8 | c | §8.0（本文の呼び方） | RE資料を採用 | 中 |
| 3-1 | a（変更なし） | §3.1, §3.2, §3.11 | — | — |
| 3-2 | a | §3.7 | `[未RE]` 残す | 高（だが中身なし） |

件数: (a) 3（1-2, 1-7, 3-2。3-1は変更なしの確認）、(b) 10（1-3, 1-4, 1-8, 2-1〜2-6、2-7）、(a+b) 1-5 を含む、(c) 3（1-1, 1-6, 2-8）。

### MASTERの `[未RE]` 等で消せる / 残る（`research/re-todo.md` との突き合わせは未着手）

消せる・部分解消:
- §4.8 `parallelizeVec` / `mVelocityFront` の `[未RE]` → 消せる（案1-2）。
- §4.3・§4.5・§4.5.1 の「差異（v の定義・表記）」→ 解消（案1-1/1-2）。
- §8.0「Up/Down/Spinとアニメ名の対応 [Game code推定][未RE]」→ 裏付け（Wip付き、案2-4）。
- §8.0「未解明」: 軌道の生成式（部分）、カーブ角の効き方（部分）、Spin throwでHCTできない理由（解消、Wip付き）。
- §8.1・§8.7「home-able/fully thrown と nerve の対応」「HCT可能期間」→ 部分解消（`isEnableAppendAttack` は残る）。
- §8.11「nerve名 [未検証]」「数値はcode未確認」→ 名前は確認、数値はromfs依存として残る。

残る:
- §3.1・§3.2 走行の加減速・rotation、§3.11 Sideflip条件（`PlayerStateRunHakoniwa` 未実装）。
- §3.7 Waiting-state coyote（Wait exe未実装）。§3.8 CB refreshが戻るstate。
- §8.0 Down throw後の再投げ不可期間、STAS中のセンサー個数、10.332uとの数値対応。§8.3 RF中の投げ値、§8.4 壁停止30°、§8.8 Cap Return Spin。
- HackCapの数値（ActorParam、romfs）全般。

---

## 5. 未着手（指示により打ち切り）

- PR #1404（Library/Collision、CI FAILURE、NonMatching 19）・#1201（DynamicCollisionKeeper）・ブランチ `Collider` → §2.6, §2.7, §17〜§21
- PR #1316（PlayerPuppetFunction）→ §24.9 / §27.3
- PR #1411 / #1386（PlayerTrigger）→ Spin後投げ・GP cancel投げのtrigger、§8.0
- PR #1388（`getMoveInputRaw`）・#1241（PlayerHackInputFunction）・#1359 / #1360（capture判定）・#1395（PlayerWetControl）
- ブランチ `PlayerActionTurnControl` → §6
- HackCapの残り: `exeReturn` / `exeRebound`（戻り速度・Cap Return Spin）、`tryCollideWallReaction*`（壁停止30°、§8.4）、`changeThrowParamInWater`、`calcThrowMove`、`exeThrowRolling`（Down throwの転がり・再投げ）、`isEnablePreInput`（NonMatchingMajor）
- PR #1327 の `PlayerActionAirMoveControl.h` / `PlayerTrigger.h` 差分の確認
- `research/re-todo.md` との項目単位の突き合わせ

---

> 件数の訂正（担当エージェントの報告より）: 正しくは全18件、(a) 4件（1-2, 1-7, 3-1, 3-2）、(b) 9件（1-3, 1-4, 1-8, 2-1〜2-6）、(a+b) 2件（1-5, 2-7）、(c) 3件（1-1, 1-6, 2-8）。上の「件数:」行は誤り。MASTERへは未反映（2026-12-07、使用枠不足で中断）。
