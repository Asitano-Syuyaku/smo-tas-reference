# OdysseyDecomp未マージPR → MASTER反映案（入力・capture・puppet・濡れ・旋回）

対象: PR #1316（PlayerPuppetFunction）、#1388（`getMoveInputRaw`）、#1241（PlayerHackInputFunction）、#1359 / #1360（capture判定）、#1395（PlayerWetControl）、作業ブランチ `PlayerActionTurnControl`。書式は [proposal-decomp-prs.md](proposal-decomp-prs.md) に合わせた。MASTERは未編集。

リンクの基点: `https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/`（以下 `PRS/`）。master decompは `https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/`（以下 `ODM/`、`696db2f`）。LunaKit RE資料はMASTERの既存リンクと同じ `0d3eb30` 固定。

---

## 0. 確度とラベル

| PR / ブランチ | CI | 関数の状態（`pr.diff` の `data/file_list.yml` 差分） |
|---|---|---|
| #1316 PlayerPuppetFunction | すべて SUCCESS | 全関数 Matching |
| #1388 `PlayerInput::getMoveInputRaw` | すべて SUCCESS | Matching（PR題は「as NonMatching」だが file_list は Matching）。呼び先 `PlayerInputFunction::getMoveInputStick` は未実装 |
| #1241 PlayerHackInputFunction | すべて SUCCESS | 全関数 Matching |
| #1359 HackerJudgeNormalFall | SUCCESS（reviewable PENDING） | ctor / `reset` / `judge` Matching、**`update` は NonMatchingMinor** |
| #1360 HackerJudgeStartRun | SUCCESS（reviewable PENDING） | 全関数 Matching |
| #1395 PlayerWetControl | すべて SUCCESS | 全関数 Matching |
| ブランチ `PlayerActionTurnControl`（`15901450b6`、commit message `dump`） | PRなし・CIなし | masterの file_list では全関数 **NotDecompiled**。ブランチのソースは変数名 `v12`〜`v103` の逆コンパイル出力そのままで、`calcTilt` は未実装（`CRASH`）、L301 に明らかな転記ミス（`v98.z` の最後の項が `quat.x * v84`。L313 の同じ式は `.z`）がある |

### 案0-1 ラベル定義に作業ブランチを追加

- **挿入先:** MASTER冒頭「`[Decomp PR #n]` の確度の書き分け」表の最終行の後。
- **追記本文:**

> | `[Decomp branch <名前> / Wip]` | OdysseyDecompの作業ブランチ（PRなし）のソース。CIもfile_list上の状態も無い | `[Decomp PR #n / Wip]` と同じ扱い。処理の形は参考になるが、分岐・定数の取り違えがあり得るので数値・条件には **[要再検証]** を併記 |

- **ラベル操作:** 新規。以下の案6-*はこのラベルを使う。

---

## 1. PlayerPuppetFunction（PR #1316、Matching）

前提: PR #1316 の `PlayerPuppet`（`IUsePlayerPuppet`）は、土管・乗り物などMarioを**bind**する物体が `rs::startPuppet(物体のsensor, Marioのsensor)` で取得して操る仕組みで、Marioの state は `Bind`（`PlayerStateBind`）。§24.9・§27.3・§29.8 の **demo puppet**（`startDemoPuppetable`、state `Demo`）とは別物。TP・`/demo` はdemo puppetだけを使うので、**§24.9の表・§27.3は変更不要**。

### 案1-1 (b) Bind中にデモが入ったときの位置・向き（BindKeepDemo）

- **挿入先:** §29.8「**デモ明けのstate**（`endDemoPuppetable`）: Bind中ならBind、…」の段落の直後。
- **追記本文:**

