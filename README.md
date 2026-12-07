# SMO TAS Technical Reference — 索引

Super Mario Odyssey TASの技術reference。本文は [MASTER（本文はこの1ファイル）](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md) にある。このREADMEは、エージェントが用語・質問からMASTERの節と元ソースへ最短で移動するための索引。

## 使い方

- まず下の[カテゴリー](#カテゴリー)表で、質問や用語がどのカテゴリーに入るかを決め、そのカテゴリーのREADMEへ移動する（例: 「斜め投げの効果は？」→ [Cappy・帽子投げ](index/cappy/README.md)）。カテゴリーのREADMEに、用語辞書・質問→参照先・元ソースがある。そこからMASTERの該当節だけを読む。用語で直接探すときは `grep -rn '<用語>' index/`、MASTERの全見出しは `grep -n '^#' SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md`。
- 略語の展開は[Wikiの略語一覧](https://smo.wiki/List_of_common_abbreviations)が基準。一覧に無い略語は推測で展開しない。
- 状態ラベル（`[Wiki]`、`[Movement Data]`、`[Current code]`、`[Discord観測]`、`[Game code 1.0.0]`、`[Game code推定]` 等）の定義はMASTERの[状態ラベルの定義表](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#情報の状態ラベル)。
- ゲームコード解析（RE）での裏付けは、MASTER本文の各節末尾の `RE裏付け:`（一致 / 差異）と `[未RE]` に書かれている。未RE項目は `grep -n '未RE' SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md`、裏付け済みの記載は `grep -n 'RE裏付け:' SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md` で探せる。未REの作業リスト（優先度A/B/C、MASTERの節、関係する関数）は [未RE作業リスト](research/re-todo.md)。
- 原資料: [Discord export（5 channel、変更・整形上書き禁止）](sources/discord/raw)。[監査前の旧版](SMO_TAS_Technical_Reference_MASTER_pre_audit.md)は参照のみ。

カテゴリーREADMEの辞書の「RE裏付け」列: **済** = 主要な主張がゲームコードで確認済み / **部分** = 一部だけ確認済み、定数の一致のみ、または差異あり / **未RE** = RE資料で未解析 / **—** = tool仕様でRE対象外。MASTERの `RE裏付け:` / `[未RE]` の記載に従って付けた。

---

## カテゴリー

| カテゴリー | 内容 | 含まれる用語（キーワード） |
|---|---|---|
| [基礎・フレーム処理・判定](index/frame-and-basics/README.md) | 座標と速度の扱い、1フレームの処理順と入力が効くframe、actor更新順、接地・坂の判定、Marioのstate名、先行入力、damage・即死床の判定 | u / u/fr / u/fr²、Internal Velocity / Observed Velocity、Facing / Initial Angle、Force Angle / Joystick Magnitude 等、frame loop、nerve / exe、actor更新順 / sensor、Marioの1frame / 位置の積分、接地 / 着地 / 坂の角度、code state名、buffer（先行入力）、入力無効タイマー、PlayerConst / BYML、damage床 / 即死床 / 吹き飛ばし、床・壁・天井の角度（70°/110°）、地面の平均法線、足場の運搬（collide） |
| [地上移動・Coyote・Jump](index/ground-and-jump/README.md) | Run・Crouch・Coyote・first grounded frame、Single / Double / Triple Jumpの初速と成立条件、LJ・Backflip・Sideflip、Rocket Flower中の連続TJ、PlayerConstの値 | Running / Walking、Crouching / crouch slide、Coyote（Running Coyote）、Moonwalk Coyote、Waiting-state Coyote、First Grounded Frame、LJ、Backflip、Sideflip、A/B hold、Single / Double Jump、TJ、False Triple、TJの曲げ、Moon TJ、Backwards TJ、Dive、RF、Hosui（ホウスイ）、踏みつけjump、jump初速のv（mVelocityFront）、Crouch Walkの旋回、hold延長の重力なしframe数、jumpの水平cap（AirMoveControl::setup） |
| [Vectoring・向き・Spin・GP・壁](index/vectoring-spin-gp-wall/README.md) | Vectoring・Initial Angle・√2 speed、Pivot・Quickturn・Angular Velocity Storage、Spin・Spinpound、Ground Pound・GPJ・Dive、Wall Slide・Wall Jump・Ledge Grab | Vectoring、√2 speed、vectorableでないaction、Moving platform inheritance、Speedflip、Pivot / Moving Pivot、QT、Angular Velocity Storage、Spinning、SJ、Spindrill、SP / SPJ、GP、GPJ、GP中Dive、Wall Slide / WJ / Ledge Grab、空中の旋回の式（PlayerActionTurnControl）、足場慣性、bonk角度55°・wall slide条件・WJ履歴、GPの空中停止、Diveの初速、空中加速のFront/Back切り替え・軸の固定、calcJumpInertia（足場慣性のcos倍）、moveDivingJump |
| [Cappy・帽子投げ・Cap Bounce](index/cappy/README.md) | 帽子投げの種類（ボタン / MCCT / 斜め投げ / Up・Down・Spin throw）と投げフレーム、振り判定、HCT、Cap Return Spin・CRJ、Grounded CT・Framethrow、Cap Bounce・偽シラネ | CT、MCCT、curve MCCT（斜め投げ / カーブ投げ）、UT、DT、ST、Double throw、TT、2P Fakethrow、home-able / fully thrown、Edge CT、HCT、Cap Return Spin、CRJ、RCCRJ、motion（振り）、HackCap state、Grounded CT / Cap Throw Redirect、CB、CB refresh flags、偽シラネ、CDB、CT → Dive → CB、Cappyの軌道（直線・カーブ・Spiral）、capture中の入力・落下猶予、FT（Framethrow）、Double framethrow、空中CT（SpinAir）・CT後の落下、CT中のGP受付（isEnableCancelHipDrop）、HCT可能期間（isEnableAppendAttack）、再投げ（isEnableReThrowCap）、FTの速度処理（appear / alongVectorNormalH）、氷のGrounded CT |
| [Roll・Roll Cancel・Slope](index/roll-and-slope/README.md) | Roll・Roll Boost・Sand Effect・Goldfire、RC・IRC・RCJ・RCV・Motion RC、QT Roll、RCB・Shirane Bounce、Slope・Jumpfire | Roll、RB、Roll restart、Roll 1f目 / tilt補間、Sand Effect、Goldfire、RC、IRC、Edge RC / RCV、RCJ、Motion RC / UTRC、QT Roll、RCB、TTRCB、SB / Shirane、Jumpfire、Divefire / Vaultfire / SJF・DJF・TJF・CRJF・RCJF、slope slide、坂のRollの式 |
| [水中・2D](index/water-and-2d/README.md) | Surface swim・水中GP・Underwater CB・水面走り、2D areaの移動と振り入力 | Water movement、Surface CT、Quick Swim / Power Swim、Underwater GP / CB、水面走り、2D、2Dの振り、ICRC |
| [Glitch・Clip・Skew・CRC](index/glitch-and-clip/README.md) | Classic Skew・Slope Skew・RCC、各Clip・DSWC・見えない壁・地形collision、Upwarp、2P Cappy・CRC | Skew（Classic Skew）、Roll Skew CT方向、Slope Skew、RCC、Surface Clip、Seam / Ledge / Corner clip、Cap Throw Clip、Rocket Flower Clip、DSWC、OOB、Upwarp、見えない壁（object由来）、地形collision / KCL、CRC、OCRC、SCRC、S2W、動く当たり判定・KCLの球判定・汎用actorのcollider、PlayerCollider、刻み幅、姿勢の補間、足の矢印、壁の縁チェック、onCutCollideAffectDir |
| [TAS tool・入力注入](index/tas-tools/README.md) | Vector Calculator、LunaKit（speedup・TAS frame対応・TP）、STAS input injection（controller・motion）、Absolute Joystick、TSV-TAS-2、Gyro | TAS、VC、LunaKit / hakkun、Speedup、Stage Pause / Speed Until Frame、TAS frame対応、TP、STAS、controller処理の差、JoyPadAccelPoseAnalyzer、Joy-Con legality、Absolute Joystick、TSV-TAS-2、`/demo`、Gyro / Orientation、Brute Force / OdysseyPhysics、VCとコードの差異（空中CT・Grounded CT） |
| [Scene・時間停止・stage・save・RNG](index/scene-stage-rng/README.md) | pause・hitstop・demo・loadで何が止まるか、stage遷移・scenario・checkpoint・Moon取得・autosave、国間移動・初到着デモ・落下死、RNGとdesync、version差 | 状況別の更新、hitstop、menu / snapshotの開始判定、CS / demo、Regaining Control、LZ / load、scenario / stage遷移、CP、Moon取得 / autosave、RNG、RNGを進める処理、stage-name seed、tick seed Random、Load中のRNG競合、clipping、乱数値の変換式、Version差、国間移動 / HomeStatus、初到着デモ / scenario camera、落下死 / DeathArea、NPCの初回会話、clip timing cue、Bind（PlayerPuppet）とデモ |

用語の正式展開は[Wikiの略語一覧](https://smo.wiki/List_of_common_abbreviations)に従う。技名はWiki・コミュニティの英語名のまま。「内部名」はSMOのコード上のstate名・関数名・PlayerConst名。

## その他の質問

| 知りたいこと | MASTERの節 | 元ソース |
|---|---|---|
| 古い説・棄却された説の見分け方 | [Appendix F. 古い/棄却された研究を誤って使わないためのメモ](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#appendix-f-古い棄却された研究を誤って使わないためのメモ)、[Appendix J. Old Sheet Data（current factとして使わない）](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#appendix-j-old-sheet-datacurrent-factとして使わない)、[Appendix K-3. 旧説明から修正したもの](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#k-3-旧説明から修正したもの) | — |

## Wiki略語でMASTERに節が無いもの（参考）


MASTERには節が無いが、Discord・Wikiで見かけるWiki略語。展開は[Wikiの略語一覧](https://smo.wiki/List_of_common_abbreviations)のまま。

| 略語 | Wikiの展開 | 略語 | Wikiの展開 |
|---|---|---|---|
| CBV | Cap bounce vector | GPC | Ground pound cancel |
| CDA | Ceiling detection abuse | MCCTRC | Motion-controlled cap throw roll cancel |
| C-frame / CFT / CFU | Capture frame / Capture frame teleportation / Capture frame untethering | STRC / DTRC | Spinthrow roll cancel / Downthrow roll cancel |
| D2W | Death-to-win（a type of Cappy return cancel） | UTRCCRJ | Upthrow roll cancel cap return jump |
| DV / UDV | Divevault / Up-down vault | FT | Framethrow |
| FRC / ICC / LJCC | Forced release clip / Ice Corner Clip / Lol, just crouch clip | SS / FPSS | Snapshot / First-person snapshot |
| GCJ / GNJ / PNJ | Goomba chain jump / Goomba nut jumping / Pokio nut jumping | RFR | Rocket Flower refresh |
| KFR | Koopa Freerunning（[§0 略語・基本用語](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#0-略語基本用語)に記載） | 1P / 2P | One-player / Two-player（[§0 略語・基本用語](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#0-略語基本用語)に記載） |

カテゴリ名・route名（AM、ASM、DSS、WP 等）はWikiの略語一覧を直接見る。

---

## 元ソース一覧

SMO 1.0.0（build ID `3ca12dfaaf9c82da064d1698df79cda1`）の逆アセンブルとOdysseyDecompの照合によるRE資料。LunaKitのprivate repoにあり、リンクはcommit `0d3eb30` に固定している（閲覧には権限が必要）。MASTERの `[Game code 1.0.0]` / `[Game code推定]` の元ソースである。

| 領域 | 資料 | 対応するMASTERの節 |
|---|---|---|
| 全体 | [RE資料全体の前提（対象バイナリ・検証ラベル）][re-root]、[OdysseyDecompとの差分確認][re-decomp] | [情報の状態ラベル（`[Game code 1.0.0]`）](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#情報の状態ラベル) |
| 入力パイプライン（HID → controller） | [入力パイプラインの索引][in]、[HID読み取りとスタイル判定][in-1]、[NpadControllerのボタン対応・stick処理][in-2]、[trigger / release / repeat / stick方向bitの作り方][in-3]、[controller addon（motion等）][in-4]、[alの入力判定関数一覧][in-5]、[実機入力とSTAS注入の比較][in-tas] | [§2.4 1フレームの処理順](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#24-1フレームの処理順)、[§25.1.1 ゲーム本来のcontroller処理とSTASとの差](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#2511-ゲーム本来のcontroller処理とstasとの差)、[§24.2 LunaKit speedupの仕組み](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#242-lunakit-speedupの仕組み) |
| 振り判定 | [振り判定（JoyPadAccelPoseAnalyzer）の解説][jpa]、[振り解析器の関数索引][an]、[振り解析器のメンバ配置とupdate][an-layout]、[加速度・角速度の履歴計算][an-hist]、[姿勢軸ごとの回転履歴][an-pose]、[振り判定の問い合わせ関数][an-q]、[振り・姿勢を使うゲーム側の処理一覧][an-users]、[振り判定シミュレーション結果][an-sim] | [§8.0 帽子投げの種類](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#80-帽子投げの種類)、[§8.10 振り（motion）とボタンの受け付け一覧](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#810-振りmotionとボタンの受け付け一覧)、[§12.5 Motion RC](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#125-motion-rc)、[§25.2.1 ゲームの振り判定（JoyPadAccelPoseAnalyzer）](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#2521-ゲームの振り判定joypadaccelposeanalyzer)、[§28 Gyro / Orientation](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#28-gyro--orientation)、[Appendix E. Motion Throw Handedness](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#appendix-e-motion-throw-handedness) |
| PlayerInput・Cap Throw | [PlayerInput関連資料の索引][pi]、[PlayerInputの判定関数一覧（ボタン / 振り）][pi-pi]、[Cap Throwの種類・向き・投げフレーム・先行入力][pi-capthrow]、[TAS向け早見表（入力から行動までのframe）][pi-quick] | [§2.9 1フレーム内の入力処理順](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#29-1フレーム内の入力処理順)、[§3.9 先行入力・入力無効・state遷移の優先順](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#39-先行入力入力無効state遷移の優先順)、[§8.0 帽子投げの種類](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#80-帽子投げの種類)、[§8.2.1 投げフレーム・種類・先行入力（game code）](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#821-投げフレーム種類先行入力game-code)、[§8.7 Homing Cap Throw (HCT)](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#87-homing-cap-throw-hct)、[§8.10 振り（motion）とボタンの受け付け一覧](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#810-振りmotionとボタンの受け付け一覧)、[§11.6 Consecutive Roll restartのdecomp model](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#116-consecutive-roll-restartのdecomp-model)、[§12.5 Motion RC](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#125-motion-rc)、[§16A.12 2Dでの振り入力](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#16a12-2dでの振り入力)、[§25.1.1 ゲーム本来のcontroller処理とSTASとの差](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#2511-ゲーム本来のcontroller処理とstasとの差)、[Appendix D. Regaining Control](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#appendix-d-regaining-control)、[Appendix E. Motion Throw Handedness](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#appendix-e-motion-throw-handedness) |
| フレーム順・TAS frame | [frame loop資料の要約][fl]、[1フレームの呼び出し順と状況別の更新][fl-main]、[script frameとactor更新回数の対応][fl-map] | [§2.4 1フレームの処理順](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#24-1フレームの処理順)、[§2.9 1フレーム内の入力処理順](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#29-1フレーム内の入力処理順)、[§24.8 TAS frameとgame更新回数の対応](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#248-tas-frameとgame更新回数の対応)、[§29.5 状況別: 何が止まり何が進むか](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#295-状況別-何が止まり何が進むか)、[§29.9 stage遷移とロードのframe構造](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#299-stage遷移とロードのframe構造) |
| ヒットストップ・ポーズ・デモ | [時間停止・ポーズ・デモ資料の要点][ss]、[hitstop（SceneStopCtrl）の仕組み][ss-hit]、[ポーズ・マップ・スナップショットの判定][ss-pause]、[デモとdemo puppetの仕組み][ss-demo]、[LunaKitのpause・speedupとゲーム側の時間][ss-lk] | [§24.2 LunaKit speedupの仕組み](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#242-lunakit-speedupの仕組み)、[§24.6 Speed Until Frame](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#246-speed-until-frame)、[§24.7 Speedupとdesyncの可能性](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#247-speedupとdesyncの可能性)、[§27.3 /demo](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#273-demo)、[§29.5 状況別: 何が止まり何が進むか](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#295-状況別-何が止まり何が進むか)、[§29.6 ヒットストップ（scene stop）](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#296-ヒットストップscene-stop)、[§29.7 メニュー / スナップショット / デモの開始判定順](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#297-メニュー--スナップショット--デモの開始判定順)、[§29.8 デモ（cutscene）の仕組み](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#298-デモcutsceneの仕組み)、[Appendix D. Regaining Control](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#appendix-d-regaining-control) |
| Marioの物理 | [Mario物理資料の要点][pp]、[Marioの各stateの遷移条件と数値][pp-states]、[各stateのexe処理の流れ][pp-exe]、[Marioのメンバ配置とframe内の処理順][pp-layout]、[接地・壁・天井の判定][pp-collision]、[TP（demo puppet経由）後の状態][pp-tp]、[PlayerConstの解説][pp-const]、[PlayerConst全615項目の既定値表][pp-const-tsv]、[Rocket Flower中の連続Triple JumpとHosui][pp-rf] | [§2.6 1 frame内のMarioの処理順と位置の積分](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#26-1-frame内のmarioの処理順と位置の積分)、[§2.7 接地・着地・坂角度のcode上の定義](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#27-接地着地坂角度のcode上の定義)、[§2.8 Marioのcode上のstate名と通称](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#28-marioのcode上のstate名と通称)、[§3.3 Crouching](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#33-crouching)、[§3.7 Waiting-state Coyote](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#37-waiting-state-coyote)、[§3.8 First Grounded Frameの特殊性](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#38-first-grounded-frameの特殊性)、[§3.9 先行入力・入力無効・state遷移の優先順](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#39-先行入力入力無効state遷移の優先順)、[§3.10 Long Jump（LJ）](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#310-long-jumplj)、[§3.11 Backflip / Sideflip](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#311-backflip--sideflip)、[§4.1 A/B hold](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#41-ab-hold)、[§4.3 Double Jump](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#43-double-jump)、[§4.5.1 連続Jumpのcode model](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#451-連続jumpのcode-model)、[§4.10 Rocket Flower中の連続Triple Jump](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#410-rocket-flower中の連続triple-jump)、[§5.5.2 Moving platform velocity inheritance](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#552-moving-platform-velocity-inheritance)、[§7.6 Ground Pound / GPJ / GP中Dive](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#76-ground-pound--gpj--gp中dive)、[§7.7 Wall Slide / Wall Jump / Ledge Grab](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#77-wall-slide--wall-jump--ledge-grab)、[§8.9 Cap Return Jump (CRJ)](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#89-cap-return-jump-crj)、[§10.3.1 Refresh flags](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#1031-refresh-flags)、[§16.13 Water surfaceからJump](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#1613-water-surfaceからjump)、[§24.9 TP後のMarioの状態](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#249-tp後のmarioの状態)、[Appendix B-2. PlayerConst既定値とMovement Data / Wikiの照合](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#b-2-playerconst既定値とmovement-data--wikiの照合) |
| 乱数 | [RNG資料の要点][rng]、[GlobalRandomのalgorithm・seed・変換式][rng-core]、[RNGのseed・消費のtiming][rng-timing]、[RNGを使う処理の一覧][rng-users]、[LunaKitでRNGを扱う方法][rng-hooks] | [§30.1.1 RNGを進める処理（1.0.0 code）](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#3011-rngを進める処理100-code)、[§30.1.2 個別の抽選（1.0.0 code）](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#3012-個別の抽選100-code)、[§30.2.1 1.0.0 codeで見たGlobalRandomとstage-name seed](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#3021-100-codeで見たglobalrandomとstage-name-seed)、[§30.2.2 GlobalRandomとは別のtick seed Random](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#3022-globalrandomとは別のtick-seed-random)、[§30.3.1 Load中の競合とBGM区間抽選（1.0.0 code）](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#3031-load中の競合とbgm区間抽選100-code)、[§30.5 Speedupとの関係](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#305-speedupとの関係)、[§30.6 Camera / clipping依存の消費](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#306-camera--clipping依存の消費)、[§30.7 乱数値の変換式（予測用）](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#307-乱数値の変換式予測用)、[§24.7 Speedupとdesyncの可能性](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#247-speedupとdesyncの可能性) |
| stage・save | [stage・save資料の要点][sg]、[stage遷移とscenario決定][sg-st]、[Checkpoint warpの条件とframe][sg-cp]、[Moon取得の記録][sg-shine]、[save dataとautosave][sg-save] | [§29.10 Stage遷移・scenarioの挙動（1.0.0 code）](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#2910-stage遷移scenarioの挙動100-code)、[§29.11 Checkpoint warpの条件とframe（1.0.0 code）](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#2911-checkpoint-warpの条件とframe100-code)、[§29.12 Moon取得の記録とautosave（1.0.0 code）](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#2912-moon取得の記録とautosave100-code) |
| actor | [actor system資料の要点][actor]、[actor一覧の取り方][actor-enum]、[actor更新順（実行表）とsensor判定][actor-exec]、[actorの構成要素（clipping等）][actor-comp]、[actorの生成・kill・LunaKitでの扱い][actor-life] | [§2.5 1 frame内のactor更新順とsensor判定（1.0.0 code）](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#25-1-frame内のactor更新順とsensor判定100-code)、[§30.6 Camera / clipping依存の消費](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#306-camera--clipping依存の消費) |
| Cappy（HackCap、**未完・未検証**） | [HackCap（Cappy）RE（未完）][hc]、[HackCap関数表（未完・未検証）][hc-func] | [§8.1 home-able と fully thrownを分ける](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#81-home-able-と-fully-thrownを分ける)、[§8.11 Cappy（HackCap）の内部state名（1.0.0 code）](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#811-cappyhackcapの内部state名100-code) |

OdysseyDecomp（MonsterDruide1/OdysseyDecomp）の**未マージPR・作業ブランチ**も元ソースにしている。LunaKitの `research/OdysseyDecomp-prs/` に保存したもの（commit `3e71f89` 固定）で、MASTERでは `[Decomp PR #番号 / Matching]` などのラベルで区別する（[ラベルの定義](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#情報の状態ラベル)）。主なもの: [PlayerStateJump（PR #1327、jump初速・TJ chain・踏みつけ）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp)、[HackCap（PR #1415、Cappyの軌道・HCT。中核はWip）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp)、[Library/Collision（PR #1404、床・壁・天井の分類、動く当たり判定、KCL、al::Collider）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/)、[PlayerHackInputFunction（PR #1241、capture中の入力）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1241/files/src/Util/PlayerHackInputFunction.cpp)、[PlayerPuppetFunction（PR #1316、Bind）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1316/files/src/Util/PlayerPuppetFunction.cpp)、[PlayerActionTurnControl（作業ブランチ、旋回）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/branch-PlayerActionTurnControl/files/src/Player/PlayerActionTurnControl.cpp)。

SMO 1.0.0 を Ghidra（headless）で decompile した結果 [`re100_all.c`（LunaKit `618613e`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c) も元ソースにしている（decomp未実装の `PlayerActionAirMoveControl`・`PlayerStateSpinCap`・`PlayerCollider` など）。MASTERでは `[Game code 1.0.0]`（Ghidra decompile）と書き、行範囲を固定したリンクを節の末尾に付けている。主な対応: 空中移動・足場慣性・Dive → §3.8、§4.1、§4.9、§5.1、§5.4、§5.5.2、Mario側の帽子投げ → §8.1、§8.5、§8.12、§9、Marioの衝突処理 → [§20.9 Marioの衝突処理（PlayerCollider, 1.0.0 code）](SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#209-marioの衝突処理playercollider-100-code)。

smo-practice-3（SMO **1.3.0** のpractice mod、private、commit `b8da10a` 固定）のRE資料も元ソースにしている。大半は1.3.0のコード解析なので、MASTERでは `[Game code 1.3.0]` / `[実行log 1.3.0]`（エミュでのlog観測）として1.0.0の記述と区別している。主な対応: [RE作業メモ一式](https://github.com/Asitano-Syuyaku/smo-practice-3/tree/b8da10a/docs/re)（damage判定 → §2.10、見えない壁・collision → §20.6〜20.7、TPの掃引 → §24.9、デモ・遷移・checkpoint・Moon・save → §29.8〜29.17）。

[re-root]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/README.md
[re-decomp]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/decomp-diff.md
[jpa]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/JoyPadAccelPoseAnalyzer.md
[in]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/input/README.md
[in-1]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/input/01_NinJoyNpadDevice_calc.md
[in-2]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/input/02_NpadController_calcImpl.md
[in-3]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/input/03_Controller_calc.md
[in-4]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/input/04_addons.md
[in-5]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/input/05_al_input_functions.md
[in-tas]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/input/06_tas_injection_comparison.md
[an]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/analyzer/README.md
[an-layout]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/analyzer/layout_and_update.md
[an-hist]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/analyzer/HistoryInfo.md
[an-pose]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/analyzer/PoseAxisDir.md
[an-q]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/analyzer/queries.md
[an-users]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/analyzer/users.md
[an-sim]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/analyzer/sim_result_default.md
[pi]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/README.md
[pi-pi]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/PlayerInput.md
[pi-capthrow]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/CapThrow.md
[pi-quick]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/TAS-quickref.md
[fl]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/frame-loop/README.md
[fl-main]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/frame-loop/frame-loop.md
[fl-map]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/frame-loop/tas-frame-mapping.md
[ss]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/scene-stop/README.md
[ss-hit]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/scene-stop/hitstop.md
[ss-pause]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/scene-stop/pause-menus.md
[ss-demo]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/scene-stop/demo.md
[ss-lk]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/scene-stop/lunakit-frame-control.md
[pp]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/README.md
[pp-states]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/states.md
[pp-exe]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/exe_flows.md
[pp-layout]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/layout_and_frame.md
[pp-collision]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/collision.md
[pp-tp]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/teleport.md
[pp-const]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst.md
[pp-const-tsv]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst_table.tsv
[pp-rf]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/rocket-flower-continuous-triple-jump.md
[rng]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/rng/README.md
[rng-core]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/rng/01_rng_core.md
[rng-timing]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/rng/02_timing.md
[rng-users]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/rng/03_users.md
[rng-hooks]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/rng/04_lunakit_hooks.md
[sg]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/stage-gamedata/README.md
[sg-st]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/stage-gamedata/stage-transition.md
[sg-cp]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/stage-gamedata/checkpoint.md
[sg-shine]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/stage-gamedata/shine.md
[sg-save]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/stage-gamedata/savedata-autosave.md
[actor]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/actor-system/README.md
[actor-enum]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/actor-system/01_enumeration.md
[actor-exec]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/actor-system/02_execute.md
[actor-comp]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/actor-system/03_components.md
[actor-life]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/actor-system/04_lifecycle_and_lunakit.md
[hc]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/hackcap/README.md
[hc-func]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/hackcap/functable.tsv
