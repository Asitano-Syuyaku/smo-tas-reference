# 未RE作業リスト（SMO 1.0.0中心・版別の確認を含む）

[MASTER](../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md) の未解明点を、コードの確認・版別のデータ照合・実測に分ける。本文には旧説の直後に解決結果を追記した箇所があるため、`[未RE]` の検索結果は後続の訂正まで読む。

- 既存のRE結果: [LunaKit RE（commit `0d3eb30`）](https://github.com/Asitano-Syuyaku/Lunakit-private/tree/0d3eb30/research/re)。関数名・アドレスの索引は [RE README](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/README.md)。
- 優先度は、TASへの影響の大きさとMASTER内で参照される頻度からの目安。
- 調査履歴の「Wiki」列は2026-12-07時点の記録。本文の [Wiki] とゲームコードの結果は区別する。
- 関数名の後のアドレスは、既存RE資料に記載があるものだけ。

## 優先度A（高）

- **Cappyの軌道・発射時刻（§8.0〜§8.2）**　等速区間が N+1 frame になるため、Movement Data の Home-able までの数え方と1fずれる。発射と移動開始のどちらを起点としたか照合する。床・坂の補正と発射offsetは確認済み。
- **竜巻投げ（§8.0）**　外部ベクトルを非ゼロにする書き込みがあるか全参照を確認する。アニメ選択は値を読むだけで、通常プレイで発生しないという結論は推定。

## 優先度B（中）

| 分野 | コード・資料で確認すること | 実測・観測と照合すること |
|---|---|---|
| 接地・CB（§3.6.4、§10.3.1） | TT spinvaultの接地とVault / CB選択の順序・接触範囲を版別に調べる。`isOverLimitHeight` の参照元を確認する | Slope Vault前後のstate、bouncy objectでWJ flagが戻る経路 |
| GP・入力（§4.3、§7.5.1、§8.0、§8.5、§25.2.1） | 通常jumpのbit 21、未同定のtrigger 0xe・8・0x18・0x19、gyroのangleの参照元、水中GP後のCT | GP着地前後の先行入力とstep 5のDown throw、DigPoint失敗時の1f内の順序 |
| Framethrow（§8.12） | Wait経由で速度が0になるframe。Double FTはMarioの再投げ条件とCappyの戻り（距離と位置で変わる）を組み合わせる | 空中CT後の着地、急斜面の縁の接触法線（60°以下か）、FT直後のJump、通常着地との差 |
| 衝突・速度（§15、§18、§20） | Jumpfire / Vaultfireで速さが増す箇所、足場ごとの更新リスト、GP・Spinpound着地時の姿勢補正、投げられる岩のactor | [KFR Cascade 5](kfr-cascade/simulator/src/jumpfire-notes.md) のF475〜477（1.3.0）。支持と押し出しを区別する |
| 物体・capture（§3.8、§8.11.3、§29.10.1、§32.1、§33） | 物体別のjump種別、T-RexのJump / Endと表の第5要素、絵の出口cameraがMulti Moonで直る理由、Nut Jumpingの1.2との差 | 被弾後に立てない物の特定、Dorrieの経路別更新回数（§30.3.2） |
| 潮（§30.1.3） | 描画初期化で生成する乱数textureの要素数・再生成の条件、1.2以降の高さ制限の位置。shader内のlogには別資料が必要 | 1.0.0のNaN比較は確認済み。別版の挙動を混同しない |

### ステージ入場直後の乱数（SMO 1.3.0）

- [未RE] §30.8 ステージ名からの再シード箇所と `GameDataHolder::startStage` の実行順を確認する。
- [未RE] §30.8 ステージ入場直後の初回movementで乱数を引く要求元を一覧にする。`al::SeRequest::setNew` の効果音名・要求元と、鳥の地点別clip判定・抽選回数。

## 優先度C（低）

- **入力・capture（Appendix D、§8.11、§24.9、§25.2.1、§28）**　Regaining Controlと入力無効期間の対応、STAS時のセンサー数、Flutter等の全参照、各captureの `endHack` 後の座標・姿勢・速度・state。
- **2P・デモ（§22、§29）**　CRCの通常1fという推定と例外、Blocked CRCの衝突面、OCRCのCappy配置、Multi Moon / Grand Moonの取得総尺、1.3.0のオープニング以外で210 step待ちになる遷移と、版別のロードのframe構造。
- **乱数（§30.1、§30.3）**　Mechawigglerのactorと抽選（tree bobは§30.1.4で解決）、outfit依存の経路。

## romfsの版別照合と実測

- **1.0.0のromfs（Appendix B-2、§4.7、§8.8）**　1.3.0と `PlayerConst` / `PlayerConstMoon` を照合する。月面TJの6.93は既定値14とコードの倍率から算出でき、1.3.0の月面設定でも速度の上書きはない。Cap Return Spinの通常10 / 0.8・月10 / 0.6も1.3.0の確認値。
- **版別の挙動・実測（§16.1、§29.6、Appendix B）**　Surface CTの1f差、hitstopの実測、VCの「15 u/fr 11f」との対応、captureしないPoleからのjumpの初速・重力・入力制限を確認する。hitstopのObjectDataは1.3.0全件照合済み。

## 滝の国KFRでの照合（1.3.0、2026-12-28）

[smo-practice-3 RE（1.3.0の空中投げ・Skew・壁際の移動）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/05f0cb277462b368ac5c3d4ca143322bb3185f94/docs/re/kfr_physics_130.md) / [滝の国の走行記録](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/6dbd9ac815b78089a5c93520cbf91dd65474ff6a/research/kfr-cascade/README.md) / [激突・Pop・GPの毎F記録](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/6dbd9ac815b78089a5c93520cbf91dd65474ff6a/tools/smo_physics/examples/blind/watch.csv)。以下の完了は1.3.0で照合した範囲に限る。1.0.0の未確認事項は別に扱う。

- [x] §8.0〜8.4　通常の前投げの発射点、同じFの移動、球の縮小と復元、面での停止と滑り、カーブの差分式を確認。Movement DataのHome-ableの数え方は引き続き未解決。
- [x] §10.2.1〜10.4　TTからGPを経た通常CBを再現。Bodyの距離と成否、Footだけが届く2走の上下差を照合。
- [x] §6.5・17.2　Jump3の位置補正と使う骨の時刻、傾きによる旋回の切り替え、GPでの直立、3次曲線の計算順を確認。
- [x] §3.10・7.6・7.7・8.8　張り出しでのWall Slide、開始FのAから2F後のWall Jump、激突のしきい値55°と直後25F、GPの静止25Fと落下、PopからFallまでを照合。
- [ ] §8.0〜8.4　[要再検証] 床・天井で向きを変えて発射する条件、壁沿いに向きを変えた後の軌道（計算と最大約6 uずれる）、片手の左右・角度別の全軌道を調べる。受け取り後10Fと11Fの投げを同条件で比較する。
- [ ] §8.2.1　[要再検証] 斜めの振り（`ar(3;3;0)`）を2F続けた入力で、投げが始まるF。1Fだけなら次のFに始まる。F753・754に続けた例では、1F目の次ではなくF755に `Spin` になった。振りの終わりで決まるのか、2F目で決まるのかを、長さとYの有無を変えて調べる。
- [x] §8.4・10.3　三角形の境目でCappyが滑る理由（区切り幅35 u）と、GPを選んだFのCap Bounceの時刻・減速・種類を実測と照合（2026-12-28）。
- [ ] §10.2.1・10.4　[未RE] Body / Head → Catch と Foot → Trample のどのmessageが通ったかを1.3.0で直接確認する。
- [ ] §6.5・17.2　[未RE] 受け取り時刻を変え、骨の5F補間を始める条件を調べる。GP直立のstep 20を計算側のageと対応させ、sin/cos表の倍率を全点照合する。別途、1.0.0参考走F689〜692の体のupとstickを照合し、25°/Fの原因を判別する。
- [ ] §3.10・7.6・8.8　[要再検証] Dive激突時の壁法線・姿勢を直接記録する。空中CTで早押ししたGPの長押しと押し直し、Cap Catch Popを投げで中断できる最初のFを比較する。
- [ ] §7.7　[要再検証] キックを遅らせて静止4F、CTを遅らせて入力無効25Fと解除時刻を確認する。キックせず離れた後の水平誤差（最大0.5 u/F）を調べ、離脱点から160 uの前後で再接触を試す。
- [ ] §7.7　Ledge Grabは1.3.0の実測待ち。崖の上への着地と区別し、つかまったFの位置、速度、入力と衝突面を記録する。

## 偽シラネ（1.0.0）

偽シラネ（fs）は **TJ 型・小ジャンプ型とも再現済み**（2026-12-20、SMO 1.0.0）。Cascade と別 TAS の TJ 型は Classic Skew、GP の Start 中に通常 CB（vY 24）。TT の GP 受付は CT+3 から。[Bike EX の比較](fs/bike.csv) は TJ+35 CT、TT＋fs が通常の Dive CB より踏み切り 25f・頂点 22f 早く、頂点は 9.45u 低い。高さの差は両入力の最適化に依存する。[小ジャンプ型](fs/README.md#小ジャンプ型classic-skewtt-不要) は MCCT・ST・通常 Y で成功。**残り**は小ジャンプ型の Body → Catch の message 直接確認、動画の入力・地形・計時区間の特定、各 action の空中 CT で root joint が 60° を超える frame。

参照先は [§10.4](../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#104-偽シラネ仮称)、[§10.4.2](../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#1042-偽シラネと-dive-cb-の頂点到達差)、[§17.2](../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#172-skewの位置補正とrotation-decay)。

## Moon Clip / Triple Moon Clip（§20.11、1.0.0）

- [Game code 1.0.0] [§20.11](../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#2011-moon-clip--triple-moon-clip) に通常3D取得の演出用座標での直立と、その直後の衝突履歴リセットを反映済み。
- [未RE] SpinAirの位置補正とMoonのsensor接触の先後、取得応答から直立までの変位、復帰後の最初のPlayerCollider更新を追う。BackflipのsetupでCTを±1fずらし（Triple Jumpは [TMCの調査](tmc-forest.md) で実測済み）、接触時のstep、足元の壁法線方向の変位、復帰後の押し出し先を比較する。

## captureとムーン取得の残件（2026-12-25）

- Lava Bubbleの発射（MASTER §8.11.10）: 着地の次のframeに約222 u/Fが残る内訳、溶け始めから数frame後の着地でも古い行列との差が出る理由、1.2.0で使えるか（1.3.0では塞がれている）。
- Hothead RoomのMagmato: 100%セーブで乱数が9回多く引かれる出どころ（キャッピーの会話の効果音が候補。効果音は1要求で2〜3回引く、§30.6）と、読み込み中に3回ずれる処理（`al::BgmLine::update` が候補）。

- **コード照合**　§8.11.5のPokioで1.3.0でも回転開始時に減速を通らないか確認する。§29.6.1のクッパ戦は1.3.0の調査メモからパンチ間隔と本物の帽子を決める元関数を再特定する。
- **Uncapture（Appendix A.1）**　[未RE] 1.3.0で送電線の端と移動中の解除分岐を照合し、解除後に横入力が効き始めるFと速度上限を確認する。位置を変更した294.1/Fの例には入力記録がない。
- **国の進行（1.3.0）**　§29.12.5の滝の国で通常操作からscenario 2に入る条件と、§29.13.1の森で支払い後に手持ちが残る場合の再操作を確認する。
- **分岐の特定（1.3.0）**　§29.12.2の枚数表示を省くフラグの設定元、§29.12.3のcaptureと生身で記録から演出開始まで1Fずれる経路を調べる。[国別の記録処理](re-findings-2026-12.md#ムーンの加算先と重複判定)で扱う加算先と、表示の有無を区別する。
- **実測**　セノビーの着地時の接触法線と速度（1.0.0）、カエルの旋回とShermの限界距離（1.3.0）、[通常操作でムーン取得演出中に死亡できる条件](moon-get-death.md)は未確認。

## 一人称からの会話（1.3.0）

- [未RE] 1.0.0の `PlayerJudgeActiveCameraSubjective::judge` は補間後のWaitを要求する（§29.16.2）。1.3.0の会話開始側が参照する判定と、そのFのnerveを照合する。

- [森の国での実測](side-techniques.md#会話カメラ)で、A の1F前と2F前の押し込みで会話カメラの補間時間が変わる条件を調べる。会話以外のデモでも同じ判定を通るか確認する。

## 優先度A（高）の調査履歴

| 項目 | MASTERの節 | 関係する関数・クラス | 現状 | Wiki |
|---|---|---|---|---|
| 地上の加減速・旋回（Walking accelerationの厳密式、Run中rotation、brake） | §3.1, §3.2, §3.4, §3.7, §6 | `PlayerStateRunHakoniwa`、`PlayerActionGroundMoveControl::updateNormalMove`（`0x41776c`） | **解決**（2026-12-07 Ghidra: §3.1.1・§3.1.2・§3.2、§6.5の `≥` 確定）。Runの設定boolも確認済み（§3.1.1） | 95°・1.4・11fは一致。13fは要再検証（Turn animation 12frame → Turn nerve 13f。Brake込みだと19f、§3.11） |
| Cappyの軌道（種類ごとの速度・距離・高さ、カーブ角6〜70°の効き方、10.332uの横ずれ、Spinthrowの軌道、Downthrow後の再投げ不可期間） | §8.0, §8.1〜8.5, §8.11, §10, §14, Appendix E | `HackCap` の投げnerve（`exeThrowSpiral` `0x403a1c` ほか） | 式の形は Decomp PR #1415（中核はWip）で判明: 直線・カーブ・Spiral・転がし・壁停止30°・Return・Rebound・キャッチ条件（§8.0、§8.1、§8.4、§8.11）。数値は romfs（1.3.0）で確認済み（§8.1）。カーブ角が `mRotateZ` に入る経路と10.332uとの対応、Down throw後の再投げ不可期間は Mario 側に条件なし（`isEnableReThrowCap` は step ≥ 20 のみ、§8.12）。Cappy 側 `HackCap::isEnableSpinAttack`（`0x3fd210`）が未 → **解決**（2026-12-07 一括decompile `re100_bulk.c`: カーブ（`mRotateZ` の経路とばね）・10.332u（計算10.318u）・出現位置150u・等速N+1 frame・転がし投げの壁30°と高さ+60・再投げ不可は Cappy が `Hide` / `Catch` のときだけ投げられるため。§8.0、§8.1）。`calcThrowMove` は§8.1で確認済み。竜巻投げの書き込み元とMovement Dataの1f差は優先度A参照 | 定性的な説明のみ（forward motion throwは「わずかにカーブ」） |
| HCTの可能期間・距離・斜めhoming、Spinthrowでhomingできない理由 | §8.7 | `HackCapStateThrowStay::isEnableAppendAttack`（`0x40bd74`）、`isEnableReThrowCap`（`0x481f98`） | `ThrowBrake` 開始から可能・距離500/300u・4方向は Decomp PR #1415（Wip）で判明。`isEnableAppendAttack` は1Pで追加条件なし（ThrowBrake 開始〜ThrowStay 終了、2026-12-07 Ghidra、§8.1）。1Pの斜めhomingも解決（§8.7、target無しで縦横同値なら縦、移動入力長0.1以上で投げ方向を加算）。`tryAppendAttack` / `exeThrowAppend` は1.0.0でPRと一致（2026-12-07 一括decompile `re100_bulk.c`、§8.7） | 記載なし |
| Grounded CTのredirectと最初15fの5% decay | §9 | `PlayerStateSpinCap`（地上exe） | 15f = `SpinBrakeFrame`、0.95 = `SpinBrakeRate`、step 15 から GroundMoveControl（14/120）を確認（§9）。0.95 が掛かる成分と redirect は `rs::moveInertiaTurn`（`0x564da8`）、投げ方向は `0x4831b8`。氷は解決（§9.4）。FTの15f decay もこの行に統合 → **解決**（2026-12-07 一括decompile `re100_bulk.c`: 0.95はFacing成分だけ、stickが速度から95°以内なら1frameに最大5°回す、投げ方向はstickの向き。§9.0.1） | 定性的な説明のみ |
| Rollingの無名補助関数: 坂のRoll処理へ渡す引数（accel・against・side・turn・iceの切り替え）と、Start / BoostStart の最初のframeの速度処理 | §11.2.1, §11.4, §11.9 | `FUN_0047b358`（`0x47b358`、`Start` / `BoostStart` / `Rolling` / `Land` が毎frame呼ぶ）、`FUN_0047b228`（`0x47b228`、`SlopeRollingStartSlideSpeed` 1 / `SpeedBoost` 30 / 0 を渡す） | nerve・counter・Boost・Stand-up・減速終了はGhidra 1.0.0で解決（§11.1.1〜§11.9）。この2関数はdecompile対象に入っていない → **解決**（2026-12-07 一括decompile `re100_bulk.c`、§11.2.1の引数の表、§11.4の2f目の補助関数） | — |

## 優先度B（中）の調査履歴

| 項目 | MASTERの節 | 関係する関数・クラス | 現状 | Wiki |
|---|---|---|---|---|
| TT spinvault の接地と帽子接触 | §3.6.4 | PlayerCollider・帽子の接触判定・Jump 種別 | 1.3.0 で接地境界と +31 / +24 を実測。接地と Vault / CB 選択の順序・接触範囲を版別に確認する | [Vault](https://smo.wiki/Vault) |
| Sideflipの条件（最低速度、Turn中の受付frame） | §3.11 | `PlayerStateRunHakoniwa2D3D::tryTurnJump`、`PlayerInput::isMoveDeepDown`（`0x44c3dc`） | **ほぼ解決**（2026-12-07 Ghidra、§3.11: nerve別の条件、QuickTurn triggerの立て方、最低速度）。残り: `isMoveDeepDown` の閾値、`tryTurnJump` に渡る判定の正体 → **解決**（`\|stick\| > 0.8`、`mJudgePreInputJump`。§3.11） | 95°・1.4・13fまで |
| fall stun・LJ前coyote | §3.10, §4.9 | `PlayerJudgeLongFall`（`LongFallDistance` 3000）の使用箇所、落下距離を数える collider 側の処理、Run系のcoyote | DirectRolling・連続LJ・Dive着地RollはDecomp masterで解決（§3.10、§4.9）。`getFallDistance` はメンバーを返すgetterだけ（2026-12-07 Ghidra）で、数える処理は collider 側 → **解決**（2026-12-07 一括decompile `re100_bulk.c`: 距離は終端速度35の区間だけ、DirectRollingが先、LJ前coyoteは Run 4 + Squat 4。§3.5、§4.9） | — |
| ledge grabの縁を調べる中心部分と、wall slideの移動 | §7.7, §3.7 | `FUN_0055f974`（`findWallCatchPos` / `findWallCatchPosWallHit` から呼ばれる。`WallKeepDegree` 60・`WallCatchDegree` 43・`EdgeTop` 120・`Bottom` 150 の使い方）、`FUN_00476580`（`GravityWallSlide` の効き方・stickの左右移動）、WJ後25f入力無効の効き方（`PlayerActionAirMoveControl`） | 入口の条件・履歴の記録内容とreset条件・回数制限なしは解決。trackingの式・slide本体のnerve・3f静止・Facingは Ghidra 1.0.0 で解決（§7.7）→ **解決**（2026-12-07 一括decompile `re100_bulk.c`: 縁の中心部分の10条件、slide移動（0.5/fr²・上限15・横最大3）、WJ後25fはstickを読まない。§7.7） | — |
| CB flagの残り（Slope Vaultの観測、bouncy objectでのWJ flag reset、`isOverLimitHeight` を読む側、`PlayerJudgeCapCatchPop` のもう1つの否定条件） | §10.3.1 | `HackCap::recordCapJump`、`PlayerJudgeCapCatchPop`（判定が持つ別オブジェクトの問い合わせ）、bouncy object側 | refresh条件・buffered Jump・ledge / pole は master `PlayerCapActionHistory` + LunaKit RE で解決。60°判定（`isOnGroundLessAngle`）と Cap Catch Pop の1回制限は 2026-12-07 Ghidra で解決（§10.3.1）。CBの判定（sensor・仰角20°・上下70u / 水平200u）は 2026-12-07 一括decompile `re100_bulk.c` で解決（§10.2.1）。`PlayerJudgeCapCatchPop` のもう1つの否定条件は judge の先頭の仮想関数呼び出し（2D判定と推定）で未確認のまま → **部分解決**（2026-12-08 `re100_player.c` / `re100_bulk.c`、`PlayerJudgeCapCatchPop` の否定条件は `is2DModel`、bouncy objectは物の側から戻す処理なし、§10.3.1） | 記載なし |
| GPの残り | §7.6, §8.5 | 早押しdownthrowの範囲（`HipDropStart` は romfs で24frame → 25f停止、確認済み） | Start/Fall/Landの処理、triggerのみ・先行入力なし、SpinCap→HipDrop直接遷移、CT中のGP受付区間（発射stepから、2026-12-07 Ghidra）は解決（§7.6、§8.5）。地上GP着地のstep 5〜30はbit 18、step 31以降は通常投げ。先行入力からのstep 5発動は推定（§8.0） | — |
| Dive cap計算順（約20.0004） | §33 | `rs::controlDirectionalVelocity`（`0x55cbc0`, 488 B） | `moveDivingJump` は水平と縦を分けるだけ（2026-12-07 Ghidra、§4.9）→ **解決**（Facing軸の成分を[2.5, 20]で切ってから横に0.125×sinθ、§4.9） | — |
| Spinの開始タイミング（Run / Brake / Turn / Pivotの最初のframe） | §7.1 | `PlayerStateRunHakoniwa2D3D` の update / exe | 判定本体 `al::SpinInputAnalyzer` と地上Spinの物理は master Matching で解決。`isSpinInput` は「方向≠0、読んでも消費しない」（2026-12-07 Ghidra、§7.1）→ **解決**（Run stateにいる間ならbufferが立ったframeに始まる、§7.1。[Runのctor](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L15021-L15085) で `PlayerJudgeStartGroundSpin` の生成を確認） | 31〜70f、area 5、30f |
| collision・skew・clip | §2.7, §15, §17〜§21 | Marioの形の寸法と分類角の既定値（`PlayerColliderHakoniwa::init` 0x435e04, 1912 B / `PlayerCollider` ctor 0x42f784）、判定本体 `CollisionMultiShape::check` (0x3f67d4) / `callbackFromParts` (0x3f692c) / `callbackFromServer` (0x3f6ef8)、形のworld変換 `CollisionShapeInfoArrow/Sphere/Disk::calcWorldShapeInfo` (0x3f7dac / 0x3f8168 / 0x3f8468)、無名の補助関数 0x4338f0（押し出しの向き別の印）・0x433d98（足の矢印の枠への振り分け）、`rs::calcExistCollisionBorder` (0x55e820, 176 B)、`onCutCollideAffectDir`・`setWallBorderCheckType*`・`mIsValidGroundSupport`・`mIsDuringRecovery`・`resetPose`・`setCollisionShapeKeeper` の呼び出し側（`PlayerActorHakoniwa`・各state） | `PlayerCollider` 本体（collide・moveCollide・findCollidePos・calcResultVec*・calcGroundArrowAverage）は1.0.0 Ghidra decompileで解決（MASTER §20.9）。CollisionParts / Octree / KCL / `al::Collider` は Decomp PR #1404（§2.7、§20.7、§20.8）。KCLの面の当たりはめり込み量 ≤ `thickness × 部品のscale`。行列同期と更新順は§20.7参照。形の寸法・分類角70°・formと組・設定の呼び出し側・`checkStrikeSphereForPlayer` を使わないことは 2026-12-07 一括decompile `re100_bulk.c` で解決（§2.7、§20.9）。`callbackFromServer` の判定も確認済み（§20.9） | — |
| 足場慣性の呼び出し元 | §5.5.2 | `requestApplyLastGroundInertia` / `cancelAndFeedbackLastGroundInertia` を呼ぶstateと `strength`（`JumpInertiaRate` か） | 仕組みは master `PlayerExternalVelocity` で判明。Jump系は `calcJumpInertia`（同方向 cos 倍、静止は全方向、`JumpInertiaRate`）で解決（§5.5.2）。`PlayerExternalVelocity` の1 frame外力と重なるかと `rs::calcMovePowerGround`（`0x568644`）は未 → **解決**（2026-12-07 一括decompile `re100_bulk.c`: Run→Jumpだけ `isFrontOnly`、接地からのJumpは二重に効かない。§5.5.2） | — |
| Spin後投げ（action trigger bit 27/28）・GP cancel投げ（bit 18）・通常jump開始時の上方向合わせ（bit 21）を立てる側 | §8.0, §4.3 | `PlayerTrigger` に bit を set する側 | 判定側は Decomp PR #1386 で確認 → **解決**（2026-12-08 `re100_bulk.c`、bit 27/28 は `exeRun`（地上Spin）と `exeJump`（地上SpinからのSpin Jump）、bit 18 は `exeHipDrop`、§8.0。bit 21 は未） | — |

### Framethrow（§8.12）関連

| 項目 | MASTERの節 | 関係する関数・クラス | 現状 | Wiki |
|---|---|---|---|---|
| FTの速度処理: 地上SpinCapが着地frameに始まったときの速度（斜面での `cos θ`、上限、15f decay）と、地上 / 空中の選び方 | §8.12, §9 | `PlayerStateSpinCap::appear`（`0x481958`）、`exeSpinGround`（`0x482088`） | 解決（2026-12-07 Ghidra: `appear` の `alongVectorNormalH`、上限なし、急斜面は空中CT。§8.12）。15f decay は優先度A の Grounded CT 行へ統合 | なし（FTページ未作成） |
| 通常着地（Fall → Run / Wait）で失う水平速度。FTの得を数値で比べる基準 | §8.12, §3.1, §3.8 | `PlayerStateFallHakoniwa`、`PlayerStateRunHakoniwa`（appear）、`setNerveOnGround`（`0x42184c`） | 未解析 → **部分解決**（2026-12-08 `re100_bulk.c`、Run経由はRunの1 frame分、§8.12。Wait経由は接触面に向かう速度があると全速度が0になる。何frame目かは未確認） | なし |
| `exeFall` がPlayerTriggerに入れる `EActionTrigger` 1 / 2 の意味と、それを読む側（SpinCap等） | §8.12 | `PlayerTrigger::set`、`rs::isLandGroundRunAngle`（`0x569ac8`、接地を含むか） | 解決（1 = 走れる床への着地でFT、2 = それ以外 → 空中CT。§8.12）。`isLandGroundRunAngle` は「接地 ∧ velocity·法線 ≤ 0 ∧ 速度依存の走れる角度」と確定（§2.7） | なし |
| Double FTの最短間隔: SpinCap中の再投げ・地上cancelの可能frame | §8.12 | `PlayerStateSpinCap::isEnableReThrowCap`（`0x481f98`）、`isEnableCancelGround`（`0x481ea4`） | Mario 側は解決（step 20 / アニメ終了、§8.12）。残りは Cappy が戻る時刻（§8.2 の値）だけ | なし |
| 空中CT後の落下中・着地frameのCT（SpinCap 内の Fall nerve、`tryStartCapSpinAirMiss`）がゲーム内でもFTにならないことの実機確認（優先度B、`[要再検証]`。Discord の「RC → 空中CT → FT」の再確認） | §8.12, §12.1 | `PlayerStateSpinCap::exeSpinAir` / `exeFall`、`exeSpinCap` | コード上は確認済み（2026-12-07 Ghidra）。実機・エミュでの観測なし | なし |
| 急斜面FTでのCB refresh（Bela 2026-06-17の観測） | §8.12, §10.3.1 | `PlayerCapActionHistory::clearLandLimitStandAngle`（`0x42ddd8`、exeSpinCapで `PlayerStateSpinCap+120 == 0` のとき毎frame呼ばれる）、`clearLandLimit` | 呼び出し位置だけ確認。refresh flagとの関係は未解析（既存§3.8・§10.3.1の[未RE]と同じ根） → **部分解決**（2026-12-08 `re100_bulk.c`、空中CTで始まったSpinCapは一度接地するまで呼ばない、§8.12） | なし |

### Decomp照合で新たに分かった残り（2026-12-07）

| 項目 | MASTERの節 | 関係する関数・クラス | 現状 | Wiki |
|---|---|---|---|---|
| KFR Cascade 5 の F475〜477 の接触継続 | [§15.6.1](../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#1561-kfr-cascade-5) | `PlayerCollider`、`CollisionMultiShape::check` | 1.3.0 で [t1 と air133 の差](kfr-cascade/simulator/src/jumpfire-notes.md) を確認する。F476 開始点の検査、前脚の通常接触と支持、再掃引後の床と連続接地数、F477 の空中制御前に床が残る条件を追う。旧試作モデルの深さだけでは分離できない。[共通モデル](../tools/smo_physics/README.md)ではair133の当該区間を再現済み。t1との分岐は未確認 | — |
| Jumpfire / Vaultfireの着地時の速度変換 | §15.2〜§15.7 | 衝突後に actor 側で velocity を直す処理（`PlayerActorHakoniwa::updateCollider` L32270–32544 / `movement` L30331–31634、bulk で確認済み） | Run側（`alongVectorNormalH`・`appear`・`updateNormalAndSnap`）は解決（2026-12-07 Ghidra、§15.2: vYを捨て水平の大きさを保存）。速さの増分の出どころは未。`calcGroundNormalExceptJustLandOrGravityDir` は解決、`PlayerCollider` はvelocityを書かない（§15.2） → **部分解決**（2026-12-08 `re100_bulk.c`、`updateCollider` / `movement` もvelocityを書かない。Runの `appear` での直交射影の経路を推定、§15.2） | Discord観測のみ |
| 姿勢補間の残り | §11.5 | `rs::slerpUp`（`0x55cf6c`、Stand-up・`UnRoll`・`Brake`） | `isOnGroundSlopeSlideStart`（>26°）/ `End`（≤10°）/ `isOnGroundLessAngle`・`rs::slerpUpFront`（球面補間・45°）・`al::addVectorLimit` は 2026-12-07 Ghidra で解決（§2.7、§11.5、§15.0）。`rs::slerpUp` も解決（Facingを回さない、§11.5） | — |
| `PadGyroAddon` が読む `angle` の利用先（psyGamerの「angleは未使用」の確認）。投げの向きは角速度とロール角だけで決まり、姿勢行列は長さを変えないことは確認済み | §8.0, §25.2.1 | `PadGyroAddon`、`JoyPadAccelPoseAnalyzer` | 未 → **部分解決**（2026-12-08 `re100_alphys.c`、呼び出し元なし、§8.0） | — |
| 空中CTの位置のずらし（10 step で戻す）より前に SpinAir の nerve を抜けたとき、残りのずれが戻るか。傾き20°（`CollisionResetLimit`）以上で立つ trigger 3 の効果 | §17.2 | `PlayerStateSpinCap::updateSpinAirNerve` の抜ける経路、trigger 3 を読む側 | 位置の戻し・回転の補間は解決（§17.2「CTの最初のframeの姿勢と位置」） → **解決**（2026-12-08 `re100_all.c` / `re100_bulk.c`、残りのずれは残る、trigger 3 は衝突の前回の位置・姿勢の置き換え、§17.2） | — |
| 開始直後・入力を受け付けない間に `SpinInputAnalyzer` が更新されるか（回り始める前にSpinが成立するか） | §6.3, §7.1 | `PlayerInput::update` と各stateの入力無効 | 地上の旋回の立ち上がり（`L/5` ずつ）は解決（§6.3）→ **解決**（`SpinInputAnalyzer::update` はstateに関係なく毎frame、入力無効中は0を積む。§6.3、§7.1） | — |
| 投げられる岩のクラスと当たり判定（Spinthrow clipが岩でできない理由。objectグループ） | §18, §2.6.1 | 岩のactor、`PlayerCarryKeeper` | Mario側の押し（`PlayerPushReceiver`）は解決（§2.6.1） → 2026-12-08: `updateCollideLockUp` は読了（§18、岩とは無関係）。岩のクラスは未特定 | — |

### Ghidra 1.0.0（run / judge / roll / wall）で新たに分かった残り（2026-12-07）

| 項目 | MASTERの節 | 関係する関数・クラス | 現状 | Wiki |
|---|---|---|---|---|
| Run用 `PlayerActionGroundMoveControl` の設定bool（移動方向をFacingにする / 平均加速 / velocity追従 / 坂の加算 / 接地しないframeの下方raycast） | §3.1.1, §3.1.2, §3.4 | `PlayerActionGroundMoveControl` ctor、`PlayerStateRunHakoniwa` ctor | 効果は解決、Runで有効かは推定 → **解決**（2026-12-08 `re100_player.c`、Runで有効、§3.1.1） | — |
| `rs::moveBrakeRun`（Brake / Turn中の減速 1.4 と、RunAfterTurn上限に保存する速さが減速前か後か） | §3.1, §3.11 | `rs::moveBrakeRun` | **解決**（減速前の速さを出力、1.4ずつ減速、§3.1・§3.11） | — |
| `exeRun` で Brake に入る速さの getter（`RunBorderSpeed` と推定） | §3.11 | `exeRun` の該当命令（Ghidraが定数をシンボル名に置換して読めない） | **解決**（`RunBorderSpeed`、§3.11） | — |
| Waitの移動 | §3.7 | `rs::waitGround`（`0x565628`、NotDecompiled） | Waitが渡す値（`Gravity` 3・落下上限35・姿勢0.15/45、減衰の引数なし）は解決 → **解決**（水平減衰の引数はないが、接触面に向かう速度があると反発処理で水平速度も0、§2.6・§3.7） | — |
| 接地判定 | §11.4, §3.3 | `rs::isOnGround`（`0x568788`、NotDecompiled） | 「面から離れる向きに動いていれば非接地」と推定（Rollの2f目の10.5・Crouch Slideのcoyoteがこれに依存）→ **解決**（`isCollidedGround` かつ速度と法線の内積 ≤ 0、§3.3） | — |
| `PlayerTrigger` のaction trigger値の意味（Rolling appear の 8 / 0x11、Fall appear の 0x20・7・0xe、Wait appear の 0・8・0x18・0x19） | §11.1.1, §7.7, Appendix A | `PlayerTrigger::set` の呼び出し元（PlayerActorHakoniwa の各exe） | 値の読み分けだけ確認。0x11 = GP Roll、8 = DirectRolling、0x20 = Ledge Release と推定 → 一部解決: 0x20 = Ledge Release（§7.7）、0x11 = GP Roll（§7.6）、30 = Backflip / Spin Flower中（§7.7）、7 = 配置直後に接地していない（Appendix D）、11 = Jumpの「下降して着地」で終わった（ForceLand、§4.9）。0xe・8・0x18・0x19 は残す → 3 = 衝突の前回位置・姿勢の置き換え（2026-12-08 `re100_bulk.c`、§17.2） | — |

### Discord論点（object・scene・RNG・capture）の照合で出た残り（2026-12-07）

| 項目 | MASTERの節 | 関係する関数・クラス | 現状 | Wiki |
|---|---|---|---|---|
| 潮（OceanWave）のseedと高さ、NaN | §30.1.3, §32.1 | `al::OceanWave::tryCalcWaveHeight` / `calcPos` / `tryCalcWaveDisplacement` / `update`、`OceanWaveTexture` の初期化（無名 `0x98dfa4`）/ `drawInitSpectrum`、`al::RandomTextureKeeper::makeRandomTexture`、`OceanWaveActor::tryLoadPreset` / `control`、`al::isInWaterPos` | 水面がOceanWave経由で当たり判定に入る構造まで。shader内のNaNは実行ファイルでは確認できない。1.2の±200 capは1.3.0命令で比較 → seedは `RandomTextureKeeper`（tick）の乱数texture、1.0.0の高さにcap・NaN checkなし、16bit化で2^−14未満が0になる（§30.1.3）。残り: `al::OceanWave::calcIsInArea`（NaNの比較の向き）、乱数textureの要素数（`RandomTextureKeeper` のconstructor・`GraphicsSystemInfo::init`）、shader内の `log`（実行ファイルでは確認不可）、1.2のcap位置（1.3.0命令） → **部分解決**（2026-12-08 `re100_player.c`、`calcIsInArea` はNaNなら水中ではない（[推定] と逆）、要素数1024と推定、§30.1.3） | — |
| painting（WorldWarpHole）出口のcamera固定 | §29.10.1 | `WorldWarpHole::init` / `exeOutBefore` / `exeOut` / `exeOutBindRequest`、`StageScene::exeAppearFromWorldWarpHole` | 行き先・scenarioは解決。camera固定は未RE → **解決**（ワープ元の国が未解放だと出口の穴が閉じ、入場cameraが終わらない。§29.10.1。multi moonで直る理由は未） | — |
| GP Moon地点（DigPoint）の判定 | §7.5.1 | `DigPoint::receiveMsg` / `exeWait` / `exeItemDelay` | sensor寸法（romfs）だけ → 受ける条件は解決（`Body` 125、GPを受けた瞬間にMarioが接地、§7.5.1）。`exeWait` / `exeItemDelay` は残す（一括済み・未読） → **解決**（2026-12-08 `re100_bulk.c`、`exeWait` / `exeItemDelay`、§7.5.1。GP攻撃sensorの寸法は未） → **解決**（2026-12-08 romfs 1.3.0 / Game code 1.0.0、§7.5.1）: GP は `Foot`（半径40・足元+40）から `Fall` nerve の間だけ送る。`DigPointHintPhoto` の `Body` は半径175・中心19下。失敗の具体的な形（1 frame内の順序）は [推定] のまま | — |
| Pole登りの開始とTree zip | §20.10 | `rs::isCollisionCodePoleClimbWall` / `...Any`、`PlayerJudgePoleClimb::update`、`PlayerStatePoleClimb::setup` / `appear` / `updatePoleDepth` | 登れる面の属性（Pole）まで → 判定・`findPoleClimbStartPos` の前半・`setup` は解決（§20.10）。残りは無名 `0x560f18`（3116 B、位置の計算）と `updatePoleDepth`・`PlayerStatePoleClimb::appear`（一括済み・未読） → **解決**（2026-12-08 `re100_player.c` / `re100_bulk.c`、`0x560f18`・`appear`・`updatePoleDepth`、§20.10） | Tree zipping |
| Picture Matchのlevelと合格点 | §29.16.1 | `FukuwaraiNpc::getNextLv` / `judgeQuery` / `receiveEvent` / `init`、`FukuwaraiWatcher::calcTotalScore` | **解決**（§29.16.1、1つ目のMoon取得済みかつMario顔またはMoon Rock開放済みならLv2。合格点60 / 80、90以上はVeryGood。位置と角度の配点を訂正） | — |
| Nut Jumpingの条件（1.0.0） | §32.1 | `GrowPlantSeed::receiveMsg` / `attackSensor`、`GrowFlowerSeed::receiveMsg` / `attackSensor` / `exeSink` | 未着手（Wikiは更新済みとのこと）→ 受け付け条件は解決（§32.1、`GrowPlantSeed` は地上・水中、`GrowFlowerSeed` は地上のconnectingのみ）。残り: `GrowSeedStateWait` の connecting / no-connect の中身、1.2との差 → **解決**（2026-12-08 `re100_player.c`、connecting = 動いていない地面の部品の上に止まっている状態、§32.1。1.2との差は未） | Nut Jumping |
| Dorrieの周期 | §30.3.2 | `Doshi::init` / `exeRun` / `control` | **解決**（乱数を使わず、`Run` の更新回数で位相が決まる、§30.3.2）。経路ごとの更新回数の差は未計測 | — |
| T-Rex captureの一歩の速度 | §8.11.3 | `TRex::exeHackMove` / `exeHackMoveAfter` / `exeHackMoveGround` / `movement`、`TRexFunction::calcBlendAnimFrameRateByIndex` | [`exeHackMoveJump` / `exeHackMoveEnd` は取得済み](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L53-L105) → **部分解決**（2026-12-08 `re100_bulk.c` / `re100_capture.c`、式の形は解決、定数の表も1.0.0で確認済み、Jump / Endは残る、§8.11.3） | — |
| 被弾後に立てない物 | §33 | 対象actorの特定（候補 `CardboardBox::exeHit` / `dealWithHit`） | actor未特定 | — |
| 植木鉢の時刻計算（1.0.0） | §30.2.2 | `GrowFlowerPot::calcGrowLevelFromImplantTime` / `setGrowFlowerTimeLocal` | 1.3.0は `DateTime::diff` を確認済み → **解決**（1.0.0も同じ仕組み、§30.2.2）。間隔と最大段階の値は未 → **解決**（2026-12-08 `re100_mapobj.c`、間隔180秒、最大段階7（`isLong` で25）、§30.2.2） | — |

### Vector Calculator検証で出た残り（2026-12-07）

| 項目 | MASTERの節 | 関係する関数・クラス | 現状 | Wiki |
|---|---|---|---|---|
| 空中Cap Throw中の旋回の設定値（VCは上限6°/fr に届き切らないとして減衰を外している） | §6.5, §23.6 | `PlayerStateSpinCap` の constructor（`0x481704`, 596 B）の `setupTurn` | **解決**（SpinCapのctorは `setupTurn` を呼ばない。JumpTurn系のまま、§5.4・§23.8。エミュ実測1.3.0でも空中CT中の `≥`（`6.0→3.5`）を確認しVCの `>` は不一致と確定、§6.5）。[1.0.0の `PlayerActionAirMoveControl` ctor](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L7257) も取得済み | 記載なし |
| Grounded CTの最初15fの減衰が Facing成分だけに掛かるか（VCは減衰なしで計算） | §9.2, §23.8 | `rs::moveInertiaTurn`（`0x564da8`, 832 B） | 既存の優先度A「Grounded CTのredirect」と同じ対象。VCとの差の確認を追記 → **解決**（Facing成分だけ。VC の「減衰なし」は誤差の原因になりうる、§9.0.1・§23.8） | 定性的な説明のみ |
| Cappyの発射位置（Marioからのoffset）と Mario の速度が Cappy に加わるか（VC: 前方678 / TT 694、直線到達480 / 448 との差198 / 246u） | §8.1, §23.7 | `HackCap::startThrow`、`exeThrowStart` | **解決**（150u + ThrowStart + 等速N+1 frame、Mario の速度は Cappy に加わらない、§8.1・§23.7）。offsetも確認済み。地上・水中は0、空中は姿勢補正で戻し切っていない分を引く | 記載なし |

## 優先度C（低）の調査履歴

| 項目 | MASTERの節 | 関係する関数・クラス | 現状 |
|---|---|---|---|
| 入力無効タイマーを各stateが立てる条件と、Regaining Controlの各値との対応 | Appendix D | PlayerActorHakoniwa の各exe | 立てる条件は解決（`InvalidateInputFall` areaの空中と配置直後だけ、Appendix D）。Regaining Controlの値との対応は残す → 手掛かり（2026-12-08 `re100_mapobj.c` / `re100_bulk.c`、土管・扉・絵・ワープ穴のBindの終わり方、Appendix D） |
| デモの細部（DemoTalkの更新範囲、skip guideのstep数、210 step待ちの条件、OCRC） | §29.5, §29.8, §29.9, §29.11 | StageScene のデモnerve、HakoniwaSequence | 未解析 → **部分解決**（2026-12-08 `re100_scene.c`、skip guide・210 step待ち・到着デモの流れは解決、§29.5・§29.8・§29.9・§29.11。DemoTalkは追加で解決。OCRCのCappyの位置は未） |
| capture側のpuppet挙動 | §24.9 | `sendMarioDemo`、`sendTransferHack` | Mario側（`startDemoPuppetable` 等）は解決（§24.9: 無敵resetの範囲、帽子の取り消し条件、capture開始デモ中の例外）。残り: capture側の `HackMarioDemo` 受信、`startPlayerPuppet` の無名補助関数（外力・Jump chain） → **解決**（2026-12-08 `re100_capture.c` / `re100_player.c`、多くのcaptureは自分でcaptureを終える、補助関数は外力に触らない、§24.9） |
| Bindの終わり方ごとの再開stateと、Bind後ForceRunを使う物体・値 | §29.8 | `PlayerStateBind`、`rs::setForceRunAfterEndBind` の呼び出し元 | 仕組みは Decomp PR #1316 → **解決**（2026-12-08 `re100_bulk.c`、§29.8。ForceRunは呼び出し元なし（未使用の推定）） |
| captureの入力・落下猶予の個別値（`fallFrame`、踏みつけの引数、壁入力・Flutter・IceClimber・PoleJumpを使うcapture、capture先行入力の保持frame） | §8.11.1, §8.11.2, §28 | 各captureの `HackerJudgeNormalFall`、`calcHackerTrampleJumpParam` 等の呼び出し元 | 仕組みは Decomp PR #1241 / #1359。確認できた3体は5f。`PlayerHackInputFunction` の該当関数は1.0.0でPR #1241と一致（§28）。呼び出し元のcapture特定はGhidraの参照元検索で → **部分解決**（2026-12-08 `re100_capture.c` / `re100_player.c`、fallFrame・踏みつけ（Yoshi）・壁入力（Pokio）・先行入力5fは解決、§8.11・§8.11.1・§8.11.2。Flutter等は呼び出し元なし、§28） |
| stick入力の再clamp（STASの√2入力の影響範囲） | §25.1.1, §8.11.1, §3.1.1 | `PlayerInput::calcMoveInput` / `calcMoveInputImpl` | `getMoveInputStick` は再clampしない（2026-12-07 Ghidra）。`calcMoveInput` が長さを1に収めるかは未（収めなければ Run目標 ≈18.6）→ **解決**（`calcMoveInputImpl` は長さを min(\|stick\|,1) にする。Run目標は最大14。§25.1.1、§3.1.1、§8.11.1） |
| 2P Cappy | §22 | — | Return の teleport 時間は解決（step > 180、押し付け46 frame、§22.2）。CRCの取り消し・投影は未 → **部分解決**（2026-12-08 `re100_bulk.c`、Mario側の条件・投影の式・Blocked CRCの初回検査・旧位置採用・押し出し、§22.2・§22.6。通常cancelできるのは1 frameと推定、例外は未） |
| RNGのexample（Goomba・Mechawiggler・tree bob。tideは上の「潮（OceanWave）」行へ移した）と抽選処理の対応、outfit依存の経路 | §30.1, §30.3 | — | 未解析 → **部分解決**（2026-12-08 `re100_capture.c`、Goombaの徘徊は1周でGlobalRandom 3回、§30.1。Mechawiggler・tree bob・outfitは未） |
| Moon上のTJ条件（6.93 / 90°）の実値 | §4.7 | `PlayerConstMoon` | §4.7の角度条件と倍率、Appendix B-2の1.3.0の設定を確認済み。1.0.0のromfsは版別照合へ |
| STAS中にゲームが認識する加速度センサーの個数 | §8.0, §25.2.1 | `getPadAccelerationDeviceNum` | LunaKit `8a54aa6` 以降は2個として渡す。実ゲームでの認識は未実測 |
| 1.3.0以降のロードのframe構造 | §29.9 | — | 1.0.0のみ解析 |

## romfsとコード定数の照合履歴

| 項目 | MASTERの節 |
|---|---|
| `PlayerConst` / `PlayerConstMoon` の実値 → 1.3.0のromfsで確認済み（`PlayerConst.byml` は無く通常は既定値、Moonは44項目。Appendix B-2）。残りは1.0.0のromfsとの差の確認と、Surface CTの1f差の原因 | Appendix B-2, §7.7, §16.1 |
| どのreactionが何frame止めるか（`StopSceneFrame`）→ Mario・Cappy・Goombaは確認済み（§29.6）。他のactorは未 → **解決**（2026-12-08 romfs 1.3.0、§29.6）: 主な敵・capture・bossを確認。どれも `IsStopSceneForHitEffect: true`（delay 2）で停止frame数 = `StopSceneFrame`。既存の「1frame」は差異として訂正（踏みつけ・Cappyのhitは2 frame）。→ **全件照合済み**（1.3.0のObjectData全3,637件、84 archive・178 reaction）。明示的なfalseはFireBlowerとKoopaCap系の4件。8件の省略は1.0.0既定値trueで計算。実測は未 | §29.6 |
| Uncapture / Rainbow Spin / Ledge Release の定数 → PlayerConst（既定値・`PlayerConstMoon`）に該当キーが無い。値はコード側（各stateの処理や capture 側）にあると考えられ、コードの確認が要る。→ Ledge Release は解決（入力無効8 + release frame、§7.7）。Uncapture・Rainbow Spin は残す → **解決**（2026-12-08 `re100_bulk.c`、Uncaptureは上20・水平5、Rainbow Spin = `CapCatchPop`、Appendix B） | Appendix B |
| Spin Flower jumpの初速（VC 60 / 月50）の出どころ: Mario側は花から届くjump要求の値を使う（PR #1327、Appendix B-2）。花のactor側の値（ActorParam か定数か）が未。40f / 125f と下向き15は解決 → **部分解決**（2026-12-08 `re100_mapobj.c`、`CapTrampoline` が `IsMoon` で選ぶ2つの定数。値はデータ領域、Appendix B） → **初速解決**（1.0.0、通常60 / 月50、Hip Drop系68 / 月55。Appendix B-2） | Appendix B-2 |
| Rainbow Spin の月重力（VC 0.6）と Swinging Jump・Pole/Fork Flick の定数 → **部分解決**（2026-12-08 romfs 1.3.0 / Game code 1.0.0、Appendix B）: 月は `PlayerConstMoon` の `CapCatchPopGravity` 0.6（VCと一致）。Pole capture（`HackFork`）の flick は定数 55.7、Swinging Jump は 61.27（VC の 39.385849 / 43.324432 = × cos45° と一致）。残り: VC の「15 u/fr 11f」の対応、capture でない Pole（`PoleClimb`）からの jumpの初速・重力・入力制限。空中遷移・踏みつけ許可は側面step 1、頂上step 0で解決 | Appendix B |
| Marioの当たり判定の形の寸法 → romfs（1.3.0）の `PlayerActorHakoniwa.szs` には地形用の形のデータが無い（`InitSensor.byml` はhit sensorだけ）。**コード側**（`PlayerColliderHakoniwa::init`、上の `collider2` と「追加のGhidra対象（取得履歴）」）で確認する → **解決**（2026-12-07 一括decompile `re100_bulk.c`、§20.9。init の中の定数） | §20.9, §3.6.1 |
| Mario の `Foot` と Cappy の `Trample` / `Catch` の sensor の半径・中心 → **解決**（2026-12-08 romfs 1.3.0（Mario） / Game code 1.0.0（Cappy）、§10.2.1）: Mario `Foot` 40・Y40、`Body` 50・Y75、`Head` 40・Y110。Cappy の sensor はコードで作り、`Catch` 半径100・原点、`Trample` 半径300・上20。Wiki の「`Catch` +20u」は `Trample`（差異（名前）） | §10.2.1（Wiki の CB 幾何（100u球、Catch +20u）との対応） |
| `CapCatchPopPower` / `CapCatchPopGravity` の1.0.0での実値 → **部分解決**（2026-12-08 romfs 1.3.0、§8.8）: 1.3.0のromfsでは通常 10 / 0.8（`PlayerConst.byml` 無し）、月 10 / 0.6。Wikiとの差異は値では解消しない。1.0.0のromfsとの差は未 | §8.8（Cap Return Spin の高さ、Wikiとの差異） |
| `DamageSwimSurfaceLand` animationの長さ → **解決**（2026-12-08、romfs 1.3.0で145frame。cancelはstep 41から、§2.8） | §2.8（空中Damageから水へ落ちたときの硬直） |

## 次にやること（RE以外）

- Vector Calculator の計算の正確性を検証した（2026-12-07、[research/vector-calculator-accuracy.md](vector-calculator-accuracy.md)、MASTER §23.7・§23.8）。差異3件（後ろ向きFacingのjump初速、月面GP Bounce、月面Flip Forward）を記録した。