> [Decomp PR #1316 / Matching] Bind中にデモが挟まる場合（bind中のdemo開始/終了の通知 `BindKeepDemoStart` / `BindKeepDemoEnd`）、bindしている側の物体は `rs::tryStartBindKeepDemo` で**開始時のMarioの位置と向き（up / frontから作ったquat）を保存**し、`rs::tryEndBindKeepDemo` で**その姿勢を書き戻し、保存位置へ `resetPosition`** する。デモ明けに Bind へ戻るときのMarioの位置・向きは、デモ中に動かされても**デモ開始時の値に戻る**。`endDemoPuppetable` が Bind中に `sendMsgBindKeepDemoEnd` を送るのはこの書き戻しのため。どの物体がこの仕組みを使うか、`BindKeepDemoStart` を誰が送るか（event flowのnode名 `BindKeepDemoStart` は存在する）は [未RE]。
>
> 元ソース: [PlayerPuppetFunction.cpp L135–170](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1316/files/src/Util/PlayerPuppetFunction.cpp#L135-L170)

### 案1-2 (b) Bindの終わり方と、終了後のForceRun

- **挿入先:** §29.8 の案1-1の後（またはAppendix D「Regaining Control」の [Game code 1.0.0] 段落の後に同文）。
- **追記本文:**

> [Decomp PR #1316 / Matching] bindの終了は物体側が4種類から選ぶ: 地上で終わる（`setBindEndOnGround`）、jumpで終わる（`setBindEndJump(終点, 終了までのframe数)`）、wall jumpで終わる（`setBindEndWallJump(終点, frame数)`）、帽子投げで終わる（`setBindEndCapThrow`）。それぞれの後にMarioがどのstateで再開するかは `PlayerStateBind` 側で [未RE]。
>
> さらに物体は `rs::setForceRunAfterEndBind(frames, speed)` で、**bind終了後 `frames` frameのForceRun**（Rocket Flowerと同じ `PlayerCounterForceRun`、1 frameに1ずつ減る）を設定できる。ForceRun中は次が効く（いずれも Matching のソース）:
>
> | 項目 | ForceRun中 |
> |---|---|
> | 通常jumpの初速 | `JumpPowerForceRun`（既定18）。段数・速度に関係なく（§4.3のRF行と同じ） |
> | 空中の速度上限 | `max(JumpBaseSpeedMax, speed)` |
> | 走り出し | stickが無くても Run 判定が立つ |
> | Crouch / 直接Roll / 壁つかまり（WallCatch・WallKeep） | 不可 |
>
> どの物体がこれを使い、`frames`・`speed` に何を渡すかは [未RE]（master decompに呼び出し元なし）。
>
> 元ソース: [PlayerPuppetFunction.cpp L264–312](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1316/files/src/Util/PlayerPuppetFunction.cpp#L264-L312) / [master PlayerCounterForceRun.cpp L7–14](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerCounterForceRun.cpp#L7-L14) / [PR #1327 PlayerStateJump.cpp L84–93, L417–422](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L84-L93) / master [PlayerJudgeStartSquat.cpp L13](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeStartSquat.cpp#L13)・[PlayerJudgeDirectRolling.cpp L27](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeDirectRolling.cpp#L27)・[PlayerJudgeWallCatch.cpp L37](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeWallCatch.cpp#L37)・[PlayerJudgeWallKeep.cpp L39](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeWallKeep.cpp#L39)・[PlayerJudgeStartRun.cpp L19](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeStartRun.cpp#L19)

### 案1-3 (b) Bind中の入力・落下

- **挿入先:** 案1-2の後。
- **追記本文:**

> [Decomp PR #1316 / Matching] Bind中に物体が読む入力はMarioの `PlayerInput` そのもの（入力無効タイマー・stick長0.1の移動判定も同じ）。jumpのtriggerだけは**Marioの先行入力judge**（`getJudgePreInputJump` を judge→reset）を使うので、bind中もjumpは先行入力で受け付けられる。帽子投げは `isTriggerSpinCap`、振りは左右どちらかの手のswing trigger。bind中に物体が落下させるときの重力は `addPuppetVelocityFall`: 毎frame `velocity += gravity × GravityAir`（既定1.5）、落下速度上限 `FallSpeedMax`（既定35）で、Marioの通常の空中値と同じ。
>
> 元ソース: [PlayerPuppetFunction.cpp L314–383, L392–399, L425–430](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1316/files/src/Util/PlayerPuppetFunction.cpp#L314-L399)

### 案1-4 (a) 用語の補足（§24.9・§27.3）

- **挿入先:** §24.9 冒頭段落の末尾。
- **追記本文:** 「ここでいうpuppetは demo puppet（`startDemoPuppetable`、Marioのstateは `Demo`）。土管・乗り物などがMarioを掴む `PlayerPuppet`（stateは `Bind`）とは別で、TP・`/demo` はBindを使わない。Bind中の挙動は§29.8。」
- **ラベル操作:** なし。§24.9「capture対象側の挙動は未解析 [未RE]」・§29.8「puppet開始/終了をゲーム側で誰が呼ぶか [未RE]」は**残る**（PR #1316 はbind側の関数で、demo開始を呼ぶ側ではない）。

---

## 2. 移動入力の生値（PR #1388、Matching）

### 案2-1 反映なし（1行の裏付けだけ）

`getMoveInputRaw` は「入力無効中ならゼロ、それ以外は `PlayerInputFunction::getMoveInputStick(actor, port, 値)`」で、1Pでは第3引数0。LunaKit RE `PlayerInput.md` §3 の `update` 内のstick取得と同じ形（2P協力時だけカメラリセット用タイマーを渡す）。TAS向けの新しい挙動は無い。

- §25.1.1 の「PlayerInput側で再clampされるかは未確認」は、clampするとすれば `getMoveInputStick` 側で、これは未実装なので**残る**（[未RE]）。capture中の `calcHackMovePower`（案3-2）など stick長をそのまま使う処理があるので、STASの√2入力の影響範囲を決めるにはこの関数の確認が必要。`research/re-todo.md` に追加候補。
- 元ソース: [PlayerInput.cpp L484–501](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1388/files/src/Player/PlayerInput.cpp#L484-L501)

---

## 3. capture中の入力（PR #1241、Matching）

### 案3-1 (a) §8.11「capture中の入力はwrapper」の裏付け

- **挿入先:** §8.11「capture中の入力は、jump/action/swingとも**Mario用の判定関数をそのまま呼ぶ**wrapper…[Game code 1.0.0]」の行末。
- **追記本文:** 「RE裏付け: 一致（Decomp PR #1241 / Matching）。capture中の入力関数（`rs::isTriggerHackJump` ほか）は `PlayerHackKeeper::getInput()` の `PlayerInput`（Marioと同じクラス）を読むだけ。capture用の先行入力は jump と action の2つのjudge（`getJudgePreInputJump` / `getJudgePreInputAction`）で、`isTriggerHackPreInput*` は judge が立っていれば reset して真を返す（先行入力の保持frame数は judge 側で [未RE]）。」
- **ラベル操作:** `RE裏付け: 一致` を追加。

### 案3-2 (b) 新しい節 §8.11.1 capture中のスティック入力

- **挿入先:** §8.11 の末尾（元ソース行の後）に新しい小節。
- **追記本文:**

> ### 8.11.1 capture中のスティック入力（1.0.0 code）
>
> [Decomp PR #1241 / Matching] capture対象が使う移動入力は次の5種類。どのcaptureがどれを使うかで、stickの傾き・カメラの効き方が変わる。
>
> | 関数 | 中身 | 傾き（stick長）の効き方 |
> |---|---|---|
> | `rs::calcHackerMoveVec` | `PlayerInput::calcMoveInput(vec, up)`（Marioと同じカメラ基準の3D入力） | 長さを保つ [Game code推定: `calcMoveInputImpl` 未実装] |
> | `rs::calcHackerMoveDir` | 上を正規化（入力なしなら0、偽を返す） | 効かない（向きだけ） |
> | `rs::addHackActorAccelStick(actor, …, accel, up)` | `velocity += calcMoveInput × accel` | **傾きに比例した加速** |
> | `rs::calcHackMovePower` | `|getStickMoveRaw()|`（カメラに関係しない生のstick長） | 倍率として使う |
> | `rs::isOnHackMoveStick` / `isOnHackMoveStickGreater(t)` | `PlayerInput::isMove()`（長さ ≥ 0.1） / 生のstick長 > t | 閾値 |
>
> - **壁に張り付くcaptureの入力**（`rs::calcHackerWallInputVec` / `Dir`）: カメラを使わない。張り付いている面の上方向 `up` に対し、ワールドの上（`ey`）を面へ射影した向きを「上」、`上 × up` を「横」として、`入力 = 横 × stick.x + 上 × stick.y`。前frameの「上」と逆向きになったら反転して連続性を保つ。面が水平（`up` が `ey` と平行）だと「上」が作れず入力は0になる [Game code推定]。どのcaptureが使うかは [未RE]。
> - **RCカー**のアクセルは `getStickMoveRaw().y`（生のstickの上下、カメラ無関係）、ハンドルは `PlayerInput::getRadiconInputSteeringValue`（中身 [未RE]）。
> - **`rs::checkHackerMoveDir(up, dir, degree)`**: 入力方向（正規化）と `dir` が `degree` 以内なら真。入力なしは偽。
> - 入力のポートが違うもの: `getHackGemyLeftStickRaw` / `RightStickRaw` は `PlayerInput` を通さず**メインコントローラーのstickを直接**読む（入力無効タイマーが効かない）。録画系（`isTrigger/HoldRecorder*`）は X=再生、Y=逆再生、B=jump、A=cancel をMarioの入力ポートから直接読む。対象のcaptureは [未RE]。
>
> 元ソース: [PlayerHackInputFunction.cpp L19–109](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1241/files/src/Util/PlayerHackInputFunction.cpp#L19-L109) / [L146–160](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1241/files/src/Util/PlayerHackInputFunction.cpp#L146-L160) / [L308–356](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1241/files/src/Util/PlayerHackInputFunction.cpp#L308-L356)

### 案3-3 (b) capture中の踏みつけjump（§8.11.1 に続けて）

- **挿入先:** 案3-2の節の末尾。
- **追記本文:**

> [Decomp PR #1241 / Matching] captureが敵を踏んだときの跳ね返り（`rs::calcHackerTrampleJumpParam`）は、Marioの踏みつけjump（§4.4、PR #1327）と同じ形で `velocity · gravity < 0`（上昇中）かで分かれる:
>
> | | 上昇中 | 下降中・水平 |
> |---|---|---|
> | 速度の前処理 | 移動入力あり: 重力方向以外を倍率（引数）で縮める / **入力なし: 速度0** | 入力なし: 速度0（入力ありはそのまま） |
> | 初速 | `calcJumpSpeed(|mVelocityFront|, …)`（前方速度で補間） | **jumpボタンhold中なら高い方、離していれば低い方**（引数で渡す値） |
> | 重力・延長 | 引数の重力、hold延長frameあり（引数） | hold/非holdで別の重力、延長0 |
>
> TASでは、下降中に踏んだframeのA/B holdで跳ね返りの高さが決まり、上昇中に踏んだ場合は前方速度で決まる。各captureが渡す値と、どのcaptureがこの関数を使うかは [未RE]。PRの引数名（`fallBrakeRate`・`fallingGravity` 等）は上昇中の分岐で使われていて、名前と意味が合っていない（下の「名前の対応」）。
>
> 元ソース: [PlayerHackInputFunction.cpp L111–144](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1241/files/src/Util/PlayerHackInputFunction.cpp#L111-L144)

### 案3-4 (b) Joy-Con 2本持ちかで変わるcapture入力（§28 または §25.2）

- **挿入先:** §28 の「[Game code 1.0.0] capture側の振り利用: …IceClimber。…」の段落の後。
- **追記本文:**

> [Decomp PR #1241 / Matching] `al::isPadConnectedJoyPadDouble()`（Joy-Con 2本持ち）で入力の経路が変わるcapture入力:
>
> | 関数 | 2本持ち | それ以外 |
> |---|---|---|
> | `isTriggerFlutter(t)` | **左右両方のJoy-Conを同じframeに振る**（ボタンでは出ない） | メインコントローラーの振り、**または A/B・X/Y のtrigger** |
> | `isTriggerIceClimberClimbLeft/Right` | 左手/右手の振り | ZL / ZR |
> | `isTriggerIceClimberFall` | jump または action のtrigger | jump のtriggerのみ |
> | `getPoleJumpPadAcceleration` | 2本目（index 1）の加速度 | メインコントローラーの加速度 |
>
> STASでどのコントローラー種別として扱われるかで、これらのcaptureの入力手段が変わる。Flutter / IceClimber / PoleJump がどのcaptureかは [未RE]。
>
> 元ソース: [PlayerHackInputFunction.cpp L373–433](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1241/files/src/Util/PlayerHackInputFunction.cpp#L373-L433)

- **ラベル操作:** なし（新規）。

---

## 4. capture判定（PR #1359 / #1360）

### 案4-1 (b) capture中の落下猶予（coyote）5f と走り出し判定（§8.11.2 新設）

- **挿入先:** 案3-2の §8.11.1 の後に新しい小節。§3.4 Running Coyote の末尾にも1行「captureの落下猶予は§8.11.2」。
- **追記本文:**

> ### 8.11.2 capture中の落下猶予と走り出し判定（1.0.0 code）
>
> [Decomp PR #1359 / Matching（`update` は NonMatchingMinor）] `HackerJudgeNormalFall(actor, fallFrame)` は、接地していないframeを連続で数え（接地で0に戻る、上限 `fallFrame`）、**`fallFrame` frame連続で非接地になったframeに落下判定が立つ**。それまでの非接地frameは地上のstate（Wait / Walk等）のままで、そのstateからのjump等を受け付ける（capture版の coyote time）。stateに入った最初のframeで数え直す（`resetJudge`）。
>
> master decompで確認できる使用例はすべて `fallFrame = 5`（Parabones `KaronWingStateHack`、Gamane、アナグラムの文字 `AnagramAlphabetCharacter`）。つまりこれらのcaptureは**足場から出て4 frameは地上state、5 frame目に落下state**へ移る。[要再検証]（`update` が NonMatchingMinor。数え方の形は master の利用側とも整合）
>
> [Decomp PR #1360 / Matching] `HackerJudgeStartRun` は「接地中」かつ次のどれかで真: (1) 移動入力あり（stick長 ≥ 0.1）、(2) ForceRun中、(3) skate系の地面code上で自動走行（速度閾値 > 0 のとき `rs::isAutoRunOnGroundSkateCode`）。ただしPRのクラスには (2)(3) を設定する手段が無く、上の3つの使用例では**実質 (1) だけ**。
>
> 使用例（master、Matching）:
>
> | capture | 地上 | 着地 |
> |---|---|---|
> | Parabones | Walk: 水平速度を毎frame `×(Walk開始から12fで0→0.7へease)` してから `TurnControl後の向き × 4 × stick長`（`calcHackMovePower`）を加える。向きの変え方は §6.5 の `PlayerActionTurnControl`（設定 1°/135°/10°/25°、20/1/10f） | 着地frameに走り出し判定が立てばWalk、立たなければLand（velocity 0、10f経過後にstickでWalk） |
> | アナグラムの文字 | Move: 加速 2、Y/X hold で 4、振ってから60fは +2（毎frame `×0.7`、`addHackActorAccelStick` なので stick長に比例） | 接地で走り出し判定→Move、なければWait |
>
> 元ソース: [HackerJudgeNormalFall.cpp L12–30](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1359/files/src/Player/HackerJudgeNormalFall.cpp#L12-L30) / [HackerJudgeStartRun.cpp L12–24](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1360/files/src/Player/HackerJudgeStartRun.cpp#L12-L24) / [HackerJudgeStartRun.h L17–33](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1360/files/src/Player/HackerJudgeStartRun.h#L17-L33) / [master KaronWingStateHack.cpp L71–116](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Enemy/KaronWingStateHack.cpp#L71-L116)・[L264–358](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Enemy/KaronWingStateHack.cpp#L264-L358) / [master AnagramAlphabetCharacter.cpp L60–61, L224–300](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/MapObj/AnagramAlphabetCharacter.cpp#L224-L300) / [master Gamane.cpp L88](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Enemy/Gamane.cpp#L88)

- **ラベル操作:** 新規。他のcapture（Goomba・Cheep Cheep等）が `HackerJudgeNormalFall` を何frameで使うかは [未RE]（`research/re-todo.md` に追加候補）。

---

## 5. 濡れ（PR #1395、Matching）

### 案5-1 (a)+(b) 濡れは見た目と材質codeだけ

- **挿入先:** §4.10 の「ホウスイの**水弾・移動跡は水面判定を持たない**。水弾は見た目の濡れ表現と…」の行末。§16 冒頭にも1行「濡れ状態は移動に影響しない（§4.10参照）」。
- **追記本文:**

> RE裏付け: 一致（Decomp PR #1395 / Matching）。`PlayerWetControl` は濡れカウンターを持ち、入水・濡れsensor（ホウスイの水弾など）・重い着地の水たまりで **480** に、水面・水たまりRoll・森の滝では毎frame10ずつ、水しぶきでは2ずつ480へ近づける。1frameに1減り、**180以上か「濡れ」areaの中なら `isWet`**。カウンターから決めるのはモデルの質感（`force_roughness` 0.25〜1.0）と濡れeffectだけで、Cappy側は `isWet` を材質code（`al::updateMaterialCodeWet`、足音・effect用 [Game code推定]）へ渡す。PR内に速度・jump・判定を変える処理は無い。Mario本体の `isWet` の利用先は [未RE]。— 元ソース: [PlayerWetControl.cpp L11–129](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1395/files/src/Player/PlayerWetControl.cpp#L11-L129) / [PR #1415 HackCap.cpp L1802–1807](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L1802-L1807)

- **ラベル操作:** `RE裏付け: 一致` を追加。TASへの影響は無し。

---

## 6. PlayerActionTurnControl（作業ブランチ、Wip扱い）

前提（**ブランチではなく既存RE・master Matchingで確認できる部分**）:

- [Game code 1.0.0]（LunaKit RE の逆アセンブル）: **空中の移動制御 `PlayerActionAirMoveControl` が ctor で `PlayerActionTurnControl` を作り**、内部flag 2つ（decomp仮名 `_88`・`_89`）を立て、`setup(JumpTurnAngleStart, JumpTurnAngleFast, JumpTurnAngleLimit, JumpTurnAngleFastLimit, JumpTurnAccelFrame, JumpTurnAccelFrameFast, JumpTurnBrakeFrame)` を呼ぶ。`setup` のたびに `reset`、毎frameの `update` で `TurnControl::update` を呼び、その結果を空中の姿勢（`slerpSkyPoseAir` 等）に使う。既定値は **1° / 135° / 6° / 25° / 20f / 1f / 10f**（PlayerConst既定値、romfs実値とは別）。
- [Game code 1.0.0]（master Matching）: Crouch Walk（`PlayerStateSquat::exeWalk`）も同じクラスを `setup(RoundMinDegree 0.5, 180, SquatWalkTurnSpeed 30, 30, SquatWalkTurnFrame 10, 1, 10)` で使い、`_88` を立てる。
- 地上のRun（`PlayerActionGroundMoveControl` が `mTurnCtrl` を持つ）の設定値と、Pivot（別クラス `PlayerActionPivotTurnControl`）は未確認。

以下の `update` の中身はブランチ（逆コンパイル出力）だけが根拠なので、全体が **[Decomp branch PlayerActionTurnControl / Wip] [要再検証]**。

### 案6-1 (a)+(b) 新しい節 §6.5 空中・Crouch Walkの旋回の式

- **挿入先:** §6.4 の後に新しい小節 §6.5。
- **追記本文:**

> ### 6.5 空中・Crouch Walkの旋回（`PlayerActionTurnControl`）
>
> [Game code 1.0.0]（設定値。上の前提）+ [Decomp branch PlayerActionTurnControl / Wip] [要再検証]（毎frameの式）
>
> 角速度を `ω`（°/frame）、現在のFacing（`up` に垂直な面へ射影）と入力方向のなす角を `θ`、stick長の係数を `k = clamp(|入力| / 0.8, 0.25, 1)` とする。設定値の名前は `Start` / `Fast` / `Limit` / `FastLimit` / `AccelFrame` / `AccelFrameFast` / `BrakeFrame`。毎frame:
>
> ```text
> // 入力なし: Facingは変えず、ω -= Limit / BrakeFrame（0未満にはしない）。stick履歴は消す
> if θ < Start:            ω = brake(ω, Limit / BrakeFrame)            // 向きが合っている
> elif θ ≥ Fast:           ω = min(ω + FastLimit / AccelFrameFast, FastLimit)
> elif ω ≥ k·Limit:        ω = brake(ω, FastLimit / BrakeFrame)        // 上限超過の減衰
> else:                    ω = min(ω + k·Limit / AccelFrame, k·Limit)
> Facing = 入力方向へ最大 ω 度だけ回す（行き過ぎない）
> ```
>
> 空中の既定値を入れると:
>
> | 量 | 式 | 空中（Jump系） | Crouch Walk |
> |---|---|---|---|
> | Quickturnになる角度 | `Fast` | **135°** | 180°（真後ろのみ） |
> | Quickturnの角速度 | `FastLimit`、`AccelFrameFast`=1 なので1frameで到達 | **25°/fr** | 30°/fr |
> | 上限超過時の減衰 | `FastLimit / BrakeFrame` | **2.5°/fr²** | 3°/fr² |
> | 通常の加速 | `k·Limit / AccelFrame` | **0.3°/fr²**（k=1） | 3°/fr² |
> | 通常の上限 | `k·Limit` | **6°/fr**（k=1） | 30°/fr |
> | 向きが合っている（θ < Start）・入力なしの減衰 | `Limit / BrakeFrame` | **0.6°/fr²** | 3°/fr² |
>
> **stickの倒し具合:** 通常の加速と上限は `k` 倍（stick長0.8以上で最大、最小は0.25倍）。Quickturn（θ ≥ 135°）は `k` に関係なく25°/fr。
>
> **stickを回す入力**（前frameの入力方向との角を `δ`、直近5frameの `δ` の平均を `δ̄` とする。前frameとの差が70°以上なら履歴を消す）:
> - **逆回し（counter-rotate）:** stickを今の回転と逆向きに `δ` 回すと、そのframeの加減速の前に、`δ < max(Start, ω)` なら `ω` を `δ` だけ減らし、そうでなければ **`ω = 0`**。
> - **回し続け（Revolving）:** stickを今の回転と同じ向きに回していて、Facingから見た最短の回転方向が逆になった（stickがFacingより180°以上先へ行った）とき、`δ̄ > 10°` か `δ > 3°` なら、最短方向ではなく**stickを回している向きへ `ω` だけ回り続ける**。入力がFacingの真後ろ（ほぼ180°）のときも回転軸は同じ規則で決まる。
>
> **Facingが大きく傾いているとき（空中のみ）:** Marioの `up` と重力の逆向きのなす角が85°を超えると（`_89` が立っている空中だけ）、Facingは入力方向へ**即座に一致**し、`ω = FastLimit`。入力なしなら今のFacing（`up` が下向きなら反転）。Skew中のQuickturn不可の例（§6.3）と関係するかは未確認。
>
> **Crouch Walkの移動方向:** 入力がFacingから95°超（`isOppositeDir`）で、stick履歴が無い（Walkに入った最初のframe等）か stickがほぼ止まっている（`δ̄ ≤ 1°`）間は、**velocityの向きは入力方向へ即座に切り替わり**、Facingだけが上の式で回る。それ以外はvelocityの向き = 旋回後のFacing。速さは常に `SquatWalkSpeed`（3.5）で stick長に依らない（master Matching）。
>
> 注意（ブランチの読みのまま書くと起きること）: 通常範囲で `ω` が上限 `k·Limit` にちょうど達すると、次frameは「上限超過」の枝（`≥`）に入り2.5°/fr²で減る。上限付近で鋸歯状に振れることになり不自然なので、実際の比較が `>` である可能性がある。実機・VCの観測と照合が必要。
>
> 元ソース: [PlayerActionTurnControl.cpp L36–344（`update`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/branch-PlayerActionTurnControl/files/src/Player/PlayerActionTurnControl.cpp#L36-L344) / [L15–25（`setup` の引数順）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/branch-PlayerActionTurnControl/files/src/Player/PlayerActionTurnControl.cpp#L15-L25) / [LunaKit RE `AirMove_ctor.s` L38–89](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/s/state/AirMove_ctor.s#L38-L89)（JumpTurn定数での `setup`） / [LunaKit RE `AirMove_update_isHold.s` L267–317](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/s/state/AirMove_update_isHold.s#L267-L317) / [LunaKit RE `AirMove_setup.s` L202](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/s/state/AirMove_setup.s#L202) / [master PlayerConst.cpp L201–207（JumpTurn既定値）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L201-L207) / [master PlayerStateSquat.cpp L42–45, L190–240](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateSquat.cpp#L190-L240) / [master PlayerActionFunction.cpp L7–27, L43–45（`accel` / `brake` / `isOppositeDir`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerActionFunction.cpp#L7-L45)

### 案6-2 (a) §6.3 Quickturn のWiki値の裏付け

- **挿入先:** §6.3 の [Wiki] 箇条書き（「significant skew中には…」）の後。
- **追記本文:**

> RE裏付け: 一致（定数は [Game code 1.0.0]、式は [Decomp branch PlayerActionTurnControl / Wip] [要再検証]）— 空中の旋回は `PlayerActionTurnControl` に `JumpTurnAngleFast` **135°**・`JumpTurnAngleFastLimit` **25°/fr**・`JumpTurnAccelFrameFast` **1f** が渡され、θ ≥ 135° で1frameに25°/frへ上がる。135°未満になった後の減衰は `FastLimit / JumpTurnBrakeFrame` = 25/10 = **2.5°/fr²**。Wikiの3つの値がすべてPlayerConst既定値から出る。逆回しで回転量を調整できる理由は、stickの逆回し角 `δ` だけ `ω` が減る（`δ` が大きければ0）規則（§6.5）。地上での Quickturn 相当（Run中）が同じ値かは [未RE]。

- **ラベル操作:** §6 冒頭の `[未RE] 本章（…）のrotation処理はRE資料では未解析` を「空中とCrouch Walkの旋回は§6.5（定数は1.0.0 code、式は作業ブランチでWip）。Pivot（`PlayerActionPivotTurnControl`）・Run中の旋回（`PlayerActionGroundMoveControl`）は [未RE]」に変更。

### 案6-3 (a) §6.4 Angular Velocity Storage の観測値の裏付け

- **挿入先:** §6.4 末尾「…current decompで要確認。」の後。
- **追記本文:**

> RE裏付け: 一致（[Decomp branch PlayerActionTurnControl / Wip] [要再検証]）— 観測の数値は空中の既定値で説明できる。`ω` は毎frame**回転の前に**更新され、Facingは「入力方向へ最大 `ω` 度」回るだけなので、targetに着いても `ω` は残る（見た目はclamp、内部は保持）。
> - 118°・`ω`=3 で target 120° → 加速 +0.3（= `JumpTurnAngleLimit 6 / JumpTurnAccelFrame 20`）で `ω`=3.3、回転は残り2°で止まる。
> - 次に target 180° → +0.3 で3.6°回る（123.6°）。
> - target 120° を維持（θ < `JumpTurnAngleStart` 1°）→ `6 / JumpTurnBrakeFrame 10` = **0.6** 減る。次に加速すると `3.3 − 0.6 + 0.3 = 3`。
> - neutral 1f: `ω` は0.6減るだけで0にならない（保持できる）。ただしstick履歴が消えるので、次frameの逆回し・回し続けの判定は働かない。
> - 「逆向き0.3°/frから始まる」: `ω` = 0 から通常加速すると最初のframeは0.3°/fr。
>
> state別の定数: 空中は JumpTurn系（上の値）、Crouch Walkは SquatWalkTurn系（§6.5の表）。Runなど他の地上stateは [未RE]。

- **ラベル操作:** §6.4 の「state別のangular-acceleration constantや…current decompで要確認」を部分解消（空中・Crouch Walkのみ）。

### 案6-4 (a)+(c) §3.3 Crouch Walk

- **挿入先:** §3.3 「**Crouch Walk (`Walk`)**」の箇条書きの後。
- **追記本文:**

> RE裏付け: 一致（[Game code 1.0.0] master `PlayerStateSquat` Matching + PlayerConst既定値）— 角加速度 3°/fr² = `SquatWalkTurnSpeed 30 / SquatWalkTurnFrame 10`、上限30°/fr = `SquatWalkTurnSpeed`、速さ3.5 = `SquatWalkSpeed`（stick長に依らない）。stick長0.8未満では加速・上限が比例して下がる（最小0.25倍）[Decomp branch / Wip] [要再検証]。
> 差異: 「Velocity AngleはFacingへ一致」には例外がある。入力がFacingから95°超で、Walkに入った最初のframe、またはstickをほぼ動かしていない間は、**velocityは入力方向へ即座に向き、Facingだけが回る**（§6.5）[Decomp branch / Wip] [要再検証]。

- **ラベル操作:** `RE裏付け: 一致` と `差異` を併記（Wikiの文は消さない）。

---

## 7. 一覧

| 案 | 分類 | MASTER § | ラベル操作 | 確度 |
|---|---|---|---|---|
| 0-1 | —（定義） | 冒頭ラベル表 | `[Decomp branch … / Wip]` 追加 | — |
| 1-1 | b | §29.8 | 新規（呼ぶ側は [未RE]） | 高（Matching） |
| 1-2 | b | §29.8 / Appendix D | 新規（使う物体は [未RE]） | 高 |
| 1-3 | b | §29.8 | 新規 | 高 |
| 1-4 | a | §24.9 | 用語の補足。§24.9・§29.8 の [未RE] は残る | 高 |
| 2-1 | 反映なし | §25.1.1 | clampの [未RE] は残る | — |
| 3-1 | a | §8.11 | `RE裏付け: 一致` | 高 |
| 3-2 | b | §8.11.1（新設） | 新規 | 高（`calcMoveInput` の長さは推定） |
| 3-3 | b | §8.11.1 | 新規 | 高 |
| 3-4 | b | §28 | 新規 | 高 |
| 4-1 | b | §8.11.2（新設）、§3.4 | 新規。`update` は NonMatchingMinor で [要再検証] | 中〜高 |
| 5-1 | a+b | §4.10、§16 | `RE裏付け: 一致` | 高（TAS影響なし） |
| 6-1 | a+b | §6.5（新設） | 式は [要再検証] | 定数は高、式は低〜中 |
| 6-2 | a | §6.3、§6冒頭 | §6冒頭の [未RE] を部分解消 | 中 |
| 6-3 | a | §6.4 | 「要確認」を部分解消 | 中 |
| 6-4 | a+c | §3.3 | 一致＋差異 | 定数は高、例外は低〜中 |

件数: 案16件（定義1件、反映なし1件を含む）。(a) 4件（1-4, 3-1, 6-2, 6-3）、(b) 7件（1-1, 1-2, 1-3, 3-2, 3-3, 3-4, 4-1）、(a+b) 2件（5-1, 6-1）、(a+c) 1件（6-4）、反映なし 1件（2-1）、定義 1件（0-1）。

### MASTERの `[未RE]` 等で消せる / 残る

消せる・部分解消:
- §6 冒頭「rotation処理はRE資料では未解析」→ 空中とCrouch Walkは部分解消（式はWip）。
- §6.4「state別のangular-acceleration constant…要確認」→ 空中・Crouch Walkは解消（Wip付き）。
- §8.11「capture中の入力はwrapper」→ 裏付け追加。

残る:
- §6.1 Pivot・§6.2 Moving Pivot（`PlayerActionPivotTurnControl`）、Run中の旋回（`PlayerActionGroundMoveControl` の設定値）。
- §24.9「capture対象側の挙動 [未RE]」、§29.8「puppet開始/終了を誰が呼ぶか [未RE]」。
- §25.1.1「PlayerInput側で再clampされるか」（`PlayerInputFunction::getMoveInputStick` 未実装）。
- 新規に生じる [未RE]（`research/re-todo.md` 追加候補）: Bind終了の種類ごとの再開state（`PlayerStateBind`）、`setForceRunAfterEndBind` を使う物体と値、capture先行入力の保持frame、`HackerJudgeNormalFall` の他captureでの `fallFrame`、`calcHackerTrampleJumpParam` / 壁入力 / Flutter / IceClimber / PoleJump を使うcapture、`calcMoveInputImpl`、`PlayerActionTurnControl::update` の実バイナリ照合（特に上限付近の比較 `≥`/`>`）、`TurnControl` の結果 `_69` を空中で使うか。

---

## 8. 名前の対応（[name-map.md](name-map.md) に無いものだけ）

| MASTER / RE資料での呼び方 | decomp（PR・ブランチ）の名前 | 出典 | メモ |
|---|---|---|---|
| demo puppet（`startDemoPuppetable`） と bind中のpuppet を区別していない（RE `demo.md` §「プレイヤー自身のステートマシン」は「デモ側が PlayerPuppet（`rs::…Puppet…` 関数群）で動かす」[推定]） | `PlayerPuppet`（`IUsePlayerPuppet`）は `rs::startPuppet(物体sensor, Mario sensor)` で物体が取得する**bind用**。demo puppetは `PlayerActorHakoniwa::startDemoPuppetable`（nerve `Demo`） | PR #1316 | 名前は同じ「puppet」なので、MASTERでは「demo puppet」「Bind（`PlayerPuppet`）」と書き分ける。デモ用actorが `rs::startPuppet` を使うかは [未RE] で、RE `demo.md` の当該文は [推定] のまま |
| Marioの空中旋回の角速度（MASTER §6.3/6.4 の angular velocity） | `PlayerActionTurnControl::_8`（回転軸 `_18`、前frame入力 `_c`、stick回転角の5frame履歴 `_38`、平均 `_30`、出力の向き `_5c`、flag `_68`/`_69`/`_6a`/`_88`/`_89`） | ブランチ | decomp側が仮名なので統一はしない。`_88`=「逆向き入力でも旋回を続ける」、`_89`=「大きく傾いたら即一致」[Game code推定] |
| （RE資料）`AirMove` の +40 メンバー | `PlayerActionTurnControl*`（decompの `PlayerActionAirMoveControl.h` は `u8 _0[0x33]` 等で未命名） | RE `AirMove_ctor.s` L38–41 | decomp側に名前が無いので統一なし |
| `calcHackerTrampleJumpParam` の引数 | PR名 `fallBrakeRate`・`fallFrames`・`fallingGravity` は**上昇中**の分岐で、`jumpSpeedLow/High`・`jumpGravityLow/High` は下降中の分岐で使われる | PR #1241 L111–144 | 名前と意味がずれている。本文では引数名を使わず「上昇中の倍率・延長frame・重力」と書く |
| Parabones / Gamane / アナグラムの文字の capture | `KaronWingStateHack` / `GamaneHackState`・`Gamane` / `AnagramAlphabetCharacter` | master | 技名・敵名は英語のWiki名で書き、クラス名は根拠として添える |
| `HackerJudgeNormalFall` のメンバー（master `_10` / `_14`） | `mFallFrame` / `mFramesNoCollideGround` | PR #1359 | RE資料には出てこない。参考 |
| `HackerJudgeStartRun` のメンバー（master `_18` / `_28`） | `mCounterForceRun` / `mAutoRunSpeedThreshold` | PR #1360 | 同上 |
