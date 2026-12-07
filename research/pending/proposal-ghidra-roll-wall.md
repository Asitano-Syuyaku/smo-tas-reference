# 反映案: Ghidra 1.0.0 decompile（グループ roll / wall）

作成 2026-12-07。MASTERは編集していない。この案を承認後にMASTER・カテゴリーREADME・`research/re-todo.md` へ反映する。

- 資料: LunaKit `research/re/ghidra100/re100_all.c`（commit `618613e`、SMO 1.0.0、Ghidra 12.1.2）。以下 `re100_all.c#Lx-Ly` は <https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c> の行。
- PlayerConstの読み方: Ghidraの `(**(code **)(**(long **)(this + 0x20) + 0x4e8))()` の `0x4e8` は PlayerConst の vtable offset で、`re-batch2/player-physics/PlayerConst_table.tsv` の `vt_slot` と一致する（例 `0x4e8` = `getSlopeRollingSpeedStart` 20、`0x338` = `getStandAngleMin` 60）。数値はすべてコード上の既定値（通常ステージの実値。romfs BYMLは別、月面は `PlayerConstMoon`）。
- 実行順: stateの `exe` の後に `control`（`al::NerveStateBase::update`、master Matching）。nerveを変えると、そのframeの `NerveKeeper::update` の最後（`tryChangeNerve`）で次のstateの `appear` が走り、新しいnerveの `exe` は次のframeから（master `NerveKeeper.cpp`、`NerveStateCtrl::startState`）。frame数の数え方はこの順序から導いたもの。
- `PlayerStateRolling` のnerve名はシンボルが無い。各exeの遷移先が矛盾なくつながる割り当ては1通りしかなく（例: `UnRoll` の後の nerve を設定するのは `exeUnRoll` だけ）、それで名前を付けた [Game code推定]。
- 主要な主張はすべて decompile 本文（下に行番号）で確認した。Ghidraが呼び出し先を復元できなかった無名関数（`FUN_0047b358` など）は中身を読めていないので、そこに依存する部分は [未RE] か [Game code推定] にした。

---

## Roll・Crouch Slide・姿勢補間（グループ roll）

### 案R1: Rolling stateの内部（nerve・counter）

**疑問**: §11.4「[未RE] Rollの開始処理（`PlayerStateRolling::appear` / `exeStart` / `exeBoostStart`）は decomp master・未マージPRとも NotDecompiled。」/ §11.6「[Game code推定] 閾値0の振りは常に「charged」側に分類される。比較対象のカウンタの意味は未解析」

**挿入先**: §11.1 の末尾（「元ソース: [master PlayerJudgeStartRolling.cpp …]」の段落の後）に新節 `#### 11.1.1 Rolling stateの内部（nerveとcounter）`。

**追記本文**:

