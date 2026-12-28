# 独自名とOdysseyDecomp名の対応

## 2026-12-28 の照合

[master の関数表](https://github.com/MonsterDruide1/OdysseyDecomp/blob/696db2ff5ed558b053c753de420504b8682f24b0/data/file_list.yml)を再取得し、同梱版と同一であることを確認した。人が付けた名前を優先し、元の `FUN_` は検索用の別名に残す。master が空欄のときだけPR名を使い、名前が一致しても未完成の実装をMatchingとは扱わない。

[1.0.0の関数別名表](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/5b61077f4cf5c461fdf128173be82166c182b498/research/re/ghidra100/function_names.tsv)はmaster 1件、PR #1404 の15件、#1415 の9件。17件はGhidraの関数見出しと開始位置・サイズが一致し、残り8件は見出し未照合。[照合方法と疑似Cの表示手順](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/5b61077f4cf5c461fdf128173be82166c182b498/research/re/ghidra100/README.md)を参照。[PR #1422](https://github.com/MonsterDruide1/OdysseyDecomp/pull/1422)の対象はデータシンボルで、関数名には反映していない。

旧調査で不一致候補となった次の3件は、関数名の取り違えを防ぐため資料の表記を修正した。

| 呼び出し元・本体 | 区別する名前 | 根拠 |
|---|---|---|
| `PlayerSpinCapAttack::startCapThrow` | 呼び出し先は `HackCap::startThrow` | [帽子投げ](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/5b61077f4cf5c461fdf128173be82166c182b498/research/re/re-batch/player-input/CapThrow.md#L17) |
| `al::updateKitList` | 3引数版を介して `al::executeUpdateList` を呼ぶ | [SceneUtil.cpp](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/5b61077f4cf5c461fdf128173be82166c182b498/research/OdysseyDecomp/lib/al/Library/Scene/SceneUtil.cpp#L768-L774) |
| `al::ExecuteTableHolderDraw::init` | `$registerDrawListHook` は関数内に置くLunaKit側のフック | [描画リスト](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/5b61077f4cf5c461fdf128173be82166c182b498/research/re/re-batch2/actor-system/02_execute.md#L24) |

## 旧調査の対応表

以下の行番号と置換例は調査時点の記録。すでに旧名を併記した箇所があるため一括で再適用しない。

- 照合先: OdysseyDecomp master `696db2f`（`data/file_list.yml` の label = text offset、`src/`・`lib/al` のヘッダー）、未マージPRは `OdysseyDecomp-prs/pr-*/files/`（「PR #番号」と明記）。
- 区分: **一致**（変更不要）/ **decomp名あり**（置換対象）/ **PR名**（未マージPRにだけある名前）/ **decomp仮名**（decompにもオフセット名 `_88`・`gap00`・`unknown0` などしかない。こちらの名前を残し仮名を併記）/ **decomp未命名**（label `''`・ヘッダーなし。こちらの名前を残す）。
- 安全性: **機械** = 下の sed で置換してよい / **手** = 文脈を見て手で直す / **しない** = 置換しない。
- 使用枠の都合で途中で打ち切った。末尾の「未着手」を参照。ローカル変数（`thrL`, `prev`, `stick` など疑似コード内の一時変数）は対象外とした。

---

## A. MASTER・index・re-todo 向け

MASTER = `SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md`。index/・re-todo.md には該当なし（`Class::member` と backtick 識別子の機械チェックで不一致は MASTER のみ）。

| 独自名 | decompの名前 | 出典 | 種類 | 使われている場所 | 安全性 | 備考 |
|---|---|---|---|---|---|---|
| `mPose1` | `mJoyPadAccelPoseAnalyzer1` | master `src/Player/PlayerInput.h:158` | メンバー | MASTER L2413（§12.5付近の `PlayerInput::updateInput2D` 抜粋） | 機械 | |
| `m2DSwingJumpHold` | `_88`（decomp仮名） | master `PlayerInput.h:160`（`s32 _88`） | メンバー | MASTER L2413-2416 | しない | 仮名併記: `m2DSwingJumpHold`（decomp `_88`） |
| `mCountable` | `mIsContinuousJump` | PR #1327 `src/Player/PlayerStateJump.h`（+0xb4） | メンバー | MASTER L831（§4.5.1 コード） | 機械 | PR名 |
| `mIsMoon` | `mIsEnableCapJumpSlowly` | PR #1327 `PlayerStateJump.h`（+0x98、ctor引数 `isEnableCapJumpSlowly`） | メンバー | MASTER L835 | 手 | 値は配置引数 `IsMoon` から来る。PR名は意味が違って見えるので「（月面ステージで真）」の注記を残す。L841 の `IsMoon`（配置引数・PlayerConst名）は置換しない |
| `cj->mCount` / `cj->mLastJumpDir` / `mJumpPower` / `mContinuousJump` / `mStateJump` / `mJudgeStartWaterSurfaceRun` / `mJudgeInWater` / `mCollider` / `mPushReceiver` / `mConst` | 同名 | master `PlayerContinuousJump.h:16-18`、`PlayerActorHakoniwa.h`、PR #1327（`mJumpPower`） | メンバー | MASTER §4.5.1, §4.10, §2.6, §21付近 | — | 一致 |
| `mHist0` / `mHist1` / `mIsSwingLeft` / `mSwingBorder` | 同名 | master `lib/al/Library/Controller/JoyPadAccelPoseAnalyzer.h` | メンバー | MASTER L3065-3071 | — | 一致（意味は RE 資料の訂正を参照） |
| `mStopFrames` / `mDelayFrames` / `reqeustStopScene` | 同名 | master `lib/al/Library/Scene/SceneStopCtrl.h` | メンバー・関数 | MASTER L3346-3354 | — | 一致 |
| `FinalGate::startBreakPillar` | `MoonBasementFinalGate::startBreakPillar` | master file_list `0x2c12c0` | 関数（クラス名の省略） | MASTER L2608 | 機械 | |
| `CapActionHistory::clearLandLimit` | `PlayerCapActionHistory::clearLandLimit` | master file_list `0x42ddb0` | 関数（クラス名の省略） | MASTER L3186, L3389 | 機械 | |
| `PlayerActorBase::control` | `PlayerActorHakoniwa::control`（`0x420630`）。呼び順の本体は `PlayerActorBase::movement`（`0x41ae58`, Matching: `LiveActor::movement` → `checkDeathArea`） | master file_list / `src/Player/PlayerActorBase.cpp:23` | 関数 | MASTER L3781 | 手 | `PlayerActorBase` に `control` は無い。文の組み立てごと直す |
| `NpadController::mLeftStick / mRightStick` | `sead::ControllerBase::mLeftStick` / `mRightStick`（継承メンバー） | `lib/sead/include/controller/seadControllerBase.h:111` | メンバー | MASTER L2958 | しない | 名前は一致。所属クラスだけ注記してよい |
| `mType` / `mDirSingle` / `mDirDouble` / `mRemain` / `mSingleGuard` | なし | `PlayerJudgePreInputCapThrow` のヘッダーが master・PR に無い | メンバー | MASTER L1298-1305（§8.0 コード） | しない | decomp未命名 |
| `mCurve` / `mContinuous` / `mCount`（PlayerSpinCapAttack） | なし | `PlayerSpinCapAttack` のヘッダーが master・PR に無い | メンバー | MASTER L1358, L1489-1490 | しない | decomp未命名 |
| 坂角度判定の「無名関数」 | なし（label `''`） | master file_list `0x569734`（`Util/PlayerCollisionUtil.o`） | 無名関数 | MASTER L314 | しない | decomp未命名。アドレス `0x569734` を併記するとよい |
| `ThrowBrake` / `ThrowStay` / `ThrowAppend` / `ThrowRolling` / `ThrowRollingBrake` / `TrampleLockOn` | 同名の nerve | PR #1415（HackCap） | nerve名 | MASTER §8.1, §8.11, index/cappy | — | 一致（PR名） |

---

## B. LunaKit RE資料向け

### B.1 JoyPadAccelPoseAnalyzer（`JoyPadAccelPoseAnalyzer.md`, `re-batch/analyzer/{layout_and_update,queries,users,README,HistoryInfo,PoseAxisDir}.md`）

decomp ヘッダーの名前は意味が誤っているもの（`mAccel*` は実際はジャイロ由来の方向・振り速度）がある。方針どおり名前は decomp に合わせ、意味の注記は残す。

| 独自名 | decompの名前 | 出典 | 種類 | 使われている場所 | 安全性 | 備考 |
|---|---|---|---|---|---|---|
| `mPort`（+0x000） | `mControllerPort` | master `JoyPadAccelPoseAnalyzer.h` | メンバー | layout_and_update.md §1-2 | 手 | `mPort` は一般語なので手で |
| `mPlayerNo`（analyzer +0） | `mControllerPort` | 同上 | メンバー | player-input/PlayerInput.md §2 | 手 | 意味注記を残す: 実際はプレイヤー番号（`getPlayerControllerPort(+0)` に通す） |
| `mIsEnableDoubleHand`（+0x008） | `gap00` | 同上 | メンバー | layout_and_update.md, queries.md | しない | decomp仮名。`mIsEnableDoubleHand`（decomp `gap00`） |
| `mIsSwingStateL` / `R` / `Any`（+0x009-0x00b） | `mIsSwingLeft` / `mIsSwingRight` / `mIsSwingAny` | 同上 | メンバー | layout_and_update.md | 機械（表のセル `mIsSwingStateL / R` だけ手） | |
| `mSwingDirL` / `mSwingDirR`（+0x014/+0x01c） | `mAccelLeftVel` / `mAccelRightVel` | 同上 | メンバー | layout_and_update.md, queries.md, users.md | 機械 | 意味が誤った decomp 名: 実体は平滑化角速度から作る振り方向（正規化済み）。PlayerInput の getter は `getSwingLeftHandDir` / `getSwingRightHandDir` |
| `mSwingDirSame`（+0x024） | `mAccelCombinedVel` | 同上 | メンバー | 同上 | 機械 | 両手同方向の合成方向 |
| `mSwingVelL` / `mSwingVelR`（+0x02c/+0x034） | `mAccelLeftAccel` / `mAccelRightAccel` | 同上 | メンバー | layout_and_update.md | 機械 | 意味が誤った decomp 名: 実体は今フレームの角速度（2D、非正規化）。getter `getSwingVelLeftHand` / `RightHand` |
| `mPoseRotZDegreeL` / `R`（+0x03c/+0x040） | `mGyroRoll.x` / `mGyroRoll.y` | 同上 | メンバー | layout_and_update.md | 手 | Vector2f の成分になるので手で |
| `mPose1->dirLeft` / `dirRight` / `dirBoth` | `mAccelLeftVel` / `mAccelRightVel` / `mAccelCombinedVel` | 同上 | メンバー | PlayerInput.md §6 | 機械 | 上と同じ意味注記 |
| `mHistoryL` / `mHistoryR`（+0x048/+0x0d8） | `mHistoryLeft` / `mHistoryRight` | 同上 | メンバー | layout_and_update.md, queries.md | 機械 | |
| `HL` / `HR`（queries.md の略記） | `mHistoryLeft` / `mHistoryRight` | 同上 | 略記 | queries.md | しない | 略記として定義済み |
| `mIsEnablePoseAxisDir`（+0x168）、`byte[0x168]` | `gap01` | 同上 | メンバー | layout_and_update.md, PoseAxisDir.md, users.md, PlayerInput.md §2 | しない（`byte[0x168]` は手で `gap01` に） | decomp仮名 |
| `mPoseAxisDir[0..2]`（+0x170/+0x208/+0x2a0） | `unknown0` / `unknown1` / `unknown2` | 同上 | メンバー | layout_and_update.md | しない | decomp仮名 |
| `mPortOverrideL` / `R`（+0x338/+0x33c） | なし（ヘッダーに無い。sizeof も 0x338 止まり） | 同上 | メンバー | layout_and_update.md, JoyPadAccelPoseAnalyzer.md | しない | decomp未命名 |
| `avgM`（HistoryInfo +0x60） | `mHist0` | 同上（`HistoryInfo`） | メンバー | HistoryInfo.md, queries.md, README.md | 手 | `avgM` は式中の一般名としても使われている |
| `d`（HistoryInfo +0x70） | `mHist1` | 同上 | メンバー | HistoryInfo.md, layout_and_update.md（`mHistoryL.d`）, queries.md | 手 | 1文字なので機械置換不可 |
| `mAvgAngVel`/`avgGyro`（+0x74）、`mAvgAccel`/`avgAccel`（+0x64）、`mAccelRing`（+0x00）、`crossRing`（+0x18）、`mAngVelRing`/`gyroRing`（+0x30）、`mMRing`/`mRing`（+0x48）、`P`（+0x80） | なし（`padding_*`） | 同上 | メンバー | JoyPadAccelPoseAnalyzer.md §2.3, HistoryInfo.md | しない | decomp未命名。2ファイルで呼び方が違う（`mAvgAngVel` vs `avgGyro`）ので、どちらかに揃えるのは別作業 |
| `avgDirL/R`、`ringL/R`、`deltaL/R`、`angRingL/R`、`maxAngleL/R`（PoseAxisDir） | なし（`padding_0`、`unkVec0`(+0x88)、`padding_90`） | 同上（`PoseAxisDir`） | メンバー | PoseAxisDir.md | しない | decomp未命名。資料は「`unkVec0`(+0x88) の位置が誤り」と訂正済み（名前は decomp のまま残す） |
| `calcPoseRotZ` / `FUN_865fdc`（`0x865fdc`） | なし（label `''`） | master file_list `0x865fdc`（`Library/Controller/JoyPadAccelPoseAnalyzer.o`） | 無名関数 | layout_and_update.md §3, analyzer/README.md, JoyPadAccelPoseAnalyzer.md §2.4, §3 | しない | decomp未命名。資料内で2つの呼び方が混在 → `calcPoseRotZ`（decomp未命名、`0x865fdc`）に揃える案 |
| `HistoryInfo::ctor` / `PoseAxisDir::ctor` / `JoyPadAccelPoseAnalyzer::ctor` | コンストラクタ（`HistoryInfo(int)` 等） | file_list `0x864a58` / `0x8650f8` / `0x8649b0` | 関数（略記） | analyzer/README.md | しない | 略記 |

### B.2 PlayerInput（`re-batch/player-input/PlayerInput.md`, `analyzer/users.md`）

| 独自名 | decompの名前 | 出典 | 種類 | 使われている場所 | 安全性 | 備考 |
|---|---|---|---|---|---|---|
| `mActor`（+0x00） | `mLiveActor` | master `PlayerInput.h:153` | メンバー | PlayerInput.md §2-3, §6 | 手 | `mActor` は他クラスにもある |
| `mCollision`（+0x08） | `mPlayerCollision` | `PlayerInput.h:154` | メンバー | PlayerInput.md §2-3 | 手 | |
| `mSpin`（+0x70） | `mSpinInputAnalyzer` | `PlayerInput.h:157` | メンバー | PlayerInput.md | 機械（PlayerInput.md 内） | |
| `mPose1` / `mPose2`（+0x78/+0x80） | `mJoyPadAccelPoseAnalyzer1` / `mJoyPadAccelPoseAnalyzer2` | `PlayerInput.h:158-159` | メンバー | PlayerInput.md | 機械 | 本文の「analyzer1/2」は説明語なので残してよい |
| `mIsDisableInput`（+0x98） | 同名 | `PlayerInput.h:162` | メンバー | — | — | 一致 |
| `mIsMove`（+0x18） | `_18`（decomp仮名） | PR #1415 `PlayerInput.h` | メンバー | PlayerInput.md §3 | しない | getter は `isMove()` |
| `mHasSnapMoveArea`（+0x38）/ `mSnapDir`（+0x3c）/ `mPrevDir`（+0x48） | なし（`gap`） | master / PR #1415 | メンバー | PlayerInput.md §1, §3 | しない | decomp未命名 |
| `mAngleAvg`（+0x50） | `mStickRotateSpeed` | PR #1241 `PlayerInput.h`（getter `getStickRotateSpeed`、`rs::getHackStickRotateSpeed`）。PR #1415 では `_50` | メンバー | PlayerInput.md §3 | 機械 | PR名 |
| `mAngleHist` / `mAngleCap` / `mAngleCount`（+0x58..+0x68） | `_58[3]`（decomp仮名） | PR #1415 | メンバー | PlayerInput.md §2 | しない | decomp仮名 |
| `m2DSwingJumpHold`（+0x88） | `_88`（decomp仮名） | master `PlayerInput.h:160` | メンバー | PlayerInput.md §3 | しない | 資料は既に「decomp 名 `_88`」と併記済み |
| `mCamTimer1P` / `mCamTimer2P`（+0x8c/+0x90） | `_8c` / `_90`（decomp仮名） | PR #1388・#1415 | メンバー | PlayerInput.md §3 | しない | |
| `mDisableTimer`（+0x94） | `_94`（decomp仮名） | PR #1415 | メンバー | PlayerInput.md §3 | しない | |
| `mLatch153`（+0x99） | `_99`（decomp仮名） | PR #1415 | メンバー | PlayerInput.md §3 | しない | |
| `mInPressStickCamArea`（+0x9a） | `_9a`（decomp仮名） | PR #1415 | メンバー | PlayerInput.md §3 | しない | |
| `PreInputCapThrow::update` | `PlayerJudgePreInputCapThrow::update` | file_list（PlayerJudgePreInputCapThrow.o） | 関数（クラス名の省略） | PlayerInput.md §5.1 | 機械 | |

### B.3 帽子投げ（`re-batch/player-input/CapThrow.md`）

| 独自名 | decompの名前 | 出典 | 種類 | 使われている場所 | 安全性 | 備考 |
|---|---|---|---|---|---|---|
| PlayerJudgePreInputCapThrow の `mRemain`(+0x28) / `mSingleGuard`(+0x2c) / `mType`(+0x30) / `mDirSingle`(+0x34) / `mDirDouble`(+0x3c) / `mFlag68`(+0x44) / `mCarry` / `record` | なし | master・PR にヘッダーなし | メンバー | CapThrow.md §1 | しない | decomp未命名 |
| PlayerSpinCapAttack の `mCount`(+0x40) / `mContinuous`(+0x31) / `mCoop`(+0x30) / `mCurve`(+0x58) / `mAfterCatch`(+0x20) / `mPreInput`(+0x28) / `vec52` / `left` / `right` | なし | 同上 | メンバー | CapThrow.md §2 | しない | decomp未命名 |
| `sub_464c88`（アニメ名選択） | なし（label `''`） | master file_list `0x464c88`（PlayerSpinCapAttack.o） | 無名関数 | CapThrow.md §2.2, player-input/README.md | しない | decomp未命名 |
| `SpinCap::appear` | `PlayerStateSpinCap::appear` | file_list `0x481958` | 関数（省略） | CapThrow.md:117 | 機械 | |
| HackCap `+568` / `+612` / `+616` | `_238`（`SwingHandType`）/ `_264`（f32）/ `_268`（Vector2f） | PR #1415 `src/Player/HackCap.h` | メンバー（オフセット表記） | CapThrow.md §2.4, §4 | しない | decomp仮名。オフセットの後に併記する案 |

### B.4 player-physics・scene-stop・rng ほか（`re-batch2/`）

| 独自名 | decompの名前 | 出典 | 種類 | 使われている場所 | 安全性 | 備考 |
|---|---|---|---|---|---|---|
| `mJumpIndex`（+0xb0） | `mContinuousJumpCount` | PR #1327 `PlayerStateJump.h` | メンバー | player-physics/states.md §3.3 | 機械 | PR名 |
| `mCountable` / `countable`（+0xb4） | `mIsContinuousJump` | PR #1327 | メンバー | states.md, rocket-flower-continuous-triple-jump.md | 機械（`mCountable` のみ。ローカル `countable` は手） | PR名 |
| `mIsMoon`、`+0x98 bool IsMoon` | `mIsEnableCapJumpSlowly` | PR #1327 | メンバー | rocket-flower…md:122, states.md §3.1, layout_and_frame.md:61 | 手 | 配置引数名 `IsMoon` と `PlayerConstMoon` は置換しない。意味注記を残す |
| `mGravity`（PlayerStateJump +0xa8） | `mJumpGravity` | PR #1327 | メンバー | states.md §3.3, rocket-flower…md:175,184 | 手 | `mGravity` は他クラスにもある |
| `mExtendFrame` / `mJumpPower` | 同名 | PR #1327 | メンバー | — | — | 一致 |
| `CapActionHistory::clearLandLimit` | `PlayerCapActionHistory::clearLandLimit` | file_list `0x42ddb0` | 関数（省略） | scene-stop/demo.md:104 | 機械 | |
| `BindKeeper::resetInvalidTimer` | `PlayerBindKeeper::resetInvalidTimer` | file_list `0x42dd24` | 関数（省略） | demo.md:104 | 機械 | |
| `CarryKeeper::updateCollideLockUp` | `PlayerCarryKeeper::updateCollideLockUp` | file_list `0x42e688` | 関数（省略） | layout_and_frame.md:133 | 機械 | |
| `DamageKeeper::update` | `PlayerDamageKeeper::update` | file_list `0x43f4c4` | 関数（省略） | layout_and_frame.md:106 | 機械 | |
| `ExternalVelocity::update` | `PlayerExternalVelocity::update` | file_list `0x440dec` | 関数（省略） | layout_and_frame.md:149 | 機械 | `ExternalVelocity(+0x70)` の表記は別（手） |
| `StateHack::isIgnoreUpdateCollider` | `PlayerStateHack::isIgnoreUpdateCollider` | file_list `0x46f3c0` | 関数（省略） | layout_and_frame.md:117 | 機械 | |
| `ActionKeeper::updatePrev` | `al::ActorActionKeeper::updatePrev` | file_list `0x7ff4fc` | 関数（省略） | layout_and_frame.md:97 | 機械 | |
| `PAH::…` | `PlayerActorHakoniwa::…` | — | 略記 | player-physics/exe_flows.md（多数） | しない | 関数名部分は decomp と一致。略記のまま |
| `sub_41f8f4` / `sub_420438` / `sub_420b58` / `sub_42166c` / `sub_4229d0` / `sub_425d70`(=`FUN_425d70`) / `sub_4273f4` / `sub_42967c` / `sub_42983c`(=`FUN_42983c`) / `FUN_429b44` | なし（label `''`） | master file_list（すべて `Player/PlayerActorHakoniwa.o`） | 無名関数 | exe_flows.md, layout_and_frame.md, teleport.md | しない | decomp未命名。`sub_`/`FUN_` の混在は別途どちらかに統一 |
| 無名関数 `0x958c60` | なし | file_list（`Library/Nature/NatureUtil.o`） | 無名関数 | rocket-flower…md:195 | しない | decomp未命名 |
| 坂角度判定本体 `0x569734` | なし | file_list（`Util/PlayerCollisionUtil.o`） | 無名関数 | collision.md:82, player-physics/README.md:67 | しない | decomp未命名 |
| `FUN_a34e4` | なし | file_list `0x0a34e4`（`Boss/Koopa/KoopaStateThrowCap.o`） | 無名関数 | rng/03_users.md, rng/04_lunakit_hooks.md, rng/README.md | しない | decomp未命名 |
| `FUN_2ce454` | なし | file_list（`MapObj/Motorcycle.o`） | 無名関数 | analyzer/users.md:34 | しない | decomp未命名 |
| `FUN_867374` | なし | file_list（`Library/Controller/NpadController.o`） | 無名関数 | input/01, 02, README | しない | decomp未命名 |
| `execute`（`0x510de4`） | なし | file_list（`Sequence/HakoniwaSequence.o`） | 無名関数 | stage-gamedata/savedata-autosave.md:40 | 手 | decomp未命名。文脈は未確認 |
| DokanMaze / KoopaStateThrowCap の `mRepeat` / `mDamage` / `mSlots` / `mSlotNum` / `mExits` / `mExitNum` / `mStartDokan` / `mMissDokan` / `mNextLevel` / `mIsNoMiss` / `mPointNum` / `mElems` / `mCur` / `mHolder` | なし | master・PR にヘッダーなし | メンバー | rng/03_users.md | しない | decomp未命名 |
| `mGyroStatus` / `mSwingLeft` / `hist0` / `hist1` | （LunaKit 同梱の古いヘッダーの名前） | — | メンバー | decomp-diff.md | しない | LunaKit 側ヘッダー名の記録なので対象外 |
| `STAS::*` / `TasHolder` / `DevGuiManager` / `PracticeUI` / `InPacket*` / `mIsStartPending` / `mNextFrame` / `mSpeedupFrame` / `mStatePause` | — | — | LunaKit・smo-practice側 | frame-loop/, scene-stop/lunakit-frame-control.md, input/06 | しない | SMO 本体ではないので対象外 |
| input/ の `mLeftStick` / `mPadRelease` / `mNpadStates` / `mWrappers` ほか | 同名 | `lib/sead`・`lib/NintendoSDK` | メンバー | re-batch/input/* | — | 一致 |

---

## C. 当時の置換例（再適用しない）

MASTER 用（`SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md` のみ）:
```
s/\bmPose1\b/mJoyPadAccelPoseAnalyzer1/g
s/\bmCountable\b/mIsContinuousJump/g
s/\bFinalGate::startBreakPillar\b/MoonBasementFinalGate::startBreakPillar/g
s/\bCapActionHistory::clearLandLimit\b/PlayerCapActionHistory::clearLandLimit/g
```

RE資料用（対象ファイルを限定して流す）:
```
# re-batch/analyzer/*.md, JoyPadAccelPoseAnalyzer.md
s/\bmIsSwingStateAny\b/mIsSwingAny/g
s/\bmIsSwingStateL\b/mIsSwingLeft/g
s/\bmIsSwingStateR\b/mIsSwingRight/g
s/\bmSwingDirSame\b/mAccelCombinedVel/g
s/\bmSwingDirL\b/mAccelLeftVel/g
s/\bmSwingDirR\b/mAccelRightVel/g
s/\bmSwingVelL\b/mAccelLeftAccel/g
s/\bmSwingVelR\b/mAccelRightAccel/g
s/\bmHistoryL\b/mHistoryLeft/g
s/\bmHistoryR\b/mHistoryRight/g
# re-batch/player-input/PlayerInput.md
s/\bmPose1\b/mJoyPadAccelPoseAnalyzer1/g
s/\bmPose2\b/mJoyPadAccelPoseAnalyzer2/g
s/->dirBoth\b/->mAccelCombinedVel/g
s/->dirLeft\b/->mAccelLeftVel/g
s/->dirRight\b/->mAccelRightVel/g
s/\bmSpin\b/mSpinInputAnalyzer/g
s/\bmAngleAvg\b/mStickRotateSpeed/g
s/\bPreInputCapThrow::update\b/PlayerJudgePreInputCapThrow::update/g
# re-batch/player-input/CapThrow.md
s/\bSpinCap::appear\b/PlayerStateSpinCap::appear/g
# re-batch2/player-physics/{states,rocket-flower-continuous-triple-jump}.md
s/\bmJumpIndex\b/mContinuousJumpCount/g
s/\bmCountable\b/mIsContinuousJump/g
# re-batch2/scene-stop/demo.md, re-batch2/player-physics/layout_and_frame.md
s/\bCapActionHistory::clearLandLimit\b/PlayerCapActionHistory::clearLandLimit/g
s/\bBindKeeper::resetInvalidTimer\b/PlayerBindKeeper::resetInvalidTimer/g
s/\bCarryKeeper::updateCollideLockUp\b/PlayerCarryKeeper::updateCollideLockUp/g
s/\bDamageKeeper::update\b/PlayerDamageKeeper::update/g
s/\bExternalVelocity::update\b/PlayerExternalVelocity::update/g
s/\bStateHack::isIgnoreUpdateCollider\b/PlayerStateHack::isIgnoreUpdateCollider/g
s/\bActionKeeper::updatePrev\b/al::ActorActionKeeper::updatePrev/g
```
注意: `\b` は GNU sed 前提。`PlayerCapActionHistory::` などの長い名前の中では `\b` が成立しないので二重置換にならない。置換後、表のセル `mIsSwingLeft / R` などは手で整える。

## D. 旧名を別名として残す書き方の案

- decomp名あり: 各ファイルの初出だけ `mAccelLeftVel`（旧称 `mSwingDirL`。実体はジャイロ由来の振り方向）、以降は decomp名だけ。
- PR名: `mIsContinuousJump`（PR #1327 の名前、旧称 `mCountable`）。PR がマージされたら「PR #1327 の」を外す。
- decomp仮名: `mDisableTimer`（decomp仮名 `_94`、PR #1415）のように、こちらの名前を主にして仮名を併記。decomp で正式名が付いたら置換する。
- decomp未命名: `calcPoseRotZ`（decomp未命名、`0x865fdc`）。アドレスを必ず添え、file_list の label が付いたときにアドレスで突き合わせられるようにする。

---

## 未照合の範囲

- MASTER の地の文（コードブロック・backtick 外）の識別子。`PlayerActionAirMoveControl::update` 抜粋の `counter` / `holding` / `extendFrame`、`updateCollider` 抜粋の `externalVelocity` / `worldEndPushBack` と、decomp master `PlayerActionAirMoveControl.h` との照合。
- `re-batch2/player-physics/states.md` §3.5 の AirMoveControl のオフセット名（`+0x34 extendFrame` など）。
- `re-batch/frame-loop/frame-loop.md` の `mCurrentStageScene`、`re-batch2/scene-stop/{lunakit-frame-control,pause-menus}.md` の `EffectSystem::mIsUpdateKit`、`scene-stop/demo.md` の `mWipe` / `mWorldMap`、`StageSceneNrvStagePause` / `StageSceneStateStagePause::exeWait` / `WindowStagePause::tryPauseScene` / `ProjectNfpDirector::start` / `StageScene::movement` / `Tsukkun::trySpin` / `YukimaruRacePlayer::isSwingDir`（file_list に完全一致なし。`isSwingDirLeft/Right` の略記と思われる）。
- `re-batch2/actor-system/*`（`Octree::*`、`CalcView::execute`、`MovementCalcAnim::execute`、`Update::createExecutorListTable` などの略記）、`re-batch2/stage-gamedata/*`、`re-batch2/hackcap/`、`.s` / `.tsv` ファイル全般。
- 旧調査の名前とアドレスの自動照合で出た84件のうち、冒頭の3件以外は今回個別に再確認していない。