> #### 11.1.1 Rolling stateの内部（nerveとcounter）
>
> [Game code 1.0.0]（`PlayerStateRolling` のGhidra decompile。nerve名はシンボルが無く、遷移のつながりから付けた [Game code推定]）
>
> Rollは9つのnerveを持つ。速度を作る処理はnerveで3種類に分かれる。
>
> | nerve | 入る契機 | 毎frameの速度処理 | 主な出口 |
> |---|---|---|---|
> | `Start` | Crouch Roll開始、Roll Boost（成功・失敗とも） | 最初のframeに面の法線方向へ **+12**（`SlopeRollingStartJumpPower`）、以後は坂のRoll処理（§11.2.1） | `RollingStart` animation終了 → `Rolling` |
> | `BoostStart` | GP Roll | 坂のRoll処理（hopなし） | 30 step（`SlopeRollingFrameMinBoost`）→ `Rolling`、Jump |
> | `Rolling` | 上の2つの後、DirectRolling系 | 坂のRoll処理 | Boost、Stand-up、Jump、減速終了（案R5） |
> | `Jump` | Roll中のJump | LJの値（`setupLongJumpVelocity` / `moveDivingJump`。§3.10「Roll中のJumpもLJ」） | 着地（案R3の最後） |
> | `Land` | Roll中Jumpの着地でCrouch hold | 坂のRoll処理 | Boost、Stand-up、Jump、animation終了 → `Rolling` |
> | `UnRoll` | 平地で遅くなった（案R5） | `moveInertiaSlide`（前0.998、横0） | 5 step → `Brake`、Boost、Stand-up、Jump |
> | `Brake` | `UnRoll` の後 | `moveInertiaSlide`（前0.95、横0） | 面に平行な速さ ≤ 10 → Crouchへ、Boost、Stand-up、Jump |
> | `StandUp` | Crouch release | `moveInertiaSlide`（前0.998、横0） | animation終了で終わり |
> | `EndSquat` | `Brake` の後 | — | actorがSquat（Crouch）へ |
>
> Crouch Rollの `Start`（`RollingStart` animation中）では **Boost・Stand-up・Jump（LJ）をどれも判定しない**。GP Rollの `BoostStart` ではJumpだけ判定する。
>
> 毎frame、exeの後に次のcounterを更新する。
>
> ```cpp
> // PlayerStateRolling::control（exeの後）
> if (frame <= max(SlopeRollingFrameMin 45, SlopeRollingReStartInterval 15)) frame++;   // 上限46
> if (nerve != Jump) {
>     if (pressGap <= SlopeRollingReStartCharge 40) pressGap++;     // 上限41
>     if (Roll入力) pressGap = 0;                                   // PlayerJudgeStartRolling::judge
>     sinceCharged = min(sinceCharged + 1, SlopeRollingReStartForce 60);
> } else {
>     pressGap = 0;  sinceCharged = 0;
> }
> ```
>
> 「Roll入力」はRoll開始と同じ判定（接地・Crouch hold・Y/Xの押し下げか振り。強制Roll床ではhold不要、§11.1）。開始時の値は次のとおり。
>
> | 開始のしかた | `frame` | `pressGap` | `sinceCharged` | `tier` | 最初のnerve | 開始時のFacing方向の速さ |
> |---|---:|---:|---:|---:|---|---:|
> | Crouch Roll | 0 | 0 | 0 | 0 | `Start` | 20 |
> | GP Roll | 45 | 40 | 0 | 1 | `BoostStart` | 30 |
> | DirectRolling系（Dive・LJ着地のRoll） | 45 | 40 | 0 | 1 | `Rolling` | 20 |
>
> `frame` はBoostの間隔・Stand-up・減速終了の待ち（案R3〜R5）、`pressGap` / `sinceCharged` / `tier` はBoostの強さ（案R3）に使う。GP RollとDirectRolling系を区別しているのは `PlayerTrigger` のaction trigger（値 0x11 / 8）で、どちらがどの遷移かは呼び出し元から推定 [Game code推定]。DirectRolling系は、60°（`StandAngleMin`）より急な面の上なら上り方向の速度成分を切ってから始める（`setupCutSlideOppositeDir`）。
>
> 強制Roll床の判定が立っている間は、Stand-up・Jump・減速終了が無効になる [Game code推定: judgeの種類は使われ方から]。animationの再生速度は面に沿ったFacing方向の速さ 5〜35 を 0.2〜1.0倍へ線形に写す（`RollingAnimBorderSpeedMin/Max`・`RollingAnimFrameRateMin/Max`、見た目だけ）。
>
> 元ソース: [re100_all.c `PlayerStateRolling::appear` / `control`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L6649-L6862) / [`exeBoostStart` 〜 `exeEndSquat`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L7012-L8108) / [master NerveStateBase.cpp L6–15（exe → control の順）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Nerve/NerveStateBase.cpp#L6-L15)

**ラベル操作**: 新節に `[Game code 1.0.0]`、nerve名・trigger対応に `[Game code推定]`。§11.4の「[未RE] Rollの開始処理…」の段落は案R2で置き換える。

---

### 案R2: Roll開始時の速度と「1f目」（Crouch Roll / GP Roll / DirectRolling / QT Roll）

**疑問**: §11.1「RE裏付け: 一致（定数）… Roll 1f目の処理は [未RE]。」/ §11.4「fixed 30° slopeでもXiivlerは当時exact first-frame roll-boost equationを特定できなかった。」「[未RE] Roll 1f目の処理（`PlayerStateRolling`）はRE資料では未解析。」/ §13「[未RE] 本章のQT Roll（Rolling開始時の向き・速度処理）はRE資料では未解析。」/ §11.1「振りだけを見る別の判定（`isTriggerRestartSwing`）もあり…Rolling中の再加速でどちらが使われるかは [未RE]。」

**挿入先**: §11.4 の2つの `[未RE]` 段落と `[Game code推定] 手掛かり:` 段落を、下の本文で置き換える（既存の [Discord観測] の箇条は残す）。§11.1 の「Roll 1f目の処理は [未RE]」は「Roll 1f目の処理は §11.4」に変える。§13 冒頭の `[未RE]` 行を「Roll開始時の処理は §11.4（[Game code 1.0.0]）」に変える。

**追記本文**（§11.4）:

> [Game code 1.0.0]（`PlayerStateRolling::appear` / `exeStart` / `exeBoostStart` / `restartRolling`）
>
> Rollの開始とRoll Boostは、どちらも「Facing方向の成分だけを床値まで上げる」処理と、次のframeの「hop」の2段で速度を作る。
>
> ```cpp
> // (1) Rollへ移るframeの最後（appear）、またはBoostを判定したframe（restartRolling）
> n = 足元の面の法線（着地したそのframeなら重力の逆 = 真上）;
> f = normalize(Facing を n に垂直な面へ射影);          // 面に沿ったFacing方向
> add = max(floor - dot(velocity, f), 0);              // floor: Crouch Roll・DirectRolling 20、GP Roll 30、Boostは案R3
> velocity += f * add;                                 // Facing方向の成分だけを floor まで上げる。横・法線方向の成分はそのまま
>
> // (2) 次のframe（Start nerveの最初のstep。Crouch RollとBoostだけ。GP Roll・DirectRollingには無い）
> 未解析の補助関数（`SlopeRollingStartSlideSpeed` 1 と面の法線を渡す）;
> velocity += 面の法線（空中なら真上） * 12;              // SlopeRollingStartJumpPower
> 坂のRoll処理（§11.2.1）;                              // 面から離れる向きに動いているので空中側の分岐:
>   //  面に沿った速度を、大きさを保ったまま水平へ組み替え（al::alongVectorNormalH）、
>   //  前の面の法線方向の成分を真上へ移し、重力 1.5 を引く
> ```
>
> - **1f目（Rollへ移るframe）**: Squat（またはRolling）のexeがRollを決めたframeの最後に (1) が走るので、そのframeの移動は「Facing方向だけ床値まで上がった、面に沿った速度」になる。縦のhopはまだ無い。Xiivlerの「horizontal boostは1f目に入るがvertical boostはまだ」と一致。
> - **2f目**: (2) で面に沿った速度が同じ大きさのまま水平へ組み替えられ、`12 − 1.5 = 10.5` の上向き速度が入る。Bowser'sの例「frame1 total 38.735、斜面方向26.55°下向き → frame2 同じ38.735のまま水平化、そこから10.5 vertical」は、(1) が面に沿った向きへ上げること、(2) の組み替えが大きさを保つことでそのまま説明できる。10.5になるには、(2) の最初の補助関数が面の法線方向の成分（接地中の押し付け）を消している必要がある [Game code推定: 補助関数 `FUN_0047b228` は未解析]。
> - 坂の上の1f目の式: Boostなら床値は案R3の `target`、Facingを面へ射影した向きへ上げる。Xiivlerが30°坂で式を特定できなかったのは、(1) が水平ではなく面に沿った速さ（横成分込みの大きさ `h`）で床値を決め、Facing方向の成分だけを上げるためと考えられる [Game code推定]。
> - **GP Roll**（`BoostStart`）: Facing方向の成分を **30**（`SlopeRollingSpeedBoost`）まで上げ、hopは無い。`BoostStart` 中もJump（LJ）はできる。30 step後に `Rolling` へ。
> - **DirectRolling系**: 20まで上げてhopなしで `Rolling` から始まる。
> - **Rolling中のBoostの入力**: Boostを起こすのはRoll開始と同じ判定（Crouch hold + Y/X押し下げか振り、接地中）。`isTriggerRestartSwing`（振りだけを見る判定）は、起きたBoostが振りかボタンかを分けるのに使う（案R3）。ボタンと振りが同じframeなら振り扱い。接地していないとRoll入力にならないので、Boostのhopの滞空中は次のBoostを入れられない。
>
> 元ソース: [re100_all.c `appear`（L6649–6769）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L6649-L6769) / [`exeBoostStart`（L7012–7082）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L7012-L7082) / [`exeStart`（L7153–7234）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L7153-L7234) / [`al::alongVectorNormalH`（L11588–11677）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L11588-L11677) / [master PlayerActionSlopeSlideControl.cpp L122–132（空中側の分岐）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerActionSlopeSlideControl.cpp#L122-L132) / [master NerveKeeper.cpp L17–42（nerve切替とappearのframe）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Nerve/NerveKeeper.cpp#L17-L42)
>
> RE裏付け: 一致（Crouch Roll初速20・+10.5 vertical・1f目にvertical無し、GP Roll 30）。Xiivlerの「frame2で同じ大きさのまま水平化」も一致。

**追記本文**（§13.1 の「Roll開始時、Facing方向forward componentが20未満なら20へbump…」の直後）:

> RE裏付け: 一致（[Game code 1.0.0] `PlayerStateRolling::appear`、§11.4の(1)）。Facing方向の成分だけを20まで上げ、Facingに垂直な成分は変えない。ただし「Facing方向」は**足元の面に沿ったFacing**（着地したそのframeだけは水平面）で、20は面に沿った速さ。Roll Boostも同じ形で、Facingと速度がずれていればBoostでも同じ得がある（§11.6）。

**ラベル操作**: §11.1「Roll 1f目の処理は [未RE]」を削除して §11.4 参照へ。§11.4 の `[未RE]` 2件と `[Game code推定] 手掛かり` を置き換え（補助関数1つは `[Game code推定]` で残す）。§13 冒頭の `[未RE]` を外す。§11.1「どちらが使われるかは [未RE]」→ 解決。

---

### 案R3: Roll Boost（`restartRolling`）の式とcharged判定

**疑問**: §11.6「`charged`と何回目のconsecutive rollかで`multiplier`を決める」「[Game code推定] 閾値0の振りは常に「charged」側に分類される。比較対象のカウンタの意味は未解析…[未RE]」/ §11.3 の床値表 / §11.9「Motion Roll Boostはfailed boostにならず、Large Yellow（29 floor）はmotionでのみ取得」「perfect timingでもboost開始時に1f分のforward decay」

**挿入先**: §11.6 の `[Game code推定] 閾値0の振りは…[未RE]` の段落を下の本文で置き換える（MonsterDruide1のmodelの段落と式はそのまま残す）。§11.3 の表の後に「RE裏付け」1段落を追加。

**追記本文**（§11.6）:

> [Game code 1.0.0]（`PlayerStateRolling::exeRolling` / `exeLand` / `exeUnRoll` / `exeBrake` と `restartRolling`。counterは§11.1.1）
>
> ```cpp
> // Rolling / Land / UnRoll / Brake の exe（Start・BoostStart・StandUpでは判定しない）
> if (Roll入力 && frame >= SlopeRollingReStartInterval /*15*/) {
>     swing   = 振りか（同じframeのボタンと振りは振り扱い）;
>     charged = swing || sinceCharged >= 60 /*ReStartForce*/ || pressGap >= 40 /*ReStartCharge*/;
>     if (charged) { tier = converge(tier, swing ? 3 : 2, 1); sinceCharged = 0; }   // 1段ずつ。ボタンは2まで
>     m = charged ? tier : 0;
>     frame = 0;
>     h      = |velocityの、足元の面に平行な成分|;            // 横成分も含む大きさ
>     target = clamp(h + 6*m, 20, max(20 + 3*m, h));      // ReStartAccel 6、ReStartMaxAdd 3、SpeedStart 20
>     f      = normalize(Facing を面へ射影);
>     velocity += f * max(target - dot(velocity, f), 0);  // Facing方向の成分だけを target まで上げる
>     nerve = Start;                                       // 次のframeに +12 のhop（§11.4）
> }
> ```
>
> **chargedの条件**（`ReStartSwing` 0 は振りの閾値で、振りは常にcharged）:
>
> | 入力 | charged になる条件 |
> |---|---|
> | 振り | 常に |
> | ボタン | **前回のRoll入力（ボタン・振りとも。Boostが起きなかった早押しも含む）から41 frame以上**空いている、または**前回のcharged Boost（Crouch Rollならroll開始）から60 frame以上**たっている |
>
> frame数はexe → controlの順から数えたもの [Game code推定: 数え方]。
>
> **段（tier）**: charged Boostのたびに1段上がり、ボタンでは2で止まり、振りなら3まで上がる。tier 3でボタンのcharged Boostをすると2へ下がる。chargedでないBoostは `m = 0` で、tierは変えない。
>
> | 開始 | 1回目 | 2回目 | 3回目以降 |
> |---|---|---|---|
> | Crouch Roll（tier 0） | 1（White/Gray、23） | 2（Small Yellow、26） | 振り: 3（Large Yellow、29）／ボタン: 2 のまま |
> | GP Roll・DirectRolling（tier 1） | 2（26） | 振り: 3（29）／ボタン: 2 | 同左 |
>
> **床値**（`h` は面に平行な速さ）:
>
> | m | `target` |
> |---|---|
> | 0（unboosted / failed） | `h < 20` なら20、それ以上は `h`（変化なし） |
> | 1 | `h < 14`: 20 ／ `14 ≤ h < 17`: `h + 6` ／ `17 ≤ h < 23`: 23 ／ `h ≥ 23`: `h` |
> | 2 | `h < 8`: 20 ／ `8 ≤ h < 14`: `h + 12` ／ `14 ≤ h < 26`: 26 ／ `h ≥ 26`: `h` |
> | 3 | `h < 2`: 20 ／ `2 ≤ h < 11`: `h + 18` ／ `11 ≤ h < 29`: 29 ／ `h ≥ 29`: `h` |
>
> - 1回のBoostで上がるのは最大 `6m`。Movement Dataの `max(s, 20+3m)` は `h` が十分大きい（m=1なら17以上）ときの形。上り坂などで遅いときは `h + 6m` で頭打ちになる。
> - 上げるのは**Facing方向の成分だけ**で、横の成分は残る。Facingと速度がずれていると、合計は `target` より大きくなる（Boost版のQT Roll）。Rollの向きはFacingが速度へ最大5°/frで追従するので、急な坂で速度の向きが変わり続けるとずれが生まれる（§11.7）。
> - chargedでないBoost（failed boost）も `frame` を0に戻し、`Start`（hop）からやり直す。速度の得は床20だけで、Stand-upと次のBoostが遠のく。
> - **ボタンを早押しすると次が失敗する**: Boostが判定されない時期（`Start` 中、`frame < 15`、空中）のRoll入力でも `pressGap` は0に戻る。ボタンでchargedを取るには前の入力から41 frame空けるか、前のcharged Boostから60 frame待つ。
> - Boostの判定frameでは、exeの最初に坂のRoll処理（平地なら0.998倍）をしてから Boost を判定する。`h ≥ target` なら何も足さないので、その frame の減衰だけが残る（§11.9「perfect timingでも1f分のforward decay」と一致）。
> - **Roll中Jump（LJ）の着地**: Crouchをholdしたまま走れる角度の地面に着地すると、`Land` nerveに入り `frame = 15`・`pressGap = 40` になる。着地の次のframeからBoostでき、そのBoostはボタンでもchargedで、**tierもJump前のまま**残る [Game code 1.0.0]。着地したframeそのものにRoll入力するとchargedが消える（そのframeはBoostを判定せず、`pressGap` だけ0に戻る）。
>
> 元ソース: [re100_all.c `exeRolling`（L7277–7410）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L7277-L7410) / [`restartRolling`（L7413–7508）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L7413-L7508) / [`exeJump`（L7511–7619、着地時の値）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L7511-L7619) / [`control`（L6805–6862）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L6805-L6862) / [master PlayerJudgeStartRolling.cpp L17–35](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeStartRolling.cpp#L17-L35) / [master PlayerInput.cpp L108–127](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerInput.cpp#L108-L127)
>
> RE裏付け: 一致（MonsterDruide1のdecomp model: multiplier 0〜3、`max(h, 20+3m)` と `h+6m` のclamp、Facing方向の不足分を足す）。差異・補足: multiplierは「何回目のconsecutive rollか」ではなく、charged Boostのたびに1段ずつ上がる `tier` で、ボタンは2で止まり、GP Roll・DirectRollingは1から始まる。「chargedでない」はボタンを41 frame以内に再入力した場合（60 frameたてば関係なし）。Wiki・Movement Dataの「Motion Roll Boostはfailed boostにならない」「Large Yellowはmotionのみ」と一致。

**追記本文**（§11.3 の表の後）:

> RE裏付け: 一致（[Game code 1.0.0] `restartRolling`）。ただし各行の `max(s, …)` は、Boost前の面に平行な速さ `s` が十分大きいときの形。Gray（m=1）は `s < 17`、Small Yellow（m=2）は `s < 14`、Big Yellow（m=3）は `s < 11` で床値に届かず `s + 6m`（最低20）になる。どの行になるかは、そのBoostがchargedか・それまでのcharged Boostの回数・振りかで決まる（§11.6）。

**ラベル操作**: §11.6 の `[Game code推定] … [未RE]` を削除して上へ置き換え。§11.6 の `[Discord + decomp]` 段落に「RE裏付け: 一致（差異は上）」を付ける。frameの数え方だけ `[Game code推定]`。

---

### 案R4: Stand-upまでのframe（33 / 46 / 47）と `SlopeRollingFrameMin` 45 / `FrameMinBoost` 30

**疑問**: §11.9「Wikiの 47f / 46f と 45、33f と 30 の差（1〜3f）が開始の数え方か別の待ちかは [未RE]」「`SlopeRollingUnRollFrame` 5、`SlopeRollingEndBrake` 0.95、`SlopeRollingEndBrakeEndSpeed` 10、`SlopeRollingStartSlideSpeed` 1 があるが用途は [未RE]」

**挿入先**: §11.9 末尾の `[Game code推定] Rollingが読む定数のうち…` の段落を、下の本文で置き換える。

**追記本文**:

> [Game code 1.0.0]（`PlayerStateRolling` の各exe。counterは§11.1.1）
>
> Stand-upは「Crouchを離している」「`frame ≥ SlopeRollingFrameMin` 45」「立てる（天井判定と推定）」「強制Roll床でない」の全部で始まる。判定するのは `Rolling`・`Land`・`UnRoll`・`Brake` だけで、Crouch Rollの `Start` とGP Rollの `BoostStart` の間はできない。**接地は条件に無い**ので空中でも立てる（§11.8）。
>
> | 開始 | `frame` の初期値 | 最初に立てるframe | Wiki |
> |---|---|---|---|
> | Crouch Roll | 0（Rollへ移ったframeの最後に0） | 移ったframeの46 frame後。Crouch入力はその1 frame前が最短（§3.3）なので、Crouch入力から47 frame後 | 47f |
> | Roll Boost | Boostのframeに0（同じframeのcontrolで1） | Boostのframeの45 frame後（Boostのframeを1 frame目とすると46 frame目） | 46f |
> | GP Roll | 45 | `BoostStart` の30 step（`SlopeRollingFrameMinBoost`）の後に `Rolling` に入った最初のframe = 移ったframeの32 frame後（33 frame目） | 33f |
>
> GP RollのBoostも同じframe（32 frame後）から判定される（Wikiの「代表的に32f後」と一致）。Crouch RollのBoostは `frame ≥ 15` かつ `RollingStart` animationが終わってから（Wikiの16f）。差の1〜3 frameは、counterが増えるのがexeの後であることと、Crouch Rollでは移ったframeにcounterが進まないことで説明できる [Game code推定: frameの数え方]。
>
> Stand-up中（`StandUp`）の速度処理は `moveInertiaSlide`（前方向0.998＝`SlopeRollingBrake`、横は毎frame0、接地中の押し付け `Gravity` 3、空中は `GravityAir` 1.5・落下上限35）。Wikiの「0.2%/fr、into-ground 3」と一致。**Facingに対する横方向の速度は最初のframeで0になる**（Wiki記載なし）。stand-upが10fなのは `RollingStandUp` animationの長さと推定 [Game code推定]。
>
> 残りの定数の用途: `SlopeRollingUnRollFrame` 5 は `UnRoll` の長さ、`SlopeRollingEndBrake` 0.95 は `Brake` の前方向減衰、`SlopeRollingEndBrakeEndSpeed` 10 は `Brake` からCrouchへ移る速さ（案R5）。`SlopeRollingStartSlideSpeed` 1 は `Start` の最初のframeに未解析の補助関数へ渡す値 [未RE]。
>
> 元ソース: [re100_all.c `exeRolling`（L7277–7410）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L7277-L7410) / [`exeBoostStart`（L7012–7082）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L7012-L7082) / [`exeStandUp`（L8028–8090）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L8028-L8090) / [`control`（L6805–6862）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L6805-L6862)
>
> RE裏付け: 一致（33f / 46f / 47f は 30 / 45 と counter の進み方で説明できる）。

**ラベル操作**: §11.9 の該当 `[Game code推定]` / `[未RE]` を置き換え。`StartSlideSpeed` の用途だけ `[未RE]` で残す。

---

### 案R5: Rollの減速終了（平地で17以下 → Crouch）

**疑問**: §11.9「flatでforward speed <17ならRollからCrouchへ戻る。」/「Crouchへ戻る閾値17は `SlopeRollingSpeedEnd`（`isStartRollingBrake` で読む）」

**挿入先**: §11.9 の箇条「flatでforward speed <17ならRollからCrouchへ戻る。」の直後。

**追記本文**:

> [Game code 1.0.0]（`isStartRollingBrake` / `exeUnRoll` / `exeBrake`）Rollの減速終了は3段で進む。
>
> 1. **開始条件**: 面が「slide終了」扱い（接地していて面から離れる向きに動いておらず、傾き ≤ `SlopeSlideAngleEnd` 10°）、直前の坂処理の**面に平行な速さ（横成分込み）≤ 17**（`SlopeRollingSpeedEnd`）、`frame ≥ 45`、強制Roll床でない。→ `UnRoll`
> 2. `UnRoll`（5 step、`SlopeRollingUnRollFrame`）: 前方向 ×0.998、Facingに対する横方向の速度は0、`RollingEnd` animation。→ `Brake`
> 3. `Brake`: 前方向 ×0.95/fr（`SlopeRollingEndBrake`）、横は0。面に平行な速さが **10以下**（`SlopeRollingEndBrakeEndSpeed`）になったframeにCrouch（Squat）へ。そこからCrouch Slide（§3.3、5%/fr、3.5で停止）が続く。`Brake` 中に地面から離れるとRoll stateが終わる。
>
> `UnRoll`・`Brake` の間もBoost・Stand-up・Jump（LJ）は判定されるので、減速が始まってもBoostで `Start` へ戻せる。Crouch Rollの最初の45 frameは、17以下でもこの減速に入らない。
>
> 元ソース: [re100_all.c `isStartRollingBrake`（L7237–7274）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L7237-L7274) / [`exeUnRoll` / `exeBrake`（L7748–8025）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L7748-L8025) / [`rs::isOnGroundSlopeSlideEnd`（L11487–11526）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L11487-L11526)
>
> RE裏付け: 一致（17でCrouchへ戻る）。差異: 閾値は「< 17」ではなく「≤ 17」で、forward成分ではなく面に平行な速さ全体。すぐCrouchになるのではなく、5 frameの `UnRoll` と、10まで5%/frで減る `Brake` を経る。

**ラベル操作**: 新規 `[Game code 1.0.0]`。

---

### 案R6: Goldfire の仕組み（Stand-up中の速度処理）

**疑問**: §11.8「Goldfireは、Marioがmidair Rolling中にRollからstand-upしながらlandingしたとき、slopeにparallelなvelocityをvertical component込みで保持する」「Fallingの30 u/fr capとgrounded Rollingの35 u/fr capの両方を避け」（コード上の理由が未記載）

**挿入先**: §11.8 の箇条の後（「**Goldfire Detach / Double Goldfire**…」の段落の前）。

**追記本文**:

> [Game code 1.0.0]（`PlayerStateRolling::exeStandUp` + `rs::moveInertiaSlide`、§3.3）+ [Game code推定]（これがGoldfireの正体であること）
>
> Stand-up（`StandUp`）は坂のRoll処理ではなく `moveInertiaSlide` で速度を作る。この関数は:
>
> - **空中**: 前方向の減衰も水平の上限も無い。重力1.5（`GravityAir`）と落下上限35だけ。
> - **接地したframe**: 速度を「面に沿ったFacing方向」「面に沿った横方向」「面の法線方向」に分け、法線方向を捨てる。前方向は ×0.998、横方向は0（Stand-upの引数）、面へ3押し付ける。**速さの上限は無い**。
>
> ```cpp
> front = Facing を面に沿うように傾けた向き;              // 下り坂へ向いていれば斜め下向き
> v_land = dot(velocity, front) * 0.998;                 // 下りでは = (vH·cosθ + vDown·sinθ) · 0.998
> ```
>
> Rollは空中でもCrouchを離せばStand-upに入れる（Stand-upの条件に接地が無い、§11.9）。空中のStand-upは落下stateではないのでFallingの水平30 capを受けず、着地しても坂のRoll処理の35 capを通らない。下り坂へFacingを向けて着地すると、落下速度のうち面に沿う分（`vDown·sinθ`）が前方向の速さに加わる。これがWikiの「slopeにparallelなvelocityをvertical込みで保持」「30と35のcapを避ける」にあたる [Game code推定]。Facingと速度がずれていると横方向の分は着地で失う。`UnRoll`・`Brake`（§11.9）も同じ関数なので、同じ着地の挙動になる。
>
> 元ソース: [re100_all.c `exeStandUp`（L8028–8090）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L8028-L8090) / [`rs::moveInertiaSlide`（L11134–11203）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L11134-L11203) / [master PlayerActionVelocityControl.cpp L10–76](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerActionVelocityControl.cpp#L10-L76)

**ラベル操作**: 新規。速度処理は `[Game code 1.0.0]`、Goldfireとの対応は `[Game code推定]`。

---

### 案R7: 坂のRollの式（§11.2.1）の残り

**疑問**: §11.2.1「+ [Game code推定]（Rollingが渡す引数。`PlayerStateRolling` は NotDecompiled）」「「35を超えない範囲で足す」（`al::addVectorLimit`、NotDecompiled）が、もともと35を超えている速度をどう扱うかは [未RE]」「`SlopeSlideAngleEnd` 10°と推定 [Game code推定: 角度の閾値は関数名と定数名から]」「iceでは … どの引数に入るかは Rolling 側なので [未RE]」

**挿入先**: §11.2.1 の箇条の最後（「iceでは…[未RE]」の後）。冒頭ラベル行の「+ [Game code推定]（Rollingが渡す引数。`PlayerStateRolling` は NotDecompiled）」は「+ [Game code推定]（Rollingが渡す引数。呼び出しは `PlayerStateRolling` 内の無名の補助関数で未解析）」へ。

**追記本文**:

> [Game code 1.0.0]（Ghidra decompile）
>
> - **引数はまだ確定しない**: `Start`・`BoostStart`・`Rolling`・`Land` は毎frame同じ無名の補助関数を呼び、坂のRoll処理はその中にある。`PlayerStateRolling` の名前付き関数は `SlopeRollingAccel`・`Against`・`AnglePowerMax`・`SideAccel`・`SideBrake`・`SideMaxSpeed`・`…OnSkate` を1つも読まないので、これらはその補助関数の中で読まれている（`update` の引数である推定と矛盾しない）。補助関数は今回のdecompile対象外で [未RE]。
> - **`al::addVectorLimit(v, add, limit)`**: `add` の向きの成分が `limit` 未満のときだけ、`limit` に届くまで（最大 `|add|`）足す。**減らすことは無い**。したがって下り加速・steeringの「35を超えない範囲」は、その向きの成分が35以上なら何もしないだけで、35を超えている速度を削るのは接地中の最後の `limitLength(35)` だけ。
> - **空中（hop中・ledgeから出た後）は35で削られない**: 坂のRoll処理の空中側は重力を `addVectorLimit`（落下方向の成分35まで）で足すだけで、水平の上限は無い。Boostで35を超えた分は、hopの間は残り、接地した最初のframeに35へ切られる。
> - **「slide終了」の判定**（`rs::isOnGroundSlopeSlideEnd`）: 接地していて、速度が面から離れる向きでなく（法線との内積 ≤ 0、またはほぼ0）、面の傾きが `SlopeSlideAngleEnd` **10°以下**。Boost直後のhopのように面から離れる向きに動いているframeは「slide終了」にならない。
>
> 元ソース: [re100_all.c `al::addVectorLimit`（L11529–11585）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L11529-L11585) / [`rs::isOnGroundSlopeSlideEnd`（L11487–11526）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L11487-L11526) / [`exeRolling` ほか（補助関数の呼び出し）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L7277-L7410)
>
> RE裏付け: 一致（10°の閾値。「35を超えない範囲で足す」は削らない加算）。

**ラベル操作**: 「35を超えている速度をどう扱うかは [未RE]」→ 解決。「`SlopeSlideAngleEnd` 10°と推定 [Game code推定]」→ `[Game code 1.0.0]` に上げる。引数とiceの対応は `[未RE]` のまま（理由: 呼び出しが無名の補助関数 `FUN_0047b358` にあり、decompile対象外）。

---

### 案R8: 姿勢補間（`rs::slerpUpFront`）

**疑問**: §11.5「`HillPoseDegreeMax` 45 は傾きの上限と推定され…」「`rs::slerpUpFront` の中身（線形の15%か球面補間か）は NotDecompiled で [未RE]。」

**挿入先**: §11.5 の `[Game code推定]` 段落の後（「元ソース」の前）。

**追記本文**:

> [Game code 1.0.0]（`rs::slerpUpFront(actor, up, front, rate, degMax)`）
>
> ```cpp
> upT    = 真上を up の方へ最大 degMax（45°）だけ回した向き;   // 目標の傾きは真上から45°まで
> frontT = front を upT に垂直になるよう組み替えた向き;
> q      = slerpQuat(今の姿勢, 姿勢(upT, frontT), rate);       // 姿勢全体を球面補間で rate（0.15）だけ寄せる
> 姿勢   = (q のup, frontT);                                   // 向き（front）は毎frame目標どおりに置き直し、upだけ補間が残る
> ```
>
> - 補間は**クォータニオンの球面補間**で、残りの角度が毎frame0.85倍になる（「差の15%だけ近づく」と同じ）。30°の面なら1f目4.5°、2f目8.3°…。
> - 目標の傾きは**真上から45°で頭打ち**（`HillPoseDegreeMax` 45）。45°より急な面でもMarioの傾きは45°まで。
> - 向き（Facing）は補間せず、その frame の目標（坂のRoll処理が5°/frで回した向き）に置き直す。補間が残るのはupだけ。
> - Stand-up・`UnRoll`・`Brake` は別関数 `rs::slerpUp`（同じ 0.15 / 45 を渡す）で、中身は未解析 [未RE]。
>
> 元ソース: [re100_all.c `rs::slerpUpFront`（L10689–10756）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L10689-L10756)
>
> RE裏付け: 一致（毎frame約15%、30°で1f目4.5°）。45°の上限は確定。

**ラベル操作**: §11.5 の `[未RE]`（中身）を外す。`HillPoseDegreeMax` の「推定」を確定へ。

---

### 案R9: Sand Effect / Grounded QT-like Roll（§11.7）

**疑問**: §11.7「急slope上では一見「Sand Effect」「grounded QT」のような大speed Rollが出る。surface angle、first-frame roll処理、tilt state、boost tierが絡む。Intralは18.9 speed程度から、roll angleがexact90°でなくてもfull roll speedへ達した例を報告」

**挿入先**: §11.7 の段落の後。

**追記本文**:

> [Game code推定]（[Game code 1.0.0] の §11.4・§11.6・§11.2.1 からの説明）次の3つが重なると、地上でQT Rollのような加速が出る。
>
> 1. Boostは**Facing方向の成分だけ**を `target` まで上げ、横の成分を残す（§11.6）。Facingと速度がθずれていれば、Boost後の合計は約 `√(target² + (h·sinθ)²)`。
> 2. RollのFacingは速度の向きへ最大5°/frしか追従しない（§11.9）。急な坂では下り方向への加速で速度の向きが変わり続けるので、Facingとのずれが自然に生まれる。
> 3. Boost後のhop（空中）では35で削られず（§11.2.1）、接地した最初のframeに35へ切られる。
>
> 例: `h = 18.9` でFacingが速度と90°ずれたまま振りのLarge Yellow（m=3）を出すと、Facing方向が29、横が18.9のまま残り、合計は約34.6。ずれが90°でなくても `target` と横成分の合成で35近くへ届く。Intralの例（18.9からfull roll speed、角度は90°でない）と矛盾しない。実際の値は、坂のRoll処理の引数（§11.2.1、[未RE]）と、Facingの追従量に依存する。

**ラベル操作**: 新規 `[Game code推定]`。

---

### 案R10: §13.3 近似式との関係（QT Roll）

**疑問**: §13.3「`V_roll ≈ sqrt(max(20, 0.95 V cosθ)^2 + (0.93 V sinθ)^2)` … surface/ice/first-frame slope処理へそのまま適用しない」

**挿入先**: §13.3 の段落の後。

**追記本文**:

> RE裏付け: 一致（[Game code 1.0.0] §3.3のCrouch Slide 1frame + §11.4の(1)）。近似式は「Crouchの最初のframeの処理（≤14なら1.2倍、後ろ向き成分の除去）を受けず、Crouch Slideを1frame（前0.95・横0.93、neutral）受けてからRoll」の場合にあたる。厳密には:
>
> - Crouchの最初のframeに地面平行速度が14以下なら全体が1.2倍され、後ろ向き成分（θ > 90°の分）は消える（§3.3）。
> - Crouch Slideの横の減衰0.93は**横方向のstick成分が約0.11未満**（stick dead zone）のときだけ。stickを入れると減衰しない代わりに前の半分でhard capされる（§3.3）。
> - Rollの20は**面に沿った**Facing方向の成分で、坂の上では水平の20ではない（§11.4）。

**ラベル操作**: 新規 `[Game code 1.0.0]`。

---

### 案C1: Crouch Slideの中身（`rs::moveInertiaSlide`）

**疑問**: §3.3「月面は `GravityAir` が1なので、空中のCrouch Slide（crouch coyote）の重力は1になる [Game code推定: 引数の役割は名前から]。coyote中に前方向の減衰が止まる理由と、hard cap / soft cap の違いは `rs::moveInertiaSlide`（NotDecompiled）の中にあり [未RE]。」/ Wikiの「forward 5%/fr decay。ただしcoyote time中はforward decayなし」「neutral stickならsideways velocityはuncapped。non-neutralならsidewaysはforwardの半分でhard cap」「(ice) sideways cap=forwardの半分はhardではなくsoft cap」

**挿入先**: §3.3 の「Wikiの数値はすべてこの表と一致する。…[未RE]。」の段落を、下の本文で置き換える（表と元ソース行は残す）。

**追記本文**:

> Wikiの数値はすべてこの表と一致する。
>
> [Game code 1.0.0]（`rs::moveInertiaSlide` / `moveInertiaSlideOnSkate` の Ghidra decompile + master `PlayerActionVelocityControl`（Matching））
>
> ```cpp
> // 速度を Facing基準の3成分に分ける
> up    = 接地中は面の法線、空中は真上;
> front = Facing を up に合わせて組み替えた向き;   side = cross(up, front);
> vF = 速度のfront成分;  vS = 速度のside成分;  vU = 残り;
> if (接地) {                     // rs::isOnGround
>     vF, vS, vU を面へ射影;       // 面の法線方向を捨てる
>     vF *= 前の減衰率;            // 0.95（ice 0.985）
> }                                // 空中では前の減衰をしない
> maxSide = 0.5 * |vF|;                               // 減衰後のvFに対する比
> // ice: maxSide = max(0.975 * |vS|, 0.5 * |vF|)     // 今の横速度×横の減衰率より下へは切らない
> p = calcStickPow(dot(stick, side));                 // sign·clamp((|x| − 0.1) / 0.9, 0, 1)
> if (|p| < 0.01) vS *= 横の減衰率;                   // 0.93（ice 0.975）。上限なし
> else { vS += side * p * 横加速;  vS = limitLength(vS, maxSide); }   // 0.25（ice 0.1）。減衰しない
> vU += 下向き * (接地 ? Gravity 3 : GravityAir 1.5);   // 空中は落下上限35
> ```
>
> - **coyote中に前の減衰が止まる理由**: 前方向の減衰（`calcFrontBrake`）は接地のframeだけで呼ばれる。地面を離れたframeからは前方向の速度が減らない。横方向の処理は接地と無関係なので、coyote中も7%減衰（neutral）が続く。Wikiと一致。
> - **hard cap**（通常床）: stickの横成分があると、横速度を毎frame `0.5 × 前の速さ` で切る。前の速さが減れば横もすぐ下がる。
> - **soft cap**（ice）: 上限が `max(0.975 × 今の横速度, 0.5 × 前の速さ)` なので、上限を超えていても1frameに2.5%ずつしか下がらない。
> - **neutralの範囲**: 判定はstickの**横方向の成分**（Facingに垂直な成分）で、0.1のdead zoneがあり、成分が約0.11未満ならneutral扱い（減衰あり・上限なし）。stickをFacingの真前・真後ろへ倒すのもneutralと同じ。
> - **stickを横へ入れている間は横の減衰が無い**: 7%（ice 2.5%）減衰はneutralのときだけ。横へ入れると減衰の代わりに加速0.25・前の半分の上限がかかる。
> - 空中の重力は `GravityAir`（月面1）、接地中の押し付けは `Gravity` 3 で、Wikiの「gravity 1.5、ground上ではinto-ground 3、−7から −8.5」と一致（空中では `vU` に足していくので、Running coyoteの −7 から入ると −8.5）。
>
> 元ソース: [re100_all.c `rs::moveInertiaSlide` / `moveInertiaSlideOnSkate`（L11134–11287）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L11134-L11287) / [master PlayerActionVelocityControl.cpp L10–76](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerActionVelocityControl.cpp#L10-L76) / [master PlayerActionFunction.cpp L57–60（`calcStickPow`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerActionFunction.cpp#L57-L60)
>
> RE裏付け: 一致（coyote中は前の減衰なし・横は減衰、neutralで横の上限なし、non-neutralでhard cap、iceはsoft cap）。補足: 「sideways 7%/fr decay」はneutral（横成分 < 約0.11）のときだけで、stickを横へ入れている間は減衰しない。

**ラベル操作**: §3.3 の `[Game code推定: 引数の役割は名前から]` → `[Game code 1.0.0]`、`[未RE]` を削除。§13.1 の「non-iceでstick non-neutralならsideways velocityはforwardの半分へhard capされやすい」に「RE裏付け: 一致（§3.3）」を付ける。

---

## wall slide・ledge grab・Fall・Waiting coyote（グループ wall）

### 案W1: wall slide本体（`PlayerStateNormalWallSlide`）

**疑問**: §7.7 表「PlayerConstに `GravityWallSlide` 0.5 があり、wall slide中の重力と推定 [Game code推定]」/「`WallKeepFrame` 3 と `GravityWallSlide` 0.5 はjudgeでは使われておらず、wall slide本体…で使われると推定される [Game code推定]」/「RE裏付け: 差異（MASTER表の「3f押し付け」はjudgeには無い。3fの使われ方は [未RE]）」/「slide中のFacingの扱いは `PlayerStateNormalWallSlide`（ND）で [未RE]」/ 未解明「wall slide本体（…`WallKeepFrame` 3・`GravityWallSlide`・slide中のFacing）」

**挿入先**: §7.7 の「TASで効く点:」の箇条の後（「RE裏付け: 差異（MASTER表の「3f押し付け」…」の行の前）。その「RE裏付け: 差異」の行は「RE裏付け: 一致（3fはwall slide本体の最初の静止。下）」へ。表の `Wall Slide開始` 行の `[Game code推定]` は「slide中の重力（中身は [未RE]）」へ。

**追記本文**:

> [Game code 1.0.0]（`PlayerStateNormalWallSlide` の Ghidra decompile。数値はPlayerConst既定値）wall slideは `Keep` → `Slide` の2 nerve。
>
> ```cpp
> // appear（slideに入るframe）
> wallN = 触れている壁の法線;
> 姿勢 = front −wallN（壁の方を向く）, up 真上;   // Facingを壁へsnap
> velocity = 0;                                    // それまでの速度（水平・縦とも）を捨てる
> velocity += −wallN * 15（壁向きの成分15まで）;
> 壁との距離が CollisionRadius 55 を超えていれば、壁に触れる位置まで寄せる;
>
> // Keep（WallKeep animation）
> if (step <= WallKeepFrame /*3*/) velocity += −wallN * 15（15まで）;   // step 0〜3 の4frameは壁へ押すだけで落ちない
> else                             slide移動(GravityWallSlide 0.5, stick);   // 未解析の補助関数
> animation終了 → Slide;
> // Slide（WallSlideL/R）: 毎frame slide移動(GravityWallSlide 0.5, stick)
> ```
>
> 毎frame、移動の前に壁を追う（`followNormal`）:
>
> - 壁に触れていない、壁が `NoWallKeepWall`、または接地した → slide終了（壁の法線方向の速度成分を消す）。
> - 今の壁の法線が、追っている法線から水平に **20°**（`WallFollowAngleH`）・縦に **30°**（`WallFollowAngleV`）以内なら追従する: Marioの姿勢を「front −新しい法線、up 真上」へ毎frame **25%**（slerp 0.25）寄せ、速度の向きもFacingの回転に合わせて回す。超えたら（壁の角・折れ目）その frame で終了。
>
> 分かったこと:
>
> - **`WallKeepFrame` 3**: slide開始後 step 0〜3 の **4 frameはその高さで止まる**（速度0から壁へ押すだけ）。step 4から落ち始める。表の「3f押し付け」は開始の判定ではなく、この静止区間。
> - **slide開始で速度はすべて0**: 壁へ入った時の落下速度・水平速度は持ち越さない。
> - **slide中のFacing**: 開始時に壁の法線の逆へsnapし、以後も壁の向きへ25%/frで寄る。WJは −Facing へ跳ぶ（§7.7 WJ初frame）ので、**WJは壁から直角に離れる**（Wikiと一致）。曲がった壁では、Facingの追従が25%/frなので直角から少しずれ得る [Game code推定]。
> - **`GravityWallSlide` 0.5**: step 4以降の毎frame、slide移動の補助関数へ重力として渡される。補助関数（下向きの加速・速度上限、stickでの左右移動）の中身は [未RE]。月面は0.2（`PlayerConstMoon`）。
> - 壁が水平に20°超・縦に30°超折れる所ではslideが切れる。§7.7の開始判定（条件10）の「左右50の位置の壁が20° / 30°以内」と同じ角度。
>
> 元ソース: [re100_all.c `PlayerStateNormalWallSlide::appear` 〜 `exeSlide`（L6304–6646）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L6304-L6646) / [master PlayerStateNormalWallSlide.h（メンバー）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateNormalWallSlide.h)
>
> RE裏付け: 一致（WJが壁から直角）。差異: `WallKeepFrame` 3 は「3f押し付けると開始」ではなく、開始後4 frameの静止。

**ラベル操作**: §7.7 表と本文の `[Game code推定]`（3f・`GravityWallSlide`）を `[Game code 1.0.0]` に上げる（重力の効き方の中身だけ `[未RE]`）。WJ節の「slide中のFacingの扱いは … [未RE]」→ 解決。未解明の段落から「wall slide本体（…）」を「slide移動の補助関数（`GravityWallSlide` の効き方、stickの左右移動）」に縮める。

---

### 案W2: wall slide tracking の式（`rs::judgeEnableWallKeepHistory`）

**疑問**: §7.7「Wikiの観測則（前回WJより高い位置ではslideできない、距離で減衰、壁の角度で変わる）はこの関数の中身にあたるが、関数がNDなので式は [未RE]。CTの記録が20下になるので、slide中CTの後は「前回WJより高い所」の基準が20厳しくなると考えられる [Game code推定]。」

**挿入先**: §7.7 の `PlayerWallActionHistory` の表と、その直後の段落（「…式は [未RE]。…[Game code推定]。」）の後。

**追記本文**:

> [Game code 1.0.0]（`rs::judgeEnableWallKeepHistory`。wall slide開始判定の条件5、`Tall` 160 と `true` を渡して呼ばれる）
>
> ```cpp
> up = 真上;  pos = Marioの足元の位置;  wallN = 今触れている壁の法線;
> // (1) WJせずにslideが終わった記録がある
> if (離脱記録あり && dot(pos − 離脱位置, up) > −Tall /*160*/) return false;   // 離脱点より160以上下でないとslideできない
> // (2) WJ（またはslide中CT）の記録がある
> if (WJ記録あり) {
>     d  = pos − WJ位置;   dH = |dの水平成分|;   h = dot(d, up);   // hは前回WJからの高さ
>     c  = dot(wallN, WJ時の壁法線);                                   // 2つの壁の法線のなす角
>     if (c <= cos110° /*−0.342*/) {            // 向かい合う壁（110°以上）
>         if (dH > 1500 && h > 1500 − dH) return false;
>     } else {
>         (base, range) = (c <= cos85° /*0.087*/) ? (1000, 500)   // 85〜110°（ほぼ直角）
>                                                 : (750, 750);   // 85°未満（同じ向き・平行）
>         t     = clamp((base − dH) / range, −1, 1);
>         limit = (t − 1) * 750;                // 0 〜 −1500
>         if (h > limit) return false;
>     }
> }
> return true;
> ```
>
> 高さの上限（前回WJの高さを0として、slideできる最大の `h`）:
>
> | 2つの壁の法線のなす角 | 水平距離 `dH` | slideできる最大の高さ |
> |---|---|---|
> | 85°未満（同じ向き・平行な壁） | 0〜1500 | **−dH**（前回WJの高さから水平距離と同じだけ下） |
> | 〃 | 1500以上 | −1500 |
> | 85〜110°（ほぼ直角の壁） | 0〜500 | **0**（前回WJの高さまで） |
> | 〃 | 500〜1500 | −1.5·(dH − 500) |
> | 〃 | 1500以上 | −1500 |
> | 110°以上（向かい合う壁・背中合わせの壁） | 0〜1500 | **制限なし**（前回WJより高くてもよい） |
> | 〃 | 1500以上 | 1500 − dH（離れた分だけ下がる） |
>
> - WJ記録・離脱記録は接地・pole・天井grab・水泳・Bind・captureで消える（上の表）。ledge grabでは消えない。
> - **slide中CT**は「Marioの位置より20下」をWJ位置として記録する。その後は `h` が実際より20大きく測られるので、どの行でも**slideできる高さが20低くなる**（上限が20厳しくなる）。
> - **WJせずにslideを抜けた**（滑り落ち・壁の端・角で切れた）後は、壁の角度に関係なく、抜けた点より**160下**まで落ちないと再びslideできない。
> - 高さは足元の位置で測る。
>
> Wikiの観測則との対応: 「前回とほぼ同じ角度の壁: 前回WJより高い位置ではslideできない。平行な壁では水平距離と同じだけ減衰」= 85°未満の行。「約90°の壁: 前回の高さは超えられないが、元のWJから遠すぎなければ少し下ではslideできる」= 85〜110°の行（500までは前回の高さまで、そこから1.5倍で下がる）。「90°より明確に大きい壁: 向かい合う壁なら常にslide可能、背中合わせでも離れすぎていなければ可能、非常に遠いと最大高さが減衰」= 110°以上の行（1500までは無制限）。
>
> 元ソース: [re100_all.c `rs::judgeEnableWallKeepHistory`（L11040–11131）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L11040-L11131) / [master PlayerWallActionHistory.h（記録のlayout）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerWallActionHistory.h) / [master PlayerJudgeWallKeep.cpp L48–50（呼び出し）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeWallKeep.cpp#L48-L50)
>
> RE裏付け: 一致（Wikiの3つの観測則すべて）。Wikiに無い追加: 角度の境目は85° / 110°、距離の境目は500 / 1500、WJせずに抜けた後の160。

**ラベル操作**: §7.7 の「式は [未RE]」→ 解決、「20厳しくなる [Game code推定]」→ `[Game code 1.0.0]`。未解明の段落から「wall slide trackingの式」を削除。

---

### 案W3: ledge grabの縁の判定（`rs::findWallCatchPos` / `findWallCatchPosWallHit`）

**疑問**: §7.7 (a)「この関数はNDなので、角度・高さの具体的な意味（例: 60°が壁への向き、43°が縁の上面の傾き）は [Game code推定]。」/ (b)「掴める縁かは `findWallCatchPosWallHit`（ND）が…決める。」/ 未解明「ledge grabの縁の幾何判定」

**挿入先**: §7.7 の (b) の箇条の後（「§3.7 Waiting-state Coyoteの…」の段落の前）。

**追記本文**:

> [Game code 1.0.0]（`rs::findWallCatchPos` / `findWallCatchPosWallHit` の Ghidra decompile）両方とも、縁の形を調べる中心部分は共通の無名関数に任せていて、その中身（`WallKeepDegree` 60・`WallCatchDegree` 43・`WallCatchHeightEdgeTop` 120・`WallCatchHeightBottom` 150 の使い方）は [未RE]。外側で分かった条件は次のとおり。
>
> - **下降中でないと掴まない**（(a)(b)共通）: 速度の向きが重力側（正規化した速度と重力の内積 > 0）でなければ不成立。速度0でも不成立。上昇中に縁に触れても掴まない。
> - (b) 足場から出たとき（Wait / Fall）:
>   1. 足元の位置から探す向きへ **75** の線を引き、最初に当たった面（`NoWallGrab` でない）を壁とする。
>   2. その壁の面に沿って左右 ±27.5（`CollisionRadius` 55 の半分）を調べ、横に別の壁があれば、Marioの幅55が入るように掴む位置を横へずらす。
>   3. 下降中なら、共通の中心部分で縁を探す。
>   4. 見つかった縁から壁の外へ 49.5（55×0.9）・縁より10下の、左右 ±27.5 の2点から真下へ **120** の線を引き、**どちらかが床に当たれば掴まない**。ぶら下がる場所の下、約130以内に床がある低い段差では掴まない。
>
> 元ソース: [re100_all.c `rs::findWallCatchPosWallHit` / `findWallCatchPos`（L10797–11037）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L10797-L11037) / [master PlayerJudgeWallCatchInputDir.cpp L46–121（引数）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeWallCatchInputDir.cpp#L46-L121) / [master PlayerJudgeWallCatch.cpp L35–64](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeWallCatch.cpp#L35-L64)

**ラベル操作**: 新規 `[Game code 1.0.0]`。角度・高さの意味は `[Game code推定]` のまま、中心部分（`FUN_0055f974`）は `[未RE]`。

---

### 案W4: Waiting-state Coyote（`PlayerStateWait`）

**疑問**: §3.7「[Game code推定] … Running Coyoteの定速 -7 u/fr は `GravityMove`、Waiting / Moonwalk側の -3 u/fr² は `Gravity` と値が一致する。ただしcoyote中の各stateがどの定数を読むか（Run / Wait stateの中身）は未解析で、対応は値の一致からの推定にとどまる。 [未RE]」/「…exe本体は未実装なので、Waiting-state coyoteの処理は依然 [未RE]。」/「RE裏付け: 一致（閾値の角度は [Game code推定] 60°）」

**挿入先**: §3.7 の `[Decomp PR #1410 / Matching]` の段落の後（「元ソース: [LunaKit RE …PlayerConst_table.tsv]」の前）。

**追記本文**:

> [Game code 1.0.0]（`PlayerStateWait::appear` / `exeWait` / `exeLand` / `exeLandStiffen` の Ghidra decompile）
>
> ```cpp
> // Waitの3つのnerve（Wait / Land / LandStiffen）が毎frame呼ぶ移動はこれだけ
> rs::waitGround(actor, collision, Gravity /*3*/ (+着地frameだけ着地のsnap量),
>                FallSpeedMax /*35*/, SlerpQuatRateWait /*0.15*/, WaitPoseDegreeMax /*45*/);
> // appear: 着地してWaitに入るframe（Land / LandStiffenへ行くとき）
> velocity = alongVectorNormalH(velocity, 真上 → 足元の面の法線) − 面の法線 * Gravity /*3*/;
> ```
>
> - **重力3**: Wait stateが渡す重力は `Gravity`（既定3、月面でも上書きされない）。地面から離れても `waitGround` が毎frame3ずつ足すので、Waiting coyoteの「−3 u/fr²」（−3, −6, −9 …、位置は −3, −9, −18, −30, −45）と一致する。Running coyoteの −7 定速（`GravityMove`、§3.4）とは別の定数。
> - **減速なし**: `waitGround` には速度の減衰率・ブレーキの引数が無い（重力・落下上限・姿勢補間の率と上限だけ）。Runの7/60減速に当たる処理がWaitには無いことと整合する。`waitGround` の中身はNotDecompiledで、水平速度を全く変えないかは [Game code推定]。
> - **着地でWaitに入るときも水平速度は0にしない**: 着地したframeの速度を面に沿うように組み替え（大きさは保つ）、面へ3押し付けるだけ。着地の瞬間にfeetがplatform外ならその水平速度のままcoyoteへ出られる（観測の前提と一致）。
> - **ledge grab**: Wait stateでは最初に `PlayerJudgeWallCatchInputDir`（§7.7 (b)）を判定する。掴むには下降中であること、足元から探す向き（stickなし・壁なしなら背中側）へ75以内に足場の側面があること、ぶら下がる場所の下130以内に床が無いことが要る（§7.7）。向きの閾値（60°と推定）は縁を調べる中心部分にあり [未RE]。
>
> 元ソース: [re100_all.c `PlayerStateWait::appear`（L10055–10185）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L10055-L10185) / [`exeLandStiffen` / `exeLand` / `exeWait`（L10307–10568）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L10307-L10568)
>
> RE裏付け: 一致（−3 u/fr² は `Gravity`、減速の引数なし）。

**ラベル操作**: §3.7 の `[Game code推定] PlayerConstの既定値には…[未RE]` を「−3 は `[Game code 1.0.0]`（Waitが `Gravity` を渡す）。−7 の側は §3.4」に変える。`[Decomp PR #1410]` 段落の「Waiting-state coyoteの処理は依然 [未RE]」→「`waitGround` の中身だけ [未RE]」。閾値60°は `[Game code推定]` のまま。

---

### 案W5: Fall state（`PlayerStateFallHakoniwa`）の値と、Ledge Release後の制限

**疑問**: `research/re-todo.md`「Fall stateの重力キー（`GravityAir` 月1 か `JumpGravity` 月0.4 か）と、Air CT → Falling で vectorの軸が作り直されるか」（§5.1, Appendix B, §23）/ Appendix A「Ledge Release … first 9f accel不可」

**挿入先**: Appendix B-2 の `### Horizontal / ground` の表の後に段落を追加（`Falling cap` 行の根拠）。Appendix A の `Ledge Release` 行の後ろへ注記1文。

**追記本文**（Appendix B-2）:

> [Game code 1.0.0]（`PlayerStateFallHakoniwa::exeFall` の最初のframe）Fall stateは開始時に `PlayerActionAirMoveControl::setup` を次の値で呼ぶ（式は§3.8）。
>
> | 引数 | 値 |
> |---|---|
> | 水平の最大 | `JumpMoveSpeedMax` 30 |
> | 基本cap | `JumpMoveSpeedMin` 11 |
> | 縦の初速 | 今の縦速度そのまま（`calcSpeedV`） |
> | 重力 | **`JumpGravity`** 1.5（月面 0.4） |
> | 入力無効frame | 通常0。特定のtriggerで入ったときだけ8（下） |
>
> - Fallの重力キーは `GravityAir`（月1）ではなく **`JumpGravity`（月0.4）**。VCの月0.4と一致。
> - `setup` はFallに入るたびに呼ばれ、開始時の水平速度の向きを新しい軸にする（§3.8）。Air CT → Falling でvectorの軸は作り直される（VCの扱いと一致）。
> - cap = `max(min(h,30), 11)`（足場の慣性が無いとき）は Movement Data の「Falling cap max(v0,11)、上限30」と一致。
>
> 元ソース: [re100_all.c `PlayerStateFallHakoniwa::appear` / `exeFall`（L6074–6117・L6261–6301）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L6074-L6301)

**追記本文**（Appendix A の Ledge Release 行の注、または §7.7 の Ledge Grab Jump / Release 行の後）:

> [Game code 1.0.0]（`PlayerStateFallHakoniwa::appear` / `isValidWallCatch`）Fallに特定のaction trigger（値 0x20）付きで入ると、**入力無効8 frame**（`setup` の引数）と、**15 frameの間ledge grabを判定しない**（ただしFacingが開始時から45°超回っていれば判定する）が付く。Ledge Releaseの「first 9f accel不可」と、離した縁をすぐ掴み直さない動きに合う [Game code推定: trigger 0x20 がLedge Releaseであること、8と9の差は数え方]。

**ラベル操作**: re-todo の該当行を解決として削除（案の末尾）。Appendix B-2 の `Falling cap` 行に「RE裏付け: 一致（`exeFall`）」。

---

### 案P1: Cap Catch Pop の1回制限（§10.3.1）

**疑問**: §10.3.1「補足 [Game code推定]: 同じオブジェクトの `_39`（…）は、Cap Catch Popの最初のframeに false にされ、`clearLandLimit` / … で true に戻る。空中のCap Catch Popは着地・wall slide等までに1回だけ、という制限の可能性がある（判定側 `PlayerJudgeCapCatchPop` は NotDecompiled）。 [未RE]」

**挿入先**: §10.3.1 の該当「補足」段落を置き換え。

**追記本文**:

> [Game code 1.0.0]（`PlayerJudgeCapCatchPop::judge` の Ghidra decompile + master `PlayerCapActionHistory`）Cap Catch Pop（空中でCappyを受け止めた直後の小さな跳ね）は、次を全部満たすframeのJump押し下げで起きる: 2Dでない、Cappyを受け止めた直後（`PlayerCounterAfterCapCatch::isCapCatch`）、**`PlayerCapActionHistory::_39` が true**、地面に触れていない、Cappyを装着済み。`_39` はCap Catch Popの最初のframeに false になり、`clearLandLimit`（ledge grab・pole・天井・水泳・Bind等）、`clearLandLimitStandAngle`（60°未満の床でのRun・Wait・Crouch・Roll等）、`clearWallAirLimit`（wall slide）で true に戻る。したがって**空中のCap Catch Popは、着地・wall slide・ledge grab等を挟むまで1回だけ**。CB ability（`mIsCapJumpPossible`）とは別のflagなので、Cap Catch PopをしてもCBはでき、CBをしてもCap Catch Popは残る。
>
> 元ソース: [re100_all.c `PlayerJudgeCapCatchPop::judge`（L5835–5856）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L5835-L5856) / [master PlayerCapActionHistory.h L32–36](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerCapActionHistory.h#L32-L36)

**ラベル操作**: `[Game code推定]` と `[未RE]` を外す。メンバーの対応（`+0x28` が `PlayerCapActionHistory`、`+0x39` が `_39`）はdecomp masterのコンストラクタのシンボル（引数順）とヘッダーのlayoutから取った。

---

## 一覧

| 案 | 節 | 疑問 | 結果 | 主なラベル |
|---|---|---|---|---|
| R1 | §11.1.1（新） | Rollingのnerve・counterの意味 | 解決 | Game code 1.0.0（nerve名・triggerは推定） |
| R2 | §11.1, §11.4, §13.1 | Roll 1f目・開始時の速度・QT Rollの開始処理・Boost入力の判定 | 解決（補助関数1つは推定） | Game code 1.0.0 |
| R3 | §11.6, §11.3 | charged判定・閾値・counter・tier・床値の式 | 解決（frameの数え方は推定） | Game code 1.0.0 |
| R4 | §11.9 | Stand-up 33/46/47fと45/30の差、残りの定数の用途 | 解決（`StartSlideSpeed` は未RE） | Game code 1.0.0 |
| R5 | §11.9 | 17でCrouchへ戻る仕組み | 解決 | Game code 1.0.0 |
| R6 | §11.8 | Goldfireの仕組み | 部分解決 | Game code 1.0.0 + 推定 |
| R7 | §11.2.1 | Rollingの引数 / 35超の扱い / 10°閾値 | 部分解決（引数・iceは未RE） | Game code 1.0.0 |
| R8 | §11.5 | `slerpUpFront` の中身、45°上限 | 解決 | Game code 1.0.0 |
| R9 | §11.7 | Sand Effect / grounded QT-like Roll | 部分解決 | Game code推定 |
| R10 | §13.3 | 近似式とコードの関係 | 解決 | Game code 1.0.0 |
| C1 | §3.3 | coyote中に前の減衰が止まる理由、hard / soft cap | 解決 | Game code 1.0.0 |
| W1 | §7.7 | `WallKeepFrame` 3・slide中のFacing・`GravityWallSlide` | 部分解決（slide移動の中身は未RE） | Game code 1.0.0 |
| W2 | §7.7 | wall slide trackingの式 | 解決 | Game code 1.0.0 |
| W3 | §7.7 | ledge grabの縁の幾何 | 部分解決（中心部分は未RE） | Game code 1.0.0 |
| W4 | §3.7 | Waiting coyoteの −3・減速なし・ledge grab | 部分解決（`waitGround` と角度閾値は未RE） | Game code 1.0.0 |
| W5 | Appendix A/B, re-todo | Fallの重力キー・軸の作り直し・Ledge Release後の制限 | 解決（trigger対応は推定） | Game code 1.0.0 |
| P1 | §10.3.1 | Cap Catch Popの1回制限 | 解決 | Game code 1.0.0 |

### 集計（疑問単位）

| 結果 | 件数 | 内容 |
|---|---:|---|
| 解決 | 21 | (1) Roll 1f目 (2) Roll開始時の速度（Crouch・GP・Direct） (3) QT Rollの開始処理 (4) Boost入力の判定（judge と振り判定の役割） (5) charged判定とcounterの意味 (6) tierと床値の式 (7) Stand-up 33・46・47f (8) `UnRollFrame`・`EndBrake`・`EndBrakeEndSpeed` の用途 (9) 17でCrouchへ戻る過程 (10) `addVectorLimit` の35超の扱い (11) slide終了の10°閾値 (12) `slerpUpFront` の補間と45°上限 (13) §13.3近似式とコードの関係 (14) Crouch Slideのcoyote中に前の減衰が止まる理由 (15) hard / soft cap (16) `WallKeepFrame` 3 (17) slide中のFacing（WJが直角になる理由） (18) wall slide trackingの式 (19) Waiting coyoteの −3（`Gravity`） (20) Fallの重力キーと軸の作り直し (21) Cap Catch Popの1回制限 |
| 部分解決 | 5 | (1) `GravityWallSlide` の効き方（slide移動の補助関数へ渡すことまで） (2) ledge grabの縁の幾何（下降中・75の線・幅の調整・下130の床チェックまで。Waiting coyoteの向きの閾値もここ） (3) Waiting coyoteの減速なし（`waitGround` に減衰の引数が無いことまで） (4) Goldfireの仕組み（推定） (5) Sand Effect（推定） |
| 未解決 | 3 | (1) Rollingが坂のRoll処理へ渡す引数とiceの対応（呼び出しが無名の補助関数 `FUN_0047b358` にあり、decompile対象外） (2) wall slide中の下向きの速度とstickの左右移動（`FUN_00476580` が対象外） (3) `SlopeRollingStartSlideSpeed` 1 の使われ方（`FUN_0047b228` が対象外） |

---

## `research/re-todo.md` の更新案

**削除（解決）**

- 優先度A「Roll（1f目、開始時の速度処理、再加速カウンタ、stand-upまでのframe）」行 → 下の「Rollingの無名補助関数」行に置き換え。
- 優先度B「Crouch Slideの中身（coyote中に前の減衰が止まる理由、横capのhard / soft）」行。
- 「Vector Calculator検証で出た残り」の「Fall stateの重力キー…と、Air CT → Falling で vectorの軸が作り直されるか」行（`JumpGravity`、`setup` で軸を作り直す。Appendix B-2）。

**書き換え**

- 優先度B「ledge grabの縁の幾何、wall slide trackingの式、wall slide本体」行 → 「ledge grabの縁を調べる中心部分（`FUN_0055f974`、`findWallCatchPos` / `findWallCatchPosWallHit` から呼ばれる。`WallKeepDegree` 60・`WallCatchDegree` 43・`EdgeTop` 120・`Bottom` 150 の使い方）と、wall slideの移動（`FUN_00476580`、`GravityWallSlide` の効き方・stickの左右移動）」。現状欄: 「trackingの式・slide本体のnerve・3f静止・Facingは Ghidra 1.0.0 で解決（§7.7）」。
- 優先度B「CB flagの残り（…Cap Catch Pop の1回制限）」行 → 「Cap Catch Pop の1回制限」を削除（§10.3.1で解決）。
- 「坂・姿勢の判定関数の閾値」行 → `rs::isOnGroundSlopeSlideEnd`（10°）・`rs::slerpUpFront`（球面補間・45°）・`al::addVectorLimit` は解決。残りは `rs::isOnGroundSlopeSlideStart`・`rs::isOnGroundLessAngle`（judgeグループで読む）と `rs::slerpUp`（`0x55cf6c`）。

**追加**

| 項目 | MASTERの節 | 関係する関数・クラス | 現状 | Wiki |
|---|---|---|---|---|
| Rollingの無名補助関数: 坂のRoll処理へ渡す引数（accel・against・side・turn・iceの切り替え）と、Start / BoostStart の最初のframeの速度処理 | §11.2.1, §11.4, §11.9 | `FUN_0047b358`（`0x47b358`、`Start` / `BoostStart` / `Rolling` / `Land` が毎frame呼ぶ）、`FUN_0047b228`（`0x47b228`、`SlopeRollingStartSlideSpeed` 1 / `SpeedBoost` 30 / 0 を渡す） | nerve・counter・Boost・Stand-up・減速終了はGhidra 1.0.0で解決（§11.1.1〜§11.9）。この2関数はdecompile対象に入っていない | — |
| Waitの移動 | §3.7 | `rs::waitGround`（`0x565628`、NotDecompiled） | Waitが渡す値（`Gravity` 3・落下上限35・姿勢0.15/45、減衰の引数なし）は解決 | — |
| 接地判定 | §11.4, §3.3 | `rs::isOnGround`（`0x568788`、NotDecompiled） | 「面から離れる向きに動いていれば非接地」と推定（Rollの2f目の10.5・Crouch Slideのcoyoteがこれに依存） | — |
| `PlayerTrigger` のaction trigger値の意味（Rolling appear の 8 / 0x11、Fall appear の 0x20・7・0xe、Wait appear の 0・8・0x18・0x19） | §11.1.1, Appendix A | `PlayerTrigger::set` の呼び出し元（PlayerActorHakoniwa の各exe） | 値の読み分けだけ確認。0x11 = GP Roll、8 = DirectRolling、0x20 = Ledge Release と推定 | — |
| `RollingStart`・`RollingStandUp`・`WallKeep` のanimation長 | §11.1, §11.9, §7.7 | romfs（animation） | Crouch Rollの最初のBoost（`Start` の長さ）、stand-up 10f、Keep→Slide の切り替えはanimation長で決まる | — |

Ghidra対象の追加候補（次回の `start.sh decompile --version 100` に足すと上の未解決がまとめて解ける）: `0x47b358`, `0x47b228`, `0x476580`, `0x55f974`, `0x565628`, `0x568788`, `0x55cf6c`。
