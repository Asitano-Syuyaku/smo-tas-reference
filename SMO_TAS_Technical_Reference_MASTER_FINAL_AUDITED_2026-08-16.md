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
| **[Game code 1.0.0]** | SMO 1.0.0のゲームコード（逆アセンブル、またはOdysseyDecompのsource）で確認した挙動。他versionで同じとは限らない。PlayerConst等の値はコード上の既定値で、romfs BYMLの実値とは別に扱う。 |
| **[Game code推定]** | ゲームコードの処理は読んだが、意味づけ・用途に推測を含むもの。 |
| **[Game code 1.3.0]** | SMO 1.3.0（main build ID `B424BE150A8E7D78701CBE7A439D9EBF`）の命令で確認した挙動。1.3.0にはsymbolが無く、関数名は1.0.0 symbolと命令の形・呼び出し元から対応を取ったもの。1.0.0で同じとは限らない。 |
| **[実行log 1.3.0]** | 1.3.0上で、log出力用に作ったMOD build（smo-practice-3）をエミュで動かして観測した値。実機計測ではない。 |
| **[romfs 1.3.0]** | ユーザー提供のromfs（SMO 1.3.0、提供者確認済み）のBYML・animationなどから読んだ実値。1.0.0のromfsと同じとは限らない。Movement Data等の実測と一致した値は、その測定に使われたversionでも同じ値と言える。 |
| **[実測 1.3.0]** | このrepoの作業で、SMO 1.3.0をLunaKit（TAS再生）で動かし、毎frameの位置・state等を記録して得た値。特定の場所・入力での観測で、一般式とは限らない。 |
| **[実測 1.0.0]** | このrepoの作業で、SMO 1.0.0をsmo-practice-1-trace または yuzu + LunaKit で動かし、frame ごとの位置・速度・yaw・state 等から得た値。記録項目と計測環境は各節を参照。実機計測ではない。特定の場所・入力での観測で、一般式とは限らない。 |
| **[Decomp PR #番号]** | OdysseyDecomp（MonsterDruide1/OdysseyDecomp）の**未マージPR**のソース（head commit時点。保存場所は LunaKit `research/OdysseyDecomp-prs/`）で確認した挙動（SMO 1.0.0）。バイナリと一致するとは限らないので、確度を下の3段階で書き分ける。PlayerConst・ActorParamの値は既定値扱い。 |

`[Decomp PR #n]` の確度の書き分け（ラベルの後ろに付ける）:

| 表記 | 条件 | 扱い |
|---|---|---|
| `[Decomp PR #n / Matching]` | 該当関数が `data/file_list.yml` で `status: Matching`、かつPRのCI（compile系）が成功 | [Game code 1.0.0] とほぼ同等。名前・意味づけに推測を含む部分は別に [Game code推定] |
| `[Decomp PR #n / Matching・CI失敗]` | 関数は Matching だがPR全体のCI（compile_verify等）が失敗 | 関数単体は信用してよいが、周辺ヘッダーの型・名前は変わり得る |
| `[Decomp PR #n / Wip]`・`[Decomp PR #n / NonMatching]` | 関数が `Wip` / `NonMatchingMinor/Major` | 処理の形は参考になるが、分岐・定数・遷移先nerveの取り違えがあり得る。数値・条件には **[要再検証]** を併記 |
| `[Decomp branch <名前> / Wip]` | OdysseyDecompの作業ブランチ（PRなし）のソース。CIも `file_list.yml` 上の状態も無い | `[Decomp PR #n / Wip]` と同じ扱い。数値・条件には **[要再検証]** を併記 |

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

**2026-12-07 追加**: ブラウザのHARから、上の6 channelと、名前不明の1 channel（`899099741076475964`）と any-percent（`838449515639865354`）の新しいメッセージ計2,870件（〜2026-12-01）を `sources/discord/raw/` に追加した。channelの対応・追加した項目・抽出方法は [Discord原資料のチャンネル一覧](sources/discord/channels.md)。HARはチャンネルを開いたときに読み込まれた範囲だけなので、期間内でも抜けがあり得る。本文はまだこの追加分で監査していない。

今回の再監査で特に更新したのは **2D movement / 2D crouch boost / 2D aerial recovery / 2D state & collision / Waiting-state Coyote / first Grounded frame / low-speed Vectoring最適化 / Dive 20.0004 edge / moving-platform velocity inheritance / Angular Velocity Storage / Surface-water Dive CB / Roll restart decomp / Roll-skew CT direction / RNG initialization / LunaKit speedup caveat / STAS motion macro**。加えてPivot、RC/Motion RC、Roll slope式、HCT、Cap Return Spin、CRJ、Surface Clipを現行Wikiで再照合した。

- WikiとDiscordが競合する確立mechanicはWikiを本文の基準へ変更。
- Movement Dataは数値表として保持するが、Wikiでより詳細なcomponent-wise処理が判明している場合はWikiを優先。
- Discordでは同topicの後続messageまで追い、後期説・decomp・current codeが存在する場合は初期仮説を本文から降格する。
- `DSWC`、Jumpfire系の一部略号は手元資料に展開形が書かれていないため、**意味を推測して正式定義しない**。
- Triple Jump thresholdは **13.86**（`14×0.99`、2025-07のdecompと [実測 1.3.0] が一致。§4.5.1）。現行Wikiの `13.84` とは0.02の差異がある。

- （追記）1.0.0のゲームcodeで比較式 `|mVelocityFront| ≥ NormalMaxSpeed × 0.99` を確認した（§4.5.1）。`NormalMaxSpeed` は14（`PlayerConst.byml` が無く既定値が実値、Appendix B-2 [romfs 1.3.0]）なので、code側の値は13.86。実測でも13.86で成立し、Wiki値13.84は不成立（§4.5.1）。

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

**偽シラネ** — 2024年にXiivlerが示した「Cap Throw直後にGround Poundへ移行し、通常より早くCappyへ落ちてCap Bounceする」tech。Discord内で固有名が定着しなかったため、この資料内だけ暫定的に「偽シラネ」と呼ぶ。略して **fs**（fake shirane）とも書く（このrepoだけの略語で、Wikiの略語一覧には無い）。**Shirane Bounceとは別物**で、CDBとも現時点では同一視しない。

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

### 2.4 1フレームの処理順

[Game code 1.0.0] SMOの1 frameは「入力更新 → scene更新 → 描画」を1回ずつ行い、calcを複数回回す処理や描画を飛ばすframe skipはない（`al::GameFrameworkNx::procFrame_`）。処理落ちしても1 frameが長くなるだけで、logic 1回 : draw 1回は保たれる。

| 順 | 処理 | 内容 |
|---|---|---|
| 1 | 入力更新（`sead::ControllerMgr::calc`） | HIDを読み、hold / trigger / release / stick方向bitを作る。game状態（pause・loading・hitstop）と無関係に毎frame走る |
| 2 | scene更新（`al::Scene::movement`） | hitstop残りの減算 → sceneのnerve（actor更新はここ）→ `control()` |
| 3 | Sequence更新 | stage遷移・ロード・autosave判定など |
| 4 | 描画 | presentは次frameの先頭 |

- **入力はそのframeのactor更新でそのまま使われる**（入力更新はsystem task側でscene更新より先）。入力の1 frame遅延はframe loop由来ではない。
- `control()` はnerveの中でsceneがkillされても同じframeで必ず走る。
- Nerveの切り替えは `tryChangeNerve → exe → step++ → tryChangeNerve`。**exeの中で別nerveへ切り替えると、新nerveのexeは次frameから走る**（state遷移を要求したframeは旧stateのexeで終わる）。

**入力が何frame後に効くか（frame loop由来の部分）:**

| 入力したframe F で | 効くframe |
|---|---|
| actorがそのframeに読む判定（ジャンプ開始、CT開始、menu判定など） | F（同じframe） |
| 判定の結果として切り替わる新stateのexe（例: 新stateの毎frame処理） | F+1から。ただし新stateの開始処理（appear等）が同じframeに走るかはstate実装次第 |
| ポーズ・マップ・スナップショット | F は通常更新、menuは F+1 から |

- TASでの影響: 1 frameの入力遅延を見たら、frame loopではなくaction側の判定・buffer・遷移順で説明する必要がある。
- 未解明: Mario内部の判定順（入力 → 先行入力judge → 割り込み遷移 → exe → collision）はplayer側の節を参照（本節の範囲外）。

元ソース: [LunaKit RE `re-batch/frame-loop/frame-loop.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/frame-loop/frame-loop.md) §1（全体の呼び出し順）・§1.1（ControllerMgr::calc がscene更新より前）・§2.1（`al::Scene::movement`）・§4（描画とcalcの比率） / [LunaKit RE `re-batch/frame-loop/README.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/frame-loop/README.md) 「結論の要約」

### 2.5 1 frame内のactor更新順とsensor判定（1.0.0 code）

[Game code 1.0.0 / 推定部分は個別に明記]

actorの更新は固定の実行表の順で行われる（`ExecuteDirector`）。主要な順序:

| 順 | 内容 |
|---|---|
| 1 | stage同期counter、camera前に動く乗り物/player |
| 2 | **camera** |
| 3 | **clipping判定** |
| 4 | **sensor総当たり（hit判定）** |
| 5 | 空・波・遠景、collision地形・地形object |
| 6 | **collision director（地形octree更新）** |
| 7 | 地形object・乗り物・effect object、demo player |
| 8 | **player**（前処理 → 本体 → 後処理 → 装飾） |
| 9 | **Cappy**（武器 → 表示） |
| 10 | 敵 → demo → NPC → Cappy装着位置更新 |
| 11 | item → sound制御 → stage switch → 2D layout → effect |

同じ区分の中では、actorは名前ごとにまとめられ、登録順に実行される。

→ [Game code 1.0.0 / romfs 1.3.0]（§22.2・§20.7 の追記）: 表はコードに埋め込まれた定数（decomp `ExecuteTablesImpl.h` の `updateTableArr`）で、各actorがどのリストに入るかは archive の `InitExecutor.byml`（`Updater` の `CategoryName`）かコードの `al::initExecutorUpdate` で決まる。8 の Mario 本体（`PlayerActorHakoniwa`）は romfs の `ObjectData/PlayerActorHakoniwa.szs` の `InitExecutor.byml` で `プレイヤー[Movement]`（更新表30番）、9 の Cappy（`HackCap`）はコード（`PlayerFunction::initCapModelActor` → `"帽子(武器)"`、35番）。6 の collision director は、当たりに使う行列（と前frameの行列・1 frameの移動量）を入れ替える唯一の場所（§20.7 の追記）。

**各actorのmovementの中の順序**（`LiveActor::movement`）: sensor接触の処理（attackSensor）→ nerve（exe）→ control → collider更新（位置 += 速度）→ sensor位置の更新。死亡・clip中のactorは何もしない。overrideするactorもある。

**sensor判定:** 4のsensor総当たりで、group間の決まった組み合わせについて **距離² < (r1 + r2)²** のpairを登録する（相手がEye系なら登録しない、同じ親同士は無視）。その後、各actorのmovement冒頭で登録されたpairへmessageを送り、受け手の `receiveMsg` は**その場で同期実行**される。[Game code 1.0.0]

帰結 [Game code推定]:

- cameraはplayerより先に更新されるので、そのframeのcameraは前frameのplayer位置を見る。
- sensor位置は各actorのmovement末尾で更新されるので、**frame Nの接触判定はframe N−1のmovement後の位置**で行われる。
- 同じframeにplayer側と敵側のattackSensorが両方成立する場合、実行表で先に走るplayer側のmessageが先に処理される。

**actorの生死:** killされたactor（`makeActorDead`）は速度0になり、model・sensor・collision・clippingから外れる。更新listからの追加・削除は更新の前後でまとめて反映されるので、更新中にkillされたactorもそのframeの更新が終わるまでlistに残る（中身は即returnする）。appearしたactorは次の更新から動く。[Game code 1.0.0]

**clipping:** 30.6参照。clip中のactorはmovement・sensor・音が止まる。

**clippingの中身** [Game code 1.3.0]（`ClippingDirector::execute`）

1. `ClippingJudge::update`: 有効な各viewについて `FrustumRadar` を作る。入力はLookAtCameraのview行列、標準射影（`getProjMtxStd`）、near/far。
2. area判定: `ViewInfoCtrl` がmodeに応じて **player位置・camera位置・注視点** のどれかでareaを選ぶ。`ClippingFarAreaObserver` は **player位置** からareaの遠距離設定を選ぶ。
3. actor判定（`ClippingActorHolder::update`、球またはOBB。worker thread 3本で計算してから反映）→ group判定。
4. clip開始・解除の要求を `ClippingRequestKeeper` にためて適用する。

- clipを決めるのは **cameraの視錐台・camera位置・注視点** で、Marioの近くかどうかではない。したがって画面外にあればMarioの隣の足場・敵・周期objectも止まり、止まっている間は周期の位相が進まない。「画面に入ったら起動する」仕掛けは、視錐台に入っただけで動き出す。

  [Game code 1.0.0]（`al::LiveActor::startClipped`、decomp Matching）: 何を止めるかはactorごとの表ではなく、1つのflag（draw clipping）で決まる。

  | | 通常のactor | draw clippingのactor（`al::onDrawClipping` を呼んだもの） |
  |---|---|---|
  | model・影・effect・描画 | 止める | 止める |
  | movement（更新） | **止める** | 止めない |
  | sensor・音 | **止める**（`invalidateBySystem`） | 止めない |
  | collision（当たり判定） | **止めない**（触らない） | 止めない |

  draw clippingを使うのは、decomp と 1.0.0 decompile で見つかる範囲では `ConveyerStep`（`ConveyerMapParts` の段）、交通area のNPC（`TrafficAreaDirector`）、`Car`、`BombTailBombHolder`、`KoopaBattleFieldBarrier` だけで、ほかのactorはclipでmovementとsensorの両方が止まる。`invalidateClipping` されたactorはそもそもclipされない（どのactorが `invalidateClipping` するかの全件は未調査）。

  clipされた動く足場は、movementが止まるので**その位置で止まり、collisionはそのまま残る**。Marioの `collide` が足場の1frameの移動量を足す処理（§2.6）は移動量0になるだけなので、足場ごと消えて落ちることはないと読める [Game code推定: 実機未検証]。
  元ソース: [master LiveActor.cpp L225–L257（`startClipped`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/LiveActor/LiveActor.cpp#L225-L257) / [master ConveyerStep.cpp L30（`onDrawClipping`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/MapObj/ConveyerStep.cpp#L30) / [master TrafficAreaDirector.cpp L50](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Area/TrafficAreaDirector.cpp#L50)

- `kill`（`makeActorDead`）は `invalidateCollisionPartsBySystem` も呼ぶので、当たり判定も消える。一方 `LiveActor::startClipped` はmodelを隠すだけで、**当たり判定には触らない**。`al::CollisionObj` はctorでclippingを無効にしているので、clipでは止まらない。[Game code 1.0.0]
- model描画のLOD・submesh cullingもview 0のcameraで決まる（`ModelCtrl::calcView`）。こちらは描画だけの話。[Game code 1.3.0]

元ソース: [smo-practice-3 free camera調査（clipping・LODの経路）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/free_camera_sol.md) / [smo-practice-3 全体レビューfix A（camera基準clippingの採否）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/re_review_full_fix_A_2026-11-25.md) / [smo-practice-3 月の国地下の見えない壁の解析（kill と collision）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/moon_basement_invisible_wall_opus.md)

元ソース: [LunaKit RE `re-batch2/actor-system/02_execute.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/actor-system/02_execute.md) §2–§3（実行表・予約反映）・§5（クリッピング） / [LunaKit RE `re-batch2/actor-system/03_components.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/actor-system/03_components.md) §1 `LiveActor::movement`・§4「当たりの流れ」 / [LunaKit RE `re-batch2/actor-system/execute_tables.tsv`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/actor-system/execute_tables.tsv) （更新表の順序）

### 2.6 1 frame内のMarioの処理順と位置の積分

[Game code 1.0.0]（`PlayerActorHakoniwa::movement`）

Marioの1 frameは次の順で進む。

| 順 | 処理 | 内容 |
|---|---|---|
| 1 | 入力 | PlayerInput更新 → 先行入力judge（Jump / CT / capture action 等）を毎frame更新 |
| 2 | 外力・割り込み | 外力（moving platformの慣性等）の更新、damage / 圧死 / capture開始などの割り込みstate遷移 |
| 3 | state処理 | attack sensor → 現stateのexe（速度・向きを決め、条件が揃えば次stateへ遷移）。**exe中に遷移した新stateの初期化（Jumpなら初速設定）は同じframe内**で走る |
| 4 | control | model / animation / 2D⇔3D切替 |
| 5 | 移動と衝突 | `trans += collide(velocity + 外力 + 押し出し + world-end補正)`。ここで接地・壁・天井の結果が更新される |
| 6 | 後処理 | 安全地点記録、連続Jump timer等 |

注: 接地中に足場に運ばれる移動は `PlayerExternalVelocity` の外力には入らない（接地中は記録だけ、上記§5.5.2）。接地中の運搬は衝突計算側（`PlayerCollider::collide` / `calcMovePowerByContact`、decomp未実装・Ghidraで確認）で行われる [Game code 1.0.0]（汎用actorの `al::Collider` では衝突計算の最初に足場の移動量を足す、案4-1）。

RE裏付け: 一致（[Game code 1.0.0]、`PlayerCollider::collide`、§20.9）。`collide` は最初に、前回の衝突で接地していてその地面が動く部品なら、今の位置での足場の1 frameの移動量を `calcForceMovePower` で求め（地面から離れる向きなら法線成分を除く）、判定位置に足して掃引する。この移動量は `collide` の戻り値（位置の変化）に入り、`getCollidedFixReaction`（押し出し量）には入らない。`calcMovePowerByContact` は同じ計算を外から呼ぶための関数。
→ [Game code推定]（§20.7 の追記）: ここで求める足場の「1 frameの移動量」がその frame の移動か1 frame前の移動かは、足場が実行表の `コリジョン地形` 系（14〜20番。collision director（21番）と Mario（30番）より先）か、22番以降（`地形オブジェ`・`乗り物`・`敵` など、director の後）かで変わる。後者は当たりの行列が次の frame の director で入れ替わるので、Mario は1 frame遅れの位置と移動量で判定する。実機未検証。
RE裏付け: 一致（velocity）。`collide` はvelocityを読むだけで書き換えない。戻り値 = 衝突後の位置 − 判定位置。
補足 [Game code 1.0.0]: Marioの当たり判定の形は姿勢の行列で回して置かれ、**このframe中に変わった向き・傾きは、表の5の掃引の中で前の姿勢から今の姿勢へ補間しながら判定**される（§20.9）。— 元ソース: [PlayerCollider::collide（1.0.0 decompile）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L3004-L3270) / [calcMovePowerByContact](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L3272-L3302)

帰結:

- **Jumpを始めたframeにすでにJumpの初速で移動する**（遷移 → 初速設定 → 移動が同frame）。新stateのexe自体が走るのは次frame。
- exeが読む接地・壁情報（`isCollidedGround` / `isJustLand` 等）は**前frameの移動結果**。着地判定は「前frameの移動で接地した」ことを今frameのexeが見る形になる。
- 衝突処理は**velocityを書き換えない**（移動量だけを返す）。壁・天井・地面に当たった後の速度の切り捨ては、次frame以降に各stateの移動関数が前frameの衝突結果を読んで行う [Game code 1.0.0]（Wait・Run・Brakeで確認。全stateの網羅は未）。Runの `updateNormalAndSnap`・Brakeの `rs::moveBrakeRun` は速度を地面に沿わせて作り直す。
  - [Game code 1.0.0] Waitの `rs::waitGround` は最初に `rs::reboundVelocityFromCollision(…, 0, 0, 0)` を呼ぶ（法線ごとの処理は無名関数 `0x568e3c`）。前frameに床・壁・天井のどれかに当たっていれば、当たった面の法線の和を正規化した `n` で1回処理する（和がほぼ0、つまり床と天井のように向かい合う面に挟まれたときだけ、床・壁・天井を1枚ずつ処理する）。引数は `reboundVelocityFromCollision(actor, collision, 反発率 e, しきい値 t, 接線の倍率 k)` で、1枚の処理は次のとおり。

    ```cpp
    d = dot(n, velocity);                 // 負なら面へ向かっている
    if (d < -t) {                         // しきい値より速く面へ向かっている
        velocity = (velocity - d*n) * k;  // 法線成分を消し、残り（接線成分）を k 倍
        velocity -= d * e * n;            // 面から離れる向きに |d|·e を足す（反発）
    } else if (d < 0) {
        velocity -= d*n;                  // 法線成分だけ消す
    }                                     // d >= 0（離れる向き）なら何もしない
    ```

    Wait の `rs::waitGround` は `e = t = k = 0` で呼ぶ。このとき `d < 0` なら**速度全体（水平成分も含む）が0になる**。接地したまま Wait にいると、前frameに足した重力（床の法線 × −3）で毎frame `d = −3 < 0` になるので、Waitの2frame目以降は水平速度が残らない。§3.7 の「`waitGround` に水平の減速処理は無い」は**前frameに何にも当たっていないとき**（Waiting coyoteで足場の外へ出た後）の話で、接地中はこの処理で止まる。Waiting-state Coyoteで「着地したframeにはfeetがすでにplatform外」が必要なのはこのためと読める: 着地frameの移動でもう床に当たっていなければ、次frameの Wait でこの0化を通らない [Game code推定: 観測との対応]。
    元ソース: [LunaKit Ghidra 1.0.0（法線ごとの反発・切り捨て `0x568e3c`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L30517-L30566) / [LunaKit Ghidra 1.0.0（`rs::reboundVelocityFromCollision`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L110160-L110230) / [LunaKit Ghidra 1.0.0（`rs::waitGround` が係数0で呼ぶ）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L107363-L107451)

  - 元ソース: [bulk `rs::waitGround` L107363–L107451](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L107363-L107451) / [bulk `rs::reboundVelocityFromCollision`（IUsePlayerCollision版）L110160–L110230](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L110160-L110230) / [bulk `rs::moveBrakeRun` L107565–L107618](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L107565-L107618)
- 移動量には外力（platform慣性等）と押し出しが加算されるが、内部velocityには含まれない。したがって**表示velocityと`Position[n]-Position[n-1]`は、外力・押し出し・衝突による移動量補正がある frame では一致しない**。§2.2のObserved/Internal差の原因候補の一つ [Game code推定]（全観測例をこれで説明できるかは未確認）。

```cpp
// PlayerActorHakoniwa::updateCollider（抜粋・変数名は意味で置換）
sead::Vector3f move = al::getVelocity(this);                  // exe（State）が決めた速度
sead::Vector3f moveExt = move + externalVelocity;              // PlayerExternalVelocity（動く床の慣性など）
mPushReceiver->calcPushedVelocityWithCollide(&move, moveExt, mCollider, mConst->getCollisionRadius());
move += worldEndPushBack;                                      // PlayerWorldEndBorderKeeper の押し戻し
*al::getTransPtr(this) += mCollider->updateCollider(move);     // 衝突後の移動量を位置にだけ足す（velocityは書き換えない）
```

元ソース: [LunaKit RE `re-batch2/player-physics/layout_and_frame.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/layout_and_frame.md) §2.1（`movement` の呼び出し順）・§2.2（NerveKeeper::update と appear の位置）・§2.4（`updateCollider`）・§3（まとめ）

#### 2.6.1 物に押される処理（PlayerPushReceiver、1.0.0 code）

[Game code 1.0.0]（master `PlayerPushReceiver`・`rs::calcPushTrans`、Matching）

物・敵・Cappy・植物などがMarioを押すときは、hit sensor同士の接触から「押しのmessage」を受け、地形の押し戻し（§20.9）とは別に処理する。1 frame中に受けた押しは、軸ごとに「負の最小 + 正の最大」でまとめる（同じ向きに何個押されても、その軸は一番大きい1つ分）。

1つの押しの量（`calcPushTrans`）:

```cpp
d   = 自分のsensor位置 - 相手のsensor位置;   R = 半径の和;
if (|d| > R) 押しなし;
pV  = clamp(|normalize(d) × 重力|, 0.1, 1);    // 真上・真下から当たるほど小さい
dH  = d の水平成分;
push = 水平方向 normalize(dH) に min(R·pV − |dH|, 上限);   // 水平だけ。dHが0ならFacingの逆向き
```

押しは**位置に足すのではなく、移動量（velocity + 外力）の押しの向きの成分を置き換える**（`calcPushedVelocityCommon`）。押しの合計を `p`（向き `u`、大きさ `|p|`）とすると、

```cpp
off  = clamp(-(1 - u·v̂) * (u·v), 1, 0.9·|p|);    // v̂ = 移動量の向き
move = (move の u に垂直な成分) + u * max(u·move, |p| - off);
```

つまり押しの向きの速さが「`|p|` から少し引いた値」に満たなければ、そこまで引き上げる（もともと速ければ何もしない）。

**壁に接しているときの制限**（`calcPushedVelocityWithCollide`、`updateCollider` の中で呼ぶ。§2.6の表の5の前）: 直前の衝突で壁の面に当たっていて、Marioの位置から壁の面までの距離が `CollisionRadius` 55 より **5以上**近い（めり込み量 `o = 55 − 距離 ≥ 5`）とき、押しの壁の法線方向の成分の大きさを `max(35 − o − w, 0)` までに減らす。`w` は移動量の壁の法線方向の成分で、押しと同じ向きのときだけ数える。**壁に深くめり込むほど、物が壁の法線方向へ押す量は小さくなる。**

- [Game code 1.0.0] 押しのmessageは `PlayerActorHakoniwa::receiveMsg` が `receivePushMsg(msg, …, PushPower)` を呼んで処理する。**1つの押しの上限は `PushPower` 20**（既定値）。植物（`receivePushMsgGrowPlant`）も計算は同じ `calcPushTrans`。
- [Game code 1.0.0] `receivePushMsg` は、2Dモデル中、capture中・pole・天井grab・demo系のnerve、安全地点への復帰中、被弾直後の無敵（`PlayerDamageKeeper` のcounterが正）、Bind中のpuppetでは押しを受けない（受けなければ壁際用の `receiveCollidePushMsg` だけ試す）。どのnerveがどれかは `setNerve` の位置からの同定 [Game code推定]。— 元ソース: [bulk `PlayerActorHakoniwa::receiveMsg` L38035–L38563（`PushPower` を渡す呼び出し）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L38035-L38563) / [bulk `receivePushMsg` L38564–L38603](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L38564-L38603)
- 押しは移動量だけを変え、その後の地形の衝突（§20.9）は通常どおり行われる。物そのものが地形として当たり判定（CollisionParts）を持つ場合は、押しのmessageではなく §20.9 の押し戻しで押される。

元ソース: [master PlayerPushReceiver.cpp L68–176](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerPushReceiver.cpp#L68-L176) / [master SensorMsgFunction.cpp L2480–2505（`calcPushTrans`）・L2546–2554](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Util/SensorMsgFunction.cpp#L2480-L2554) / [LunaKit RE `layout_and_frame.md` §2.4（`updateCollider` の呼び出し順）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/layout_and_frame.md)

### 2.7 接地・着地・坂角度のcode上の定義

[Game code 1.0.0]（`PlayerCollider` / `rs::isOnGround` ほか）

| 判定 | 定義 |
|---|---|
| 衝突上の接地（`isCollidedGround`） | 直近の衝突計算で地面に接触した |
| 地面に乗っている（`isOnGround`） | 接地 かつ velocityが地面法線と向き合っている（dot ≤ 0、許容0.001）。**上昇中は接地していてもfalse** |
| 着地した瞬間（`isJustLand`） | 接地 かつ 連続接地frame数 == 1 |
| 連続接地frame数 | 空中で0、接地frameごとに+1 |
| 離地後frame数 | 接地で0、空中frameごとに+1（上限10000） |
| 地面法線 | 複数接触点の**平均法線**。壁・天井は接触面そのものの面法線 |

RE裏付け: 一致（地面法線、[Game code 1.0.0]、`PlayerCollider::calcGroundArrowAverage` / `calcResultVec`）。詳しくは:
- 地面法線は、足の矢印などが入れる最大3つの枠の床の当たりのうち、**向きが違う法線だけ**（ほぼ同じ向き = 0.01以内は1回だけ数える）を足して正規化した平均。同じ平面に2本、別の平面に1本当たれば、2つの平面の法線の半々の平均になる（本数では重みを付けない）。地面の位置は条件を満たす枠の当たり位置の平均。枠に何も無いときは、記録した地面（当たりの深さが最大の1枚）の面法線と当たり位置。
- **そのframeの掃引で何かに当たったのに地面が無ければ、地面法線・位置は0ベクトルに上書きされる**（壁だけに当たったframeなど）。何にも当たらなかったframeは前の値が残る。`rs::getCollidedGroundNormal` 側で置き換えるかは未確認。
- 壁・天井は、それぞれ当たりの深さが最大の1枚の面。
- 連続接地frame数は上限100000。`onInvalidate`（TP・puppet解除のreset）は2にする（§24.9）。

元ソース: [calcGroundArrowAverage](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L4142-L4291) / [calcResultVec の分類と地面の記録](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L3640-L3866) / [collide の連続接地](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L3150-L3157)

[Game code 1.0.0]（Ghidra decompile）`rs::isJustLand` = 「接地 かつ 連続接地frame数 == 1」、`rs::calcGroundNormalOrGravityDir` = 「`isCollidedGround` なら地面法線、そうでなければ −gravity（真上）」。坂の角度を見る判定（`isOnGroundLessAngle` / `isLandGroundRunAngle` / `isOnGroundSlopeSlideStart` / `End`）はすべて同じ形で、**接地 かつ velocity（正規化）·地面法線 ≤ 0（または0.001以内）**のときだけ角度を調べ、そうでなければ偽。

| 関数 | 角度の条件（θ = 地面法線と真上のなす角） | 既定値 |
|---|---|---|
| `isOnGroundLessAngle(a)` | `isFloorPolygonCos(cos a)` の前に、接地と、正規化速度と地面法線の内積 `d` が `d ≤ 0` または `al::isNearZero(d, 0.001)` を満たすことを確認。角度条件は θ ≤ a かつ床の分類（70°以下） | 呼び出し側の a（CB refreshは `StandAngleMin` 60°、§10.3.1） |
| `isLandGroundRunAngle` | 速度依存の走れる角度（下の「走れる/立てる坂の角度」、60〜70°） | — |
| `isOnGroundSlopeSlideStart` | **床と判定されない**（θ > `SlopeSlideAngleStart`、または床でない） | **26°** |
| `isOnGroundSlopeSlideEnd` | θ ≤ `SlopeSlideAngleEnd` | **10°** |

RE裏付け: 一致（LunaKit RE `collision.md` の `isJustLand` と同じ）。

元ソース: [re100 `rs::isJustLand` L11348–L11367](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L11348-L11367) / [re100 `rs::isOnGroundLessAngle` L11370–L11406](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L11370-L11406) / [re100 `rs::isLandGroundRunAngle` L11409–L11441](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L11409-L11441) / [re100 `rs::isOnGroundSlopeSlideStart` / `End` L11444–L11526](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L11444-L11526) / [re100 `rs::calcGroundNormalOrGravityDir` L10571–L10602](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L10571-L10602)

**面の種類（床・壁・天井）の分け方** [Decomp PR #1404 / Matching・CI失敗]（`al::calcPolygonType` / `isFloorPolygon` / `isWallPolygon` / `isCeilingPolygon`）: 三角形の面法線 n と重力方向 g（下向き単位ベクトル）の内積 `c = n·g` で決まる。

| 種類 | 条件 | 上方向との角度で言うと |
|---|---|---|
| 壁 | `|c| < 0.34202015`（= cos 70°） | 70°より急で110°より緩い面 |
| 床 | 上でなく `c < 0` | 70°以下（ちょうど70°は床） |
| 天井 | 上でなく `c ≥ 0` | 110°以上（下向きの面） |
| なし | 法線がほぼ0 | — |

`TriangleFilterGroundOnly` / `IgnoreGround` / `WallOnly`（床だけ・床以外・壁だけを当てる三角形フィルタ）も同じ判定を使う。しゃがみからの立ち上がり判定 `PlayerCeilingCheck::update`（master、Matching）は `isCeilingPolygon` を通った面だけを天井として数えるので、**70°〜110°の壁はしゃがみ解除を妨げない** [Game code 1.0.0]。
[Game code 1.0.0]（§20.9）: PlayerColliderも同じ形の判定（`c = n·g`、床 = `c < 0` かつ `|c| ≥ cos θ`、壁 = `|c| < cos θ`、天井 = それ以外）を自前で行う。θ は **PlayerColliderの分類角のメンバー**（decomp `_1b0`）で、コンストラクタが **70°** に初期化し、Marioの `PlayerColliderHakoniwa::init` はこれを変えない（KaronWingのcaptureは decomp の `set1b0(60)` で60°にする）。したがってMarioの床・壁・天井の境界は汎用の `al::calcPolygonType` と同じ70°。ほかにこのメンバーへ書く処理は bulk 内に見当たらない（inline の書き込みまでは網羅していない [Game code推定]）。なお足の矢印は床の当たりしか使わず、壁・天井の当たりは無視する。Marioの形の寸法は §20.9。

元ソース: [bulk `PlayerCollider::PlayerCollider` L41962–L42216](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L41962-L42216) / [bulk `PlayerColliderHakoniwa::init` L43680–L43847](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L43680-L43847) / [master PlayerCollider.h L60・L104（`set1b0` / `_1b0`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerCollider.h#L60-L104)

RE裏付け: 一致（70°/110°の境界はMarioでも同じ）。

元ソース: [Angle.cpp L7–L55](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/Angle.cpp#L7-L55) / [TriangleFilter.cpp L8–L18](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/TriangleFilter.cpp#L8-L18) / [master PlayerCeilingCheck.cpp L18–L72](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerCeilingCheck.cpp#L18-L72)

**走れる/立てる坂の角度は速度依存**: 法線に垂直な速度成分 `|v|` について
`r = easeIn(clamp((|v|-21)/(26-21), 0, 1))`、`maxAngle = lerp(60°, 70°, r)`。
`|v| ≤ 21` なら60°まで、`|v| ≥ 26` なら70°までを床として扱い、それより急な面は接地していてもRun/Waitにならない（Slope / Fall側）。21 / 26 / 60 / 70 は PlayerConst `HillAngleSpeedMin/Max`・`StandAngleMin/Max` の既定値（BYML実値は未確認）。

```cpp
// 坂角度判定の本体（rs::isOnGroundRunAngle / isCollidedGroundRunAngle / isLandGroundRunAngle が呼ぶ無名関数。decomp未命名、0x569734）
v   = verticalizeVec(velocity, up);                                     // 地面法線に垂直な速度成分
r   = easeIn(calcRate01(|v|, HillAngleSpeedMin, HillAngleSpeedMax));    // 21 / 26
deg = lerpValue(StandAngleMin, StandAngleMax, r);                       // 60 / 70
return al::isFloorPolygonCos(groundNormal, gravity, cos(deg * π / 180));
```

[Decomp PR #1404 / Matching・CI失敗] 最後の `isFloorPolygonCos(n, g, cos(deg))` は「`-n·g ≥ cos(deg)`」に加えて「床の分類（上記、70°以下）」も要求する。したがって **`StandAngleMax` を70°より大きくしても、70°を超える面は床として扱われない**（70°がこの判定の上限）。 RE裏付け: 一致（Decomp PR #1404。床の分類も同時に要求）。

元ソース: [LunaKit RE `re-batch2/player-physics/collision.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/collision.md) §1.2（連続接地frame数・平均法線）・§2（`rs::isOnGround` / `isJustLand` の実体）・§3（立てる坂の角度）

### 2.8 Marioのcode上のstate名と通称

[Game code 1.0.0]（`PlayerActorHakoniwa` のnerve 31個）。LunaKit等のstate表示・decomp・Discordのstate名を通称へ対応させる表。

| code state | 通称 / 含まれるaction |
|---|---|
| `Wait` | 立ち、Waiting-state coyote（§3.7） |
| `Run` | Walking / Running、RF dash、水面走り |
| `Squat` | Crouch（内部 `Brake` = crouch slide、`Walk` = crouch walk、`StandUp`） |
| `Slope` | slope slide |
| `Rolling` | Roll（Crouch Roll / GP Roll / Roll Boost / Roll中Jump） |
| `SpinCap` | Cap Throw（地上・空中・Spin throw） |
| `Jump` | Single / Double / Triple、Backflip、Sideflip、GPJ、CRJ、Spin Jump、踏みつけ / CB / Vault 等の跳ね返り。種類はJump内部の種別で分かれる |
| `LongJump` | Long Jump |
| `HeadSliding` | Dive |
| `HipDrop` | Ground Pound（Start / Fall / Land） |
| `WallAir` | Wall Slide と Wall Jump |
| `WallCatch` | Ledge Grab |
| `GrabCeil` / `PoleClimb` | 天井ぶら下がり / pole |
| `Fall` | Falling |
| `Swim` | 水泳全般 |
| `CapCatchPop` | 帽子catch時のpop |
| `Hack` / `EndHack` | capture中 / uncapture |
| `Damage` / `DamageSwim` / `DamageFire` / `Press` | damage・bonk / 水中damage / 炎 / 圧死 |
| `SandSink` / `SandGeyser` / `Rise` / `Bind` / `Camera` / `Abyss` / `Demo` / `Dead` | 砂沈み / 砂噴出 / 上昇 / bind / 主観camera / 落下死 / demo / 死亡 |

Dive = `HeadSliding`、LJ = `LongJump` で、どちらも `Jump` stateを使わない。Wall JumpもWallAir内の処理で `Jump` stateを使わない。

[Game code 1.3.0] 空中の `Damage`（壁ドン・敵に飛ばされた等）から水へ移る道は `PlayerStateDamage` のexeの中の1か所だけ。ここで `PlayerTrigger` の5番を立ててから `DamageSwim` へ移る。`PlayerStateDamageSwim::appear` は5番が立っていれば「着水硬直」のnerveを選び、立っていなければ別のnerveになる。壁ドン由来かどうかは `PlayerStateDamageLife` 側に残る。水面・水中で直接壁に当たった場合は `isNoDamageDown` の別の印になる。

[Game code 1.0.0] 1.0.0 の `PlayerStateDamageSwim::appear` も1.3.0の読みと同じく、`PlayerTrigger` の5番が立っていれば水へ入った反動（`tryReactionWaterIn`、下向きでない縦速度の反転）をして別のnerveを選び、立っていなければ水深で分ける。着水時の `DamageLandWater`（着水硬直）は、cancelや水外への遷移がなければ `DamageSwimSurfaceLand` の再生終了を待つ。

[romfs 1.3.0]（`ObjectData/PlayerAnimation.szs` 内 `PlayerAnimation.bfres` のskeletal animationのframe数。`Turn` 12・`WallKeep` 26・`HipDropStart` 24・`SquatEnd` 13 で既存の値と一致することを確かめた同じ読み方）`DamageSwimSurfaceLand` は **145frame**。animationだけで終わるなら DamageLandWater は step 0〜145 の146frame続く。

[Game code 1.0.0]（`PlayerStateDamageSwim::isEnableCancel`、`PlayerActorHakoniwa::exeDamageSwim`）実際の硬直はそれより短い。actorは毎frame、DamageSwim stateの処理の後に「cancel可能 かつ 泳ぐボタン（`isTriggerPaddle`）」なら Swim へ移す。cancel可能になるのは

| nerve | cancel可能 | 定数（既定値） |
|---|---|---|
| DamageLandWater（空中のdamageから水面に落ちたとき） | step > 40 | `DamageSwimSurfaceCancelFrame` 40 |
| DamageSwim（水中） | step > 50 | `DamageSwimCancelFrame` 50 |
| DamageSurface ほか | 不可 | — |

したがって**着水の硬直は41frame（step 0〜40）で、step 41 のframeに泳ぐボタンを押せば抜けられる**。押さなければ animationが終わる（step 0〜145の146frame）か、水から出る（`exeDamageLandWater` の水外判定）まで続く。MOD側の「約45 frame」は、この41frame＋入力までの数frameと整合する [Game code推定]。`PlayerConst.byml` はromfsに無いので40・50は実値（Appendix B-2 [romfs 1.3.0]）。

[Game code 1.0.0] **着水時の分岐**。死亡時は `Dead` が優先される。生存中に5番が立っていれば `DamageLandWater`、それ以外は水面判定で `DamageSurface` と `DamageSwim` に分かれる。RE裏付け: 一致（着水硬直で既定値40を参照するのは `DamageLandWater`）。1.0.0の実行ファイルで各nerveの実行先を照合すると、この4種はそれぞれ同名のexeを呼び、`EndGround` と `EndOutOfWater` は何もせず戻る。

[実測 1.3.0]（エミュ + LunaKit、実機計測ではない。`SeaWorldHomeStage` で空中の壁ドン `PlayerStateDamageLife` から海面着水して `PlayerStateDamageSwim` へ移った観測）: 上記の `[Game code 1.0.0]` / `[romfs 1.3.0]` の理論値と完全一致。

| 条件 | 観測結果（`PlayerStateDamageSwim` 継続） | 確認内容 |
|---|---|---|
| 無入力（自然終了） | **146 frame**（step 0〜145、step 146で `PlayerStateSwim` 遷移。2回一致） | `DamageSwimSurfaceLand` 145f（146f継続）と一致 |
| `B` 1f連打 / `A` 1f連打 / step 41 に `B` 単発1f | **41 frame**（step 0〜40硬直、step 41で `PlayerStateSwim` 遷移） | 最速cancelは step 41。`B`・`A` とも有効 |
| step 40 と step 42 に `B` 単発1f | **42 frame**（step 40は不発、step 42で `PlayerStateSwim` 遷移） | `step > 40`（`DamageSwimSurfaceCancelFrame` 40）の境界と一致 |
| step 35〜54 に `B` 押しっぱなし | 不発（step 63以降も `PlayerStateDamageSwim` 継続） | `isTriggerPaddle` はトリガ判定のみでホールド不可 |

（参考: 同ステージの水中での敵被弾による `PlayerStateDamageSwim` は、無入力での自然終了が **140 frame** のケースを1回観測。）

元ソース: [着水時のnerve選択](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L67843-L67901) / [cancel判定と各exe](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L68004-L68365) / [nerve名の照合に使った関数一覧](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/b573a27/research/OdysseyDecomp/data/file_list.yml#L126359-L126415)
元ソース: [LunaKit Ghidra 1.0.0（`isEnableCancel`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L68004-L68032) / [LunaKit Ghidra 1.0.0（`exeDamageLandWater`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L68233-L68295) / [LunaKit Ghidra 1.0.0（`exeDamageSurface`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L68166-L68232) / [LunaKit Ghidra 1.0.0（actor `exeDamageSwim` のcancel）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L36335-L36402) / [master PlayerConst.cpp L509–L516（DamageSwim系の既定値）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L509-L516)

元ソース: [bulk `PlayerStateDamageSwim::appear` L67823–L67902](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L67823-L67902)

元ソース: [smo-practice-3 全体レビュー（Fable、壁の硬直なしの解析）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/re_review_full_fable_2026-11-25.md) / [smo-practice-3 全体レビューfix C（S10・G6の採用）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/re_review_full_fix_C_2026-11-25.md)

元ソース: [LunaKit RE `re-batch2/player-physics/states.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/states.md) §1（nerve 31個とState）・§3.2（Jump種別）

### 2.9 1フレーム内の入力処理順

[Game code 1.0.0]

1フレームの中では、**コントローラー状態の更新がシーン更新より先**に走る。したがってフレームFに入れた入力はフレームFのMario更新で読まれる。

Marioの更新（`PlayerActorHakoniwa::movement`）の中の順序:

1. `PlayerInput::update` — スティック・ボタンの判定値を作り、**最後に**モーション（振り）解析器を更新する。
2. 先行入力（buffer）の判定を更新 — Jump → **Cap Throw** → Hack Action → …の順。
3. 割り込みのnerve変更。
4. nerve（stateのexe）の実行 → control → collision更新。

フレームFのexeで新しいstateへ移ると、新stateの`appear()`（Jump初速の設定など）は**同じF**の最後に走り、新stateのexeの1フレーム目（step 0）は**F+1**になる。

`PlayerInput::update`の中で振り判定を読む処理（2D用のJump hold等）は振り解析器の更新より前なので**前フレームの振り**を読み、update後に呼ばれる判定（Cap Throw等）は**今フレームの振り**を読む。

### 2.10 damage・即死床・吹き飛ばしの判定経路

[Game code 1.3.0]（1.0.0名は照合による）

**床・流体のdamage**（`PlayerActorHakoniwa::checkDamageFromCollision`。movementから1か所で呼ばれる）
死亡中、または nerve が Demo / Hack（capture中）/ Abyss なら何もしない（3つのnerveの同定はレビューの読みによる）。それ以外では次の順に判定し、`PlayerTrigger` のcollision bitを立てるだけで終わる。bitは後の `executePreMovementNerveChange` が読み、そこで状態遷移する。

| 順 | 判定 | 真のとき |
|---|---|---|
| 1 | `rs::isTouchDeadCode`（床・壁の `Poison`、2Dの `Poison2D` / `DamageFire2D`、`DamageFire`） | 毒なら bit 5（毒の汚れ）、素材にかかわらず bit 6（即死）。ここで終わる |
| 2 | `rs::isTouchDamageFireCode` | bit 3（火。跳ねる `DamageFire`） |
| 3 | `rs::isTouchDamageCode` | 無敵時間中でなければ bit 2（damage床） |

[Game code 1.0.0] 1.0.0 の `checkDamageFromCollision` も同じ順（死亡中・3つのnerveでは何もしない → `isTouchDeadCode`（毒なら5番も）で6番 → `isTouchDamageFireCode` で3番 → 無敵でなければ `isTouchDamageCode` で2番）で、1.3.0の読みと一致する。`sendCollisionMsg` は先頭で `PlayerTrigger::clearCollisionTrigger` を呼ぶ（collision triggerはここで毎frame消える）。おたすけモードによる分岐は無い（§2.10.1）。

元ソース: [bulk `checkDamageFromCollision` L31581–L31634](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L31581-L31634) / [bulk `sendCollisionMsg` L37271–L37428](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L37271-L37428)

- **液状の溶岩は床ではなく流体**: 2の判定は先頭で `al::isInFire` を見る。これは `FluidSurfaceHolder::calcIsInFluid(位置, "Fire")` で、水と同じ流体面の判定である。下向きに流体へ入るとbit 3が立って跳ねる。流体の名前は `Water` / `SodaWater` / `IceWater` / `Fire` / `Cloud` の5つ。流体の溶岩の中に床の溶岩が沈んでいる場所では、流体の判定が先に効く。
- **毒は必ず床のcollision code**（`rs::isCollisionCodePoisonTouch`）なので、毒の下には必ず床がある。
- collision triggerは `sendCollisionMsg` の先頭で毎frame消える [Game code 1.0.0]（`PlayerTrigger::clearCollisionTrigger`、上）。bit 5（毒）を読むのは、即死を処理する枝の中の1か所だけである。したがって**毒の汚れが付くのは毒で死ぬときだけ**。
- 冷たい水・溺れは `exeDamageSwim` 側の別経路で、上の判定も下の `receiveMsg` も通らない。
- 奈落（`DeathArea`）、圧死、流砂に沈み切る処理はこの関数の外にある（§29.15）。2DのMarioも同じ `PlayerActorHakoniwa` なので、この経路を通る。

[棄却] 「溶岩・毒は床に属性が付いたものなので、沈まず普通の床として立つ」（溶岩については誤り）、「毒の床に触れるだけで汚れが付く」。どちらもtriageで否定された。

**被弾message**（`PlayerActorHakoniwa::receiveMsg` の判定順。1.0.0と同じ並び）

1. 押しの系統: `isMsgHit` → `isMsgHitStrong` → `isMsgHitVeryStrong` → `rs::isMsgPlayerDamageBlowDown` → `rs::isMsgCapObjHipDropReflect`。BlowDownなら bind を解除して `PlayerHitPush::setHitPushBlowDown` へ進む（HPが減らない吹き飛ばし）。
2. `rs::isMsgPlayerJumpRequestAll`（バネ・踏みつけのjump要求）。
3. `rs::isMsgPlayerDamage`（通常の被弾）。この枝の中で火・毒・2D・敵の火を分ける。偽なら持ち物を放す / 砂の噴出 / 濡れ等を見る。

- 強い吹き飛ばしの経路は、通常damageより先に判定される。どの攻撃がBlowDownか（ワンワン・爆発・衝撃波・岩などの例）は [Game code推定]・未検証。
- `rs::isMsgPlayerDamage` の他の呼び出し元は2つ。capture中の敵が攻撃を受けたときの「damageとしてcapture解除」（`rs::isMsgHackerDamageAndCancel`）と、captureしたクリボーに別のクリボーが乗る判定（`KuriboHack::tryReceiveMsgRideOn`）。
- [Game code 1.0.0] capture中はMarioの `checkDamageFromCollision` が何もしない（Hack nerve、上）代わりに、**capture対象が自分の足元を判定する**（全captureの一覧は無い）。共通部品は2つ。

  | 部品 | 真になる床 | 多くのcaptureでの扱い |
  |---|---|---|
  | `rs::isTouchHackCancelCollisionCode` | `DamageFire`（溶岩）・`Poison`（毒）。Marioと同じ当たり判定を持つcaptureは `isTouchDamageFireCode3D` / `isTouchDeadCode3D` | **capture対象が死んでcaptureが解ける**（KaronWingは「死亡」のreactionで Cancel nerve → `endHack`）。MarioのHPは減らない |
  | `rs::isTouchHackDamageCollisionCode` | `Needle`（とげ）。Marioと同じ当たり判定なら `isTouchDamageCode` | `rs::requestDamage` → Mario側（`executePreMovementNerveChange` のcapture中の枝）でHPが減る |

  この2つを使うのは KaronWing・クリボー（`KuriboStateHack` / `KuriboHack`）・Bull・Kakku・Senobi・Yoshi 等。Cheep Cheep（`Pukupuku`）は自前の判定で、とげなら `requestDamage`、溶岩・毒なら（captureしていれば）captureを解いて死ぬ。ほかにも自前で `DamageFire` / `Poison` を見るcaptureがある（Frog・Tsukkun・Imomu など）ので、captureごとの挙動の全件表は無い。
  元ソース: [master PlayerHackFunction.cpp L380–L419（`requestDamage`・`isTouchHack*CollisionCode`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Util/PlayerHackFunction.cpp#L380-L419) / [master KaronWingStateHack.cpp L158–L169](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Enemy/KaronWingStateHack.cpp#L158-L169) / [LunaKit Ghidra 1.0.0（`KuriboStateHack::control`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_capture.c#L74812-L75005) / [LunaKit Ghidra 1.0.0（`Pukupuku::checkCollidedFloorDamageAndNextNerve`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_capture.c#L88129-L88184)

元ソース: [smo-practice-3 No Damage関連のtriage（damage判定の確定）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/re_review_reset_stage_triage_nodamage_2026-11-24.md) / [smo-practice-3 毒救済の調査（isTouchDeadCodeの中身）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/poison-rescue_sol.md) / [smo-practice-3 reset stageレビュー（Gemini、receiveMsgと流体の読み）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/re_review_reset_stage_gemini_2026-11-24.md)

元ソース: [LunaKit RE `re-batch/player-input/TAS-quickref.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/TAS-quickref.md) §0（1 frame内の順序） / [LunaKit RE `re-batch/player-input/PlayerInput.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/PlayerInput.md) §3（`PlayerInput::update` とanalyzer更新の位置） / [LunaKit RE `re-batch2/player-physics/layout_and_frame.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/layout_and_frame.md) §2.1

#### 2.10.1 おたすけモード（Assist mode）で変わる処理（1.0.0 code）

コード上の名前は Kids mode（`rs::isKidsMode`、save fileの設定）。decomp済みの範囲で、Marioの動きに関係する呼び出し元は次のとおり。decomp未実装の関数（`PlayerActorHakoniwa` の全関数など）からの呼び出しはこの方法では探せないので、一覧は完全ではない（→ 1.0.0 一括decompileで全件を確認、表の下 [Game code 1.0.0]）。

| 場所 | 通常 | おたすけモード | 確度 |
|---|---|---|---|
| Cap Throwの向きの補正（`HackCap::startThrow` → `PlayerEyeSensorHitHolder::findNearestSensorDirH`） | 補正の幅のparameter = `min(45, (45·r + 20)·k)`（stickを深く倒しているときは `+7.5`） | `min(80, (80·r + 30)·k)`（深く倒しているときは `+15`） | [Decomp PR #1415 / Wip] |
| 安全地点への復帰（泡）を使えるか（`PlayerRecoverySafetyPoint::isEnableRecovery`） | 復帰エリアの中、または `HackCap::isEnableRescuePlayer` のときだけ | **常に可** | [Game code 1.0.0] |
| 強制復帰エリア（`ForceRecoveryKidsArea`、`PlayerAreaChecker::isInForceRecovery`） | 効かない | 効く | [Game code 1.0.0] |
| captureの安全地点の記録（`rs::requestRecoverySafetyPoint`） | 記録しない | captureが指定した地点を安全地点にする | [Game code 1.0.0] |
| HPの自然回復（`PlayerDamageKeeper::updateKidsModeLifeRecovery`） | 無し | 600 frameごとに1回復。止まっている状態が120 frame続くと60 frameごと | [Game code 1.0.0] |
| 足場から出たときのledge grab（`PlayerJudgeWallCatchInputDir`） | §7.7 (b) | 空中5f以上・下の地面が600以上なら最後の足場の方向へ200まで探す（§7.7） | [Game code 1.0.0]（既存） |
| 水中の酸素（`PlayerActorHakoniwa::movement`） | Swim / DamageSwim 中は減り、それ以外で回復。ゲージを表示 | **減らない**（酸素の処理とゲージの表示を丸ごと飛ばす） | [Game code 1.0.0] |
| 溶岩（`DamageFire` の床・流体に触れたとき、damageを適用する無名関数 `0x42967c`） | 跳ねる（DamageFire、無敵240f） | 安全地点があり HP ≥ 2 なら跳ねずに泡で安全地点へ復帰（HP−1、無敵20f） | [Game code 1.0.0]（下の「溶岩・毒」の追記） |

- [Game code 1.0.0] bulk（`Player*`・`HackCap*`・`rs` の未実装関数すべて）の中で `rs::isKidsMode` を呼ぶのは `HackCap::startThrow`（3か所、Cap Throwの補正）、`PlayerActorHakoniwa::movement`（酸素）と、`rs` のroute guide・tutorial表示の関数だけ。decomp済みの呼び出し元（表の行）と合わせて、`isKidsMode` を直接呼ぶMario・Cappy側の分岐はこれで全部になる。ほかに溶岩の扱いが `isEnableRecovery` 経由でおたすけモードによって変わる（上の表の溶岩の行、下の「溶岩・毒」）。移動に影響する差は、Cap Throwの補正と、おたすけモードでは溶岩でlavaboostできないことの2つ。
  - RE裏付け: 差異（PlacidMink「assistの物理が問題になるのはcap throwだけ」— `isKidsMode` を直接呼ぶ分岐で移動の物理に影響するのはCap Throwの補正だけで、ほかは復帰・HP・酸素だが、溶岩でlavaboostできない差がある）。

- **Cap Throwの補正**: `r` はstickを回している速さ（`PlayerInput` が持つ「前frameからのstickの回転角（±45°で制限）の直近最大10個の平均」の絶対値を 2〜9 で0〜1に写したもの）、`k` は投げの倍率（Mario本人の投げでは1）。この値を `findNearestSensorDirH`（近くの対象へ投げ方向を水平に寄せる関数と読める）に渡す。[Game code 1.0.0] おたすけモードでは投げ方向の補正候補を探す角度の幅が広がる。PlacidMinkの「assistの物理が問題になるのはcap throwだけ」と整合する [Game code推定]。
  - **Cap Throwの補正の意味** [Game code 1.0.0]（`PlayerEyeSensorHitHolder::findNearestSensorDirH`）: 渡す値は**角度（度）**。目に入っている対象（eye sensorに当たった相手）ごとに、Marioから見た水平の向きと投げ方向のなす角が `幅 ± 左右補正`（相手が投げ方向の左右どちらかで符号が変わる）以内なら候補にし、「投げ方向に沿った距離 + 横の距離 × 5」が最小の相手の方向へ投げ方向を置き換える。おたすけモードではこの角度の幅が最大45°→80°、最小20°→30°になる。— 元ソース: [bulk `findNearestSensorDirH` L46807–L46901](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L46807-L46901)
- **乱数（RNG）への影響** [Game code 1.0.0]: おたすけモードは乱数の初期値（stage名だけで決まる、§30.2.1）を変えない。`rs::isKidsMode` を直接呼ぶ関数の中に、おたすけモードのときだけ共有の乱数を引く分岐は見つからなかった（呼び出しをたどって調べた範囲。virtual呼び出しは追えていない）。
  - [Game code推定] ただし、**途中の消費回数は間接的に変わりうる**。効果音は1回の要求で少なくとも2回乱数を引くので（§30.6）、音の鳴り方が変わる場面でずれる。候補は、HPの自然回復、HP 1のときのキャッピーの会話、おたすけモードでは出ない設定のキャッピーの会話（`CapMessageGameDataChecker::check`）、案内の矢印、溶岩に触れたときの違い（DamageFireにならず泡で復帰）。Cap Throwの補正で当たる相手や時刻が変わった場合も、その後の消費が変わる。
  - 作者と同じ乱数でTASを再生するには、おたすけモードの設定もそろえる。オンとオフで消費回数を数えた比較は未実施。
  - 元ソース: [`CapMessageGameDataChecker::check`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f1/research/re/ghidra100/re100_mapobj.c#L36264-L36345)
- 溶岩（`DamageFire`）・毒の扱いと、Luncheonでlavaboostのために通常モードへ戻す理由を以下に示す。即死床・落下の復帰条件は §29.15 を参照。
  - **溶岩・毒** [Game code 1.0.0]（damageを適用する無名関数 `0x42967c`）: `checkDamageFromCollision`・`executePreMovementNerveChange` と `0x42967c` には `isKidsMode` の分岐が無い（判定順は§2.10。溶岩は `DamageFire` のnerveへそのまま移る）。ただし**溶岩の枝が `PlayerRecoverySafetyPoint::isValid` を見る**ので、おたすけモードで結果が変わる。— 元ソース: [bulk `executePreMovementNerveChange` L31635–L31993](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L31635-L31993) / [bulk `PlayerActorHakoniwa::movement` L30331–L31580（酸素は `isKidsMode` の分岐の中）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L30331-L31580)

    ```cpp
    // 死亡中・demo中・安全地点への復帰中などは何もしない
    if (即死 bit 6) {                       // 毒・2Dの火など（§2.10）
        if (recovery.isValid() && HP > 1) goto 復帰;
        dead(); recovery.reset();
    } else if (溶岩 bit 3) {                // isTouchDamageFireCode（§2.10）
        if (recovery.isValid() && HP > 1) goto 復帰;
        damageForce(DamageInvalidCount /*240*/); recovery.reset();   // → DamageFire（跳ねる）
    } else if (bit 4) damageForce(240);     // もう1つの火（isOnDamageFire は bit 3・4 を見る。立てる所は未確認）
    else damage(240);                       // 通常の被弾（無敵中・ダメージ無効中は HP を減らさない）
    …
    復帰: damageForce(DamageInvalidCountRecovery /*20*/); 復帰のtriggerを立てる;
    // 呼び出し元は復帰のtriggerを DamageFire より先に見て、Abyss（泡で安全地点へ）へ移す
    ```

    `isValid` は「`isEnableRecovery`（おたすけモード、または有効な復帰areaの中）かつ安全地点が記録済み」（§29.15）。したがって**おたすけモードで安全地点があり HP ≥ 2 なら、溶岩に触れると DamageFire（lava boost の跳ね）にならず、HPを1減らして（無敵20f）泡で安全地点へ戻る**。通常モードでも復帰area（`ForceRecovery` 系）の中なら同じになる。PlacidMinkの「Luncheon（lavaboostが要る）では通常モードへ戻す」はこれで説明できる。RE裏付け: 差異（PlacidMink「assistの物理が問題になるのはcap throwだけ」— 溶岩でlavaboostできない差がある）。`PlayerConst` の getter を引数の順番から `DamageInvalidCount` 240 / `DamageInvalidCountRecovery` 20 と同定した部分と、bit 3・6 を collision trigger の番号と同定した部分は [Game code推定]（`isOnDamageFire` が bit 3・4、`isOnAnyDamage` が bit 2・6 を見ることとは一致）。
    元ソース: [LunaKit Ghidra 1.0.0（damageの適用 `0x42967c`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L7853-L7928) / [LunaKit Ghidra 1.0.0（復帰の開始 `0x4273f4`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L7824-L7852) / [bulk `executePreMovementNerveChange` L31635–L31993](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L31635-L31993) / [master PlayerRecoverySafetyPoint.cpp L190–L201](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerRecoverySafetyPoint.cpp#L190-L201) / [master PlayerDamageKeeper.cpp L38–L74](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerDamageKeeper.cpp#L38-L74) / [master PlayerConst.cpp L45–L46](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L45-L46)

[Discord観測 PlacidMink 2026-10-14] 2P TASはassistで始め、Luncheon（lavaboostが要る）では通常モード、Bruncheonでassistへ戻す。assistは「save fileを素早くreloadする手段」としてだけ使い、assistの機能自体は役に立たない。

[Discord研究 lim 2026-10-26 / 要再検証] skewで泡（復帰）になって床を抜けられるが、泡から落ちる途中はCappyでbounceできないので台に残れないと思う（推測、検証なし）。泡は上の復帰経路（`PlayerStateRecoveryDead` 系、decomp未実装）と推定 [推定]。

元ソース: [HackCap.cpp L595–615（`startThrow` のおたすけモード分岐）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L595-L615) / [LunaKit RE `PlayerInput.md` L25（stickの回転角の平均）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/PlayerInput.md#L25) / [master PlayerRecoverySafetyPoint.cpp L199–201](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerRecoverySafetyPoint.cpp#L199-L201) / [master PlayerAreaChecker.cpp L69–74](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerAreaChecker.cpp#L69-L74) / [master PlayerHackFunction.cpp L591–598](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Util/PlayerHackFunction.cpp#L591-L598) / [master PlayerDamageKeeper.cpp L155–183](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerDamageKeeper.cpp#L155-L183) / [master PlayerJudgeWallCatchInputDir.cpp L132](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeWallCatchInputDir.cpp#L132)

---

# II. 基本物理

## 3. Running / Crouching / Coyote / Jump

### 3.1 Running

[Wiki] <https://smo.wiki/Running>

- flat/upward slopeのrunning speed capは joystick radius `r` に対して **`11r + 3`**。full radiusでは **14 u/fr**。
- speedがcap未満ならjoystick radiusに関係なく加速し、capへ到達した時点で止まる。14超では **7/60 ≈ 0.1166667 u/fr²**で減速。
- standingからstickがFacingの約95°以内なら1f静止後Runningへ。より大きく離れるとPivot側へ入る。
- brakeして逆方向へRunへ入った直後は`RunAfterTurn`によりspeed capが一時 **17 u/fr**になる。Speedwalking Glitchではこれを維持できる。
  - [Game code 1.0.0]（`PlayerStateRunHakoniwa::exeBrake` / `exeTurn` / `exeRun`）RunAfterTurnの上限は**一律17ではない**。Brake stateの最初のframeに、そのframeの速さを `[NormalMaxSpeed 14, RunAfterTurnSpeedMax 17]` に収めた値 `V` を保存し、Turnの終わりに `velocity = V × RunAfterTurnScale 0.5`（新しいFacing方向）で走り出す。その後 **31frame**（step 0〜30。`RunAfterTurnFrame` 30以下の間）は上限 `V`・加速frame数30で加速し（§3.2）、それ以降は通常の14 / 40に戻る。したがって17になるのはBrake開始時に17以上で走っていた場合だけ。この間を過ぎて14を超えていれば 7/60 ずつ減る。Speedwalking Glitchとの関係は [未RE]。
    元ソース: [re100 `exeBrake` L8719–L8728](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L8719-L8728) / [re100 `exeTurn` L8808–L8828](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L8808-L8828) / [re100 `exeRun` L8521–L8543](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L8521-L8543)
    RE裏付け: 差異（Wikiは一律17と読める。コードは Brake開始時の速さを14〜17に収めた値。保存値はBrake初frameの減速前の速さ）。
    → [Game code 1.0.0] `rs::moveBrakeRun` は、地面に沿わせた今の速さを**減速する前に**出力し、Brake stateの最初のframeはその値を `[NormalMaxSpeed 14, RunAfterTurnSpeedMax 17]` に収めて `V` とする。つまり `V` は**Brakeに入ったframeの減速前の速さ**（§3.11）。— 元ソース: [bulk `rs::moveBrakeRun` L107565–L107618](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L107565-L107618) / [all `PlayerStateRunHakoniwa::exeBrake` L8679–L8761](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L8679-L8761)
- iceでは通常と違い、Facingに関係なくacceleration **0.233 u/fr²**。brakeはせずrunning decel 0.1167も同時にかかり得るため、横入力等で14を超えられる。→ コード上の処理は §3.1.3。
- Run開始frameとJump/Crouchが同時の場合、action priorityによりJump/Crouchが1f遅れる。CTはRunningを上書きする。

RE裏付け: 一致（定数のみ）— running cap `11r + 3` の端点 3 / 14 は `NormalMinSpeed` / `NormalMaxSpeed`、RunAfterTurn 17 は `RunAfterTurnSpeedMax`、ice 0.233 は 14 / `IceAccelFrame` 60 の既定値と一致（Appendix B-2）。14超での減速 7/60 も 14 / `StickOnBrakeFrame` 120 と一致し、`PlayerStateRunHakoniwa::exeRun` がこれらの定数を読む（§3.4）。式は §3.1.1 で [Game code 1.0.0]。— 元ソース: [LunaKit RE `re-batch2/player-physics/PlayerConst_table.tsv`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst_table.tsv)

#### 3.1.1 地上移動の毎frameの式（`PlayerActionGroundMoveControl`、1.0.0 code）

[Game code 1.0.0]（`PlayerStateRunHakoniwa::appear` / `exeRun`、`PlayerActionGroundMoveControl::updateNormalMove` / `calcAccelRate` / `calcInitBrakeOnCounter`、`PlayerActionFunction::accel` / `brake` / `isOppositeDir`（master Matching））

Run stateは開始時に地上移動の制御へ次の値を渡す（PlayerConst既定値。romfs BYMLの実値とは別）。

| 役割 | 定数 | 既定値 |
|---|---|---|
| 上限速度 Max | `NormalMaxSpeed` | 14 |
| 下限速度 Min（stickを少しでも倒したときの目標の下限） | `NormalMinSpeed` | 3 |
| 加速frame数 N | `NormalAccelFrame` | 40 |
| 上限超過時の減速frame数 | `StickOnBrakeFrame` | 120 |
| brakeの減速frame数 | `NormalBrakeFrame` | 10 |
| 地面へ押し付ける速さ | `GravityMove` | 7 |
| brake可能になる速さ | `NormalMaxSpeed × BrakeOnSpeedRate` | 14 × 0.5 = 7 |
| brake可能になるまでのframe数 | `BrakeOnCounterBorder` | 10 |

**毎frameの流れ**（`s` = 前frameの「地面に沿ったvelocity」の大きさ。0.1未満は0とみなす）:

```text
r      = |移動入力ベクトル|                          // stick長（カメラ基準で地面へ投影した入力）。calcMoveInputImpl で min(|stick|,1)（§25.1.1）
target = r · (Max + 坂の加算) + (1 − r) · Min         // 平地で 11r + 3（r=1で14）
if (入力あり && 入力が「旋回後Facing」から95°未満相当の通常状態 && velocityがFacingの前側):
    s = accel(s, target, accelRate(s))               // s < target のときだけ増やす（targetで止まる）
else:
    target = 0
brakeFrames = 下の表
if (s > target): s = max(target, s − Max / brakeFrames)
velocity = s · (移動方向) − GravityMove · 地面法線      // 毎frame作り直す
```

`accel(s, target, a)` は「`s > target` なら何もしない、そうでなければ `min(s + a, target)`」。したがって**上限を超えている速さは加速の処理では減らず、減速はすべて下の `brakeFrames` の処理で起きる**。

**減速の速さ**（`Max / brakeFrames`、Max = 14 のとき）:

| 状況 | brakeFrames | 1frameの減速 |
|---|---|---|
| stickを前側に倒したまま速さが目標を超えている（14超、またはstickを戻してtargetが下がった） | `StickOnBrakeFrame` 120 | **14/120 = 7/60 ≈ 0.1167** |
| stickがFacingから95°以上（`isOppositeDir`: `dot ≤ −sin5°`）で、velocityがFacingと逆側（90°超） | `NormalBrakeFrame` 10 | **1.4** |
| stickを離した／95°以上に倒した、かつ brake可能（下記） | 10 | 1.4（多くの場合 Brake stateへ移る。§3.11） |
| stickを離した／95°以上に倒した、かつ brake不可能 | **1** | **14**（その場で止まる） |
| stickはFacingから95°未満だが、velocityがFacingの後ろ側（90°超） | 1 | 14（目標0なので止まる） |
| 壁に向かって走っている（velocityと壁法線のなす角が100°超）でしゃがみhold なし | 1 | 目標まで即座に落とす（目標は `min(target, 14)`） |

**brake可能の判定**（brake-on counter）: 速さ（そのframeの加減速後）が 7 を超えているframeを数え、10で止める。7以下になったとき、counterが10未満なら0へ戻すが、**一度10に達したら7以下になっても10のまま**。Run開始時（着地等）には、速さが7以上で、velocityがFacingから95°未満なら最初から10になる。

TAS向けの帰結:
- stickを戻して目標速度（`11r+3`）を下げても、減速は 7/60 ずつ。急に止めたいときはstickを離すか逆へ入れる。
- 走り始めて「7超を10frame」経験する前にstickを離すと、Brakeせず**そのframeで速さを失う**（−14）。
- 14超（Jumpfire等で得た速さ）は、stickを前側に入れている限り 7/60 ずつ減る。

[Game code 1.0.0]（`PlayerStateRunHakoniwa` / `PlayerActionGroundMoveControl` のconstructor）地上移動の制御は作られた時点では全モードが無効で、持ち主のstateが有効にする。Runは4つとも有効にする（移動方向を旋回後のFacingにする、平均加速の式、velocityの追従、坂の加算）。

| モード（`updateNormalMove` 等での働き） | Run | 地上CT（`PlayerStateSpinCap`、step 15以降） |
|---|---|---|
| 移動方向 = 旋回後のFacing（無効なら stick の向きそのもの） | 有効 | 有効 |
| 平均加速の式（§3.2。無効なら一定の `Max / N`） | 有効 | **無効**（14/40 = 0.35 ずつ） |
| velocityの追従（§3.1.2。無効なら毎frame `s × 移動方向` に作り直す） | 有効 | **無効** |
| 坂の加算（下） | 有効 | 有効 |
| 旋回中の体の傾き（`calcTilt`） | 無効 | 有効 |

Runの旋回（§3.1.2の Round 系の値）は `updateNormalMove` が毎frame定数から設定するので、持ち主によらない。地上CTは追従を有効にしないので、古い向きの横成分は残らない（§12.3「hookの正体」）。
元ソース: [LunaKit Ghidra 1.0.0（`PlayerStateRunHakoniwa` のconstructor）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L14940-L15020) / [LunaKit Ghidra 1.0.0（`PlayerActionGroundMoveControl` のconstructor）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L7340-L7391) / [re100 `updateNormalMove` L1323–L1341（移動方向）・L1505–L1517（追従の有無）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L1323-L1517) / [re100 `calcAccelRate` L1957–L2009](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L1957-L2009) / [re100 `updateHillAffect` L1796–L1909](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L1796-L1909) / [bulk `PlayerStateSpinCap` のconstructor L78380–L78454](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L78380-L78454)

**坂の加算**（`updateHillAffect`）[Game code 1.0.0]（Runでこの設定が有効なことは上のconstructorの表）: 目標速度の `Max` に「坂の係数 `h`（−1〜1）× 定数」を足す。

- `h > 0`（下りへ進んでいる）: `+ h × HillAddSpeed` **15**。`h` の目標値は `(進行方向と下り方向の内積) × easeOut(坂の角度 / StandAngleMin 60°)`。
- `h ≤ 0`（上り・入力なし）: `+ |h| × HillSubSpeed` **0** → **上りで上限は下がらない**（Wikiの「flat/upward slopeでは `11r+3`」と一致）。
- `h` は目標値へ1frameずつ近づく: 増えるときは `1/HillAccelAddFrame`（1/60）ずつ、減るときは目標値に応じて1〜`HillAccelSubFrame` 100 frameかけて。上りから下りへ変わった瞬間は0へ戻してから増える。

例: 30°の下り坂をまっすぐ下ると `h` の目標は `easeOut(0.5)`。1frameに1/60ずつ増えるので、0から **42frame**（0.6875 × 60 = 41.25）で上限が最大 `14 + 15 × easeOut(0.5)` まで上がる。60frameかかるのは `h` の目標が1（60°以上）の時。
`easeOut(t) = 1.5t − 0.5t³`（[Game code 1.0.0] master `al::easeOut`、Matching）。30°の下り坂なら `easeOut(0.5)` = 0.6875 で、上限は最大 `14 + 15 × 0.6875` = **24.31**。— 元ソース: [master MathUtil.cpp L465–L467](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Math/MathUtil.cpp#L465-L467)

元ソース: [re100 `PlayerStateRunHakoniwa::appear` L8157–L8170（setupに渡す定数）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L8157-L8170) / [re100 `updateNormalMove` L1402–L1493（目標速度・加速・brake frameの選択）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L1402-L1493) / [re100 `updateNormalMove` L1503–L1640（velocityの組み立て）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L1503-L1640) / [re100 `calcInitBrakeOnCounter` L669–L715](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L669-L715) / [master PlayerActionFunction.cpp L7–45（`accel` / `brake` / `isOppositeDir`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerActionFunction.cpp#L7-L45) / [re100 `updateHillAffect` L1796–L1907](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L1796-L1907) / [re100 `updateNormalMove` L1415–L1441（坂の加算）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L1415-L1441)

RE裏付け: 一致（Wikiの `11r+3`、cap 14、14超で 7/60 減速、95°はFacing基準）。表の「velocityがFacingの前側」「brake可能」の細部はWiki記載なし。

#### Running中のrotation

現行WikiではFacing rotationもかなり定量化されている。

- angular speed capはforward velocity依存で概ね **6.5〜8.5°/fr**。
- `14〜16 u/fr`域ではWiki記載式が `22.5 - forwardVelocity`。
- stickがFacingから **0.5°以内**ならrotationなし。
- **0.5〜45°**差ではangular accelerationはcapの **1/20**。
- **45〜95°**差ではcapの **1/5**。
- 前frameと逆向きにstick angleを回した場合、まずそのstick-angle change量だけMarioのangular speedから差し引き、その後angular accelerationが適用される。
- Velocity AngleはFacingに少し遅れて追従する。両者の完全な関係式はWikiでもunknown。→ §3.1.2 [Game code推定]

> Wikiのangular-speed capの境界記述には値の並びが直感的でない箇所があるため、厳密なsimulator実装ではdecomp/codeも確認する。

走行中の加減速は §3.1.1、rotationとVelocity Angle追従は §3.1.2 で解決（[Game code 1.0.0]）。— 以前の状態の元ソース: [LunaKit RE `re-batch2/player-physics/README.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/README.md) 「未解決」

#### 3.1.2 Run中の旋回の設定値と式（1.0.0 code）

[Game code 1.0.0]（`PlayerActionGroundMoveControl::updateNormalMove` → `PlayerActionTurnControl::setup` / `update`）Runの旋回は空中・Crouch Walkと同じ `PlayerActionTurnControl`（式は§6.5）を、毎frame次の値で設定し直して使う。

| §6.5の名前 | Runの値 | 定数（既定値） |
|---|---|---|
| `Start` | 0.5° | `RoundMinDegree` 0.5 |
| `Fast` | 45° | `RoundFastDegree` 45 |
| `Limit` = `FastLimit`（同じ値） | `L(s)`（下） | `RoundLimitDegreeMin` 6.5 / `RoundLimitDegree` 8.5 |
| `AccelFrame` | 20 | `RoundAccelFrame` 20 |
| `AccelFrameFast` | 5 | `RoundAccelFrameFast` 5 |
| `BrakeFrame` | 20 | `RoundBrakeFrame` 20 |

角速度の上限 `L(s)` はそのframeの開始時の速さ `s`（地面に沿ったvelocityの大きさ、加減速の前）で決まる:

```text
t    = clamp((s − (DashBorderSpeed − DashBlendRange)) / (2 · DashBlendRange), 0, 1)   // (s − 14) / 2
L(s) = lerp(8.5, 6.5, t)
     = 8.5            (s ≤ 14)
     = 22.5 − s       (14 < s < 16)
     = 6.5            (s ≥ 16)
```

`DashBorderSpeed` 15・`DashBlendRange` 1。Wikiの `22.5 − forwardVelocity` はこの直線部分。

§6.5の式に当てはめると（`k = clamp(|入力|/0.8, 0.25, 1)`）:

| stickとFacingの差 `θ` | 角速度 `ω` の更新 |
|---|---|
| 0.5°未満 | `ω −= L/20`（0未満にしない） |
| 0.5°〜45° | `ω < k·L` なら `ω = min(ω + k·L/20, k·L)`、`ω ≥ k·L` なら `ω −= L/20` |
| 45°以上 | `ω = min(ω + L/5, L)`（`k` に依らない） |
| 95°以上でstickをほぼ回していない | 旋回しない。Brake / Pivot へ（§3.11、§6.1） |

その後、Facingをstick方向へ**最大 `ω` 度**回す（行き過ぎない）。

- Wikiの「1/20」「1/5」は `RoundAccelFrame` 20 / `RoundAccelFrameFast` 5。
- **0.5°未満でも回る**: `θ < 0.5°` の枝は `ω` を減らすだけで、Facingは残りの `θ`（0.5°未満）を `ω` の範囲で回り切る。Wikiの「0.5°以内ならrotationなし」とは、回り切った後に動かないという意味でだけ一致する。
- **上限付近の振動**: 0.5°〜45°の枝では `ω` が `k·L` に達した次のframeに `L/20` 減る（比較は `≥`、§6.5）。stickを0.5°〜45°の差で保つと `ω` は `8.5 → 8.075 → 8.5 → …`（`s ≤ 14`、k=1）と1frameごとに振れ、平均約8.29°/fr。45°以上の差では振れずに `L` で一定。
- **stickの倒し具合**: 0.5°〜45°では上限と加速が `k` 倍（stick長0.8以上で最大、最小0.25倍）。45°以上では `k` は効かない。
- 前frameと逆向きにstickを回したときの扱い（Wikiの「まずそのstick-angle change量だけ差し引く」）は§6.5の逆回しの規則と同じ: 回した角 `δ` が `max(0.5°, ω)` 未満なら `ω −= δ`、以上なら `ω = 0`。
- Ice（skate code）の旋回は別の値（§3.1.3）。強制Run中（ForceRun）は `RoundLimitDegreeForce` 4 などの別の値に替わる。

元ソース: [re100 `updateNormalMove` L1258–L1295（上限 `L(s)` と `setup`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L1258-L1295) / [re100 `PlayerActionTurnControl::update` L2538–L2677](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L2538-L2677) / [re100 `PlayerActionTurnControl::setup` L2237–L2255](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L2237-L2255)

RE裏付け: 一致（6.5〜8.5°/fr、`22.5 − v`、1/20、1/5、逆回しの差し引き）。差異: 0.5°未満の扱い（コードは残り角を回り切る）と、上限付近の振動・stick長 `k` はWiki記載なし。

**Velocity AngleのFacingへの追従** [Game code 1.0.0]（Runで有効なことは§3.1.1 のconstructorの表）: 旋回後のFacingを `F`、前frameのvelocityの向きを `u`、速さを `s` とすると、

```text
side  = normalize(u − (u·F) F)                         // F から見て u が残っている横方向
p     = |calcTurnPowerRate| = easeIn((ω − 0.5) / (L − 0.5))   // 旋回の強さ（0〜1）
q     = 前frameの q を p へ 15% 近づけた値（lerp 0.15）
keep  = lerp(0.3, 0.9, clamp(p − q_前, 0, 1))          // 旋回が急に強まったframeほど横成分を残す
v'    = F · max(Min 3, s·(F·u)) + keep · s · (u·side) · side
velocity方向 = normalize(v')、大きさは s
```

つまりvelocityは「Facing方向」へ向き直しつつ、古い向きの横成分を**通常30%**（旋回が急に強くなった瞬間は最大90%近く）残す。一定の `ω` で回り続けると、velocityはFacingより約 `0.3ω / 0.7 ≈ 0.43ω` 遅れる（`ω` = 8.5°/frで約3.6°）[推定: 小角近似]。Wikiの「Velocity AngleはFacingに少し遅れて追従」と整合する。

元ソース: [re100 `updateNormalMove` L1536–L1606](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L1536-L1606) / [re100 `calcTurnPowerRate` L2748–L2772](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L2748-L2772)

#### 3.1.3 Ice（skate code）の地上移動

[Game code 1.0.0]（`PlayerActionGroundMoveControl::update` → `updateSkateMove`）足元がskate codeの床なら、通常の `updateNormalMove` の代わりに `updateSkateMove` を使う。velocityを「Facing方向の成分」と「横成分」に分けて別々に扱う。

| 量（どの状況で使うかの対応は [Game code推定]） | 式（既定値） |
|---|---|
| 前方成分の加速 | `NormalMaxSpeed / IceAccelFrame` = 14/60 = **0.2333**。目標は `clamp(Facing·入力, 0, 1) × (14 + 坂の加算) + (1 − …) × 3` |
| 上限超過時の減速 | `14 / IceBrakeFrame 120` = **0.1167**（通常の 7/60 と同じ値） |
| 逆向きに速いときの減速 | `14 / IceBrakeFrameHigh 60` = 0.2333 |
| 壁に向かうときの減速 | `14 / IceBrakeFrameWall 15` = 0.9333 |
| 旋回 | `IceRoundMinDegree` 3° / `IceRoundFastDegree` 45° / `IceRoundLimitDegree` 25°/fr / 25°/fr / `IceRoundAccelFrame` 20 / `IceRoundAccelFrameFast` 1 / `IceRoundBrakeFrame` 30（§6.5の順） |

通常の床にあるBrake（1.4）の枝が無いのは、Wikiの「iceではbrakeしない」と一致する。横成分の扱い（どの条件でどの減速を使うか）の細部は [Game code推定]（`updateSkateMove` は430行あり、分岐の意味づけを全部は確かめていない）。

元ソース: [re100 `updateSkateMove` L736–L1166（定数の読み出し L807–L813・L974–L995）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L736-L1166)

RE裏付け: 一致（0.233、0.1167、brakeしない）。

### 3.2 Walking accelerationの厳密式

[User-supplied formula] / RE裏付け: 一致 [Game code 1.0.0]（下）

Marioがbrakeして逆方向へ入り始める場合を除き、walking accelerationは一定ではなく直前speed依存の非線形式として観測されている。

`a_t = 7/800 + (7/20) * sqrt(1/4 + v_(t-1)/7)`

- `v_(t-1)` = 直前frameのMario velocity。
- 例: `v=0 -> a≈0.18375`、`v=7 -> a≈0.400062`、`v=14 -> a≈0.53375`。
- TASで毎回式を手計算する必要は薄いが、physics simulator / brute force / exact walking setupには重要。

[Game code 1.0.0]（`PlayerActionGroundMoveControl::calcAccelRate`）この式はゲームの「平均加速」モードの加速度そのもの。速さ `v` が上限 `Max` 未満のとき:

```text
a0 = (Max / N) · RunAccelAverageScale          // 初速0での加速度
k  = 2 · (Max − a0 · N) / N²                   // 加速度の増え方
a(v) = k + sqrt(a0² + 2·k·v)
```

Runの値（`Max` = `NormalMaxSpeed` 14、`N` = `NormalAccelFrame` 40、`RunAccelAverageScale` 0.5）を入れると `a0 = 0.175 = 7/40`、`k = 7/800` で、

`a(v) = 7/800 + sqrt(0.030625 + 0.0175·v) = 7/800 + (7/20)·sqrt(1/4 + v/7)`

となり、上の式と**完全に一致**する。時間に対して加速度が一定の割合で増える（速さが時間の2次式になる）設計で、静止から**ちょうど40frameで14**に達する（数値計算: 0.1837, 0.3765, 0.5781, … 13.7538, 14）。`v ≥ Max` では `Max / N` = 0.35 だが、そのときは加速しない（§3.1.1）。

- 加速度は**stickの倒し具合 `r` に依存しない**（`r` は目標速度 `11r+3` だけに効く）。半倒しでも同じ曲線で速くなり、目標で止まる。
- 「Brake後に逆方向へ入り始める場合を除き」の例外は RunAfterTurn（§3.11）で、そこでは `Max` = Brake開始時の速さを14〜17に収めた値、`N` = `RunAfterTurnFrame` 30 で同じ式を使う（step 0〜30の31frameの間）。例: Turn後の速さ7から14まで **12frame**。

元ソース: [re100 `calcAccelRate` L1957–L2007](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L1957-L2007) / [re100 `exeRun` L8521–L8543（RunAfterTurn中の設定）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L8521-L8543)

RE裏付け: 一致（式・係数とも。Runがこのモードを使うことは [Game code 1.0.0]、§3.1.1 のconstructorの表）。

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

[Game code 1.0.0]（master `PlayerStateSquat::exeBrake` の最初のframe、Matching）

```cpp
vPlane = velocityの地面平行成分;  front = Facingを地面へ投影;
d = dot(front, vPlane);
if (d < 0 && !ice) { vPlane -= front * d; d = 0; }       // 後ろ向き成分だけ消す（横成分は残す）
h = |vPlane|;
if (h <= NormalMaxSpeed /*14*/ && d > 0) {
    h2 = 1.2 * h;                                         // SquatAccelRate
    if (h2 <= 3.5) h2 = 0;                                // SquatBrakeEndSpeed
    vPlane = normalize(vPlane) * h2;                      // 横成分も含めて全体を1.2倍
}
```

この後、同じframeから Crouch Slide の減衰（下の案C2）がかかる。

- +20%は「前向き成分が正」のときだけで、**横成分も含めた地面平行velocity全体**に掛かる（Wikiの「全velocityがFacing方向なら1.14」は特別な場合）。
- 後ろ向き成分は通常地面では消えるが、**ice（skate床）では消えない**。QT RollでFacingとVelocityを90°より大きく離せるのはiceだけ [Game code 1.0.0]。通常地面で最大gainが約90°になるのは、90°を超えた分の後ろ向き成分がここで消えるため。
- 1.2倍しても3.5以下（元の速さ ≤ 約2.92）なら速度0。

元ソース: [master PlayerStateSquat.cpp L98–135](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateSquat.cpp#L98-L135)

RE裏付け: 一致（≤14で+20%、後ろ向き成分を失う）。差異: iceでは後ろ向き成分を失わない。

[Game code 1.0.0]（`PlayerStateSquat::isEnableLongJump`）Crouch中のJump入力は、**3Dで、Squat内部stateが`Brake`（crouch slide中）、かつ前方向velocity成分 > 0** ならLong Jump、そうでなければBackflip。2D modelでは2D用crouch jump。`Brake`を抜けて`Wait`/`Walk`へ移った後はBackflipになる。

**Crouch Walk (`Walk`)**

- fixed speed **3.5 u/fr**。
- angular accel **3°/fr²**、angular speed cap **30°/fr**。
- Velocity AngleはFacingへ一致。

RE裏付け: 一致（[Game code 1.0.0] master `PlayerStateSquat::exeWalk`（Matching）+ PlayerConst既定値）— 角加速度 3°/fr² = `SquatWalkTurnSpeed 30 / SquatWalkTurnFrame 10`、上限30°/fr = `SquatWalkTurnSpeed`、速さ3.5 = `SquatWalkSpeed`（stick長に依らない）。stick長0.8未満では加速・上限が比例して下がる（最小0.25倍）[Game code 1.0.0]（作業ブランチ PlayerActionTurnControl の読みを1.0.0 decompileで確認）。
差異: 「Velocity AngleはFacingへ一致」には例外がある。入力がFacingから95°超で、Walkに入った最初のframe、またはstickをほぼ動かしていない間は、**velocityは入力方向へ即座に向き、Facingだけが回る**（§6.5）[Game code 1.0.0]（作業ブランチの読み。1.0.0の `PlayerActionTurnControl::update`（all L2276–L2692）で `k = clamp(|入力|/0.8, 0.25, 1)` と「95°超 + `δ̄ ≤ 1` でvelocityが入力方向へ即座に向く」を確認済み、§6.5「1.0.0 decompileとの照合」）。— 元ソース: [master PlayerStateSquat.cpp L190–240](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateSquat.cpp#L190-L240)

**Uncrouch (`StandUp`)**

- horizontal velocityを即0。
- neutralなら14f、direction stickありなら1f後にwalkingへ移れる。

[Game code 1.0.0]（master `PlayerStateSquat::exeStandUp` / `exeBrake` / `exeWalk`、Matching）

- Crouch buttonを離すと（`StartSquat` 判定が不成立 かつ 立てる）`StandUp` へ移り、その最初のframeに水平velocityを0にする。
- `StandUp` は **Run開始の判定（stick入力）が成立したframe** か **`SquatEnd` animationの終わり** で終わる。stickありで1f、neutralで14fになるのはこのため。14fはanimationの長さでcodeの定数ではない [Game code推定]。
- `StandUp` 中に立てなくなった（天井など）ら Crouch Slide に戻る。
- Crouch Walk中に離した場合、decompが「BUG: missing return」と注記しているとおり処理が続き、**stickがneutralならCrouch Waitへ上書きされ**、次のframeに改めて `StandUp` へ移る。neutralでCrouch Walkから立つと1frame遅れる。

元ソース: [master PlayerStateSquat.cpp L190–258](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateSquat.cpp#L190-L258)

RE裏付け: 一致（即0、stickで1f）。14fは `SquatEnd` animationの長さと推定 [Game code推定]。 → [romfs 1.3.0] `SquatEnd` は **13frame**（`ObjectData/PlayerAnimation.szs` 内 `PlayerAnimation.bfres` のskeletal animationのframe数）で、step 0〜13 の14fと一致。

**Ice**

- forward/back decay **1.5%/fr**、sideways decay **2.5%/fr**。
- sideways accel **0.1 u/fr²**。
- sideways cap=forwardの半分はhardではなくsoft cap。

Movement Dataの単純な「Crouching cap 3.5 / 5% decay」はscalar summaryであり、**QT Roll等では上記のforward/sideways別処理を使う**。

[Game code 1.0.0]（master `PlayerStateSquat::exeBrake`、Matching）Crouch Slide（`Brake`）は毎frame `rs::moveInertiaSlide`（iceは `moveInertiaSlideOnSkate`）に次の値を渡す。

| 引数 | 通常 | ice |
|---|---:|---:|
| 前方向の減衰率 | `SquatBrakeRate` 0.95 | `SquatBrakeRateOnSkate` 0.985 |
| 横加速 | `SquatBrakeSideAccel` 0.25 | `SquatBrakeSideAccelOnSkate` 0.1 |
| 横の減衰率 | `SquatBrakeSideRate` 0.93 | `SquatBrakeSideRateOnSkate` 0.975 |
| 横の上限（前に対する比） | `SquatBrakeSideMaxSpeedRate` 0.5 | 同じ |
| 重力（接地 / 空中） | `Gravity` 3 / `GravityAir` 1.5 | 同じ |

戻り値の速さが **3.5以下**（`<=`）になったframeに水平velocityを0にしてCrouch Waitへ移る。姿勢のupは地面法線へ毎frame15%寄る（`SlerpQuatRate` 0.15、最大45°）。

Wikiの数値はすべてこの表と一致する。月面は `GravityAir` が1なので、空中のCrouch Slide（crouch coyote）の重力は1になる [Game code 1.0.0]（下の `moveInertiaSlide` で空中は `GravityAir` を使う）。

[Game code 1.0.0]（`rs::moveInertiaSlide` / `moveInertiaSlideOnSkate` の Ghidra decompile + master `PlayerActionVelocityControl`（Matching））

```cpp
// 速度を Facing基準の3成分に分ける
up    = 接地中は面の法線、空中は真上;
front = Facing を up に合わせて組み替えた向き;   side = cross(up, front);
vF = 速度のfront成分;  vS = 速度のside成分;  vU = 残り;
if (接地) {                     // rs::isOnGround
    vF, vS, vU を面へ射影;       // 面の法線方向を捨てる
    vF *= 前の減衰率;            // 0.95（ice 0.985）
}                                // 空中では前の減衰をしない
maxSide = 0.5 * |vF|;                               // 減衰後のvFに対する比
// ice: maxSide = max(0.975 * |vS|, 0.5 * |vF|)     // 今の横速度×横の減衰率より下へは切らない
p = calcStickPow(dot(stick, side));                 // sign·clamp((|x| − 0.1) / 0.9, 0, 1)
if (|p| < 0.01) vS *= 横の減衰率;                   // 0.93（ice 0.975）。上限なし
else { vS += side * p * 横加速;  vS = limitLength(vS, maxSide); }   // 0.25（ice 0.1）。減衰しない
vU += 下向き * (接地 ? Gravity 3 : GravityAir 1.5);   // 空中は落下上限35
```

- **coyote中に前の減衰が止まる理由**: 前方向の減衰（`calcFrontBrake`）は接地のframeだけで呼ばれる。地面を離れたframeからは前方向の速度が減らない。横方向の処理は接地と無関係なので、coyote中も7%減衰（neutral）が続く。Wikiと一致。
- **hard cap**（通常床）: stickの横成分があると、横速度を毎frame `0.5 × 前の速さ` で切る。前の速さが減れば横もすぐ下がる。
- **soft cap**（ice）: 上限が `max(0.975 × 今の横速度, 0.5 × 前の速さ)` なので、上限を超えていても1frameに2.5%ずつしか下がらない。
- **neutralの範囲**: 判定はstickの**横方向の成分**（Facingに垂直な成分）で、0.1のdead zoneがあり、成分が約0.11未満ならneutral扱い（減衰あり・上限なし）。stickをFacingの真前・真後ろへ倒すのもneutralと同じ。
- **stickを横へ入れている間は横の減衰が無い**: 7%（ice 2.5%）減衰はneutralのときだけ。横へ入れると減衰の代わりに加速0.25・前の半分の上限がかかる。
- 空中の重力は `GravityAir`（月面1）、接地中の押し付けは `Gravity` 3 で、Wikiの「gravity 1.5、ground上ではinto-ground 3、−7から −8.5」と一致（空中では `vU` に足していくので、Running coyoteの −7 から入ると −8.5）。
- [Game code 1.0.0]（`rs::isOnGround`）接地は「前frameの衝突で床に当たっている（`isCollidedGround`）かつ、正規化した速度と床の法線の内積が 0 以下（±0.001 は0扱い）」。床から離れる向きにわずかでも動いていれば非接地。

  ```cpp
  isOnGround = isCollidedGround && (dot(normalize(velocity), groundNormal) <= 0 || isNearZero(…, 0.001));
  ```

  - [Game code 1.0.0] Squat stateでJump（先行入力）が成立しても、**立ち上がれない（天井が低い、`mJudgeEnableStandUp` 不成立）ならJumpもLJもBackflipも出ない**（判定はそのframeは何もせず終わる）。立ち上がれるとき、`PlayerStateSquat::isEnableLongJump` ならLJ、そうでなければBackflip。
  - 元ソース: [bulk `rs::isOnGround` L109970–L110006](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L109970-L110006) / [bulk `rs::isCollidedGround` L107717–L107730](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L107717-L107730) / [bulk `PlayerActorHakoniwa::exeSquat` L33594–L33752](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L33594-L33752)

元ソース: [re100_all.c `rs::moveInertiaSlide` / `moveInertiaSlideOnSkate`（L11134–11287）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L11134-L11287) / [master PlayerActionVelocityControl.cpp L10–76](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerActionVelocityControl.cpp#L10-L76) / [master PlayerActionFunction.cpp L57–60（`calcStickPow`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerActionFunction.cpp#L57-L60)

RE裏付け: 一致（coyote中は前の減衰なし・横は減衰、neutralで横の上限なし、non-neutralでhard cap、iceはsoft cap）。補足: 「sideways 7%/fr decay」はneutral（横成分 < 約0.11）のときだけで、stickを横へ入れている間は減衰しない。

元ソース: [master PlayerStateSquat.cpp L137–167](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateSquat.cpp#L137-L167) / [master PlayerConst.cpp L377–386](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L377-L386)

元ソース: [LunaKit RE `re-batch2/player-physics/states.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/states.md) §2.1（Squat の判定順、`isEnableLongJump`） / [LunaKit RE `re-batch2/player-physics/rocket-flower-continuous-triple-jump.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/rocket-flower-continuous-triple-jump.md) §3.3（Squat経由でchainがclearされる）

**Crouchが1f後に始まり、Rollまで最低1f Crouch減衰を受ける理由** [Game code 1.0.0]（LunaKit RE の exe呼び出し列 + master `PlayerStateSquat`）Run / Wait のexeは、まず自分のstate処理（移動）を実行し、その後に「Crouch button hold → Squat」を判定して次のstateを決める。Squatの処理（案C1・C2）が始まるのは次のframeから。Squatのexeも、Crouch Slideの処理（その frame の減衰）を先に実行してから「Roll開始（Y/X または振り）」を判定するので、RollはSquat stateに入ったframeの終わりが最速で、それまでに必ず1回Crouchの開始処理と減衰を受ける。

元ソース: [LunaKit RE `exe_flows.md` L98–116（exeRun / exeSquat）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/exe_flows.md#L98-L116)

### 3.4 Running Coyote

[Wiki/VCで確認したworking model]

- Runningからledgeを出た後、代表的に **6f** のcoyote。
- Running coyote中のverticalは **-7 u/fr一定**としてVCで扱われる。
- speedが14超ならcoyote中にもrunning decelが関係する。
- VC表示では最初のcoyote frameが元speedを保つため、`n` frame表示に対してdecay適用回数が`n-1`になる形に注意。

Runのcoyote中は縦速度が −7 u/fr で一定になり、Waitでは −3 u/fr になる（§3.7）。

**ゲームコードとの照合**

| 数値 | 根拠 | 確度 |
|---|---|---|
| **6f** | [Game code 1.0.0] `PlayerJudgeSpeedCheckFall`（master Matching）は、走れる角度の地面に当たっていないframeを数え（上限5）、5回目にFallにする。Runはstateの最初のframeにこのcounterを0に戻し、毎frame移動の後に判定する（§3.5）。地面を離れたframe（まだ接地として処理される）＋ その後の5frame で、Runの物理が6frame続く | 判定・frame境界ともコードで確定 [Game code 1.0.0]（actorの判定順、§3.5） |
| 縦 **−7 u/fr 一定** | [Game code 1.0.0] `updateNormalMove` は毎frame `velocity = s · 移動方向 − GravityMove · 法線` を作り直す。法線は `rs::calcGroundNormalOrGravityDir`（接地中は地面法線、接地していなければ −gravity = 真上）なので、地面を離れたframe以降は縦成分がちょうど −7（`GravityMove`）。重力は積み重ならない（以前の照合: `exeRun` が `GravityMove` を読むこと、decomp済みの地上の移動 `PlayerStateGroundSpin` 等が同じ形であること） | 確定（地面を離れたframeに下方向へraycastして法線を補間する設定がRunで無効であることは [Game code推定]） |
| 14超で **7/60** 減速 | [Game code 1.0.0] stickを前側に入れたまま速さが目標を超えると `s −= NormalMaxSpeed / StickOnBrakeFrame` = 14/120 = **0.116667 = 7/60**（§3.1.1）。同じ「14 ÷ frame数」の形で、Brakingの 1.4 u/fr²（= 14 ÷ `NormalBrakeFrame` 10、§3.11）と ice の加速 0.233（= 14 ÷ `IceAccelFrame` 60、§3.1.3）も出る | 確定 |
| 減速が `n−1` 回 | 地面を離れたframeは通常の地上frameとして処理される、という数え方と整合 | [推定] |

[Game code 1.0.0] coyote中も `updateNormalMove` の加減速はそのまま働く（14未満なら§3.2の式で加速、14超なら7/60で減速、stickを離せばbrake）。また、前frameの法線から今frameの法線へvelocityを移すとき（`al::alongVectorNormalH`、§15.2）は**面に沿った速さの大きさを保ったまま向きだけ回す**ので、下り坂を走ったまま縁から出ても、水平の速さは坂に沿った速さ `s` のまま（`s·cosθ` に減らない）。

元ソース: [re100 `updateNormalAndSnap` L1647–L1729](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L1647-L1729) / [re100 `rs::calcGroundNormalOrGravityDir` L10571–L10602](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L10571-L10602) / [re100 `updateNormalMove` L1503–L1534](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L1503-L1534) / [re100 `al::alongVectorNormalH` L11588–L11677](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L11588-L11677)

7/60 は [Wiki]（§3.1）にも書かれており、VCだけが根拠ではない。−7 と 7/60 の式は [Game code 1.0.0] で確定（§3.1.1）。6f の数え方と `n−1` 回は Run の範囲外（`PlayerJudgeSpeedCheckFall` 側）で、従来どおり。

元ソース: [master PlayerJudgeSpeedCheckFall.cpp L19–30](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeSpeedCheckFall.cpp#L19-L30) / [LunaKit RE `state_const_usage.tsv`（`PlayerStateRunHakoniwa::exeRun` が読む定数）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/state_const_usage.tsv) / [master PlayerStateGroundSpin.cpp L33–66](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateGroundSpin.cpp#L33-L66) / [master PlayerConst.cpp（`NormalMaxSpeed`・`StickOnBrakeFrame`・`NormalBrakeFrame`・`GravityMove`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp)

captureの落下猶予（足場から出て何frame地上stateのままか）は §8.11.2。

VCとの関係: この節の −7 定速・7/60 減速・n−1 回の数え方はVCの実装（[CoyoteTime.java L20–49](https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/CoyoteTime.java#L20-L49)）由来で、VCとの一致はコードの裏付けにならない（コードとの照合は上の表）。

### 3.5 Crouch Coyote / Long Jump前の猶予

TASではRunning CoyoteとCrouchingを組み合わせ、Long Jump直前のledge外滞在を伸ばせる。VCでの既知modelでは **Running最大5f + Crouch 1〜4f** の組み合わせで、LJ前に実質最大約9fのsetupを取れるケースがある。通常Running coyoteの6f表記とはaction開始frameの数え方が異なるため、最終scriptはVC/gameで確認する。

[Game code 1.0.0]（master `PlayerJudgeSpeedCheckFall`、Matching + LunaKit RE の exe呼び出し列）地上stateから落下へ移る判定は次のcounterだけで決まる。

```cpp
update: if (走れる角度の地面に衝突していない) counter = min(counter + 1, 5); else counter = 0;
judge : counter > 4 && 水面走りでない;      // 5frame連続で地面なし → Fall
```

- Run / Wait / Squat はそれぞれ**stateの最初のframeでこのcounterを0に戻し**、毎frame state処理（移動）の後にこの判定をする。
- したがって地面を離れてから、そのstateのままでいられるのは4 frame、5 frame目はそのstateの移動処理を実行した後にFallへ移る（5 frame分はそのstateの物理）。
- RunからSquatへ移るとcounterが0に戻るので、Squatでさらに延ばせる。ただしRunの5 frame目はFall判定がSquat判定より先なので、Squatへ移るにはRunの4 frame目までにCrouchを入れる必要がある。Squatでは Fall の判定が LJ より先なので、**LJを決められるのはSquatの4frame目まで**（[Game code 1.0.0]、下。Run 4 + Squat 4、最後の接地frameを含めて約9f。Discord/VCの「実質最大約9f」と一致する）。
- 「走れる角度」は速度で60〜70°（§2.7）。それより急な面の上は地面なしとして数える。
- **coyote中はRollを始められない** [Game code 1.0.0]: Roll開始の判定（`PlayerJudgeStartRolling::isEnableTriggerRolling`）は `rs::isCollidedGround`（直前の衝突で地面に当たったか）を要求する。coyoteは「地面に当たっていないframeを数えている間、Run / Squatのままでいる」状態なので、この条件が偽になり、Crouch hold + Y/Xを入れてもRollにならない。RunはRollへ直接移らず、Roll開始の判定を呼ぶのはSquat・Slope・GP着地（HipDrop / Wait）のexeである。したがって**Run→Squatのcrouch coyoteでもRollは出ない**。Intral・Xiivlerの「coyote中にrollできない」と一致。

RE裏付け: 一致。TurnPointの減速を2回受ける件は §13.4。

[Game code 1.0.0]（`PlayerActorHakoniwa::exeRun` / `exeSquat` / `exeWait`）actorは毎frame「stateのexe（移動）→ 遷移の判定」の順で処理し、判定の順番がRunとSquatで違う。

| actorのnerve | 遷移の判定順（関係するものだけ） |
|---|---|
| Run | ledge grab → 強制slope・強制Roll・砂・立てない→Squat・pole・天井 → CT → **Sideflip / Jump** → **Fall（`SpeedCheckFall`）** → **Squat** → 水 → … |
| Squat | **Fall（`SpeedCheckFall`）** → 強制slope・強制Roll・砂・pole・天井 → Roll → **Jump（立てるならLJかBackflip）** → 水 → … |
| Wait | ledge grab → **Fall** → 強制slope… → 立てない→Squat → pole・天井 → （着地硬直が解けていれば）CT → **Run** → **Jump** → Squat → 水 |

衝突の結果は前frameの移動のもの（§2.6）。足場の上で最後に接地として処理されたframeを N とすると、`SpeedCheckFall` のcounterは N+1 から1ずつ増え、5になったframeでFallが成立する。

- **Run**: N+1〜N+5 の5frameはRunの物理（−7・7/60減速）で動き、Fallへ移るのは N+5 の判定。**Jumpの判定はFallより前**なので、**N+5 でもJump（Sideflip含む）できる**。Squatの判定はFallより後なので、Squatへ移れるのは N+4 まで。
- **Squat**: 最初のframeにcounterを0に戻す。Run の N+k（k ≤ 4）でSquatを決めると、Squatは N+k+1 から始まり、N+k+1〜N+k+4 の4frameはSquatのまま。N+k+5 では**Fallの判定がLJより前**なので、そのframeはLJ入力よりFallが優先される。LJ（Jump）を決められるのは N+k+1〜N+k+4。
- したがって**LJを決められる最後のframeは N+8**（Run 4frame → Squat 4frame）。LJの初速がどのframeの移動から入るかは §2.6 の数え方に従う。地面を離れてから「地上stateのまま」でいられるのは最大8frameで、Discord/VCの「実質最大約9f」は最後の接地frame N を含めた数え方と合う。
- Run から直接Jumpするなら N+5 まで（Runの物理5frame）。Squatを挟むとRunのcoyoteは4frameまでしか使えない。
- **CTは Wait では着地硬直（`isEnableCancelAction`）が解けてから**、Run ではJumpより前に判定される（同じframeにCTとJumpを入れるとCT）。
- **Waitの順序の注意**: Waitでは **Run開始（stick）がJumpより先**に判定される。静止からstickとJumpを同じframeに入れると、そのframeはRunへ移るだけで、Jumpは先行入力のまま次frame以降のRunで出る。

元ソース: [bulk `PlayerActorHakoniwa::exeRun` L33855–L34140](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L33855-L34140) / [bulk `exeSquat` L33594–L33752](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L33594-L33752) / [bulk `exeWait` L33322–L33532](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L33322-L33532) / [master PlayerJudgeSpeedCheckFall.cpp L19–30](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeSpeedCheckFall.cpp#L19-L30)

RE裏付け: 一致（Running coyote 6f = N と N+1〜N+5、Run 4 + Squat 4 の「約9f」）。Wiki・VCに無い点: Runでは5frame目もJumpできるがSquatへは移れない、Squatでは4frame目までしかLJできない、Waitはstickが先。

元ソース: [master PlayerJudgeSpeedCheckFall.cpp L19–30](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeSpeedCheckFall.cpp#L19-L30) / [LunaKit RE `exe_flows.md` L98–121（exeRun / exeSquat / exeWait の最初のframeの `resetJudge(SpeedCheckFall)`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/exe_flows.md#L98-L121)

元ソース: [master PlayerJudgeStartRolling.cpp L17–21](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeStartRolling.cpp#L17-L21) / [LunaKit RE `collision.md` §2（`rs::isCollidedGround` = 地面のめり込み量 ≥ 0）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/collision.md) / [LunaKit RE `exe_flows.md` L98–121（exeRun に StartRolling 判定が無く、exeSquat にある）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/exe_flows.md#L98-L121)

### 3.6 Moonwalk Coyote（VC上の別state）

[VC実装確認 / game実行条件は§3.6.2・§3.6.3で確認済み]

VCのCoyote Timeには `Running` と別に `Moonwalk` がある。

- horizontal acceleration / vectoringなし。
- horizontal speed保持。
- gravity **3 u/fr²**。
- Y変化例: f1 -3, f2 -9, f3 -18, f4 -30, f5 -45。
- 最大5fとして実装。
- generated inputは最初1f neutral、その後full radiusでinitial angle方向。

専用Wiki説明は十分ではない。実行条件と再生入力は§3.6.2、接地限界の式は§3.6.3、踏み切り位置の調整方法は§29.18を見る。

#### 3.6.1 Moonwalk時のledge geometryとMario rotation

[Discord観測 / Xiivler 2026-01-09]

Moonwalkでledgeからどこまでfeet centerを外へ出せるかは、horizontal speedだけでなく**Mario model / collisionのrotation**に依存する。XiivlerのDesmos検証では:

- rotation **60° / 180° / 300°**が最もdistanceを取りやすく、feet centerを約 **30u ledge外**まで置けた。
- **0° / 120° / 240°**が最も不利。
- backwards moonwalkでもexact backward Facingからずれるとdistanceを失う。

これはMoonwalkの加速度式というより、**足元collision geometryの向き依存**として扱う。特定ledge形状に対するgraphなので、30uを全ledgeの固定値にはしない。

[Game code推定] 有利・不利の角度がどちらも120°おきなのは、足元の当たり判定が120°おきの3本の矢印（§20.9、KaronWingのcaptureと同じ配置）なら説明できる。

[Game code 1.0.0]（`PlayerColliderHakoniwa::init`、寸法の全体は §20.9）Marioの通常の形の組の足元には**矢印が3本**あり（1本は `LegFront`）、**Facingの前方から120°おき**、中心から水平に**30**離れた位置に、足元の40上から真下へ60（足元の20下まで）伸びる。KaronWingのcapture（半径40）と同じ配置で、半径だけ違う。したがって足元の当たりは**Facingに対して120°周期**で同じ形になる。有利な 60°/180°/300° は**矢印の1本が縁を向く**向きで30u届き、不利な 0°/120°/240° は**矢印と矢印の間が縁を向く**向きで `30·cos60°` = 15uになる。真後ろ（180°）で30.0uになることは§3.6.3で1 ULPまで確認した [Game code 1.0.0 + 実測 1.0.0]。

元ソース: [bulk `PlayerColliderHakoniwa::init` L43680–L43847](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L43680-L43847) / [bulk 矢印を作る無名関数 L43848–L43898](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L43848-L43898)

#### 3.6.2 Spinpound RC からの Moonwalk TJ

[実測 1.0.0] yuzu + LunaKit、改造 BikeSteelExStage、scenario 1。X = −41642、床 Y = 10000、Z = −15867.742 から +X へ。Xiivler の VC テンプレートの助走を Spinpound RC に替え、AB の初期入力角と ledge 角をともに 0°、vector direction を −1、rotation strength を 215、frames_y を 15 に設定した。f54 に ZL＋Y＋m-u、f55 に A で SpinCap、f63 に A で Single Jump。1段目の A の後は 22f、2段目の A の後は 31f を設定した。

**3段目の直前は後ろ向き**。f86〜88 に AB 270°（強さ 0.11）→ 0°（全倒し）→ 90°（強さ 0.11）と入力すると、Facing が 209.10° から 281.60° に回る。f89 に 2 段目の A を押す時点で旋回は終わっている。Double Jump の間も速度方向は 90°、Facing との差は 168.40°。その後は stick を neutral に保ち、f126 に B を押す。

| frame | state | X | 床からの Y | vY | 水平速度 |
|---|---|---:|---:|---:|---:|
| 121 | Jump | −39968.625 | 0 | −22.5 | 24 |
| 122〜125 | Wait | −39944.625 → −39872.625 | −3 → −30 | −3 → −12 | 24 |
| 126 | Jump | −39848.625 | −45 | −15 | 24 |
| 127 | Jump | −39824.625 | −20 | 25 | 24 |

RE裏付け: 一致（§3.7 の水平速度保持と重力 3、§4.5.1 の Backwards TJ）。5f 目に Jump に切り替わり、次の frame に vY 25 が出る。開始 X を −41641 にすると f121 で床を通り過ぎ、TJ は出なかった。rotation strength 210 では 2 段目の A 後を 32f にして開始 X −41663 で成功、−41662 で落下。220 では 31f、−41646 で成功、−41645 で落下し、成功時の Facing は 277.42°、水平速度は 23.9904。これらは 1u 刻みで隣り合う入力例。助走中の変位と着地時刻も変わるので、開始 X の差をそのまま足元判定の差には換算できない。

元ソース: [VC の Moonwalk triple テンプレート](https://github.com/xiivler/vector-calculator/blob/78e789015dc600816908d6b8a64ff3ef64fd062c/Templates/moonwalk-triple.tsv)、[＋X の再生入力](research/moonwalk/moonX.tsv)、[3設定の成功・落下比較](research/moonwalk/bike-x.csv)

#### 3.6.3 Moonwalk接地限界の理論式（足矢印・30u掃引・前後比較・TJ後Vectoring）

[Game code 1.0.0]（§20.9 の足矢印 3 本・刻み幅 30、`PlayerCollider::moveCollide`）+ [実測 1.0.0]（yuzu + LunaKit、改造 BikeSteelExStage、scenario 1、+X 方向、1 ULP = `1/256 u` 精度）。

**接地限界と踏み切り上限の式**: 直線の縁（実効端 $X_{\text{edge,eff}}$）から進行方向へ飛び出しつつ最終接地 frame に着地判定を取る条件は、3 本の足矢印（中心から半径 30・120° おき、1 本は `LegFront`）と、1 刻み 30u の掃引（`SpherePoseInterpolator`）の 2 つで決まる。

```text
X_land_max = X_edge_eff + 30 * cos(alpha) + delta_x_rem
X_TJ_max   = X_land_max + 5 * vH                            // 5f Moonwalk（水平減速なし）後

alpha = min_{k in {0,1,2}} |(Facing + 120°*k) - (Dir + 180°)|   // 進行逆方向へ最も伸びる矢印との角差 (0°..60°)
delta_x_rem = vH * (1 - 30 / sqrt(vH^2 + vY^2))                 // 条件: sqrt(vH^2 + vY^2) > 30 かつ第1刻みで床に食い込むこと
```

- **30u 掃引の残りボーナス（$\Delta x_{\text{rem}}$）の成立条件**: 最終接地 frame の移動距離 $\sqrt{v_H^2 + v_Y^2}$ が 30 を超えると 2 刻みに分かれる。第 1 刻み終了時の足元高度 $Y_{\text{step1}} = Y_{\text{prev}} - |v_Y| \cdot \frac{30}{\sqrt{v_H^2 + v_Y^2}}$ が床面 $Y_{\text{floor}}$ より下（押し上げ量 `当たりの深さ − 余裕 20 > 0`）に入れば第 1 刻みで接地して床面へ押し戻され、残りの水平移動 $\Delta x_{\text{rem}}$ だけ崖の外へ進んだ状態で接地扱いになる。逆に $Y_{\text{step1}} > Y_{\text{floor}}$ の場合（例: 平地 Double Jump 2f 延長の $Y_{\text{prev}} - Y_{\text{floor}} = 21, v_Y = -22.5 \Rightarrow Y_{\text{step1}} - Y_{\text{floor}} = +0.48$）は第 1 刻みで押し上げが起きず第 2 刻み（終点）で判定されるため、$\Delta x_{\text{rem}} = 0$ に落ちる。
- **前向き TJ vs 後ろ向き TJ の理論差**:
  - **前向き TJ**（$|\text{Facing} - \text{Dir}| \le 45^\circ$、§4.5.1）は 120° 対称性から $\alpha \ge 15^\circ$ が下限となり、最良は $\text{Facing} = \text{Dir} \pm 45^\circ$ の $30 \cos 15^\circ \approx \mathbf{28.9778\text{ u}}$（真正面 $0^\circ$ は $\alpha = 60^\circ$ で $15.0\text{ u}$ と最悪）。また Moonwalk 中の WallCatch 回避に進行方向入力を要する。
  - **後ろ向き TJ**（$|\text{Facing} - \text{Dir}| \ge 135^\circ$）は真後ろ（$\text{Facing} = \text{Dir} + 180^\circ$）で `LegFront` が $\alpha = 0^\circ$ に一致し **30.0000 u** を取れる。stick neutral で WallCatch を回避でき、TJ 成立角の余裕も 45° ある。
  - したがって同速度・同着地 $v_Y$ における**純粋な幾何学理論差は $30(1 - \cos 15^\circ) \approx \mathbf{1.0222\text{ u}}$**。加えて低速時（$v_H < 14 / \cos 45^\circ \approx 19.80\text{ u/fr}$）は前向き 45° だと $|mVelocityFront| = v_H \cos 45^\circ$ が 14（TJ 初速 25 上限）や 13.86（TJ 成立閾値、§4.3・§4.5.1）を割るが、後ろ向き真後ろは $|mVelocityFront| = v_H$ を満額使える。
- **着地 $v_Y$（Double Jump の A/B hold 延長・落差）による $\Delta x_{\text{rem}}$ の増加**:
  - 平地 Double Jump（$v_H = 24$）では、1f 押し（$v_Y = -22.5, Y_{\text{prev}} = Y_{\text{floor}}$）で $\Delta x_{\text{rem}} = \mathbf{2.1139\text{ u}}$、最大 10f 延長（$v_Y = -33.0, Y_{\text{prev}} = Y_{\text{floor}}$）で $\Delta x_{\text{rem}} = \mathbf{6.3548\text{ u}}$（**+4.2409 u**）。
  - 段差降り等で終端速度 $v_Y = -35.0$ かつ第 1 刻み突き抜けを満たす場合の一般理論上限（$v_H = 24$）は $\Delta x_{\text{rem}} = \mathbf{7.0341\text{ u}}$（合計オーバーハング $37.0341\text{ u}$＋床端余白、5f Moonwalk 後 $157.0341\text{ u}$＋床端余白）。
- **BikeSteelExStage +X での 1 ULP 実測照合**（静的実測 $v=0$ は Yaw 270° / 90° / 45° すべてで $X_{\text{edge,eff}} = -39999.90$〔`-40000 + ~0.10`、1 ULP 内〕に一致）:

| 条件（すべて $v_H = 24.000$、注記除く） | Facing / $\alpha$ | 着地 $v_Y$ | $30\cos\alpha + \Delta x_{\text{rem}}$ | 理論 $X_{\text{land}}$ | 実測最大 $X_{\text{land}}$ | 実測 $X_{\text{TJ}}$ | 隣 (+1 ULP) |
|---|---|---:|---:|---:|---:|---:|---|
| 静的 $v=0$（Yaw 270° / 90° / 45°） | 270°/90°/45° | 0 | 30 / 15 / 28.978 | −39969.90 / −39984.90 / −39970.92 | −39969.902 / −39984.902 / −39970.926 | — | 落下 |
| 前向き限界・DJ 1f hold | 45.00° / 15.00° | −22.5 | 31.0917 | −39968.8083 | −39968.81250 | −39848.81250 | 落下 |
| 後ろ向き真後ろ・DJ 1f hold | 270.000° / 0.000° | −22.5 | 32.1139 | −39967.7861 | −39967.78906 | −39847.78906 | 落下 |
| 前向き限界・DJ 10f hold | 45.00° / 15.00° | −33.0 | 35.3326 | −39964.5674 | −39964.57031 | −39844.57031 | 落下 |
| **後ろ向き真後ろ・DJ 10f hold** | **270.000° / 0.000°** | **−33.0** | **36.3548** | **−39963.5452** | **−39963.54688** | **−39843.54688** | WallCatch |
| 後ろ向き真後ろ・DJ 2f hold（$Y_{\text{step1}}=+0.48$） | 270.000° / 0.000° | −22.5 | 30.0000（$\Delta x_{\text{rem}}=0$） | −39969.9000 | −39970.53516 で成功 | −39850.53516 | −39969.035 で落下 |

- **全 4 条件で理論値との差は 0.3〜0.7 ULP（0.003u 未満）**。前向き限界と後ろ向き真後ろの差は DJ 1f / 10f ともに実測 **1.0234375 u**（理論 1.022225 u）。なお VC テンプレートのまま 3f 旋回（`turnaround` / `ls(0)` / `counter`）の強度だけを変えると、2f 目の Quickturn 継続閾値 135° の境界で `267.5°〜272.5°` に 5° の禁止帯が生じる（強度 226.24 では `272.51°`・`vH = 23.9786`・`X_TJ = -39847.92578` まで）。1f 目と 3f 目を進行直交の `±90°`、2f 目を `-5°`（135° 維持・横成分は 3f 目の強さ 0.1196 で相殺）にし `$rc_angle = -244.58` とすると、減速ゼロ（`vH = 24.00000`）のまま `Facing = 270.000°` を実現できる。
- **TJ 後の Vectoring**: TJ（`PlayerActionAirMoveControl`）の Initial Direction は踏み切り時の水平速度方向で固定され Facing に依存しない（§5.1）。前向き 45° と後ろ向き 270°（ともに `vH = 24.000`・DJ 1f）から TJ 後 35f 間まったく同じ Vectoring 入力（10f B hold + `ls(45)`）を与えた実測では、相対変位・高度・速度が全 frame で一致した（$|\Delta X\text{差}| = 0.000000\text{ u}$、$|\Delta Y\text{差}| = 0.000000\text{ u}$、$|\Delta Z\text{差}| \le 0.00195\text{ u}$〔初期進行方向 0.00012° 差由来〕、$|\Delta v_H| \le 0.000004\text{ u/fr}$）。したがって踏み切り位置の優位（+1.022 u）はそのまま飛距離差になる。異なるのは空中 Facing の旋回軌跡のみ（`ls(45)` に対し 270° 開始は 135° 差で Quickturn が入り 10f で 135° 到達、45° 開始は通常旋回で 30f）。

RE裏付け: 一致（§20.9 の足矢印 3 本・半径 30・刻み幅 30・`moveCollide` の残り掃引、§4.5.1 の TJ 角度・速度条件、§5.1 の Vectoring 軸固定）。

元ソース: [真後ろ 270°・DJ 10f hold の再生入力](research/moonwalk/moonX-270-hold10.tsv)、[静的・動的 1 ULP 境界比較](research/moonwalk/bike-x-limits.csv)

#### 3.6.4 TT spinvault

[実測 1.3.0] Xiivler の TT spinvault は、TTRC 直後の最低高度の Jump で Mario の向きを変え、縁の外で接地してから帽子を踏む。**伸びるのは Vault 直前に接地できる位置**。§3.6.3 と同じ足矢印の向き依存を利用する。今回の入力では接地の次の frame に跳ねるので Moonwalk TJ の 5f 分は加えない。

**入力**（yuzu + LunaKit、BikeSteelExStage、scenario 1、+X、絶対 stick）。再生 TSV の変換後の入力番号は 0 始まり。TTRC から f157 に A を 1f、Y を保持しながら後ろ 8f（f158–165、160°）、前 8f（f166–173、−20°）、斜め（f174–186、−60°）へ切り替える。後ろ・前は RC の向き基準。最後の −60° は縁の外向き法線 +X 基準で、RC からの変更は 40°。LunaKit の yaw は +X が 90°。接地時の yaw 31.601° は +X から 58.399° 傾く。速度方向は +X から +Z 側へ約 18.36° で、Facing とは異なる。

**境界比較**。下表の f は LunaKit mailbox の frame。最後の stick と開始 X を変え、各条件で開始 X を表の値から +1/256u ずらすと f186 の Y が 10000 から 9979 に、f187 の vY が +31 から +24 に変わった。成功時の f187 の水平速度はいずれも約 24。距離は公称の縁 X = −40000 から f186 の Mario 中心までの X 成分。

| 最後の stick | 成功側の開始 X | f186 yaw | 接地限界 | −60° に変えたときの差 |
|---|---:|---:|---:|---:|
| −60° | −40664.3984375 | 31.601° | 31.515625u | — |
| −20°（前を継続） | −40681.84765625 | 70.001° | 24.464844u | 7.050781u |
| −18.4° | −40682.578125 | 71.601° | 23.917969u | 7.597656u |
| −17.26°（8u 差を狙った対照） | −40683.10546875 | 72.740° | 23.515625u | 8.000000u |

[推定] §3.6.3 の 1.0.0 の式をこの縁に適用すると、−60° では足矢印が床側へ 30 cos(1.601°) ≈ 29.988u 伸びる。f185 は床と同じ Y、f186 の速度は (22.920, −21, 7.606) なので最初の 30u の掃引で床に入り、残りの X 成分は約 1.434u。実効端の +0.1u を合わせて約 31.52u となり実測と整合する。Xiivler の「8 units」は比較角次第で再現できる。元動画の比較側の入力は不明で、一定の加算量や着地点の差とは断定できない。

**後ろ 8f の役割**。開始 X = −40800 で後ろ 8f を前入力に置き換えると、f182 でまだ床上 54u、f183 に vY = +24 の Cap Bounce が出た。後ろ 8f を入れると帽子への到達を遅らせ、f186 で接地、f187 に +31 の Vault になる。両試行とも入力番号 186 はニュートラルで、後ろ 8f ありの試行では Vault の水平速度が 0 になった。速さを残すには跳ねるまで stick を入れる。8f はこの配置での調整値。

動画の TAS 表示 341 は X = −39968.508、Y = 10000、yaw = 31.601°、342 は X = −39945.793、Y = 10031、`JumpCapLeapFrog`。再生 TSV の開始 X を −40664.421875 にすると、別の Z でこの 2 点の X・Y が表示精度で一致した。[未RE] 1.3.0 の接地判定から Vault / CB を選ぶ処理順と、帽子との接触範囲。

元ソース: [Xiivler の動画・手順](https://x.com/xiivler/status/2007858278651609088)、[VC の TT spinvault テンプレート](https://github.com/xiivler/vector-calculator/blob/15c5905c26a9416046476123a3cf7800318079bb/Templates/tt-spinvault.tsv)、[Wiki の Vault 成立条件](https://smo.wiki/Vault)、[境界の再生入力](research/moonwalk/tt-spinvault.tsv)、[f181–188 の比較ログ](research/moonwalk/tt-spinvault.csv)

### 3.7 Waiting-state Coyote

[Discord観測 / Xiivler 2024-10-22]

platformのedgeぎりぎりへlandingし、**Marioがlandしたそのframeにはfeetがすでにplatform外**になるようにすると、通常のWalking/Running系ではなくWaiting stateのままcoyoteへ入れる例がある。

- 通常のwalking/running coyoteではspeedが約 **0.117 u/fr**ずつ減るが、このWaiting coyoteではそのhorizontal slowdownがない。
- verticalはRunning coyoteの**定速 -7 u/fr**ではなく、**gravity -3 u/fr²**。
- Facingがedgeへ向きすぎるとledge grabになるためrotation constraintがある。
- backwards Facingならledgeからより外側まで立てるgeometryを利用でき、そこからTJも可能。
- Xiivlerのbackwards-TJ比較例では通常coyote TJより **18.5u前、10u低い、0.5 u/fr速い**状態になった。これはそのsetup固有の差で、Waiting coyote一般の固定bonusではない。

[実測 1.3.0] trick jumpの踏み切りとして使ったときの、縁の限界の探し方・Facingの調整と速さの両立は §29.18。

通常の「Running Coyote」と別stateとして扱う。 「Facingがedgeへ向きすぎるとledge grabになる」は `PlayerJudgeWallCatchInputDir` で説明できる（stickなしだと背中側75を探す。§7.7）。RE裏付け: 一致（閾値の角度は [Game code 1.0.0] 60°、`WallKeepDegree`、下と§7.7）。VCの`Moonwalk` optionとも同一とは断定しない。VC READMEはMoonwalkを「idle animation中のcoyote」と説明し（[readme.md L63](https://github.com/xiivler/vector-calculator/blob/0fa6d00/readme.md#L63)）、式（減速なし・重力3）も一致するので、同じものを指している可能性が高い [推定]。

[Game code 1.0.0] PlayerConstの既定値には `GravityMove = 7`（地上移動中に重力方向へ押し付ける量）と `Gravity = 3` がある。Running Coyoteの定速 **-7 u/fr** は `GravityMove`（§3.4、`updateNormalMove`）、Waiting / Moonwalk側の **-3 u/fr²** はWaitが渡す `Gravity`（下）。

[Decomp PR #1410 / Matching] `PlayerStateWait` のnerveは Wait / LandStiffen / Land / WaitConnect2D / Snooze系 / Sleep系 / Relax系 / AreaAnimWait / AreaAnimTurn / RequestAnimWait。着地の硬直（Land / LandStiffen）はWait state内のnerveである。PRにはnerveの登録とgetterだけがあるので、exe本体と `waitGround` は下の1.0.0 decompileで読んだ。— 元ソース: [PlayerStateWait.cpp（PR #1410）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1410/files/src/Player/PlayerStateWait.cpp)

[Game code 1.0.0]（`PlayerStateWait::appear` / `exeWait` / `exeLand` / `exeLandStiffen` の Ghidra decompile）

```cpp
// Waitの3つのnerve（Wait / Land / LandStiffen）が毎frame呼ぶ移動はこれだけ
rs::waitGround(actor, collision, Gravity /*3*/ (+着地frameだけ着地のsnap量),
               FallSpeedMax /*35*/, SlerpQuatRateWait /*0.15*/, WaitPoseDegreeMax /*45*/);
// appear: 着地してWaitに入るframe（Land / LandStiffenへ行くとき）
velocity = alongVectorNormalH(velocity, 真上 → 足元の面の法線) − 面の法線 * Gravity /*3*/;
```

- **重力3**: Wait stateが渡す重力は `Gravity`（既定3、月面でも上書きされない）。地面から離れても `waitGround` が毎frame3ずつ足すので、Waiting coyoteの「−3 u/fr²」（−3, −6, −9 …、位置は −3, −9, −18, −30, −45）と一致する。Running coyoteの −7 定速（`GravityMove`、§3.4）とは別の定数。
- **減速なし** [Game code 1.0.0]（`rs::waitGround`）: 毎frame、(1) 乗っている足場の回転に合わせて向きを回す、(2) 前frameの衝突の面への速度を処理する（`reboundVelocityFromCollision`、係数0で呼ぶ。§2.6）、(3) 「床の法線（空中なら真上）× −3」を、その向きの成分が落下上限35に達するまで足す、(4) 姿勢のupを床の法線へ（真上から最大45°まで）0.15で寄せる、だけ。引数にも速度の減衰率・ブレーキは無い（重力・落下上限・姿勢補間の率と上限だけ）。**水平方向に減速・加速する処理は無い**ので、空中に出ても水平速度はそのまま保たれる。Runの7/60減速に当たる処理がWaitには無いことと整合する。

    ```cpp
    n = isCollidedGround ? 床の法線 : 真上;
    reboundVelocityFromCollision(…);                 // 当たった面への成分の処理
    tryAddVelocityLimit(-n * Gravity /*3*/, FallSpeedMax /*35*/);
    姿勢 up → turnVecToVecDegree(真上, n, 45) へ slerp 0.15;
    ```

  補足 [Game code 1.0.0]: (2) の処理は、前frameに床・壁・天井に当たっていて速度がその面へ向かっていれば**速度全体を0にする**（式と接地中のWaitの挙動は§2.6）。水平速度が保たれるのは、前frameの移動でどの面にも当たっていないframe（Waiting coyoteで足場の外へ出た後）だけ。— 元ソース: [LunaKit Ghidra 1.0.0（法線ごとの反発・切り捨て `0x568e3c`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L30517-L30566)

- **着地でWaitに入るときも水平速度は0にしない**: 着地したframeの速度を面に沿うように組み替え（大きさは保つ）、面へ3押し付けるだけ。着地の瞬間にfeetがplatform外ならその水平速度のままcoyoteへ出られる（観測の前提と一致）。

  RE裏付け: 差異 [Game code 1.0.0]（速度を持ち越す条件）。`appear` で接線速度を残しても、`Land` / `LandStiffen` の最初の `waitGround` で床だけに接触し、速度と床法線の内積が負なら接線成分も含めて一度0になる。続いて床法線の逆向きに `Gravity + snap` を加える（上限 `FallSpeedMax`）。平地なら水平速度は0、斜面ならこの押し付けにも水平成分がある。複数面では法線の和を正規化して判定し、和がほぼ0（`isNearZero` の閾値0.001）なら各面を順に判定する。足場の外にfeetがあるだけでは、前frameの接触による速度の切り捨てを除外できない。

  元ソース: [Waitの開始と着地](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L10149-L10452) / [接地中の速度更新](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L107393-L107561) / [衝突時の分岐](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L110189-L110224) / [複数面の法線](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L30517-L30566)
- **ledge grab**: Wait stateでは最初に `PlayerJudgeWallCatchInputDir`（§7.7 (b)）を判定する。掴むには下降中であること、足元から探す向き（stickなし・壁なしなら背中側）へ75以内に足場の側面があること、ぶら下がる場所の下130以内に床が無いことが要る（§7.7）。
  → [Game code 1.0.0]（縁を調べる中心部分、§7.7）: 探す向き（stickなしなら背中側）と壁の内向きのなす角が **60°（`WallKeepDegree`）以内**でないと掴まない。

元ソース（1.0.0 一括decompile）: [bulk `rs::waitGround` L107363–L107451](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L107363-L107451) / [bulk 縁を調べる無名関数 L105212–L105462](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L105212-L105462)

RE裏付け: 一致（Xiivler「horizontal slowdownが無い」「−3 u/fr²」「Facingが縁へ向きすぎるとledge grab」）。

元ソース: [re100_all.c `PlayerStateWait::appear`（L10055–10185）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L10055-L10185) / [`exeLandStiffen` / `exeLand` / `exeWait`（L10307–10568）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L10307-L10568)

RE裏付け: 一致（−3 u/fr² は `Gravity`、減速の引数なし）。

元ソース: [LunaKit RE `re-batch2/player-physics/PlayerConst_table.tsv`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst_table.tsv) （`GravityMove` 7 / `Gravity` 3） / [LunaKit RE `re-batch2/player-physics/teleport.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/teleport.md) §3（`GravityMove` を使う唯一の確認例: puppet終了時の接地判定）

### 3.8 First Grounded Frameの特殊性

[Discord観測 2026-07-09]

`grounded flag == true`になった最初のframeを、通常のground stateと完全に同じものとして扱わない。

- Jump landing後の最初のgrounded frameでは、まだ通常どおりRunへ入っていない例がある。
- Jumpをbufferするとそのgrounded frame自体は発生する一方、**Cap Bounce refreshを得ない**例がある。
- Roll -> `RollingStandUp`等でも「grounded flag」とaction transitionの成立frameが一致しない例がある。

したがってTASで「groundedになったからrefresh / Run / ground actionが全部成立する」と推論しない。action固有のfirst-grounded処理を確認する。

[Game code 1.0.0]（`PlayerActorHakoniwa::setNerveOnGround`）空中stateが着地で終わったときの行き先は次の優先順で決まる: water surface run / 入水 → 非接地ならFall → 強制slope slide → 強制Roll → 砂 → pole → 天井grab → **先行入力Jump** → Squat → Run開始 → ForceLand → Wait。
したがって**着地frameに5f先行入力のJumpが有効だと、Run/Waitを一度も経由せずJump → Jumpへ直接遷移**する。「grounded frameは発生するがRunに入っていない」という観測はこの順序で説明できる。

[Game code 1.0.0] 着地判定（`isJustLand`）は前frameの衝突結果を今frameのexeが読むので、「位置が地面に触れたframe」と「着地処理が走るframe」は1f ずれる（§2.6参照）。

[Game code 1.0.0]（Ghidra decompile、`PlayerActionAirMoveControl::setup` / `update`。最初はLunaKit RE に保存された注釈付き逆アセンブルから読み、引数の対応をdecompileで確認した）+ [Decomp PR #1327 / Matching]（Jump側の引数）: Jump の水平速度の上限 `cap`（decompで未命名の `get_64()`）は、jump開始時（各nerveの最初のframeの `setup`）に次のように決まる。引数は `setup(moveSpeedMax, baseCap, extendFrame, jumpPower, gravity, noInputFrame, inertiaRate)` の順。

```cpp
// setup（jump開始frame）
h   = |velocity を接地面法線（無ければ重力）に垂直な面へ射影し、さらに重力に垂直にした成分|;   // 水平速度の大きさ
dir = normalize(その水平成分);  if (dir == 0) dir = 水平Facing;   // Initial Direction
if (setMaxJumpSpeed済み) h = clamp(h, minJumpSpeed, maxJumpSpeed);  // 通常 [0, JumpBaseSpeedMax 24]、RF中 [RF速度, max(24, RF速度)]
moveVel = (h >= NormalMinSpeed 3) ? h * dir : 0;                 // 慣性の向きの判定にだけ使う（§5.5.2）
inertia = calcJumpInertia(moveVel, inertiaRate);                  // 足場の慣性など（§5.5.2）。壁jumpは calcJumpInertiaWall
v0  = min(moveSpeedMax, h);
cap = max(min(moveSpeedMax, |inertia| + baseCap), v0);            // get_64()
velocity = v0 * dir + 上 * jumpPower + inertia;                   // inertia は cap と無関係に全量入る
```

毎frameの `update` の最後は「`dir` 軸と横軸のそれぞれで、成分の長さを `cap` に切る（`al::limitVelocityDir` を2回、正負とも）」→「下向きに動いているときだけ、重力方向の成分を `FallSpeedMax` 35 に切る」の順。加速を足した**後**に切るので、各軸の成分はそのframeの終わりに必ず `cap` 以下になる。`inertia` が横向きを含むと、jump開始frameから横軸の成分を持つ（§5.5.1 の Wiki「moving platform由来のjumpはaction開始時点からSideways componentを持つ」と一致）。第6引数 `noInputFrame` は「この数のframeは空中の入力加速をしない」カウンタで、Jump state は0を渡す。

RE裏付け: 一致（cap の式・軸ごとの制限・引数の対応）。元ソース: [`setup` の cap 計算 L115–L170](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L115-L170) / [`update` の軸ごとの制限 L424–L429](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L424-L429)

- Jump state の通常jumpでは `moveSpeedMax = max(JumpMoveSpeedMax 30, maxJumpSpeed)`、`baseCap = NormalMaxSpeed 14`（2Dモデルは `NormalMaxSpeed2D`）。Spin Jump（`exeJumpSpinGround`）は `moveSpeedMax = SpinJumpMoveSpeedMax 8` なので `cap = 8`。数値はPlayerConst既定値（romfsの実値は別）。
- 空中（`update`）では、入力加速（`JumpAccelFront` 0.5 / `JumpAccelBack` 1.0 / `JumpAccelTurn` 0.3）を加えた後、**開始時の水平移動方向の軸と、その横軸のそれぞれで、その軸方向の速度成分を `cap` 以下に制限**する（`al::limitVelocityDir` を2回）。軸ごとの制限なので、水平速度の合計は最大 `cap·√2`。
- **着地frame**（Jump state が接地で終わるframe。通常jump・Spin Jump・2D Hovering jump）には、水平速度の**合計**を `min(合計, cap)` に切り詰めてから state を終える。

既定値・静止した足場（`inertia` = 0）では `cap = max(min(h, 24), 14)`。これは Movement Data の Single/Double/Triple Jump「Initial v0 = `min(v1,24)`、Velocity cap = `max(v0,14)`、Forward max 24、Total max 33.9411（= 24√2）」とそのまま一致し、Spin Jump「cap 8、Total 11.3137（= 8√2）」、Rocket Flower Jumps「38 / 53.7401（= 38√2）」（RF中は `h` が RF速度 38 に固定され `moveSpeedMax` も38）も同じ式で出る。

**TASへの影響:** 斜めにvectorして水平速度の合計が `cap` を超えた分（最大 `cap·(√2 − 1)`）は、**着地frameで失われる**。例: 14以上で踏み切った Single Jump で Forward 24・Sideways 24（合計33.94）のまま着地すると、着地直後の水平速度は24になる。踏み切り速度が14未満なら `cap` は14なので、空中でForward 14まで加速でき、着地も14まで保たれる。

- 縦の初速に効く `v`（§4.2〜§4.3、Facing軸への射影 `|mVelocityFront|`）と、ここでの水平初速 `h`（水平速度の大きさ）は別の量。
- `inertia` は `cap` の第2項に足されるので、動く足場からのjumpでは `cap` が `14 + |inertia|` まで上がり得る。Movement Data の Bouncy Object Bounce「moving objectのvelocityを加算しcapも+14、taxi 7なら21」と同じ形 [Game code推定: `calcJumpInertia` の中身は§5.5.2（Ghidra decompile）。Bouncy Object Bounce が同じ `setup` を通るかは [未RE]]。

  → [Game code 1.0.0]（`PlayerStateJump::exeJump`）+ [Decomp PR #1327]（`appear`）: 物に当たって跳ねるjump（jump要求のmessage。種別 1 `JumpObjectReaction`、4・11 踏みつけ、5、6、7、8・9 Cappyの踏み台、10 Dive中のCappy（Dive CB。定数名は `CapHeadSpring…`）、17 など）は、Spin Jump（12）・Spin Flower（13）・Backflip（14）・Sideflip（16）・2D（18）を除いてすべて通常jumpと同じ `Jump` nerveへ移り、最初のframeに同じ `PlayerActionAirMoveControl::setup(moveSpeedMax, NormalMaxSpeed 14, …, JumpInertiaRate)` を呼ぶ。したがって `cap = max(min(moveSpeedMax, |inertia| + 14), v0)` はこれらにもそのまま効き、Movement Data の「capも+14、taxi 7なら21」と同じ形になる。種別ごとの違いは開始前の速度の扱い（1・5は速度を0にしてから。4・11・7・8・9・10 は stickが入っていなければ速度を0にする。4・11・7 は上昇中にstickが入っていれば重力方向以外の成分を `TrampleRisingBrakeVelH` 倍）と縦の初速・`moveSpeedMax`（10は `CapHeadSpringSpeedMax`）だけ。どの物がどの種別を送るか（Bouncy Objectが1か4か等）は物ごとで [未RE]。

  [Game code 1.0.0] 床の反発を使う経路では、接地していて接触三角形の FloorCode が `Jump` または `JumpSmall` なら `isTouchJumpCode` が成立する。反発処理に進むとMarioは床へ `PlayerTouchFloorJumpCode` を送り、自分のjump要求をどちらも種別1（`JumpObjectReaction`）にする。したがって開始時に速度を一度0にする。初速の取得先はFloorCodeごとに異なり、カメラの仰角を上げる要求を出すのは `Jump` だけ。個々の物体がこの経路と踏みつけのどちらを使うかは [未RE]。

  元ソース: [接地と床への通知](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L104655-L104716) / [FloorCodeの判定](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L108454-L108490) / [初速と種別の選択](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L31940-L31989) / [種別1の初期化](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L70890-L70899)
  元ソース: [PR #1327 PlayerStateJump.cpp L84–L392（jump種別ごとの設定と `Jump` nerveへの遷移）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L84-L392) / [LunaKit Ghidra 1.0.0（`exeJump` の `setup`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L71735-L71985)

元ソース: [PlayerStateJump.cpp L78–80（ctor）、L84–93（`setMaxJumpSpeed`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L78-L93) / [L175（`mMoveSpeedMax`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L175) / [L614–618（`setup` の引数）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L614-L618) / [L654–661（着地の切り詰め）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L654-L661) / [L941–949（Spin Jumpの着地）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L941-L949) / [PlayerActionAirMoveControl.h L26–49（`setMaxJumpSpeed`・`get_64`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerActionAirMoveControl.h#L26-L49) / [LunaKit RE `AirMove_setup.s` L99–163（cap の計算）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/s/state/AirMove_setup.s#L99-L163) / [LunaKit RE `AirMove_update_isHold.s` L203–215（軸ごとの制限）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/s/state/AirMove_update_isHold.s#L203-L215)

[Game code 1.0.0] buffered JumpでCB refreshが起きないのは、CB flagを戻す処理が Run / Wait / Squat の**最初のframe**（または接地中の Rolling / Dive / GP / 地上CT）にしか無く、着地frameに先行入力Jumpが成立すると上の順序でそれらのstateを経由せずJumpへ移るため（§10.3.1）。一方、WJ側のflagは接地しているframeならstateに関係なく毎frame戻る（§10.3.1）ので、buffered Jumpでも戻る。

元ソース: [LunaKit RE `re-batch2/player-physics/states.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/states.md) §2.3（`setNerveOnGround` の順序） / [LunaKit RE `re-batch2/player-physics/layout_and_frame.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/layout_and_frame.md) §3（exeは前frameの衝突結果を読む） / [LunaKit RE `re-batch2/player-physics/collision.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/collision.md) §2（`isJustLand`）

Fallの着地frameではCT判定が着地処理（`setNerveOnGround`）より先なので、そのframeに入れたCTは地上CTとして始まる（Framethrow、§8.12）。Jump・LJの着地frameでは着地処理が先。

### 3.9 先行入力・入力無効・state遷移の優先順

[Game code 1.0.0]（`PlayerJudgePreInputJump` / `PlayerActorHakoniwa` 各state処理）

| 項目 | 内容 |
|---|---|
| Jump先行入力 | 押したframe F〜F+4 の5f有効（`ContinuousJumpPreInputFrame` 5）。着地frame、Run中、wall slide中、GP着地中の各Jump判定がこれを読む |
| CT先行入力 | 10f（`PreInputFrameCapThrow`） |
| 入力無効1f | 一部の遷移（入力無効のFall等）は次frameだけ全入力判定をfalseにする |
| 判定順 | 各stateは決まった順に遷移条件を調べ、最初に成立したものへ移る |

代表的な判定順（左ほど優先）:

- **Wait**: ledge grab → 足場なしでFall（地面の慣性を `JumpInertiaRate` 0.7 で引き継ぐ）→ 強制slope slide（`Slope` へ）→ 強制Roll → 砂 → pole → squat → 天井grab → 主観camera → CT → Run開始 → （GP着地cancel中ならGPJ / GP Roll）→ Jump → Squat → 入水。
- **Run**: 順番はWaitと違い、CT → Sideflip / Jump → Fall → Squat（§3.5の表）。ほかに切り返し中のJump（Sideflip）、地上Spin中のJump（Spin Jump）、高速dash中のJump、壁への激突（bonk）。
- **Jump中**: 着地 → … → CT → 強制slope → GP開始 → pole → 天井grab → ledge grab → wall slide → cap catch pop → 水面走り → 入水 → 激突bonk → 運搬物投げ。
- **着地時の行き先**: §3.8参照（先行入力JumpがRun/Waitより先）。

Run / Wait / Fall / SpinCap / WallCatch の内部処理は 1.0.0 Ghidra decompileで読んだ（Run: §3.1.1・§3.11・§6.1、Wait: §3.7、Fall: §7.7、SpinCap: §5.4・§9.0.1、ledge grab: §7.7）。actor側の遷移の順序は §3.5。[Game code 1.0.0] Run と地上移動制御のconstructorは §3.1.1（Runは4つのモードをすべて有効にする）。Waitのconstructorは部品を保存するだけで数値の設定は無く、渡される judge は `PlayerJudgeForceLand`（§4.9 の長い落下の追記）。— 元ソース: [LunaKit Ghidra 1.0.0（`PlayerStateWait` のconstructor）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L15876-L15929)

元ソース: [LunaKit RE `re-batch2/player-physics/states.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/states.md) §2.1–§2.2（各exeの判定順）・§4（先行入力など） / [LunaKit RE `re-batch/player-input/CapThrow.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/CapThrow.md) §1（CT先行入力） / [LunaKit RE `re-batch/player-input/PlayerInput.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/PlayerInput.md) §1「入力無効タイマー」

### 3.10 Long Jump（LJ）

**定義**: crouch slide中のJumpで出る低く長いjump。code state `LongJump`。vectorableでない（§5.5）。

**入力・成立条件** [Game code 1.0.0]（`PlayerStateSquat::isEnableLongJump`）: Squat中に先行入力Jumpが成立し、**3D、Squat内部stateが`Brake`（crouch slide、§3.3: ground-parallel speed > 3.5の間）、前方向velocity成分 > 0**、かつ立ち上がり可能。満たさなければBackflip（§3.11）。

**数値**:

| 項目 | 値 | source |
|---|---|---|
| 初速vY | 12、重力0.48（初frameから重力 → 観測11.52） | PlayerConst既定 `LongJumpJumpPow` / `LongJumpGravity`、[Movement Data] 11.52 / 0.48 / max144 / peak24 |
| horizontal初速 | `min(v1+4, 14)`（`LongJumpMovePow` 4、`LongJumpInitSpeed` 14） | [Movement Data] と既定値一致 |
| horizontal cap | 23（`LongJumpSpeed`）、min 2.5（`LongJumpSpeedMin`） | 一致 |
| accel F/B/S | 0.25 / 0.5 / 0.25 | 一致 |

**効果・制約** [Game code 1.0.0]:

- **LJ中はGP不可**。
- **LJ中に壁へ当たるとWallHitDown（激突bonk）**判定が入る。

> **RE裏付け: 一致** [Wiki] <https://smo.wiki/Wall_sliding>（rev 11054）は「**Long JumpでもMarioが壁に約55°で当たるとwall slideを始められる**」と書く（出典はtetraxileのtweet）。1.0.0でのbonkとwall slideの分岐条件は以下のとおり。

[Game code 1.0.0]（`PlayerJudgeWallHitDown::judge`、Matching）LJ中の壁接触は、空中共通の遷移（`tryChangeNerveFromAir`）で **WallHitDown（bonk）→ WallCatch（ledge grab）→ WallKeep（wall slide）** の順に判定される。bonkになるのは次をすべて満たすときだけ。

- 壁に触れている。壁のcollision codeが `NoActionWall` でない。
- 壁の法線を水平面へ射影したもの `n` と、Marioの前方向を水平にしたもの `f`（`rs::calcAlongSkyFront`、中身はND）について、**`n` と `−f` のなす角 ≤ `CollisionHitDownAngleH` 55°**（既定値）。つまり Marioの水平の向きが「壁へ正対する向き」から55°以内。

```cpp
// PlayerJudgeWallHitDown::judge（核心）
nH = 水平化(壁法線); f = calcAlongSkyFront(Mario);
return angleDeg(nH, -f) <= CollisionHitDownAngleH;   // 既定 55
```

55°より斜めに当たるとbonkせず、そのframeは続けてledge grab、wall slideの判定に進む。wall slide側（`PlayerJudgeWallKeep`、案11）は「Marioの向きと壁へ正対する向きのずれ ≤ `WallKeepDegree` 60°」を要求するので、**LJからwall slideに入れるのは、壁へのずれ角 θ が 55° < θ ≤ 60° のとき**（既定値）。さらにwall slideには**下降中であること**が要る（案11）ので、LJの上昇中（LJ開始から約24fまで）にこの角度で当たっても、その瞬間はslideせず壁に沿って動くだけ。θ ≤ 55° ならLJのどの時点でもbonk。

Wikiの「Long JumpでもMarioが壁に約55°で当たるとwall slideを始められる」は、この55°（`CollisionHitDownAngleH`）と一致する。[Game code 1.0.0]（`rs::calcAlongSkyFront`）`f` は「Facing を、Marioの姿勢のupから真上への回転で水平面へ移して正規化したもの」。Marioが傾いていなければFacingの水平成分と同じ向き。— 元ソース: [all `rs::calcAlongSkyFront` L10605–L10634](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L10605-L10634)。壁法線が水平でない（斜めの壁）場合、bonk側は法線を水平化してから比べるが、wall slide側は法線をそのまま使うので、成立する角度の範囲は55〜60°からずれる。

RE裏付け: 一致（Wikiの「約55°」= `CollisionHitDownAngleH` 55°）。

元ソース: [PlayerJudgeWallHitDown.cpp L18–37](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeWallHitDown.cpp#L18-L37) / [PlayerConst.cpp L34（`CollisionHitDownAngleH` 55）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L34-L34) / [PlayerJudgeWallKeep.cpp L58–84（下降中・向きの条件）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeWallKeep.cpp#L58-L84) / [LunaKit RE `exe_flows.md` L215–216（`tryChangeNerveFromAir` の判定順）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/exe_flows.md#L215-L216)


- 着地時、速度 ≥ **14.5**（`DashJudgeSpeed`）などの条件で着地から直接Roll（DirectRolling）、そうでなければ通常の着地遷移。

[Game code 1.0.0]（`PlayerJudgeDirectRolling::update`、Matching）DirectRollingは次を**すべて**満たすと成立する。

| 条件 | 内容 |
|---|---|
| ForceRunでない | Rocket Flower中など強制dash中は**不成立** |
| 何も持っていない | 運搬中は不成立 |
| 接地している | |
| 3D | 2Dモデル中は不成立 |
| **ZL/ZRをholdしている**（`isHoldSquat`） | crouch hold が必須 |
| **水平速度 ≥ `DashJudgeSpeed` 14.5** | velocityから重力方向の成分を除いた**大きさ**（Facing方向の成分ではない） |

```cpp
if (ForceRun || 運搬中 || !接地 || 2D || !isHoldSquat) return false;
return |velocity − 重力方向成分| >= DashJudgeSpeed;   // 既定 14.5
```

LJでは**着地したframeだけ**判定される（LJ stateが接地で終わったとき。成立しなければ通常の着地遷移）。Dive（§4.9）では毎frame最初に判定されるが、接地が条件なので実質は着地frame。`isHoldSquat` はNDで、既存REでは「ZLまたはZRのhold（2D areaではstick下も可）」。

元ソース: [PlayerJudgeDirectRolling.cpp L25–33](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeDirectRolling.cpp#L25-L33) / [PlayerConst.cpp L68（`DashJudgeSpeed`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L68-L68) / [LunaKit RE `exe_flows.md` L83–84（LJの着地）・L74–75（Dive）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/exe_flows.md#L74-L84)

- Roll中のJumpもLJ系定数（`LongJumpJumpPow` 等）を使う。
- 連続LJ用の定数（`ContinuousLongJumpCount` 3 / `Timer` 15）が影響するのはanimation名だけ（下、[Game code 1.0.0]）。

[Game code 1.0.0]（`PlayerContinuousLongJump`、Matching）連続LJ counterは**LJのanimation名を選ぶだけ**で、速度・高さには効かない。

```cpp
// LJ開始frame（PlayerStateLongJump::exeJump の初frame）
anim = {"JumpBroad","JumpBroad2","JumpBroad3",…}[count];  // 選んでから
count = (count + 1) % ContinuousLongJumpCount;            // 3 → 0,1,2 を循環
timer = 0;
// 毎frame（update）
if (count != 0 && ++timer >= ContinuousLongJumpTimer) { count = 0; timer = 0; }  // 15
```

LJの初速は `setupLongJumpVelocity(JumpInertiaRate, LongJumpMovePow, LongJumpSpeedMin, LongJumpInitSpeed, LongJumpJumpPow)` で決まり、counterを引数に取らない。クラスにcounterを外へ渡す関数は `getLongJumpAnimName` しかないので、物理への影響は無い。

`PlayerContinuousLongJump::update` は [Game code 1.0.0]（`PlayerActorHakoniwa::movement` の後処理）で、**actorのnerveがLongJumpでなく、RollingのJump中でもないframe**だけ呼ばれる。LJ中はtimerが進まないので、LJの着地から15frame未満（地上・他のstateで数える）に次のLJを出すと `JumpBroad2`、さらに続けると `JumpBroad3` になる。効くのはanimation名だけ（速度・高さには効かない）。— 元ソース: [bulk `PlayerActorHakoniwa::movement` L30331–L31580（後処理の `PlayerContinuousLongJump::update` の条件）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L30331-L31580)

元ソース: [PlayerContinuousLongJump.cpp L7–30](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerContinuousLongJump.cpp#L7-L30) / [PlayerStateLongJump.cpp L42–55](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateLongJump.cpp#L42-L55) / [LunaKit RE `layout_and_frame.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/layout_and_frame.md) §2.1（毎frameの後処理で `update`）

[Wiki] <https://smo.wiki/Long_jump>（rev 10852）: 走りながらcrouch → jump。Backflipと同じ入力で、**移動しているかどうかだけ**で区別される。**Roll中のJumpでもLJ**になる。高さ **144u**（Movement Data出典、一致）。
- 一致: Roll中JumpがLJ系定数を使う点、Backflipとの分岐（code: Squat内部state `Brake` と前方velocity > 0）。
- 差異（表現レベル）: WikiはLJが「**固定速度で始まる**」と書き、静止からの加速手段として有用とする。Movement Data / code既定値は horizontal初速 `min(v1+4, 14)` で、v1 ≥ 10 なら14固定、v1 < 10 では v1 依存。Wikiの「固定速度」は前者の簡略表現の可能性があるが、Wikiに式は無いので両方併記する。

[Wiki] <https://smo.wiki/Ground_pound>（rev 10898）: **LJ中はGP不可**（一致）。ただし**LJ中にCap Throwすると Falling に戻るのでGPが可能になる**。

LJ前coyote（§3.5）はRun 4 + Squat 4 [Game code 1.0.0]。DirectRollingの全条件と連続LJ counterの効果はDecompで解決（上）。

元ソース: [LunaKit RE `re-batch2/player-physics/states.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/states.md) §2.1（Squat → LongJump）・§2.2（LongJump / `tryChangeNerveFromAir`）・§4 / [LunaKit RE `re-batch2/player-physics/layout_and_frame.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/layout_and_frame.md) §2.1（ContinuousLongJump の毎frame update） / [LunaKit RE `re-batch2/player-physics/PlayerConst_table.tsv`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst_table.tsv)

[Game code 1.3.0] RE裏付け: 一致（`PlayerJudgeWallHitDown` の角度判定）。Diveの激突でも、壁の法線を水平にして、Marioの姿勢を直立に戻したときの前向きの逆と比べる。移動方向と体の前向きが違えば、進入速度だけからは判定できない。1.3.0でもしきい値は `CollisionHitDownAngleH` の既定値55°で、55°ちょうどを含む。[romfs 1.3.0] 手元の通常用データには `PlayerConst.byml` による上書きがない。激突後の速度は§7.6。

元ソース: [smo-practice-3 RE（1.3.0の空中投げ・Skew・壁際の移動）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/05f0cb277462b368ac5c3d4ca143322bb3185f94/docs/re/kfr_physics_130.md) / [激突・Pop・GPの毎F記録](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/1d6fc77d32f9ee471f4127bd636c5a0aa37fcfff/tools/smo_physics/examples/blind/watch.csv)

### 3.11 Backflip / Sideflip

[Game code 1.0.0]（`PlayerStateJump` の種別、Squat / Run stateのJump判定）。両方とも `Jump` stateの特殊種別で、hold延長なし（初frameから重力）。

| | Backflip | Sideflip |
|---|---|---|
| 入力 | Crouch中（crouch slideでない、またはLJ条件を満たさない）にJump | Run中の切り返し（turn）中にJump |
| 初速vY / 重力 | 32 / 1.0（観測31、max496、peak31） | 32 / 1.0（観測31、max496） |
| horizontal | 後方初速5、cap 9、accel 0.2 / 0.2 / 0.2 | 初速9、accel 0.25 / 0.5 / 0.075、sideways uncapped（§5.6） |
| PlayerConst既定 | `SquatJumpPower` 32、`SquatJumpGravity` 1、`SquatJumpBackPower` 5、`SquatJumpMoveSpeedMax` 9、`SquatJumpMovePowerFront/Side` 0.2 | `TurnJumpPower` 32、`TurnJumpGravity` 1、`TurnJumpVelH` 9、`TurnJumpAccel/Brake/SideAccel` 0.25 / 0.5 / 0.075 |
| TJ chain | Squat経由でchainが0にclearされた後、1段目として数えられる → **Single枠に入る**（Double枠には入らない） | **数えないjump**。踏み切りでchainをclear → Single枠にも入らない |

数値は既定値とMovement Dataが一致（Appendix B-2）。Sideflipになる切り返しの角度・速度条件は下の [Game code 1.0.0]（`PlayerStateRunHakoniwa::tryTurnJump`、Brake / Turn / Pivot のnerve別の条件）で解決。BrakeからTurnへ進むには生のstickの長さが0.8を超える必要がある。Turnの長さは下の [romfs 1.3.0]・[実測 1.3.0] を参照。

[Decomp PR #1327 / Matching] 初速の与え方:

- Backflip（`exeJumpBack`）: 初frameに velocity = −(水平Facing × `SquatJumpBackPower` + gravity × `SquatJumpPower`)（= 後方5・上32）。以後 `rs::moveParallelJump(移動入力, SquatJumpMovePowerFront, SquatJumpMovePowerFront, SquatJumpMovePowerSide, …)`（前後2つの加速度引数に同じ `SquatJumpMovePowerFront` を渡す）。
- Sideflip（`exeJumpTurn`）: 初frameに向きをRun側が渡す `turnJumpAngle` へ回し、velocity = その水平方向 × `TurnJumpVelH` − gravity × `TurnJumpPower`。以後 `moveDivingJump(TurnJumpAccel, TurnJumpBrake, TurnJumpVelH, 0, TurnJumpSideAccel, …)`。

表の数値はこの経路と一致する。Sideflipになる切り返し条件はRun側（`PlayerStateRunHakoniwa`、decomp未実装）にあり、1.0.0 Ghidra decompileで読んだ（下の `tryTurnJump`）。なお PR #1205 の `PlayerStateRun2D3D` は汎用の `PlayerStateRun` を包むwrapperで、Marioが使う `PlayerStateRunHakoniwa2D3D` とは別クラスなので、Sideflip条件の根拠にはならない。

RE裏付け: 一致（Decomp PR #1327）。— 元ソース: [PlayerStateJump.cpp L864–901（`exeJumpBack`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L864-L901) / [L1004–1049（`exeJumpTurn`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L1004-L1049)

[Wiki] <https://smo.wiki/Backflip>（rev 10846）: 静止してcrouch中にJump（移動中ならLJ）。高さ**496u固定**（Sideflip・Vaultと同じ、hold無関係）。少し後ろへ動き、stickで水平移動量を変えられる。→ 高さ496・初速32/重力1.0・延長なしと一致。Wikiの用途: 頭上の張り出しを越える、壁から距離を取る。静止からはBackflip、移動中はSideflipが向く。

[Wiki] Braking <https://smo.wiki/Braking>（rev 12806, 2026-10-06）/ Sideflip <https://smo.wiki/Sideflip>（rev 10848）:
- Run中に**stickを離す**か、**stickをFacingから95°以上**離すと即座にbrakeが始まる（減速 **1.4 u/fr²**、brake animationは1f後から）。95°はvelocityではなく**Facing基準**。
- 序盤でstickを離した場合: **11f** brakeした後、残りの速度を一気に失う。
- stickを95°以上に保った場合: Marioは即座に180°向きを変え（内部名 **"Turn"**）、**13f後**に逆方向へ走り出す。
- **brake中にstickを後ろへ入れたままJump → Sideflip**。brakeの途中で一度後ろを入れていれば、Jump時点で後ろを入れていなくてもSideflipになる「らしい（apparently）」とWikiは書く。brake中ずっとneutralなら通常Jump。
- brakeはcoyote time中にも起こる。**iceではbrakeしない**（通常のrunning減速 0.1167 のみ）。
- sharp RCのhook時、通常は14 u/fr失うが、そのframeにbrakeすると1.4 u/frしか失わない。
  - RE裏付け: 一致（14 u/fr の側）[Game code推定] — RCのhookは地上CTのstep 15で地上移動へ切り替わる瞬間で、velocityがFacingの後ろ側（90°超）なら目標0として1 frameで14減る（§12.3「hookの正体」）。1.4に抑える側は地上CT自身のbrake処理で説明できる（§12.3）。

    → [Game code 1.0.0]（`updateNormalMove`、地上CTのconstructor）: 1.4 にするのは Run の Brake nerve ではなく、**地上CT自身の地上移動（step 15以降）の brake の枝**。地上CTは地上移動を BrakeFrame 10・「移動方向 = 旋回後のFacing」で作るので、§3.1.1 の表の2行目（stickが旋回後のFacingから95°以上、かつ velocityがFacingの後ろ側）がそのまま効く。この枝では速度を**前frameの速度の向きのまま** `14 / 10 = 1.4` 減らすだけで、Facingの方へ向け直さない。stickを95°未満にしていると表の5行目（目標0・1frameで14減）になる。したがって hook のframe（step 15）にstickをFacingから95°以上（後ろ側）へ入れておけば、失うのは1.4で、速度の向きも保たれる [Game code推定: Wikiの「そのframeにbrakeする」とこの入力の対応]。§12.3 の「hookのframeにRunのBrakeへ入る経路」の追記も参照。
    → [romfs 1.3.0 + Game code 1.0.0]（§12.3 の追記）: hook の frame（地上CTの step 15）には、どの種類の地上CTでも Mario はまだ地上CTの state にいる（地上CTの anim は最短でも振りの1投目の17 frame）。したがって「hookのframeにbrakeすると1.4」は常にこの地上CT自身の brake の枝で、Run の Brake nerve を経る経路は無い [Game code推定: 経路が他に無いことから]。
    元ソース: [re100 `updateNormalMove` L1376（stickの逆向き判定）・L1474–L1491（BrakeFrameの選択と減速）・L1505（向きを保つ枝）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L1376-L1505) / [bulk `PlayerStateSpinCap` のconstructor L78380–L78454（`setup(14, 3, 40, 120, 10, …)`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L78380-L78454)

- Sideflipの横移動は直前に入れたstick反転方向へ少し動く。高さは固定496（hold無関係）。

[Game code 1.0.0]（`PlayerStateRunHakoniwa::exeRun` / `exeBrake` / `exeTurn`、`PlayerActionGroundMoveControl::updateNormalMove`、`PlayerActionTurnControl::update`）Run stateの中には Run・Brake・Turn・RunAfterTurn・Pivot・WallPush の nerve があり、brake関係は次の順に進む。

**Brakeに入る条件**（Run nerve、毎frame）:
1. stickを離した、または stickが**Facingから95°以上**（`isOppositeDir`: `dot ≤ −sin 5°`）。95°以上の判定は、直近5frameのstickの回転の平均が **1°/fr以下**（または前frameに入力が無い・前frameから70°以上跳んだ）のときだけ立つ。**stickを滑らかに回して（平均1°/frより速く）95°を越えた場合はBrakeにならず旋回する**（§3.1.2の45°以上の枝）。
2. brake-on counterが10（「速さ7超を10frame」経験済み、§3.1.1）。
3. そのframeの減速（1.4）後の速さが `RunBorderSpeed − RunBlendRange` = 8 − 2 = **6** を超えている [Game code 1.0.0]（1つ目のgetterはGhidraが定数をシンボル名に置き換えていたもので、呼んでいる仮想関数の位置は `getRunBorderSpeed`（8）と一致する。以前は対になる `RunBlendRange` から推定していた）。

2を満たさなければ速さはそのframeに −14（実質停止）で、stickが95°以上なら Pivot（§6.1）、離していれば Run終了（Wait）。3を満たさなければ速さを 1.4 減らして Run終了。

**Brake nerve**（毎frame `rs::moveBrakeRun(…, NormalMaxSpeed 14, NormalBrakeFrame 10, GravityMove 7, …)`。減速 14/10 = **1.4** [Game code 1.0.0]（`rs::moveBrakeRun`、下。Run nerve側のbrake（`updateNormalMove`）の 1.4 も [Game code 1.0.0]）。Brake開始時のFacing方向へ滑る）:

[Game code 1.0.0]（`rs::moveBrakeRun`）地面に沿った速さを `NormalMaxSpeed / NormalBrakeFrame` = **1.4** ずつ減らし（0未満にしない）、Brake開始時のFacingを今の地面に沿わせた向きに、その速さ − 法線 × `GravityMove` 7 の速度を作る。stickの向きは速度に効かない。

```cpp
s = |地面に沿った速度|;  out = s;            // 減速前の速さを出力（RunAfterTurnの V に使う、§3.1）
s = max(brake(s, NormalBrakeFrame 10, NormalMaxSpeed 14), 0);   // −1.4
dir = normalize(alongVectorNormalH(Brake開始時のFacing, 前の法線 → 今の法線));
velocity = s * dir − 法線 * GravityMove 7;
```

| そのframeのstick | 遷移 |
|---|---|
| 深く倒している（`isMoveDeepDown`）かつ Brake開始時のFacingと**90°未満** | すぐ Run nerve へ戻る |
| 深く倒している かつ 90°以上 | step 5（`BrakeTurnStartFrame`）以上なら **Turn** へ。それまではBrake継続 |
| 深く倒していない（離した・浅い） | step 10（`NormalBrakeFrame`）で Run state終了（→ Wait）。それまでBrake継続 |

- Wikiの「序盤でstickを離した場合 **11f** brakeした後、残りの速度を一気に失う」: step 0〜10 の11回 `moveBrakeRun` を実行し、step 10 で state を終える → 11f。一致。
- **Turn nerve**: 最初のframeにFacingをBrake開始時の向きの**真逆**へ向け、animation（`Turn`）が終わるまで同じ減速で滑る。終わったframeに `velocity = V × 0.5`（`V` は §3.1 RunAfterTurn の注記）で新しい向きへ走り出し、RunAfterTurn nerve（30frameの間上限 `V`）へ。
- Wikiの「stickを95°以上に保つと **13f後**に逆方向へ走り出す」の13fは、`Turn` nerve単体の長さと一致する（下の実測）。反転入力から走り出しまでは19f。
  - [romfs 1.3.0]（`ObjectData/PlayerAnimation.szs` 内 `PlayerAnimation.bfres` のskeletal animationのframe数）`Turn`・`DashTurn` は **12frame**、`Brake`・`DashBrake` は **5frame**。`exeTurn` は最初のframeにanimationを始め、`isAnimEnd` が立ったframeに走り出す [Game code 1.0.0]。frameCount N のanimationは step 0〜N の **N+1 frame** 続く（`HipDropStart` 24 → 空中停止25f、`SquatEnd` 13 → 14f で一致）ので、Turn nerveは **13frame**。Brakeの最短6frameと足すと **19f** になる。渡すanimation名はdecompileで文字列が読めないが、候補の `Turn` / `DashTurn` はどちらも12frame。
  - → 解決 [実測 1.3.0]（エミュ + LunaKit、`DevTestShapesStage` 平地・`abs_joystick`、実機計測は未）:
    - **全速（`vx = -14.0`）から真逆へフル反転（反転入力 frame を `t = 0`）**: `t = 0` は `exeRun` 側で −1.4 減速（`-12.6`、`ang = 270°`）して `Brake` へ遷移（Wiki「brake animationは1f後から」と一致）→ `t = 1..6` の **6f** が `Brake` nerve（step 0〜5、`-11.2 → -4.2`、`ang = 270°`）→ `t = 7`（`Turn` step 0）に **Facing が即座に 180° 反転（`270° → 90°`）** し、`t = 7..18` の 12f は減速継続（`-2.8 → -1.4 → 0.0`）→ **`t = 19`（`Turn` step 12 = `Turn` 13f 目）に `vx = +7.0`（`14 × 0.5`）で逆方向へ走り出し**、`t = 20` から `RunAfterTurn` で加速（`7.537 → … → 14.0`）。したがって反転入力 `t = 0` から走り出し `t = 19` までは **19f 経過（20f 目、`exeRun 1f + Brake 6f + Turn 12f`）**、`Brake` nerve 開始 `t = 1` からでも 18f 経過（`Brake 6f + Turn 13f` の 19f 目）だが、**Facing 反転の `Turn` 開始 `t = 7` から数えると 12f 経過・13f 目（`Turn` nerve 単体 13f）** に走り出す。コード（1.0.0）+ `[romfs 1.3.0]` と完全一致し、Wiki の「13f後」は `Turn` nerve 単体の長さ（13f）と整合する。
    - **全速（`vx = -14.0`）から stick 離し（入力 frame を `t = 0`）**: `t = 0` に `exeRun` 側で −1.4（`-12.6`）→ `t = 1..11` の **11f** が `Brake` nerve（step 0〜10、`-11.2 → 0.0`、`t = 11` で `PlayerStateWait` へ遷移）→ `t = 12` から `Wait`（`vy = -3.0`）。`Brake` nerve 11f（`NormalBrakeFrame` 10）もコード・Wiki と完全一致。
  - 元ソース: [re100_all.c `PlayerStateRunHakoniwa::exeTurn`（L8762–8833）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L8762-L8833)
- BrakeからTurnへ移るためのstickの深さ
  → [Game code 1.0.0]（`PlayerInput::isMoveDeepDown`）: **生のstickの長さ > 0.8**（`|stick|² > 0.64`）、かつ入力無効でなく、stickが動いている判定（`isMove`、長さ0.1以上）。Brake中にstickを後ろへ入れても長さ0.8以下ならTurnにもSideflipにもならず、step 10でRunを終える。生のstick値を使うので、STASの√2入力は「閾値を超えやすい」以上の差を生まない（§25.1.1）。
  - 元ソース: [bulk `PlayerInput::isMoveDeepDown` L53195–L53239](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L53195-L53239) / [bulk `PlayerInput::isMove` L53181–L53194](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L53181-L53194) / [bulk `PlayerInput::update` L51933–L52144（`isMove` は長さ0.1以上）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L51933-L52144) / [bulk `rs::moveBrakeRun` L107565–L107618](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L107565-L107618) / [master PlayerActionFunction.cpp L13–27（`brake`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerActionFunction.cpp#L13-L27) / [master file_list.yml（vtable位置の対応）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/data/file_list.yml#L132-L135)
  - RE裏付け: 一致（Wiki Braking の 1.4 u/fr²、stickを離すと11f）。Wiki記載なし: 0.8の閾値。

元ソース: [re100 `PlayerActionTurnControl::update` L2346–L2460（stick回転の平均と95°の判定）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L2346-L2460) / [re100 `updateNormalMove` L1450–L1493・L1626–L1635](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L1450-L1493) / [re100 `exeRun` L8604–L8676](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L8604-L8676) / [re100 `exeBrake` L8679–L8759](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L8679-L8759) / [re100 `exeTurn` L8762–L8831](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L8762-L8831)

RE裏付け: 一致（95°はFacing基準、1.4、11f、iceではbrakeしない）。13fは `Turn` nerve単体の長さで一致し、反転入力から走り出しまでは19f（上の実測）。Wiki記載なし: stickを滑らかに回すとBrakeにならないこと、Brakeに入るには「7超を10frame」と「速さ6超」が要ること。

[Game code 1.0.0]（master `PlayerCounterQuickTurnJump`、Matching）Sideflipの受付には専用のcounterがある。

```cpp
update(): if (QuickTurn trigger が立った) counter = QuickTurnJumpFrame;   // 20
          else counter = max(counter - 1, 0);
isEnableTurnJump(): QuickTurn trigger が立っている || counter > 0;
```

- このcounterは毎frame、state処理の後に更新され、Run state（`PlayerStateRunHakoniwa2D3D`、引数にこのcounterを受け取る）がSideflip（turn jump）を試すときに読む。
- QuickTurn triggerが立ったframeから **20 frame** の間（triggerのframeを含めて約21 frame）はcounterが有効で、Jumpの時点でstickが後ろに入っていなくてもSideflipできる。ただしRun stateの中でこのcounterを読むのはPivotだけで、Brake / Turn には効かない（下の `tryTurnJump`）。
- QuickTurn triggerを立てる処理と、Run側の `tryTurnJump` は1.0.0 Ghidra decompileで読んだ（下）。

元ソース: [master PlayerCounterQuickTurnJump.cpp L12–21](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerCounterQuickTurnJump.cpp#L12-L21) / [master PlayerConst.cpp L80](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L80) / [LunaKit RE `s/movement.s` L1267–1268（毎frameの更新）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/s/movement.s#L1267-L1268)

RE裏付け: 差異（Wikiの "apparently" の部分は20 frameの猶予では説明できない。**Turn中は無条件でSideflip**で、20frame猶予を使うのは**Pivotだけ**。"apparently" はTurn nerveの無条件Sideflipで説明できる。下の [Game code 1.0.0]）。

[Game code 1.0.0]（`PlayerStateRunHakoniwa::tryTurnJump`、`PlayerStateRunHakoniwa2D3D::tryTurnJump`、`exeRun` / `exeBrake`）Run stateでJumpしたとき、Sideflip（turn jump）になるかはそのframeのnerveで決まる。

| nerve | Sideflipになる条件 | 向き |
|---|---|---|
| **Brake**（Turnの最初のframeも同じ） | そのframeにstickを**深く倒し**（`isMoveDeepDown`）、かつ **Brake開始時のFacingから90°以上**（`dot ≤ 0`） | 今のFacingの逆 |
| **Turn**（2frame目以降） | **無条件**（stickは関係ない） | 今のFacing（反転済み） |
| **Pivot** | QuickTurn counterが有効（下）かつ Pivotの目標方向が Pivot開始時のFacingから90°以上 | Pivotの目標方向（stick方向） |
| Run / RunAfterTurn / WallPush | ならない（通常Jump） | — |

外側の `PlayerStateRunHakoniwa2D3D::tryTurnJump` は「2D3DのRun nerve かつ 渡された判定（Jump入力の判定と推定）が真」のときだけこれを呼ぶ（→ [Game code 1.0.0]: actorの `exeRun` が渡すのは `mJudgePreInputJump`（Jumpの先行入力）。— 元ソース: [bulk `PlayerActorHakoniwa::exeRun` L33855–L34140](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L33855-L34140)）。

**QuickTurn trigger を立てる所**（`exeRun`）: Run nerveにいる間、stickを深く倒しているframeは counter を+1（上限 `RunDeepDownFrame + RunDeepDownMargine` = 20）、そうでなければ −1。Run nerveの最初のframeに0へ戻す。この counter が **`RunDeepDownFrame` 10 以上**のときに、
- Pivotへ移るframe、
- 止まってRunを終えるframe（stickを離して速さ0）、
- stickを離した／逆へ入れたが速さが6以下でBrakeに入れず、Runを終えるframe

に QuickTurn trigger を立てる。triggerから20frame（`QuickTurnJumpFrame`）は counter が有効（`PlayerCounterQuickTurnJump`、上記）。**Run stateの中でこのcounterを読むのはPivotだけ**で、Brake / Turn のSideflipはcounterを使わない。

TAS向けの帰結:
- **最低速度**: Brake / Turn経由のSideflipは、Brakeに入れる速さ（brake-on counter 10 かつ 速さ6超、上のBrake条件）が必要。それ未満で切り返すとPivotになり、PivotからのSideflipは「Run nerveでstickを深く倒したまま10frame以上」の後に限られる。静止から逆へ倒してすぐのPivotではcounterが足りずSideflipにならない。
- Wikiの「brakeの途中で一度後ろを入れていれば、Jump時点で後ろを入れていなくてもSideflipになる（apparently）」は、**後ろを6frame以上（Brakeのstep 5まで）深く入れてTurnに入った後なら、stickに関係なくSideflip**、という形で説明できる。Brake中（Turn前）にstickを戻すと、そのframeのJumpは通常Jump。

元ソース: [re100 `PlayerStateRunHakoniwa::tryTurnJump` L8318–L8376](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L8318-L8376) / [re100 `PlayerStateRunHakoniwa2D3D::tryTurnJump` L8908–L8926](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L8908-L8926) / [re100 `exeRun` L8604–L8676](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L8604-L8676) / [re100 `exeBrake` L8731–L8757](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L8731-L8757)

RE裏付け: 一致（「brake中にstickを後ろへ入れたままJump → Sideflip」、「brake中ずっとneutralなら通常Jump」）。差異: 既存の推定「"apparently" = QuickTurnJumpの20frame猶予」は、Brake / Turn では成り立たない（20frame猶予はPivotでだけ使う）。`isMoveDeepDown` の閾値は |stick| > 0.8（上、[Game code 1.0.0]）。


codeの「Run中の切り返し（turn）中にJump」とWikiの「brake（Turn）中にJump」は一致。Sideflipになる最低速度、Turn中の受付、"apparently"部分の条件は上の [Game code 1.0.0] で解決（Wiki記載なし）。`isMoveDeepDown` は生のstickの長さが0.8以下なら成立しない。Brake 6f と Turn 13f の内訳は上の [実測 1.3.0] を参照。

元ソース: [LunaKit RE `re-batch2/player-physics/states.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/states.md) §3.2（種別14 = Backflip、16 = Sideflip）・§4 / [LunaKit RE `re-batch2/player-physics/rocket-flower-continuous-triple-jump.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/rocket-flower-continuous-triple-jump.md) §3.3「使えないもの」 / [LunaKit RE `re-batch2/player-physics/PlayerConst_table.tsv`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst_table.tsv)

---

## 4. Vertical Jump Physics

### 4.1 A/B hold

[Movement Data]

Single / Double / Triple / CRJでは、A/Bをholdしている間（最大10f）はvertical velocityが一定。**releaseした時点、または10f経過後からgravityが開始**する。

したがって「button holdでgravityが弱くなる」より、**最初の1〜10fはvY固定**と理解する方が正確。

[Game code 1.0.0]（`PlayerActionAirMoveControl::update`）hold延長は「重力を足さない」処理で、counterを毎frame+1し（上限 `ExtendFrame+1`）、`holding && counter ≤ ExtendFrame` の間は重力を加えずにJump buttonのholdを再確認する。releaseを検出したframeは**まだ重力なし**で、holdingがfalseになり**次のframeから重力**。押し直しても延長は戻らない。

- `ExtendFrame` 既定値 **10**（Single / Double / Triple / RF jump / CRJ）。
- 踏みつけ・Cap jump・Spin Jump等の特殊jumpは延長 **0**（初frameから重力）。例外: **上昇中に起きた通常の踏みつけ（種別4）は延長10**で、通常jumpの式を使う（§4.4の表 [Decomp PR #1327 / Matching]）。
- 落下速度上限 `FallSpeedMax` 既定値 **35**。

[Game code 1.0.0]（`setup` が `holding = extendFrame > 0` にすることを Ghidra decompile で確認）延長0のjumpでは初frameから重力が掛かるため、Movement Dataの「Initial vY」はPlayerConstの跳躍力から重力を1回引いた値になる（例: Backflip 32−1 = **31**、GPJ 40−1.5 = **38.5**、Spin Jump 20−0.4 = **19.6**、Dive 28−2 = **26**、LJ 12−0.48 = **11.52**）。延長ありのjump（Single/Double/Triple/CRJ/RF）はPlayerConst値がそのままInitial vYになる。対応表はAppendix B-2。

```cpp
// PlayerActionAirMoveControl::update（Jump stateの縦方向）
counter = min(counter + 1, extendFrame + 1);           // extendFrame = PlayerConst ExtendFrame（既定10、特殊jumpは0）
if (holding && counter <= extendFrame) {
    holding = forceHold || (hack ? rs::isHoldHackJump() : mInput->isHoldJump());  // このframeは重力を足さない
} else {
    al::addVelocityToGravity(actor, gravity);           // 離した次のframe / 延長切れから重力
}
```

[Game code 1.0.0]（Ghidra decompile、`setup` / `update`）+ [Decomp PR #1327 / Matching]（Jump state は最初のframeに `setup` → 同じframeに `update`）: `setup` は `counter = 0`、`holding = (extendFrame > 0)` にする。jump の step 0 から `update` が走るので、step k の `counter` は k+1 になり、**重力を足さないのは step 0 〜 extendFrame−1 の最大 `extendFrame` frame**（既定10）。holdの確認はそのframeの判定に使われ、離したframe自身はまだ重力なし（1 frame 遅れ）。

| ボタンの状態 | 重力なしのframe（step） | 重力の開始 |
|---|---|---|
| jump の step 0 で既に離している | step 0 だけ（1 frame） | step 1 |
| step r で初めて離れた（1 ≤ r ≤ 9） | step 0〜r（r+1 frame） | step r+1 |
| step 9 まで押し続けた | step 0〜9（10 frame） | step 10 |

Jump の step 0 は入力frame F の次のframe（§8.2.1 と同じ）なので、**F から k frame（1 ≤ k ≤ 10）押すと、vY一定のframeは k frame**（初速のframeを含む）になる。Movement Data の「hold 1〜10」「最大10f」と1対1で対応し、`n+1` にはならない。延長0のjump（`holding` が最初から false）は step 0 から重力が掛かる。

RE裏付け: 一致（Movement Data「holdしている間（最大10f）はvY一定」、hold k frame = vY一定 k frame）。元ソース: [`setup` の `holding` / `counter` L172–L177](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L172-L177) / [`update` のhold延長 L321–L342](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L321-L342) / [PlayerStateJump.cpp L585–L652（setup の後に同じframeで update）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L585-L652)

メンバー名（`counter` / `holding` / `extendFrame`）はLunaKit REの呼び方。decomp（PR #1327）では未命名なので、統一する対象は無い。

[Decomp PR #1327 / Matching] Jump中（最初のframe以外）に天井に当たる、または下からの頭突き（`isOnUpperPunchHit`）が起きたframeに `setExtendFrame(0)` されるので、hold中でも延長はそこで終わり、以後は重力が掛かる（同時にTJ chainも切れる。§4.5.1）。— 元ソース: [PlayerStateJump.cpp L621–643](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L621-L643)

RE裏付け: 一致（[Movement Data] の「holdしている間（最大10f）はvY一定、release後から重力」）。可変Jumpはreleaseではなくhold判定。— 元ソース: [LunaKit RE `re-batch2/player-physics/states.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/states.md) §3.5 / [LunaKit RE `re-batch/player-input/TAS-quickref.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/TAS-quickref.md) §3（release判定の全リスト） / [LunaKit RE `re-batch2/player-physics/PlayerConst_table.tsv`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst_table.tsv)

### 4.2 Single Jump

`v`はjump開始時にMarioがFacingしている方向へのhorizontal velocity成分で、total horizontal speedではない。

- `v > 14`: initial vY **19.5**、height max312 / min136.5。
- `3 < v < 14`: `vY = 17 + 5/22(v-3)`、height max258〜312 / min105〜136.5。
- `v < 3`: initial vY **17**、height max258 / min105。

[Decomp PR #1327 / Matching] `v` は正確には `|mVelocityFront|`（Facing軸へのvelocityの符号付き射影の長さ）。水平速度の大きさではなく、Facingに直交する横速度は効かない。詳細は§4.3。

RE裏付け: 一致（`17 + 5/22(v−3)` = `calcJumpSpeed(v, 3, 14, JumpPowerMin 17, JumpPowerMax 19.5)`）。v の定義は §4.3 のRE裏付けを参照。— 元ソース: [LunaKit RE `re-batch2/player-physics/states.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/states.md) §3.3

### 4.3 Double Jump

- `v >=14`: vY **21**、height max346.5 / min157.5。
- `3 < v <14`: `vY = 19.5 + 3/22(v-3)`。
- `v <=3`: vY **19.5**、height max312 / min136.5。

[Game code 1.0.0]（`PlayerStateJump::appear` / `PlayerActionFunction::calcJumpSpeed`）通常jumpの初速は

`vY = pMin + (pMax - pMin) * clamp((clamp(v, 3, 14) - 3) / (14 - 3), 0, 1)`

| 段 | pMin | pMax | 重力 |
|---|---:|---:|---:|
| 1段目 | `JumpPowerMin` 17 | `JumpPowerMax` 19.5 | `JumpGravity` 1.5 |
| 2段目 | `ContinuousJumpPowerMin` 19.5 | `JumpPowerMax2nd` 21 | `JumpGravity2nd` 1.5 |
| 3段目 | `ContinuousJumpPowerMin` 19.5 | `JumpPowerMax3rd` 25 | `JumpGravity3rd` 1.0 |
| RF中（段に関係なく） | `JumpPowerForceRun` 18 | 18 | `JumpGravityForceRun` 1.0 |
| CRJ（Cap catch直後） | `JumpPowerCapCatch` 22（固定） | — | `JumpGravityCapCatch` 1.3 |
| 2D area | `JumpPowerMin2DArea` 23.5 | `JumpPowerMax2DArea` 27.5（border速度 12 / 18） | — |

（数値はPlayerConst既定値。3 / 14 は `NormalMinSpeed` / `NormalMaxSpeed`。）

- `v` は**Facing軸へのvelocity projection（`mVelocityFront`）の長さ**。Facing逆向きのvelocityでも長さとして効く。Facingは地面法線に沿わせたfront方向。§4.2の「Facing方向のhorizontal velocity成分」と一致し、Movement Dataの `17 + 5/22(v-3)`、`19.5 + 3/22(v-3)` はこの式そのもの。
- 判定の優先順は **CRJ（cap catch直後）→ RF（ForceRun）→ 段数**。CRJはDouble/Tripleの段より先に判定されるので§8.9「CRJが優先」と一致する。CRJになる猶予は catchしたframeとその後10 frame（`EnableActionFrameCapCatch`、§8.9）[Game code 1.0.0]。
- 段数を使うjump種別はSingle/Double/Triple系（通常jump、高速dash中jump、2D crouch jump）だけ。Backflip（32/1.0）、Sideflip（32/1.0）、GPJ（40/1.5）、Spin Jump（20/0.4）、Cap jump等は種別ごとの固定値。
- Mini（8bit等の小型model）は段数を数えない。

元ソース: [LunaKit RE `re-batch2/player-physics/states.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/states.md) §3.3（通常jumpの力と重力）・§3.5（CRJ判定が先） / [LunaKit RE `re-batch2/player-physics/rocket-flower-continuous-triple-jump.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/rocket-flower-continuous-triple-jump.md) §3.2（RF中の `JumpPowerForceRun` 優先）

[Decomp PR #1327 / Matching] + [Game code 1.0.0]（master `PlayerActionVelocityControl` のコンストラクタ、Matching）: 通常jumpの初速に渡す `v` は `calcVelocityFrontSpeed()` = `PlayerActionVelocityControl(actor, collider).getVelocityFront().length()`。コンストラクタは、Facing（`calcFrontDir`）を「接地中なら地面法線、非接地なら −gravity」に垂直な面へ沿わせて正規化した軸を作り、velocityをその軸へ `parallelizeVec` で射影したベクトルを `mVelocityFront` に入れる。

```cpp
// PlayerStateJump（PR #1327）
v = PlayerActionVelocityControl(actor, collider).getVelocityFront().length();   // = |mVelocityFront|
mJumpPower = PlayerActionFunction::calcJumpSpeed(v, NormalMinSpeed, NormalMaxSpeed, pMin, pMax);
```

- したがって **`v = |mVelocityFront|`** で、水平速度の大きさではない。Facingと逆向きの速度も長さとして効き、Facingに直交する横速度は効かない。斜面上では軸が斜面に沿うので、斜面方向の速度成分がそのまま入る。
- 射影の前に `appear()` で velocity が次の順に加工され、`v` は加工後の値を使う: (1) 着地直後（`isJustLand`）なら velocity を地面に沿わせ直す、(2) 2Dしゃがみjump（種別15）の天井すべり処理、(3) `scaleVelocityInertiaWallHit(0.25, 1.0, …)`（壁接触時の慣性減衰）。
  - 壁に触れた次のframeの減速の条件 [実行log 1.3.0]: 水平速度の向きと壁の水平法線の内積が **−0.5 未満（壁の正面から60°以内）** のときだけ、水平速度を1/4（下限1、上限14）にする。斜めに当たって押し戻されただけでは減速しない。壁に触れたまま着地して先行入力でjumpすると、着地側の更新と次のjumpの `appear()` で **2回** 減速する。根拠: [tools/smo_physics の照合](tools/smo_physics/README.md#滝の国の雲と-tree-triple-の照合)。
  - 着地せずに始まるjump（Vault・Cap Bounceなど）の射影には、地面の法線の代わりにMarioの体の上方向を使う [実行log 1.3.0]。
- [Game code 1.0.0] `rs::calcGroundNormalOrGravityDir`（masterに未実装）は、`isCollidedGround` なら地面法線、そうでなければ −gravity（同名の `al::calcGroundNormalOrGravityDir` と同じ形、§2.7）。

RE裏付け: 一致（Decomp PR #1327）。差異として、LunaKit RE資料は `v` を「`PlayerActionVelocityControl` が作る水平速度（重力方向を除いた成分）」[推定] としていたが、decompではFacing軸射影である。

元ソース: [PlayerStateJump.cpp L50–53（`calcVelocityFrontSpeed`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L50-L53) / [PlayerStateJump.cpp L98–120（velocityの前処理）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L98-L120) / [PlayerStateJump.cpp L382–384（初速の計算）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L382-L384) / [master PlayerActionVelocityControl.cpp L10–32](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerActionVelocityControl.cpp#L10-L32)

### 4.4 Triple Jump

[Movement Data]

- initial vY **25 u/fr**。
- max height **550u**、min **325u**。
- gravity: A/B hold中0、終了後1。
- peak frame `24 + x`（`x`=A/B hold 1〜10f）。

[Movement Data] TJ上昇中にenemy bounceすると、**もう一度TJ扱いのbounceを得る**例があり、vYは元TJより低くなり、**19.5 u/frまで**落ち得る。

[Game code 1.0.0]（`PlayerStateJump::appear`、踏みつけjump種別）Jump中の踏みつけはJump stateを**着地なしで再初期化**するので、chain（`count`、`timer`）は消費されない。

- **下降中の踏みつけ**（velocityが重力方向）: 非hold **20** / hold **25**、重力 **1.75 / 1.0**、延長0（`TrampleJumpPower` / `TrampleHighJumpPower` 既定値）。animationは`count == 2`なら"Jump3"だが物理は踏みつけ値。
- **上昇中の踏みつけ**: 移動入力があればhorizontal velocityを ×`TrampleRisingBrakeVelH`（既定 **0.3**）した後、**通常jumpの経路**で初速を計算する。`count == 2` ならTJの式 `19.5〜25` を減速後のspeedで評価する。

[Decomp PR #1327 / Matching] 種別 4（通常の踏みつけ）/ 11（高い踏みつけ）の分岐は `velocity · gravity < 0`（= 上昇中）かどうかで決まる:

| | 上昇中（vel·g < 0） | 下降中・水平（vel·g ≥ 0） |
|---|---|---|
| 速度の前処理 | 移動入力あり: 重力方向以外を ×`TrampleRisingBrakeVelH`（0.3）/ **入力なし: velocity全体を0** | 入力なし: velocity全体を0（入力ありはそのまま） |
| 種別4 | 通常jumpの式（`calcJumpSpeed(|mVelocityFront|, …)`、段数・RFの規則どおり）、延長 `ExtendFrame`（10） | hold: `TrampleHighJumpPower` / `TrampleHighGravity`、非hold: `TrampleJumpPower` / `TrampleGravity`（2D modelは各2D値）、延長0 |
| 種別11 | `TrampleHighJumpPower` / `TrampleHighGravity`、延長0 | 同左（holdに関係なく高い方） |

- 3段目かどうかの判定（§4.5.1）は、この減速より**前**の velocity で行われ、初速の計算は減速**後**の `|mVelocityFront|` で行われる。したがって上昇中の踏みつけで3段目に入っても、×0.3 で `v` が下がってTJ初速は下限19.5側へ寄る。移動入力なしなら `v = 0` で初速は各段の下限。Movement Dataの「TJ上昇中のenemy bounceでもう一度TJ扱い、vYは19.5まで落ち得る」は、この経路で説明できる。
- 種別 7（NPC等の踏み台、`ObjLeapFrogJumpPower(High)`）、6（GP踏みつけ）、8 / 9（Cap jump 地上 / 空中）、10（**Dive CB**。`HeadSliding` 中にCappyへ当たった時）も延長0。

RE裏付け: 一致（Decomp PR #1327。上昇中踏みつけでTJ初速が19.5側へ寄る説明）。— 元ソース: [PlayerStateJump.cpp L237–293](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L237-L293)

RE裏付け: 一致（25 / 重力1.0 = `JumpPowerMax3rd` / `JumpGravity3rd`、延長10）。上昇中踏みつけの経路も一致。— 元ソース: [LunaKit RE `re-batch2/player-physics/states.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/states.md) §3.2–§3.3 / [LunaKit RE `re-batch2/player-physics/rocket-flower-continuous-triple-jump.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/rocket-flower-continuous-triple-jump.md) §4.2（踏みつけ経路）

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

RE裏付け: 一致（45°×2段階、9f超でclear、False Tripleでもchain消費）— §4.5.1。差異: 速度閾値はRE上 `NormalMaxSpeed × 0.99` = 13.86（Wiki 13.84）。3段目の向きの比較対象は `mVelocityFront`（Facing軸射影）の水平成分の向きで、Decomp PR #1327で確認した（§4.5.1）。— 元ソース: [LunaKit RE `re-batch2/player-physics/states.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/states.md) §3.3–§3.4

#### 4.5.1 連続Jumpのcode model

[Game code 1.0.0]（`PlayerContinuousJump` / `PlayerStateJump::appear` / `PlayerStateJump::tryCountUpContinuousJump`）

段数は `count`（0/1/2）、地上猶予は `timer`、前回方向は `lastDir`（**前回着地時のhorizontal velocity方向**）で管理される。判定は「着地時」と「踏み切り時」の2か所。

**着地時**（Jump stateが固体地面への着地で終わったときだけ）:

| 条件 | 結果 |
|---|---|
| このjumpが「数えるjump」でない / 2D model | chainをclear |
| `count == 0` | 無条件に `count = 1`、`lastDir = 着地時velocity方向` |
| `count ≥ 1` | **このjumpの初速 ≥ `JumpPowerMax`×0.99（既定 19.305）** かつ **着地時velocity方向と`lastDir`の角度 ≤ 45°（Moon 90°）** なら `count = (count+1) % 3`、`lastDir`更新。満たさなければclear |

**踏み切り時**（Jump stateの初期化）:

- jump種別が jump-code床 / Sideflip / 一部の特殊jump、またはMiniなら数えず、chainをclear。
  - [Decomp PR #1327 / Matching] 数えない種別は 1（`JumpObjectReaction`、jump-code床）・13（**Spin Flower**、`JumpSpinFlower` nerve）・16（Sideflip、`JumpTurn`）の3つ。差異: LunaKit RE資料は種別13を「しゃがみ系 `SquatJumpPower`」[推定] としていたが、decompでは13はSpin Flowerで、`SquatJumpPower` を使うのは14（Backflip）だけ。RE資料の意味付けを退ける。— 元ソース: [PlayerStateJump.cpp L122–133, L177–213](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L177-L213)
- `count < 2` なら段 = `count`（1段目 or 2段目）。
- `count == 2` なら、**`|mVelocityFront| ≥ NormalMaxSpeed × (Moon ? 0.5 : 1) × 0.99`** かつ **`mVelocityFront` の向き（±Facing）と`lastDir`の角度 ≤ 45°（Moon 90°）** のときだけ3段目。満たさなければ1段目扱いでchainをclear（False Triple）。

**地上猶予**: 毎frameの後処理で、stateがJumpなら何もしない、**Run / Waitなら `timer+1`（`ContinuousJumpTimer` 既定10でclear）、それ以外のstate（Squat、CT、Slope、Fall 等）なら即clear**。着地frameを L とすると **L+1〜L+9 のframeでJumpを始めれば連続扱い**、着地frameに先行入力Jumpが成立した場合も連続扱い [Game code 1.0.0]（frame境界の数え方は下）。

[Game code 1.0.0]（`PlayerActorHakoniwa::movement` の後処理、master `PlayerContinuousJump::update`）後処理は nerve のexeと遷移の**後**に走り、そのframeに切り替わった**新しいnerve**を見る。着地frame L に Jump stateが終わってRun / Waitへ移ると、L の後処理で `timer` = 1。L+k でJumpを決めると、その frame の後処理はJumpなので数えない。L〜L+k−1 の k 回で `timer` = k、`timer` が10になると clear なので、**Jumpを決めるframeが L+1〜L+9 なら連続**（L+9 の後処理で10になってclear）。着地frameの先行入力Jumpは `timer` = 0。§4.10 の水面走りでも同じ数え方。

[Game code 1.0.0] 1.0.0 の `PlayerStateJump::tryCountUpContinuousJump` と、3段目の判定（`PlayerStateJump::appear` の `NormalMaxSpeed × (Moon ? 0.5 : 1) × 0.99`）は PR #1327（Matching）と同じ式・定数（`JumpPowerMax × 0.99`、cos 45° = 0.70710677 / cos 90°）。`lastDir` が0 vectorなら内積は0で cos 45° 未満なので、2段目の着地で必ず clear（月面の cos 90° = 6.1e−17 でも 0 < 6.1e−17 で clear）。[Decomp PR #1327 / Matching]: 1.0.0 decompileと一致（`tryCountUpContinuousJump`・3段目の閾値）。

元ソース: [bulk `PlayerActorHakoniwa::movement` L30331–L31580](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L30331-L31580) / [master PlayerContinuousJump.cpp L7–18](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerContinuousJump.cpp#L7-L18) / [bulk `PlayerStateJump::tryCountUpContinuousJump` L71375–L71421](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L71375-L71421) / [bulk `PlayerStateJump::appear` L70500–L71194](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L70500-L71194) / [PR #1327 PlayerStateJump.cpp L468–496](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L468-L496)

Wiki条件との対応:

| Wiki / 本文の条件（§4.5） | code上の実体 |
|---|---|
| Single最終Velocity ↔ Double最終Velocity ≤45° | 2段目着地時: 着地velocity方向 vs 1段目着地時の方向 |
| TJ入力時FacingがDouble最終Velocityから≤45° | 3段目踏み切り時: `mVelocityFront`の向き（Facing軸projectionの符号付き方向）vs 2段目着地方向 |
| Backwards TJ（Facing 135〜225°） | Facingと逆向きに動いていれば`mVelocityFront`の向きは−Facingになり、それが`lastDir`と45°以内なら成立（§4.8の説明と一致） |
| Facing軸speed ≥ 約13.84 | `|mVelocityFront| ≥ 14×0.99 = 13.86`（`NormalMaxSpeed` 既定14） |
| Singleの最後のframeでmoving | 1段目着地時のvelocityが0だと`lastDir`が0 vectorになり、以後の角度判定（dot ≥ cos45°）が必ず失敗する [Game code 1.0.0]（内積0 < cos45°、上） |
| 9f超で切れる | `ContinuousJumpTimer` 10、Run/Waitの間だけ進む |

codeで新たに分かった条件:

- **2段目→3段目には「2段目の初速 ≥ 19.305」も必要**。通常のDouble（19.5〜21）は常に満たすが、**RF中のDouble（18）は満たさず、着地でchainが0に戻る**（§4.10）。
- chainはJump stateが**着地以外**（CT、GP、wall、capture等）で終わると、そのframeの後処理でclearされる。
- Backflip / GPJは直前のSquat / HipDrop stateでchainが0にclearされた後に`count == 0`の1段目として数えられるので、**Single枠には入るがDouble枠には入らない**。Sideflipは数えないjumpなのでSingle枠にも入らない。
- Jump stateに入った最初のframeで先行入力Jumpをresetするので、踏み切り前の押下は次のjumpへ持ち越されない。
- [Decomp PR #1327 / Matching] **False Triple自体は次のchainの1段目に数えられない**。3段目条件に失敗したjumpは `mIsContinuousJump = false` のまま進むので、その着地では `tryCountUpContinuousJump` が chain を clear するだけで `count` は 0 のまま（次のjumpが1段目で、その着地で `count = 1`）。種別 1 / 13 / 16 と Mini も同じ扱い。— 元ソース: [PlayerStateJump.cpp L132–161](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L132-L161) / [L468–472](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L468-L472)
- [Decomp PR #1327 / Matching] **天井に当たるとchainが切れる**。Jump中（最初のframe以外）に天井に当たる、または下からの頭突き（`isOnUpperPunchHit`）が起きると、`reflectCeiling` に加えて hold延長を0にし（§4.1）、`mIsContinuousJump = false` にする。そのjumpの着地でchainはclearされる（2段目なら3段目へ進めない）。Spin Jump・Backflip・Sideflip・Spin Flowerの各nerveも同じ処理を持つ。— 元ソース: [PlayerStateJump.cpp L621–643](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L621-L643)

[Wiki] <https://smo.wiki/Triple_jump>（rev 12975）との一致点:
- Wikiの**Double枠は「通常Double / Vault / CRJ / Spin Jump」だけで、Backflip・GPJを含まない**。Single枠にはBackflip・GPJを含む。→ codeの「Backflip / GPJはSingle枠に入るがDouble枠に入らない」と一致。
- 「Cappyが直前にreturnしているとCRJになる」「Sideflip条件を満たすとSideflipになる」→ codeの判定順（CRJ優先、Sideflipは数えないjump）と一致。
- 「9 frameを超えて地上で動く/待つとchainが切れる」→ `ContinuousJumpTimer` 10（Run/Waitで進む）と一致。

**13.84 / 13.86 について**: 1.0.0 codeの比較式は `NormalMaxSpeed × 0.99`（≥ で成立）。`NormalMaxSpeed` の実値は14（Appendix B-2 [romfs 1.3.0]: `PlayerConst.byml` が無く既定値が実値）で、Wikiのrunning cap `11r + 3`（full radius 14）とも `NormalMinSpeed + (NormalMaxSpeed − NormalMinSpeed)·r`（3 / 14）の形で一致する。閾値は **13.86** で、下の実測とも一致する。

[Wiki] <https://smo.wiki/Triple_jump>（rev 12975, 2026-10-14 時点）は **13.84 u/fr** と記載し、導出根拠は書かれていない。差異（Wiki 13.84 / 1.0.0 code `NormalMaxSpeed×0.99` = 13.86）は併記する。Moon上の条件（6.93 / 90°）と Rocket Flower 中の挙動は**Wiki記載なし**。

[実測 1.3.0]（エミュ + LunaKit、実機計測ではない。平地で直線Single → Double着地後にstick半径を微調整して定常速度 `11r + 3` で3段目踏み切り）: 閾値は **`(13.859340, 13.860011]`** の間にあり、code側の **`13.86`（`NormalMaxSpeed 14 × 0.99`）と一致**（Wikiの `13.84` より上でも不成立）。

| 踏み切り時の水平速度（直線・平地） | 場所 | 結果 | 初速 `vy` / 重力 |
|---:|---|---|---|
| `13.83483 u/fr` | `SeaWorldHomeStage`（`py = 450.000`） | False Triple（`mCount: 2 → 0`） | `19.46` / `1.5` |
| `13.84591 u/fr` | `SeaWorldHomeStage`（`py = 450.000`） | False Triple（`mCount: 2 → 0`） | `19.46` / `1.5` |
| **`13.859340 u/fr`** | `DevTestShapesStage`（`py = 0.001`） | **False Triple** | `19.47` / `1.5` |
| **`13.860011 u/fr`** | `DevTestShapesStage`（`py = 0.001`） | **Triple Jump 成立** | `24.93` / `1.0` |

```cpp
// 着地時: PlayerStateJump::tryCountUpContinuousJump（exeJump で State が kill されたときだけ呼ばれる）
if (!mIsContinuousJump || is2DModel()) { cj->clear(); return; }   // mIsContinuousJump（旧称 mCountable）
dir = normalize(verticalize(vel, gravity));                  // 着地時の水平速度の向き
if (cj->mCount == 0) { cj->countUp(dir); return; }           // 0→1 は無条件
if (mJumpPower >= JumpPowerMax * 0.99f                       // 19.305
    && dot(dir, cj->mLastJumpDir) >= (mIsEnableCapJumpSlowly ? cos90° : cos45°))   // 旧称 mIsMoon。月面ステージ（配置引数 IsMoon）で真
    cj->countUp(dir);                                        // count = (count+1) % ContinuousJumpCount(3)、timer = 0
else cj->clear();

// 踏み切り時: PlayerStateJump::appear（count を参照するだけで消費しない）
if (cj->mCount < 2) idx = cj->mCount;
else if (|mVelocityFront| >= NormalMaxSpeed * (mIsEnableCapJumpSlowly ? 0.5 : 1.0) * 0.99
         && dot(normalize(verticalize(mVelocityFront, gravity)), cj->mLastJumpDir)
            >= (mIsEnableCapJumpSlowly ? cos90° : cos45°)) idx = 2;
else { cj->clear(); idx = 0; }                               // False Triple（mIsContinuousJump = false）
// 地上猶予（movement後処理）: Jump中は何もしない / Run・Wait なら update(true)（timer++、ContinuousJumpTimer 10 でclear）/ それ以外はclear
```

元ソース: [LunaKit RE `re-batch2/player-physics/states.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/states.md) §3.3–§3.4 / [LunaKit RE `re-batch2/player-physics/rocket-flower-continuous-triple-jump.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/rocket-flower-continuous-triple-jump.md) §3.1–§3.2

[Decomp PR #1327 / Matching] 3段目の踏み切り判定は `count >= 2` のとき、`frontSpeed = |mVelocityFront|`、向き = `normalize(verticalizeVec(mVelocityFront, gravity))`（Facing軸射影の水平成分の向き、±Facing）で、`frontSpeed ≥ NormalMaxSpeed × (flag ? 0.5 : 1) × 0.99` かつ `dot(向き, mLastJumpDir) ≥ (flag ? cos90° : cos45°)` なら3段目。上のコードの `|mVelocityFront|`・「±Facingの向き」はこのソースと一致する。flagのdecomp名は `mIsEnableCapJumpSlowly`（旧称 `mIsMoon`。値はRE資料で配置引数 `IsMoon` から渡ると確認済み）、着地時に数えるかのflagは `mIsContinuousJump`（旧称 `mCountable`）、段は `mContinuousJumpCount`。

RE裏付け: 一致（Decomp PR #1327）。LunaKit RE資料の踏み切り判定の `hSpeed` / `normalize(hVel)`（水平速度、[推定]）は、decompの `|mVelocityFront|` / `normalize(verticalize(mVelocityFront))` に置き換えた。— 元ソース: [PlayerStateJump.cpp L130–161](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L130-L161)

### 4.6 TJはSingle方向から約90°まで曲げられる

[Discord観測 2025-07-02]

重要なのはDouble Jumpを**出した瞬間の方向**ではなく、各jumpの最後のvelocity。

例:

- Single末尾 0°
- Double末尾 45°
- TJ時Facing 90°

なら45°判定を2段階とも満たすため、Single末尾からほぼ直角方向へTJできる。Xiivlerの「direction you double jump doesn't matter」は、Double開始時Facing/入力自体が直接criterionではない、という意味に読む。

RE裏付け: 一致（45°判定が「2段目着地 vs 1段目着地」「3段目踏み切り vs 2段目着地」の2段階なので最大約90°）。— 元ソース: [LunaKit RE `re-batch2/player-physics/states.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/states.md) §3.4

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

現行Wikiの通常値は **13.84** なので0.02差がある。実用上は小さいが、referenceでは **Wiki 13.84 / decomp式 13.86** と分けて残す（正しいのは13.86。§4.5.1で実測済み）。Moon例外は現行Wikiに整理されていないため、final化時にcurrent decompで再確認する。

RE裏付け: 一致（Moonでは速度×0.5・cos90°、`IsMoon` は配置引数。Moonステージは別BYML `PlayerConstMoon` を読む）。— 元ソース: [LunaKit RE `re-batch2/player-physics/states.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/states.md) §3.3 / [LunaKit RE `re-batch2/player-physics/rocket-flower-continuous-triple-jump.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/rocket-flower-continuous-triple-jump.md) §3.2 / [LunaKit RE `re-batch2/player-physics/PlayerConst.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst.md) §2

### 4.8 Backwards TJと`mVelocityFront`

[Decomp PR #1327 / Matching] + [Game code 1.0.0]（master `PlayerActionVelocityControl`、Matching）: `mVelocityFront` は Facing軸への `parallelizeVec`（符号付き射影）で、Facingと逆向きのvelocityも残り、`length()` では正の量になる。3段目判定は長さ（速度）と水平成分の向き（±Facing）の両方を使う（§4.3・§4.5.1）ので、Backwards TJは「Facing軸speed条件」と矛盾しない。

RE裏付け: 一致（Decomp PR #1327）。— 元ソース: [PlayerStateJump.cpp L130–161](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L130-L161) / [master PlayerActionVelocityControl.cpp L10–32](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerActionVelocityControl.cpp#L10-L32)

### 4.9 Dive vertical timingの実用目安

[Discord practical / PlacidMink 2024-08-18]

通常Diveのvertical timingをroute比較する際の目安:

- Dive開始から **13fでpeak**。
- 開始時と同じheightまで戻るのは約 **26f**。
- terminal downward velocity自体はnormal Fallingと同じという回答だが、**Diveの方がgravityが強いためterminalへ早く到達する**。

これは2024の実用Q&A値。exact vertical table / state constantが必要な場合はMovement Data・decompを優先する。

[Game code 1.0.0] Diveのcode stateは `HeadSliding`。初速vY 28・重力2（観測26、peak13、max182）、horizontal 20（min 2.5、brake 0.5、side 0.125）でMovement Dataと既定値が一致（`HeadSlidingJump` / `HeadSlidingGravityAir` / `HeadSlidingSpeed` 等）。Dive中の遷移: 着地時に速度条件でRoll（DirectRolling、§3.10）、強制slope / 強制Roll、砂、着地して立てるならSquat、入水、pole、天井grab、**壁への激突bonk**、空中時間満了でFall。GPからのDiveは§7.6。

[Game code 1.0.0]（`PlayerStateHeadSliding::exeDive`、Matching）Dive開始frameの速度は次のように作られる。

```cpp
(vV, vH) = 速度を重力方向と水平に分ける;
dir = normalize(vH);  if (vH == 0) dir = Facing;
if (vV が下向き) vV = 0;            // 上昇中の成分は残す
velocity = dir * HeadSlidingSpeed(20) + 上 * HeadSlidingJump(28) + vV;
// 以後毎frame: moveDivingJump(accel 0, brake 0.5, max 20, min 2.5, side 0.125,
//                             gravity HeadSlidingGravityAir 2, 落下上限 FallSpeedMax 35)
```

- **水平速度は常に20に置き直される**（それまでの速さは向きだけ使う）。Diveに入るのはGP（`HipDrop`）の Start / Fall からだけで、GP開始時に速度は0にされ、GP中は重力方向にしか速度が付かない（案7）。なのでDiveの向きは通常 **Facing** になる。[Game code 1.0.0]（`PlayerActorHakoniwa::exeHipDrop`）Dive入力のframeに actor はFacingを回さない。Diveの向きはGP中のFacing（または水平速度があればその向き）。
- 縦: GP Fall中（下向き45）でも0に戻してから28を足すので、**Dive初速vYは常に28**（初frameの重力2で観測26）。
- 前方への加速度は0（stick前で速くならない）。
- 落下の上限は通常落下と同じ `FallSpeedMax` **35**、重力は **2**（既定値。通常Jumpの `JumpGravity`・空中の `GravityAir` は1.5）。PlacidMinkの「terminalは通常と同じ、重力が強いので早く着く」と一致。peak 13f・開始高度へ戻るのが約26fは、28から2ずつ減る式（26, 24, …, 2, 0）と合う。
- Dive入力（`isTriggerHeadSliding`）は Y/X の押した瞬間、**または振り（どちらかの手）**。

RE裏付け: 一致（PlacidMink 2024-08-18、terminal同じ・重力が強い）。

[Game code 1.0.0]（Ghidra decompile、`rs::moveDivingJump`）Diveの毎frameは、水平と縦を完全に分けて計算する。

```cpp
vH = verticalize(velocity, 重力);
controlDirectionalVelocity(&vH, input, accel 0, brake 0.5, max 20, min 2.5, side 0.125);  // 水平はすべてここ
vV = parallelize(velocity, 重力);
addVectorLimit(&vV, 重力 * HeadSlidingGravityAir(2), FallSpeedMax(35)); // 下向き成分が35に達するまで足す
velocity = vH + vV;
Facing を vH の向きへ SlerpQuatGrav(0.4) で近づける;
```

- 縦の `addVectorLimit` は「足す向きの成分が上限未満なら、上限までの差と足す量の小さい方だけ足す」で、既に35を超えている成分を減らしはしない。
- [Game code 1.0.0]（`rs::controlDirectionalVelocity`）水平の速度は**Facing軸の成分**と**横の成分**に分けて扱う。

  ```cpp
  front = Facing;  side = normalize(up × front);
  d = dot(front, input);                                   // input = stick（長さ0〜1）
  f = dot(velocity, front) + d * (d >= 0 ? accel : brake); // Dive: accel 0, brake 0.5
  f = clamp(f, min, max);                                  // Dive: [2.5, 20]
  velocity = (velocity の front 以外の成分) + front * f;     // 横の成分はそのまま残る
  if (input != 0) velocity += side * dot(side, normalize(input)) * sideAccel;  // Dive: 0.125
  ```

  1. **capはFacing軸の成分にだけ掛かり、横加速はcapの後に足す**。横の成分には上限が無い。Diveは毎frame Facingを速度の向きへ `SlerpQuatGrav` 0.4 で寄せる（上の `moveDivingJump`）ので、横の成分は次のframeにはFacing軸側へ移って20で切られる。1frameに残る横の成分は約0.125なので、合計は `√(20² + 0.125²)` ≈ **20.0004**。Xiivlerの「capが計算の初めに適用され、その後sideways accelが加わる」と一致。
  2. **後ろ入力のbrake**: Facing軸の成分が `0.5 × (stickの後ろ向きの成分)` ずつ減る（stickの長さに比例）。下限は2.5で、Facing方向の速さはそれ以下にならない。真後ろいっぱいなら20から14.5未満まで **12frame**（20 − 0.5×11 = 14.5 はまだDirectRolling可、12frameで14.0）。
  3. **横加速はstickの向きだけで決まる**（`normalize(input)`）。stickを少しでも横へ倒せば、倒し具合に関係なく 0.125 × sinθ（前後の加速・brakeは倒し具合に比例）。

  元ソース: [bulk `rs::controlDirectionalVelocity` L103529–L103598](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L103529-L103598) / [all `rs::moveDivingJump` L11290–L11347](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L11290-L11347) / [bulk `PlayerActorHakoniwa::exeHipDrop` L35270–L35429](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L35270-L35429)

  RE裏付け: 一致（Xiivler 2026-07-17「20 u/fr capが先、sideways accelが後」、約20.0004）。

元ソース: [`rs::moveDivingJump` L11290–L11347](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L11290-L11347) / [`al::addVectorLimit` L11529–L11587](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L11529-L11587)

元ソース: [PlayerStateHeadSliding.cpp L45–76](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateHeadSliding.cpp#L45-L76) / [PlayerConst.cpp L278（`FallSpeedMax`）・L399–404（`HeadSliding*`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L399-L404) / [PlayerInput.cpp L90–99（`isTriggerHeadSliding`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerInput.cpp#L90-L99)


[Wiki] Dive <https://smo.wiki/Dive>（rev 10902）/ Rolling <https://smo.wiki/Rolling>（rev 12734）/ Cap bounce <https://smo.wiki/Cap_bounce>:
- DiveはGPの空中animation中にX/Y（**GPを経由しないと出せない**）。高さ **+182u**（一致）。momentumを**固定値へreset**する（code既定 horizontal 20と一致）。
- Dive animationは着地までcancel不可。壁に当たるとbonk（一致）。

[Game code 1.0.0] Dive中の壁は `PlayerJudgeWallHitDown`（案1と同じjudge）だけで判定される。**壁へのずれ角 ≤ 55°（`CollisionHitDownAngleH`）ならbonk、それより斜めならbonkせず壁に沿って進む**。Diveの遷移にはledge grab（WallCatch）とwall slide（WallKeep）の判定が**無い**ので、Diveはどの角度でもwall slide・ledge grabにならない（Wikiの「Dive中を除く」と一致）。壁のcollision codeが `NoActionWall` ならbonkしない。

元ソース: [PlayerJudgeWallHitDown.cpp L18–37](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeWallHitDown.cpp#L18-L37) / [LunaKit RE `exe_flows.md` L74–75（`exeHeadSliding` の判定列に WallCatch / WallKeep が無い）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/exe_flows.md#L74-L75)

- **着地時にZL/ZRをholdしていればRoll**になる。ただし**十分な前方速度がある場合だけ**（Rollingページ。閾値の数値はWiki記載なし）。

[Game code 1.0.0] Dive着地のRollは案3のDirectRollingそのもので、**ZL/ZR hold と 水平速度 ≥ 14.5 の両方**が要る（§3.10）。Dive着地時の判定順は DirectRolling → 強制slope → 強制Roll → 砂 → 立てるならSquat → 水 → pole → 天井grab → bonk → 空中時間満了でFall。Wikiの「十分な前方速度」は水平速度14.5（既定値）にあたる。Diveの水平速度は通常20から始まり（案6）、stickを後ろに入れると減る（brake 0.5/f）ので、着地までに14.5未満へ落とすとZL holdしていてもRollにならず、Squatになる [Game code 1.0.0]（brakeの効き方は上の `rs::controlDirectionalVelocity`。真後ろいっぱいで12frame）。Rocket Flower中はZL holdと速度があってもDirectRollingは出ない。

RE裏付け: 一致（Wiki「ZL/ZR hold + 十分な速度」）。

元ソース: [PlayerJudgeDirectRolling.cpp L25–33](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeDirectRolling.cpp#L25-L33) / [LunaKit RE `exe_flows.md` L74–75（`exeHeadSliding` の判定順）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/exe_flows.md#L74-L75)

- **長い落下の後、前方momentumが足りないとfall stun**になる。

[Game code 1.0.0]（`PlayerJudgeLongFall::judge`、Matching）長い落下の判定は「落下距離 ≥ `LongFallDistance` **3000**（既定値）」。死亡中・2D・Bind中・capture中は不成立。落下距離はcollider側が数える（`getFallDistance` はメンバーを返すだけ [Game code 1.0.0]）。測る区間、このjudgeを着地で使う所、DirectRolling（案3）との順序は下に示す。

[Game code 1.0.0]（`PlayerColliderHakoniwa::updateFallDistanceCheck`、`PlayerActorHakoniwa::updateCollider` から毎frame）落下距離は**終端速度で落ちている区間だけ**数える。

```cpp
// move = そのframeに動こうとした量（velocity + 外力 + 押し。衝突前）
if (!isOnGround || isJustLand) {
    if (dot(move, 重力) >= FallSpeedMax /*35*/) {
        if (start == 0) start = 今の位置;
        fallDistance = max(dot(今の位置 − start, 重力), 0);
    } else start = 0;                 // 1frameでも35未満なら数え直し
} else start = 0;                     // 接地中
```

- 測り始めは**1frameの落下量が35（`FallSpeedMax`）に達した位置**。最高点でもDive開始点でもない。35未満になるframe（上昇、CT中など）があると0から数え直す。
- `LongFallDistance` 3000 は、35 u/frのまま約86frame落ち続けた距離。
- 使う所: `PlayerJudgeForceLand`（長い落下、または action trigger 11）が成立していると、着地の `setNerveOnGround` はCrouch holdでもSquatへ行かずWaitへ移る。Waitの着地nerveの選び方にも同じjudgeが渡り、これが着地硬直（`LandStiffen`）になる。

  [Game code 1.0.0]（`PlayerActorHakoniwa::initPlayer`）: actorは `PlayerJudgeForceLand` を1つ作り、それを `PlayerStateWait` のconstructorの judge と `PlayerJudgeStartRun` の両方に渡す。`PlayerJudgeStartRun` にも渡るので、長い落下の着地はRun開始の判定にも影響する（下）。— 元ソース: [bulk `PlayerActorHakoniwa::initPlayer` L28728–L29937（`PlayerJudgeForceLand` を作って `PlayerStateWait` へ渡す）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L28728-L29937)

  [Game code 1.0.0] **長い落下後のRun開始**。RE裏付け: 一致（通常の移動入力ではRunを開始できない）。`PlayerJudgeStartRun::judge` は非接地なら不成立。接地中は `ForceRun` が有効なら `ForceLand` より先に成立する。これ以外では、長い落下または action trigger 11 で `ForceLand` が成立すると、移動入力と床による自動走行の両方を遮る。`ForceLand` が偽なら `isMove()` または `isAutoRunOnGroundSkateCode(..., 0.5)` でRun開始条件を満たす。

  元ソース: [Run開始の判定順](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/b573a27/research/OdysseyDecomp/src/Player/PlayerJudgeStartRun.cpp#L8-L25) / [1.0.0のMatching記録](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/b573a27/research/OdysseyDecomp/data/file_list.yml#L124388-L124399)

- Dive着地では actor の `exeHeadSliding` が、state終了時に**DirectRollingを先に**判定し、成立しなければ `setNerveOnGround` へ進む。したがってZL hold + 水平速度14.5以上なら長い落下でも着地硬直を通らない。

元ソース: [bulk `PlayerColliderHakoniwa::updateFallDistanceCheck` L44043–L44090](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L44043-L44090) / [bulk `PlayerActorHakoniwa::updateCollider` L32270–L32544（`FallSpeedMax` を渡す）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L32270-L32544) / [master PlayerJudgeForceLand.cpp L10–12](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeForceLand.cpp#L10-L12) / [bulk `setNerveOnGround` L32611–L32721](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L32611-L32721) / [bulk `exeHeadSliding` L35430–L35568](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L35430-L35568) / [all `PlayerStateWait::appear` L10055–L10187](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L10055-L10187)

RE裏付け: 一致（Wiki「長い落下の後、前方momentumが足りないとfall stun」= DirectRollingが先に成立すればstunを通らない）。Wiki記載なし: 距離は終端速度の区間だけで数える。

元ソース: [PlayerJudgeLongFall.cpp L18–32](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeLongFall.cpp#L18-L32) / [PlayerConst.cpp L279（`LongFallDistance`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L279-L279)

- Dive CB: 高さ **231u**、**21f**、horizontal cap **16 u/fr**（Dive比4遅い）。

元ソース: [LunaKit RE `re-batch2/player-physics/states.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/states.md) §2.2（HeadSliding の遷移） / [LunaKit RE `re-batch2/player-physics/PlayerConst_table.tsv`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst_table.tsv)

### 4.10 Rocket Flower中の連続Triple Jump

[Game code 1.0.0]（`PlayerStateJump::tryCountUpContinuousJump` / `PlayerActorHakoniwa::exeJump` / `PlayerJudgeStartWaterSurfaceRun`）

**根本原因**: 連続Jumpの`count`を2→0へ進めるのは「Jump stateが固体地面への着地で終わったとき」の1か所だけで、3段目の踏み切りは`count`を消費しない。`count == 2` のまま着地処理を通らずにRunへ戻るか、空中でJump stateを再起動すると、3段目が何度でも出る。

**RF中に`count == 2`を作る壁**: RF中の通常jumpは段数に関係なく初速 **18**（`JumpPowerForceRun`）。2段目の着地で要求される「初速 ≥ 19.305」を満たさないので、**RFの通常jumpだけでは2段目着地でchainが0に戻る**。`count == 2`にするには、2段目に次のどれかを使って固体地面へ着地する。

| 方法 | 2段目の初速（既定値） | 備考 |
|---|---:|---|
| 敵の下降中踏みつけ（ホウスイ等） | 20（非hold）/ 25（hold） | RFの18上書きを受けない。RF中に1人で完結できる |
| NPC等のobject bounce | 20 / 25 | |
| CRJ | 22 | CRJ判定はRF判定より先。ただし地上/空中CTはchainをclearするので、1段目より前に投げておいた帽子を1段目着地後10f以内にcatchするか2P Cappyが必要 |
| 帽子踏み・Cap jump | 25〜32 | 同上（事前に出した帽子 / 2P） |
| RF取得前に通常2段目まで済ませる | 19.5〜21 | 通常2段目の滞空中にRFを取るか、2段目着地後10f未満でRFを取る（RF取得はjump初速を変えない） |

Jump-code床・Sideflip等は数えないjumpなのでchainがclearされる。Backflip・GPJ・地上CTは直前stateでclearされるので2段目に使えない。

[Wiki] <https://smo.wiki/Cap_return_jump>（rev 10842）: 「**Rocket Flower中は通常Triple Jumpが出ない**。DoubleをCRJでoverrideするとTripleが出せ、RFの速度でTJできる」。→ RF中の通常jump初速18が2段目着地条件（≥ 19.305）を満たさず、CRJ（22）は満たす、というcode modelと一致。水面走り経由・空中踏みつけ経由の連続TJ（経路A/B）は**Wiki記載なし**。

**経路A: 水面走り経由（最大10連続）**
`count == 2` のJump中に水面へ下降し、水底に接地する前に水面走り開始判定（RF中、水面を検出、水面からの距離 ≥ −0.001、下降中）が成立すると、着地処理を通らずJump → Runへ移る。`count == 2` と`lastDir`は維持され、Runにいたframe数だけ`timer`が進む（最短1f/回）。水面Runから再Jumpすると3段目条件（`|mVelocityFront| ≥ 13.86`、`lastDir`と45°以内）を満たす限り再び3段目になる。

- 2段目の固体着地frameで先行入力Jumpを成立させると`timer = 0`のまま1回目が出る。以後最速1fで着水を繰り返すと`timer`は1, 2, …, 9 と進み、**陸1回 + 水面9回 = 最大10連続**。10回目の着水で`timer = 10`となりclear。厳密には「`count`が2になった着地から最後の3段目踏み切りまでのRun/Wait累積frame数 ≤ 9」 [Game code 1.0.0]（frame境界の数え方は §4.5.1）。
- 浅瀬で水面判定より先に（または同frameに）水底へ接地すると着地処理が走り`count`は0に戻る。逆に2段目着地が浅瀬の固体地面なら、着地処理（1→2）の直後に水面走りへ入れる（`timer = 1`開始で最大9連続）。
- 水面検出の対象は `WaterArea` と自然水面（`Water` / `IceWater`）だけ。
- **物理は通常のRF jumpと同じ**（18 / 重力1.0 / 延長10）。変わるのは"Jump3"のanimation・voice・SEだけ。ただしRF効果が切れた直後（1本240f）に`count == 2`（`timer < 10`）が残っていれば、次の通常jumpは本物のTJ物理（25 / 1.0 / 延長10）になる。

**経路B: 空中踏みつけ経由（回数上限なし）**
`count == 2` のJump中に敵を踏むとJump stateが空中で再起動され、`count`も`timer`も進まない。3D modelでは"Jump3"が再生される。下降中踏みつけなら初速 **20 / 25**（hold）で、RFの18制限も受けない。方向・速度条件を保てば理論上無制限に続く。

**海の国のホウスイ（Hosui）との関係**:

- 水を持ったホウスイは**下降中に踏んでも倒れず、Trampled → 通常状態へ戻る**。踏みつけjump（20 / 25）を返すので、①RF中に2段目の壁（18 < 19.305）を越えて`count == 2`を作る踏み台、②経路Bの空中連続の踏み台になる。水切れ状態ではCoreを踏んで撃破し、同じく踏みつけjumpが出る。
- ホウスイの頭上付近にいる間・Trampled中は接触damageが押し出しだけになるので、上から踏みやすい。
- ホウスイの**水弾・移動跡は水面判定を持たない**。水弾は見た目の濡れ表現とdamageを送るだけで、被弾するとdamage stateでRFが解除されchainも切れる。移動跡は装飾のみ。
  - RE裏付け: 一致（Decomp PR #1395 / Matching）。`PlayerWetControl` は濡れカウンターを持ち、入水・濡れsensor（ホウスイの水弾など）・重い着地の水たまりで **480** に、水面・水たまりRoll・森の滝では毎frame10ずつ、水しぶきでは2ずつ480へ近づける。1frameに1減り、**180以上か「濡れ」areaの中なら `isWet`**。カウンターから決めるのはモデルの質感と濡れeffectだけで、Cappy側は `isWet` を材質code（足音・effect用 [Game code推定]）へ渡す。**PR内に速度・jump・判定を変える処理は無く、濡れ状態は移動に影響しない**。[Game code 1.0.0] `PlayerActorHakoniwa::movement` で `isWet` を読むのは、汚れの記録（`PlayerStainControl::recordInWet`）と、足元の材質codeの Wet（足音・effect）の2か所だけ。移動の処理には使わない（[bulk `PlayerActorHakoniwa::movement` L30331–L31580](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L30331-L31580)）。— 元ソース: [PlayerWetControl.cpp L11–129](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1395/files/src/Player/PlayerWetControl.cpp#L11-L129)
- 海の国はRF、広い海面（経路A）、浜辺/海上のホウスイ（経路B）が同じエリアにあるので起きやすい。

RF自体: 装備中は毎frame強制dash（speed **38**）が設定される。1本 **240f**、最大3本、damageで解除。RF中もCTは可能だが、投げるとchainはclearされる。

[Wiki] <https://smo.wiki/Rocket_Flower>（rev 13299, 2026-12-02、stub）: 最大3本。所持中に追加で取ると本数が増え、**timerは完全にresetされる**。**3本所持中に取ると本数は1へ戻る**。spinthrow直後のGP/bonk、またはcap throw直後のMoon取得でpickupへ戻らずtimerをresetできる（RF refresh）。1本のframe数・速度はWiki記載なし（240f / 38 はcode既定値側のみ）。

frame境界はエミュで確認した（下の [実測 1.3.0]）。実機計測と、10連続の通しは未実施。PlayerConst値（18 / 19.5 / 10 等）は既定値で、BYMLで変わっていれば閾値の大小関係と上限回数が変わり得る。

[実測 1.3.0]（エミュ + LunaKit、実機計測ではない。`SeaWorldHomeStage` で `PlayerContinuousJump` の `mCount` / `mTimer`・位置・速度・stateを毎frame記録）: 上記 `[Game code 1.0.0]` の各遷移則・物理・frame境界とすべて一致。

| 確認項目 | 観測結果 | 理論（§4.10 / §4.5.1）との照合 |
|---|---|---|
| RF 1段目 → 固体着地 | `vy = 18.0`, 水平 `38.0` → 固体着地で `mCount: 0 → 1` | 一致（1段目は初速不問でカウント） |
| RF 2段目（通常RF jump）→ 固体着地 | `mCount = 1` のまま `vy = 18.0` → 固体着地で `mCount: 1 → 0`（`mTimer = 10`） | 一致（`18 < 19.305` でchainリセット、RF通常jumpだけでは3段目不可） |
| CRJ 2段目 → 陸着地 → 水面走り連続TJ | Single（`vy = 18.513`）→ RF中CRJ（`vy = 22.0`, 重力 `1.3`, 水平 `38.0`）→ 陸 `Run` 1f → 陸TJ 1回 + 水面TJ 3回の **4連続TJ**（水面 `Run` 4f / 1f / 1f、計7f。全4回とも `vy = 18.0`・重力 `1.0`・延長 `10f`・Jump3モーション、4回目空中でRF 1本 240f が切れ入水） | 一致（CRJはRF判定より先、RF中TJ物理は通常RF jumpと同一） |
| 通常2段目着地直後にRF取得 | 通常Double（`vy = 20.5`）固体着地で `mCount = 2` → 1f後RF取得（水平 `38.0`）→ `mCount = 2` のままRF TJ（`vy = 18.0`）。次で固体着地すると `mCount: 2 → 0` | 一致（RF取得はchainを維持、固体着地で `2 → 0`） |
| 水面走りでの `mCount` / `mTimer` 挙動 | CRJから直接水面走りすると `mCount = 0` のまま増えない。`mCount = 1` で水面走りすると `mCount = 1` を維持したまま、水面進入frameで `mTimer +1`、以後の水面 `Run` 毎frameで `+1`、Jump発火frameは加算なし（1f水面 `Run` なら着水1回につき `+1`） | 一致（水面走りは `tryCountUpContinuousJump` を通らず `Run` 猶予のみ消費） |
| `mTimer` の境界（先行入力 0〜9 / 10リセット） | 固体着地frameの先行入力Jumpで `mTimer = 0` 維持、通常1f `Run` は `mTimer = 1`、`mTimer = 9` のJumpでTJ成立（`vy = 25.0`）、`mTimer: 9 → 10` で即 `mCount = 0` リセット | 一致（先行入力陸1回 `timer = 0` + 最速1f水面9回 `timer = 1..9` = 最大10連続の構成則と一致） |

※ RF 1本（240f）では連続TJが途中で時間切れになるため、RF 2本以上を使った**10連続通しの実測**、**RF切れ直後に `mCount = 2` を残した本物TJ（`vy = 25`）**、および**経路B（ホウスイ踏みつけ経由）**は未実測。

```cpp
// PlayerActorHakoniwa::exeJump（抜粋）
if (al::updateNerveState(this)) {                            // PlayerStateJump が kill() = 固体地面に着地
    mStateJump->tryCountUpContinuousJump(mContinuousJump);   // count を進める唯一の呼び出し
    setNerveOnGround();
    return;
}
// …（SpinCap / Slope / HipDrop / PoleClimb / GrabCeil / WallCatch / WallAir / CapCatchPop）…
if (rs::updateJudgeAndResult(mJudgeStartWaterSurfaceRun)) {  // 着地処理を通らずにRunへ（経路A）
    al::setNerve(this, &NrvRun);
    return;
}
```

元ソース: [LunaKit RE `re-batch2/player-physics/rocket-flower-continuous-triple-jump.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/rocket-flower-continuous-triple-jump.md) §1–§5 / [LunaKit RE `re-batch2/player-physics/states.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/states.md) §3.4

---

## 5. Vectoring

[Wiki] <https://smo.wiki/Vectoring>

### 5.1 基本

Action開始時のInitial Directionを基準に、horizontal velocityをForwardとSidewaysへ分解する。一般的なvectorable actionでは:

- max forward accel **0.5 u/fr²**
- backward inputはforward velocityが0になるまでは **1.0 u/fr²**で減速し、0を越えて逆向きへ加速する段階では **0.5 u/fr²**
- max sideways accel **0.3 u/fr²**

Sideflipなど例外あり。

RE裏付け: 一致（定数と切り替え条件。0をまたぐframeは1.0）— Jump系 accel 0.5 / 1.0 / 0.3 と cap 24 は `JumpAccelFront/Back/Turn`・`JumpBaseSpeedMax` の既定値（Appendix B-2）。— 元ソース: [LunaKit RE `re-batch2/player-physics/PlayerConst_table.tsv`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst_table.tsv)


[Game code 1.0.0]（§3.8 と同じ根拠）Jump state の空中移動では、Initial Direction は **jump開始時の水平velocityの向き**（水平速度が0なら Facing）で、Forward / Sideways の各軸の速度成分をそれぞれ `cap` 以下に制限する。`cap` の式と、Total max が Forward max の√2倍になる理由は§3.8。加速の符号ごとの使い分け（Back 1.0 と Front 0.5 の切り替え条件）と、空中で軸が入力で回るかは下記。

[Game code 1.0.0]（Ghidra decompile、`PlayerActionAirMoveControl::update`）`PlayerActionAirMoveControl` を使う空中action（Jump系、空中CT、CT後の落下など）の水平加速は、毎frame次の順で計算される。

```cpp
// update（入力無効カウンタが0のframeだけ）
dir = verticalize(dir, 重力);                       // Initial Direction（setup で決めた軸）
if (dot(velocity, dir) < 0) dir = -dir;             // 軸の「前」を今の速度の向きへ合わせる（符号だけ反転）
f = dot(dir, input);                                // input = stick（長さ0〜1、水平）
a = (f > 0 || |dot(velocity, dir)| < 0.001) ? JumpAccelFront /*0.5*/ : JumpAccelBack /*1.0*/;
velocity += a * f * dir;                            // 前後成分
velocity += JumpAccelTurn /*0.3*/ * (input - f * dir); // 横成分（inputのdirに垂直な部分すべて）
limitVelocityDir(dir, cap); limitVelocityDir(side, cap); // 軸ごとに長さで切る（§3.8）
```

- **Front / Back の切り替え**: 「stickの前後成分が、その時点の速度の向き（軸に沿った成分の符号）と同じ側なら 0.5、逆側なら 1.0」。軸方向の速度がほぼ0（|v·dir| < 0.001）のときは向きに関係なく 0.5。
- 減速が0をまたぐframeは、そのframeの加速がまだ Back 1.0 で計算される（例: 前0.4・stick真後ろ → そのframeで −0.6）。次のframeで軸の符号が反転し、同じ真後ろ入力が「前」扱いになって 0.5 で加速する。上の Wiki「0を越えて逆向きへ加速する段階では 0.5」と一致し、またぐframeだけ 1.0 が掛かる点が追加。
- **空中で軸は回らない**。軸 `dir` は jump開始（`setup`）時の水平速度の向き（0ならFacing）で固定され、`update` では符号の反転しかしない。Facingの旋回（`PlayerActionTurnControl`、§6.5）は姿勢だけを回し、加速の軸には効かない。軸が作り直されるのは、新しいstate / nerve が `setup` を呼んだとき（空中CT、CT後の落下、Cap Bounce など、§5.4）と、2D areaで `verticalizeStartMoveDir` が固定方向へ射影するときだけ。
- 横成分は「stickのうち軸に垂直な部分 × 0.3」なので、Movement Data §5.2 の `a_side = m · 0.3 · sinθ`、`a_forward = m · (0.5 or 1.0) · cosθ` と一致する（θは今の速度の向きから測ったstick角）。

元ソース: [`update` の軸の反転と加速 L390–L422](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L390-L422) / [`verticalizeStartMoveDir` L236–L285](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L236-L285)

### 5.2 一般acceleration式

[Movement Data]

`θ = Force Angle`、`m = joystick magnitude` とすると:

- `θ <=90°`: `a_forward = m * a_fwd_max * cosθ`
- `θ >90°`: `a_forward = m * a_back_max * cosθ`
- `a_side = m * a_side_max * sinθ`
  - 注 [Game code 1.0.0]: Dive・Sideflip（`rs::controlDirectionalVelocity` を使う動き、§4.9・§5.6）の横加速は stickの向きだけで決まり `m` に依らない。Jump系（`PlayerActionAirMoveControl`）は §5.1 のとおり `m` を掛ける。

`m <=0.1`ではgame内効果なし。

### 5.3 √2 speed

ForwardとSidewaysが同じcapまで上がると:

`V_total = sqrt(F² + S²)`

`F=S`なら `sqrt(2)` 倍、実進行方向はInitial Angleから45°。そのため表の「fully vectored total」はforward capの約1.414倍になる。

### 5.4 Initial Angleのreset

現行Wikiが明記するreset actionは **Cap Throw / Cap Bounce / Cap Return Spin**。途中からvector basisを作り直せる。初稿の`CRJ`表記は誤りだったため修正した。RCVもこの考え方とGrounded CT redirectを組み合わせて理解する。

[Game code 1.0.0]（Ghidra decompile、`PlayerStateSpinCap::updateSpinAirNerve` / `exeSpinAir` / `exeFall`）空中CTは、Jump と同じ `PlayerActionAirMoveControl` を **CT開始frameに `setup` し直す**ので、Initial Direction・cap・重力がすべて作り直される。

| 区間 | `setup` の値（PlayerConst既定値） | 結果 |
|---|---|---|
| CT開始（SpinAir の step 0） | moveSpeedMax = baseCap = `SpinAirSpeedMax` 7、延長0、jumpPower = `SpinAirJumpPower` 6、重力 `GravitySpinAir` 0.3、慣性0 | 水平初速 = min(h, 7)（**向きはCT直前の水平速度の向き**。Facingや投げ方向ではない）、`cap` = 7、vY = +6（初frameに重力で 5.7） |
| SpinAir 中（step 0〜23） | — | 前後・横とも 0.5 / 1.0 / 0.3 の加速、各軸7（合計 7√2 ≈ 9.90）。重力 0.3 |
| step 23 で Cappy が手を離れていれば SpinCap 内の `Fall` nerve へ（24 frame 後） | moveSpeedMax = `JumpMoveSpeedMax` 30、baseCap = `JumpMoveSpeedMin` 11、jumpPower = その時点の縦速度（そのまま保つ）、重力 `JumpGravity` 1.5 | 軸を**その時点の水平速度の向きで作り直す**。`cap` = max(11, min(h, 30))。SpinAir 中は h ≤ 9.90 なので通常 `cap` = 11 |

- Movement Data の Air CT「cap 7、Total 9.8995、`min(v1,7)`、vY 5.7 / 0.3、24f後Falling」、Falling「`max(v0,11)`、上限30」と全項目一致する。
- CT後の落下の重力キーは `JumpGravity`（1.5）。月面の値は `PlayerConstMoon` 側（VCは月0.4で計算）。
- Jump 中に24で飛んでいても、空中CTの瞬間に水平速度は7へ切り詰められる（`v0 = min(h, 7)`）。
- 空中CT中の Facing は `PlayerActionTurnControl` で stick の方へ回り、姿勢の補間率は `SlerpQuatRate` 0.15（Marioが大きく傾いた姿勢から投げたときだけ `SlerpQuatRateSpinAir` 0.1、stick が無ければ投げ方向へ）。
  [Game code 1.0.0] `PlayerStateSpinCap` のコンストラクタは `PlayerActionAirMoveControl`（と地上用の `PlayerActionGroundMoveControl::setup(14, 3, 40, 120, 10, 7, 14, 0)`）を作るだけで `setupTurn` を呼ばない（一括decompile・re100_all の中に `setupTurn` の呼び出しは無い）。空中CTの旋回は `PlayerActionAirMoveControl` のコンストラクタが設定する **JumpTurn系（1° / 135° / 6° / 25° / 20f / 1f / 10f）** のままで、Jumpと同じ（§6.5。値はLunaKit REの逆アセンブルで確認済み）。比較も同じ `≥`。— 元ソース: [bulk `PlayerStateSpinCap::PlayerStateSpinCap` L78380–L78454](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L78380-L78454) / [all `PlayerActionAirMoveControl::setupTurn` L188–L205](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L188-L205) / [空中移動の旋回設定](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L7257-L7312)
  - 差異: VC（0fa6d00）は空中Cap Throw中だけ減衰の比較を `>` にしているが、ゲームの空中CTはJumpと同じ **`≥`** である（§6.5・§23.6）。[実測 1.3.0]（エミュ + LunaKit、§6.5）でも `SpinAir` step 20 の `6.0°/fr` から step 21 の `3.5°/fr`（−2.5°/fr² 減衰）となり、コード（1.0.0）と一致する。24f目の `Fall` 遷移で `ω` は 0 へリセットされる。

元ソース: [`updateSpinAirNerve` の `setup` L9948–L9963](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L9948-L9963) / [`exeSpinAir` の Fall 遷移 L9741–L9747](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L9741-L9747) / [SpinCap `exeFall` の `setup` L10025–L10040](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L10025-L10040) / [`setup` L43–L187](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L43-L187)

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

[Game code 1.0.0] PlayerConstに `JumpInertiaRate`（既定値 **0.7**）があり、Jump stateのexe、地上Spin中jump、Long Jumpの初速設定、砂からのjump、および足場を失ったWait → Fallで読まれる。外力（platform慣性等）は別に毎frame更新され、移動量にだけ加算される（velocityには入らない、§2.6）。
[Game code 1.0.0]（master `PlayerExternalVelocity`、Matching）+ [Decomp PR #1404 / Matching・CI失敗]（`al::calcForceMovePowerExceptNormal`）: Marioの外力のうち「足場の慣性」は次のように動く。
- **接地中**（`rs::isOnGround`）は毎frame、接地している部品の接地点での1 frameの移動量（案2-1の式）を記録するだけで、外力には足さない。足場が動いていなければ0。移動量が地面から離れる向き（地面法線との内積 > 0、例: 上昇する足場）なら**法線方向の成分を除く**。
- **空中に出た最初のframe**、事前に `requestApplyLastGroundInertia` が呼ばれていれば（猶予1）、記録した移動量をそのまま外力として1 frameだけ足す。猶予は空中frameごとに1減り、0なら記録を捨てる。つまり**足場の移動量が外力として残るのは離陸後1 frameだけ**。
- `cancelAndFeedbackLastGroundInertia(actor, strength, isFrontOnly)` はこの1 frame分の外力を取り消し、重力に垂直な成分 × `strength` をvelocityに足す。`isFrontOnly` なら更に `max(0, dot(水平Facing, 慣性の水平向き))` を掛ける（Facingと逆向きの慣性は入らない）。

```cpp
// PlayerExternalVelocity::cancelAndFeedbackLastGroundInertia（要約）
inertia = verticalize(lastGroundInertia, gravity);
if (isFrontOnly) strength *= max(dot(frontH, normalize(inertia)), 0);
velocity += strength * inertia;
```

この2関数を `JumpInertiaRate`（0.7）で呼ぶ遷移と、遷移ごとの `isFrontOnly` は下の表に示す。`isFrontOnly` は同方向（Facing側）の慣性だけを残すので、逆方向・横方向の結果が変わる。

元ソース: [master PlayerExternalVelocity.cpp L38–L63](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerExternalVelocity.cpp#L38-L63) / [L65–L105（update）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerExternalVelocity.cpp#L65-L105) / [L135–L153（updateLastGroundForce）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerExternalVelocity.cpp#L135-L153) / [PR #1404 CollisionUtil.cpp L175–L188](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/CollisionUtil.cpp#L175-L188)

元ソース: [LunaKit RE `re-batch2/player-physics/state_const_usage.tsv`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/state_const_usage.tsv) （`JumpInertiaRate` を読む State） / [LunaKit RE `re-batch2/player-physics/states.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/states.md) §2.1（Wait → Fall） / [LunaKit RE `re-batch2/player-physics/layout_and_frame.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/layout_and_frame.md) §2.4（外力は移動量にだけ加算）

注: Long Jump初速設定で読む点はRE資料には無く、OdysseyDecomp `PlayerStateLongJump.cpp`（Matching）由来。

[Game code 1.0.0]（Ghidra decompile、`rs::calcJumpInertia`）Jump state など `PlayerActionAirMoveControl::setup` を通るjumpの開始frameに、足場の慣性 `inertia` は次のように作られ、velocityへ**直接**足される（§3.8 の式）。どの成分に掛かるかは下の式と表のとおり。

```cpp
if (!isCollidedGround) return 0;                         // 地面に触れていなければ慣性なし
g    = verticalize(calcMovePowerGround(接地点), 重力);    // 足場の1frameの移動量の水平成分
rate = JumpInertiaRate;                                  // 既定値 0.7
if (Marioの水平速度 h >= NormalMinSpeed 3)               // moveVel が0でないとき
    rate *= max(0, dot(normalize(g), dir));              // dir = Marioの水平移動方向
inertia = g * rate;
```

| Marioの状態 | 足場の動きとの向き | 引き継ぐ量 |
|---|---|---|
| 水平速度 3以上 | 同じ向き | 足場速度 × 0.7（Xiivler 2025-06-10 の約0.7×と一致） |
| 水平速度 3以上 | 斜め（角 α） | 足場速度 × 0.7 × cos α（**向きは足場の向きのまま**） |
| 水平速度 3以上 | 直交〜逆向き | 0 |
| 水平速度 3未満（ほぼ静止） | 向きに関係なく | 足場速度 × 0.7 |

- 例: 速度10で動く足場の上を同じ向きに14で走ってjump → `inertia` = 7、初速 = 14 + 7 = 21、`cap` = max(min(30, 7+14), 14) = **21**。直交方向へ走ってjumpすると `inertia` = 0、`cap` = 14。
- 静止してjumpすると、足場の向きに0.7倍が入り、Facing（Initial Direction）と足場の向きがずれていれば横軸の成分になる。
- 壁から蹴るjump（AirMoveControl の壁フラグ）は `rs::calcJumpInertiaWall` を使い、壁の動きの水平成分 × rate を**向きの判定なし**で足す。
- 足場の移動と離陸時の慣性が同じjumpで二重に加わることはない。
- 足場の1frameの移動量が 0.001 未満のときは「向きなし」と扱われ、水平速度3以上なら慣性は0になる [実行log 1.3.0]。動く部品として扱われる足場は、止まって見えても丸め誤差ほどの移動量を持つことがある（滝の国の雲で確認）。
- 出現する足場（帽子を投げて出す雲など）は、**出現した次のframeから**当たり判定に入る [実行log 1.3.0、滝の国の雲]。根拠: [tools/smo_physics の照合](tools/smo_physics/README.md#滝の国の雲と-tree-triple-の照合)。

[Game code 1.0.0]（`PlayerActorHakoniwa::exeRun` / `exeSquat` / `exeWait`、`rs::calcMovePowerGround`）

- `rs::calcMovePowerGround` は、接地している部品が動く部品なら、その部品の1 frameの動きを指定位置で求める（`al::Triangle::calcForceMovePower`）。動かない部品なら0。
- Run・Squat・Wait は毎frame `requestApplyLastGroundInertia` を呼ぶ。`PlayerExternalVelocity` は**接地中は `mLastGroundInertia` を0にして記録（`mMovePowerForce`）だけ**する（master Matching）。地上stateのまま空中に出たframe（coyote中）は、記録した足場の動きが外力として移動量に入り続ける。
- `cancelAndFeedbackLastGroundInertia(JumpInertiaRate 0.7, isFrontOnly)` を呼ぶのは次の遷移:

| 遷移 | `isFrontOnly` |
|---|---|
| Run → Jump / Sideflip | 真（Facing側だけ） |
| Run → Fall（coyote切れ） | 偽 |
| Wait → Jump | 偽 |
| Wait → Fall | 偽 |
| Squat → Fall・LJ・Backflip | 呼ばない |

- [実行log 1.3.0] coyote中のJumpの0.7倍は、Lost Kingdomの木の葉（`BendLeafTree`、§30.1.4）で確認した。沈む葉から足が離れて2 frame目にJumpを決めた走りで、水平速度が約0.38〜0.43多くなる。「最後に接地したframeの、足が当たった点での葉の動きの水平成分 × 0.7 × Facingとの内積」を入れた計算は、実測との差が0.05以下になる。
- **二重には効かない**: 接地しているframeにJumpを決めた場合、`mLastGroundInertia` は0なので `cancelAndFeedback` は速度に何も足さず、離陸後1 frameの外力の予約を取り消すだけ。足場の慣性は次のframeの Jump の `setup` が `calcJumpInertia`（0.7 × cos、上の表）で1回だけ入れる。coyote中（地面に当たっていないframe）にJumpを決めた場合は逆に、`cancelAndFeedback` が 0.7 ×（Facing側だけ）を速度へ入れ、Jumpの `setup` は接地していないので `calcJumpInertia` = 0。
- Squat から落ちる・LJすると `cancelAndFeedback` を呼ばないので、空中の最初の1 frameだけ外力として運ばれ、その後は足場の慣性を持たない。LJの初速の `setupLongJumpVelocity(JumpInertiaRate, …)` が別に慣性を入れるかは master `PlayerStateLongJump` 側（§3.10）。

元ソース: [bulk `rs::calcMovePowerGround` L109901–L109923](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L109901-L109923) / [bulk `exeRun` L33855–L34140](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L33855-L34140) / [bulk `exeWait` L33322–L33532](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L33322-L33532) / [bulk `exeSquat` L33594–L33752](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L33594-L33752) / [master PlayerExternalVelocity.cpp L38–63・L135–153](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerExternalVelocity.cpp#L38-L153)

RE裏付け: 一致（Xiivler 2025-06-10「同じ方向へJumpで約0.7×」= JumpInertiaRate 0.7 × cos 0°。接地からのJumpは `calcJumpInertia` の1回だけ）。元ソース: [`rs::calcJumpInertia` L10635–L10688](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L10635-L10688) / [`rs::calcJumpInertiaWall` L10759–L10796](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L10759-L10796) / [`setup` の `moveVel`（NormalMinSpeed判定）L128–L143](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L128-L143)

### 5.5.3 Low-speedからのVectoring最適化

[Discord実用説明 / Xiivler 2024-08-25]

0 horizontal speed付近から最終total speedを早く作る場合、最初から45°へstickを固定するより、通常は:

1. **まずInitial Directionへforward入力**してforward cap近くまで加速。
2. その後stickをInitial Directionから**約90° sideways**へ切り替え、既存forward componentを保ちながらsidewaysを増やす。

代表actionではmax forward accel **0.5 u/fr²**、sideways **0.3 u/fr²**なので、低速域ではforwardへaccelerateする方が効率がよい。例外としてforward speedがcap直前（Xiivler例: **13.8 u/fr**、forward accel .5 / sideways .3）のような場合は、forward余地を使い切りつつsidewaysも得る**中間角**がoptimalになり得る。

「stickを90°へ入れる」と「Marioの実Velocity Angleが90°曲がる」は別。ForwardとSidewaysが同量ならresultantはInitialから45°になる。

### 5.5.4 Dive 20 u/fr capの微小edge

[Discord観測 / Xiivler 2026-07-17]

通常Diveはvectorable actionではないが、horizontal計算の順序に関する精度上のedgeがある。**20 u/fr capが先に適用され、その後にsideways accelerationが加わる**ため、特定入力で各frame約 **20.0004 u/fr**まで出せる（Xiivlerのgame testの観測。§4.9の `rs::controlDirectionalVelocity` [Game code 1.0.0] で確定）。Facing軸の成分を [2.5, 20] に切ってから、横に 0.125 × sinθ を足す。`rs::moveDivingJump` 自体は水平と縦を分けるだけ（[Game code 1.0.0]、Ghidra decompile）。

実用上のDive capは20のままでよいが、Vector Calculator / simulatorをsub-milliu精度で合わせる場合は「final resultを20へclamp」と実装すると微差が出る。「Facing軸成分を20でclamp → 横加速を加算 → Facingを速度へ0.4で寄せる」の順に実装する。

### 5.5.5 Yank（動きの終わりに真後ろをhold）

[Discord研究 Xiivler 2026-09-03]（Vector Calculator v2.2の作業から）

| 項目 | 内容 |
|---|---|
| 定義 | ある動きの終わりに、意図して**真後ろをhold**する手法（Xiivlerの命名） |
| 目的 | 次の動きの初期速度角（Initial Angle）を横へ寄せる。距離は少し失う |
| 代表的な用途 | Moon Kingdomの2P midair vault（triple jump / vault直後に来るので、多くのyankが要る）。**約12 frame**真後ろをhold |
| tool | Vector Calculatorがyankを解く。VCを使わずに2PのMoonをTASするなら意識すること |

次の動きのInitial Angleは前の動きの終わりの速度の向きで決まる（§5.4）ので、後ろ入力で速さを削りながら速度の向きを横へ回す、という使い方と読める（仕組みは [Game code 1.0.0]（§5.1・§5.4）、用途の解釈はDiscord）。コードの範囲では: Jump系の空中では軸は回らず、後ろ入力は軸方向の成分を 1.0/frame（`JumpAccelBack`）で、横入力は横の成分を 0.3/frame で変える（§5.1）。次の動きのInitial Directionは開始時の水平速度の向きで作り直される（§5.4）。したがって真後ろholdで軸方向の成分だけを削ると、横の成分の割合が増えて終わりの速度の向きが横へ寄る。Xiivlerの意図（命名・用途）は観測側の話。後ろ入力の減速・旋回の式は各actionの空中移動（§5.2）に従う。

元ソース: Discord `strategy-routing` 2026-09-03（Xiivler、id `1545113855200460832`〜`1545114293295517787`）

### 5.6 Sideflip / Speedflip

Sideflipはsideways accel **0.075** と小さいが、Sideways Velocityが**uncapped**。長い時間vectorするとtotalが伸び続け、極端なlong fall等ではSpeedflipがoptimalになる場合がある。

[Game code 1.0.0] Sideflipの空中移動も Dive と同じ `moveDivingJump` → `controlDirectionalVelocity`（§4.9）で、`accel TurnJumpAccel, brake TurnJumpBrake, max TurnJumpVelH, min 0, side TurnJumpSideAccel 0.075`、**Facingを速度へ寄せる率は0**（Facingは固定）。横の成分には上限が無く、Facingも回らないので横の成分は毎frame 0.075 × sinθ ずつ溜まり続ける（Speedflip）。Facing軸の成分は0未満にならない。1.0.0の `PlayerStateJump::exeJumpTurn` は PR #1327 と同じ引数。— 元ソース: [bulk `PlayerStateJump::exeJumpTurn` L72450–L72553](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L72450-L72553) / [PR #1327 PlayerStateJump.cpp L1004–1049](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L1004-L1049)

RE裏付け: 一致（Movement Data「Sideways Velocityがuncapped」）。差異: Movement Data の一般式（§5.2）の `a_side = m · a_side_max · sinθ` は `m`（stickの長さ）を掛けるが、Dive・Sideflip（`controlDirectionalVelocity` を使う動き）の横加速は stickの向きだけで決まり `m` に依らない。Jump系（`PlayerActionAirMoveControl`）は §5.1 のとおり `m` を掛ける。

---

## 6. Facing / Pivot / Quickturn / Rotation

[Game code 1.0.0] Pivot・Moving Pivotは§6.1・§6.2、Run中の旋回は§3.1.2、空中・Crouch Walkの旋回式は§6.5に示す。

### 6.1 Pivot

[Wiki] <https://smo.wiki/Pivot>

standingでstickがFacingから **>=95°**離れると、すぐRunへ入らず**2f待ってからPivot**する。Pivot中のangular velocityは現行Wikiで:

`angular velocity = 0.1 * pivotFrame * (stickDirection - MarioRotation)`

と整理されている（最短回転方向を使う）。したがって1f目は残り角の1/10、10f目なら残り角を全て回すため**Pivotは最大10f**。angular velocity適用後にstick方向との差が **<=5°**ならFacingをstickへsnapし、次frameからRunへ入る。

- Pivotは **Crouch / Jump / CT / Spin** でinterrupt可能。
- **IceではPivotが発生せず**、held stick方向へそのままRunningを開始する。
- stick方向をPivot中に変えると新しいtargetへ回り、neutralにしても最後にheldしていた方向をtargetとして回り続ける。

[Game code 1.0.0]（`PlayerStateRunHakoniwa::exeRun` / `exePivot`、`PlayerActionPivotTurnControl::update`）

**Pivotに入る条件**（Run nerve）: stickがFacing（旋回後）から**95°以上**（`isOppositeDir`）で、かつ「速さが **3**（`NormalMinSpeed`）以下」または「velocityがFacingから90°を超えて後ろ向き」。さらにstickの回転がほぼ止まっていること（§3.11 Brakeの条件1と同じ、直近5frame平均1°/fr以下）。Brake可能（§3.11）なら先にBrakeになる。

**Pivot中の毎frame**:

```text
target = stickの方向（入力なしなら前frameのtargetを地面に沿わせたもの）
n      = min(n + 1, 10)                       // Pivotの経過frame（1から）
Facing = Facingをtargetへ「残り角 × n/10」だけ回す（地面法線まわり）
if (回した後もtargetまで5°超): 終わり（次frameもPivot）
else: Facing = target、velocity = |水平velocity| × target ＋ 縦成分 → Pivot終了
```

- velocityは毎frame「前frameの地面に沿ったvelocityをそのまま保ち、法線方向に −`GravityMove`」で、**Pivot中は減速しない**。
- 終了したframeに、保っていた水平の速さ**全部**を target 方向へ向け直す。stickを入れていれば Run nerveへ、離していれば Run state終了。
- n/10 なので、1frame目は残り角の1/10、10frame目は残り全部 → **最大10frame**。Wikiの式・5° snap・最大10f・「neutralでも最後の方向へ回り続ける」と一致。
- PivotからのSideflipの条件は §3.11（QuickTurn counterが有効なときだけ）。

元ソース: [re100 `PlayerActionPivotTurnControl::update` L2068–L2215](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L2068-L2215) / [re100 `PlayerActionPivotTurnControl::reset` L2052–L2065](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L2052-L2065) / [re100 `exePivot` L8444–L8474](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L8444-L8474) / [re100 `updateNormalMove` L1503–L1506・L1619–L1625](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L1503-L1625)

RE裏付け: 一致（`0.1 × pivotFrame × 残り角`、最大10f、≤5°でsnap、neutralで最後のtarget）。Wikiの「2f待ってからPivot」も一致する。[Game code 1.0.0]（`PlayerActorHakoniwa::exeWait`）Waitは毎frame、着地硬直が解けていれば Run開始の判定（`mJudgeStartRun`）をし、成立したframeにactorのnerveをRunへ切り替える。Runのexe（Pivotを決めるframe）はその次のframeから。したがって静止からstickを逆へ入れると「F: Wait → Run を決める」「F+1: Run nerveでPivotを決める」「F+2: Pivot開始」で、Wikiの「2f待ってからPivot」と一致（元ソース: [bulk `exeWait` L33322–L33532](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L33322-L33532)）。Pivotの開始速度条件（3以下／velocityが後ろ向き）はWiki記載なし。

### 6.2 Moving Pivot

landing particlesのframeで:

- FacingがVelocityから **>=95°**
- Facingがheld stick directionから **>=95°**

ならMoving Pivotへ入り得る。

- particles直後の最初のframeはvelocity direction不変で **-1.4 u/fr**。
- その後Pivot中はspeed/directionを保ち、MarioのFacingだけがstick方向へ回る。
- Facingがstick方向へ到達するとvelocityがその方向へshiftしRunningへ。

QT RollでFacing/Velocityを分離する代表setup。

[Game code 1.0.0]（`PlayerActionGroundMoveControl::appear` / `calcInitBrakeOnCounter` / `updateNormalMove`、`PlayerActionPivotTurnControl::update`）着地してRun stateが始まると、brake-on counterは「速さ7以上 かつ velocityがFacingから95°未満」なら10、そうでなければ0で始まる（§3.1.1）。FacingがVelocityから95°以上で着地すると counter 0 なので、最初のRun frameで:

1. stickがFacingから95°以上 → 旋回しない。velocityがFacingの後ろ側なので加速の枝に入らず、`NormalBrakeFrame` で減速: 速さ **−1.4**。
2. counterが10未満なので Brake ではなく Pivot の枝へ。このframeのvelocityは**前のvelocityの向きのまま**（大きさだけ −1.4）。
3. 次frameから Pivot（§6.1）: 速さと向きを保ったまま Facingだけ回り、到達したframeに水平の速さ全部がstick方向へ向く。

Wikiの3点（最初のframeは向き不変で −1.4、Pivot中は保持、到達でshift）はすべてこの流れと一致する。FacingとVelocityの差の境界は、速さ7以上なら **95°**（counterの初期化）、7未満なら **90°**（velocityがFacingの後ろ側かの判定）[Game code 1.0.0、ただし境界付近は実機未確認]。

元ソース: [re100 `PlayerActionGroundMoveControl::appear` L584–L638](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L584-L638) / [re100 `calcInitBrakeOnCounter` L669–L715](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L669-L715) / [re100 `updateNormalMove` L1468–L1493・L1619–L1625](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L1468-L1625) / [re100 `PlayerActionPivotTurnControl::update` L2117–L2210](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L2117-L2210)

RE裏付け: 一致（3点とも）。差異: 速さ7未満ではVelocityとの差の境界が90°。

### 6.3 Quickturn

[Wiki] <https://smo.wiki/Quickturn>

- midair等でstickがFacingから **>=135°**離れるとangular velocityが **25°/fr**へ即上昇。
- angle差が135°未満になった後、stickを固定するとangular velocityは通常 **2.5°/fr²**で減衰。
- joystickをMarioの回転に合わせて回し続け、常に135°以上を保つのがRevolving Quickturn。
- TASでは最後だけstickをcounter-rotateし、回転量を細かく調整できる。
- significant skew中にはQuickturnが使えない例があり、exact criterionは未整理。

RE裏付け: 一致 [Game code 1.0.0]（式も1.0.0 decompileで確認、§6.5）— 空中の旋回は `PlayerActionTurnControl` に `JumpTurnAngleFast` **135°**・`JumpTurnAngleFastLimit` **25°/fr**・`JumpTurnAccelFrameFast` **1f** が渡され、θ ≥ 135° で1frameに25°/frへ上がる。135°未満になった後の減衰は `FastLimit / JumpTurnBrakeFrame` = 25/10 = **2.5°/fr²**。Wikiの3つの値がすべてPlayerConst既定値から出る。逆回しで回転量を調整できるのは、stickの逆回し角 `δ` だけ角速度が減る（`δ` が大きければ0）規則による（§6.5）。

[Game code 1.0.0] Run中は `Fast` = 45°、`FastLimit` = 通常の上限と同じ `L(s)`（6.5〜8.5°/fr）、`AccelFrameFast` = 5（§3.1.2）。**地上には空中のような25°/frへ跳ね上がるQuickturnは無く**、45°以上の差では角速度が1 frameに `L/5` ずつ上がり `L` で一定になるだけ（`s ≤ 14` で L = 8.5）。[Game code 1.0.0 + 計算] 止まった状態から回り始めると、各frameの回転は 1.7, 3.4, 5.1, 6.8, 8.5, 8.5…°、累計は **1.7, 5.1, 10.2, 17.0, 25.5, 34.0°**（1〜6 frame）。4 frameで約17°しか回らない。95°以上の差はstickを回していない限り Brake / Turn / Pivot（§3.11・§6.1）になり、旋回ではない。wallonice（2026-10-15）の「その角度まで約4fのquick turnが要る、slow turnと呼ぶべき」は、この遅い立ち上がりと整合する。Spinの判定（§7.1）はMarioのstateと無関係にstickの履歴だけで決まるので、回り始める前にSpinが成立しうる（PlacidMink）[Game code 1.0.0]（入力を受け付けない間も `SpinInputAnalyzer` は毎frame更新される。§7.1）。

元ソース: [re100 `updateNormalMove` L1258–1295（`L(s)` と setup）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L1258-L1295) / [re100 `PlayerActionTurnControl::update` L2538–2677](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L2538-L2677)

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

RE裏付け: 一致 [Game code 1.0.0] — 観測の数値は空中の既定値で説明できる。角速度 `ω` は毎frame**回転の前に**更新され、Facingは「入力方向へ最大 `ω` 度」回るだけなので、targetに着いても `ω` は残る（見た目はclamp、内部は保持）。

- 118°・`ω`=3 で target 120° → 加速 +0.3（= `JumpTurnAngleLimit 6 / JumpTurnAccelFrame 20`）で `ω`=3.3、回転は残り2°で止まる。
- 次に target 180° → +0.3 で3.6°回る（123.6°）。
- target 120° を維持（θ < `JumpTurnAngleStart` 1°）→ `6 / JumpTurnBrakeFrame 10` = **0.6** 減る。次に加速すると `3.3 − 0.6 + 0.3 = 3`。
- neutral 1f: `ω` は0.6減るだけで0にならない（保持できる）。ただしstick履歴が消えるので、次frameの逆回し・回し続けの判定は働かない。
- 「逆向き0.3°/frから始まる」: `ω` = 0 から通常加速すると最初のframeは0.3°/fr。

state別の定数: 空中は JumpTurn系（上の値）、Crouch Walkは SquatWalkTurn系（§6.5の表）。Runは §3.1.2（上限 `L` は6.5〜8.5、AccelFrame・BrakeFrame 20 → 1frameに `L/20`。速さ14以下の `L` = 8.5 で±0.425、`L` = 6.5 で±0.325）。

→ [Game code 1.0.0]: Marioの地上stateで地上移動制御（`PlayerActionGroundMoveControl::update`）で動くのは Run（3D の `exeRun`、2D の `exeRun` / `exeBrake` / `exeTurn`）・地上CT（step 15以降）・DamageFire の `exeRun`（溶岩で跳ねた後に走る部分）・SandSink の `exeRun` / `exeWait`。地上Spinも制御を持つが、地面に沿わせる処理（`updateNormalAndSnap`）だけを使い、旋回は無い（§9の速度へのsnap）。旋回の値は `updateNormalMove` が毎frame PlayerConst の Round 系から設定する（ForceRun中だけ Force 系に替える）ので、**これらはすべて Run と同じ旋回（Limit 6.5〜8.5・AccelFrame 20・BrakeFrame 20、§3.1.2）**。ice の床では `updateSkateMove` の IceRound 系（§3.1.3）。Crouch Walk は SquatWalkTurn 系、空中は JumpTurn 系（§6.5）。移動方向がFacingに従うか（§3.1.1 のconstructorの表）は state ごとに違い、DamageFire は「移動方向 = 旋回後のFacing」を有効にしない（移動はstickの向き、旋回はFacingだけ）。水泳（`PlayerStateSwim`）の旋回は読んでいない。
元ソース: [re100 `updateNormalMove` L1258–L1295（Round系の設定）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L1258-L1295) / [LunaKit Ghidra 1.0.0（`PlayerStateDamageFire` のconstructor）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L13839-L13880) / [LunaKit Ghidra 1.0.0（`PlayerStateSandSink` のconstructor）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L15087-L15144)

### 6.5 空中・Crouch Walkの旋回（`PlayerActionTurnControl`）

[Game code 1.0.0]（設定値・毎frameの式とも。1.0.0のGhidra decompileで作業ブランチの読みと照合）

**どこで使われるか**（[Game code 1.0.0]）: 空中の移動制御 `PlayerActionAirMoveControl` がコンストラクタで `PlayerActionTurnControl` を作り、`setup(JumpTurnAngleStart, JumpTurnAngleFast, JumpTurnAngleLimit, JumpTurnAngleFastLimit, JumpTurnAccelFrame, JumpTurnAccelFrameFast, JumpTurnBrakeFrame)` を呼ぶ（LunaKit REの逆アセンブルで確認）。既定値は **1° / 135° / 6° / 25° / 20f / 1f / 10f**（PlayerConst既定値で、romfs BYMLの実値とは別）。Crouch Walk（`PlayerStateSquat::exeWalk`、master Matching）も同じクラスを `RoundMinDegree 0.5 / 180 / SquatWalkTurnSpeed 30 / 30 / SquatWalkTurnFrame 10 / 1 / 10` で使う。地上のRunの設定値は §3.1.2 [Game code 1.0.0]、Pivot（別クラス `PlayerActionPivotTurnControl`）は §6.1 [Game code 1.0.0]。

**毎frameの式**（1.0.0 decompileで確認）。角速度を `ω`（°/frame）、現在のFacing（`up` に垂直な面へ射影）と入力方向のなす角を `θ`、stick長の係数を `k = clamp(|入力| / 0.8, 0.25, 1)` とする。設定値の名前は `Start` / `Fast` / `Limit` / `FastLimit` / `AccelFrame` / `AccelFrameFast` / `BrakeFrame`。

```text
// 入力なし: Facingは変えず、ω -= Limit / BrakeFrame（0未満にはしない）。stick履歴は消す
if θ < Start:            ω = brake(ω, Limit / BrakeFrame)            // 向きが合っている
elif θ ≥ Fast:           ω = min(ω + FastLimit / AccelFrameFast, FastLimit)
elif ω ≥ k·Limit:        ω = brake(ω, FastLimit / BrakeFrame)        // 上限超過の減衰
else:                    ω = min(ω + k·Limit / AccelFrame, k·Limit)
Facing = 入力方向へ最大 ω 度だけ回す（行き過ぎない）
```

| 量 | 式 | 空中（Jump系） | Crouch Walk |
|---|---|---|---|
| Quickturnになる角度 | `Fast` | **135°** | 180°（真後ろのみ） |
| Quickturnの角速度 | `FastLimit`（`AccelFrameFast` = 1 なので1frameで到達） | **25°/fr** | 30°/fr |
| 上限超過時の減衰 | `FastLimit / BrakeFrame` | **2.5°/fr²** | 3°/fr² |
| 通常の加速 | `k·Limit / AccelFrame` | **0.3°/fr²**（k=1） | 3°/fr² |
| 通常の上限 | `k·Limit` | **6°/fr**（k=1） | 30°/fr |
| 向きが合っている（θ < Start）・入力なしの減衰 | `Limit / BrakeFrame` | **0.6°/fr²** | 3°/fr² |

- **stickの倒し具合:** 通常の加速と上限は `k` 倍（stick長0.8以上で最大、最小は0.25倍）。Quickturn（θ ≥ 135°）は `k` に関係なく25°/fr。
- **stickを回す入力**（前frameの入力方向との角を `δ`、直近5frameの `δ` の平均を `δ̄` とする。前frameとの差が70°以上なら履歴を消す）:
  - **逆回し（counter-rotate）:** stickを今の回転と逆向きに `δ` 回すと、そのframeの加減速の前に、`δ < max(Start, ω)` なら `ω` を `δ` だけ減らし、そうでなければ **`ω = 0`**。
  - **回し続け（Revolving）:** stickを今の回転と同じ向きに回していて、Facingから見た最短の回転方向が逆になった（stickがFacingより180°以上先へ行った）とき、`δ̄ > 10°` か `δ > 3°` なら、最短方向ではなく**stickを回している向きへ `ω` だけ回り続ける**。入力がFacingの真後ろ（ほぼ180°）のときも回転の向きは同じ規則で決まる。
- **Facingが大きく傾いているとき（空中のみ）:** Marioの `up` と重力の逆向きのなす角が85°を超えると、Facingは入力方向へ**即座に一致**し、`ω = FastLimit`。入力なしなら今のFacing（`up` が下向きなら反転）。Skew中にQuickturnが使えない例（§6.3）と関係するかは未確認。
- **Crouch Walkの移動方向:** 入力がFacingから95°超（`isOppositeDir`）で、stick履歴が無い（Walkに入った最初のframe等）か stickがほぼ止まっている（`δ̄ ≤ 1°`）間は、**velocityの向きは入力方向へ即座に切り替わり**、Facingだけが上の式で回る。それ以外はvelocityの向き = 旋回後のFacing。速さは常に `SquatWalkSpeed`（3.5）で stick長に依らない（master Matching）。
- **上限付近の比較は `≥`**（[Game code 1.0.0]）: 通常範囲で `ω ≥ k·Limit` なら `FastLimit / BrakeFrame` で減る。`ω` が上限にちょうど達した次のframeに減速の枝へ入るので、上限付近では鋸歯状に振れる。空中（Jump系、k=1）は `6 → 3.5 → 3.8 → … → 5.9 → 6 → 3.5`（10frame周期）、Run は `8.5 ↔ 8.075`（§3.1.2）。θ ≥ `Fast` の枝は `min(ω + …, FastLimit)` なので振れない。VC（`ω ≥ 上限 − 0.001` で減衰）と一致。
- 直近5frameの `δ` の平均 `δ̄` は「最大5個の和 ÷ 5」（履歴が5frame未満でも5で割る）。
- [Current code: VC 0fa6d00] 実測に合わせたVCの旋回も `ω ≥ 上限 − 0.001` で 2.5°/fr² の減衰に入る（`≥`）が、空中Cap Throw中だけ `>` にしている。差異: コードでは空中CTもJumpと同じ設定・同じ比較（SpinCapのコンストラクタは `setupTurn` を呼ばない、§5.4 [Game code 1.0.0]）で、次の実測でもVC（0fa6d00）の `>` はゲーム実挙動と一致しない。
  - [実測 1.3.0]（エミュ + LunaKit、`DevTestShapesStage` 平地・`abs_joystick`、実機計測は未）:
    - **通常 Jump**: 横90°入力で `+0.3°/fr²` 加速し `6.0000°/fr` の次 frame に **`3.5000°/fr`**（`6.0 − 2.5`）、以降 `3.8 → 4.1 → 4.4` の鋸歯状（`≥` を確認）。
    - **空中 Cap Throw（`PlayerStateSpinCap` の `SpinAir` 24f、`vy = 5.70 → -1.20`）**: neutral `Y` 後の `SpinAir` step 1 から通常旋回領域（約135°未満）へ入力し続けたところ、`dAng = -0.3, -0.6, …, -5.7` → **step 20 で `-6.0000°/fr`** → **step 21 で `-3.5000°/fr`** → step 22 `-3.8000` → step 23 `-4.1000` を観測。**空中CT中も比較は `≥`（Jump と完全同一の `6.0 → 3.5` 鋸歯）**であり、`[Game code 1.0.0]` と一致、VC（0fa6d00）の「空中CT中だけ `>`」は実挙動と不一致と確定。
    - 副次確認: (1) 空中CT中に `θ ≥ 135°` となる入力では **`25.0 → 22.5 → 20.0 → …`（Quickturn 25°/fr、−2.5°/fr² 減衰）** が発生し Jump と同一。(2) 24f 目の `SpinAir → Fall` 遷移（`vy = -2.70`）で **`ω` は 0 へリセット**され `0.3, 0.6, …` から再加速する。(3) `SpinAir` step 0 に stick が入っていると Facing がその方向へ即座に揃うため、step 1 から通常旋回しても 6.0 に届くのは step 20、減衰が見えるのは step 21〜23 の 3f だけになる。

元ソース: [PlayerActionTurnControl.cpp L36–344（`update`、作業ブランチ）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/branch-PlayerActionTurnControl/files/src/Player/PlayerActionTurnControl.cpp#L36-L344) / [L15–25（`setup` の引数順）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/branch-PlayerActionTurnControl/files/src/Player/PlayerActionTurnControl.cpp#L15-L25) / [LunaKit RE `AirMove_ctor.s` L38–89（JumpTurn定数での `setup`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/s/state/AirMove_ctor.s#L38-L89) / [master PlayerConst.cpp L201–207（JumpTurn既定値）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L201-L207) / [master PlayerStateSquat.cpp L190–240](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateSquat.cpp#L190-L240) / [master PlayerActionFunction.cpp L7–45（`accel` / `brake` / `isOppositeDir`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerActionFunction.cpp#L7-L45) / [re100 `PlayerActionTurnControl::update` L2276–L2692（1.0.0 decompile。上限の比較は L2590–L2612）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L2276-L2692) / [re100 `calcTurnPowerRate` L2748–L2772](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L2748-L2772)

上の毎frameの式は、作業ブランチの読みと1.0.0 decompileが一致する（`ω ≥ k·Limit` は `≥`、逆回しは境界 `δ ≥ max` で0、回し続けは `δ̄ > 10` か `δ > 3`、70°で履歴を消す判定は `cos 70° = 0.342`）。傾き85°超の処理が空中だけなのは、設定 `_89` が空中で立つためと推定 [Game code推定]。95° + `δ̄ ≤ 1` の判定はRunでも同じで、Brake / Pivotの入口になる（§3.11）。

[Game code 1.3.0] RE裏付け: 一致（傾きによる目標方向の切り替え）。空中の設定で `dot(up, 真上) < 0.087155744`（約85°を超える傾き）なら、入力がある間は旋回の目標を直接stick方向に置き、角速度に上限の25°/Fを代入する。目標までの角度が25°を超えていても、目標はそのFに切り替わる。姿勢の補間は別に進む（§17.2）。

§10.4の1.0.0参考走で「689〜692はyawが毎frame 25°」とあるのはCT前。アニメの骨が逆さでも、この判定に使う体のupまで傾いているとは限らない。通常のQuickturnでも25°/Fになるため、yawだけではどちらが働いたか決められない [要再検証]。

元ソース: [smo-practice-3 RE（1.3.0の空中投げ・Skew・壁際の移動）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/05f0cb277462b368ac5c3d4ca143322bb3185f94/docs/re/kfr_physics_130.md) / [滝の国の走行記録](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/6dbd9ac815b78089a5c93520cbf91dd65474ff6a/research/kfr-cascade/README.md)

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

[Game code 1.0.0]（master `PlayerStateGroundSpin::exeGroundSpin`、Matching）

```cpp
v      = 地面に沿わせた水平velocity * 0.95;            // GroundSpinBrakeRate
vmax   = max(|v|, 8);                                  // GroundSpinMoveSpeedMax
v     += 0.5 * stick;                                  // GroundSpinAccelRate。stickは長さ込み
v      = limitLength(v, vmax);
velocity = v - 地面法線 * 7;                           // GravityMove
Facing = normalize(v)（0なら維持）、姿勢のupは**真上**へ補間
if (step >= 90) 終了;                                  // GroundSpinFrame
```

- 8より速く入ったときは毎frame5%減り、stickを入れても**速さは `0.95|v|` を超えない**が、向きはstick方向へ曲がる（速さを保ったまま曲げられる）。8以下ではWikiの `v_t = 0.95 v_{t-1} + 0.5j`、cap 8 と同じ。
- 0〜90 stepの91 frameで終わる → Wikiの91fと一致。
- Facingは毎frame、加速後の水平velocityの向きにする → 「Facingは毎frameVelocity Angleへsnap」と一致。姿勢のupは地面法線ではなく重力の逆（真上）へ寄せるので、坂の上でもSpin中は直立に戻る [Game code 1.0.0]（`rs::slerpUpFront`、all: Spinは `slerpUpFront(up = 真上, front = 速度の向き, 0.15, 0°)` を呼ぶ。最大角0なので目標のupは真上そのもので、姿勢のupを毎frame15%ずつ真上へ寄せ、Facingは速度の向きにそのまま合わせる。— [all `rs::slerpUpFront` L10689–L10758](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L10689-L10758)）。
- 開始判定 `PlayerJudgeStartGroundSpin` は「Spin判定が成立中 かつ 接地」だけ。Wikiの「Run / Brake / Turn / Pivotへ入る最初のframeに開始」にあたる条件は、この判定を呼ぶ Run state（`PlayerStateRunHakoniwa2D3D`、decomp未実装）の側にある。
  - [Game code 1.0.0]（`PlayerStateRunHakoniwa2D3D`）Run stateの外側は `Run3D` / `GroundSpin3D` / `Run2D` の3 nerve。Run stateに入るframe（`appear`）に地上Spinの開始判定をし、成立すれば最初から `GroundSpin3D`。`Run3D` 中は毎frame、内側のRun（Run / Brake / Turn / Pivot / RunAfterTurn / WallPush のどれでも）のexeの**後**に開始判定をし、成立すればそのframeに `GroundSpin3D` へ切り替える（内側のRunのexeはそのframeは実行済み）。地上Spinが終わったとき（91frame）にstickが入っていれば `Run3D` へ、入っていなければRun stateを終える（Wait）。
  - 開始判定はSpinのbuffer（30frame）が有効で接地していること（`PlayerJudgeStartGroundSpin`）なので、**Run stateにいる間ならbufferが立った最初のframeに始まる**。Wikiの「Run / Brake / Turn / Pivotへ入る最初のframe」は、bufferを先に作ってからRunへ入る使い方での見え方で、Run中にbufferが立った場合もそのframeに始まる。
  - [Game code 1.0.0]（`PlayerStateRunHakoniwa2D3D` のconstructor）外側のRun stateは `PlayerJudgeStartGroundSpin` と `PlayerJudgeWaterSurfaceRun` を作り、`appear`・`exeRun3D` が開始判定に使うのは前者。内側の `PlayerStateRunHakoniwa`・`PlayerStateGroundSpin`・`PlayerStateRun2D` の3つもここで作る。— 元ソース: [LunaKit Ghidra 1.0.0（`PlayerStateRunHakoniwa2D3D` のconstructor）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L15021-L15086)
  - actorは `GroundSpin3D` 中にJumpすると Spin Jump（jump種別12、回転の向き付き）、CTなら trigger 0x1b / 0x1c（回転の向き）付きのCTにする。 → 0x1b（bit 27）= 反時計回り → `DoubleLeft`、0x1c（bit 28）= 時計回り → `DoubleRight`。同じtriggerは地上SpinからのSpin Jump中（`exeJump`）のCTでも立つ（§8.0 の bit 27/28 の表、[Game code 1.0.0]）。
  - 元ソース: [bulk `PlayerStateRunHakoniwa2D3D::appear` L77556–L77585](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L77556-L77585) / [bulk `update` L77586–L77627](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L77586-L77627) / [bulk `exeRun3D` L77823–L77882](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L77823-L77882) / [bulk `exeGroundSpin3D` L77883–L77907](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L77883-L77907) / [bulk `PlayerActorHakoniwa::exeRun` L33855–L34140](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L33855-L34140)
  - RE裏付け: 一致（Wiki「bufferの間にRun等へ入ったframeに開始」「Spin中Facingは速度へsnap」）。差異（Wikiの書き方と）: Run中にbufferが立てばそのframeに始まる（入る瞬間に限らない）。Wiki記載なし: 終了時にstickが無ければWaitへ。

元ソース: [master PlayerStateGroundSpin.cpp L33–66](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateGroundSpin.cpp#L33-L66) / [master PlayerJudgeStartGroundSpin.cpp L11–13](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeStartGroundSpin.cpp#L11-L13) / [master PlayerConst.cpp L367–370](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L367-L370)

RE裏付け: 一致（5% decay、cap 8、0.5j、91f、Facing snap）。

[Game code 1.0.0]（master `al::SpinInputAnalyzer::update`、Matching）Spin判定は毎frame、stickの位置を128frame分の履歴に積み、次の処理をする。

```cpp
change[now] = cross(stick[now-1], stick[now]) * 0.5;   // 原点と連続2点の三角形の符号付き面積（CCWが正）
sum = 0;
for (i = 0; i < 70 && i < usable; i++) {
    if (i >= 30 && |sum| >= 5 && dot(normalize(stick[now-i]), normalize(stick[now])) > 0.7) {
        direction = sign(sum);  timer = 31;  usable = 0;   // 成立。同じ更新の最後の行で30になる
        break;
    }
    sum += change[now-i];
}
if (timer > 0 && --timer == 0) direction = 0;
```

- windowは「現在を含む直近 31〜70 frameのstick位置」で、**短いwindowから順に**調べ、最初に条件を満たしたもので成立する。Wikiの「31f〜70f、area ≥ 5、first/last角度差 `acos(0.7)` 以内」と一致する。
- 面積はstickの生の位置（長さ込み）で計算するので、小さい半径の回転は面積が小さい。一方、window の**最初と最後のframeのstickは正規化して比べる**ので、どちらかがneutral（長さ0）だと内積0で成立しない。
- 成立すると方向（CCW / CW）が**30 frame**保持される（Wikiの30f buffer）。class自体にも、値を読む `PlayerInput::isSpinInput()` にも「消費」する処理が無いので、Spinを開始してもbufferは減らない（Wikiの「Crouch/SJ等で中断してもbufferが残っていれば再Spin可能」と整合）[Game code 1.0.0]。
  - [Game code 1.0.0] `PlayerInput::isSpinInput()` は `SpinInputAnalyzer` の方向が0でないかを読むだけである。元ソース: [re100 `PlayerInput::isSpinInput` L5745–L5753](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L5745-L5753) / [master SpinInputAnalyzer.h（`mSpinDirection` の位置）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Controller/SpinInputAnalyzer.h)
- 成立と同時に履歴の使用数が0に戻るので、**次の成立は最短でも31 frame後**。30f bufferは31 frame目の更新で切れるので、stickを回し続けても方向が0になる更新が少なくとも1回挟まる [Game code 1.0.0]（読み出しと更新の順序、下）。
  - [Game code 1.0.0]（`PlayerInput::update`）`SpinInputAnalyzer::update` は **Marioのstateに関係なく毎frame**、`PlayerInput::update` の中で呼ばれる。入力無効timer（Appendix D）が立っているframeだけ、stickの値の代わりに0を積む。`PlayerInput::update` はMarioの1frameの最初（stateのexeより前）なので、Spinの判定はそのframeの更新後の値を読む。成立したframeを含めて30frame（成立の更新でtimer 31 → 30、以後毎frame −1、0になった更新で方向が消える）有効で、次の成立は履歴31個が必要なので、その間に方向が0のframeが必ず1つ以上ある。— 元ソース: [bulk `PlayerInput::update` L51933–L52144](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L51933-L52144) / [bulk `PlayerActorHakoniwa::movement` L30331–L31580](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L30331-L31580) / [master SpinInputAnalyzer.cpp L15–53](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Controller/SpinInputAnalyzer.cpp#L15-L53)
  - RE裏付け: 一致（PlacidMink「回り始める前にSpinが成立しうる」— 旋回と無関係に履歴が積まれる）。

元ソース: [master SpinInputAnalyzer.cpp L15–53](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Controller/SpinInputAnalyzer.cpp#L15-L53)

RE裏付け: 一致（31〜70f window、area ≥ 5、`acos(0.7)`、30f buffer）。ただしwindowの最初と最後のframeのstickはneutral不可。

### 7.2 Spin Jump

[Movement Data]

- horizontal forward cap **8**、fully vectored total **11.3137**。
- initial `min(v1,8)`。
- accel 0.5 / 1 / 0.3。
- fully vectorまで27f。
- TJ chainでJump1またはJump2になり得る。
- vertical: vY **19.6**、gravity **0.4**、height **490u**、peak49f。

RE裏付け: 一致（Jump種別12、`SpinJumpPower` 20 / `SpinJumpGravity` 0.4 / `SpinJumpMoveSpeedMax` 8）。— 元ソース: [LunaKit RE `re-batch2/player-physics/states.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/states.md) §3.2 / [LunaKit RE `re-batch2/player-physics/PlayerConst_table.tsv`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst_table.tsv)

### 7.3 Spindrill

[Wiki/Movement Data]

- 1f目 horizontal velocity **0**。
- initial vY **-36.5 u/fr**。
- gravity **1.5**。
- terminal **-45**。
- Spindrill中Facingは基本固定。

[Wiki] crouch release / CTでcancel可能だが、**最初の6fはSpin Jumpへ戻れない**。この6f以内にreleaseしても6f Spindrillになる。以後cancelするとSpin Jumpへ戻り、downward velocityは **35 u/fr**。cancel後はDouble Jumpへ繋いでTJ setupにもできる。

[Decomp PR #1327 / Matching]（`PlayerStateJump::updateNerveDownFall` / `exeJumpSpinGroundDownFall` / `exeJumpSpinGround`。Spindrillのnerve名は `JumpSpinGroundDownFall`）

```cpp
// Spindrill（JumpSpinGroundDownFall）
if (最初のframe) velocity = 重力方向 * SpinJumpDownFallInitSpeed;   // 35。水平は0になる
velocity += 重力方向 * 1.5（上限45）;                              // SpinJumpDownFallPower / SpeedMax
if (step >= DownFallFrameMin /*5*/ && !crouch hold) {
    接地中なら終了、そうでなければ Spin Jump（JumpSpinGround）へ戻る;
}
// 戻ったSpin Jumpの最初のframe: 通常のSpin Jump初期化の後、velocity = 重力方向 * FallSpeedMax(35)
```

- 1f目は velocity 全体を下向き35に置き換えるので水平は0、初frameの値は 35+1.5 = **−36.5**（Wikiと一致）。
- releaseの判定は step 5（6 frame目）から。step 0〜4 でreleaseしても6 frame目まではSpindrill → Wikiの「最初の6fは戻れない」と一致。
- cancel後のSpin Jumpは最初のframeに下向き **35**（`FallSpeedMax`）で始まる。水平は0のまま（Spin Jumpのcap 8は `min(水平,8)` = 0 から加速）。Spin Jump中はいつでもGP入力で再びSpindrillへ入れる。
- 月面: `SpinJumpDownFallInitSpeed` が **0** なので、月面のSpindrillは初frameが **−1.5** から始まる。cancel後の35は `FallSpeedMax`（月面でも35）なので変わらない [romfs 1.3.0の値]。

元ソース: [PR #1327 PlayerStateJump.cpp L783–837（`updateNerveDownFall` / `exeJumpSpinGroundDownFall`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L783-L837) / [L903–950（`exeJumpSpinGround`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L903-L950) / [master PlayerConst.cpp L278・L281・L374–376](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L278-L281)

RE裏付け: 一致（−36.5、6f、cancel後35）。

#### 7.3.1 Moonの直前にSpindrillを始める

[Discord観測]（Intral 2026-09-07 `1546609296866025602` `1546609406890999900` `1546610231356690632`、Bela 2026-10-21 `1562572589723942965`）: Moonへspin jumpで向かい、取る1 frame前にSpindrillを始めると、Moon取得の「warp」が大きく縮む。そのかわりSpindrillで数frame失う（Intral）。Belaは「down throwはSpindrillしなくても遠くへ届く」（そのMoonではvaultを遅らせたいのでSpindrillしなかった）。

- 「warp」がMoon取得時のMarioの位置の移し替え（取得デモの位置）を指すのかは発言から確定できない [要再検証]。Moon取得の記録は§29.12。Moon取得デモでのMarioの位置は、開始時の扱いは分かっていて（次の項目）、デモ中の移動だけ [未RE]。
- [Game code 1.0.0]（`PlayerActorHakoniwa::startDemoShineGet`）デモの開始時、captureしていなければMarioの位置は**動かさない**（入力を止めてpuppetを始め、Demo nerveへ移るだけ）。capture中だけCappyの追従位置へ `resetPosition` する。したがって「warp」は開始時の位置の移し替えではない。— 元ソース: [bulk `startDemoShineGet` L33010–L33059](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L33010-L33059)

  [Game code 1.0.0] デモ中については、Mario自身のDemo nerveの処理（`PlayerActorHakoniwa::exeDemo`）は空で、デモ中にMario側の処理が位置を動かすことは無い。Moon取得のsceneの処理（`StageSceneStateGetShine::exeDemoGet`）は、Moonを「デモ用Marioの位置」（= Marioの今の位置）へ置き直す。`exeDemoGetFirst` は `rs::replaceDemoPlayer`（位置をリセットして当たり判定を作り直す関数）を呼ぶが、渡す位置はMarioの今の位置で、変わるのは向き（cameraの方）だけ。デモ中の位置の動かし方（デモ側・puppet側）と、「warp」がどの処理か（puppet経由の移動・別のデモ）は分かっていない [未RE]。— 元ソース: [bulk `exeDemo` L37061–L37071](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L37061-L37071) / [LunaKit Ghidra 1.0.0（`StageSceneStateGetShine::exeDemoGetFirst`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_scene.c#L38919-L39022) / [LunaKit Ghidra 1.0.0（`exeDemoGet`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_scene.c#L39023-L39274)

### 7.4 Perfect Spinpound

代表的に4fまたは5f。1〜2fのSpindrill timing差で変わり、flat groundでは通常4f setupが不可能なことが多い。Spinを別animation中にbufferし、SP → Roll等を最短化する。

Spinpoundは通常GPと異なり**Downthrowができない**ため、そのwindow待ちなしでRollへ入れる。

### 7.5 Soft / Silent Spinpound

[Wiki]

- **Soft Spinpound**: Spindrillがgroundへ当たるframeにJumpをbuffer。GP判定が必要なobject等には作用するが、後のJumpはGPJではなく通常Jump/Double Jump。soft-SP Doubleの後はhorizontal velocityがないためTJへは繋がらない。
- **Silent Spinpound**: landingと同時にCappyがreturn。音/particleが消えるだけでfunctional differenceはなく、GPJも可能。

#### 7.5.1 GP Moon地点（DigPoint）でMoonが出ないことがある

[Discord観測]（Bela 2026-10-16 `1560643662197559327` `1560754402409709639`、2026-10-17 `1561110561125834754` `1561120611143520307`、Intral 2026-10-17 `1561110500312621057`、PlacidMink 2026-10-17 `1561110696337342685`）: GP Moon地点を完璧なSpinpoundで叩いてもMoonが出ないことがある（6回連続で出ない例もある、Intral）。Luncheonの「behind the mountain」、Lake start、Lostなど決まったMoonで起きる。Belaは最後に「位置が関係すると思う」と書いたが、条件は未決着。

[romfs 1.3.0]（`ObjectData/DigPoint.szs`）: GP地点の `DigPoint` は `Body`（MapObj、半径125）と `Smell`（Eye、半径200。犬が嗅ぐ範囲と推定）の2つのsensorを持つ。Moonは隠れた状態で持っていて、出現の遅れ（`AppearDelayTime`）8。clipping半径500。

→ [romfs 1.3.0]（`ObjectData/DigPoint.szs` の `InitSensorHintPhoto.byml`）: 写真のヒントの地点（`DigPointHintPhoto`。`DigPoint::init` は class 名が `DigPointHintPhoto` のときだけ suffix `HintPhoto` で初期化する [Game code 1.0.0]）は別の設定を使い、`Body` は **半径175・中心は原点の19下**（Y −19）。`Smell` は同じ200・原点。

- [Game code 1.0.0]（`DigPoint::receiveMsg`）GP Moon地点がGPを受けるのは次を**すべて**満たすmessageだけ。
  1. DigPointが待機のnerve（Moonを出す前）。
  2. 受けたsensorが `Body`（半径125）。`Smell`（200）では受けない。
  3. messageが Mario・Cappy系のGP（`isMsgPlayerAndCapObjHipDropAll`）か、釣り上げ・Cheep Cheepのキス・回転攻撃・Sherm（tank）の弾。
  4. **MarioのGP（`isMsgPlayerObjHipDropAll`）なら、そのmessageを受けた瞬間にMarioが接地していること**（`rs::isPlayerOnGround` → Marioの `rs::isOnGround`。前frameの衝突で床に当たり、床から離れる向きに動いていない、§3.3）。接地していなければそのmessageは捨てる（失敗を返すだけで、次のmessageは受けられる）。
  5. 写真のヒントで出す種類の地点は、そのヒント写真を見ていること（`rs::checkSavedHintPhoto`）。

  距離そのものの判定は無く、sensor同士の重なり（前frameの位置で作るpair、§2.5）と、そのframeのMarioの接地の組み合わせで決まる。失敗の形の候補と攻撃sensorの寸法・送信条件は下に示す。
  元ソース: [bulk `DigPoint::receiveMsg` L6118–L6208](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L6118-L6208) / [bulk `rs::isPlayerOnGround` L116947–L117012](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L116947-L117012) / [bulk `rs::isOnGround` L109970–L110006](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L109970-L110006)

  → [Game code 1.0.0]（`DigPoint::exeWait` / `exeItemDelay`）: `exeWait` は振動（Marioが接地しているかで振動の開始・停止）と、Marioが200以内に60frameいるとGPのtutorialを出す処理だけで、**GPを受けるかどうかには関わらない**（受ける条件は上の `receiveMsg` だけ）。GPを受けると `ItemDelay` へ移り、その **step 7（8frame目）** に中身を出して自分を消す。Moonは地点の位置そのものに、Moon以外のitemは地点の上 120（条件によって240）に出す。romfs の `AppearDelayTime` 8 とこの8frameが同じものかは [Game code推定]（`exeItemDelay` は定数7を使い、ActorParamを読んでいない）。— 元ソース: [bulk `DigPoint::exeWait` L6209–L6406](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L6209-L6406) / [bulk `DigPoint::exeItemDelay` L6407–L6544](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L6407-L6544)

  [romfs 1.3.0（寸法） / Game code 1.0.0（送る条件）]: GP の message を送るのは Mario の **`Foot` sensor（半径40、中心は足元から上40）**で（`PlayerActorHakoniwa::attackSensor` の `Foot`（PlayerFoot）の分岐。obj 向けは `sendMsgPlayerObjHipDropReflect` → `sendMsgPlayerObjHipDrop`、Cappy へは `CapHipDrop`）、送るのは **HipDrop の `Fall` nerve の間だけ**（`PlayerStateHipDrop::isEnableHipDropAttack` = `Fall` nerve かつ `mHipDropMsgIntervalCounter == 0`、decomp master Matching。Jump state では `isEnableTrampleByHipDropAttack`、水中は Swim 側）。`Fall` 中に何かへ当たって GP を hold していると、8 frame（`HipDropMsgInterval` 既定値）は送らない（counter は接地中に減る）。`HipDropStart` の空中停止（`Start`）と着地後（`Land`）には送らない。半径150 の `HipDropKnockDown`（足元中心）は `Land` の最初の step だけ別の message（`HipDropKnockDown`）を送るもので（`attackHipDropKnockDown`、Matching。`PlayerFormSensorCollisionArranger::syncForm` が通常の3D姿勢で `Foot`・`HipDropKnockDown` を有効にする）、名前からは `receiveMsg` の GP の判定（`isMsgPlayerAndCapObjHipDropAll`）に含まれない [推定: message 名から。判定関数の中身は未読]。

  | actor | sensor | 半径 | 中心 |
  |---|---|---:|---|
  | Mario | `Foot`（GP の obj message を送る） | 40 | 足元から上 40 |
  | Mario | `HipDropKnockDown`（Land 最初の step だけ） | 150 | 足元 |
  | DigPoint（通常・`DigPointWater`） | `Body` | 125 | 原点 |
  | DigPoint（通常） | `Smell`（Eye） | 200 | 原点 |
  | DigPointHintPhoto | `Body` | **175** | **下 19**（Y −19） |
  | DigPointHintPhoto | `Smell` | 200 | 原点 |

  上の寸法から、GP が届くのは、Foot の中心（足元 +40）と `Body` の中心の距離が **165 未満**（ヒントの地点は 215 未満）の frame。地点の原点が地面の高さにあり Mario が同じ高さに立つなら、水平の届く距離は約 **160u**（ヒントの地点は約 207u）[推定: 原点が地面の高さにあるとして計算]。
  上の `receiveMsg` の条件（message を受けた瞬間に Mario が接地）と合わせると、成功には「HipDrop の `Fall` nerve のまま Foot が `Body` と重なり、かつその時点で Mario が接地している」frame が要る。`Fall` から `Land` へは接地した frame の `exeFall` の終わりで移るので、その frame の sensor の pair（前frameの位置、§2.5）と接地の判定の順序によっては GP を当てても届かない、という形が「位置が関係する」の候補になる [推定: 1 frame 内の順序での成否は未検証]。GPの攻撃sensorが `Body` に重なっているframeに前frameの衝突でまだ床に当たっていない（着地直前に重なりが成立し、着地後のframeには重ならない等）場合も、GPを当てても出ないので、「位置が関係する」と整合する [Game code推定: 失敗の具体的な形は未検証]。
  元ソース: romfs（1.3.0）`ObjectData/PlayerActorHakoniwa.szs` の `InitSensor.byml`・`ObjectData/DigPoint.szs` の `InitSensor.byml` / `InitSensorHintPhoto.byml` / [LunaKit Ghidra 1.0.0（`attackSensor` の GP の message）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L37640-L37675) / [LunaKit Ghidra 1.0.0（`syncForm`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L48538-L48660) / [master PlayerStateHipDrop.cpp L43–61（`attackHipDropKnockDown`・`isEnableHipDropAttack`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateHipDrop.cpp#L43-L61) / [L124–150（`exeFall`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateHipDrop.cpp#L124-L150) / [LunaKit Ghidra 1.0.0（`DigPoint::init` の `HintPhoto`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_mapobj.c#L54174-L54240)

元ソース: Discord（上記id）

### 7.6 Ground Pound / GPJ / GP中Dive

**定義**: 空中でGP入力 → 空中停止 → 高速落下 → 着地（Land）。code state `HipDrop`（内部 Start / Fall / Land）。

**成立条件** [Game code 1.0.0]: 空中で地面までの高さ ≥ **40**（`HipDropHeight` 既定）。**Long Jump中は不可**。CT中は「GPへcancel可能」区間でのみ（空中CTではCappyを発射したstepから。ボタンはF+9、振り・2投目はF+8、3投目はF+3。§8.5、§10.4参照）。

**数値**:

| 項目 | 値 | source |
|---|---|---|
| 空中停止 | vY 0 を25f | [Movement Data]。RE裏付け: 一致（`HipDropStart` 24frame + 切替frame。下） |
| 落下 | −45（`HipDropSpeed` / `HipDropSpeedMax` 45） | Movement Dataと既定値一致 |
| 着地硬直 | Land step **5〜30** はGPJ・GP Roll・CT（Down throw）、step **24** 以降はRun（`HipDropLandCancelFrame`）、step **31** 以降は通常のJump・CTが可能 | [Game code 1.0.0] |
| GPJ受付 | Land step **5〜30** の先行入力Jump（`JumpHipDropPermitBegin/EndFrame`） | [Game code 1.0.0] |
| GPJ | 初速40・重力1.5（観測38.5、max513、peak27）、horizontal cap 14、Jump1 | 既定 `JumpHipDropPower` 40、[Movement Data] |
| GP CB / GP踏みつけ | 35 / 1.5（観測33.5、max390.5） | 既定 `TrampleHipDropJumpPower`、[Movement Data] |

[Game code 1.0.0]（`PlayerStateHipDrop`、Matching）GPは3つのnerveで進む。

| nerve | 処理 | 終わり |
|---|---|---|
| `Start`（空中停止） | 初frameに**速度を0**にし、Marioの上方向を重力の逆へ揃える（傾きが `CollisionResetLimit` 20°を超えていたら姿勢resetのtriggerも立てる）。以後**速度も重力も加えない** | animation `HipDropStart` が終わったら `Fall` |
| `Fall` | 初frameに `HipDropSpeed` 45、毎frame `HipDropGravity` 45 を重力方向へ足し、`HipDropSpeedMax` 45 で止める → **Fall初frameから下向き45で一定** | 接地（`isOnGroundRunAngle`）で `Land` |
| `Land` | 着地反動。地面に立っている間は地面へ押し付ける | animation `HipDropLand` が終わるか、足場を失ったらstate終了 |

**空中停止の長さはPlayerConstではなく `HipDropStart` animationの長さ**で決まる。[romfs 1.3.0]（`ObjectData/PlayerAnimation.szs` 内 `PlayerAnimation.bfres` の skeletal animation の frame数） `HipDropStart` は **24frame**。`Start` は animationが終わったframe（step 24）に `Fall` へ移るので、空中停止は step 0〜24 の **25frame** になり、Movement Dataの「vY 0 を25f」と一致する [Game code推定: `isAnimEnd` が最終frameで真になる数え方]。ほかに `HipDropLand` 44、`JumpHipDrop`（GPJ）46、`SwimHipDropStart` 30（水中GPの停止）。Start中は速度0のまま動かないので、GP開始時の水平速度はすべて失われる（WikiのGP/SPがmomentumを消すと一致）。

- GP中Diveの受付は `Start` と `Fall`（`isEnableHeadSliding`）、GP着地cancelは `Land` のstep 5〜30（`isEnableLandCancel`）、移動・CT・通常Jumpは `Land` のstep ≥ 24（`isEnableMove`）。ただし `exeHipDrop` は `isEnableLandCancel` を先に調べるので、step 24〜30のJump入力はGPJ、CT入力はDown throwになり、**通常のJump・CTが出るのはstep 31から**。Runだけがstep 24から出る。元ソース: [bulk `exeHipDrop`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_bulk.c#L35360-L35428)。
- 入水判定は `Start` 中は無効、`Fall` の2frame目（step ≥ 1）から有効。
- `Fall` 中にZL/ZRをholdしたまま物に当たる（衝突trigger、decomp未命名）と `HipDropReaction` animationになり、GP攻撃判定は最大8f（`HipDropMsgInterval`）止まる [Game code推定: triggerの意味]。

元ソース: [PlayerStateHipDrop.cpp L102–122（`exeStart`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateHipDrop.cpp#L102-L122) / [L124–151（`exeFall`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateHipDrop.cpp#L124-L151) / [L153–179（`exeLand`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateHipDrop.cpp#L153-L179) / [L51–88（受付の判定）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateHipDrop.cpp#L51-L88) / [PlayerConst.cpp L390–398](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L390-L398)


**派生**:

- **GP中Dive** [Game code 1.0.0]: GPの `Start` / `Fall` 中（Land前）、非接地、何も持っていないときにDive入力でDiveへ。
- **GP Roll**: GP着地中にRoll条件（crouch入力）でRollingへ。初速30（§11.2）。

[Game code 1.0.0]（`PlayerJudgeStartRolling::judgeCancelHipDrop` / `PlayerInput::isTriggerRollingCancelHipDrop`、Matching）GP Rollは次を満たすと成立する。

- 何も持っていない、3D、**地面に触れている**、足元が強制slide床でない。
- 入力: **ZL/ZRをhold**（足元が強制Roll床なら不要）、かつ **Y/Xを押した瞬間、または振り（どちらかの手）**。

判定はGPの `Land` のstep 5〜30（`isEnableLandCancel`）の中だけで、GPJ（先行入力Jump）の次に行われる。GP Rollの初速は30（§11.2）。

[Game code 1.0.0]（`PlayerActorHakoniwa::exeHipDrop`）GP着地後の遷移は2つの区間で分かれる。

| 区間 | 判定順 |
|---|---|
| `isEnableLandCancel`（Landのstep 5〜30） | **GPJ**（先行入力Jump、jump種別0x11）→ **GP Roll**（`judgeCancelHipDrop`、action trigger 0x11）→ CT（trigger 0x12） |
| それ以外で `isEnableMove` | CT → Run開始 → 通常Jump |

GPJとGP Rollを同じframeに入れるとGPJ。これより前に、強制slope・強制Roll・砂・立てない→Squat・天井grab・空中の時間切れ（Fall）を判定する。Dive（`isEnableHeadSliding` かつ接地していない・Y/X か振り）はこの後。action trigger 0x11 = GP Roll は §11.1.1 でも使う。— 元ソース: [bulk `exeHipDrop` L35270–L35429](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L35270-L35429)

元ソース: [PlayerJudgeStartRolling.cpp L17–26](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeStartRolling.cpp#L17-L26) / [PlayerInput.cpp L129–142](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerInput.cpp#L129-L142) / [LunaKit RE `exe_flows.md` L77–78（`exeHipDrop`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/exe_flows.md#L77-L78)

- **GPJ後のTJ chain**: HipDrop stateを通るとchainは0にclearされ、GPJは1段目として数えられる（Single枠）。
- Wait中に「GP着地cancel中」の状態ならGPJ / GP Rollが通常Jumpより先に判定される。

[Wiki] Ground pound <https://smo.wiki/Ground_pound>（rev 10898）/ Ground pound jump <https://smo.wiki/Ground_pound_jump>（rev 11543）/ Cap bounce <https://smo.wiki/Cap_bounce>（rev 12808）:
- GPは**Dive中・LJ中・bonk直後は不可**。**Spin Jump中はGPではなくSpinpound**になる。LJ中でもCap ThrowでFallingに戻せばGP可能。
- GPの空中停止はSpinpoundには無い（Spinpoundは即降下するのでspeedrunで好まれる）。
- **GPJはSpinpound着地後にも出せる**（Spinpound jump）。高さ **513u**、hold無関係。真上へ動き始め、stickで軌道を曲げられる。GP / SPがmomentumを消すので長距離には向かない。
- GP Cap Bounce: 高さ **390.5u**、**22f**、horizontal cap **14 u/fr**。GP CBにはFoot/Catch条件（§10.2）が必要で、満たさないと通常CB（低い）になる。RF中にGP CBするとRFのfull speedへ即到達する。
- 一致: GP中Dive（空中GP animation中にX/Y）、LJ中GP不可、GP Roll（着地後crouch hold + X/Y）、GPJ / GP CB の高さ（513 / 390.5）。
- GPJの受付frame（code: Land step 5〜30）、着地硬直（code: step 24）、空中停止25fは**Wiki記載なし**。

補足（Wiki内部の小差）: Triple jumpページは「full TJはGPJより **36.5u** 高い」と書き（550 − 36.5 = 513.5）、GPJページは **513u** と書く。どちらが正確かはWikiから判断できない。

**未解明**: GP入力から空中停止開始までのframe（§8.5の「GPはinput後さらに1f」説）は一部だけ解決している（§8.5）。

元ソース: [LunaKit RE `re-batch2/player-physics/states.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/states.md) §2.1（Wait中のGP着地cancel）・§2.2（HipDrop / `tryChangeNerveFromAir`）・§4 / [LunaKit RE `re-batch2/player-physics/PlayerConst_table.tsv`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst_table.tsv)

**空中CTからのGP**　[実行log 1.3.0] RE裏付け: 一致（通常重力での停止と落下）。`fsR3` はF711に `HipD` と表示され、F712〜736の25Fは速度が全成分0。F737から接触までvYは−45で一定だった。空中CTのGP受付前にZLを押すと、その入力は無視される。押し続けても新たな押下にならないため、受付後に押し直す必要がある。TT成功例の時刻は§10.4。

**Diveの激突**　[実行log 1.3.0] §3.10の角度判定で激突した `c1` では、F773の水平速度 (−17.70, −9.31) がF774に (1.77, 0.93) となった。直前の水平速度と逆向きに速さ2、上へ12で跳ね返る。無入力では次のFからvYが毎F 0.95減る。記録した激突後の25F（F774〜798）は全てこの式と合う。入力から再計算した接触角は51.74°で55°以内。壁法線と姿勢の直接計測は [要再検証]。

元ソース: [smo-practice-3 RE（1.3.0の空中投げ・Skew・壁際の移動）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/05f0cb277462b368ac5c3d4ca143322bb3185f94/docs/re/kfr_physics_130.md) / [激突・Pop・GPの毎F記録](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/1d6fc77d32f9ee471f4127bd636c5a0aa37fcfff/tools/smo_physics/examples/blind/watch.csv)

### 7.7 Wall Slide / Wall Jump / Ledge Grab

[Game code 1.0.0]（`PlayerStateWallAir` / `PlayerJudgeWallKeep` / `PlayerJudgeWallCatch` 等、Matching decomp部分）。数値はPlayerConst既定値。

| 項目 | 条件 / 値 |
|---|---|
| Wall Slide開始 | 壁に対して `WallKeepDegree` **60°** 以内、`WallKeepFrame` **3f** 押し付け。PlayerConstに `GravityWallSlide` 0.5 があり、wall slide中の重力と推定 [Game code推定] → [Game code 1.0.0] 3fはslide開始後の静止（step 0〜3）、`GravityWallSlide` はslide移動へ渡す重力（中身は [Game code 1.0.0]: 0.5/fr²で加速・上限15）。下の wall slide本体 |
| Wall Jump入力 | wall slide中の先行入力Jump（通常Jumpと同じ5f buffer） |
| Wall Jump | 初速23・重力0.95（観測22.05、max267、peak24）、horizontal 8.6（fall cap 8.6） |
| WJ後入力無効 | **25f**（`WallJumpInvalidateInputFrame`）。[Movement Data] はMoonで30f（Moon用BYML値と推定） |
| WJ履歴 | 連続WJの制限は履歴で管理され、TP（§24.9）でresetされる。CB refreshとは別flag（§10.3.1） |
| Ledge Grab | `WallCatchDegree` **43°**、`WallCatchHeightBottom` 150、`WallCatchHeightEdgeTop` 120 等 |
| Ledge Grab Jump / Release | [Movement Data] Appendix A / B（Release: ledge topから160u下開始、first 9f accel不可） |
| Wall slide中CT | 専用のslide中Spin attackへ |
| LJ中の壁 | 壁へのずれ角 ≤ 55°（`CollisionHitDownAngleH`）でbonk。55°超ならledge grab判定、次に下降中かつ ≤ 60°（`WallKeepDegree`）ならwall slide（§3.10）。旧記述「wall slideではなく激突bonk」は55°以内の場合だけ正しい |

[Game code 1.0.0]（`PlayerJudgeWallKeep::update`、Matching）wall slideに入る判定は、毎frame次を**すべて**満たすと成立する（既定値）。

| # | 条件 |
|---|---|
| 1 | 3D、ForceRun（Rocket Flower等）でない |
| 2 | 下からブロックを叩いた（UpperPunch）後 `WallInhibitAfterPunch` **10f** 以上たっている [Game code 1.0.0]（`PlayerCounterAfterUpperPunch` は毎frameの後処理で+1し、下からブロックを叩いた（`isOnUpperPunchHit`）frameに0へ戻す。master Matching） |
| 3 | 下に地面が見えているなら、その高さ ≥ `WallHeightLowLimit` **120** |
| 4 | 地面に触れていない、壁に触れている、壁のcollision codeが `NoWallKeepWall` でない、運搬物がwall slideを許す |
| 5 | **wall slide履歴の判定**（`judgeEnableWallKeepHistory`、案13）を通る |
| 6 | **下降中**（速度の向きが重力側） |
| 7 | 向き: **Marioの前方向が壁へ正対する向きから60°以内**（`WallKeepDegree`）。さらに、stickが壁から離れる側で、壁法線から60°〜90°の向き（斜め外向き）なら不成立。stickなし・壁へ向かうstick・壁から真っ直ぐ離れるstick（法線から60°以内）は通す（コードどおり。意図は不明） |
| 8 | 水平速度が0でない（> 0.001） |
| 9 | 足元から高さ120の位置から壁の方向へ77の線が壁に当たる（**壁がMarioの胸の高さまである**） |
| 10 | 壁の面に当たっているなら成立。辺・角に当たっている場合は、左右50の位置の壁の向きが今の壁から水平に20°（`WallFollowAngleH`）・縦に30°（`WallFollowAngleV`）以内であること（collisionの境界がある所は除く） |

7は、特定の行動trigger（decomp未命名）が立っているframeだけ「Facing」の代わりに「stickを深く倒した向き」で判定する [Game code 1.0.0]: action trigger 30 を立てるのは actor の `exeJump` で、**Backflip（`isJumpBack`）とSpin Flowerのjump中は毎frame**立てる。この間は wall slide・ledge grab（(a)）の向きの判定にFacingではなく「stickを深く倒した向き」を使う（Backflipは進む向きとFacingが逆なので）。— 元ソース: [bulk `PlayerActorHakoniwa::exeJump` L34693–L34910（trigger 30）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L34693-L34910) / [master PlayerJudgeWallKeep.cpp L63・PlayerJudgeWallCatch.cpp L43](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeWallKeep.cpp#L63-L63)

**このjudgeは1frameの判定で、frame数を数えない**。`WallKeepFrame` 3 と `GravityWallSlide` 0.5 はjudgeでは使われておらず、wall slide本体（`PlayerStateNormalWallSlide`、`Keep` → `Slide` の2 nerve、decompでは全関数ND）で使われる（下の wall slide本体、[Game code 1.0.0]）。

TASへの影響:
- **上昇中はwall slideに入らない**（条件6）。壁に当たっても上昇中は壁沿いに動くだけで、下降に転じたframeから判定される。
- 低い壁・壁の上端付近（条件9）や、地面から120未満の高さ（条件3）ではslideしない。
- LJは条件7の60°とbonkの55°の間だけslideできる（案1）。Diveにはこの判定自体が無い（案7）。

[Game code 1.0.0]（`PlayerStateNormalWallSlide` の Ghidra decompile。数値はPlayerConst既定値）**wall slide本体**は `Keep` → `Slide` の2 nerve。

```cpp
// appear（slideに入るframe）
wallN = 触れている壁の法線;
姿勢 = front −wallN（壁の方を向く）, up 真上;   // Facingを壁へsnap
velocity = 0;                                    // それまでの速度（水平・縦とも）を捨てる
velocity += −wallN * 15（壁向きの成分15まで）;
壁との距離が CollisionRadius 55 を超えていれば、壁に触れる位置まで寄せる;

// Keep（WallKeep animation）
if (step <= WallKeepFrame /*3*/) velocity += −wallN * 15（15まで）;   // step 0〜3 の4frameは壁へ押すだけで落ちない
else                             slide移動(GravityWallSlide 0.5, stick);   // 未解析の補助関数
animation終了 → Slide;
// Slide（WallSlideL/R）: 毎frame slide移動(GravityWallSlide 0.5, stick)
```

毎frame、移動の前に壁を追う（`followNormal`）:

- 壁に触れていない、壁が `NoWallKeepWall`、または接地した → slide終了（壁の法線方向の速度成分を消す）。
- 今の壁の法線が、追っている法線から水平に **20°**（`WallFollowAngleH`）・縦に **30°**（`WallFollowAngleV`）以内なら追従する: Marioの姿勢を「front −新しい法線、up 真上」へ毎frame **25%**（slerp 0.25）寄せ、速度の向きもFacingの回転に合わせて回す。超えたら（壁の角・折れ目）その frame で終了。

分かったこと:

- **`WallKeepFrame` 3**: slide開始後 step 0〜3 の **4 frameはその高さで止まる**（速度0から壁へ押すだけ）。step 4から落ち始める。表の「3f押し付け」は開始の判定ではなく、この静止区間。
- **slide開始で速度はすべて0**: 壁へ入った時の落下速度・水平速度は持ち越さない。
- **slide中のFacing**: 開始時に壁の法線の逆へsnapし、以後も壁の向きへ25%/frで寄る。WJは −Facing へ跳ぶ（下のWJ初frame）ので、**WJは壁から直角に離れる**（Wikiと一致）。曲がった壁では、Facingの追従が25%/frなので直角から少しずれ得る [Game code推定]。
- **`GravityWallSlide` 0.5**: step 4以降の毎frame、slide移動の補助関数へ重力として渡される。月面は0.2（`PlayerConstMoon`）。
- **slide移動** [Game code 1.0.0]（Keep の step 4以降と Slide が毎frame呼ぶ無名関数）: 速度を「壁の法線方向」「壁に沿って下（重力を壁の面へ射影した向き）」「壁に沿って横」の3つに分けて作り直す。

  ```cpp
  down = normalize(重力を壁の面へ射影);  side = normalize(壁法線 × down);
  法線成分 += −壁法線 * 15（壁へ向かう成分が15まで）;   // 壁へ押し付ける
  下成分   += down * GravityWallSlide /*0.5*/（下向き成分が15まで）;
  sideSpeed = converge(sideSpeed, dot(stick, side) * 3, 0.1);   // 横はstickで最大3、0.1/frameで追従
  velocity = 法線成分 + 下成分 + side * sideSpeed;               // それまでの横の成分は捨てる
  ```

  - **落下は0.5 u/fr²で加速し、上限15 u/fr**。step 4から落ち始めるので、step 4 + n frame後の落下速度は `min(0.5(n+1), 15)`、15に達するのはslide開始から約34frame。月面は0.2（上限は同じ15、定数）。
  - **横移動はstickの壁に沿う成分 × 3 が目標**で、1frameに0.1ずつ近づく。stickを壁に沿って倒し切っても最高3 u/fr。
  - Keep と Slide は同じ関数なので、`WallKeep` animationが終わってSlideへ切り替わっても動きは変わらない。
  - 元ソース: [bulk wall slide移動の無名関数 L73860–L73943](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L73860-L73943) / [all `PlayerStateNormalWallSlide::exeKeep` / `exeSlide`（呼び出し、L6475・L6643）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L6304-L6646)
  - RE裏付け: Wiki・Movement Dataにslide速度の値は無い（Wiki記載なし）ので、新しい値として入れる。
- 壁が水平に20°超・縦に30°超折れる所ではslideが切れる。開始判定（条件10）の「左右50の位置の壁が20° / 30°以内」と同じ角度。
- [romfs 1.3.0] `WallKeep` animationは **26frame**（`ObjectData/PlayerAnimation.szs` 内 `PlayerAnimation.bfres` のskeletal animationのframe数）。Keep nerveは step 0〜26 の **27frame**（step 0〜3 は静止、4〜26 はslide移動）で、animationが終わると `Slide` へ移る [Game code 1.0.0: `exeKeep` の `isAnimEnd`]。

元ソース: [re100_all.c `PlayerStateNormalWallSlide::appear` 〜 `exeSlide`（L6304–6646）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L6304-L6646) / [master PlayerStateNormalWallSlide.h（メンバー）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateNormalWallSlide.h)

RE裏付け: 一致（WJが壁から直角）。差異: `WallKeepFrame` 3 は「3f押し付けると開始」ではなく、開始後4 frameの静止。


元ソース: [PlayerJudgeWallKeep.cpp L37–152](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeWallKeep.cpp#L37-L152) / [PlayerConst.cpp L282–292](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L282-L292)

[Game code 1.0.0]（`PlayerStateNormalWallJump::exeJump`、Matching）WJの初frame:

```cpp
dir = −Facing;                            // 壁へ向かうflagは常にfalse → 必ず反転
velocity = dir * WallJumpHSpeed(8.6);     // それまでの速度を捨てて置き直す
Marioの向き = dir;                         // 壁と反対を向く
AirMoveControl.setup(100, WallJumpHSpeed 8.6, 延長0, WallJumpPower 23,
                     WallJumpGravity 0.95, WallJumpInvalidateInputFrame 25, 0);
```

- 水平速度は**slide中のFacingの逆向きに8.6固定**、縦23・重力0.95・hold延長なし（観測22.05と一致）。空中の水平cap 8.6（Movement Dataのfall cap 8.6と一致）。
- Wikiの「壁から直角に離れる」は、slide中にFacingが壁法線へ合わせられていれば成り立つ。slide中のFacingは開始時に壁の法線の逆へsnapし、以後も25%/frで壁へ寄る（上の wall slide本体、[Game code 1.0.0]）ので成り立つ。
- 25fの入力無効は `setup` の6番目の引数として渡される。`PlayerActionAirMoveControl`（ND）の中でどう効くか（stick無効か、加速だけ無効か）は [Game code 1.0.0]（all `PlayerActionAirMoveControl::update`）: counterが0でないframeは**stickを読まない**（水平の加速・旋回なし）。重力・軸ごとのcap・落下上限はそのまま働く。counterは毎frame1減る。— [all `PlayerActionAirMoveControl::update` L286–L484](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L286-L484)
- WJ後に別の壁でslide条件（案11）を満たすと、WallAir stateの中で再びslideへ戻る（壁→壁の連続WJ）。
- wall slide中のCTでは、Marioが壁と反対を向き、**WJと同じように履歴へ記録される**（案13）。

元ソース: [PlayerStateNormalWallJump.cpp L34–78](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateNormalWallJump.cpp#L34-L78) / [PlayerStateNormalWallJump.h L37（`mIsJumpTowardsWall = false`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateNormalWallJump.h#L37-L37) / [PlayerStateWallAir.cpp L57–99](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateWallAir.cpp#L57-L99)


[Wiki] Wall jump <https://smo.wiki/Wall_jump>（rev 10912, stub）/ Wall sliding <https://smo.wiki/Wall_sliding>（rev 11054）:
- wall slideは空中で壁へ押し付けると始まる（**Roll中・Dive中を除く**）。slide中はstickで左右へ少し動ける。A/BでWall Jump。終了: WJ、CT、着地、object/敵でのbounce、壁から滑り落ちる。
- **WJは壁から直角に固定速度で離れる**。空中ではほぼ一方向に固定されるが、stick左右で少し動ける。
- CB ability: **WJまたは壁から離れる向きのCTでCB abilityを失う**。壁から滑り落ちた場合は残る。WJ側flagのreset条件は§10.3.1（ledgeではresetされない等）と一致。
- **wall slide tracking**（Wiki上も「仕組みはよく分かっていない」と明記された観測則）: slideからWJした位置と角度が記録され、接地せずに次にどこでslideできるかが決まる。
  - 前回とほぼ同じ角度の壁: 前回WJより高い位置ではslideできない。最大高さは前回WJからの距離で減衰し、平行な壁では水平距離と同じだけ減衰する。
  - 約90°の壁: 前回の高さは超えられないが、元のWJから遠すぎなければ少し下ではslideできる。
  - 90°より明確に大きい壁: 向かい合う壁なら常にslide可能。背中合わせの壁でも離れすぎていなければ可能。非常に遠いと最大高さが減衰する。
- WJ前のCT: 壁へ着く前にCTしてからWJすると高さを稼げる（trickjumpの定石）。

[Game code 1.0.0]（`PlayerWallActionHistory`、Matching）wall slideの履歴は**回数を数えない**。持っているのは次の2件だけ。

| 記録 | いつ書くか | 内容 |
|---|---|---|
| WJ記録 | WJした瞬間 | その時のMarioの位置と、触れている壁の法線 |
| 〃 | **wall slide中のCT** | Marioの位置より**20下**の点と、壁の法線（WJと同じ欄に上書き） |
| 離脱記録 | WJせずにslideが終わったとき（滑り落ち・壁が切れた等） | その時の位置と、slide開始時の壁法線 |

新しい記録は前の記録を上書きするので、「何回までWJできる」という上限は無い。次にslideできるかは、wall slide開始判定（案11の条件5）が `judgeEnableWallKeepHistory(Mario, 履歴, 今の位置, 今の壁法線, Tall 160)` で決める。Wikiの観測則（前回WJより高い位置ではslideできない、距離で減衰、壁の角度で変わる）はこの関数の中身にあたるが、式は下の [Game code 1.0.0]（1.0.0 Ghidra decompile）。CTの記録が20下になるので、slide中CTの後は「前回WJより高い所」の基準が20厳しくなる [Game code 1.0.0]。

履歴を消す条件:
- **地面に触れたframe**（`update` が接地を見て消す）。
- 開始時に消すstate: **PoleClimb、GrabCeil（天井grab）、Swim、DamageSwim、Bind、Hack（capture）**。
- **WallCatch（ledge grab）では消さない**。

[Game code 1.0.0]（`rs::judgeEnableWallKeepHistory`。wall slide開始判定の条件5、`Tall` 160 と `true` を渡して呼ばれる）**wall slide trackingの式**:

```cpp
up = 真上;  pos = Marioの足元の位置;  wallN = 今触れている壁の法線;
// (1) WJせずにslideが終わった記録がある
if (離脱記録あり && dot(pos − 離脱位置, up) > −Tall /*160*/) return false;   // 離脱点より160以上下でないとslideできない
// (2) WJ（またはslide中CT）の記録がある
if (WJ記録あり) {
    d  = pos − WJ位置;   dH = |dの水平成分|;   h = dot(d, up);   // hは前回WJからの高さ
    c  = dot(wallN, WJ時の壁法線);                                   // 2つの壁の法線のなす角
    if (c <= cos110° /*−0.342*/) {            // 向かい合う壁（110°以上）
        if (dH > 1500 && h > 1500 − dH) return false;
    } else {
        (base, range) = (c <= cos85° /*0.087*/) ? (1000, 500)   // 85〜110°（ほぼ直角）
                                                : (750, 750);   // 85°未満（同じ向き・平行）
        t     = clamp((base − dH) / range, −1, 1);
        limit = (t − 1) * 750;                // 0 〜 −1500
        if (h > limit) return false;
    }
}
return true;
```

高さの上限（前回WJの高さを0として、slideできる最大の `h`）:

| 2つの壁の法線のなす角 | 水平距離 `dH` | slideできる最大の高さ |
|---|---|---|
| 85°未満（同じ向き・平行な壁） | 0〜1500 | **−dH**（前回WJの高さから水平距離と同じだけ下） |
| 〃 | 1500以上 | −1500 |
| 85〜110°（ほぼ直角の壁） | 0〜500 | **0**（前回WJの高さまで） |
| 〃 | 500〜1500 | −1.5·(dH − 500) |
| 〃 | 1500以上 | −1500 |
| 110°以上（向かい合う壁・背中合わせの壁） | 0〜1500 | **制限なし**（前回WJより高くてもよい） |
| 〃 | 1500以上 | 1500 − dH（離れた分だけ下がる） |

- WJ記録・離脱記録は接地・pole・天井grab・水泳・Bind・captureで消える（上）。ledge grabでは消えない。
- **slide中CT**は「Marioの位置より20下」をWJ位置として記録する。その後は `h` が実際より20大きく測られるので、どの行でも**slideできる高さが20低くなる**（上限が20厳しくなる）。
- **WJせずにslideを抜けた**（滑り落ち・壁の端・角で切れた）後は、壁の角度に関係なく、抜けた点より**160下**まで落ちないと再びslideできない。
- 高さは足元の位置で測る。

Wikiの観測則との対応: 「前回とほぼ同じ角度の壁: 前回WJより高い位置ではslideできない。平行な壁では水平距離と同じだけ減衰」= 85°未満の行。「約90°の壁: 前回の高さは超えられないが、元のWJから遠すぎなければ少し下ではslideできる」= 85〜110°の行（500までは前回の高さまで、そこから1.5倍で下がる）。「90°より明確に大きい壁: 向かい合う壁なら常にslide可能、背中合わせでも離れすぎていなければ可能、非常に遠いと最大高さが減衰」= 110°以上の行（1500までは無制限）。

元ソース: [re100_all.c `rs::judgeEnableWallKeepHistory`（L11040–11131）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L11040-L11131) / [master PlayerWallActionHistory.h（記録のlayout）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerWallActionHistory.h) / [master PlayerJudgeWallKeep.cpp L48–50（呼び出し）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeWallKeep.cpp#L48-L50)

RE裏付け: 一致（Wikiの3つの観測則すべて）。Wikiに無い追加: 角度の境目は85° / 110°、距離の境目は500 / 1500、WJせずに抜けた後の160。

Wiki（§10.3.1）の「landing・poleでreset、ledgeではresetされない、trampoline/taxi/umbrella等のbouncy objectでreset」は、この消す条件と一致する（bouncy objectがBind stateを通るかは [Game code推定]）。[Game code 1.0.0] WJ後は `PlayerWallActionHistory::mIsJumpStored` が true になり、その間は踏みつけ・接触の両経路でCBが拒否される（§10.2.1・§10.3.1）。Cappy側が直接同じflagを参照するという対応は [Game code推定]。

元ソース: [PlayerWallActionHistory.cpp L7–36](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerWallActionHistory.cpp#L7-L36) / [PlayerStateWallAir.cpp L57–89（記録する箇所）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateWallAir.cpp#L57-L89) / [PlayerJudgeWallKeep.cpp L48–50（履歴判定の呼び出し）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeWallKeep.cpp#L48-L50) / [LunaKit RE `exe_flows.md` L38–126（各stateの開始時の `reset`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/exe_flows.md#L38-L126)

- slide速度・重力の数値、slide開始の角度・frame、WJ後入力無効frame、連続WJ制限の回数は**Wiki記載なし**（code既定値 60° / 3f / 25f はcode側のみ）。

[Game code 1.0.0] ledge grabの判定は2つある。

**(a) 空中で壁に当たったとき**（`PlayerJudgeWallCatch`、Matching。Jump・LJ・CT・WallAir などの空中遷移で使う）:
- 何も持っていない、3D、ForceRunでない、**風などの外力を受けていない**、壁に触れていて地面に触れていない、壁のcodeが `NoWallGrab` でない。
- 探す向きはMarioのFacing（特定の行動trigger中だけstickを深く倒した向き）。動く壁ならその移動量を足した位置から探す。
- 実際に掴める縁かは `findWallCatchPos` に `WallKeepDegree` 60°、`WallCatchDegree` 43°、`WallCatchHeightEdgeTop` 120、`WallCatchHeightBottom` 150、`CollisionRadius` 55 / `CollisionRadiusStand` 45 を渡して判定する。この関数はNDなので、角度・高さの具体的な意味（例: 60°が壁への向き、43°が縁の上面の傾き）は推定だった（→ 下の「縁を調べる中心部分」で [Game code 1.0.0]）。

**(b) 足場から出たとき**（`PlayerJudgeWallCatchInputDir`、Matching。Wait stateでは最初に、Fall stateでは `isValidWallCatch` のときに判定）:
- 何も持っていない、3D、ForceRunでない、外力なし、地面に触れていない、**下の地面が20以下の近さなら不成立**。
- 探す向き: **stickを入れていればstickの向き**。stickなしなら、壁に触れていれば壁の中へ向かう向き、触れていなければ**Facingの逆（背中側）**。その向きへ**75**。
- 最後に立っていた床が滑る床（collision codeの skate。氷などと推定 [Game code推定]）だった場合は、stickなしで壁にも触れていなければ判定しない。探す距離は、探す向きと逆へ動いている速さの分だけ短くなる（75 + min(探す向き・速度, 0)）。
- 掴める縁かは `findWallCatchPosWallHit`（ND）が `WallKeepDegree` 60°ほか(a)と同じ値で決める。
- おたすけモード（Kids mode）では追加で、空中5f以上・下の地面が600以上離れている（または無い）とき、最後に立っていた足場の方向へ200まで探す。

[Game code 1.0.0]（`rs::findWallCatchPos` / `findWallCatchPosWallHit` の Ghidra decompile）両方とも、縁の形を調べる中心部分は共通の無名関数に任せていて、その中身（`WallKeepDegree` 60・`WallCatchDegree` 43・`WallCatchHeightEdgeTop` 120・`WallCatchHeightBottom` 150 の使い方）は下の「縁を調べる中心部分」（[Game code 1.0.0]）。外側で分かった条件は次のとおり。

- **下降中でないと掴まない**（(a)(b)共通）: 速度の向きが重力側（正規化した速度と重力の内積 > 0）でなければ不成立。速度0でも不成立。上昇中に縁に触れても掴まない。
- (b) 足場から出たとき（Wait / Fall）:
  1. 足元の位置から探す向きへ **75** の線を引き、最初に当たった面（`NoWallGrab` でない）を壁とする。
  2. その壁の面に沿って左右 ±27.5（`CollisionRadius` 55 の半分）を調べ、横に別の壁があれば、Marioの幅55が入るように掴む位置を横へずらす。
  3. 下降中なら、共通の中心部分で縁を探す。
  4. 見つかった縁から壁の外へ 49.5（55×0.9）・縁より10下の、左右 ±27.5 の2点から真下へ **120** の線を引き、**どちらかが床に当たれば掴まない**。ぶら下がる場所の下、約130以内に床がある低い段差では掴まない。


**縁を調べる中心部分** [Game code 1.0.0]（`findWallCatchPos` / `findWallCatchPosWallHit` が共通で呼ぶ無名関数）。入力は「探す向き `dir`（(a) はFacing、(b) はstickの向きか背中側）」「当たった壁の位置 `p` と法線 `n`」。上から順に、満たさなければ掴まない。

| # | 条件（既定値） | 意味 |
|---|---|---|
| 1 | `−dir · n ≥ cos 60°`（`WallKeepDegree`） | 探す向きが壁へ正対する向きから**60°以内** |
| 2 | `n` が壁の面（床・天井でない） | |
| 3 | `p` の **120上**（`WallCatchHeightEdgeTop`）・壁の中へ5の位置から真下へ **123**（120 + 3）の線を引き、床（縁の上面）が見つかる。見つからなければ壁の中へ2.5の位置から、それでもだめなら壁の面に沿って同じ長さで探す | 縁の上面が、壁に当たった高さの3下〜120上にある |
| 4 | 縁の上面のcollision codeが `NoWallGrab` でない | |
| 5 | 縁の位置に collisionの境目が無い（`calcExistCollisionBorderWallCatch`） | 中身は [Game code推定] |
| 6 | 縁の上面の法線が真上から **43°以内**（`WallCatchDegree`） | 上面が急すぎる坂なら掴まない |
| 7 | 縁がMarioの足元から **120以内の高さ**（`WallCatchHeightEdgeTop`） | |
| 8 | 縁の上面の5上で、縁に沿って左右へ約48（`CollisionRadius` 55 + 25 − 7 の長さの線を中心の両側25から）と、壁の外10から縁の奥へ55（`CollisionRadiusStand` 45 + 10）の3本の線がどれも何にも当たらない | 縁の上に身体が入る空間がある |
| 9 | 壁の外20・縁の高さから真下へ **150**（`WallCatchHeightBottom`）の線が何にも当たらない | ぶら下がる場所の下150以内に床が無い |
| 10 | 縁の位置が `WallCatchNoEntryArea` の中でない | |

- おたすけモードの (b) の追加探索は、1の角度に60°ではなく90°を渡す（§2.10.1）。

元ソース: [bulk 縁を調べる無名関数 L105212–L105462](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L105212-L105462) / [all `rs::findWallCatchPosWallHit` / `findWallCatchPos` L10797–L11037（引数の対応）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L10797-L11037) / [master PlayerJudgeWallCatchInputDir.cpp L91–95（おたすけの90°）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeWallCatchInputDir.cpp#L91-L95)

元ソース: [re100_all.c `rs::findWallCatchPosWallHit` / `findWallCatchPos`（L10797–11037）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L10797-L11037) / [master PlayerJudgeWallCatchInputDir.cpp L46–121（引数）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeWallCatchInputDir.cpp#L46-L121) / [master PlayerJudgeWallCatch.cpp L35–64](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeWallCatch.cpp#L35-L64)

[Game code 1.0.0]（`PlayerStateFallHakoniwa::appear` / `isValidWallCatch`）Fallに特定のaction trigger（値 0x20）付きで入ると、**入力無効8 frame**（`setup` の引数）と、**15 frameの間ledge grabを判定しない**（ただしFacingが開始時から45°超回っていれば判定する）が付く。Ledge Releaseの「first 9f accel不可」と、離した縁をすぐ掴み直さない動きに合う（→ trigger 0x20 = Ledge Release と、8と9の差は下の [Game code 1.0.0] で確定）。元ソース: [re100_all.c `PlayerStateFallHakoniwa::appear` / `exeFall`（L6074–6117・L6261–6301）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L6074-L6301)

**Ledge Release** [Game code 1.0.0]（`PlayerActorHakoniwa::exeWallCatch`）: WallCatch stateが「落ちて終わる」（`isFallEnd`）と、actorは action trigger **0x20** を立て、CTの先行入力を消してから `setNerveOnGround`（空中なのでFall）へ移る。したがって trigger 0x20 は Ledge Release。Fallの `appear` はこのframe（release frame F）に走り、`setup` の入力無効8を入れる。stickを読まないのはFallのexeが走る F+1〜F+8 の8frameで、release frame F を含めると**9frame**。Movement Dataの「first 9f accel不可」と一致（RE裏付け: 一致）。— 元ソース: [bulk `PlayerActorHakoniwa::exeWallCatch` L35074–L35206](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L35074-L35206) / [all `PlayerStateFallHakoniwa::appear` L6074–L6117](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L6074-L6117)

§3.7 Waiting-state Coyoteの「Facingがedgeへ向きすぎるとledge grabになる」は(b)で説明できる。stickなしでedgeの外へ向いて立つと、背中側（= 足場側）を探して縁が見つかるので掴む。足場の方を向く（backwards Facing）と背中側は空中なので掴まない。境目の角度は `findWallCatchPosWallHit` に渡す `WallKeepDegree` 60°（[Game code 1.0.0]、上の「縁を調べる中心部分」の条件1。以前は中心部分が未解析で推定だった）。

元ソース: [PlayerJudgeWallCatch.cpp L35–64](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeWallCatch.cpp#L35-L64) / [PlayerJudgeWallCatchInputDir.cpp L46–121](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeWallCatchInputDir.cpp#L46-L121) / [L131–150（足場と滞空の記録）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeWallCatchInputDir.cpp#L131-L150) / [PlayerConst.cpp L293–296](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L293-L296) / [LunaKit RE `exe_flows.md` L65–66（Fall）・L119–120（Wait）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/exe_flows.md#L65-L120)

**未解明**: ledge grabの縁の境目の判定（`calcExistCollisionBorderWallCatch`）の意味 [Game code推定]。

元ソース: [LunaKit RE `re-batch2/player-physics/states.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/states.md) §2.2（WallAir）・§4 / [LunaKit RE `re-batch2/player-physics/PlayerConst_table.tsv`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst_table.tsv) / [LunaKit RE `re-batch2/player-physics/teleport.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/teleport.md) §1（`PlayerWallActionHistory::reset`）

**張り出した岩の下でのWall Slide**　[実行log 1.3.0] RE裏付け: 差異（「上昇中はwall slideに入らない」の適用範囲）。下降が必要なのは開始を判定する瞬間。上昇中に天井扱いの岩と壁に当たると、天井でvYが0に戻り、重力で負になってから壁すべりを判定する。この順で計算すると、`dss-773` のF730でvYが+5、F731で既に壁すべりという動きを再現できる。F731の記録には壁に押し付ける速度も入る。直前が+7だった参考走は別の版（1.0.0）。

[Game code 1.3.0] 壁すべりの開始時には、当たり判定を一度小さくして現在の姿勢で置き直す（§8.1と同じ処理）。[実行log 1.3.0] RE裏付け: 一致（Wall Jumpの時刻と初速）。開始FにAを押すと2F後に蹴った（F738→740、F731→733）。上向きの初速23から重力0.95を引いて22.05。水平は壁に向いた体の後ろへ8.6の設定で、後者の水平成分の合成は約8.56 u/F。壁すべりに入ったFのAはCap Catch Popより壁キックが優先される（§8.8）。

[Game code 1.3.0] 通常重力の既定値は `WallKeepFrame` 3（step 0〜3の4Fは下へ滑らない）、`WallJumpInvalidateInputFrame` 25（キック後のstick操作を25F無効にする）。[実行log 1.3.0] 途中でCTを始めると入力が再び効く。キックせず離れた場合は離脱点から160 u以上下がるまで再び滑れない条件を使う。早く蹴ってCTする走りだけでは、4F・25Fの終端と160 uの境界は実測で確かめられない。離脱後の落下には水平に最大0.5 u/Fの差が残る [要再検証]。

元ソース: [smo-practice-3 RE（1.3.0の空中投げ・Skew・壁際の移動）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/05f0cb277462b368ac5c3d4ca143322bb3185f94/docs/re/kfr_physics_130.md) / [壁すべりから着地まで](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/6dbd9ac815b78089a5c93520cbf91dd65474ff6a/research/kfr-cascade/results/dss-773.csv) / [滝の国の走行記録](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/6dbd9ac815b78089a5c93520cbf91dd65474ff6a/research/kfr-cascade/README.md)

---

## 8. Cappy / Cap Throw / Homing

### 8.0 帽子投げの種類

[Game code 1.0.0（入力判定・種類・アニメ・投げフレーム） / Movement Data（§8.2の数値） / Discord（効果）]

Cap Throwは**入力**（ボタン or 振り、片手 or 両手、振りの向き）で種類が決まり、SpinCap stateに入った瞬間に種類・向き・カーブ角が確定する。以後の振りでは変わらない。ボタンと振りが同じフレームなら**振り扱い**。

元ソース: [LunaKit RE `re-batch/player-input/CapThrow.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/CapThrow.md) §1–§3 / [LunaKit RE `re-batch/player-input/TAS-quickref.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/TAS-quickref.md) §1

#### 種類の決まり方（共通）

[Game code 1.0.0]

- **振りの成否**は加速度だけ、**振りの向き**は角速度（gyro）の6f平均だけで決まる（25.2.1）。向きは2Dベクトル（x>0 = 右、y>0 = 上）。
- 両手判定には加速度センサーが**2個**必要（Joy-Con 2本）。**1個（Pro Controller等）のときは、片手の振りのうち「横優位」または「上向き」の振りを両手扱いへ格上げ**し、「下向き縦振り」は片手のまま。
- 両手が同時に振れても向きのなす角が90°以上なら「同方向」にならず、片手の振り（右手扱い、向きは左手）になる。両手逆方向専用の投げは無い（逆方向判定はMarioのCap Throwでは使われない）。
- 先行入力10f（PlayerConst既定値）。両手振りの後10fは片手振りで種類を上書きしない。

```cpp
// PlayerJudgePreInputCapThrow::update（抜粋）
if (mInput->isTriggerSpinCap()) {                          // Y/X trigger または 振り
    if (mInput->isTriggerCapDoubleHandThrow()) {           // 両手同方向（加速度センサー2個以上のときだけ成立）
        mType = 4; mDirDouble = mInput->getCapThrowDir();
        mRemain = mSingleGuard = PreInputFrameCapThrow;    // 10
    } else if (mInput->isTriggerCapSingleHandThrow()) {    // 片手の振り
        if (mSingleGuard > 0) goto tail;                   // 両手振り直後は片手振りで上書きしない
        mType = mInput->isTriggerSwingRightHand() ? 3 : 2;
        mDirSingle = mInput->getCapThrowDir();             // 左手の向きが優先
        if (mInput->isEnableConsiderCapThrowDoubleSwing()  // 加速度センサーが1個
            && (|d.x| > |d.y| || d.y > 0)) { mType = 4; mDirDouble = d; }  // 横・上の片手振りを両手扱いへ
    } else mType = 1;                                      // ボタン
    // （各分岐で mRemain = PreInputFrameCapThrow）
}
```

元ソース: [LunaKit RE `re-batch/player-input/CapThrow.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/CapThrow.md) §1 / [LunaKit RE `re-batch/player-input/PlayerInput.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/PlayerInput.md) §6（`getCapThrowDir`・`isEnableConsiderCapThrowDoubleSwing`） / [LunaKit RE `JoyPadAccelPoseAnalyzer.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/JoyPadAccelPoseAnalyzer.md) §2.4–§2.5（向き＝角速度、両手判定は `+4 >= 2`）

#### 種類一覧

| 名称（community） | 入力 | 内部の区分 / アニメ | 投げフレーム（発射=入力F+1+N） | HCT |
|---|---|---|---|---|
| Single（ボタン投げ） | Y/X | ボタン / `SpinCapStart`（空中 `SpinCapAirStart`） | 地上12・空中8・水中12（F+13 / F+9 / F+13） | 可（振りで） |
| MCCT（片手motion throw） | 片手の振り | 片手 / `SpinCapStartLeft` or `Right` | 7（F+8） | 可 |
| curve（斜め）MCCT | 片手の斜め振り | 片手 + カーブ角 6〜70° | 7 | 可 |
| Up throw | 両手同方向・上（センサー1個なら片手上振りでも） | 両手 / `…DoubleUp` | 7 | 可 |
| Down throw | 両手同方向・下（**センサー2個のときのみ**） | 両手 / `…DoubleDown` | 7 | 可 |
| Spin throw | 両手同方向・横（センサー1個なら片手横振りでも）、または**Spin（スティック回し）後の投げ** | 両手 / `…DoubleRight` / `DoubleLeft` | 7 | **不可**（Wiki、§8.7） |
| GP cancel throw | GP cancelからの投げ | 両手扱い・型 (0,−1) / `…DoubleDown` | 7 | — |
| Double（2投目） | Cappyキャッチ直後の2投目（ボタンでも） | `SpinCapStart2…` | 7（F+8） | 可 |
| Triple（3投目） | キャッチ直後の3投目 | 連続投げ / `SpinCapStart3…` | **2**（F+3） | 可 |

[Decomp PR #1415 / Wip（`isThrowTypeSpiral` / `isThrowTypeRolling` はmasterでMatching）] Cappy側では、`startThrow` が両手の向き（型）を記録し、`exeThrowStart` が次のnerveへ振り分ける:

| 型（両手の向き） | Cappyのnerve | 動き |
|---|---|---|
| 横優位（Spiral、アニメ `DoubleRight/Left`） | `ThrowSpiral` | Marioの周囲を回る（下の「Spin throwの軌道」） |
| 縦優位・上（Rolling[上]、`DoubleUp`） | `ThrowRolling` → `ThrowRollingBrake` | 投げ方向を**上**に向け直して投げる。`[転がし投げ]…[上]` のparamを使う |
| 縦優位・下（Rolling[下]、`DoubleDown`、GP cancel投げ） | 同上 | 投げ方向を**下**にし、地面を転がる（`rollingGround`）。地面が近い（`groundHeight ≥ 半径`）ときはMarioの位置から始まる。`[転がし投げ]…[下]` のparam |
| 外部ベクトル≠0 | `ThrowTornado` | 竜巻投げ。`[竜巻投げ]到達距離` / `最高到達距離` / `反射時間` のparam。どの入力でこの型になるかは [未RE] → 通常のプレイでは起きない [Game code推定]（下の外部ベクトルの項の追記） |
| それ以外（ボタン・片手の振り） | `Throw` | 直線の投げ（§8.1）。片手の振りは横ずれ（下の「カーブ角の効き方」）が付く |

これで Up = 転がし[上]、Down = 転がし[下]、Spin = Spiral という対応がソースで裏付けられる（ただしWip）。[Game code 1.0.0]（Ghidra decompile、`PlayerSpinCapAttack::setupAttackInfo`、`HackCap::startThrow` / `exeThrowStart`）PR #1415 の振り分けはバイナリと一致する（RE裏付け: 一致）。— 元ソース: [HackCap.cpp L1022–1198（`exeThrowStart`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L1022-L1198) / [L595–694（`startThrow`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L595-L694)

- `setupAttackInfo` が両手の型を作る: 両手同方向の振りはその向き、Spin後の投げは action trigger の bit 27 なら (−1, 0)・それ以外 (1, 0)、GP cancel 投げは (0, −1)。型が「縦優位」なら Rolling、「横優位」なら Spiral と判定され、そのときは片手の向き・3投目flagを使わない。
- `startThrow` は型が Spiral なら ±x、Rolling なら ±y を記録し、`exeThrowStart` がその記録で `ThrowSpiral` / `ThrowRolling` / `Throw` を選ぶ。外部ベクトルが0でなければ `ThrowTornado`。
- 転がし投げの向きは `exeThrowStart` で作り直す。Down は「投げ方向 = −上、上 = 投げの右」、Up は「投げ方向 = 上、上 = 投げの左」にしてから重力の逆向きへ合わせる。つまり**転がし投げの間、Cappy の『上』は Mario の横軸（水平）**になる（転がし投げの壁・高さで使う）。
- 外部ベクトル（竜巻投げ）は `PlayerSpinCapAttack` の中の値で、`setupAttackInfo` は毎回0に戻す。

  [Game code 1.0.0]（Ghidra decompile、アニメ名を選ぶ無名関数 `0x464c88`、`PlayerSpinCapAttack` の全関数、`HackCap::startThrow`）: 竜巻投げになるのは `HackCap::startThrow` に渡る外部ベクトルが0でないときだけ。これを渡すのは Mario 側の `PlayerSpinCapAttack::startCapThrow`（`PlayerSpinCapAttack` の中の値をそのまま渡す）だけで、Cappy 側の `receiveMsg` と 2P の `startThrowSeparatePlay` からの `startThrow` は0を渡す。
  - `0x464c88` は外部ベクトルを**読むだけ**で、0でなければアニメ名に Left / Right を付ける（y < 0 なら `Right`、それ以外 `Left`）。この関数が非ゼロの値を入れるわけではない。
  - `PlayerSpinCapAttack` の中でこの値に書くのは `setupAttackInfo`（投げるたびに0にする）だけで、`clearAttackInfo` は触らない。値を持つ側の `PlayerStateSpinCap` にも書く処理は無い。
  - したがって decompile した範囲には竜巻投げを起こす経路が無く、**1.0.0 の通常のプレイでは竜巻投げは起きない（残っているが使われていない処理）**と考えられる [Game code推定: メンバーへの全参照（xref）は取っていないため]。投げフレームの選択（§8.2.1 の `extDir != 0`）も同じ値を見ているので、同様に効かない。

  元ソース: [LunaKit Ghidra 1.0.0（アニメ名を選ぶ無名関数 0x464c88）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L13557-L13634) / [LunaKit Ghidra 1.0.0（`setupAttackInfo` が外部ベクトルを0にする）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L65405-L65542) / [LunaKit Ghidra 1.0.0（`HackCap::startThrow` の竜巻flag）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L16656-L16880)

元ソース: [bulk `setupAttackInfo`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L65418-L65542) / [bulk `startThrow`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L16656-L16880) / [bulk `exeThrowStart`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L18973-L19531)

元ソース: [LunaKit RE `re-batch/player-input/CapThrow.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/CapThrow.md) §2.2（アニメ名）・§2.3（投げフレーム）・§3（まとめ） / [LunaKit RE `re-batch/player-input/TAS-quickref.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/TAS-quickref.md) §1

#### 片手の振り（MCCT）の左右とカーブ角

[Game code 1.0.0]

- アニメの左右: 振り向きの **x > 0 なら Right、それ以外（x = 0 の真上・真下を含む）は Left**。どちらの手で振ったか（左手/右手の区分）とは別に決まる。
- カーブ角: 横基準（x ≥ 0 なら +x、x < 0 なら −x）から振り向きまでの角度を a とすると、
  `t = clamp((|a|·1.2 − 6) / (70 − 6), 0, 1)`、`t > 0` なら **カーブ角 = sign(a) · lerp(6°, 70°, easeOut(t))**。
  - 真横の振り（a = 0）: カーブなし。
  - |a| ≲ 5° : t = 0 でカーブなし。
  - |a| ≥ 約58.3°（|a|·1.2 ≥ 70）: 最大 **±70°**。真上・真下（|a| = 90°）も最大。
  - その間（斜め振り）: 6〜70°の間を easeOut で補間。
- カーブ角と左右の値がCappyの発射後の軌道にどう効くかは、Decomp PR #1415（Wip）と下の「1.0.0 decompileでの確認と10.332uの再現」を参照。

**角速度がほぼ0の振り（向きなしの片手投げ）** [Game code 1.0.0]

振りの向きは「角速度の直近6 sampleの平均 `(−ω.y, −ω.x)` をロール角で回したもの」を `tryNormalizeOrZero` で正規化して作る（§25.2.1）。この関数は**長さが0.001未満なら向きを (0, 0) にする**。回転は長さを変えないので、条件は「ゲーム座標の角速度の x・y 成分の6 sample平均の長さ < 0.001」である（ゲーム座標の x・y は nn の角速度の第0・第2成分。第1成分は向きに入らない）。振りの成否は加速度だけで決まるので、このときも**片手の振りとしては成立**し、向きだけが (0, 0) になる。

```cpp
dir = tryNormalizeOrZero(rotate(roll, (-avgω.y, -avgω.x)));   // |·| < 0.001 なら (0,0)
isThrowTypeLeftRight(dir) = !isNearZero(dir, 0.001);           // (0,0) なら偽
```

向きが (0, 0) の片手投げは次のようになる。

| 項目 | 結果 | 根拠 |
|---|---|---|
| 投げの区分 | 片手の振り（手のフラグは立つ） | 振りの判定は加速度だけ |
| 投げフレーム | **7**（`SpinCapThrowFrameSwing`。ボタンの地上12・空中8ではない） | 手のフラグで決まる（§8.2.1） |
| アニメ | 基本名だけ（`SpinCapStart` / `SpinCapAirStart`。ボタンと同じ。Left/Right が付かない） | 「片手の向きあり」のときだけ Left/Right |
| カーブ角 | 付かない（`isThrowTypeLeftRight` が偽） | `PlayerSpinCapAttack::setupAttackInfo` |
| 横ずれ（`addCurveOffset`） | 無い（符号 = 0） | `HackCap::startThrow` は向きがあるときだけ ±1 を入れる [Decomp PR #1415 / Wip] |
| センサー1個（Pro Controller）の両手格上げ | 起きない（`|x| > |y|` も `y > 0` も偽） | §8.0「種類の決まり方」 |
| 2本持ちの両手同方向 | 成立しない（両手の合成方向が0なので `isNearZero` で除外される） | §25.2.1 |

つまり**軌道はボタン投げと同じく直進し、投げの速さ（7 frame）は片手の振りのまま**になる。

RE裏付け: 一致（「角速度0で、hookしない＝ボタン投げのように直進」、「投げに姿勢行列は効かない」（姿勢はロール角で向きを回すだけで、長さを変えない））。差異: 閾値はコードでは「6 sample平均の2成分の長さ < **0.001**」で、Xiivlerの「大きさ約0.0015未満」は概数（どの成分・単位で測った値かは発言に無い）。1 frameだけ0にしても、直前5 frameの角速度が平均に残るので向きは0にならない。

[Discord観測 PlacidMink 2026-09-04] 実機で机の上を滑らせて静止に近づけると、上下に動かしていないのに上下のMCCTが出た。向きは角速度の小さな残りだけで決まる（向きの長さは正規化で消える）ので、ほぼ静止でも閾値を超えれば任意の向きになりうる、というコードの形と整合する [Game code推定]。

psyGamer（2026-10-29）の「角速度はJoy-Conのshake検出だけに使う」は、shake検出（振り判定）を「成否＋向き」とみれば一致する。成否は加速度だけ、角速度は向きだけ（§25.2.1）。`angle` の扱いは次のとおり。

[Game code 1.0.0]（Ghidra decompile、`al::PadGyroAddon::tryUpdateGyroStatus` / `al::getPadPoseRadian`）: nn の6軸センサーの `angle` は、`PadGyroAddon` が毎frame加速度・角速度・姿勢（direction）と一緒に自分の中へ写す。外へ出す関数は `al::getPadPoseRadian` だけだが、decompile した範囲（Player・HackCap・al の Controller ほか・capture・MapObj・Camera・Scene・Boss）と decomp のソースのどこからも呼ばれていない。振りの判定（§25.2.1）が読むのは加速度・角速度・姿勢だけ。したがって **`angle` はゲームの挙動に使われていない**と考えられる [Game code推定: 全参照は取っていない]。STASで `angle` を書いても挙動は変わらないと読める。psyGamerの「角速度はshake検出だけ」とも矛盾しない。
元ソース: [LunaKit Ghidra 1.0.0（`angle` を写す `tryUpdateGyroStatus`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_alphys.c#L76692-L76875) / [LunaKit Ghidra 1.0.0（`getPadPoseRadian`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_alphys.c#L73919-L73977)

元ソース: [master MathUtil.cpp L32–34（`isNearZero`）・L316–324（`tryNormalizeOrZero`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Math/MathUtil.cpp#L316-L324) / [LunaKit RE `JoyPadAccelPoseAnalyzer.md` L119–126（向きの正規化）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/JoyPadAccelPoseAnalyzer.md#L119-L126) / [LunaKit RE `PlayerInput.md` L238（`isThrowTypeLeftRight`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/PlayerInput.md#L238) / [LunaKit RE `CapThrow.md` L132・L151（カーブ角・アニメ名）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/CapThrow.md#L132-L151) / [HackCap.cpp L664–667（横ずれの符号）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L664-L667) / [LunaKit RE `04_addons.md`（座標変換 C(v)）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/input/04_addons.md)

##### カーブ角の効き方（斜め投げ・MCCTの横ずれ）

[Decomp PR #1415 / Wip] RE裏付け: 一致（1.0.0 decompile、下の「1.0.0 decompileでの確認」） Cappyの `addCurveOffset()`（`Throw`・`ThrowBrake`・`ThrowTornado` の各nerveで毎frame呼ばれる）が横ずれを足す:

- 投げ始めからの移動距離を `s`（毎frame `|velocity|` を加算）、到達距離を `R`、そのframeの速度を `v` として、毎frame次の量だけCappyの**位置を直接**ずらす（velocityは変えない）。最初の1frameはずらさない。

  ```cpp
  // HackCap::addCurveOffset（PR #1415、Wip）
  delta = 40 * sin(180° * min(1, (s + v) / R)) - 40 * sin(180° * min(1, s / R));
  side  = normalize(rotate(cross(投げ方向, 上方向), 軸 = 投げ方向, -mRotateZ));
  trans += side * delta * sign;      // sign: 片手の向き x > 0 なら -1、それ以外 +1。ボタン投げは 0
  ```

- **横ずれの形は振幅40uの半波**で、到達距離の半分 `R/2` で最大40u、`R` で0に戻る。累積は `40·[sin(π·min(1, s_end/R)) − sin(π·v₁/R)]`（`v₁` = 1frame目の速度）になり、最後まで飛べば最初の1frame分だけ逆側に残る [Game code推定: 式からの計算]。ただし `mRotateZ` は投げ中に減る（下の「1.0.0 decompileでの確認」）。
- ずらす向きの符号は、片手の振りの向き `x > 0` なら −1、それ以外 +1。**ボタン投げ（片手の向きなし）は 0 で横ずれなし**。竜巻投げでは別の向きから符号を決める。
- [Game code 1.0.0] 通常の投げでは `startThrow` の引数のカーブ角（6〜70°）を `mRotateZ` に入れる。投げ中はばねで約40°まで戻る。Decomp PR #1415（Wip）の代入は2P系の分岐にしかなかったが、通常の分岐もゲームコードで確認した。
- [Discord観測] 上下MCCTの横ずれ約10.332uは、下の検算で10.318u。RE裏付け: 一致（差は約0.014u）。

元ソース: [HackCap.cpp L3085–3119（`addCurveOffset`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L3085-L3119) / [L595–694（`startThrow`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L595-L694)

###### 1.0.0 decompileでの確認と10.332uの再現

[Game code 1.0.0]（Ghidra decompile、`PlayerSpinCapAttack::setupAttackInfo` / `startCapThrow`、`HackCap::startThrow` / `exeThrow` / `exeThrowBrake` / `addCurveOffset` / `updateThrowJoint`、`HackCapJointControlKeeper::updateRotateThrowZ`）

`addCurveOffset` の中身は PR #1415 と同じ（RE裏付け: 一致）。PR で未確定だった「カーブ角がどこへ入るか」は次のとおり確定した。

1. `PlayerSpinCapAttack::setupAttackInfo` が求めたカーブ角（6〜70°、上の式）を、`startCapThrow` が `HackCap::startThrow` の第2の float 引数として渡す。
2. `startThrow` は「Cappyのspin攻撃が有効なまま投げに移った」通常の場合に `mRotateZ = カーブ角`、`mRotateZ の角速度 = 0` を入れて `ThrowStart` へ移る。この条件のflagは投げ直前の `startSpinAttack` が立て、spin中にcapture対象へlock-onした・物に攻撃が当たったときに倒れる（そのときはCappyを隠して `Rebound` へ）[Game code推定: flagを倒す呼び出し元（`attackSpin` の lock-on、`attackSensor` の攻撃成立）から]。**つまり通常の1Pの投げでは必ずカーブ角が `mRotateZ` に入る**。PR の `startThrow` で遷移先が `ThrowAppend` になっているのは誤りで、バイナリは `ThrowStart`（差異）。
3. `mRotateZ` は投げ中に一定ではない。`Throw`・`ThrowBrake`（ほか投げ系のexe）は毎frame最初に `updateThrowJoint` を呼び、ばね（減衰なし）で0へ戻していく。

```cpp
// HackCapJointControlKeeper::updateRotateThrowZ(0.002, 0.0)   毎frame、addCurveOffsetより先
rotVel += -(mRotateZ * 0.002 + rotVel * 0.0);
mRotateZ += rotVel;                    // 周期 約140frameの単振動。投げの21frameで 70° → 約40°

// HackCap::addCurveOffset（PR #1415 と一致）
if (R が0でない && 1P) {
    v = |velocity|;
    if (s > 0) {
        d = 40*sin(180°*min(1,(s+v)/R)) - 40*sin(180°*min(1,s/R));
        side = normalize(rotate(cross(投げ方向, 投げの上), 軸 = 投げ方向, -mRotateZ));
        trans += side * d * sign;        // sign: 片手の向き x>0 → -1、それ以外 +1、ボタン投げ 0
    }
    s += v;
}
```

- `cross(投げ方向, 投げの上)` は投げ方向の**右**。`sign = +1`（アニメ `Left`、x ≤ 0）は途中で右へふくらみ、最後は左に残る。
- 呼ぶのは `Throw`・`ThrowBrake`（・竜巻投げ）だけ。`ThrowStart` の1frameは数えない（`s` は `ThrowStart` の移動32uを含まない）。`ThrowBrake` では減速を足した**後の**速さを `v` に使う。
- 壁に沿って滑ったframe（§8.4 の5）に `R` と `s` を0にするので、**以後の横ずれは止まる**。Wiki（Forward motion throw）の「カーブは壁に当たると途切れる」と一致。
- 2P（おすそわけ）の分離投げのflagが立っているときは呼ばれない（既存の記述と一致）。

**数値の検算**（[Game code 1.0.0] の式に [romfs 1.3.0] の ActorParam `最高速度` 32・`到達距離` 500・`ブレーキ時間` 10 を入れ、float32 で1frameずつ計算）。等速は `Throw` の step 0〜10 の **11 frame**（§8.1「投げ始めの位置と移動距離」）、減速は10 frame（速さ 28.8, 25.6, …, 3.2, 0）。`s` の最終値は 352 + 144 = 496。

| 振り（カーブ角の初期値） | `ThrowStay` での横ずれ（水平） | 同・上下 | 途中の最大（水平 / 上下） | 終わりの `mRotateZ` |
|---|---:|---:|---:|---:|
| 真横の振り（0°） | **6.98u**（アニメの左右と同じ側） | 0 | 32.0u（反対側、s ≈ 256） / 0 | 0 |
| 斜め（30°） | 7.77u | 0.0u | 27.9u / 15.7u | 17.2° |
| 斜め（50°） | 8.96u | 0.7u | 21.0u / 24.1u | 28.6° |
| 純粋な上下（±70°） | **10.32u** | 2.18u | 11.7u / 29.7u | 40.1° |

- **上下MCCTの最終の横ずれ 10.318u は、Discord（Xiivler 2025-12-24）の「約10.332u」と0.014u（0.14%）差で一致する。** 向きも、x = 0（真上・真下）は `sign = +1` で**左**、x がわずかでも正なら `sign = −1` で**右**になり、「direct up/downはleft-handed、わずかな右成分でright」と一致する（Appendix E）。RE裏付け: 一致（残りの0.014uの原因は未確認）。
- この一致は「等速11 frame」を前提にしたもの。等速を10 frameとして計算すると 5.43u になり合わない。
- ばねが無い（カーブ角が70°のまま）とすると最終の横ずれは 2.39u。カーブ角が投げ中に減っていくので、ふくらみ（前半、カーブ角が大きい）より戻り（後半、カーブ角が小さい）の水平成分が大きくなり、**斜めに振るほど最終の横ずれが大きい**（6.98u → 10.32u）。
- Wikiの「slight curve」: forward motion throw（片手の下振り、カーブ角 70°）の軌道は、途中で上下に約30u・水平に約12u ふくらみ、最後に約10.3u横・約2.2u上下へ残る。カーブ角70°は「曲がる角度」ではなく「横ずれの面を投げ方向まわりに傾ける角度」（投げ中に約40°まで戻る）。
- 上下の向き: 上振り（カーブ角 +70°）は途中で上へふくらみ最後は約2.2u下、下振りはその逆。水平の値は回転の向きに依存しない。[Game code 1.0.0]（Ghidra decompile、`al::rotateVectorDegree`）角度の半分で四元数 `q = (cos(θ/2), sin(θ/2)·axis)` を作り `q·v·q⁻¹` を返すので、軸の向きに対して**右手系で +θ** 回す標準の回転である。RE裏付け: 一致。
  元ソース: [LunaKit Ghidra 1.0.0（`al::rotateVectorDegree`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_alphys.c#L85612-L85637)
- [Game code 1.0.0] 実際の上下位置には `calcThrowMove` による床・坂・投げる高さの補正（§8.1）が加わる。上の表は平らで障害物の無い空間の値で、この条件では高さの補正は起きない。

元ソース: [bulk `setupAttackInfo`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L65418-L65542) / [bulk `startCapThrow`（第2のfloat = カーブ角）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L65710-L65740) / [bulk `HackCap::startThrow`（`mRotateZ` の代入と `ThrowStart` への遷移）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L16656-L16880) / [bulk `startSpinAttack`（flagを立てる）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L16616-L16655) / [bulk `updateThrowJoint`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L18669-L18719) / [bulk `updateRotateThrowZ`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L25573-L25593) / [master MathUtil.cpp L1933–1935（`calcSpringDumperForce`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Math/MathUtil.cpp#L1933-L1935) / [bulk `exeThrow`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L20385-L20457) / [bulk `addCurveOffset`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L20967-L21034) / [bulk `exeThrowBrake`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L21035-L21156) / [bulk `tryCollideWallReaction`（壁で滑ると `R`・`s` を0）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L20510-L20633) / [PR #1415 HackCap.cpp L595–694（`startThrow`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L595-L694)

[Wiki] <https://smo.wiki/Forward_motion_throw>（rev 11820, 2026-08-14）: Forward motion throwは**コントローラー（2本持ちなら片方のJoy-Con）を下へ振る**投げ。通常のCap Throwと同様にMarioの前方へ飛ぶが、**わずかにカーブ（slight curve）する**。このカーブはCappyが壁に当たると途切れる。communityの「MCCT」（motion-controlled cap throw）はほぼこのforward motion throwだけを指す。ページはstubで、カーブの大きさ・向き・距離の数値は記載なし。

コードとの対応: 片手の下向き縦振りは方向 x = 0（|a| = 90°）なので、コード上は**カーブ角が最大の ±70°**、アニメは Left になる（上記）。Wikiの「slight curve」に当たる軌道は、上の「1.0.0 decompileでの確認と10.332uの再現」の表で説明できる（カーブ角の使われ方は同じ節の「カーブ角の効き方」）。Wikiに数値は無い。斜め振り（6〜70°の中間値）の軌道差もWiki記載なし。

[Discord観測 2025-12-24 Xiivler] 片手の上下MCCTは**左右どちらかへ約10.332uずれる**。Practice Mod（nx-TAS）では上下MCCTが常にleft-handed（左へ10.332u）、わずかに右成分があるとright-handed（右へ10.332u）。中間方向の投げも存在。直後にsknollが「どちらのJoy-Conを振ったかでも変わる」と指摘しており、決着していない。→ コード上の「x = 0 はLeft、x > 0 でRight」と一致する（Appendix E）。

[Discord観測 2024-05-23 / 2024-07-29 Xiivler] 横MCCTも振る角度で結果（Cappyの位置）が少しずつ変わる。down扱いになる許容範囲は広い。壁でのCap Bounce最適化では、壁で止まるCappyの高さを調整するために中間方向の投げが有用（cone判定、§10.2）。

```cpp
// PlayerSpinCapAttack::setupAttackInfo（カーブ角の部分）
if (isThrowTypeLeftRight(dirSingle)) {                     // 片手の振りで向きがある
    Vec2 ref = (dirSingle.x >= 0) ? Vec2::ex : -Vec2::ex;  // 横基準
    float a = calcAngleDegree(ref, dirSingle);
    float t = calcRate01(|a| * 1.2f, 6.0f, 70.0f);
    if (t > 0) mCurve = sign(a) * lerpValue(6.0f, 70.0f, easeOut(t));
}
```

元ソース: [LunaKit RE `re-batch/player-input/CapThrow.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/CapThrow.md) §2.1–§2.2・§2.4（`HackCap::startThrow` へ渡す値）

[Game code 1.3.0] RE裏付け: 一致（片手投げの横ずれ）。通常の前投げでは距離を `d`、そのFの移動距離を `v` とすると、`S(d) = 40 sin(π min(d/500, 1))`。通常の片手入力では振りの横成分が正なら符号は−1、それ以外は+1。最初のFは距離だけ進め、その次から `S(d+v) − S(d)` に投げ始めに決めた左右の符号を掛け、カーブ角に応じた方向へ加える。壁に沿って向きを変えた後は横ずれを加えない（§8.4）。[要再検証] 発射位置と停止位置を照合した走りはあるが、左右・角度別の全軌道は未照合。

元ソース: [smo-practice-3 RE（1.3.0の空中投げ・Skew・壁際の移動）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/05f0cb277462b368ac5c3d4ca143322bb3185f94/docs/re/kfr_physics_130.md) / [投げ別の位置と速度](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/6dbd9ac815b78089a5c93520cbf91dd65474ff6a/research/kfr-cascade/results/fs-tt.csv)

#### 効果（距離・時間・用途）

| 種類 | 数値（§8.2 Movement Data） | 効果・用途 |
|---|---|---|
| Single | Fully Thrown 34、Home-able 24、Jump/GP 13、地上anim 24 | 基準。 |
| MCCT | Fully Thrown 29、Home-able 19、Jump/GP 8、地上anim 19、Horizontal lost −0.4667 | ボタンより5f早く次の行動へ移れ、地上animも短い。RC/RCJで標準より有利（Motion RCJは5f早い、§12.5）。[Discord観測 Xiivler 2024-07-18] BruncheonではMCCT RCがSingle RCより約70〜80u前進。[Discord観測 2024-05-23] MCCT後1f待ってDiveすると壁CBで最適高さの約1u以内。 |
| Up throw | Fully Thrown 24、Home-able 19、Jump/GP 8、地上anim 28 | Cappyを上方へ。[Discord観測] 上方の対象を狙う、Swim上昇中にCappyを上へ投げて踏む（約0.5f短縮、Xiivler 2026-03-18）、upthrow bounceをShirane系に使う例（PlacidMink 2024-06-23）。 |
| Down throw | Fully Thrown **57**（Home-able 27） | Cappyを地面に沿って転がす。[Discord観測 Xiivler 2024-07-13] 転がるCappyのYは地面+60。[Discord観測 Xiivler 2025-06-02] downthrow後はしばらく再投げできない。[Discord仮説 aspyn 2024-09-05「exact behaviorは忘れた」] 物に当たるとすぐ戻ることがある。 |
| Spin throw | Fully Thrown/Max Length N/A、Jump/GP 8、地上anim **46**（Hook→Falling 31） | Mario周囲を回る。地上animが最長で、[Discord観測 Intral 2025-09-09] Cappyを長く使えない（RFでは不利）、[Discord観測 Intral 2026-07-13] 速度を失う。Spinthrow clip（§20）の起点。HCT不可。 |
| Double（2投目） | Fully Thrown 29、Jump/GP 8、Floatiness 1034.5 | [Discord観測 PlacidMink 2026-07-28] MCCTと同じタイミングで出るがfloatinessが大きく、MCCTでは不可能なRCB等ができる。2P Fakethrowに近い。 |
| Triple（3投目） | Fully Thrown 16、Home-able 6、Jump/GP 3 | 最速で次の行動へ移れる。RF中はFully Thrown 3f（§8.3）。 |

[Discord研究 PlacidMink / Xiivler 2026-10-05]（MCCT relax → rainbow spin の空中の入力。PlacidMinkは「VCの更新前の手順なので今も正確かは分からない」と断っている）

1. MCCTを**速度角から60°**離して投げる（真横より少し前）。
2. shakeまで速度に**垂直**をhold。
3. relax tech: motion入力の次のframeだけneutral。
4. CTが終わり始めるまで、垂直（90°）を数frame続ける。
5. CTの終わり、落下に入る前の数frameは、Marioの**新しい速度角**の方へhold。
6. 落下中は古い速度角寄りをholdして、rainbow spinに合う速度角へ整える。

Xiivlerによる新しいVCの方針: 落下を前方の上限まで加速し、できる限りvectorし、rainbow spinの速度角のために逆をholdする。前方加速の最後のframeでも、上限に届きつつ少しvectorできる。XiivlerはRTA向けの比較表（90°が前、値は最良案からの損失u）も示した。

PlacidMinkは「空中CTの終わりにもRCのhookのような減速があるのでvectorすると損」と考えていたが、「CTの後の速さは14 u/frよりずっと遅いので無い」と納得した（RCのhookは地上の移動への切り替え、§12.3）。

元ソース: Discord `channel-829262320114466816` 2026-10-05（PlacidMink `1556724373275287706` `1556733590744727584` `1556771312842575943` `1556771741429399613`、Xiivler `1556759951538524173` `1556760681406144556` `1556761086881955943`）

[Decomp PR #1415 / Wip] Down throwの「物に当たるとすぐ戻る」: 攻撃を受け付ける物の床・天井側の面に当たると `Rebound`（3frame停止）→ `Return` になる経路があり、これと整合する [Game code推定]（§8.11）。

[Wiki] Upthrow <https://smo.wiki/Upthrow>（rev 10856）/ Cap return jump <https://smo.wiki/Cap_return_jump>（rev 10842）/ Cap bounce <https://smo.wiki/Cap_bounce>（rev 12808）/ Roll cancel <https://smo.wiki/Roll_cancel>（rev 10864）/ Grounded cap throw <https://smo.wiki/Grounded_cap_throw>（rev 11068）:
- **Upthrowは戻りが速い（faster return time）が、高さは増えない**。Left Side（Cap Kingdom）で使われる理由はこれ。Dram Strat、up-down vault（trickjump）でも使う。
- 壁で止めた直後のinstant CRJはupthrowの後でもでき、**そのtimingは少し早い**（frame数は記載なし）。
- **天井へupthrowしてからDiveすると、Diveの頂点付近でCap Bounce**できるsetupになる。
- **Upthrow RC**はCappyと周囲objectの不要なinteractionを避けたいときに有用（§12.5のUTRC）。
- Grounded cap throwのmomentum redirectはmotion throwにも同じ規則が適用され、upthrowも含む。ただし**upthrowは特定の方向を持たないように見える**（Wiki表現）。

[Wiki] Downthrow <https://smo.wiki/Downthrow>（rev 10944）/ Ground pound <https://smo.wiki/Ground_pound>（rev 10898）/ Rolling <https://smo.wiki/Rolling>（rev 12734）:
- Cappyが**fully extendedになる前に地面へ当たると、地面に沿って前進を続ける**。**先に壁へ当たるとMarioへ戻る**。

[Decomp PR #1415 / Matching（`exeThrowRolling`・`exeThrowRollingBrake`）、Wip（`rollingGround`・`tryCollideWallReactionRollingGround`）] RE裏付け: 一致（壁の30°と構造、1.0.0 decompile、下） 転がし投げ（Up = 型 (0, +1)、Down = (0, −1)）:

- `ThrowRolling`: 等速frame数だけ進み（投げ方向以外の成分は毎frame×0.94）、`ThrowRollingBrake` へ。`ThrowRollingBrake` は毎frame `−v/T` で減速し、速度0・逆向きになると `ThrowStay`。ブレーキ中は HCT 可能（`tryAppendAttack` を呼ぶ）。
- **接地中**（床・壁・天井のどれかに触れている）: 進む向きを面に沿った向きへ直し、速さは保つ。姿勢は `[転がし投げ]姿勢追従[接地]` の率で面へ合わせ、効果 `FlyRollingGrounding` を出す。
- **空中**: Down throw は進む向きを毎frame重力方向へ、Up throw は重力と逆方向へ、残り角度 × `[転がし投げ]姿勢追従[空中]` × 0.5 ずつ回す。つまり**空中の Down throw は地面へ向かって曲がり、Up throw は上へ曲がる**。速さは保つ。
- **壁**: 床扱いでない面に当たると、角度条件（60°）によって `Return` するか、面に沿って向きを変えて進むかが分かれる。Wiki の「先に壁へ当たるとMarioへ戻る」に当たる処理で、Marioへ戻るのは正面から30°以内で当たったとき（[Game code 1.0.0]、下）。
- 投げ中のスティック操作で向きを変える処理（`calcThrowRollingDirection`）は2P（おすそわけ）専用で、1Pでは何もしない。
- [Game code 1.0.0]（Ghidra decompile、`HackCap::isEnableSpinAttack`）Down throw専用の再投げ禁止期間はない。1Pで Mario が帽子を投げられるのは、Cappy の nerve が **`Hide`（頭に戻っている）か `Catch`（受け止めた直後）のときだけ**で、投げの種類で変わる条件は無い（2Pの分離中だけ「`ThrowStay` で Mario から200u以内」も可）。Mario 側の `PlayerStateSpinCap::isEnableReThrowCap` にも投げの種類による条件は無い（step ≥ 20 と発射済みだけ、§8.12）。Down throw の後に再投げできないのは、Down throw の Cappy が `ThrowRolling` 18+1 frame・`ThrowRollingBrake` 30 frame・`ThrowStay` を経て `Return` で戻るまで時間がかかるためである。早く戻すには HCT やキャッチ（転がし投げは `ThrowRolling` の間の20 frameだけ不可で、`ThrowRollingBrake` に入ればすぐ可、§8.11）を使う。RE裏付け: 一致（Xiivler「downthrow後はしばらく再投げできない」）。— 元ソース: [bulk `isEnableSpinAttack`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L17180-L17220)

[Game code 1.0.0]（Ghidra decompile、`HackCap::tryCollideWallReactionRollingGround` / `rollingGround`、`PlayerColliderHackCap::init`）転がし投げの壁は、通常の投げと同じ **30°** の規則になる。

```cpp
横軸 = normalize(Cappyの上 × 投げ方向);
n' = normalize(壁の法線を横軸に垂直な面へ射影);
if (|n' · 投げ方向| >= cos30°) → Return;                 // 正面から30°以内でMarioへ戻る
else 投げ方向 = 壁面に沿う向き、速さはそのまま;            // 5°超なら効果と SE HitCol
```

- 転がし投げの間は「Cappyの上」= Mario の横軸（水平、上の「種類一覧」の後）で、床を転がると `rollingGround` が投げ方向を「床の法線 × Cappyの上」（床に沿った前向き）に直すので、**平らな床を転がっているときの横軸は鉛直**になり、判定は水平面での30°になる [Game code推定: 平らな床での幾何]。
- Wiki の「先に壁へ当たるとMarioへ戻る」は、正面から30°以内で当たったとき。浅い角度なら壁に沿って転がり続ける。RE裏付け: 一致（条件付き）。
- Down throw の天井側、Up throw の床側の面も、床と見なせない面なら同じ処理に入る。

元ソース: [bulk `tryCollideWallReactionRollingGround`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L21970-L22144) / [bulk `rollingGround`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L22145-L22342)

元ソース: [HackCap.cpp L2886–2901（`exeThrowRolling`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L2886-L2901) / [L991–1021（`exeThrowRollingBrake`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L991-L1021) / [L3205–3276（`rollingGround`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L3205-L3276) / [L3278–3354（`tryCollideWallReactionRollingGround`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L3278-L3354) / [L2851–2884（`calcThrowRollingDirection`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L2851-L2884)

- 出し方は2つ: ①**GP着地後、GP buttonを離してから投げる**（離していないとRollになる）。②空中で2本のJoy-Conを同時に下へ振る（**空中downthrowはこれだけ**）。
- GP着地後に**crouch buttonを押さずに**X/Yを押すとdownthrow。**着地から早すぎるX/Yは、crouch入力に関係なくdownthrow**になる（GP Rollを狙って早押しするとdownthrowになる、とRollingページも記載）。早すぎる範囲のframe数は記載なし。
- downthrow後に再投げできない期間はWiki記載なし。[Game code 1.0.0] 1Pで再投げするには、Cappyが `Hide` / `Catch` に戻る必要がある（上の転がし投げの項）。

[Super Mario Wiki] <https://www.mariowiki.com/Cap_Throw>: 水中ではGP後にX/Yで投げても通常のCap Throwになり、downthrowにはmotion入力が必要。Spin Throwも水中ではSpinを始められないのでmotion入力が必要。Hat Trampolineで回転している間はSpin Throwにならない。（SMO speedrun wikiには記載なし。採用するかは任意。code側で水中のGP cancel投げの扱いは未RE。）

[Wiki] Spinthrow <https://smo.wiki/Spinthrow>（rev 13300, 2026-12-03）/ Spinning <https://smo.wiki/Spinning>（rev 12807）/ Rocket Flower <https://smo.wiki/Rocket_Flower>（rev 13299）:
- SpinthrowのCappyは**Marioの周りをおおむね楕円軌道で1周した後、半径が徐々に広がる円軌道**を描く。**home不可**（§8.7と一致）。
- 出し方は「Spinしてから投げる」か「controllerを左右に振る」。Spinを使えばmotionなしでspinthrowできる。 （注 [Game code 1.0.0]: Spin後の投げになるのは、地上Spin中と、地上SpinからのSpin Jump中のCTだけ。§8.0 の bit 27/28 の表）
- **Rocket Flower refresh**: spinthrowしてすぐGPする、または壁にbonkすると、pickup地点へ戻らずにRF timerをresetできる（Moonをcap throw直後に取っても可）。これでRFを無期限に使える。
- 速度損失・半径・周回frameの数値はWiki記載なし。

[Decomp PR #1415 / Wip] RE裏付け: 一致（1.0.0 decompile） Spin throwの軌道（`exeThrowSpiral`）:

- 中心は毎frame「Marioの位置 + 上方向 × 投げる高さ」（Marioに追従する）。
- step 0〜9 は半径 `min(60·(step+1) + 175, 750)` の目標点へ向かい、step 9 以降は半径 `min(50 + 6·k, 450)`・角速度 19°/frame（k = step − 9）の円へ、8frameかけて easeOut で移る。速度は1frame最大200u。
- step 9 で尾の当たり判定 `SpiralTail1〜5`（各40u間隔でMarioへ向かって並ぶ）を有効にする。
- **step + 1 ≥ 105 で `Return`**（2P系の条件では `ThrowStay`）。
- `tryAppendAttack`（HCT）を呼ばないので**HCTできない**（Wiki・§8.7と一致）。Wikiの「楕円で1周した後、半径が徐々に広がる円」と形は整合する。

RE裏付け: 一致（1.0.0 decompile）。上の半径、角速度、easeOut、最大速度、`SpiralTail1〜5` の有効化、`Return` の条件はすべてバイナリと同じ。前半の目標点の角度は「投げの上方向（左右の符号付き）まわりに `330° + 3·min(step+1, 10) + 8·max(step−9, 0)`」で、前半の目標点は step 9 以降も回り続け、後半の円へ easeOut で移る。`tryAppendAttack` は呼ばない（HCT不可）。[Game code 1.0.0] — 元ソース: [bulk `exeThrowSpiral`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L21418-L21638)

元ソース: [HackCap.cpp L1980–2089（`exeThrowSpiral`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L1980-L2089)

[Discord観測 2026-07-26 ajcmzlx_ / Intral] 同じ入力で直前のMCCTを m-u から m-d に変えると、m-uではCappyが壁を越え、後のRCでDouble throw扱いになった（m-dでは通常MCCT）。投げの向きは後続のキャッチ（=連続カウント）にも影響する。

#### Pro Controller（加速度センサー1個）

[Game code 1.0.0 + Discord観測] 「Pro ControllerではDown throwができない」（Discord質問 2026-06-08、sknollの回答「Joy-Conは2個のgyro、Pro Controllerは1個」）はコードで説明できる: センサー1個では両手判定が不可能で、横・上の片手振りだけがSpin throw / Up throwへ格上げされ、下向きの振りは片手MCCT（down）のまま。エミュレーターでcontrollerをJoy-Conに設定するとPro Controllerでもdownthrowできた（Intral 2026-07-08、MrKatzenGamingの助言）のも、ゲームがセンサー2個と認識するためと整合する [Game code推定]。

[Wiki] <https://smo.wiki/Cap_throw>（rev 13237, 2026-10-27）/ <https://smo.wiki/Downthrow>（rev 10944）: motion throwは**forward motion throw / upthrow / downthrow / spinthrow の4種**。**motionでのdownthrowは2本持ちJoy-Conのときだけ**可能で、forward motion・up・spinは「motion対応ならどのcontrollerでも」可能。1本のcontrollerで下へ振るとdownthrowではなく**forward motion throwになる**。downthrowとspinthrowはmotionなしでも（不便な方法で）出せる。
→ コード（センサー1個では横・上の片手振りだけが両手扱いへ格上げ、下向き縦振りは片手のまま／GP着地後の投げ = 型 (0,−1) `DoubleDown`／Spin後の投げ = `DoubleRight/Left`）と**一致**。

元ソース: [LunaKit RE `re-batch/player-input/PlayerInput.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/PlayerInput.md) §6 / [LunaKit RE `JoyPadAccelPoseAnalyzer.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/JoyPadAccelPoseAnalyzer.md) §2.5 / [LunaKit RE `re-batch/player-input/CapThrow.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/CapThrow.md) §1

#### 未解明

- 上下MCCTの横ずれの計算値10.318uと観測値約10.332uの差の原因は未確認。カーブ角・左右と軌道の対応は上の「1.0.0 decompileでの確認と10.332uの再現」、床・坂での高さ補正と投げの距離は§8.1（[Game code 1.0.0 / romfs 1.3.0]）。
- STAS中にゲームが加速度センサーを何個と認識するかは、TAS toolと実行環境の問題で、ゲームコードの範囲外。[Discord観測 Xiivler 2026-07-24] 「STAS LunaKitで右投げになったりm-u/m-dが入れ替わることがある」は未解決。

次の点は解決している [Game code 1.0.0]。Spin throwでHCTできないのは `exeThrowSpiral` が `tryAppendAttack` を呼ばないため（§8.7）。HCT可能期間は `ThrowBrake` 開始から `ThrowStay` の終わりまで（`isEnableAppendAttack`、§8.1）。再投げは Mario の `isEnableReThrowCap`（発射済み、step ≥ 20、§8.12）と Cappy の `isEnableSpinAttack` で決まり、1PのDown throw後に専用の禁止期間はない。Spin後投げ・GP cancel投げを立てる側（`PlayerTrigger`）は下の bit の表で確認した。

元ソース: [LunaKit RE `re-batch/player-input/CapThrow.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/CapThrow.md) §2.4・§4 / [LunaKit RE `re-batch2/hackcap/README.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/hackcap/README.md)

[Decomp PR #1386 / Matching]（PR #1411 も同じ内容をマスク値表記で実装。CI失敗）Spin（スティック回し）後の投げと GP cancel 投げは、Mario の action trigger の bit で HackCap 側へ伝わる:

| 判定 | 条件 | 投げの型（LunaKit RE `PlayerSpinCapAttack::setupAttackInfo`） |
|---|---|---|
| `isOnSpinMoveCapThrow()` | action trigger の bit 27 **または** 28 | bit 27 → 型 (−1, 0) = `DoubleLeft`、それ以外（bit 28）→ (1, 0) = `DoubleRight`（Spin throw） |
| `isOnHipDropCancelThrow()` | action trigger の bit 18 | 型 (0, −1) = `DoubleDown`（Down throw） |

Spin後投げの左右は2つの bit で渡される（RE資料の「bit 27 は回転の向き」という推測と一致）。bit を立てる側は PR #1386 / #1411 にも master にも無いが、次のとおりゲームコードで確認した。

[Game code 1.0.0]（Ghidra decompile、`PlayerActorHakoniwa::exeRun` / `exeJump` / `exeHipDrop`、`PlayerStateRunHakoniwa2D3D::isSpinClockwise`、`PlayerStateJump::isJumpSpinGround` / `isJumpSpinGroundClockwise`、`PlayerInput::isSpinClockwise`、master `PlayerStateGroundSpin`（Matching））

| bit | 立てる所 | 条件 | 投げ |
|---|---|---|---|
| 27 | `exeRun` / `exeJump` | Run state が地上Spin（`GroundSpin3D`、§7.1）の間、または地上SpinからのSpin Jump（`isJumpSpinGround`）の間にCTが成立し、Spinが**反時計回り** | 型 (−1, 0) = `DoubleLeft` |
| 28 | `exeRun` / `exeJump` | 同上で Spin が**時計回り**（`isSpinClockwise` / `isJumpSpinGroundClockwise`） | 型 (1, 0) = `DoubleRight` |
| 18 | `exeHipDrop` | GP の `Land` step 5〜30（`isEnableLandCancel`）で、GPJ・GP Roll が成立しなかったframeにCTが成立（§7.6 の表） | 型 (0, −1) = `DoubleDown`（Down throw） |

- Spinの向きは地上Spin開始時の `PlayerInput::isSpinClockwise`（Spin判定 `al::SpinInputAnalyzer` の向きが負 = stickを時計回りに回した、§7.1）で決まり、アニメも時計回り `SpinGroundR`・反時計回り `SpinGroundL`。つまり **stickを時計回りに回したSpinの後の投げは右回りの `DoubleRight`、反時計回りなら `DoubleLeft`**。
- bit 27/28 を立てるのは、**地上Spin中（`exeRun`）と、地上SpinからのSpin Jump中（`exeJump`、`isJumpSpinGround` が真のとき）の2か所だけ**で、decompile した範囲のほかの場所（地上Spinを経ない空中のSpinなど）には無い [Game code 1.0.0（`PlayerTrigger::set` の呼び出しの一覧から）]。したがって**Spin後の投げ（Spin throw）になるのは、地上Spin（91 frame）の最中か、そこから出したSpin Jumpの最中に投げたときだけ**。
- bit 18 は GP 着地の step 5〜30 のCTだけ。step 31 以降（`isEnableMove`）のCTは bit 18 なしの通常の投げになる。着地前・step 0〜4 に押したCTは先行入力（10 frame、§8.2.1）で残り、step 5 で Down throw になると読める（Wiki の「着地から早すぎるX/Yはcrouch入力に関係なくdownthrow」と整合）[Game code推定: 先行入力の保持からの計算]。

元ソース: [LunaKit Ghidra 1.0.0（`exeRun` の地上Spin中のCTで bit 27/28）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L33855-L34140) / [LunaKit Ghidra 1.0.0（`exeJump` の地上SpinからのSpin Jump中のCTで bit 27/28）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L34855-L34871) / [LunaKit Ghidra 1.0.0（`exeHipDrop` の着地cancel中のCTで bit 18）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L35270-L35429) / [LunaKit Ghidra 1.0.0（`PlayerStateRunHakoniwa2D3D::isSpinClockwise`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L77647-L77669) / [master PlayerStateGroundSpin.cpp L36–42（回転の向きとアニメ）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateGroundSpin.cpp#L36-L42)

元ソース: [PR #1386 PlayerTrigger.cpp L121–127](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1386/files/src/Player/PlayerTrigger.cpp#L121-L127) / [PR #1386 PlayerTrigger.h L46–51](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1386/files/src/Player/PlayerTrigger.h#L46-L51) / [PR #1411 PlayerTrigger.cpp L125–131](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1411/files/src/Player/PlayerTrigger.cpp#L125-L131) / [LunaKit RE `CapThrow.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/CapThrow.md) §2.1

### 8.1 `home-able` と `fully thrown`を分ける

[Movement Data + Discord]

- **Frames Until Fully Thrown**: throw animation開始からCappyが最初に最大distanceへ到達するframe。
- **Frames at Max Length**: 最大distance最初のframeからreturn開始直前/開始まで。
- **Frames Until Home-able**: throw開始からhoming可能になるまで。

Discordのstate対応ではhome-able付近を`ThrowBrake`、fully-thrown/max stayを`ThrowStay`と見る説明があるが、state名は [Decomp PR #1415 / Matching] で確認済み（§8.11）。

Downthrowはhome-ableがfully thrownよりかなり早い。capture等では早homingせず、Cappyをさらに遠くへ伸ばしてからhomingした方が有利な場合がある。

`ThrowBrake` / `ThrowStay` はHackCapのnerve名で、名前はDecomp PR #1415で確認した（§8.11）。nerveとhome-able / fully thrownの対応は、下のとおり構造をDecomp PR #1415（Wip）で確認した。`isEnableAppendAttack` は1Pで追加条件なし（下の「home-able / fully thrownとnerve」、[Game code 1.0.0]）。romfsの値は §8.1 の検算表（[romfs 1.3.0]）。— 元ソース: [LunaKit RE `re-batch2/hackcap/hackcap_nerve_refs.txt`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/hackcap/hackcap_nerve_refs.txt) / [LunaKit RE `re-batch2/hackcap/README.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/hackcap/README.md)

**直線の投げの運動**（[Decomp PR #1415 / Wip（getterはMatching）] RE裏付け: 一致（1.0.0 decompile。等速は step 0〜N の N+1 frame、下の「投げ始めの位置と移動距離」））。通常の投げは `ThrowStart` → `Throw` → `ThrowBrake` → `ThrowStay` と進む:

| nerve | 処理 |
|---|---|
| `ThrowStart` | 初速 `v = getThrowSpeed()`、到達距離 `R = getThrowRange()`、減速frame数 `T = getThrowBrakeTime()` から、減速度 `v/T` と等速frame数 `N = (int)((R − (v·T − ½·(v/T)·T²)) / v)` を計算し、`velocity = 投げ方向 × v` |
| `Throw` | step < N の間は等速。毎frame「投げ方向以外の成分 ×0.94」。step ≥ N で `ThrowBrake` |
| `ThrowBrake` | 毎frame `−v/T` を投げ方向に足す（×0.94も同じ）。1Pでは**速度が0・逆向きになったframeに** `ThrowStay`（`v − T·(v/T) = 0` なので通常は `T` frame目）。「step ≥ ブレーキ時間」（水中は `[水中]ブレーキ時間`、転がし系は `[転がし投げ]ブレーキ時間[上/下]`）で打ち切る分岐は2P（おすそわけ）専用 |
| `ThrowStay` | `EndpointStopTime`（端点停止時間）の間は必ず留まる。その後 Y/X（`isHoldSpinCap`）を離していれば `Return`、holdし続けても `MaxEndpointStopTime`（最大端点停止時間）で `Return` |

速度・距離・時間の選び方（getterはMatching）:

| 条件（上から優先） | 速度 | 距離 | 減速frame |
|---|---|---|---|
| 2P協力系のフラグ（意味未確定） | 60 | 1200 | 2（stay 3） |
| 竜巻投げ（外部ベクトル≠0） | `連続投げ速度` | `[竜巻投げ]到達距離` | 通常 |
| 転がし投げ（両手・縦優位） | `[転がし投げ]速度` | `[転がし投げ]到達距離[上]` / `[下]` | `…ブレーキ時間[上]` / `[下]` |
| 水中（水面から30u以上下） | `[水中]最高速度` | `[水中]到達距離` | `[水中]ブレーキ時間` |
| 3投目（連続投げ） | `連続投げ速度` | `到達距離` | `ブレーキ時間` |
| 通常 | `最高速度` | `到達距離` | `ブレーキ時間` |

[Decomp PR #1415] 次の分岐は2P（おすそわけ）の投げ専用で、1P の TAS では効かない [Game code推定: 状態名は PR の注釈と `おすそわけStay状態からのリターン` から]: 到達距離 700u（水中 550u）、最大端点停止時間 120f、`ThrowBrake` の step 打ち切り、壁・物での反射方向（`calcThrowReflect`）、`Rebound` 中の速度、転がし投げのスティック操作。逆に**カーブ（`addCurveOffset`）は2Pでは無効で、1P だけで効く**。表の「2P協力系のフラグ（意味未確定）」（速度60・距離1200・ブレーキ2・stay 3）はこれとは別のフラグで、意味は依然未確定。 — 元ソース: [HackCap.cpp L4247–4283（getter）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L4247-L4283) / [L1012–1018](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L1012-L1018) / [L3085–3089](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L3085-L3089)

値はHackCapのActorParam（romfs）で、codeに既定値は無い。

**ActorParamの実値** [romfs 1.3.0]（`ObjectData/MarioCapCommonInfo.szs` の `ActorParam.byml` / `ActorParamMoon.byml`）:

| param | 通常 | 月面 |
|---|---:|---:|
| `最高速度` / `連続投げ速度`（3投目・竜巻） | 32 / 64 | 同じ |
| `到達距離` / `ブレーキ時間` | 500 / 10 | 同じ |
| `端点停止時間` / `最大端点停止時間` | 20 / **120** | 20 / **90** |
| `投げる高さ` | 70 | 同じ |
| `戻り強さ` / `戻り最高速度` / `ターン限界角度` | 18 / 80 / 40° | 同じ |
| `[水中]最高速度` / `[水中]到達距離` / `[水中]ブレーキ時間` / `[水中]戻り最高速度` | 32 / 500 / 10 / **20** | 同じ |
| `[竜巻投げ]到達距離` / `最高到達距離` / `反射時間` | 750 / 1500 / 150 | 同じ |
| `[転がし投げ]速度` / `到達距離[上]` / `到達距離[下]` | 30 / 400 / 1000 | 同じ |
| `[転がし投げ]ブレーキ時間[上]` / `[下]` | **5 / 30** | 同じ |
| `[転がし投げ]姿勢追従[接地]` / `[空中]` | 1.0 / 0.1 | 同じ |

水中は速度・距離・ブレーキが地上と同じで、**戻りの最高速度だけが 80 → 20** に下がる。月面は Y/X hold で Cappy を留められる最大時間だけが 120 → 90 になる。

RE裏付け: 一致 [romfs 1.3.0]（2026-12-08 の再読み込みでも上の表の全項目が同じ。月面との差は `最大端点停止時間` 120 → 90 だけ）。同じ archive の `ActorParamMoonBackUp.byml`（`最高速度` 45・`連続投げ速度` 90・`戻り強さ` 30・`戻り最高速度` 90・`到達距離` 1000・`[竜巻投げ]到達距離` 1000、ほかは月面と同じ）は、読み込みが `initActorParamHolder(…, "Moon" または suffix なし)` だけなので、コードから読まれない旧値と考えられる [Game code推定]。`投げる高さ` 70 は 2P 投影の高さの上限 `H` にも使われる（§22.2 の追記）。

**frame数の検算**: 上の式に実値を入れると、`ThrowStart` → `Throw`（等速 N frame）→ `ThrowBrake`（T frame）の長さは次のとおり。§8.2 の Movement Data の Home-able / Fully Thrown と**全種類で一致**する（コードの等速は N+1 frame で、数え方の1frameの差は [要再検証]、下）（Home-able = Cappyが出るframe（表の Jump/GP可能）+ 1 + N、Fully Thrown = Home-able + T）。

| 投げ | v | R | T | 減速 v/T | ブレーキ距離 | N | 計算 Home-able / Fully | §8.2 |
|---|---:|---:|---:|---:|---:|---:|---|---|
| Single（出現13） | 32 | 500 | 10 | 3.2 | 160 | 10 | 24 / 34 | 24 / 34 |
| Single air（9） | 32 | 500 | 10 | 3.2 | 160 | 10 | 20 / 30 | 20 / 30 |
| Double・Motion（8） | 32 | 500 | 10 | 3.2 | 160 | 10 | 19 / 29 | 19 / 29 |
| Triple（3） | 64 | 500 | 10 | 6.4 | 320 | 2 | 6 / 16 | 6 / 16 |
| Up（8） | 30 | 400 | 5 | 6 | 75 | 10 | 19 / 24 | 19 / 24 |
| Down（8） | 30 | 1000 | 30 | 1 | 450 | 18 | 27 / 57 | 27 / 57 |

したがって直線部分の到達点は通常 480u（= 10×32 + 160）、Triple 448u、Up 375u、Down 990u。§8.2 の Max Length「22–122」は `端点停止時間` 20 / `最大端点停止時間` 120 と2 frameずれで対応する [Game code推定: 数え方の差]。これらの一致から、Movement Dataを測ったversionでも同じ値と言える。（到達点は設計上の値。実際の移動距離は下の「投げ始めの位置と移動距離」）

**投げ始めの位置と移動距離（1.0.0 decompile）**

[Game code 1.0.0]（Ghidra decompile、`HackCap::startThrow` / `exeThrowStart` / `checkEnableThrowStartSpace` / `exeThrow` / `exeThrowBrake`）

- **出現位置**: 通常の投げ（ボタン・片手の振り・2投目・3投目）は、`原点 = Marioの位置 + 投げのoffset（Mario側が渡すベクトル、次の段落で説明）+ 投げの上方向 × 投げる高さ` から投げ方向へ **150u 先**にCappyを置く。`原点 − 5u` から投げ方向へ `150 + 60`（Cappyの衝突球の半径）の線で地形を調べ、何も無ければそのまま150u先、当たれば手前へ寄せる（`checkEnableThrowStartSpace`）。

  [Game code 1.0.0]（Ghidra decompile、`PlayerStateSpinCap::exeSpinGround` / `exeSpinAir` / `updateSpinAirNerve`、`PlayerStateSwim::exeSwimSpinCap` / `exeSwimSpinCapSurface`）: 投げのoffsetは、地上の投げ（SpinGround）と水中・水面の投げでは常に0。空中の投げ（SpinAir）では、SpinAir の最初のframe（step 0）にMarioが接地しておらず、体（modelの root joint）の上方向が重力の上から **60° を超えて傾いていた**（内積 < 0.5）ときだけ0でなくなる（宙返りの途中などと考えられる [推定]）。このとき SpinAir は姿勢を直立（前 = 投げ方向）へ直し、体の見た目の位置が動かないよう Mario の位置を `D` だけずらしてから、step 0〜9 の10 frameで `D × 0.1` ずつ戻す（§17.2）。

  ```cpp
  offset = −D × 0.1 × max(0, 9 − 投げのstep);   // まだ戻していない分。投げのstep: ボタン空中8、振り7、3投目2 など
  ```

  つまり**Cappy の原点は、ずらしを戻し終えた後の Mario の位置**（ずらす前の位置）になり、姿勢を直す一時的なずれは投げの位置に入らない。姿勢が60°以内（通常のjump・落下など）なら `D = 0` でoffsetも0。Mario側が `startCapThrow` に渡す他の値は、地上・空中とも速さの倍率 1.0（定数）と、上方向（地上は地面の法線、空中は重力の逆）。

  元ソース: [LunaKit Ghidra 1.0.0（地上の投げ: offset 0）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L9357-L9422) / [LunaKit Ghidra 1.0.0（空中の投げ: offset）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L9665-L9750) / [LunaKit Ghidra 1.0.0（姿勢を直すずらしと10 frameの戻し）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L9751-L9984) / [LunaKit Ghidra 1.0.0（水中・水面の投げ: offset 0）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L81813-L82194) / [LunaKit Ghidra 1.0.0（`PlayerSpinCapAttack::startCapThrow` → `HackCap::startThrow`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L65710-L65740)

- **Marioの速度はCappyに加わらない**: `exeThrowStart` は最後に velocity = 投げ方向 × v を**上書き**して `Throw` へ移り、そのframeの移動で v だけ進む（`ThrowStart` の1frameも動く）。v は種類ごとの設定値で、Marioの速度と無関係。
- **等速は N+1 frame**: `exeThrow` は「そのframeを等速で動かした後に `step < N` でなければ `ThrowBrake`」なので、等速の移動は step 0〜N の N+1 frame。N は設定の到達距離 `R`・初速 `v`・減速frame数 `T` から `N = floor((R − v·T/2) / v)`。
- 減速は `ThrowBrake` で、速さを v/T ずつ減らした後で動くので T frame（最後のframeは0）。

| 投げ | v | N | 150u先から（ThrowStart + 等速 + 減速） | 原点から |
|---|---:|---:|---:|---:|
| 通常（ボタン・振り・2投目） | 32 | 10 | 32 + 32×11 + 144 = **528** | **678** |
| 3投目（連続投げ） | 64 | 2 | 64 + 64×3 + 288 = **544** | **694** |

RE裏付け: 一致（Vector Calculator が使っている前方 678 / TT 694 と、原点からの距離がどちらも完全に一致、§23.7）。上の「到達点 480u / 448u」は `N×v + ブレーキ距離` の設計上の値で、実際の移動はそれより「150u（出現位置）+ v（ThrowStart）+ v（等速の1frame多い分）− 減速距離の差（`v·T − ½·(v/T)·T²` = 160 に対し実際は 144、3投目は 320 に対し 288）」だけ長い。差 198u = 150 + 32 + 32 − 16、246u = 150 + 64 + 64 − 32 で説明できる。

frame数への影響: 等速が N+1 frame なので、`ThrowStart` のframeから `ThrowBrake` の最初のframeまでは N+2 frame。上の検算表（「Home-able = Jump/GP可能 + 1 + N」）と §8.2 の Movement Data は1frameずれる。Movement Data の「Frames Until …」の数え方（どのframeを0とするか）と、Mario と Cappy の更新順（Cappy の `ThrowStart` が Mario の発射と同じframeに動くか）が分からないので、どちらが正しいかは [要再検証]。§8.0 の 10.332u の再現は等速11 frame（N+1）を支持する。

更新順 [Game code 1.0.0 / romfs 1.3.0]（§22.2）: 1 frame の中では Cappy（実行表の35番 `帽子(武器)`）は Mario（30番 `プレイヤー[Movement]`）の後に更新される。Mario の投げ開始の更新の後、同じ frame の Cappy の更新で `ThrowStart` が走るかは HackCap 側の受け取り方次第で、まだ読んでいない [未RE]。

元ソース: [bulk `exeThrowStart`（原点・150u・velocity）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L18973-L19531) / [bulk `checkEnableThrowStartSpace`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L19612-L19905) / [bulk `exeThrow`（`isLessStep(N)` は移動の後）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L20385-L20457) / [bulk `exeThrowBrake`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L21035-L21156) / [bulk `HackCap::movement` / `updateCollider`（毎frame velocity で動く）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L15957-L16008) / [bulk `PlayerColliderHackCap::getColliderRadius`（60）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L43658-L43668) / [master NerveKeeper.cpp L37–42](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Nerve/NerveKeeper.cpp#L37-L42)

投げの途中で水に入る/出ると `changeThrowParamInWater` でparamを切り替え、ブレーキ中なら `Rethrow` へ移る。→ RE裏付け: 差異（出るときの切り替えは無い）。下の「水の切り替え」を参照。`startThrow` の第1引数はPRで `isSeparate` と命名されているが、立つと `連続投げ速度` と `FlyingWaitCapCatch` アニメを使うので、中身はLunaKit RE資料のとおり**3投目（連続投げ）フラグ**として扱う。

**水の切り替え** [Decomp PR #1415 / Wip（`changeThrowParamInWater`・`updateWaterArea`）] [要再検証] 投げ途中の切り替えは**水に入るとき**だけ行う。水中の判定は「水エリア内で、かつ水面が見つからないか水面から30u以上下」。そのframeまで水中でなかった Cappy が水中になったframeに:

1. 元の計画の残り距離（等速距離 + ブレーキ距離 − 進んだ距離）を求め、`[水中]到達距離` で頭打ちにする。
2. `[水中]最高速度`・`[水中]ブレーキ時間` で等速frame数を計算し直し、速度を投げ方向に揃えて水中の速度で制限する。
3. 等速中（`Throw` / `ThrowRolling`）ならそのまま続ける。ブレーキ中（`ThrowBrake` / `ThrowRollingBrake`）で等速frameが残るなら `Rethrow`（転がし投げは `ThrowRolling`）へ戻って等速からやり直す。

一度水中になった後は計算し直さない（水から出ても等速frame数は戻らない。水中フラグ自体は毎frame更新されるので、速度などを読む getter の値は変わる）。水中でないときに水面が見つかると、Cappy の位置を重力と逆向きへ `max(0, 水面までの距離 + 50) × 0.25` だけずらす（距離の符号の定義は未確認で、水面へ寄せる処理かは [要再検証]）。

元ソース: [HackCap.cpp L4472–4681（`changeThrowParamInWater`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L4472-L4681) / [L1795–1800（`updateWaterArea` の水中判定）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L1795-L1800)

**床・坂に沿って進む処理** [Decomp PR #1415 / Wip（`calcThrowMove`）] [要再検証] `Throw`・`ThrowBrake` は毎frame、壁判定（§8.4）の後に `calcThrowMove` で向きを補正する:

- **床・坂に当たったとき**（地面との衝突、または「投げの上方向から60°以内で、上向きに5°を超えて傾いた」壁面）: velocity を面に沿った向き（投げ方向を面へ倒した向き）へ向け直し、投げ方向に沿った速さを保つ。投げの上方向はその面の法線になる。つまり通常の投げも**床や坂には止まらず沿って進む**（止まるのは §8.4 の壁）。
- **地面からの高さ**: Cappy の下200u以内に地面があり、Cappy が地面から `投げる高さ` より上にいて、いくつかの角度条件を満たすと、counterが上がるにつれて毎frame「超えた分 × `easeOut(counter/5)`」を引き下げて（最大5frame）`投げる高さ` まで下げる。また投げの上方向を重力の上方向へ徐々に戻す。条件と式は下の [Game code 1.0.0]。PRの定数には `cos(0.0871557)`（sin5° の値を角度として渡した形）がある。RE裏付け: 差異（PRの「最大5frameかけて easeOut」という形とは表現が異なる）。

`投げる高さ` は [romfs 1.3.0] で **70**。[Discord観測 Xiivler] の「転がるCappyのYは地面+60」の60uは衝突球の半径で、投げる高さとは10u異なる（下記）。
→ [Game code 1.0.0]（`PlayerColliderHackCap::init`）Cappy の地形との衝突は**半径60の球1つ**（`Body`、中心は Cappy の姿勢の上方向へ10u）。転がし投げでは Cappy の姿勢の上方向が水平（§8.0）なので、球が床に接して転がると**Cappy の原点は床 +60u**になる。RE裏付け: 一致（Xiivler の「転がるCappyのYは地面+60」）。`投げる高さ` 70 は通常の投げの出現位置の高さで、転がし投げには関係しない [Game code推定: 姿勢の上方向が水平であることから]。— 元ソース: [bulk `PlayerColliderHackCap::init`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L43609-L43645)

元ソース: [HackCap.cpp L2091–2180（`calcThrowMove`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L2091-L2180) / [L215–253（地面を探す helper）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L215-L253)

[Game code 1.0.0]（Ghidra decompile、`HackCap::calcThrowMove`（名前はPR #1415、実装はWip）と、地面を探す補助関数）: `Throw`・`ThrowBrake`・`ThrowSpiral`・`ThrowTornado`・`ThrowAppend` が毎frame、§8.4 の壁の処理が反応しなかったときに呼ぶ。形は PR #1415 と一致する（RE裏付け: 一致）。`投げる高さ` は投げのparamの値（[romfs 1.3.0] 70）。

```cpp
// 1) 投げの上方向を重力の上へ戻す・地面からの高さを保つ
hit = 地形への線(Cappyの位置 → −投げの上 × 200);
if (hit && (投げの上の向きに測った地面からの高さ ≤ 投げる高さ
            || (投げ方向が下向き && 投げ方向·地面の法線 > 0))) {
    counter = 0;                                  // 地面に近い間は何もしない
} else {
    counter = min(counter + 1, 5);
    up'  = 投げの上 を ±ワールドの上（投げの上と同じ側）へ calcRate01(counter, 2, 5) × 0.5 の割合だけ回す;
    dir' = 投げ方向 を up' に垂直な面へ倒す;      // alongVectorNormalH
    if (hit && 投げ方向が下向きでない
            && |up'·地面の法線| < cos5°            // up' と地面の法線が 5° より大きく違う
            && |up'·ワールドの上| < 地面の法線·ワールドの上) {   // 下の地面のほうが水平に近い
        位置 += 地面の法線 × easeOut(counter / 5) × min(0, 投げる高さ − 地面の法線方向の高さ);
    }
    velocity = up' × |投げ方向以外の成分| + dir' × |投げ方向の成分|;
    投げ方向 = dir';  投げの上 = up';
}
// 2) 床・坂に沿わせる
面 = 壁として当たった面のうち「法線·投げの上 ≥ 0.5（60°以内）かつ上向きに 5° を超えて傾いた」もの、無ければ地面;
if (面がある && 法線·投げの上 > 0) {
    dir' = 投げ方向 を面へ倒す;
    velocity = 法線 × |投げ方向以外の成分| + dir' × |投げ方向の成分|;
    投げ方向 = dir';  投げの上 = 法線;  counter = 0;   // 0.1° 以上曲がれば効果と SE HitCol
}
姿勢 = makeQuatFrontUp(−投げ方向, 投げの上);
```

- **地面から `投げる高さ` 以内にいる間は、投げの上方向は変わらない**。坂を上ると投げの上方向はその坂の法線になり（2の処理）、坂を上っている間はその傾きのまま進む。
- Cappyが地面から `投げる高さ` より上に出る（または下200u以内に地面が無い）と counter が1ずつ増え、**3 frame目から投げの上方向がワールドの上へ戻り始める**（残りの角度の 1/6、1/3、以後毎frame 1/2）。投げ方向もそれに合わせて倒し直す。
- **地面への引き下げ**は「投げの上がまだ傾いていて、下の地面のほうが水平に近い」ときだけで、引き下げる量は `投げる高さ` を超えた分の `easeOut(counter/5)`（5 frame目以降は超えた分を全部）。坂を上り切って平らな所へ出たときなどに当たる [Game code推定: 条件の幾何から]。平らな床の上を投げたとき（投げの上 = ワールドの上 = 床の法線）は `|up'·法線| = 1` で条件を満たさないので、高さの補正は起きない。
- 速さ: 投げ方向の成分の大きさは向きを変えても保つ。投げ方向以外の成分も捨てずに、大きさを「新しい上（1では up'、2では面の法線）」の向きへ移す（この成分は毎frame ×0.94 されるので小さい）。
- `cos(0.0871557)` の疑い: バイナリの比較値は **0.9961947 = cos 5°**（5° = 0.0872665 rad を定数にしたもの）。PR の `cos(0.08715574)`（sin5° の値を角度として渡したもの、≈ 0.996204）とは小数第5位だけ違う。RE裏付け: 差異（PR の定数がわずかに違う。意味はどちらも「5°」）。
- 床として扱う壁の条件（60°以内・上向き5°超、`−0.087155744` = −sin5° と重力の内積で判定）と、2の「velocity を面に沿わせ、上方向を面の法線にする」は、上の「床・坂に沿って進む処理」の記述と一致（RE裏付け: 一致）。

元ソース: [LunaKit Ghidra 1.0.0（`HackCap::calcThrowMove` と地面の探索）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L2017-L2272) / [LunaKit Ghidra 1.0.0（地面を探す 0x409f20）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L2658-L2718) / [LunaKit Ghidra 1.0.0（`exeThrow` からの呼び出し）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L20385-L20457)

**home-able / fully thrownとnerve**（[Decomp PR #1415 / Wip]）: HCTの処理 `tryAppendAttack()` を呼ぶのは `exeThrowBrake`・`exeThrowStay`・`exeThrowRollingBrake` だけで、等速の `exeThrow` と `exeThrowSpiral`・`exeThrowTornado` からは呼ばれない。したがって **HCT可能になるのは早くても `ThrowBrake` の開始から**で、Discordの「home-able ≈ ThrowBrake、fully thrown ≈ ThrowStay」という対応と合う。§8.2の Fully Thrown − Home-able は Single 10 / Double 10 / Motion 10 / Triple 10 / Up 5 / Down 30 で、[romfs 1.3.0] のブレーキ時間（通常10、転がし[上]5・[下]30）と一致する（上の検算表）。`tryAppendAttack` が最初に見る `HackCapStateThrowStay::isEnableAppendAttack()`（decomp未実装）は、1Pでは追加条件がない（下の [Game code 1.0.0]）。

元ソース: [HackCap.cpp L1022–1198（`exeThrowStart`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L1022-L1198) / [L1698–1793（`exeThrow` / `exeThrowBrake`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L1698-L1793) / [L1200–1375（`exeThrowStay`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L1200-L1375) / [L4196–4287（getter）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L4196-L4287) / [HackCapThrowParam.h](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCapThrowParam.h) / [L4772–4864（`tryAppendAttack`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L4772-L4864)

[Game code 1.0.0]（Ghidra decompile、`HackCapStateThrowStay::isEnableAppendAttack`）追加の条件は1Pでは無い。

```cpp
bool isEnableAppendAttack() {
    if (mIsDead) return true;                    // ThrowStay state がまだ始まっていない（ThrowBrake・ThrowRollingBrake 中）
    if (isNerve(Stay)) return true;              // 1P の ThrowStay
    if (isNerve(SeparateMove)) return |vec| <= 2000;  // 2P（おすそわけ）だけ。vec は基準点からの水平の差（下の説明）
    return false;                                // 2P の SeparateJump / HipDrop 系など
}
```

したがって1PのHCT可能期間は **`ThrowBrake`（転がし投げは `ThrowRollingBrake`）の開始から、`ThrowStay` が終わるまで全部**で、`tryAppendAttack` を呼ぶ3つのexe（Decomp PR #1415、Wip）の範囲がそのまま可能期間になる。入力は振りのみ（`isTriggerAppendCapAttack`）。`mIsDead` は `al::NerveStateBase` の「stateが動いていない」flag（既定値 true）。

[Game code 1.0.0]（Ghidra decompile、`HackCapStateThrowStay::update` / `exeSeparateMove`）: 上の `vec` は「Cappy の今の位置 − 基準点」を重力に垂直な面へ射影したもの（水平の距離）で、`SeparateMove` へ移るときと `SeparateMove` の毎frameに作り直す。基準点は `HackCapStateThrowStay` の外（HackCap 側）が入れる値で、Cappy が止まった位置と考えられる [Game code推定]。つまり 2P の Cappy 操作中は、**基準点から水平2000u以内にいる間だけ** HCT（追加の攻撃）ができる。1Pには関係しない。
元ソース: [LunaKit Ghidra 1.0.0（`update` で `vec` を作る）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L26258-L26310) / [LunaKit Ghidra 1.0.0（`exeSeparateMove`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L26463-L26688)

元ソース: [`isEnableAppendAttack` L2–L42](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L2-L42) / [master `NerveStateBase.h` L12–L23（`mIsDead` の既定値 true）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Nerve/NerveStateBase.h#L12-L23) / [LunaKit RE `HackCap.s`（`tryAppendAttack` を呼ぶのは `exeThrowBrake` L10046・`exeThrowRollingBrake` L12360・`exeThrowStay` L12471）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/hackcap/s/HackCap.s#L10227-L10240)

**通常の前投げの発射位置**　[Game code 1.3.0] RE裏付け: 一致（空中CTの位置補正）。Marioの足元から、その時点で戻し終えていないSkewを引き、上へ70 u移した点を基準にする。TTの発射時は引く量が `0.7D`（§17.2）。§8.4の発射前の判定を通れば、そこから投げ方向へ150 u先に現れ、同じFに移動する。[romfs 1.3.0] 通常は1・2投目が32、3投目が64 u/F。到達距離500 u、減速10段。

[Game code 1.3.0] 地形との衝突にはMarioと同じ仕組みの `PlayerColliderHackCap` を使う。球は1個で、中心はCappyの原点から上へ10 u、半径は60 u。発射時に半径20 uで置き直してから通常の大きさに戻す。§10.2の踏みつけや受け取り用のsensorとは中心も用途も異なる。

元ソース: [smo-practice-3 RE（1.3.0の空中投げ・Skew・壁際の移動）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/05f0cb277462b368ac5c3d4ca143322bb3185f94/docs/re/kfr_physics_130.md) / [投げ別の位置と速度](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/6dbd9ac815b78089a5c93520cbf91dd65474ff6a/research/kfr-cascade/results/fs-tt.csv)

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

RE裏付け: 一致（Jump/GP可能列 = 投げフレーム + 1: Single 12+1、Single(air) 8+1、振り・Double 7+1、Triple 2+1。§8.2.1）。Fully Thrown・Home-able・Max Length の列は、Decomp PR #1415 の投げの式と [romfs 1.3.0] のActorParamから全種類で再現できる（§8.1の検算表）。Ground throw anim の列は [romfs 1.3.0]（`ObjectData/PlayerAnimation.szs` 内 `PlayerAnimation.bfres` の skeletal animation の frame数）で、投げのanimationの長さ + 2 と全種類で一致する: `SpinCapStart` 22（Single 24）、`SpinCapStart2Left/Right` 32（Double 34）、`SpinCapStart3Left/Right` 42（Triple 44）、`SpinCapStartLeft/Right` 17（Motion 19）、`SpinCapStartDoubleUp/Down` 26（Up/Down 28）、`SpinCapStartDoubleLeft/Right` 44（Spin 46）。+2 は数え方（開始frameと終了後の遷移frame）の差と推定 [Game code推定]。— 元ソース: [LunaKit RE `re-batch/player-input/CapThrow.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/CapThrow.md) §2.3 / [LunaKit RE `re-batch/player-input/TAS-quickref.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/TAS-quickref.md) §1

2P Fakethrow の Jump/GP可能 11 [Game code 1.0.0]（Ghidra decompile、`PlayerStateSpinCap::isEnableCancelGround`）: 2P の分離中の空振り（`isSeparateSingleSpin` のとき `appear` が選ぶ `SpinGroundSeparate` nerve。Cappy を投げない）は、`isEnableCancelGround` が **step > 10**（step 11 から）で真になる。ほかの投げの「発射step + 1」と同じ数え方で 11 と一致する（RE裏付け: 一致）。Floatiness・Horizontal lost は Movement Data が Roll との比較で作った指標で、ゲームコードの値ではない（コードの範囲外）。
元ソース: [LunaKit Ghidra 1.0.0（`isEnableCancelGround`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L9234-L9260) / [LunaKit Ghidra 1.0.0（`appear` の `SpinGroundSeparate` 選択）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L8929-L9006)

#### 8.2.1 投げフレーム・種類・先行入力（game code）

[Game code 1.0.0 / 値はPlayerConst既定値]

Cap Throw入力は先行入力judgeが受け、投げ始めたstate（SpinCap）の`appear()`時点の記録で**種類と向きが確定**する（以後の振りでは変わらない）。Cappyを実際に発射するstepはPlayerConstで決まる。

| 条件（上から優先） | 地上 | 空中 | 水中 | PlayerConst |
|---|---:|---:|---:|---|
| Cappyキャッチ直後の3投目（連続投げ） | 2 | 2 | — | `SpinCapThrowFrameContinuous` |
| 振り（片手/両手）・Spin後投げ・GP cancel投げ・キャッチ直後2投目 | 7 | 7 | 7（振りのときのみ） | `SpinCapThrowFrameSwing` |
| ボタン（1投目） | 12 | 8 | 12 | `SpinCapThrowFrame` / `…Air` / `…Swim` |

SpinCap stateのstep 0は入力フレームFの次なので、Cappy発射は **ボタン地上F+13、空中F+9、水中F+13、振りF+8、2投目F+8、3投目F+3**（投げ可能な状態で入力した場合）。

[Game code推定] この「発射フレーム = 投げフレーム+1」は上表 **Jump/GP可能** 列と全行一致する: Single 13 (=12+1)、Single(air) 9 (=8+1)、Double 8 (=7+1)、Triple 3 (=2+1)、Motion/Up/Down/Spin 8 (=7+1)。§12.5の「Motion RCJはstandard RCJより5f早い」も 12−7 = 5 で説明でき、§16.3の「Motion Throw後8f / button Single後13fでGP」も水中の 7+1 / 12+1 と一致する。2P Fakethrowの11は未対応。

先行入力:

- Cap Throwの先行入力は **10f**（`PreInputFrameCapThrow`、既定値）。入力フレームFからF+9まで、投げられる状態になった瞬間に投げ始める。投げ始めフレームをGとするとCappy発射は G+1+N（N = 上表）。
- **ボタンと振りが同じフレームなら振りとして扱う**（種類・発射フレームとも振り側）。
- 両手同方向の振りの後10fは、片手の振りで種類を上書きしない。
  - [Game code 1.0.0]（Ghidra decompile、`PlayerJudgePreInputCapThrow::update`）この保護（10f）は**片手の振りにだけ**効く。ボタン（Y/X、振りなし）はこの間でも種類を「ボタン」に上書きし、先行入力を10fに戻す。保護が立つのは種類が「両手」になったとき（両手同方向、または加速度センサー1個で片手の横・上振りを両手扱いにしたとき）だけ。残りframeと保護は毎frameの最初に1ずつ減るので、入力frame F から F+9 の10 frame judge が真になる（既存の記述と一致）。
- 物を投げた、Cappyが呼び戻し可能、Cappyが先行入力を受け付けない状態、のいずれかで先行入力は消える。投げ始めると先行入力は0に戻る。
  - [Decomp PR #1415 / NonMatchingMajor（`isEnablePreInput`・`isRequestableReturn`）] RE裏付け: 一致（1.0.0 decompile） 1P では、Cappy が飛んでいる・戻っている最中でも先行入力は消えない。消えるのは:
    
    - 「Cappyが先行入力を受け付けない」（`!isEnablePreInput`）: capture 対象に lock-on したとき、その対象の設定（`CapTargetInfo` のフラグ、意味は未確認）が立っていると、キャッチ・解除されるまで。2P（おすそわけ）では、投げ中・`Rebound` 中も受け付けない（`Return` 中は受け付ける）。
    - 「Cappyが呼び戻し可能」（`isRequestableReturn`）: Cappy が capture 対象に `LockOn` してから5frameを超え、対象側が呼び戻しを許しているとき。通常の飛行中は該当しない。
    
    元ソース: [HackCap.cpp L4403–4415（`isEnablePreInput`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L4403-L4415) / [L899–907（`isRequestableReturn`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L899-L907) / [L972（lock-on時にフラグを写す）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L972) / [LunaKit RE `CapThrow.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/CapThrow.md) §1（先行入力を消す条件）

    上の `isEnablePreInput` と `isRequestableReturn` の内容はバイナリと同じ。[Game code 1.0.0] — 元ソース: [bulk `isEnablePreInput`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L18466-L18496) / [bulk `isRequestableReturn`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L18315-L18337)
- RE裏付け: 一致（先行入力10f、片手振りの保護、消える3条件。Ghidra decompile 1.0.0）。元ソース: [`PlayerJudgePreInputCapThrow::update` L5949–L6046](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L5949-L6046) / [`judge` L6047–L6070](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L6047-L6070)

種類と向き:

| 入力 | 種類 | アニメ（地上） |
|---|---|---|
| Y/X | ボタン | `SpinCapStart` |
| 片手の振り | 左手 / 右手 | 振り方向のxが正なら `SpinCapStartRight`、それ以外 `SpinCapStartLeft` |
| 両手同方向（加速度センサー2個） | 両手 | 縦優位: y>0 `DoubleUp` / y≤0 `DoubleDown`、横優位: `DoubleRight` / `DoubleLeft` |
| 片手の振り（加速度センサー1個） | 横優位または上向きなら両手扱い、下向き縦振りは片手のまま | 同上 |
| Spin後の投げ | 両手扱い（型 (±1,0)） | `DoubleRight/Left` |
| GP cancel投げ | 両手扱い（型 (0,−1)） | `DoubleDown` |

- 2投目以降は `SpinCapStart2…` / `SpinCapStart3…` + Right/Left。連続カウントは「Cappyキャッチ直後に投げるたび+1」、3以上で連続投げ（3投目）になりカウントを0に戻す。
- 片手の振りで向きがある場合、横基準（±x）からの角度 a に対し **カーブ角 = sign(a)·lerp(6°, 70°, easeOut(clamp((|a|·1.2 − 6)/(70 − 6))))**。純粋な上下の振り（x=0）は |a|=90° で最大の **±70°**。
- [Game code 1.0.0] DoubleUp = 上投げ、DoubleDown = 下投げ、DoubleRight/Left = 回転投げ（Spiral）。アニメ名と型ベクトルからの推定を、Cappy側のnerveの振り分け（Spiral / Rolling[上・下]）で確認した（Decomp PR #1415、§8.0）。

```cpp
// PlayerSpinCapAttack::getThrowFrameGround / Air / Swim の選択順
if (mContinuous)                                          return SpinCapThrowFrameContinuous; // 2（水中なし）
if (leftHand || rightHand || extDir != 0 || mCount == 2)  return SpinCapThrowFrameSwing;      // 7（水中は手のフラグのときだけ） 。`extDir` は竜巻投げ用で、通常のプレイでは常に0（§8.0 の外部ベクトルの項）
return SpinCapThrowFrame /*地上*/;  // 空中 SpinCapThrowFrameAir / 水中 SpinCapThrowFrameSwim  // 12 / 8 / 12
// PlayerStateSpinCap::exeSpinGround: isFirstStep でアニメ開始、al::isStep(this, getThrowFrameGround()) で startCapThrow
```

元ソース: [LunaKit RE `re-batch/player-input/CapThrow.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/CapThrow.md) §1（先行入力）・§2.1（連続カウント）・§2.3（投げフレーム） / [LunaKit RE `re-batch/player-input/TAS-quickref.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/TAS-quickref.md) §1・§4

[実行log 1.3.0] RE裏付け: 一致（空中のボタン投げとTTの発射step）。受け取りから10F以内に次の投げが始まると連続扱いになる。F707に投げた例では、受け取りが約F703なら3投目で2F後に発射、約F696なら約11F経っていて1投目に戻り、発射まで約8Fかかった。3投目の次は1投目に戻る。[Game code 1.3.0] 空中の発射stepの既定値も表と同じで、ボタン1投目は8、2投目は7、3投目は2。

元ソース: [smo-practice-3 RE（1.3.0の空中投げ・Skew・壁際の移動）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/05f0cb277462b368ac5c3d4ca143322bb3185f94/docs/re/kfr_physics_130.md) / [滝の国の走行記録](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/6dbd9ac815b78089a5c93520cbf91dd65474ff6a/research/kfr-cascade/README.md)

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

[Game code 1.0.0]（Ghidra decompile）**Cappy の動きは RF 中も通常と同じ**。HackCap の関数（1.0.0 一括decompileの全 HackCap* 関数）には Rocket Flower を参照する処理（`rs::isPlayerEquipRocketFlower` 等）が無く、投げの速度・距離の選び方（§8.1 の表）にも RF の分岐は無い。`PlayerSpinCapAttack::startCapThrow` を呼ぶのは `PlayerStateSpinCap::exeSpinGround` / `exeSpinAir` で、発射するのは `getThrowFrameGround` / `Air` の step（§8.2.1。RF の条件は無い）。渡す値は投げ方向・上方向・速さの倍率 1.0（定数）・offset（§8.1）で、どれも RF で変わらない。したがって Movement Data の RF 中の Fully Thrown の差はゲームコードの投げの処理からは出ない。Fully Thrown を Mario との距離で数えているなら、RF の速い Mario の移動で「最大距離に着くframe」が変わる、という測り方の差と考えられる [推定]（Movement Data の測り方は未確認）。
元ソース: [LunaKit Ghidra 1.0.0（地上の発射）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L9357-L9422) / [LunaKit Ghidra 1.0.0（空中の発射）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L9665-L9750) / [LunaKit Ghidra 1.0.0（`startCapThrow`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L65710-L65740)

### 8.4 Wallでの早期stop

[Wiki] <https://smo.wiki/Cap_bounce>

Cappyをwallへ**perpendicularから30°以内**で当てるとwallにstopし、通常より早くfully-extended / bounce可能状態へ入れる。fully extendedはCappyが視覚的に大きくなることで確認できる。2026 Discordの「30°だと思う」という観測は、現在はWiki側で確立事項として整理されている。

RE裏付け: 一致（30° = `tryReflectThrow` の sin60° 判定、Decomp PR #1415 / Matching）。壁として当たった面は30°の判定だけで止まるか滑るかが決まる（[Game code 1.0.0]、下）。床として当たった面は §8.1 の `calcThrowMove`（[Game code 1.0.0]）で、向きを面に沿わせて進み、止まらない。

[Decomp PR #1415 / Matching（判定の `tryReflectThrow`・停止処理の `stayWallHit`）、呼び出し側の `tryCollideWallReaction` は Wip] RE裏付け: 一致（1.0.0 decompile） 通常の投げ（`Throw`・`ThrowBrake`）は毎frame、移動の前に壁との衝突を次の順で調べる:

1. 壁の法線を重力に垂直な面へ射影して正規化する（以下「水平法線」）。
2. 壁の sensor が「Cappyが壁に触れた」message を受け取る壁（仕掛けのある物）なら `Rebound`（案C-3）。
3. 壁の**面**に当たったときだけ以下を行う（辺・角は対象外と読める [Game code推定: `isCollidedWallFace` の名前から]）。
4. `|投げ方向 · 水平法線| ≥ sin 60°`、つまり**投げ方向が壁の法線から30°以内**なら反射せず `stayWallHit` → **速度0で即 `ThrowStay`**（`ThrowBrake` を経ない）。このとき 3投目フラグ・片手の向き・両手の型・カーブの情報を消す。効果 `コリジョン衝突停止` と SE `HitWall`。
5. 30°より浅い角度なら止まらずに**壁に沿って滑る**: velocity を壁面へ射影した向きへ、**元の速さのまま**向け直し、投げ方向・上方向も更新する（角度が5°を超えれば効果 `コリジョン衝突方向転換` と SE `HitCol`）。カーブの基準距離を0にするので、**以後のカーブ（横ずれ）は止まる**。
6. HCT（`ThrowAppend`）中に壁で止まった場合は `ThrowStay` ではなく `Return`。

```cpp
// tryReflectThrow（Matching）
if (|dir · wallNormalH| >= sin(60°)) return false;   // 法線から30°以内 → 呼び出し側が stayWallHit（停止）
vel = normalize(verticalize(velocity, wallNormalH)) * |velocity|;   // 壁面に沿って同じ速さで進む
```

Wiki の「perpendicular から30°以内で wall stop、通常より早く fully-extended」は 4 と一致する（fully extended = `ThrowStay`、§8.1）。Wiki（Forward motion throw）の「カーブは壁に当たると途切れる」も 4・5 で説明できる。

- 判定は3Dの投げ方向と水平法線の内積なので、投げ方向に上下成分があると内積が小さくなり、水平面上の角度が30°以内でも止まらないことがある [Game code推定]。
- PR の `tryCollideWallReaction`（Wip）では、4 で止める前に「壁面が投げの上方向から60°以内、かつ上向きに5°を超えて傾いた面（床に近い面）なら止めない」という条件を、**水平化した後の法線**で判定している。[Game code 1.0.0]（Ghidra decompile、`HackCap::tryCollideWallReaction`）**バイナリも水平化した後の法線で判定している**（PR の読みと一致）。

    ```cpp
    n = normalize(verticalize(壁の法線, 重力));            // 水平法線
    if (壁のsensorが CapTouchWall を受け取る) → Rebound;
    if (!壁の面に当たった) return;                          // 辺・角は何もしない
    if (tryReflectThrow(...)) { 壁に沿って滑る; R = s = 0; return; }   // 30°より浅い（カーブも止まる）
    if (Cappyの上·n >= 0.5 && n·重力 < -sin5°) return;     // n は水平なので n·重力 = 0 → 常に偽
    stayWallHit();                                          // 30°以内 → その場で ThrowStay
    ```

    「床に近い面なら止めない」という条件は、水平法線と重力の内積が常に0になるので**実際には効かない**。止まるか滑るかは30°の判定だけで決まり、急な坂のような面（壁として当たったもの）も30°以内なら止まる。床として当たった面は `calcThrowMove`（§8.1）の側で沿って進む。— 元ソース: [bulk `tryCollideWallReaction`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L20510-L20633) / [PR #1415 HackCap.cpp L3356–3411](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L3356-L3411)


元ソース: [HackCap.cpp L257–296（`tryReflectThrow`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L257-L296) / [L3356–3411（`tryCollideWallReaction`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L3356-L3411) / [L5397–5441（`stayWallHit`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L5397-L5441) / [L1698–1793（`exeThrow` / `exeThrowBrake` からの呼び出し）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L1698-L1793) / [L3085–3119（`addCurveOffset`、基準距離0で横ずれなし）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L3085-L3119)

[Game code 1.3.0] **発射前**は§8.1の基準点から5 u後ろを起点に、投げ方向へ210 uの線分を調べる。面の単位法線と真上の内積の**絶対値**が0.34202015未満なら壁。途中に壁があると発射できず戻る。床・天井では方向を修正して再判定する処理があるが、発射に至る条件は [要再検証]。

**発射後**　[Game code 1.3.0] RE裏付け: 一致（通常の壁の面と30°の境界）。三角形の面に当たったFだけ、投げ方向と正規化した水平法線の内積の絶対値を比べる。cos 30°以上なら即座に `ThrowStay`、未満なら壁沿いに向きを変える。辺・頂点だけに触れたFは押し出されながら飛び続ける。[実行log 1.3.0] 面の境目では、計算で停止しても実際には滑った例が2本ある [要再検証]。

**面の境目で滑る理由**　[実行log 1.3.0] 上の「計算で停止しても実際には滑った例」は解決した。計算側が、Cappyの1Fの移動をMario用の30 uごとに区切って当たりを調べていたため。Cappyでは35 uごとに調べると、発射後の位置も、境目で止まるか滑るかも記録と一致した。区切りの位置が変わると、先に深く当たるのが面か隣の三角形の辺かが変わる。辺が一番深いFは反応せず、次のFに面に当たれば、そこで止まる。`find778` ではF708に辺に当たって押され、約28 u進んだF709に面で止まった。

元ソース: [探索の候補2本の毎F記録](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/2f709816d07effc961896742ccf14c767878fde2/tools/smo_physics/examples/blind/watch.csv)（`find778`・`find2`） / [滝の国の走行記録](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/2f709816d07effc961896742ccf14c767878fde2/research/kfr-cascade/README.md)

元ソース: [smo-practice-3 RE（1.3.0の空中投げ・Skew・壁際の移動）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/05f0cb277462b368ac5c3d4ca143322bb3185f94/docs/re/kfr_physics_130.md) / [滝の国の走行記録](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/6dbd9ac815b78089a5c93520cbf91dd65474ff6a/research/kfr-cascade/README.md)

### 8.5 Edge CT / Ground Pound timing

[Discord観測 + 仮説 / additional channel `829262320114466816`, 2026-08-05]

旧Movement Dataにある「Edge CT / Edge RC後のGP/Dive可能frame」がCrouch/Spinより1f遅い理由について、PlacidMinkは**GPはinput後にさらに1fかかる**こと、かつ**throw animation終了まではGP input自体を受け付けない一方、Crouch/Spinはanimation中からholdできる**ことを説明している。これはtiming差の有力説明。

Xiivlerは続けて「GP前に **Fallingを1f**踏む必要があると思う」と述べたが、表現自体が`I think`でありcurrent code照合も未完。したがって**Falling 1f必須は確定条件にしない**。

[Game code 1.0.0]（`PlayerJudgeStartHipDrop::judge`、Matching）GPの開始判定は「3D、**ZL/ZRを押した瞬間**（`isTriggerHipDrop`、holdではなくtrigger）、地面までの高さ ≥ `HipDropHeight` 40」だけ。Jumpの5f先行入力（`PreInputJump`）のようなGP用の先行入力judgeは、Marioの遷移列に現れない [Game code推定: 遷移列からの判断]。

[Game code 1.0.0]（既存REの遷移列）CT（SpinCap）中は、`isEnableCancelHipDrop` が真のframeにだけGP判定を評価し、成立すれば**SpinCapから直接HipDropへ**移る。

```cpp
// exeSpinCap（遷移の抜粋）
if (mStateSpinCap->isEnableCancelHipDrop() && updateJudge(StartHipDrop))   // GP判定はこの区間だけ
    setNerve(HipDrop);                                                       // Fallを経由しない
```

- このため、**GP受付区間より前に押したZLは捨てられる**（triggerはそのframeだけ有効で、溜めておく仕組みが無い）。PlacidMinkの「throw animation終了まではGP input自体を受け付けない」は、この「区間外のtriggerは評価されない」で説明できる。Crouch/Spin側がholdで受け付けるかは今回読んでいない。
- **Fallingを1f踏む必要はない**: コード上はSpinCap → HipDropの直接遷移がある。Xiivlerの「Falling 1f必須」説はこの遷移列と合わない。受付区間 `isEnableCancelHipDrop` がCTの何frame目から開くかは `PlayerStateSpinCap`（ND）にある → 下の [Game code 1.0.0] で解消。
- 「input後さらに1f」: GPのnerveは入力frame F の遷移判定で切り替わるが、そのframeのMarioの移動は元のstateで済んでいる。`HipDrop` の `Start` 初frame（速度0）が走るのは F+1 [Game code推定: nerve切替の実行タイミング]。これはGPに限らずstate切替一般に当てはまるので、Crouch/Spinとの1f差の説明としては「GPだけtriggerを溜められない」方が主因と考えられる [推定]。

元ソース: [PlayerJudgeStartHipDrop.cpp L14–19](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeStartHipDrop.cpp#L14-L19) / [PlayerInput.cpp L83–88（`isTriggerHipDrop`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerInput.cpp#L83-L88) / [LunaKit RE `exe_flows.md` L110–111（`exeSpinCap`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/exe_flows.md#L110-L111)

RE裏付け: 差異（Xiivlerの「Falling 1f必須」説。コードはSpinCap→HipDropを直接遷移）。PlacidMinkの「throw animation終了まではGP inputを受け付けない」は一致（GP判定はtriggerのみで、受付区間外は評価されない）。

[Game code 1.0.0]（Ghidra decompile、`PlayerStateSpinCap::isEnableCancelHipDrop` / `isEnableCancelAir` / `exeSpinAir`）CT中のGP受付は次のとおり（1P、`step` は SpinCap nerve の step。step 0 = CT入力frame F の次のframe）。

```cpp
isEnableCancelAir     = nerve == Fall || (nerve == SpinAir && (mIsDead || step > 22));  // 地上nerveでは常にfalse
isEnableCancelHipDrop = isEnableCancelAir || (nerve == SpinAir && !Cappyが手元で回転中);
// 「Cappyが手元で回転中」は投げフレームN（ボタン8・振り7・3投目2）の step で Cappy を発射すると false になる
```

- **空中CTのGP受付は、Cappyを発射した step N から**（N = §8.2.1 の空中の投げフレーム）。`exeSpinCap` はstateの更新の後にGP判定をするので、発射した step そのものでGPのtriggerが通る。入力frameで数えると **ボタン F+9、振り・2投目 F+8、3投目 F+3**。§8.2 表の「Jump/GP」列（Single(air) 9、Motion/Up/Down/Spin 8、Triple 3）と一致する。
- それより前（Cappyが手元にある間）に押したZL/ZRは評価されない（triggerのみ、上の段落）。
- 地上CT（SpinGround）は `isEnableCancelHipDrop` の対象外（GPは高さ40以上が必要なので地上からは出ない）。
- **GP以外の空中遷移（崖つかまり・wall slide・Cap Return など `tryChangeNerveFromAir`）と着地処理は、`isEnableCancelAir` が真になる step 23 以降**。空中CTの step 0〜22 に着地しても、SpinCap はそのまま SpinAir の処理（重力0.3・各軸cap 7）を続け、`setNerveOnGround` へ進むのは step 23（入力frameから F+24）から [Game code 1.0.0。実際の着地挙動の観測は無い [要再検証]]。

`SpinCap` の nerve 名（Fall, SpinGroundSeparate, SpinGround, SpinAirSeparate, SpinAir）は decomp `data/file_list.yml` の定義順と `appear` の分岐から対応づけた [Game code推定]。Separate は 2P（おすそわけ）用。`isCapSpinAttack`（= 「Cappyが手元で回転中」）は `HackCap::isSpinAttack` を返すだけ [Game code推定。根拠の逆アセンブル `re-batch2/hackcap/s/` は作業途中で [未検証]]。

RE裏付け: 一致（§8.2 Jump/GP列 = 投げフレーム+1）。元ソース: [`isEnableCancelHipDrop` L9149–L9181](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L9149-L9181) / [`isEnableCancelAir` L9182–L9213](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L9182-L9213) / [`exeSpinAir` L9665–L9750](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L9665-L9750) / [LunaKit RE `exeSpinCap.s` L16–L94（stateの更新の後にGP判定・cancelAir・cancelGround）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/s/exe/exeSpinCap.s#L16-L94) / [`PlayerSpinCapAttack.s` L824–L826（`isCapSpinAttack` = `HackCap::isSpinAttack`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/hackcap/s/PlayerSpinCapAttack.s#L824-L826) / [LunaKit RE `re-batch2/player-physics/states.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/states.md) §2.2（SpinCapの区切り関数名）

### 8.6 Cap Throw -> Dive -> CBのhorizontal optimization

[Discord practical / PlacidMink 2024-08-28]

一般的なCap Diveで短距離の時間を短縮する時、horizontal speedが弱いphaseはまず**Cap Throw中**なので、height/CB timingを壊さない範囲で**Diveへできるだけ早く移る**のが基本。その次に低速になりやすいのがCap Bounce phase。Appendix CのCT→Dive→CB timing tableと合わせてframe削減候補を決める。

### 8.7 Homing Cap Throw (HCT)

[Wiki] <https://smo.wiki/Homing_cap_throw>

Cappyがextended中にcontrollerをshakeするとHCT。**Spinthrow以外のCap Throwから可能**。shake方向に応じてup/down/left/rightのhoming方向が決まる。

Target selectionは概ね:

1. 指定homing方向にlatch可能objectがあれば、その中のnearest target。
2. 指定方向に無いが別方向にtargetがあれば、nearby object全体のnearest target。
3. targetが無ければCappyは指定方向へ短く動いた後Marioへreturn。

target無しmidair HCTはCappyを早くreturnさせ、**Cap Return Spinへ繋いで追加distance**を得る代表用途。Capture Warpでも重要。

[Wiki] <https://smo.wiki/Homing_cap_throw>（rev 10860）: midair HCT → Cap Return Spinは**midair CBの前でも後でも同じ距離**を得られ、CB後に単純にCap Return Spinするより**追加のCap Throwを1回使える分よい**。homing方向はup/down/left/rightの4つで、**斜め方向のhomingについてはWiki記載なし**。HCT可能期間のframe・Cappyの移動距離もWiki記載なし。

HCT可能期間: Cappyの `ThrowBrake`（Up/Down throw は `ThrowRollingBrake`）開始から `ThrowStay` の終わりまで（§8.1、[Game code 1.0.0]）。§8.2 の Home-able 〜 Fully Thrown 以後の stay がこれに当たる。

[Game code 1.0.0]

- HCTの入力は**振りのみ**。Y/Xボタンでは発生しない（呼び戻し・stay維持・Dive・Roll等はボタンでも振りでも可）。

（[Wiki] <https://smo.wiki/Homing_cap_throw> も「Cappyがextended中にcontrollerを振る」のみで、button入力の記載なし → 一致。）

- homing方向は振り方向で決まり、両手同方向の向き → 左手の向き → 右手の向き の優先順で選ぶ。振り方向は加速度ではなく**角速度（gyro）の6f平均**から作る（§25.2.1）。
- HCTが可能な期間の条件は、上の「HCT可能期間」と §8.1 の `isEnableAppendAttack` を参照（1Pは追加条件なし。2Pの `SeparateMove` の2000は基準点からの水平距離）。

[Decomp PR #1415 / Wip（`getThrowRangeAppend` はMatching）] RE裏付け: 一致（1.0.0 decompile） HCTの方向と距離（`tryAppendAttack` / `exeThrowAppend`）:

- 振り方向（`getCapThrowDir`）の縦成分を「投げの上方向」、横成分を「投げ方向 × 上」の軸に割り当て、カメラの向きで左右を反転補正した方向を作る。
- その方向へ、まず距離250u・角度条件（90° / 80°）でtargetを探し、無ければ条件を（180° / 180°）に広げて最も近いtargetを探す（上の Target selection 1・2 と一致）。
- targetがあればその位置へ向かう。無ければ**縦横のうち大きい方の成分だけの方向**（上下左右の4方向）へ向け、さらに**スティック入力中なら元の投げ方向を足した斜め前**へ向ける。
- `ThrowAppend` では速度 `getThrowSpeedAppend()`（通常は `最高速度`、3投目・竜巻は `連続投げ速度`）で `floor(距離 / 速度)` frame進んでから `Return`。距離は**target有り 500u / 無し 300u**（`sThrowRangeAppend`）。

[Game code 1.0.0] **斜めhoming（1P）**。元の投げ方向を `F`、上記の補正後の横軸を `R`、上方向を `U`、正規化した振り方向を `(x, y)` とする。target探索には `normalize(F + 2xR + yU)` を使う。斜めに振ると探索には縦横両方が効き、横成分は2回加算される。

両方の探索でtargetが無いときは、`|x| > |y|` なら `D = xR`、**同値を含む**それ以外は `D = yU` を選ぶ。移動入力が有効で長さが **0.1以上**（`PlayerInput::isMove()`）なら進行方向は `normalize(F + D)`、それ以外は `normalize(D)`。スティックの向きや倒し量はこの加算の有無にしか使わない。正規化できない場合は `F` に戻る。

したがって通常投げで `F` と選んだ軸が直交する単位ベクトルなら、移動入力ありで元の投げ方向から曲がる角度は `atan(max(|x|, |y|))`。真横・真上・真下に振れば45°、縦横が同じ強さなら上または下へ約35.26°になる。移動入力なしで斜めに振っても、target無しでは上下左右の1軸だけに進む。

元ソース: [探索と進行方向の分岐](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L21266-L21360) / [振り方向の正規化](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/re-batch/analyzer/README.md#L30) / [移動入力の長さ判定](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L51990-L52015) / [入力無効時の扱い](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L53181-L53192)

RE裏付け: 一致（1.0.0 decompile）。上の探す範囲、振り方向の割り当て方、`ThrowAppend` のframe数は同じ。補足: 横軸の左右の反転は「カメラの右と横軸が逆向き、かつ横軸がカメラの上と15°以内に並んでいないとき」に行う（`cos15°` の判定）。転がし投げの後のHCTでは、「投げの上」の代わりに「投げ方向 × 投げの上」を重力と逆向き（上）側へそろえたものを上方向に使う。[Game code 1.0.0] — 元ソース: [bulk `tryAppendAttack`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L21157-L21417) / [bulk `exeThrowAppend`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L23025-L23150)

元ソース: [HackCap.cpp L4772–4864（`tryAppendAttack`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L4772-L4864) / [L2710–2753（`exeThrowAppend`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L2710-L2753) / [L106–113（距離のテーブル）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L106-L113)

元ソース: [LunaKit RE `re-batch/player-input/CapThrow.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/CapThrow.md) §4 / [LunaKit RE `re-batch/player-input/PlayerInput.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/PlayerInput.md) §5.1・§6（`getCapThrowDir` の優先順）

### 8.8 Cap Return Spin

[Wiki] <https://smo.wiki/Cap_return_spin>

midairでCappyがMarioへreturnする瞬間にA/B。fall speedをresetして短くstallし、入力次第でhorizontal distanceも少し増やせる。

- ground / ledge grab / wall slideまで**1回だけ**。
- CB後にも使える。
- target無しHCT -> Cappy return -> Cap Return Spinを挟むと、単純なCB後Return Spinより追加distanceを得られる。
- 通常gravityではわずかにheightを失うが、moon gravityではごく小さくheight gainする。
- Vectoring上は**Initial Angle reset action**の一つ（CT / CB / Cap Return Spin）。CRJと混同しない。

呼び戻し入力は Y/X trigger または振り。— 元ソース: [LunaKit RE `re-batch/player-input/CapThrow.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/CapThrow.md) §4

Cappy側の `Return` の速さ・向きは §8.11（Decomp PR #1415、Wip）。Mario側の Cap Return Spin は下記の `CapCatchPop` で処理される [Game code 1.0.0]。

[Game code 1.0.0]（Ghidra decompile、`PlayerJudgeCapCatchPop::judge` / `PlayerActorHakoniwa::exeCapCatchPop` / `PlayerStateCapCatchPop::exePop`、`PlayerActionAirMoveControl::setup`）Cap Return Spin は Mario の **`CapCatchPop`** state（アニメ `JumpCapCatchAir`）。`tryActionCapReturn` は capture 対象から呼び戻す処理（`isRequestableReturn`、§8.2.1）で、Cap Return Spin とは別。

成立条件（`PlayerJudgeCapCatchPop::judge`）:

- **Cappy を受け止めた直後**（`PlayerCounterAfterCapCatch::isCapCatch`）で、Cappy が頭に戻っている（`rs::isEquipCapCatched`）。
- 空中（接地していない）。
- Marioのモデルが2Dでない（§10.3.1）。
- **1回だけのflag**（`PlayerCapActionHistory` の Cap Catch Pop 用flag、§10.3.1 補足）が立っている。Pop の最初のframeに倒れ、着地・壁すべり等で戻る。
- そのframeに **Jump（A/B）のtrigger**。

[実行log 1.3.0] 滝の国KFRの試行 `findab` では、F735にAでWall Kickを出し、F736にAを離すと同時にBを押すと `CapCatchPop` に入った。**AとBの間に無入力のFを挟まずに次のJumpを出せる**（§25.1.1）。ログの鉛直速度はF736で22.05、F737で9.2。F772着地に成功した走とは別の試行。

元ソース: [F299から再生する入力](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/2e8caca42dbb4b5dbe2613edd3912c9aaa95c099/tools/smo_physics/examples/blind/findab.tsv#L91-L94)、[開始Fの定義](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/2e8caca42dbb4b5dbe2613edd3912c9aaa95c099/tools/smo_physics/examples/course_cascade.json#L52-L54)、[F734〜738の状態と速度](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/2e8caca42dbb4b5dbe2613edd3912c9aaa95c099/tools/smo_physics/examples/blind/watch.csv#L237-L241)

動き（最初のframeに空中移動を設定し直す。値は PlayerConst 既定値）:

```cpp
// PlayerStateCapCatchPop::exePop（step 0）
AirMoveControl.setup(SpinAirSpeedMax 7, 7, 0, CapCatchPopPower 10, CapCatchPopGravity 0.8, 0, 0);
//  → 水平速度 = min(今の水平速度, 7)、上向き速度 = +10、重力 0.8/frame
// 以後 AirMoveControl.update()。アニメが終わり、かつ step >= 30 で state を終える
```

- 「fall speedをresetして短くstall」（Wiki）は、縦速度を +10 に置き換えるためと一致する。
- 水平速度は7で頭打ちになる [Game code推定: `setup` の第1・第2引数の意味は他の Jump の setup と同じとして]。
- 「1回だけ」（Wiki: ground / ledge grab / wall slide まで1回）は上のflagと一致（RE裏付け: 一致）。
- Wiki の「通常gravityではわずかにheightを失う」は、ゲームコードの値（+10、重力0.8 → 約62u上昇）と合わない。[romfs 1.3.0]（`ObjectData/PlayerActorHakoniwa.szs`）通常ステージには `PlayerConst.byml` が無いので、`CapCatchPopPower` 10・`CapCatchPopGravity` 0.8 は romfs でもこのまま（月面の `PlayerConstMoon.byml` は重力だけ 0.6 に上書きし、跳躍力 10・`SpinAirSpeedMax` 7 は同じ）。したがって差異は PlayerConst の値ではなく、Wiki の「失う」の比較の基準（Cap Return Spin を挟まない場合の軌道など）の違いと考えられる [推定]。RE裏付け: 差異。1.0.0 の romfs は未確認。
- Pop の途中で別の judge（中身未確認）が立てば別のnerveへ、走れる角度の床に着地すれば `setNerveOnGround`。

元ソース: [re100_all.c `PlayerJudgeCapCatchPop::judge`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L5835-L5858) / [bulk `PlayerActorHakoniwa::exeCapCatchPop`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L34911-L34957) / [bulk `PlayerStateCapCatchPop::exePop`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L67004-L67048) / [re100_all.c `PlayerActionAirMoveControl::setup`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L43-L190)

[実行log 1.3.0] RE裏付け: 一致（Cap Catch Popの上昇と終了）。空中で上記の条件を満たし、受け取りから10F以内にAを押した例では、壁すべり中を除いてPopになった。`pop734` はF734に `CapC` と表示され、F735にvYが9.2（10−0.8）、以後毎F 0.8ずつ減り、開始から31F後のF765に `Fall`。[Game code 1.3.0] 初速10・重力0.8は通常の既定値で、終了にはstep 30以上が必要。[実行log 1.3.0] 約31Fの間は投げで中断できなかったとの走行記録があるが、投げを受け付け始める正確なFは [要再検証]。

元ソース: [smo-practice-3 RE（1.3.0の空中投げ・Skew・壁際の移動）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/05f0cb277462b368ac5c3d4ca143322bb3185f94/docs/re/kfr_physics_130.md) / [激突・Pop・GPの毎F記録](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/1d6fc77d32f9ee471f4127bd636c5a0aa37fcfff/tools/smo_physics/examples/blind/watch.csv) / [滝の国の走行記録](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/6dbd9ac815b78089a5c93520cbf91dd65474ff6a/research/kfr-cascade/README.md)

### 8.9 Cap Return Jump (CRJ)

[Wiki] <https://smo.wiki/Cap_return_jump>

CappyがMarioへreturnするtimingでJumpを成立させるjump。heightはhold量により **197.2〜395.2u**、momentumを保持する。

- Triple Jump chainのDouble / Tripleと同frameにreturnすると**CRJが優先**する。Doubleをoverrideすると通常Doubleより高く、Tripleをoverrideすると通常Tripleより低くなる。
- Rocket Flower中はDoubleをCRJでoverrideしても、その後Tripleへ繋げられる。
- water surfaceでは通常の高いJumpが制限される状況でもCRJを使えるため、surfaceからheightを得る重要手段。
- wallでCappyを早期stop/returnさせるとinstant-ish CRJ setupを作れる。RC後のwall-return CRJはcommunityでRCCRJと呼ばれる。

[Game code 1.0.0] CRJは通常jump（Single/Double/Triple/高速dash jump）の初期化で**段数判定・RF判定より先に**「cap catch直後」かどうかを見て、成立すれば初速 **22**・重力 **1.3**・hold延長10f（`JumpPowerCapCatch` / `JumpGravityCapCatch` 既定値）にする。Movement DataのCRJ（22、0 then 1.3、peak 16+x）と一致する。catch後の有効frameは次の段落で示す。

[Game code 1.0.0]（master `PlayerCounterAfterCapCatch`、Matching）cap catch後のcounterは毎frame（state処理の後）+1され、catchのtriggerが立ったframeに0へ戻る。「catch直後」は「今frameにcatch trigger が立っている、または counter ≤ `EnableActionFrameCapCatch`（10）」。catchしたframeの更新で0、以後1, 2, … 10 まで有効なので、**catchしたframeとその後10 frame**の間にJumpを始めればCRJになる [Game code 1.0.0]。（Ghidra decompile）`PlayerJudgeCapCatch::judge` = `PlayerCounterAfterCapCatch::isCapCatch()` かつ `rs::isEquipCapCatched`。`reset` / `update` は空。

元ソース: [re100 `PlayerJudgeCapCatch::judge` L5794–L5832](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L5794-L5832)

元ソース: [master PlayerCounterAfterCapCatch.cpp L10–23](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerCounterAfterCapCatch.cpp#L10-L23) / [LunaKit RE `s/movement.s` L1232–1233（毎frameの `PlayerCapActionHistory::update`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/s/movement.s#L1232-L1233)

CRJの初速22は「2段目→3段目」の条件（初速 ≥ 19.305）を満たすので、DoubleをCRJで置き換えてもTJへ繋がる。RF中でもCRJは18で上書きされないので、RF中にDoubleをCRJでoverrideした後Tripleへ繋がるというWiki記述と整合する（§4.10）。

元ソース: [LunaKit RE `re-batch2/player-physics/states.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/states.md) §3.5（帽子キャッチ直後のjump） / [LunaKit RE `re-batch2/player-physics/rocket-flower-continuous-triple-jump.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/rocket-flower-continuous-triple-jump.md) §2（`PlayerJudgeCapCatch::judge`）・§3.3（CRJはForceRunより先） / [LunaKit RE `re-batch2/player-physics/PlayerConst_table.tsv`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst_table.tsv)

RE裏付け: 一致（catch後の有効frame。1.0.0 decompile、上）— [LunaKit RE `re-batch2/player-physics/rocket-flower-continuous-triple-jump.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/rocket-flower-continuous-triple-jump.md) §2 / [LunaKit RE `re-batch2/player-physics/states.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/states.md) §3.5

Cappy側でキャッチが成立する条件（Marioが触れたとき。`Throw`・`ThrowRolling` などのstep 20未満は不可、ブレーキに入れば可、など）は §8.11。壁で早期stopしたCappyはすぐキャッチできる状態（`ThrowStay`）になるので、wallでの instant-ish CRJ setup と整合する [Game code推定]。

### 8.10 振り（motion）とボタンの受け付け一覧

[Game code 1.0.0 / 値はPlayerConst既定値]

| 動作 | ボタン | 振り | 備考 |
|---|---|---|---|
| Cap Throw | Y/X trigger | ○ | 同フレームなら振り優先（8.2.1） |
| HCT | × | ○ | |
| Cappy呼び戻し | Y/X trigger | ○ | |
| Cappyのstay維持 | Y/X **hold** | — | |
| GP中のDive | Y/X trigger | ○ | |
| Roll開始 | ZL/ZR hold + Y/X trigger | ZL/ZR hold + 振り | |
| Roll再加速 | ZL/ZR hold + Y/X | ZL/ZR hold + 振り | 11.6参照 |
| Pole高速登り | Y/X hold | ○（先行入力15f、`PoleClimbPreInputSwing`） | |
| 運搬物を投げる | Y/X trigger | ○ | 投げたフレームにCT先行入力を消す |
| 運搬物を拾う | Y/X trigger | × | |
| capture中の振り | — | ○ | 左右どちらの手でも同じ判定 |
| 2DのJump | A/B trigger | ○（2Dエリア内のみ） | 16A.12参照 |

ゲーム側の振り判定には**trigger化もcooldownも無い**。振り解析器が2f続けて真を返すと、HCT・Dive・呼び戻し・Roll等は2回反応しうる。Cap Throwだけは先行入力のガードと投げ開始時のresetで二重投げを抑えている。

元ソース: [LunaKit RE `re-batch/player-input/PlayerInput.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/PlayerInput.md) §5.1 / [LunaKit RE `re-batch/player-input/TAS-quickref.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/TAS-quickref.md) §2–§4

### 8.11 Cappy（HackCap）の内部state名（1.0.0 code）

[Game code 1.0.0]（state名）/ [Game code推定]（各stateの意味は名前と参照箇所からの推定）

Cappy本体（`HackCap`）は次のnerve stateを持つ: `Throw`（投げ）、`ThrowBrake`（減速）、`ThrowRolling` / `ThrowRollingBrake`（転がし投げ系）、`ThrowAppend`（homing等の追加入力）、`ThrowStay`（滞空）、`Rethrow`、`Return`（帰還）、`Rebound`（跳ね返り）、`Catch`、`Hide`（頭上/非表示）、`SpinAttack`、`LockOn` / `TrampleLockOn`（capture対象へのlock）、`Hack`（capture中）、`Rescue`。

- 飛行中として扱われ、最大飛行速度が切り替わるのは `Return` / `Rebound` 中（`HackCap::getFlyingSpeedMax`, `isFlying`）。[Game code推定]
- capture中の入力は、jump/action/swingとも**Mario用の判定関数をそのまま呼ぶ**wrapper（`rs::isTriggerHackJump` 等）。capture中の「振り」は `PlayerInput::isTriggerSwingActionMario` と同じ判定。[Game code 1.0.0] RE裏付け: 一致（Decomp PR #1241 / Matching）。capture中の入力関数（`rs::isTriggerHackJump` ほか）は `PlayerHackKeeper::getInput()` の `PlayerInput`（Marioと同じクラス）を読むだけ。capture用の先行入力は jump と action の2つのjudge（`getJudgePreInputJump` / `getJudgePreInputAction`）で、`isTriggerHackPreInput*` は judge が立っていれば reset して真を返す（保持frame数は次の段落で示す）。

  [Game code 1.0.0]（Ghidra decompile、`PlayerActorHakoniwa::initPlayer`、`PlayerJudgePreInputHackAction`、master `PlayerJudgePreInputJump`（Matching））: capture のjump用 judge は **Mario の先行入力Jumpと同じ `PlayerJudgePreInputJump` のオブジェクト**（§3.8 の5f先行入力）、action用は `PlayerJudgePreInputHackAction`。どちらも押したframeに残りを `ContinuousJumpPreInputFrame`（PlayerConst既定値 **5**）にし、毎frame1ずつ減らして「押したframe、または残り > 0」で真。つまり**押したframeを含めて5 frame**保持される（romfs の実値は別）。jump側は Mario の jump trigger（`isTriggerJump`）を見て、強制slope slideの判定中は偽になる。action側は `isTriggerHackAction`。
  元ソース: [LunaKit Ghidra 1.0.0（`initPlayer` が2つの judge を capture 側へ渡す）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L29330-L29455) / [LunaKit Ghidra 1.0.0（`PlayerJudgePreInputHackAction`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L60638-L60695) / [master PlayerJudgePreInputJump.cpp L14–31](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgePreInputJump.cpp#L14-L31) / [master PlayerConst.cpp L231（`ContinuousJumpPreInputFrame` 5）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L231)

- 各stateの式の形はDecomp PR #1415（Wip、§8.0・§8.1・§8.7）、投げの距離・frameは §8.1（[Game code 1.0.0] + [romfs 1.3.0]）。§8.2以降のframe tableはWiki/Discord由来の値。

[Decomp PR #1415 / Matching（nerve実行関数）] nerveは22個: `Catch`, `ThrowStay`, `Hide`, `Return`, `LockOn`, `Rebound`, `Hack`, `SpinAttack`, **`ThrowStart`**, `Rescue`, **`TrampleReturn`**, **`ThrowTornado`**, **`ThrowSpiral`**, `ThrowRolling`, `Throw`, `ThrowBrake`, `Rethrow`（実行関数は `Throw` と共用）, `ThrowAppend`, `ThrowRollingBrake`, **`Trample`**, `TrampleLockOn`, **`Blow`**（太字が上の一覧に無かったもの）。`getFlyingSpeedMax`（Matching）は `isThrow() || Return || Rebound` の間、投げ速度と同じ選び方の値を返す。— 元ソース: [HackCap.cpp（PR #1415）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp)

**Return（帰還）** [Decomp PR #1415 / Wip（`exeReturn`）] RE裏付け: 一致（1.0.0 decompile、下の「キャッチできる条件」の後） `Return` 中のCappy:

- 目標は Mario の頭の位置（`rs::getPlayerHeadPos`）。
- 速さは `Return` に入るたびに **0から始まり**、毎frame `戻り強さ` を足して `戻り最高速度`（水中は `[水中]戻り最高速度`）で頭打ちになる。目標までの水平距離が200u未満のときは、足す前の速さを `距離 × 0.8` 以下に抑える（この「水平」はワールドのY成分を除いた距離で、重力方向ではない）。
- 向きは毎frame最大 `ターン限界角度` だけ目標方向へ回る（`turnFrontSpherical`）。Cappyが向いている方向以外の速度成分は、`Return` 開始から10frameで easeIn しながら0になる。
- `Return` が180frameを超える、または目標方向と逆向きの面（法線と目標方向の内積 < −sin5°）に45frameを超えて押し付けられ続けると、Cappyは消えて Mario の頭へ戻る（`hide`）。
- 速さの決め方は投げの種類に依存しない（水中かどうかだけ）。Wiki の「Upthrowは戻りが速い」は `Return` 自体ではなく、Up throw の距離・ブレーキ時間（`[転がし投げ]…[上]`）が短く `Return` に早く入るため（[romfs 1.3.0] 到達距離[上] 400・[下] 1000、ブレーキ[上] 5・[下] 30、§8.1）。

値は [romfs 1.3.0] で `戻り強さ` **18**（1frameに速さ+18）、`戻り最高速度` **80**（水中 **20**）、`ターン限界角度` **40°**。したがって地上の `Return` は 0 → 18 → 36 → 54 → 72 → 80 と5frameで最高速度に達する（目標まで200u未満では距離×0.8で抑えられる）。

元ソース: [HackCap.cpp L2372–2516（`exeReturn`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L2372-L2516) / [HackCapThrowParam.h](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCapThrowParam.h)

**Rebound（跳ね返り）** [Decomp PR #1415 / Matching（`exeRebound`・`tryCollideReflectReaction`・`tryCollideWallReactionStay` / `Spiral`）、Wip（`trySendAttackCollideAndReaction`）] `Rebound` は1Pでは**速度0でその場に3frame（step 0〜2）止まり、step 3 で `Return`** へ移る（アニメ `ReboundStart`）。2P（おすそわけ）では跳ね返り方向へ速度を持つ。`Rebound` に入るのは:

| きっかけ | 対象のnerve | 結果 |
|---|---|---|
| 当たった床・壁・天井の sensor が「Cappy反射」message を受け取る（毎frame最初に判定） | `Throw`・`ThrowBrake`・`ThrowRolling`・`ThrowRollingBrake` | `Rebound` |
| 攻撃を受け付ける物（`CapAttackCollide`）の**床・天井側の面**に当たる | 投げ全般 | `Rebound` |
| 同じく**壁側の面**に当たる | Spin throw | **止まらず通過**（攻撃は当たる） |
| 〃 | 転がし投げ（Up/Down） | 転がし投げ自身の壁処理へ（案C-7） |
| 〃 | 通常の投げ | 案C-1 と同じ30°判定。浅ければ壁に沿って滑り、30°以内なら `Rebound` |
| 壁の sensor が「Cappyが壁に触れた」message を受け取る | `Throw`・`ThrowBrake`・`ThrowStay`・`ThrowSpiral` | `Rebound` |

- Y/X を hold していて、当たった物が「stay rolling」攻撃（`CapAttackStayRollingCollide`）を受け付けると、`Rebound` ではなく壁停止（`ThrowStay`）になる [Wip]。
- 竜巻投げ中の `Rebound` は1frame後に、竜巻の中心から `[竜巻投げ]最高到達距離` 以内なら `ThrowTornado` へ戻る。

元ソース: [HackCap.cpp L2292–2370（`exeRebound`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L2292-L2370) / [L2922–2996（`tryCollideReflectReaction`・`…Spiral`・`…Stay`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L2922-L2996) / [L3121–3203（`trySendAttackCollideAndReaction`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L3121-L3203)

**キャッチできる条件** [Decomp PR #1415 / Wip（`receiveMsg` の `Catch` sensor）] RE裏付け: 一致（1.0.0 decompile、下） Mario が Cappy に触れても**キャッチにならない**のは次のとき:

- capture 中（`Hack`）。
- `Throw`・`ThrowRolling`・`Rethrow`・`ThrowTornado` の**開始から20frame未満**。
- `ThrowSpiral`（Spin throw）中は常に（Spin throw は105frameで `Return` になるまで捕まえられない）。
- `ThrowStay` で Y/X を hold していて、「stay rolling」攻撃が当たってから20frame以内。

それ以外の飛行中（`ThrowBrake`・`ThrowStay`・`ThrowRollingBrake`・`ThrowAppend`・`Return`・`Rebound` など）は触れたframeでキャッチする（`ThrowStart` 中は不可）。等速の `Throw` が20frameより短い投げは、`ThrowBrake` に入った時点からキャッチできる（`ThrowBrake` には frame の制限が無い）。壁で早期stopして `ThrowStay` に入った Cappy もすぐキャッチできる。

元ソース: [HackCap.cpp L1443–1499（`receiveMsg` の Catch 分岐）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L1443-L1499) / [L4174–4194（`isThrow` の対象nerve）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L4174-L4194)

RE裏付け: 一致（1.0.0 decompile、`HackCap::exeReturn` / `receiveMsg`）。[Game code 1.0.0]

- `Return`: 目標は頭の位置、目標まで水平距離（ワールドのx・zだけ）200u未満なら速さを距離×0.8以下、向きは `ターン限界角度` の cos を限界に `turnFrontSpherical`、**step > 180 で消えて頭へ戻る**、目標と逆向きの面へ押し付けられた frame が連続 **46** frame に達すると消えて頭へ戻る（PR の「45frameを超えて」と同じ。§22.2）。capture へ投げた帽子は対象から100u以内で capture 側へ戻る。
- キャッチ不可: `Hack` 中、`Throw`・`ThrowRolling`・`ThrowTornado`・`Rethrow` の step < 20、`ThrowSpiral` 中は常に、`ThrowStay` で Y/X hold 中かつ stay rolling 攻撃の後のcounterが残っている間。キャッチできるのは投げ系のnerve・`Return`・`Rebound` のとき。PR と同じ。

元ソース: [bulk `exeReturn`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L23596-L23869) / [bulk `receiveMsg`（`CapCatch` の分岐）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L24215-L24898)

元ソース: [LunaKit RE `re-batch2/hackcap/hackcap_nerve_refs.txt`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/hackcap/hackcap_nerve_refs.txt) / [LunaKit RE `re-batch2/hackcap/hack_input_map.tsv`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/hackcap/hack_input_map.tsv) / [LunaKit RE `re-batch2/hackcap/README.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/hackcap/README.md) / [LunaKit RE `re-batch/player-input/PlayerInput.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/PlayerInput.md) §5.2（capture中の入力wrapper）

注（RE資料の状態）: HackCapのnerve名は作業途中の `re-batch2/hackcap/` の抽出データで、検証ラベルが無い [未検証] → 名前はDecomp PR #1415で確認した。`Rebound` の中身もDecomp PR #1415（Matching）で確認（上）。抽出データ上、`isFlying` が参照するのは `Return` だけで、`Return` / `Rebound` の両方を見るのは `getFlyingSpeedMax`。

#### 8.11.1 capture中のスティック入力と踏みつけ（1.0.0 code）

[Decomp PR #1241 / Matching] capture対象が使う移動入力は次の5種類。どのcaptureがどれを使うかで、stickの傾き・カメラの効き方が変わる。

| 関数 | 中身 | 傾き（stick長）の効き方 |
|---|---|---|
| `rs::calcHackerMoveVec` | `PlayerInput::calcMoveInput(vec, up)`（Marioと同じカメラ基準の3D入力） | 長さを保つ [Game code推定: `calcMoveInputImpl` は未実装] → 長さは min(\|stick\|, 1)（[Game code 1.0.0]、§25.1.1） |
| `rs::calcHackerMoveDir` | 上を正規化（入力なしなら0、偽を返す） | 効かない（向きだけ） |
| `rs::addHackActorAccelStick(actor, …, accel, up)` | `velocity += calcMoveInput × accel` | **傾きに比例した加速** |
| `rs::calcHackMovePower` | `|getStickMoveRaw()|`（カメラに関係しない生のstick長） | 倍率として使う |
| `rs::isOnHackMoveStick` / `isOnHackMoveStickGreater(t)` | `PlayerInput::isMove()`（長さ ≥ 0.1） / 生のstick長 > t | 閾値 |

- **壁に張り付くcaptureの入力**（`rs::calcHackerWallInputVec` / `Dir`）: カメラを使わない。張り付いている面の上方向 `up` に対し、ワールドの上（`ey`）を面へ射影した向きを「上」、`上 × up` を「横」として、`入力 = 横 × stick.x + 上 × stick.y`。前frameの「上」と逆向きになったら反転して連続性を保つ。面が水平（`up` が `ey` と平行）だと「上」が作れず入力は0になる [Game code推定]。使うcaptureは次の段落で示す。

  [Game code 1.0.0]（Ghidra decompile）: `rs::calcHackerWallInputVec` を呼ぶのは **`Tsukkun`（Pokio）**の capture state（`TsukkunStateHack::exeStick`・`updateInputVec`）だけ。`calcHackerWallInputDir` を呼ぶものは decompile した範囲に無い。Pokio が壁に刺さっている間の入力が、カメラを使わない上の「横 × stick.x + 上 × stick.y」になる。Tsukkun = Pokio の対応は一般の内部名対応による [推定]。
  元ソース: [LunaKit Ghidra 1.0.0（`TsukkunStateHack::exeStick`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_capture.c#L118711-L119062) / [LunaKit Ghidra 1.0.0（`updateInputVec`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_capture.c#L119063-L119092)

- **RCカー**のアクセルは `getStickMoveRaw().y`（生のstickの上下、カメラ無関係）、ハンドルは `PlayerInput::getRadiconInputSteeringValue`（右stickのx、[Game code 1.0.0]。2Pで Joy-Con 1本持ちのときだけ、Y hold = −1、A hold = +1。— 元ソース: [bulk `PlayerInputFunction::getRadiconInputSteeringValue` L55457–L55494](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L55457-L55494)）。
- `rs::checkHackerMoveDir(up, dir, degree)`: 入力方向（正規化）と `dir` が `degree` 以内なら真。入力なしは偽。
- 入力の読み元が違うもの: `getHackGemyLeftStickRaw` / `RightStickRaw` は `PlayerInput` を通さず**メインコントローラーのstickを直接**読む（入力無効タイマーが効かない）。録画系（`isTrigger/HoldRecorder*`）は X=再生、Y=逆再生、B=jump、A=cancel をMarioの入力ポートから直接読む。

  [Game code 1.0.0]（Ghidra decompile の全グループ）: `getHackGemyLeftStickRaw` / `RightStickRaw` と録画系（`isTrigger/HoldRecorder*`）を呼ぶ関数は、decompile した範囲（Player・capture・MapObj・Boss・Scene ほか）にも decomp のソースにも無い。通常のcaptureでは使われていない（開発用の残り）と考えられる [Game code推定: 全参照（xref）は取っていない]。

- STASの√2入力（§25.1.1）がcapture中の加速にどこまで効くかは、`PlayerInputFunction::getMoveInputStick` で再clampされるか次第（PR #1388 の `getMoveInputRaw` はこの関数を呼ぶだけ）。→ `getMoveInputStick` は再clampしない [Game code 1.0.0]。`calcMoveInput` 側は長さを1に収める（[Game code 1.0.0]、§25.1.1）。したがって `calcMoveInput` を使う `rs::calcHackerMoveVec`・`addHackActorAccelStick` では √2入力は長さ1と同じで、生のstick長（`rs::calcHackMovePower`）を使うcaptureだけが √2 の影響を受けうる。

**captureの踏みつけjump**（[Decomp PR #1241 / Matching]）: captureが敵を踏んだときの跳ね返り（`rs::calcHackerTrampleJumpParam`）は、Marioの踏みつけjump（§4.4）と同じ形で `velocity · gravity < 0`（上昇中）かで分かれる。

| | 上昇中 | 下降中・水平 |
|---|---|---|
| 速度の前処理 | 移動入力あり: 重力方向以外を倍率（引数）で縮める / **入力なし: 速度0** | 入力なし: 速度0（入力ありはそのまま） |
| 初速 | `calcJumpSpeed(|mVelocityFront|, …)`（前方速度で補間） | **jumpボタンhold中なら高い方、離していれば低い方**（引数で渡す値） |
| 重力・延長 | 引数の重力、hold延長frameあり（引数） | hold/非holdで別の重力、延長0 |

TASでは、下降中に踏んだframeのA/B holdで跳ね返りの高さが決まり、上昇中に踏んだ場合は前方速度で決まる。PRの引数名（`fallBrakeRate`・`fallingGravity` 等）は上昇中の分岐で使われていて名前と意味が合っていないので、本文では引数名を使わない。

[Game code 1.0.0]（Ghidra decompile、`YoshiStateHackJump::appear`）: この関数を呼ぶのは **Yoshi だけ**（Yoshi の jump state が「踏みつけ」の種類で始まったとき）。渡す値はすべて Yoshi 用の PlayerConst の値で、Mario の踏みつけjump（§4.4）と同じ組み合わせ: 上昇中は `calcJumpSpeed(前方速度, NormalMinSpeed, NormalMaxSpeed, JumpPowerMin, JumpPowerMax)`・`JumpGravity`・`ExtendFrame`・水平の減速 `TrampleRisingBrakeVelH`、下降中は jump hold なら `TrampleHighJumpPower` / `TrampleHighGravity`、離していれば `TrampleJumpPower` / `TrampleGravity` [Game code推定: getter は PlayerConst の仮想関数の並び順から同定]。数値は Yoshi の PlayerConst にある（次の段落）。ほかのcaptureの踏みつけは各capture独自の処理。
元ソース: [LunaKit Ghidra 1.0.0（`YoshiStateHackJump::appear`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L20199-L20328) / [master PlayerConst.h（getter の並び）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.h)

[romfs 1.3.0 + Game code 1.0.0]（`Yoshi::init` → `createYoshiConst`）: `Yoshi::init` は `PlayerFunction::createYoshiConst(this, "PlayerActorYoshi", nullptr)` を呼び、Mario と同じ読み込み関数（`0x4479e8`）が `PlayerActorYoshi` の `PlayerConst` BYML を探す。BYML があれば `PlayerConst(const ByamlIter&)` で、**全項目を既定値で初期化してから BYML にあるキーだけ上書き**する。Yoshi の PlayerConst は `ObjectData/PlayerActorYoshi.szs` の `PlayerConst.byml` で（`Yoshi.szs` には PlayerConst 系の BYML は無く、`PlayerConstMoon` も無い）、上書きするのは次の4項目だけ。

| キー | Yoshi（romfs 1.3.0） | 既定値（1.0.0 code。Mario の通常ステージの値） |
|---|---:|---:|
| `NormalMaxSpeed` | **18** | 14 |
| `NormalAccelFrame` | **30** | 40 |
| `DashBorderSpeed` | 19 | （既定値は未照合） |
| `DashFastBorderSpeed` | 24 | （既定値は未照合） |

残りは Mario と同じ既定値なので、Yoshi の踏みつけ jump は次のとおり（月面用の Yoshi の値は無い）。

| | 値 |
|---|---|
| 下降中に踏んで jump hold | 初速 `TrampleHighJumpPower` **25**、重力 `TrampleHighGravity` **1.0** |
| 下降中に踏んで jump を離している | 初速 `TrampleJumpPower` **20**、重力 `TrampleGravity` **1.75** |
| 上昇中に踏んだ | 初速 `calcJumpSpeed(前方速度, 3, 18, 17, 19.5)`（前方速度 3 以下で 17、**18** 以上で 19.5）、重力 `JumpGravity` 1.5、延長 `ExtendFrame` 10、水平の減速 `TrampleRisingBrakeVelH` 0.3 |

Mario の踏みつけ（§4.4）と違うのは、上昇中の補間の上端が Mario の 14 ではなく **18**（Yoshi の `NormalMaxSpeed`）になる点だけ [Game code推定: getter の同定は上の段落のとおり]。Yoshi の地上の最高速 18・加速 30 frame も Mario（14・40）と違う。
元ソース: romfs（1.3.0）`ObjectData/PlayerActorYoshi.szs` の `PlayerConst.byml` / [LunaKit Ghidra 1.0.0（`Yoshi::init` の `createYoshiConst`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L16489-L16540) / [LunaKit Ghidra 1.0.0（`createYoshiConst`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L49967-L49975) / [LunaKit Ghidra 1.0.0（PlayerConst の BYML を読む `0x4479e8`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L10146-L10190) / [master PlayerConst.cpp L1029–1049（BYML の踏みつけキー）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L1029-L1049)

元ソース: [PlayerHackInputFunction.cpp L19–109](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1241/files/src/Util/PlayerHackInputFunction.cpp#L19-L109) / [L111–144（踏みつけ）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1241/files/src/Util/PlayerHackInputFunction.cpp#L111-L144) / [L146–160](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1241/files/src/Util/PlayerHackInputFunction.cpp#L146-L160) / [L308–356](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1241/files/src/Util/PlayerHackInputFunction.cpp#L308-L356) / [PR #1388 PlayerInput.cpp L484–501](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1388/files/src/Player/PlayerInput.cpp#L484-L501)

#### 8.11.2 capture中の落下猶予と走り出し判定（1.0.0 code）

[Decomp PR #1359 / Matching（`update` は NonMatchingMinor）] `HackerJudgeNormalFall(actor, fallFrame)` は接地していないframeを連続で数え（接地で0に戻る、上限 `fallFrame`）、**`fallFrame` frame連続で非接地になったframeに落下判定が立つ**。それまでの非接地frameは地上のstate（Wait / Walk等）のままで、そのstateからのjump等を受け付ける（capture版のcoyote time）。stateに入った最初のframeで数え直す（`reset`）。

```cpp
// HackerJudgeNormalFall（PR #1359）
update: mFramesNoCollideGround = isCollidedGround ? 0 : min(mFramesNoCollideGround + 1, mFallFrame);
judge:  return mFramesNoCollideGround >= mFallFrame;
```

master decompで確認できる使用例はすべて `fallFrame = 5`（Parabones `KaronWingStateHack`、Gamane、アナグラムの文字 `AnagramAlphabetCharacter`）。つまりこれらのcaptureは**足場から出て4 frameは地上state、5 frame目に落下state**へ移る [要再検証]（`update` が NonMatchingMinor。接地判定が前frameの衝突結果を読む1fのずれ（§2.6）は数えていない）。他のcaptureの値は次の表のとおり。

[Game code 1.0.0]（Ghidra decompile、各 capture state のコンストラクタ。`HackerJudgeNormalFall` を使うものについて）:

| fallFrame | 使う所（capture） |
|---:|---|
| 4 | `KuriboWingHackState`（Paragoomba） |
| 5 | `HackerStateNormalMove`（共通の移動state。`Kuribo`（Goomba）・`Bull`（Chargin' Chuck）・`Kakku`（Glydon）・`Megane`（Moe-Eye）が使う）、`HackerStateRaceMove`、`GamaneHackState`、`ImomuHackMoveState`（Tropical Wiggler）、`TankStateHack`（Sherm）、`StatueStateHack`（Jizo）、ほか既出の Parabones・アナグラムの文字 |
| 8 | `FrogStateHack`（Frog） |
| 10 | `SenobiStateHackStateMove`（Uproot） |

Cheep Cheep など、この表に無いcaptureは `HackerJudgeNormalFall` を使わない（落下の判定は各capture独自）。Goomba は5 frame目、Frog は8 frame目、Uproot は10 frame目に落下stateへ移る [要再検証]（上と同じ1fのずれの注意）。一般名との対応（Kuribo = Goomba など）は内部名の一般的な対応による [推定]。
元ソース: [LunaKit Ghidra 1.0.0（`HackerStateNormalMove` が5を渡す）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L5544-L5600) / [LunaKit Ghidra 1.0.0（`KuriboWingHackState` が4）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_capture.c#L78707-L78740) / [LunaKit Ghidra 1.0.0（`FrogStateHack` が8）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_capture.c#L147389-L147450) / [LunaKit Ghidra 1.0.0（`SenobiStateHackStateMove` が10）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_capture.c#L97584-L97615) / [LunaKit Ghidra 1.0.0（`KuriboStateHack` が `HackerStateNormalMove` を作る）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_capture.c#L74518-L74575)

[Decomp PR #1360 / Matching] `HackerJudgeStartRun` は「接地中」かつ次のどれかで真: (1) 移動入力あり（stick長 ≥ 0.1）、(2) ForceRun中、(3) skate系の地面code上で自動走行。ただしPRのクラスには (2)(3) を設定する手段が無く、上の3つの使用例では実質 (1) だけ。

| capture | 地上 | 着地 |
|---|---|---|
| Parabones | Walk: 水平速度を毎frame `×(Walk開始から12fで0→0.7へease)` してから `TurnControl後の向き × 4 × stick長`（`calcHackMovePower`）を加える。向きの変え方は §6.5 の `PlayerActionTurnControl`（設定 1°/135°/10°/25°、20/1/10f） | 着地frameに走り出し判定が立てばWalk、立たなければLand（velocity 0、10f経過後にstickでWalk） |
| アナグラムの文字 | Move: 加速 2、Y/X hold で 4、振ってから60fは +2（毎frame `×0.7`、`addHackActorAccelStick` なので stick長に比例） | 接地で走り出し判定→Move、なければWait |

元ソース: [HackerJudgeNormalFall.cpp L12–30](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1359/files/src/Player/HackerJudgeNormalFall.cpp#L12-L30) / [HackerJudgeStartRun.cpp L12–24](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1360/files/src/Player/HackerJudgeStartRun.cpp#L12-L24) / [master KaronWingStateHack.cpp L71–116](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Enemy/KaronWingStateHack.cpp#L71-L116)・[L264–358](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Enemy/KaronWingStateHack.cpp#L264-L358) / [master AnagramAlphabetCharacter.cpp L224–300](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/MapObj/AnagramAlphabetCharacter.cpp#L224-L300) / [master Gamane.cpp L88](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Enemy/Gamane.cpp#L88)

#### 8.11.3 T-Rex（dino）のcapture中の移動

[Discord観測]（Xiivler 2026-10-23 `1563307074761265274`、PlacidMink 2026-10-23 `1563311235942846618`）: dinoの走る速さは一つの数値で表せない（Xiivler）。一定速度で走らない（PlacidMink）。

[Game code推定]（symbol名）+ [romfs 1.3.0]（`ObjectData/TRex.szs` の `ActionAnimCtrl.byml`）

- capture中の移動は一歩ごとのnerveに分かれている: `HackMove` → `HackMoveAfter` → `HackMoveGround` → … → `HackMoveEnd`（ほかに `HackTurn`・`HackJump` 系）。
- 歩きのanimationは左右の一歩（`MoveL` / `MoveR`、`MoveAfterL` / `MoveAfterR`）で、それぞれ Walk / Run / Dash の3つをblendする。blendの再生速度を計算する関数（`TRexFunction::calcBlendAnimFrameRateByIndex`）がある。
- 移動が一歩単位のnerveとanimationのblendで作られているなら、速さは一歩の中で変わり、一定の値にならない。Discordの観測と整合する [推定]。
- 一歩の中の速度の式は次のとおり（3つのnerveの範囲）。

  [Game code 1.0.0]（decompではNotDecompiled。Ghidra decompile、`TRex::exeHackMove` / `exeHackMoveAfter` / `exeHackMoveGround`、名前の無い関数 `0x195040` / `0x194e4c` / `0x1953f8`）: 一歩は「`HackMove`（踏み出し）→ 足が着く → `HackMoveAfter` または `HackMoveGround`」と進み、**前へ加速するのは `HackMove` の間だけ**。

  ```cpp
  // HackMove の毎frame（0x195040、角度 90°）
  input = calcHackerMoveVec(stick);                 // カメラ基準、長さ ≤ 1
  if (|input| > 0.2 && Facing·input ≥ cos90°) {      // 入力が前側
      velocity を地面に沿わせる;
      a = Y/X hold ? 表[走り] : 表[歩き];
      if (!hold) a *= lerp(0.4, 1.0, easeIn(step / 10));   // 踏み出しの最初の10 frameで立ち上がる
      velocity += Facing × a;                        // stick の長さは効かない
  }
  velocity += 下 × 表[重力];  velocity *= 表[減衰];  下向き成分 ≤ 5;
  // HackMoveAfter: 前への加速なし。重力 1.5、水平 ×表[減衰]・縦 ×0.98
  // HackMoveGround: 前への加速なし。重力・減衰だけ
  // 足が着いたframe（0x1953f8）: velocity *= lerp(0, 0.6, 1 − 歩きanimの重み)
  ```

  - animation は「歩き」と「走り/Dash」の2つを blend し、Y/X を hold して前へ入力していると走り側へ毎frame寄せる（0.3 の lerp を2回）。再生速度も blend の重みで変わる（`0x194e4c`）。
  - **足が着くたびに速度が `×(0〜0.6)` に切られ**（歩きの重みが1なら0、走りの重みが1なら ×0.6）、`HackMoveAfter` / `HackMoveGround` は減衰だけなので、速さは一歩ごとに「踏み出しで上がり、着地で落ちる」を繰り返す。Discord の「dinoは一定速度で走らない」（Xiivler・PlacidMink）と一致する（RE裏付け: 一致）。
  [Game code 1.0.0] `表[…]` の値は次のとおり。配置引数 `ParamType`（既定0）で陸上の表を選び、`isInWater` が真なら水中の表を優先する。SMO 1.0.0のデータ領域で確認すると、水中と陸上の `ParamType = 1` は別々の表に同じ値を持つ。

  | 条件 | 歩き加速 | 走り加速 | 重力 | 減衰 | anim再生倍率 |
  |---|---:|---:|---:|---:|---:|
  | 陸上、`ParamType ≠ 1` | 2.25 | 4.5 | 1.5 | 0.9 | 1 |
  | 陸上、`ParamType = 1` | 2 | 3.5 | 1.2 | 0.9 | 0.75 |
  | 水中 | 2 | 3.5 | 1.2 | 0.9 | 0.75 |

  例えば通常の陸上で正面に走ると、`HackMove` 中は平地で壁に当たらなければ毎frame前方速度が `(v + 4.5) × 0.9` になる。`HackMoveAfter` は水中でも重力1.5・縦減衰0.98が固定で、表から使う減衰は水平成分だけ。anim再生倍率は `HackMove` ではblendで求めた再生速度に掛ける。

  元ソース: [配置引数 `ParamType`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_capture.c#L103815-L103817) / [3つの表の初期化](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_capture.c#L110313-L110330) / [LunaKit Ghidra 1.0.0（`TRex::movement`・`exeHackMove`・`exeHackMoveAfter`・`exeHackMoveGround`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L1045-L1589) / [LunaKit Ghidra 1.0.0（加速 0x195040）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_capture.c#L106411-L106546) / [LunaKit Ghidra 1.0.0（blend 0x194e4c）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_capture.c#L106331-L106390) / [LunaKit Ghidra 1.0.0（足が着いたとき 0x1953f8）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_capture.c#L106547-L106618)

#### 8.11.4 Shiverian Racer（雪玉）の当たり判定

[romfs 1.3.0]（`ObjectData/SnowManRacer.szs`・`ObjectData/SnowMan.szs`）+ [Game code 1.0.0]（読み方: `al::initActorSensor` / `initActorCollider`、Matching）

地形との当たり（`InitCollider`）は「半径」と「中心の高さ」だけを持つ**球1つ**で、`al::LiveActor::initCollider(半径, 高さ, …)` に渡される。HitSensorも球。

| object | 設定 | 地形の球（半径 / 中心の高さ） | Body sensor（半径 / 位置） |
|---|---|---|---|
| Shiverian Racer（`SnowManRacer`） | 接尾辞なし | 150 / 150 | 120 / 高さ120（Npc） |
| Shiverian Racer（`SnowManRacer`） | `Racer` | **120 / 120** | **120 / joint `Rotate`（EnemyBody）** |
| 通常のShiverian（`SnowMan`） | 接尾辞なし | 150 / 150 | 160 / 高さ100（Npc） |

- レースで使う設定（`InitActorRacer` / `InitActorPlayer` / `InitActorHack`。相手・Mario側・captureの3つ）は、どれも `Collider` と `Sensor` に `Racer` を選ぶ。**レース中の雪玉は半径120の球**で、中心は足元から120の高さ。Body sensorは回転するjoint `Rotate` に付いた半径120の球なので、jointが球の中心にあれば回転で形は変わらない [推定]。04dude3の「着地時の回転で変わるか」には「地形の当たりは回転と無関係な球」と答えられる。
- レース以外で立っている「Racerの見た目のShiverian」（`TalkNpcSnowManRacer` と推定）は接尾辞なしの設定を使い、Body sensorが半径120・高さ120。通常のShiverian（半径160・高さ100）と違う。vahの「ある場所のShiverianだけhitboxが違う」とtetraの「それはShiverian Racer」という推測と整合する [推定]（場所の画像はDiscord JSONに無い）。
- どのclass（`Yukimaru` / `YukimaruRacer` / `YukimaruRacerTiago` / `YukimaruRacePlayer` / `TalkNpcSnowManRacer`）が渡す接尾辞は次のとおり。

  [Game code 1.0.0]（Ghidra decompile、各 `init`）: どれも archive `SnowManRacer` を接尾辞付きで読む。

  | class | 接尾辞（`InitActor…`） |
  |---|---|
  | `Yukimaru`（capture できる雪玉） | `Hack` |
  | `YukimaruRacer`、`YukimaruRacerTiago`（レースの相手） | `Racer` |
  | `YukimaruRacePlayer`（レース中の Mario 側） | `Player` |

  上の「レースで使う3つの設定はどれも `Racer` の Collider / Sensor を選ぶ」と合わせ、レース中の雪玉はどれも半径120の球（RE裏付け: 一致）。`TalkNpcSnowManRacer` は decomp の actor 表で実装が無く、decompile した範囲にも class が無いので、接尾辞なしを使うかは推定のまま。
  元ソース: [LunaKit Ghidra 1.0.0（`Yukimaru::init`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_capture.c#L152858-L152938) / [LunaKit Ghidra 1.0.0（`YukimaruRacer::init`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_capture.c#L153475-L153530) / [LunaKit Ghidra 1.0.0（`YukimaruRacerTiago::init`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_capture.c#L153922-L154002) / [LunaKit Ghidra 1.0.0（`YukimaruRacePlayer::initPlayer`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_capture.c#L145245-L145309)

元ソース: [master ActorInitUtil.cpp L264–L301（sensor）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/LiveActor/ActorInitUtil.cpp#L264-L301) / [L337–L352（collider）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/LiveActor/ActorInitUtil.cpp#L337-L352) / Discord（04dude3 2026-08-22 `1540855444153700364`、MonsterDruide1 2026-09-11 `1547984117100978237`、vah 2026-10-06 `1556870344805978154`、tetra 2026-10-06 `1556983885160517743` `1556983966525825126` `1556984135254413363` `1556984181404205097`）

RE裏付け: 一致（球1つ、設定ファイルが2つ）。差異: MonsterDruide1は「直径1.2mか1.5m」と書いたが、ファイルの値120 / 150は**半径**（`initCollider` の第1引数）。1 unit = 1 cmなら直径は2.4m / 3.0m。レースで使うのは120の方。

#### 8.11.5 Pokioの振り歩き

[Game code 1.0.0] 平地で進行方向にスティックを最大に倒すと、通常歩きの水平速度は概ね `v′ = (v + 2.427) × 0.85`。振りで `trySpin` が成立した更新は加速後に `updateGround` を抜けるため、`v′ = v + 2.427` になる。回転中の20Fは歩きと同じ加減速を通る。

この21F周期を繰り返すと、定常時の計算値は歩き約13.75u/Fに対して平均約14.53u/F、最大約16.28u/F。振り始めの1Fに残した速度が、その後の歩きにも効く。速度は未実測。1.3.0で同じ周期が成立するかは [未RE]。

元ソース: [地上移動と回転](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f1/research/re/ghidra100/re100_capture.c#L117855-L118239)、[地上加速](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f1/research/re/ghidra100/re100_capture.c#L116680-L116780)、[速度更新](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f1/research/re/ghidra100/re100_capture.c#L117149-L117170)、[計算条件](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/f2c96fe/research/side-techniques.md#L26-L36)

#### 8.11.6 Uprootの着地と速度

[Game code 1.0.0] `SenobiStateHack::exeJump` で `tryLand` が成立した更新は、後続の速度倍率（地上0.7、空中0.97）を掛けずに着地状態へ移る。着地処理は接触面に向かう速度成分を消し、面に沿う成分を残す。次の更新は別の状態なので、同じ処理を毎F繰り返すことはできない。

[Game code推定] 真下に速さ V で落ち、傾き θ の面に沿う成分だけが残ると、下り方向に V sinθ cosθ の水平速度が生じる。V = 35u/F、θ = 30° なら約15.2u/F、水平な床だけなら0。床と壁に同時接触したときも、平均した法線が傾けば同様の効果が考えられる。既知の着地加速を実際の足場で説明できるかは未実測。

元ソース: [着地判定](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f1/research/re/ghidra100/re100_capture.c#L96712-L96743)、[Jumpの更新順](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f1/research/re/ghidra100/re100_capture.c#L97273-L97350)、[接触面での速度処理](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f1/research/re/ghidra100/re100_bulk.c#L110162-L110233)、[加速の仮説](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/f2c96fe/research/side-techniques.md#L38-L44)

#### 8.11.7 カエルの水面泳ぎと速度維持

[Game code 1.3.0] 水面で通常泳ぎから速泳ぎへ、またはその逆へ切り替える更新では、移動の加速・減速を計算する前に次の状態へ移る。Yを1F押して1F離す操作を繰り返すと、その時点の水平速度を保てる。遅くなってから始めても元の速さには戻らない。

[実行log 1.3.0] `CapWorldTowerStage` の直線で着水前F156は両方15.00u/F。Y保持ではF168・210・318で順に13.80・12.21・12.00u/F。F160から交互入力した試行では3点とも14.57u/Fで、F318に約355u先行した。旋回時と入力間隔を広げた場合は未確認。

元ソース: [泳ぎの切り替え](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/a125532/docs/re/anyp-search-2026-12-24/astra-extras.md#L3-L5)、[速度比較](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/8bd4037/research/side-techniques/frog-swim.csv)、[再生条件](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/a125532/docs/re/anyp-search-2026-12-24/astra-results.md)

#### 8.11.8 Shermの連射とリロード

[Game code 1.3.0] リロード判定で **連射数が3発以上、かつ生存中の自弾が2発以上** ならリロードに入る。近い標的に当てて古い弾を消せば、直前の1発が残っていても続けて撃てる。コード上の最短発射間隔は17F。

[実行log 1.3.0] Yを1F押して1F離す入力を240Fずつ各1回試した。足元に撃つと14発撃てて、発射間隔はすべて18F。遠くに撃つと6発で、間隔は18・18・98・18・18F。2F周期の入力では17F後に新しい押下が来ない。連射を維持できる限界距離は未測定。

元ソース: [近距離と遠距離の発射F](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/a125532/docs/re/anyp-search-2026-12-24/neon-results.md#L38-L53)、[発射処理](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/a125532/docs/re/anyp-search-2026-12-24/neon-report.md#L210)

#### 8.11.9 湖の帽子掛けとムーン出現

[Game code 1.3.0] 湖の衣装部屋の I Feel Underdressed は、帽子を掛けた後の `exeKeep` の step 120 で出現する。投げてから掛かるまでの飛行時間はこのカウントに含まれない。

[実行log 1.3.0] Yの総押下時間が120Fの試行は保持不足で失敗し、掛かった後もYを押し続けると出現した。台の外の低い床（Y座標 −2550）からは、背を向けてBackflipし、上の床を抜けて投げると掛かった。小ジャンプでは高さが足りなかった。低い床からの試行は出現まで確認し、取得には失敗している。

元ソース: [帽子掛けの出現と保持](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/a125532/docs/re/anyp-search-2026-12-24/neon-results.md#L6-L12)、[低い床からのBackflip](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/f2c96fe/research/side-techniques.md#L47-L56)

#### 8.11.10 Lava Bubbleの発射（溶岩だまりへの着地で約400 u/F）

**「発射」（launch）は仮称で、正式な名称は未確定。** SMO Wikiの略語一覧とLava Bubbleのページ、手元のDiscord資料には、この技の名前が見つからなかった（2026-12-25確認）。コードの `Bubble::launch` は発射台から飛ぶときの処理で、これとは別物。

Lava Bubble（Hothead）で、溶けている最中のMagmatoの溶岩だまり（コード名 `Pecho`）に着地すると、着地のframeに水平速度が最大で約400 u/Fまで跳ね上がることがある。LuncheonのHothead RoomのTAS（1.0.0、Morse・Intral）が1つ目のムーンへ行くのに使っている。

[Game code 1.0.0] Lava Bubbleは着地した時（`Bubble::tryShiftLand`）、足元の当たり判定が直前の更新で動いた分を求め、上限なしで速度に足す。普通の動く床なら、床の1 frame分の移動量になる。

```cpp
landVelocity = BaseMtx * (PrevBaseInvMtx * pos) - pos;   // 当たり判定の前の行列 → 今の行列
velocity += landVelocity;
```

Magmatoは溶け始めに、アニメの再生、Y軸まわりの乱数の向き `θ`（0〜360°）への回転、当たり判定の有効化を続けて行う（`Pecho::exeLiquidStart`）。前の行列には回転前の姿勢が残り、今の行列には回転後の姿勢と溶けるアニメの大きさが入る。そのため、**向きが一瞬で変わった分と大きさが変わった分が、まとめて1 frameの移動量として扱われる**。溶岩だまりの中心から見た着地位置を `p`、大きさの比を `s` とすると次のようになる（1.0.0）。

```cpp
landVelocity = s * rotateY(p, θ) - p;       // |p| = r のとき、θ = 180° で最大の (1 + s) * r
```

[実測 1.0.0]（エミュ + LunaKit、毎frameの位置の記録。実機計測ではない）同じ入力・同じ着地位置（r = 254.0）の2回を比べた。着地前の水平速度は約31。逆算した回転は、溶岩だまりから読んだ向きと一致し、大きさの比は2回とも0.648だった。

| 溶岩だまりの向き `θ` | 逆算した回転 | 足された速度 | 着地frameの水平速度 | 結果 |
|---|---|---|---|---|
| 176.95° | 176.93° | 418.6 | 416.9 | ムーンの方向へ飛ぶ |
| 356.54° | 356.54° | 90.2 | 88.7 | 別の方向へ飛んで落下 |

この着地位置での上限は 1.648 × 254 = 418.6 なので、成功した方はほぼ最大の速度が出ている。`θ` は共有の乱数（§30.2.1）で決まり、入力が同じでも、それまでに乱数を引いた回数が違えば速度も向きも変わる。中心から遠くに着地するほど、また `θ` が180°に近いほど速い。

400 u/F台は着地の1 frameだけで、次のframeは成功時に221.9、失敗時に82.1で、向きも変わった。その後、成功時は 205.6 → 189.8 → 176.2 と約0.92〜0.93倍ずつ減った。コードでは次のframeに `landVelocity` を引いて計算し直し（`Bubble::updateHackOnGround`）、水平速度に0.92を掛ける（`Bubble::accelStick`）。

**1.3.0では使えない。** [Game code 1.3.0] 同じ関数（`Bubble::updateCollisionPartsMove`）に、当たり判定の用途名が `"Bubble"` なら `landVelocity` を0にする処理が追加されている。溶岩だまりの用途名は `"Bubble"` なので（[romfs 1.3.0推定] `Pecho` の `InitCollision`）、回転や大きさが変わっても速度は足されない。ほかの動く床の計算は1.0.0と同じ。

```cpp
if (specialPurpose && isEqualString(specialPurpose, "Bubble")) landVelocity = {0, 0, 0};   // 1.3.0で追加
```

[実測 1.3.0]（エミュ + LunaKit）同じ入力の6回の再生でも発射は出なかった。1.0.0と1.3.0の間のどの版で直されたか（1.2.0で使えるか）は未確認。

[未RE] 次のframeに約222が残る計算の内訳と、溶け始めて数frame後の着地でも古い行列との差が出る理由は確認していない。

元ソース: [`Bubble::tryShiftLand`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f1/research/OdysseyDecomp/src/Enemy/Bubble.cpp#L1102-L1134)、[`Bubble::updateHackOnGround`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f1/research/OdysseyDecomp/src/Enemy/Bubble.cpp#L1182-L1240)、[`Bubble::updateCollisionPartsMove`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f1/research/OdysseyDecomp/src/Enemy/Bubble.cpp#L1639-L1650)、[`Bubble::accelStick`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f1/research/OdysseyDecomp/src/Enemy/Bubble.cpp#L1653-L1723)、[`Pecho::exeLiquidStart`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f1/research/OdysseyDecomp/src/Enemy/Pecho.cpp#L391-L411)、[当たり判定の有効化](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f1/research/OdysseyDecomp/lib/al/Library/LiveActor/ActorCollisionFunction.cpp#L39-L49)、[行列の更新](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f1/research/re/ghidra100/re100_alphys.c#L4689) / [作者の動画](https://www.youtube.com/watch?v=Ot5dV-8pTmA)

---


### 8.12 Framethrow（FT）

[Wiki] 略語一覧（<https://smo.wiki/w/index.php?title=List_of_common_abbreviations&oldid=13071>）に **FT = Framethrow** の行がある。リンク先の `Framethrow` ページは未作成（redlink）で、Wikiの全文検索でも略語一覧以外にヒットしない（2026-12-07確認）。Grounded cap throw（rev 11068）・Roll cancel（rev 10864）のページにも記述は無い。**定義・frame・数値はWikiに無い。**

#### 定義

**着地したframeに帽子を投げ、空中で持っていた水平速度を地上の帽子投げ（Grounded CT、§9）へそのまま持ち込む技。** 普通に着地してからCTするよりも高い速度を地上で保てる。Roll Cancel（§12.1）が「Roll → Grounded CT」で速度を地上CTへ入れるのに対し、FTは「落下（Fall）→ 着地frameのGrounded CT」で入れる。

この定義はWiki・Discordのどちらにも明文が無く、Discordの使われ方（下の各観測）とゲームコードの判定順から組み立てたもの [推定]。名前の "frame" は、受け付けが着地の1frameだけであることに由来すると思われるが、由来を述べた発言は見つかっていない [推定]。

#### 入力と成立条件

| 項目 | 内容 | 根拠 |
|---|---|---|
| 入力 | 着地frameにCT（Y/X、または振り）。投げの種類は普通のCTと同じ規則で決まる（§8.2.1）。MCCT・UTでのFTも話題に出ている | [Discord観測 Intral / Xiivler 2025-06-02] |
| 入力frame | **接地した移動（updateCollider）の次のframe**。exeが読む接地は前frameの衝突結果なので、「位置が地面に触れたframe」より1f後（§3.8）。受け付けはこの1fだけ | [Game code推定]（下のcode参照） |
| 早すぎる場合 | 落下中にCTできる状態なら、押したframeにそのまま**空中CT**になる（Fallは毎frame CTを判定する）。そのため先に押しておく（先行入力10fに頼る）方法ではFTにならない | [Game code推定] |
| 遅すぎる場合 | 着地frameにCTが無ければ、Fallは同じframeで `setNerveOnGround`（Run / Wait / Squat / 先行入力Jump等、§3.8）へ移る。次のframeのCTは普通の地上CT | [Game code 1.0.0]（判定順）／効果の差は[未RE] → Run経由なら差は1 frame分（下の「未解明」の追記） |
| 直前のstate | **Fall（落下）からの着地**であること。Fallになるのは、足場から歩いて・走って出たとき、地上CT（RCを含む）のstateが空中で終わったとき、など。空中CTの後の落下はSpinCap内の `Fall` nerveで、FTにならない（下記） | [Game code 1.0.0]（判定順） |
| Jump・LJからは不可 | Jump（Single/Double/Triple、Backflip等の各Jump）とLong Jumpは、着地でstateが終わるとそのframeに着地処理へ進み、CT判定まで行かない。押したCTは先行入力として残り、**次のframeのRun/Wait等で普通の地上CT**になる（着地で `min(合計, cap)` に切り詰められた後の速度、§3.8） | [Game code 1.0.0]（判定順）＋[Discord観測 Intral 2026-06-17]「u usually cant ft out of a jump」 |
| Cappy | CTできる状態（Cappyを持っている）であること。Double FT（下）では2投目までにCappyが戻っている必要がある | [Game code 1.0.0]（`tryActionCapSpinAttackImpl` の条件、§8.2.1） |
| 着地面 | 走れる角度の床でも、**急斜面（立てない坂）でも**成立する。Fallでは坂すべり判定よりCTが先なので、急斜面でも着地frameのCTはすべり出しより先に通る。ただし急斜面ではSpinCapが空中CTとして始まる（下の「着地frameのCTの速度処理」） | [Game code 1.0.0]（判定順）＋[Discord観測 wyatt_theg0at / Parxio / Bela 2026-06-17] |

着地frameにJumpの先行入力とCTが両方有効な場合: Fallの着地frameではCT判定が `setNerveOnGround`（先行入力Jumpを含む）より先なので、**CTが優先される** [Game code 1.0.0（判定順）]。

#### ゲームコード（なぜ着地frameだけCTが優先されるのか）

[Game code 1.0.0]（LunaKit REに保存された `PlayerActorHakoniwa::exeFall` / `exeJump` / `exeLongJump` / `exeSpinCap` の逆アセンブルの分岐順を読んだもの。新しいREではない）

```cpp
// PlayerActorHakoniwa::exeFall（落下中、毎frame）
al::updateNerveState(this);
tryActionCapReturn();
if (tryActionCapSpinAttackImpl(true)) {            // CT入力（先行入力10fを含む）が成立
    trigger->set(rs::isLandGroundRunAngle(...) ? 1 : 2);   // 走れる角度の床か
    setNerve(SpinCap); return;                      // ↓の崖つかまり・坂すべり・着地より先
}
// 崖つかまり → ForceSlopeSlide → Slope → ForceRolling → 砂 → … → 着地なら setNerveOnGround

// PlayerActorHakoniwa::exeJump / exeLongJump
if (al::updateNerveState(this)) {                   // Jump / LongJump stateが終わった（着地）
    setNerveOnGround();  return;                    // （LJは先にDirectRolling判定）CT判定へは進まない
}
… tryActionCapSpinAttackImpl → SpinCap              // 空中にいる間だけ
```

- `exeFall` は着地しているかどうかに関係なく**毎frame最初にCTを判定**する。着地frameに特別な処理をしているのではなく、「CTを判定する → 成立しなければ着地処理」という順序のため、着地を処理するframeに入れたCTだけが着地処理より優先される。新しいSpinCap stateはそのframeの最後に始まり、衝突情報はまだ「接地」のままなので、地上の帽子投げとして始まると考えられる [Game code推定]。SpinCapが地上 / 空中のどちらで始まるかは `PlayerStateSpinCap::appear` が決める（下の「着地frameのCTの速度処理」、[Game code 1.0.0]）。
- `exeFall` は `rs::isJustLand` も呼ぶが、逆アセンブル上その戻り値は分岐に使われていない。PlayerTriggerに渡す値は `isLandGroundRunAngle`（速度21以下なら60°、26以上なら70°までの坂を床とみなす判定。LunaKit RE `collision.md` §3）が真なら1、偽なら2。1・2の名前（`EActionTrigger` の名前）はdecompでも未命名。意味は下の `appear` で解消（1 = 走れる床への着地でFT、2 = それ以外）。
- 1frameの順序は「入力 → exe（判定と遷移）→ updateCollider（移動と衝突）」で、exeが読む `isJustLand` は前frameの衝突結果（§3.8）。したがってFTの入力frameは「接地した移動の次のframe」になる。
- 空中CTの後 [Game code 1.0.0]（Ghidra decompile）: SpinCap state は空中で終わらない。SpinAir は24 frame後に **SpinCap の中の `Fall` nerve** へ移り（§5.4）、Marioの nerve は `SpinCap` のまま着地まで続く。この間の `exeSpinCap` は `isEnableCancelAir` の分岐（Cap Return → `tryChangeNerveFromAir` → 走れる角度の床への着地なら `setNerveOnGround` → それ以外でCT入力があれば `tryStartCapSpinAirMiss`）だけを通る。`tryChangeNerveFromAir` は SpinCap 中はCTを試さない。したがって:
  - 空中CTの後の落下中にCTを押すと、**Cappyを投げない空振り（`SpinCapAirMiss`）**になり、先行入力も消費される。
  - 着地frameにCTを押しても着地処理（`setNerveOnGround`）が先に成立し、CTは**先行入力として次のframeの Run / Wait 等で普通の地上CT**になる（trigger 1 が立たないので `alongVectorNormalH` も通らない）。つまり**空中CTの後の着地frameはFTにならない**。
  - 再投げ（`isEnableReThrowCap`）は地上の SpinGround nerve でしか真にならず、空中CT中・その後の落下中には関係しない（下の「効果・用途」の Double framethrow）。
  - FTの直前stateとして使える Fall（PAH の `Fall`）は、足場から歩いて・走って出たとき、地上CT（RC を含む）の state がアニメ終了で終わって空中にいたとき（`setNerveOnGround` が非接地なら Fall にする）など。Discordの「RC後の空中 → FT」は、RCの地上CTのまま空中へ出て、そのstateが終わって Fall になった場合と読める [Game code推定]。「RC後に空中CT → 落下 → 着地frameのCTで速度を保つ」（§12.1の記述）はコードと合わない [要再検証]。

  元ソース: [`exeSpinAir` の Fall 遷移 L9741–L9747](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L9741-L9747) / [`isEnableCancelAir` L9182–L9213](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L9182-L9213) / [`kill`・`update`・`control` L9007–L9068（空中で state を終える処理が無い）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L9007-L9068) / [LunaKit RE `exeSpinCap.s` L43–L94・L118–L127（cancelAir 分岐と `tryStartCapSpinAirMiss`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/s/exe/exeSpinCap.s#L43-L127) / [LunaKit RE `tryChangeNerveFromAir.s` L40–L50（SpinCap 中はCTを試さない）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/s/exe/tryChangeNerveFromAir.s#L40-L50)

元ソース: [LunaKit RE `exeFall.s`（CT判定が先、L7–L24・L58–L81）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/s/exe/exeFall.s#L7-L81) / [`exeJump.s`（state終了で `setNerveOnGround`、L19–L33。CT判定はL69–L71）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/s/exe/exeJump.s#L19-L71) / [`exeLongJump.s`（L5–L29）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/s/exe/exeLongJump.s#L5-L29) / [`exeSpinCap.s`（L6–L94）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/s/exe/exeSpinCap.s#L6-L94) / [LunaKit RE `states.md` §2.2（各exeの判定順）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/states.md#L67-L78) / [`layout_and_frame.md` §3（exeは前frameの衝突結果を読む）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/layout_and_frame.md#L146-L155) / [`collision.md` §3（立てる坂の角度）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/collision.md#L80-L90) / [`CapThrow.md` §1・§1.1（CT先行入力とImplの条件）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/CapThrow.md#L20-L101)

#### 着地frameのCTの速度処理（`PlayerStateSpinCap::appear`）

[Game code 1.0.0]（Ghidra decompile、`PlayerStateSpinCap::appear`、`al::alongVectorNormalH`）SpinCap が地上 / 空中のどちらで始まるかと、FTの速度は `appear` で決まる。

```cpp
bool ground = trigger.isOn(EActionTrigger 33)                 // 水面走り中の再投げ（exeSpinCap が立てる）
           || (isOnGround && !trigger.isOn(EActionTrigger 2)); // exeFall: 着地で走れる角度の床なら1、それ以外2
if (ground) {
    if (trigger.isOn(EActionTrigger 1))                       // Fall の着地frameのCT（= FT）
        velocity = alongVectorNormalH(velocity, 上, 地面法線);
    → SpinGround（地上CT）
} else → SpinAir（空中CT、§5.4）
```

`alongVectorNormalH(v, up, n)` は「v の**水平成分だけ**を取り出し（縦の落下速度は捨てる）、それを `up × n`（斜面の等高線方向）を軸に斜面の傾き θ だけ回して斜面の面内へ倒す」関数で、**長さ（＝着地直前の水平速度）は保つ**。平らな床では単に縦成分を捨てる。

| 着地面と速度の向き | FT直後の velocity | 水平成分 |
|---|---|---|
| 平らな床 | 水平速度そのまま | **35 → 35** |
| 傾きθの斜面を真っすぐ上る / 下る向き | 長さ35のまま斜面に沿う | **35·cos θ**（30°で 30.31）。上りと下りで同じ |
| 傾きθの斜面を等高線方向（横切る向き） | 変化なし | 35 |
| 等高線から45°の向き、θ = 30° | 等高線成分24.75は保ち、勾配成分だけ cos θ 倍 | √(24.75² + (24.75·cos30°)²) ≈ **32.74** |

- Xiivler 2025-06-02 の「平らなら35のまま、30°の斜面なら 35·cos30° = 30.31、下りも同じだけ悪い」は、斜面を上下方向に横切る向きの値として完全に一致する。斜面での損は「勾配方向の成分だけが cos θ 倍」なので、**斜面を斜め・横に横切るFTほど損が小さい**。
- `appear` に速度の上限は無い（着地前の水平速度がそのまま入る）。その後の最初の15 frameは地上CTの処理（§9）に入る。
- **急斜面（走れない角度）への着地frameのCTは、`exeFall` が trigger 2 を立てるので、接地していても空中CT（SpinAir）として始まる**。すなわち vY = +6、水平速度 = min(h, 7)、各軸cap 7（§5.4）。急斜面FTで「すべり落ちずにCTになる」（wyatt_theg0at / Parxio 2026-06-17）は、坂すべりより先に空中CTの上昇速度 +6 が入るためと説明できる。ただし「地上CTになる」という表現とは異なり、水平速度は7に切られる [Game code 1.0.0。急斜面FTの速度の実測は無い [要再検証]]。
- `EActionTrigger` 1 / 2 の意味: 1 = 「Fallの着地frameに走れる角度の床でCTした（FT）」、2 = 「それ以外（空中、または急斜面）」。読むのは SpinCap の `appear` だけ（今回読んだ範囲）。

元ソース: [`appear` L8929–L9006](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L8929-L9006) / [`al::alongVectorNormalH` L11588–L11679](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L11588-L11679) / [LunaKit RE `exeFall.s` L7–L24・L71–L72（trigger 1 / 2）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/s/exe/exeFall.s#L7-L72)

#### 数値・速度

| 状況 | 結果 | 根拠 |
|---|---|---|
| 平らな地面でFT | 着地前の水平速度をそのまま保つ（例: 35 u/fr → 35） | [Discord観測 Xiivler 2025-06-02]（下の斜面の式から読める値） |
| 傾き θ の斜面でFT | 「これから走る方向の速度だけが残る」。35 u/fr で30°の斜面なら **35·cos30° = 30.31 u/fr** | [Discord観測 Xiivler 2025-06-02]。RE裏付け: 一致（`alongVectorNormalH` で長さを保って斜面へ倒す → 水平は cos θ、上の「着地frameのCTの速度処理」） |
| 下り斜面でFT | 上り斜面と**同じだけ悪い** | [Discord観測 Xiivler 2025-06-02] |
| 柵（斜めの面）でFTしてから平らな橋へ着地 | 速度を保てない。斜面に着地するときもFTと同じ形で速度を失う | [Discord観測 wallonice / Xiivler 2025-06-02] |
| FT後の地上CT中 | Grounded CTの規則がそのまま効く: 最初15fは**Facing方向成分に5%/fr decay**、以後 **-0.1167 u/fr²**（§9.2）。そのため速度方向から横（約90°）へ投げて保持する。FTを続けると進路はジグザグになる | [Movement Data]（§9.2）＋[Discord観測 Xiivler 2025-06-02]「zigzagging」／コード: 15f = `SpinBrakeFrame`、0.95 = `SpinBrakeRate`（§9、[Game code 1.0.0]）。0.95が掛かる成分はFacing成分だけ（§9.0.1） |
| 着地前の速度の上限の目安 | 地上のRollは約35 u/fr で（緩く）capされ、Rollから落ちて空中になると30でcapされる。空中のcrouch roll（Rollのまま空中にいる場合）はcapされない | [Discord観測 Xiivler 2024-08-26] |
| 受け付けframe | 1f（接地した移動の次のframe） | [Game code推定] |

#### 効果・用途

- **RC → 空中 → FT**: RCで得た速度を着地後も保つ。どのRCを選ぶかは「最も遠くへ行けるRC」ではなく「FT時点で速度が多く残るRC」がよい場合がある [Discord観測 Xiivler 2024-07-18]。
- **RCV → FT**: Cap Kingdom KFR（Koopa Freerunning）の開始でRCV後のFTを試したところ速度の残りが悪く、原因が斜面（柵・橋）でのFTだった。「FTはなるべく平らな地面で」 [Discord観測 Xiivler 2025-06-02]。
- **Double framethrow**: FTの後、**次のCTをできるだけ早く**投げて、地上CTの速度保持をさらに延ばす（代わりに2回ジグザグする）。Bowser's KFRでは「ほぼ速い（約2f負け、うろ覚え）」だった [Discord観測 Xiivler 2025-01-22, 2025-06-02]。2投目を早く投げるためにCappyを早く戻す案として、DT（Downthrowの後はしばらく再投げできないので不可。理由は §8.0：Cappyが戻るまで投げられない）、UT、MCCTを早くhomingする、「MCCTを右へhoming → 次に左へMCCT」が挙がり、Xiivlerは最後の案が最善だろうとしたが速さは未検証 [Discord仮説 Intral / Xiivler 2025-06-02]。

  [Game code 1.0.0]（Ghidra decompile、`isEnableCancelGround` / `isEnableReThrowCap` / `exeSpinGround`）地上CTの中からの2投目:

  ```cpp
  isEnableCancelGround = (nerve == SpinGround && !Cappyが手元で回転中);   // 1投目の発射stepから
  isEnableReThrowCap   = isEnableCancelGround && step >= 20;             // 2Pの Separate は接地角の条件付き
  // exeSpinCap: isEnableCancelGround → isEnableReThrowCap && CT判定 → SpinCap をやり直す
  ```

  - 地上CT state の中での再投げは **1投目の step 20（入力frameから F+21）以降**。それより前でも、アニメが終わって state が終われば Run / Wait に戻り、そこから普通にCTできる。
  - どちらの経路でも、CT判定（`tryActionCapSpinAttackImpl`）は Cappy が投げられる状態（戻っている）を要求するので、実際の最短は「step 20 / アニメ終了」と「Cappyが戻る時刻」の遅い方。
  - 地上CT中の Jump などの地上遷移は `isEnableCancelGround`、つまり発射stepから（§8.2「Jump/GP」列と一致）。

  元ソース: [`isEnableCancelGround` L9234–L9260](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L9234-L9260) / [`isEnableReThrowCap` L9296–L9337](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L9296-L9337) / [`exeSpinGround` のstate終了 L9413–L9420](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L9413-L9420)
- **RCV・FTを続けるときの投げる向き**: 地上CTの最初15frameの減衰はFacing方向の速度成分に掛かる（§9.2 [Movement Data]、15frame・×0.95は [Game code 1.0.0]、Facing成分だけ（§9.0.1））ので、速度の向きからほぼ90°に投げれば左右どちらでも損はほぼ同じ。続けて投げるときは、前回と**逆側**へ投げると進路の横ずれが打ち消される（RCVを右へ投げた後のFTは左へ）。[Discord観測 Intral / Xiivler 2025-06-02]「MCCTを右にhomeしてから次は左にMCCT」→ Xiivler「それが一番だと思う（速さは未確認）」。ジグザグの回数が増えると不利になり得る（Xiivler「two zigzags is worse than 1, possibly」）。FTになるのは、RCV（地上CT）のstateが空中で終わって通常のFallになった後の着地だけで、RCJの着地や空中CT後の着地はFTにならない（上の「ゲームコード」）。
- **急斜面（立てない坂）でのFT**: 急斜面に当たったframeにFTすると、すべり落ちずに地上CTになる（コードでは空中CTとして始まり、水平速度は7に切られる。上の [Game code 1.0.0]）。BTT（Best Theoretical Time）でBoundbowlのエリアへ入るのに使われている既知のtech [Discord観測 wyatt_theg0at / Parxio 2026-06-17]。急斜面の縁にちょうど当たったframeに投げたら、**すべらずにCB refreshが起きた**というRTAでの記憶もある（2024年頃、動画なし）[Discord観測 Bela 2026-06-17][要再検証]。
- **FTの後のJump**: 急斜面FTの後にJumpできれば（RCB・DT・TTRCBにつなげれば）速いかもしれない、という案がある。未検証 [Discord仮説 Parxio / Intral / PlacidMink 2026-06-17]。
- **Metro**: 「FTまでCappyを使わない」ルート案 [Discord観測 Parxio 2025-05-28]、「FTすればToadにほぼ即座に話しかけられる」 [Discord観測 PlacidMink 2026-07-17]。
- **FT後のRoll**: 坂やFTで余分な速度を持っているときは、Rollのタイミングの良し悪しが時間に影響する（そうでなければほとんど差が無い） [Discord観測 Xiivler 2025-04-05]。

#### 関連技との関係

| 技 | 関係 |
|---|---|
| Grounded CT（§9） | FTは「開始frameが着地frameと同じGrounded CT」。redirect規則・15fの5% decayは同じ（FTも地上SpinCapの同じ処理を通る、§9.0.1 [Game code 1.0.0]）。 |
| RC（§12.1） | RC = Roll → Grounded CT、FT = Fall着地 → Grounded CT。どちらも高い速度を地上CTへ入れる入口。RC後の空中CTが終わって落下 → 着地でFT、という組み合わせが多い。[要再検証]（空中CT後の落下は SpinCap 内の Fall で、着地frameのCTは通らない。§8.12「ゲームコード」） |
| RCJ（§9.3、§12.4） | FT直後のJumpがRCJと同じく元の速度方向を保つかは未検証。 |
| First Grounded Frame（§3.8） | FTは着地処理のframeそのものを使う。Fallの着地frameではCT判定が `setNerveOnGround`（先行入力Jumpを含む）より先。 |
| CB refresh（§10.3.1） | 急斜面FTでCB refreshが起きたという観測がある（上）。理由は[未RE]。 → SpinCapは接地中・床60°以下で refresh（下の「未解明」の追記、[Game code 1.0.0]） |

#### 未解明

- Wiki・Discordに明示の定義・名前の由来が無い。本節の定義は使われ方とコードの判定順からの推定 [推定]。
- 地上SpinCapが着地frameの速度をどう扱うかは解決している（斜面の cos θ と上限なしは「着地frameのCTの速度処理」。15f decay は §9で、0.95が掛かる成分はFacing成分だけ、§9.0.1）。
- 着地frameにCTしなかった場合（Fall → Run / Wait）に失う速度 [Game code 1.0.0]（判定順と既出の式）: 着地で Run に入る場合、Run の `appear` は FT と同じく「縦を捨て、水平の速さの大きさを保って地面の面へ倒す」（§15.2）ので、**着地の時点では速さを失わない**。次のframeの `exeRun` は Run の処理（`updateNerveState`）を先に実行してからCTを判定する（Ghidra decompile）ので、**FT と「1 frame遅れのCT」の差は Run の1 frame分**だけになる: stickを前側に入れていて14超なら `14/120 ≈ 0.117`（§3.1.1）、Facing から95°以上の入力なら Brake の 1.4。その後の地上CTの処理（15 frameの ×0.95、§9.0.1）はどちらも同じ。stickを入れずに着地して Wait になる場合は、接地したままのWaitが前frameに床へ向かう速度を持つと `reboundVelocityFromCollision`（係数0）で速度全体を0にする（§2.6・§3.7 の追記）。何frame目に0になるかの確認は [未RE]。FT の利点が Discord の観測ほど大きく見える理由（斜面・タイミングの取りやすさ等）は、この差だけでは説明できず [要再検証]。
  元ソース: [LunaKit Ghidra 1.0.0（`exeRun`: Run の処理の後にCT判定）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L33855-L34140)

- `exeFall` がPlayerTriggerに入れる1 / 2（走れる角度の床か）は、`appear` が地上 / 空中CTの選択と `alongVectorNormalH` に使う（急斜面は空中CT）。急斜面FTの実測は [要再検証]。
- Double FTの2投目の最短frameは、Mario 側の条件（`PlayerStateSpinCap::isEnableReThrowCap` / `isEnableCancelGround`、step 20 / アニメ終了、「効果・用途」）と Cappy が戻る時刻で決まる。戻る時刻は距離と位置で変わり、固定の表は無い（飛行の各段階の長さは§8.1・§8.2、キャッチできる状態は§8.11）。
- 急斜面FTでのCB refresh（Bela）の再現と理由 [要再検証][未RE]。

  CB refreshの条件 [Game code 1.0.0]（Ghidra decompile、`PlayerActorHakoniwa::exeSpinCap`、`PlayerStateSpinCap::appear` / `control`）: SpinCap 中の Mario は、毎frame（SpinCap の処理の後）`clearLandLimitStandAngle` を呼ぶ。ただし**空中CTとして始まった SpinCap は、一度接地する（`control` が `rs::isOnGround` を見る）まで呼ばない**。`clearLandLimitStandAngle` は「接地・velocityが面へ向いている・床の傾き60°以下」のときだけ CB flag を戻す（§10.3.1）。したがって:
  - 急斜面FT（走れない角度への着地で空中CTになる、上）では、そのあと接地したframeの**接地面の法線が60°以下なら** refresh される。急斜面そのもの（60°超）では refresh されない。
  - Bela の「急斜面の縁に当たったframeに投げたら refresh」は、縁で当たった面の法線が60°以下（縁の上の面や、角で丸まった法線）だった場合に説明できる [Game code推定: その場所の地形は未確認]。
  - 走れる角度の床へのFT（地上CT）は、`appear` の時点から毎frame呼ぶので、60°以下の床なら着地のframeから refresh される。

  元ソース: [LunaKit Ghidra 1.0.0（`exeSpinCap` の `clearLandLimitStandAngle`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L34341-L34370) / [LunaKit Ghidra 1.0.0（`appear` が空中CTで flag を立てる）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L8929-L9006) / [LunaKit Ghidra 1.0.0（`control` が接地で flag を戻す）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L9052-L9068)

- FT直後のJumpの方向・速度 [未検証]。
- 空中CTの後の落下中・着地frameのCTがゲーム内でもFTにならない（空振り / 次frameの普通の地上CTになる）ことの実機確認 [要再検証]（「ゲームコード」の空中CTの後）。

元ソース（Discord）: smo-research（Xiivler・PlacidMink 2024-08-26、Xiivler・wallonice・Intral 2025-06-02、wyatt_theg0at・Parxio・Bela・Intral・PlacidMink 2026-06-17）／ strategy-routing（Xiivler 2024-07-18、Xiivler 2025-01-22、Parxio 2025-05-28、PlacidMink 2026-07-17）／ smo-related-help（Xiivler 2025-04-05）。

## 9. Grounded Cap Throw / Cap Throw Redirect

着地したframeのCT（Framethrow、FT）は §8.12。

[Wiki] <https://smo.wiki/Grounded_cap_throw>

[Game code 1.0.0] 通常床ではstep 0〜14の慣性移動とstep 15以降の地上移動で処理が変わる。投げ方向とredirectの計算は§9.0.1。

[Game code 1.0.0]（Ghidra decompile、`PlayerStateSpinCap::updateSpinGroundNerve` / `exeSpinGround`）地上CT（SpinGround nerve）の毎frameは次のとおり（通常の床。氷は§9.4）。

```cpp
if (step == 0) {
    throwDir = (投げ方向を計算);                        // §9.0.1
    Facing を throwDir へ即座に向ける;                   // slerpUpFront(rate 1.0)
}
if (step < SpinBrakeFrame /*15*/ && !強制Run && !水面走り) {
    rs::moveInertiaTurn(..., normalize(stick),
        SpinBrakeRate 0.95, SpinRoundLimitDegree 5, GravityMove 7, GravityAir 1.5, FallSpeedMax 35);
    Facing を moveInertiaTurn が返す回転で回す（補間 SlerpQuatRate 0.15）;
} else {
    if (step == 15) GroundMoveControl.setup(NormalMaxSpeed 14, NormalMinSpeed 3, NormalAccelFrame 40,
                                            StickOnBrakeFrame 120, NormalBrakeFrame 10, GravityMove 7, ...);
    GroundMoveControl.update();                         // 走行と同じ地上移動
}
// exeSpinGround: アニメ終了かつCappyが手を離れていれば state を終える → setNerveOnGround
```

- Movement Data の「最初 **15f**」は `SpinBrakeFrame` 15（step 0〜14）、「**5%/fr**」は `moveInertiaTurn` に渡す `SpinBrakeRate` 0.95 と一致する。
- 「以後 **−0.1167 u/fr²**」は、step 15 から通常の地上移動（Run と同じ `PlayerActionGroundMoveControl`）に切り替わり、14超の速度が `NormalMaxSpeed` 14 ÷ `StickOnBrakeFrame` 120 = 0.11667 ずつ落ちるため、と読める（§3.4 の Run の 7/60 と同じ）[Game code推定: GroundMoveControl の中身は run グループ]。
- 最初の15 frameは stick の**向きだけ**（正規化した入力）が `moveInertiaTurn` に渡る。

元ソース: [`updateSpinGroundNerve` L9423–L9638（15f の分岐 L9522–L9575、GroundMoveControl の setup L9586–L9619）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L9522-L9619) / [`exeSpinGround` L9357–L9422](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L9357-L9422)

#### 9.0.1 最初の15 frameの速度処理と投げ方向（1.0.0 code）

[Game code 1.0.0]（Ghidra decompile、`rs::moveInertiaTurn`、SpinCap の投げ方向を決める無名関数、`PlayerInput::calcCapThrowInput`、master `PlayerActionVelocityControl`（Matching）・`PlayerActionFunction::isOppositeDir`（Matching））

地上CTの step 0〜14 は毎frame次の処理になる（値は PlayerConst 既定値。`PlayerStateSpinCap::updateSpinGroundNerve` が `SpinBrakeRate` 0.95・`SpinRoundLimitDegree` 5・`GravityMove` 7・`GravityAir` 1.5・`FallSpeedMax` 35 を渡す）。

```cpp
// rs::moveInertiaTurn(..., stickDir = normalize(移動入力), 0.95, 5°, 7, 1.5, 35)
if (接地) {
    分解: velocity = 前（Facingを接地面へ倒した向き）成分 + 横成分 + 面の法線成分;   // PlayerActionVelocityControl
    前成分 *= 0.95;                          // calcFrontBrake: Facing方向の成分だけ
    法線成分 += 下向き × 7;                   // 地面へ押し付け（GravityMove）
} else {
    重力 1.5（GravityAir）、落下上限 35;     // 0.95 は掛からない
}
h = velocity の面内成分;  |h| を保存;
if (stickDir を面へ投影した向き d が0でない && !isOppositeDir(d, normalize(h)))   // dot(d, normalize(h)) > -0.087156f
    h の向きを d へ最大 5°（SpinRoundLimitDegree）回す;                          // makeQuatRotationLimit
velocity = |h| × 回した向き + 法線成分;     // 速さは変えない
呼び出し側: Facing の目標 = 今のFacing を同じ回転で回したもの;  slerpUpFront(率 SlerpQuatRate 0.15)
```

- **0.95 は Facing 方向の成分だけに掛かる**（横成分は減らない）。RE裏付け: 一致（Movement Data の「Facing方向成分に5%/fr decay」）。差異（Wikiの書き方と）: Wikiは全体の速さの5%として書く。速度が Facing と90°なら、前成分がほぼ0なので減衰もほぼ0になる（RCV の原理、§9.2）。VCの「減衰なし」の計算は、Facingが速度に直交しているとき（横成分）だけ正しい（§23.8）。
- **redirect**: 面に投影したstick方向と減衰後の面内速度方向の内積が `−0.087156f` より大きいとき（境界は約95°）、速度の向きをstick側へ最大5°/frame回す。回転では速さを保つ。内積が閾値以下、またはstickがneutralなら回らない。stickの強さは関係なく、向きだけを使う。15frameで最大75°。元ソース: [isOppositeDir の境界](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/OdysseyDecomp/src/Player/PlayerActionFunction.cpp#L43-L45)
- Facing も同じ角度だけ回る目標へ、率0.15で近づく [Game code推定: `slerpUpFront` の率の意味]。前成分の0.95減衰は速度の向きを Facing から離す方向に働く。Xiivlerの「hook前の各frameで左へ回せる」（§12.3）は、この最大5°/frameの回転と一致する。
- 空中（接地していないframe）では前成分の0.95は掛からず、重力1.5（`GravityAir`）・落下上限35で落ちる（向きの回転は同じ）。

**投げ方向**（SpinCap の step 0、地上・空中とも同じ関数）:

```cpp
dir = PlayerInput::calcCapThrowInput(接地面の上);   // = 移動入力と同じカメラ基準の3D入力（長さは使わない）
if (action trigger 0 が立っている) {                  // 壁すべり中のCTで立つ [Game code推定: trigger名]
    back = Facing の逆向き（接地面へ倒す）;
    if (0 < dir·back < cos15°) dir = dir から back 成分を除いたもの;   // 斜め後ろ → 真横へ
}
if (dir が0) dir = Facing（接地面へ倒す）;            // stick ニュートラルは今の向き
Facing を dir へ即座に向ける;
```

- 地上CTの投げ方向は **stick の向き（カメラ基準）**、ニュートラルなら今の Facing。stick の長さは関係しない。
- 壁すべり（WallAir）からのCTだけ、壁から斜め後ろ（真後ろから15°〜90°）に倒した stick は真横に直される [Game code推定: `exeWallAir` が CT のときに `PlayerTrigger::set(…, 0)` を呼ぶことから]。

元ソース: [bulk `rs::moveInertiaTurn`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L107128-L107246) / [master PlayerActionVelocityControl.cpp L10–37（Facing成分への分解と `calcFrontBrake`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerActionVelocityControl.cpp#L10-L37) / [master PlayerActionFunction.cpp L43–45（`isOppositeDir`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerActionFunction.cpp#L43-L45) / [master MathUtil.cpp L1397–1411（`makeQuatRotationLimit`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Math/MathUtil.cpp#L1397-L1411) / [bulk 投げ方向の無名関数](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L78455-L78515) / [bulk `calcCapThrowInput`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L53688-L53704) / [bulk `exeWallAir`（CTで trigger 0）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L34958-L35073) / [re100_all.c `updateSpinGroundNerve` L9522–L9587（呼び出しとFacingの回転）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L9522-L9587)

### 9.1 RCだけの性質ではない

Grounded Cap ThrowはMarioのmomentumをredirectできる。Roll Cancelは「RollからGrounded CTへ遷移する方法」であり、redirect ruleそのものは通常Grounded CTと同じ。

通常surfaceでは、velocityに対してroughly **80〜130°**離れたCT方向でmomentumを大きくredirectしつつ保持できる範囲がある。[要再検証: コードでは、stickと速度の角度が約95°を超えると向きは回らない（§9.0.1）。範囲の上側がどのstick入力での値かは不明]

### 9.2 最初15fの5% decay

[Movement Data]

Groundedから始まる全Cap Throw（RC含む）は:

- 最初 **15f**: Marioの**Facing方向成分**に **5%/fr decay**。
- 以後、throw animationの残り: **-0.1167 u/fr²**。

これがRCV理解の核心。velocityとFacingをほぼ90°にすると、5% decayが「Marioがほとんどvelocityを持っていない軸」にかかり、total momentumを保ちやすい。

RE裏付け: 一致（15f = `SpinBrakeFrame` 15、5% = `SpinBrakeRate` 0.95、−0.1167 = 14/120 [推定]）。Facing成分だけ（[Game code 1.0.0]、§9.0.1）。§9冒頭の [Game code 1.0.0]。

### 9.3 RCJ原理

Grounded CT直後にJumpすると、CTで変えたFacingに対してではなく、**元のmomentum方向を保ったままairborne actionへ入る**性質を利用できる。RCJはこの応用。

Motion CTは同じredirect ruleを使う。現行Wikiでは**motion throw後のRCJはstandard throwより5f早くJump可能**と整理されている。

RE裏付け: 一致（motion throw後のRCJが5f早い = 投げフレーム 12 − 7）。— 元ソース: [LunaKit RE `re-batch/player-input/CapThrow.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/CapThrow.md) §2.3

### 9.4 Ice

Iceではredirect規則が異なる。backward / near-backwardを除いて入力方向へより直接redirectしやすく、angled Grounded CT後のJumpもredirect後方向を持つ。このため通常groundと同じRCJ setupをそのまま使わない。

[Game code 1.0.0]（Ghidra decompile、`PlayerStateSpinCap::updateSpinGroundNerve`）氷（`isOnGroundSkateCode`）の上では、地上CTの最初のframe（step 0）に速度を投げ方向へ**一度に**向け直し、最初15fの `moveInertiaTurn` は使わず step 0 から通常の地上移動（氷の `GroundMoveControl`）になる。

```cpp
s = |地面に沿った速度|;  d = dot(throwDir, 地面に沿った速度);   // d = s·cos α（α = 速度と投げ方向の角）
if (d >= 0)            speed = s;          // α ≤ 90°: 全部を投げ方向へ
else if (-d <= s - (-d)) speed = s + d;    // 90° < α ≤ 120°: s(1 + cos α) を投げ方向へ
else                   speed = d;          // α > 120°: 後ろ向き s·cos α（負）のまま、投げ方向の逆へ進む
velocity = speed * throwDir;               // 地面法線方向の成分は捨てる
```

| 速度と投げ方向の角 α | CT後の速度 |
|---|---|
| 0〜90° | 速さ s を**そのまま**投げ方向へ |
| 90〜120° | s(1 + cos α)（120°で s/2）を投げ方向へ |
| 120〜180° | \|s·cos α\|（180°で s）で**投げ方向と逆**へ |

上の Wiki の「backward / near-backward を除いて入力方向へより直接 redirect」と一致し、境目が **120°** であることが追加。角度が15°以内か速さが3.5（`NormalMaxSpeed` × 0.25）未満かで出す効果（hit reaction）だけが変わる。

RE裏付け: 一致（Wiki「backward / near-backward を除いて直接redirect」。境目120°）。元ソース: [`updateSpinGroundNerve` の氷の分岐 L9465–L9521](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L9465-L9521)

---

## 10. Cap Bounce

[Wiki] <https://smo.wiki/Cap_bounce>

Cap Bounceの判定（Cappy側のsensor・踏み判定・cone）は §10.2.1 [Game code 1.0.0]、CB後の初速の値は Appendix B-2 を参照。

### 10.1 基本requirements / fully extended

[Wiki] <https://smo.wiki/Cap_bounce>

- midairでCappyへ接触し、**X/Yをhold**しているとCB。holdしていなければCappyがreturnする。
- Cappyは原則**fully extended**である必要があり、視覚的にCappyが大きくなる。
- wallへperpendicularから30°以内で当てると早期stopし、通常より早くbounce可能になる。
- DiveからのCap Bounceの初速は、水平が**ちょうど16**（向きは直前の水平速度のまま）、縦が21（22から最初のframeの重力1を引いた値）。直前の水平速度が 20.00001 でも 19.999998 でも16.0になるので、×0.8ではなく16への置き直し [実行log 1.3.0、失われた国のTree Tripleの2回]。根拠: [tools/smo_physics の照合](tools/smo_physics/README.md#滝の国の雲と-tree-triple-の照合)。

### 10.2 Exact hit-sensor geometry

[Wiki]

Marioがuprightな通常caseではCB判定に`Foot / Body / Head`の3 sphere sensorを使う。

| Sensor | radius | Mario feetからのcenter高さ |
|---|---:|---:|
| Foot | 40u | 40u |
| Body | 50u | 75u |
| Head | 40u | 110u |

Cappy側`Catch` centerはCappy originから **+20u**。

→ RE裏付け: 差異（名前）[Game code 1.0.0]: コードで Cappy の原点から上へ 20u にあるのは **`Trample`**（踏みつけを受ける sensor、半径300）の中心。`Catch` は半径100・中心は Cappy の原点（§10.2.1 の追記）。上の Mario の `Foot` / `Body` / `Head` の半径・高さは、romfs の `ObjectData/PlayerActorHakoniwa.szs` の `InitSensor.byml` と一致する [romfs 1.3.0]。

CB成立は次のいずれか。

1. `Body`または`Head`が、Cappy origin中心 **radius 100u sphere**とintersection。
2. `Foot` centerが`Catch` centerより上へ **<=70u**、かつ`Catch -> Foot` elevation angleが **>=20°**。

**GP Cap BounceはFoot/Catch conditionを満たす必要がある**。Body/Head条件で当たるとnormal CBになり、高さが低くなる。

> 2026-04 Discord debug forkで出た`Body <150 / Head <140`等のrough diagnosticは、このWiki geometryより優先しない。literal branchかderived diagnosticか未確認なのでhistorical/debug note扱い。
>
> → [Game code 1.0.0]（§10.2.1 の追記）: `Body <150 / Head <140` は、Cappy の `Catch`（半径100）と Body（50）/ Head（40）の半径の和と一致する。

#### 10.2.1 Cap Bounceの判定（1.0.0 code）

[Game code 1.0.0]（Ghidra decompile、`PlayerActorHakoniwa::attackSensor`、`rs::isEnableSendTrampleMsg`、`HackCap::receiveMsg` / `isEnableCapTouchJumpInput`、`HackCapStateThrowStay::isHomingPlayerJump` / `isEnableKeepStayTouchJump`、`PlayerStateSpinCap::isSpinAttackAir`）

CBは Mario の sensor が Cappy の sensor に触れたとき、Mario 側が message を送り、Cappy 側が受け付けたら成立する。経路は3つ。

| 経路 | Marioのsensor → Cappyのsensor | Mario側の条件 | message |
|---|---|---|---|
| 踏みつけ（通常CB） | **Foot** → `Trample` | 足が Cappy の sensor より上で、**仰角 > 20°**（2つのsensorの中心を結ぶ向きと上向きの内積 > 0.34202015 ≈ sin20°、`rs::isEnableSendTrampleMsg`）。GP攻撃中でない | `CapTrample` |
| GP CB | Foot → `Trample` | 上と同じ仰角条件 + GP攻撃が有効（`isEnableHipDropAttack` 等）。→ GP攻撃が有効なのは **HipDrop の `Fall` nerve の間だけ**で、GP の `Start`（空中停止）中は上の行の通常の踏みつけ `CapTrample` になる（§7.5.1・§10.4 の追記） | `CapHipDrop` |
| 体・頭（通常CB） | **Body / Head** → `Catch` | 接地していない（一部stateは除外） | `CapTouchJump` |

**空中CTの step 0〜22 は踏みつけ・体/頭の両方の経路でCBを送らない**（Mario が `SpinCap` で `isSpinAttackAir` = 空中CTの nerve かつ step ≤ 22）。GP CB の経路はこの条件を見ない（§10.4 偽シラネ）。

Cappy 側の受け付け（1P）:

| 条件 | 踏みつけ / GP（`Trample` sensor） | 体・頭（`Catch` sensor） |
|---|---|---|
| Cappy の nerve | `ThrowStay`（または capture 対象へ `LockOn` 中で特定の対象） | `ThrowStay` |
| Y/X hold | 必要（`isHoldSpinCap`） | 必要 |
| CB ability（`PlayerCapActionHistory` のflag、§10.3.1） | 立っていること（`ThrowStay` のとき） | 立っていること |
| stay rolling 攻撃の後のcounter | — | 残っていないこと |
| WJ のflag（`PlayerWallActionHistory::mIsJumpStored`） | 立っていないこと | 立っていないこと |
| 位置 | Cappy の sensor から足の sensor まで**上下 ≤ 70u、水平 ≤ 200u**（`LockOn` 中は 150u） | — |

- Cappy が読む CB ability と WJ のflagは、Mario の `PlayerCapActionHistory` / `PlayerWallActionHistory` と同じものを指していると読める [Game code推定: Mario側がCB成立時に倒すflagと同じ位置を読むことから]。
- RE裏付け: 一致（上下70u）、差異（仰角の境界とsensor名）。Wikiでは仰角 ≥ 20°。Mario側は `Trample` 中心から `Foot` 中心へ向かう単位ベクトルと重力の逆向きの内積が **0.34202015 を超える**ことを要求し、閾値と等しければ通らない。Cappy側は通常の `ThrowStay` で水平200u以内も要求する。
- Wiki の「Body / Head が radius 100u の sphere と交差」は、Body / Head と `Catch` の接触に対応する。

  [romfs 1.3.0（Mario） / Game code 1.0.0（Cappy）]: Mario の sensor は `ObjectData/PlayerActorHakoniwa.szs` の `InitSensor.byml` にある。値は下の表のとおりで、`Foot` / `Body` / `Head` は§10.2 の Wiki の表と一致する。Cappy の sensor は romfs に無く（`MarioCap.szs`・`MarioCapCommonInfo.szs` に `InitSensor.byml` が無い）、コードで作られる（`PlayerFunction::initCapModelActor` → 無名関数 `0x4462cc` の `al::addHitSensor`）。**`Catch` は半径100・中心は Cappy の原点**、**`Trample` は半径300・中心は原点から上へ20**。

  Mario（romfs 1.3.0、`InitSensor.byml`。中心は Mario の足元から上方向への高さ。Z は前方向）

  | sensor | type | 半径 | 中心 |
  |---|---|---:|---|
  | `Foot` | PlayerFoot | 40 | Y 40 |
  | `Body` | Player | 50 | Y 75 |
  | `Head` | Player | 40 | Y 110 |
  | `SquatFoot` / `SquatBody` / `SquatHead` | PlayerFoot / Player / Player | 30 / 40 / 30 | Y 30 / 40 / 50 |
  | `WallGrabFoot` / `Body` / `Head` | | 30 / 50 / 40 | (Y −110, Z −15) / (Y −70, Z −20) / (Y −10, Z −40) |
  | `PoleClimbFoot` / `Body` / `Head` | | 30 / 50 / 40 | (Y −30, Z −40) / (Y −10, Z −40) / (Y 45, Z −40) |
  | `SpinAttack` / `Carry` | PlayerAttack | 130 | Y 100 |
  | `HipDropKnockDown` | PlayerAttack | **150** | 原点（足元） |
  | `Eye` | PlayerEye | 800 | Y 80 |
  | 2D用（`2DFoot` 35/Y35、`2DBody` 60/Y60、`2DHead` 60/Y140、`2DSquat*` 30/55/55） | | | |

  Cappy（Game code 1.0.0、`0x4462cc`。中心は Cappy の原点から Cappy の姿勢の上方向へ）

  | sensor | type | 半径 | 中心 |
  |---|---|---:|---|
  | `Catch` | MapObj | **100** | 原点 |
  | `Trample` | MapObj | **300** | **上 20** |
  | `Attack` / `SpiralTail1`〜`5` | PlayerDecoration | 100 | 上 20 |
  | `Eye` | Eye | 500 | 原点 |
  | `Push` | MapObjSimple | 60 | 原点 |

  | Wiki の記述 | コード上の対応 | RE裏付け |
  |---|---|---|
  | 「Body / Head が Cappy の原点中心の半径100u の球と交差」 | `Catch`（半径100、中心 = 原点）と Body / Head の接触（`CapTouchJump`） | 一致。ただし sensor の接触は「中心間の距離 < 半径の和」（§2.5）なので、Body（50）なら Cappy の原点から Body の中心まで150未満、Head（40）なら140未満。Wiki の「100u の球と交差」は Body/Head の球が Catch の球と重なる、の意味として一致する |
  | 「`Catch` center は Cappy origin から +20u」 | +20u にあるのは **`Trample`**（踏みつけを受ける sensor、半径300）。`Catch` は原点 | 差異（名前）: Wiki が `Catch` と呼ぶ +20u の点は、コードでは `Trample` の中心 |
  | 「Foot center が Catch center より上へ ≤ 70u、仰角 ≥ 20°」 | Foot と `Trample`（+20u）の中心で測る。上下 ≤ 70u・水平 ≤ 200u は Cappy 側、仰角 > 20° は Mario 側 | 上下は一致。仰角は内積の閾値と等しい場合に差異 |

  `Trample` の半径300 は Foot（40）と合わせて340 で、Cappy 側の条件（上下 ≤ 70u・水平 ≤ 200u、中心間は最大 √(200²+70²) ≈ 212u）より常に広い。したがって**踏みつけの CB の範囲は sensor の大きさではなく、Cappy 側の上下70u・水平200u と Mario 側の仰角20° で決まる** [Game code推定: 球の重なりが常に成り立つことからの帰結]。Cappy の sensor の中心が「姿勢の上方向」へ +20 なのは、`addHitSensor` の offset が actor の姿勢で回る前提 [Game code推定]。
  元ソース: romfs（1.3.0）`ObjectData/PlayerActorHakoniwa.szs` の `InitSensor.byml` / [LunaKit Ghidra 1.0.0（Cappy の `addHitSensor`、`0x4462cc`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L9928-L9957) / [master HitSensor.h L15–35（sensor type の番号）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Project/HitSensor/HitSensor.h#L15-L35)

- CB ability を消費するのは: 踏みつけ（`CapTrample` / `CapHipDrop`）は常に、体/頭（`CapTouchJump`）は`rs::isOnGroundLessAngle(60°)` が偽のとき（60°ちょうどは角度条件を満たす。速度条件は§10.3.1）。
- CB後の Mario の jump は、Mario側が経路ごとに別の種類を要求して決まる（踏みつけ・体/頭の空中CB、GP CB、接地中、特定の state からの CB で別の値）。初速の値は §4 / Appendix B-2。
- **1Pでは CB の後に Cappy を出したままにできない**: Cappy は `TrampleReturn`（15 step 後に `Return`）になる。出したままの `Trample` になるのは `isEnableKeepStayTouchJump` が真のときで、これは 2P の Cappy 操作中の nerve（ジャンプ・homing）でしか真にならない（§10.3.2）。

元ソース: [bulk `PlayerActorHakoniwa::attackSensor`（Foot / Body・Head の経路、`isSpinAttackAir`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L37600-L37830) / [bulk `rs::isEnableSendTrampleMsg`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L102619-L102659) / [re100_all.c `PlayerStateSpinCap::isSpinAttackAir`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L9214-L9233) / [bulk `HackCap::receiveMsg`（`CapTouchJump` と `CapTrample` / `CapHipDrop` の分岐）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L24650-L24898) / [bulk `isEnableCapTouchJumpInput`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L24917-L24962) / [bulk `HackCapStateThrowStay::isHomingPlayerJump` / `isEnableKeepStayTouchJump`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L26311-L26355) / [master separateVectorHV（MathUtil.cpp L621）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Math/MathUtil.cpp#L621-L630)

[実行log 1.3.0] RE裏付け: 一致（Body → Catchの距離と成否）。滝の国のTTで、GP中のF712にBodyとCatchの中心間距離を求めると、左右の斜め投げは130.98 uで成功、Y投げは155.83 uで失敗した。足からの判定に使う仰角はそれぞれ11.14°と14.65°で、どちらも20°を超えない。したがって成功例は150 u未満で触れるBody経由と考えられる。送信したmessageの種類は直接記録していない [要再検証]。

元ソース: [smo-practice-3 RE（1.3.0の空中投げ・Skew・壁際の移動）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/05f0cb277462b368ac5c3d4ca143322bb3185f94/docs/re/kfr_physics_130.md) / [投げ別の位置と速度](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/6dbd9ac815b78089a5c93520cbf91dd65474ff6a/research/kfr-cascade/results/fs-tt.csv)

### 10.3 代表vertical / horizontal

- Normal CB: vY **24**、height **300u**、horizontal forward cap **24**、fully vectored total約**33.94**。
- Dive CB: vY **21**、height **231u**、forward cap **16**、fully vectored total約**22.63**。
- GP CB: vY **33.5**、height **390.5u**、forward cap **14**、fully vectored total約**19.80**。
- 2P CB: vY **25**、height **325u**、initial horizontal cap **24**。Dive中に2P JumpならDive CBになる。

[実行log 1.3.0] RE裏付け: 一致（通常CBのvY 24）。[Game code 1.3.0] 通常CBの初速25と重力1は `TrampleHighJumpPower` と `TrampleHighGravity` の既定値に一致する。最初のFにも重力を引くため、記録は24、23、…となる。GPの停止中から跳ねると直前の水平速度が0なので、体の前向きを基準に0から加速する。右手の斜め投げでは水平の速さがF712〜714に0 → 約0.47 → 約0.94 u/Fとなった。

**CTからGPを選んだFのCap Bounce**　[実行log 1.3.0] 壁で止まったCappyには、**止まったそのFには触れても跳ねず、次のFから**跳ねる。空中CTの途中では跳ねないが、GPへの切り替えが決まったFはもうCTに数えない。そのため、Cappyが先に止まっていれば、GPの入力の次のFにvY 24になり、GPの停止（速度0）を1Fも挟まない（`find2`: F709にGPを選び、F710にvY 24）。同じFに止まった場合は1F遅れ、速度0から始まる。

この早いCap Bounceは、CTの上昇中（vYが正）に起きると水平速度が0.3倍になってから、いつもの空中の加速（前0.5、横0.3）が加わる。スティックが中立なら水平速度は0になる [Game code 1.0.0]。どちらも§4.4の「上昇中の踏みつけ」と同じ規則で、`find2` の値と一致する（RE裏付け: 一致）。逆さで始まったCTでも、GPを選んだ時点で体は直立に戻っている。

GPの次のFにYでDiveを選ぶと、Diveがまだ動いていなくても**Diveからの Cap Bounce**になり、記録の最初のvYは24ではなく21になる（`find778`: F709にGP、F710にDive、F711に跳ねる）。

元ソース: [探索の候補2本の毎F記録](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/2f709816d07effc961896742ccf14c767878fde2/tools/smo_physics/examples/blind/watch.csv)（`find778`・`find2`） / [滝の国の走行記録](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/2f709816d07effc961896742ccf14c767878fde2/research/kfr-cascade/README.md)

元ソース: [smo-practice-3 RE（1.3.0の空中投げ・Skew・壁際の移動）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/05f0cb277462b368ac5c3d4ca143322bb3185f94/docs/re/kfr_physics_130.md) / [投げ別の位置と速度](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/6dbd9ac815b78089a5c93520cbf91dd65474ff6a/research/kfr-cascade/results/fs-tt.csv)

### 10.3.1 Refresh flags

通常CB（およびcapture exit）で失うCB abilityと、WJで失うCB abilityは**別Boolean flag**。

- 通常CB/capture側: landing/ground movement、ledge、pole等でrefresh。buffered immediate Jumpではrefreshされない。Slope Vaultはfirst possible frameを避ければrefresh可能。GPからground接触直前last-frame Diveでもrefresh。
- WJ側flag: landing/ground movement/poleではresetされるが**ledgeではresetされない**。一方、trampoline/taxi/umbrella等のvery bouncy objectでresetされる。

RE裏付け: 一致（別flag）。[Game code 1.0.0] `ThrowStay` でのCBには `PlayerCapActionHistory::mIsCapJumpPossible` が true、かつ `PlayerWallActionHistory::mIsJumpStored` が false であることが必要。ledge grabでは前者だけが戻り、buffered Jumpで着地直後に跳ぶと後者だけが戻る。Cappy側が参照するflagの同定根拠と推定範囲は§10.2.1。— 元ソース: [LunaKit RE `re-batch2/player-physics/layout_and_frame.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/layout_and_frame.md) §1.2 / [LunaKit RE `re-batch2/player-physics/teleport.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/teleport.md) §1・§3

[Game code 1.0.0]（master `PlayerCapActionHistory`（Matching）+ LunaKit RE の `PlayerActorHakoniwa` 逆アセンブル）通常CB・GP CB・capture exitで失う「CB ability」の実体は `PlayerCapActionHistory::mIsCapJumpPossible` という1つのbool。Cappy側は `ThrowStay`（Cappyが止まって回っている状態）で踏まれたとき、このboolが false ならCBを拒否する（§10.2.1）。

**falseにする所（CBを使った扱いになる）**

| 契機 | 条件 |
|---|---|
| Cappyを踏んだ（`CapTrample`）= 通常CB | Cappy側が受理したら無条件 |
| GPでCappyに当たった（`CapHipDrop`）= GP CB | Cappy側が受理したら無条件 |
| Cappyに触れてjump（`CapTouchJump`） | 受理され、かつ **接地・速度・床の傾き（60°以下）のいずれかを満たさない**とき [Game code 1.0.0]（`rs::isOnGroundLessAngle(StandAngleMin 60)`、§2.7） |
| capture解除（`EndHack` stateの最初のframe） | 無条件 |

**trueに戻す所（refresh）**

| 戻す関数 | 戻すframe | 呼ぶstate |
|---|---|---|
| `clearLandLimit`（無条件にrefresh） | stateの**最初のframe** | WallCatch（ledge grab）、PoleClimb、GrabCeil（天井）、Swim、DamageSwim、Rise、Bind、puppet終了 |
| `clearLandLimitStandAngle`（**60°以下の床に接地しているときだけ**refresh） | stateの**最初のframe** | Run、Wait、Squat（Crouch）、Damage、SandSink |
| 同上 | **接地している毎frame** | Rolling、HeadSliding（Dive）、HipDrop（GP）、SpinCap（地上CT。stateの条件付き） → 空中CTで始まったSpinCapは一度接地するまで呼ばない [Game code 1.0.0]（§8.12 の追記） |
| `clearWallAirLimit`（**CB flagは戻さない**。高さ制限だけ解除） | stateの最初のframe | WallAir（wall slide） |

```cpp
void clearLandLimitStandAngle() {
    mIsLimitHeight = false;  _39 = true;
    if (rs::isOnGroundLessAngle(player, collision, StandAngleMin /*60*/))
        mIsCapJumpPossible = true;      // = clearCapJump()
}
```

Jump・Fall・LongJump・Slope（slope slide）の各stateはどれも呼ばない。したがって「接地しただけ」ではrefreshされず、**接地後に上の表のstateへ1frameでも入るか、接地中のRolling / Dive / GP / 地上CTであること**が条件になる。

- **buffered Jump**: 着地frameの遷移（`setNerveOnGround`）は先行入力Jumpを Squat / Run / Wait より先に判定するので（§3.8）、Jump → Jump と直接移り、Run / Wait / Squat の最初のframeが一度も実行されない。よってrefreshされない。着地の次frame以降にJumpすれば Run / Wait の最初のframeを通るのでrefreshされる。
- **GP着地直前のlast-frame Dive**: Dive（HeadSliding）は接地している毎frameにrefreshするので、地面に触れたframeがDive stateならrefreshされる。GP自体も接地したframeでrefreshする。
- **60°を超える床**: Run等に入ってもrefreshされない [Game code 1.0.0]。Run可能な角度は速度21〜26以上で70°まで広がる（§2.7）が、60°を超える床ではRun / Wait の最初のframeに入ってもCB flagは戻らない（コード上確定。実機での確認は未）。

[Game code 1.0.0] `rs::isOnGroundLessAngle(a)` は「接地し、正規化したvelocityと床法線の内積が0以下または `al::isNearZero(内積, 0.001)` が真で、床の傾きが a 以下」（§2.7の表）。CB refresh（`clearLandLimitStandAngle`）は a = `StandAngleMin` **60°**。したがって:
- 以前「60°**未満**」と書いていた境界は、正確には **60°以下**。
- 接地していても、面から離れる向きの速度で内積が正かつゼロ近傍の判定からも外れると、`clearLandLimitStandAngle` ではrefreshされない。

元ソース: [re100 `rs::isOnGroundLessAngle` L11370–L11406](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L11370-L11406)
- **wall slide**: WallAirは高さ制限だけ解除し、CB flagは戻さない。
- **slope slide**: Slope stateは何も戻さない。「Slope Vaultはfirst possible frameを避ければrefresh可能」という観測は、Slope state単体では説明できない（slideの前後に Wait / Run / Squat / Rolling のどれを経由したかで決まるはず）。 [要再検証]

[Game code 1.0.0]（`PlayerJudgeCapCatchPop::judge` の Ghidra decompile + master `PlayerCapActionHistory`）Cap Catch Pop（空中でCappyを受け止めたときの小さな跳ね）は1回制限があり、次を全部満たすframeのJump押し下げ（trigger）で起きる: 2Dでない、Cappyを受け止めた直後（`PlayerCounterAfterCapCatch::isCapCatch`、catchから10frame以内）、**`PlayerCapActionHistory::_39` が true**、衝突上の接地なし、Cappyを装着済み。`_39`（decompのコメントは「常にtrue」）はCap Catch Popの最初のframeに false になり、`clearLandLimit`（ledge grab・pole・天井・水泳・Bind等）、`clearLandLimitStandAngle`（60°以下の床でのRun・Wait・Crouch・Roll等）、`clearWallAirLimit`（wall slide）で true に戻る。したがって**空中のCap Catch Popは、着地・wall slide・ledge grab等を挟むまで1回だけ**。CB ability（`mIsCapJumpPossible`）とは別のflagなので、Cap Catch PopをしてもCBはでき、CBをしてもCap Catch Popは残る。

- 回数制限フラグを `PlayerCapActionHistory::_39` と同定したのは、メンバーの位置（`+0x28` が `PlayerCapActionHistory`、`+0x39` が `_39`）がdecomp masterのコンストラクタのシンボル（引数順）とヘッダーのlayoutに一致することによる [Game code推定]。
- 「2Dでない」の条件 [Game code 1.0.0]（Ghidra decompile、`PlayerJudgeCapCatchPop` のコンストラクタと `judge`）: 問い合わせ先はコンストラクタで受け取る `IPlayerModelChanger` で、呼ぶのはその4番目の仮想関数 **`is2DModel()`**（decomp の `IPlayerModelChanger.h` の並び順）。つまり「Mario のモデルが2D（ドット絵）でない」。RE裏付け: 一致（「2Dでない」）。
  元ソース: [LunaKit Ghidra 1.0.0（`PlayerJudgeCapCatchPop` のコンストラクタ）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L12396-L12418) / [master IPlayerModelChanger.h L3–9](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/IPlayerModelChanger.h#L3-L9)

元ソース: [re100_all.c `PlayerJudgeCapCatchPop::judge`（L5835–5856）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L5835-L5856) / [master PlayerCapActionHistory.h L32–36](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerCapActionHistory.h#L32-L36)

元ソース: [master PlayerCapActionHistory.cpp L20–44（`clearLandLimit` / `clearLandLimitStandAngle` / `clearWallAirLimit`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerCapActionHistory.cpp#L20-L44) / [master PlayerCapActionHistory.h L32–36（メンバー）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerCapActionHistory.h#L32-L36) / [LunaKit RE `exe_flows.md` L38–126（各exeの呼び出し列）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/exe_flows.md#L38-L126) / [LunaKit RE `s/exe/attackSensor.s` L341–346・L450–455・L529–540（CB成立時にflagをfalseにする命令）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/s/exe/attackSensor.s#L341-L540) / [LunaKit RE `s/exe/exeEndHack.s`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/s/exe/exeEndHack.s) / [PR #1415 HackCap.cpp L1427–1432（ThrowStayで踏まれたときの判定）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L1427-L1432)

RE裏付け: 一致（landing・ledge・poleでrefresh、buffered Jumpでrefreshしない、GP直前Diveでrefresh）。「Slope Vaultはfirst possible frameを避ければrefresh可能」は差異（Slope state自体はrefreshしない）[要再検証]。

[Game code 1.0.0] WJで失うCB abilityの実体は `PlayerWallActionHistory::mIsJumpStored`（WJで true）。Cappy側は、これが true の間は踏まれても触れられてもCBを拒否する [Decomp PR #1415 / Wip] → [Game code 1.0.0]（§10.2.1）。

- 戻す処理 `PlayerWallActionHistory::update` は、Marioの毎frameの更新（state処理の後）で**地面に衝突していれば無条件に** false へ戻す。stateに依存しないので、buffered Jumpの着地frameでも戻る（CB flagとの違い）。
- このほか PoleClimb・GrabCeil・Swim・DamageSwim・Bind・Hack（capture）の最初のframeと puppet開始で `reset`。**WallCatch（ledge grab）は呼ばない** → 「ledgeではresetされない」と一致。
- trampoline等のbouncy objectで戻る経路 [Game code 1.0.0]（Ghidra decompile の全グループ）: `PlayerWallActionHistory` を戻す（`reset`）のは、上の state（PoleClimb・GrabCeil・Swim・DamageSwim・Hack・Bind・puppet開始）と毎frameの `update`（地面に衝突していれば）だけで、MapObj（trampoline 等）・capture を含め、物の側から戻す処理は無い（Yoshi は自分用の別の `PlayerWallActionHistory` を持つ）。したがって bouncy object で WJ flag が戻るとすれば、(1) その物の地形collisionに**地面として**当たったframeの `update`、(2) その物が Mario を Bind / puppet にする場合、のどちらかになる [Game code推定]。どの物がどちらかは分かっていない [未RE]。

元ソース: [master PlayerWallActionHistory.cpp L7–15](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerWallActionHistory.cpp#L7-L15) / [LunaKit RE `s/movement.s` L1373–1375（毎frameの `update`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/s/movement.s#L1373-L1375) / [LunaKit RE `exe_flows.md` L38–126](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/exe_flows.md#L38-L126) / [PR #1415 HackCap.cpp L1406・L1500–1505](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L1500-L1505)


### 10.3.2 CB後のCappy（踏まれた後の戻り）

[Decomp PR #1415 / Wip]（`HackCap::receiveMsg` の `CapTouchJump`、`HackCap::exeTrample`）

MarioがCappyを踏んだ（CB）とき、Cappyは `ThrowStay`（投げの先で止まっている状態）でなければ受け付けない。受け付けると `Trample`（踏まれ）か `TrampleReturn` のnerveへ移り、**15 step**のTrample animationの後:

```cpp
if (TrampleReturn || 分離投げ || 2P分離のflagが立っていない || 2Pの保持flagが無い) → Return（Marioへ戻る）
else → ThrowStay（出したまま）
```

通常の1P（2Pの分離投げのflagが立っていない状態）では必ず `Return` になり、**CBの15 step後にCappyは戻り始める**。Y/Xをholdしていても出したままにはできない。Intralの「bounce後にCappyを出したままにできない」と一致。出したままに戻れるのは2Pの分離のflag（PlayerSeparateCapFlag）が立っている場合だけと読める [Game code推定: flagの意味は名前から]。`Trample` と `TrampleReturn` を分ける `HackCapStateThrowStay::isEnableKeepStayTouchJump` は未RE。→ 2P の Cappy 操作中の nerve でしか真にならない（[Game code 1.0.0]、§10.2.1）。1Pでは常に `TrampleReturn`。

triple throwがbounceまで5f早い（Intral）は、投げフレームが連続投げ2・片手の振り7（§8.2.1）の差5と一致する。

RE裏付け: 一致（1Pで保持不可、5f差）。

元ソース: [HackCap.cpp L1500–1526（CapTouchJumpの受け付け）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L1500-L1526) / [HackCap.cpp L2797–2821（`exeTrample`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L2797-L2821)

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

[Game code 1.0.0]（§10.2.1）「throw state中はCBできない」はコードどおり: Mario が空中CT（`SpinCap` の空中nerve）の **step 0〜22** の間は、`attackSensor` が踏みつけ（`CapTrample`）も体・頭（`CapTouchJump`）も Cappy へ送らない。step 23 からは送る（`isEnableCancelAir` が真になる区間と同じ、§8.5）。GPは空中CTで Cappy を発射した step から受け付け（§8.5）、GPへ移った後の踏みつけはこの制限を受けない（`Start` と `Fall` の違いは次の段落）。したがって「CT → 早いGP → Cappyへ落下」は、CB不可の区間を GP で抜けてCBする手順になる。RE裏付け: 一致（Discordの説明）。GP CBには踏みつけの経路だけがあり体・頭の経路が無いので、Wiki の「GP Cap BounceはFoot/Catch conditionを満たす必要がある」とも一致する。— 元ソース: [bulk `PlayerActorHakoniwa::attackSensor`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L37600-L37830) / [re100_all.c `isSpinAttackAir`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L9214-L9233)

[Game code 1.0.0 + romfs 1.3.0] 「TTならCTから3f後にGP可能」は、TT（3投目）の空中の投げフレーム 2（§8.2.1）と、GP を Cappy の発射 step から受け付けること（§8.5）から F+3 になる（§8.2 表の Triple「Jump/GP 3」と同じ）。RE裏付け: 一致。GP中の踏みつけが `CapHipDrop` として送られるのは **HipDrop の `Fall` nerve の間だけ**（`isEnableHipDropAttack`、§7.5.1）。GP の `Start`（`HipDropStart` 24 frame、速度0 で空中に止まる、§7.6）の間に Cappy の `Trample` の条件（上下 ≤ 70u・水平 ≤ 200u・仰角 > 20°、§10.2.1）を満たすと、`attackSensor` は通常の踏みつけ（`CapTrample`）を送り、**通常の CB**（vY 24）になる。`Fall` に入ってから当たれば GP CB（`CapHipDrop`、vY 33.5）。GP へ移ると Mario は SpinCap の state ではなくなるので、空中CTの step 0〜22 の CB 不可の制限は `Start` 中の通常の踏みつけにも掛からない。Discord の 22f faster の例は失う高さが約10u で通常の CB の高さ（300u 級）に近いので、GP CB（390.5u）ではなく、この `Start` 中の通常の CB と考えられる [推定: 高さの比較から]。通常のCTでは step 23（F+24）まで CB できないのに対し、TT の GP なら F+4 から `Start` に入り、Cappy が近く（壁で止まる等）で `ThrowStay` になった frame に CB できるので、差が約 20f 前後になることは「22f faster」と矛盾しない [推定]。22f・10.1u の値そのものは Cappy の止まる位置と frame（TT の速度 64・壁停止、§8.1・§8.4）と Discord の例の geometry に依存する。後の Bike EX 実測で頂点到達の 22f 差を再現した。高さの差は 9.45u（§10.4.2）。
元ソース: [LunaKit Ghidra 1.0.0（`attackSensor` の踏みつけの分岐）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L37679-L37705) / [master PlayerStateHipDrop.cpp L57–61（`isEnableHipDropAttack`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateHipDrop.cpp#L57-L61) / romfs（1.3.0）`ObjectData/PlayerAnimation.szs` の `PlayerAnimation.bfres`（`HipDropStart` 24）

[動画観測 Xiivler 2024-06-21]（「A cool type of cap bounce…」の動画。60fpsのdebug overlayを読んだもの。nerveのcounterが1ずつ進むのでframeの抜けは無い）: その場の小jumpから、Jump の step 8（Y 10099.0、vY 5.0）で MCCT（`SpinCapAirStartLeft`）。`SpinCap` の step 8 の次が `HipDrop (0)`（SpinCap の開始から +9 frame、Y 10139.5）、その次の frame が `Jump (1)`・**vY 24.0**。GP の `Start` 中の通常の CB（上の補足）と一致する。もう一方の動画（「This type of cap bounce is even more useful…」、Skew との比較）は overlay が切れていて nerve を読めない。

[実測 1.0.0]（エミュ + smo-practice-1-trace の1.0.0 build。smop1 の TAS 再生と、毎frameの位置・速度・yaw の記録。実機計測ではない。1.0.0 のこの build は state 名を記録できなかったので、状態は速度からの判断）: Koopa Freerunning（Cascade Kingdom）の TAS（`cascade-kfr-v2-1031`）の f692〜697 が偽シラネ。

| frame | 入力 | 値（その frame の処理を始める時点） |
|---|---|---|
| 692 | `KEY_L;KEY_DUP`（motion の投げ） | 落下中。vY −2、水平速度 24.05 |
| 693〜695 | `Y` | 投げの最中。vY 5.7 → 5.4 → 5.1、水平速度 7.00 |
| 696 | `ZL;Y`（GP） | vY 4.80 |
| 697 | `Y` | **vY 24.00**（水平速度 2.58）。以後 vY は 23, 22, … と 1 ずつ減る |

GP を入れた frame の処理で vY がちょうど 24 になっているので、GP の `Start` 中の通常の CB（`CapTrample`）で、GP CB（33.5）ではない。RE裏付け: 一致（上の補足の `Start` 中の分岐）。投げから GP まで 4 frame で、§8.2 表の Single (air) 9・Motion/Up 8 より早い（Triple なら 3）。この投げが何投目・どの種類か（smop1 は TAS 中に加速度センサーを2個として扱うので、`KEY_L;KEY_DUP` が LunaKit の `m-u` と同じ投げになるとは限らない）と、693 で py が 1 frame に約 175u 上がる理由は [要再検証]。同じ TAS の f735 の投げ → f743 `ZL` → f744 `ZL;Y` は、f744 で速度が 0 になり次の frame が vY 26・水平速度 20 で、GP からの dive と見られ [推定]、偽シラネではない。

[実測 1.3.0]（エミュ + LunaKit、`DevTestShapesStage` の壁の前、実機計測ではない）: 空中でボタン投げした後に GP が通る最初の frame は SpinCap の開始から +9、MCCT は +8（§8.2 表と一致）。動画と同じ小 jump（CT 開始時の py・vY 5 も一致）で、壁から 30〜280u の距離ごとに GP の frame を 1f ずつ変えた 146 試行では **CB は 1 回も起きなかった**。200u では SpinCap の step 11 にはもう Cappy が頭に戻っていた。壁の近さ・Cappy の止まり方（`ThrowStay` になるか）に強く依存し、Discord の「近すぎると Cappy が投げられない／止まらない」と合う [推定]。成立する geometry の条件は [未RE]。

  cascade の例の仕組み [実測 1.0.0 + Game code 1.0.0]: 693 で py が上がるのは **Classic Skew の位置のずれ**（§17.2「CTの最初のframeの姿勢と位置」）。空中CTを modelのroot jointが60°以上傾いた状態で始めると、Mario の位置が最初のframeに `D` ずれ、同じframeから `D/10` ずつ戻る。`D = 188.0` とすると記録が小数まで合う。

  | frame | py | 式 |
  |---|---:|---|
  | 692 | 1747.0 | 投げる前 |
  | 693 | 1921.9 | 1747.0 + vY 5.7 + 188.0 − 18.8 |
  | 694 | 1908.5 | 1921.9 + 5.4 − 18.8 |
  | 695 | 1894.8 | 1908.5 + 5.1 − 18.8 |
  | 696 | 1880.8 | 1894.8 + 4.8 − 18.8（この frame の入力で GP） |
  | 697 | 1904.8 | vY 24（`Start` 中の通常の CB） |

  696 で GP に入って SpinAir を抜けるので、戻し残りの約 113u（0.6D）は戻らずに残る（§17.2 の「残る」）。Cappy の出現位置には、このずれのうちまだ戻していない分を引いたoffsetが渡る（§8.1）。そのため、Mario だけがCappyより100u以上高い位置にいて、CT から4 frame の GP でも Cappy の `Trample` の真上へ落ちられる [推定: 位置の記録と RE の式からの読み。Cappy の位置は記録していない]。この投げは **Triple Jump の頂点付近**で入っている。655 で vY 25（A を10 frame押して保つ）、690 が頂点。689〜692 は yaw が毎frame 25° ずつ回っていて、体が大きく傾いたときに Facing が入力方向へすぐ合う動き（§6.5「Facingが大きく傾いているとき（空中のみ）」）に見える [推定]。Discord では Intral が「tt shraine は skew に頼っていて、skew は TT でしか出せない。TT なしでもできるが、ずっと遅く高さも低い」と説明している [Discord 2025-01-29]。2024-06-21 には Xiivler の動画への返信で、Cascade KFR に使う案が出ている。

  → 追加実測 [実測 1.0.0]（エミュ + LunaKit `port/smo130`、別の TAS 再生を yuzu watch で欠損 0 記録、Cappy 位置は未収録、実機計測ではない）: f8974〜8979 で Cascade の例と同じ型の偽シラネを **state 名付き**で確認した。8883〜8973 が Triple Jump（3段目は 8938〜8947 の 10 frame 間 vY 25.00 を維持、頂点 8971〜8972 で py −1153.7・vY 1.0 → 0.0、8973 で vY −1.00）で、直後の空中CTから Classic Skew（`D = (−3.38, +188.09, +2.69)`、`|D| ≈ 188.14u`）が出て +4 frame の GP 後に GP `Start` 中の通常CB（vY 24.00）になっている。

  | frame | state | py | vY | 水平速度 | 速度以外の変位（残差） |
  |---:|---|---:|---:|---:|---|
  | 8974 | `SpinCap` | −1156.7 | −2.00 | 26.41 | — |
  | 8975 | `SpinCap` | −981.7 | 5.70 | 7.01 | `(−3.04, +169.28, +2.42)`（`0.9D`） |
  | 8976 | `SpinCap` | −995.2 | 5.40 | 7.01 | `(+0.34, −18.81, −0.27)`（`−D/10`） |
  | 8977 | `SpinCap` | −1008.9 | 5.10 | 7.01 | `(+0.34, −18.81, −0.27)`（`−D/10`） |
  | 8978 | `HipDrop` | −1022.9 | 4.80 | 7.01 | `(+0.34, −18.81, −0.27)`（`−D/10`。戻し残り `0.6D` ≈ Y `+112.9u`） |
  | 8979 | `Jump` | −998.9 | **24.00** | 2.60 | `(0, 0, 0)`（以後 vY は 23, 22, … と 1 ずつ減る） |

  Cascade の例では 689〜692 に yaw が毎frame 25° 回っていたが、この例では **8961〜8974 の 14 frame は `yaw = 305.0` で固定**されたまま同じ `D_y ≈ 188.1u` が出ており、CT 直前の急な yaw 回転は必須ではない。なお直後の 8993 `HipDrop` → 8994 `HeadSliding`（速度 0）→ 8995 `HeadSliding`（vY 26.00・水平速度 20.00）は通常の GP からの dive であり、偽シラネではない。

[実測 1.0.0] yuzu + LunaKit、DevTestShapesStage の X = 2000 の壁へ −X 方向に正対。両手上投げ2回 → TJ → TJ+36 に Y → Y を保持して CT+4 に ZL で、CT+5 に Jump（vY 24）。CT 開始時の壁距離 L は **226.00000〜276.43872u** で成功例があり、両端の外側で隣接する float32 座標では失敗した。近すぎると Cappy が壁に残らず、遠すぎると壁に止まっても仰角が足りない。壁停止時は Cappy の X = 2060、GP 時の水平差は L − 90.5625u、Foot − Trample の高さは約 67.65344u（§10.2.1 の中心位置で計算）。仰角 > 20° から L < 276.4388u と予測できる。この範囲は入力と向きを固定した場合に限る。TJ+35 でも成立し、TJ+38 では CT+3 に HipDrop に入って CT+5 に跳ねた。

[実測 1.0.0] [194f の短縮入力](research/fs/fs35.tsv) では TJ+35 に CT、壁距離 239.28735u。CT+4 に GP、CT+5 に Jump（vY 24）を 2 回確認した。別の TJ+36 の比較では、上投げ 1 回を仕込んだ 2 投目は CT+8 に GP となり、壁距離 289.92u で Foot が Trample より 12.38u 下に残った。上投げ 2 回の 3 投目は壁距離 239.92u・274.92u で斜め 2 方向とも CT+5 に跳ね、GP 時の帽子位置はボタン版と同じだった。投数は入力上の区別で、内部カウントは未取得。

元ソース: [再現用入力・Cappy 座標・距離境界の実測](research/fs/README.md)、[2投目と斜め入力の比較](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/42c80a7/research/fs/throws.csv)

[実測 1.0.0]（エミュ + LunaKit `port/smo130`（1.0.0/1.3.0 共通の build）、`DevTestShapesStage`、実機計測ではない）: 動画と同じ小 jump → MCCT（`m-d`）→ GP で、Mario と Cappy の位置を毎frame読み、§10.2.1 の sensor（Mario の `Foot` = 位置 + 40、Cappy の `Trample` = 位置 + 20。`Foot` は romfs の `InitSensor.byml` で joint の指定が無く、Mario の位置に固定）で比べた。

| 壁からの距離 | Cappy（CT の +8） | GP 中の Foot − Trample の高さ | 水平の距離 | CB |
|---|---|---:|---:|---|
| 100u | Mario の真上、y 206.2 で止まる | −50.0u | 0u | なし |
| 215u | 壁（x 2060）に止まる、y 206.2 | −50.0u | 155u | なし |
| 300u | +10 で壁に止まる | −50〜−57u | 182〜240u | なし |
| 壁なし | 飛び続ける | −50〜−70u | 182u〜 | なし |

- Cappy は CT の +8 に、その frame の Mario の位置の **70u 上**（§8.1 の「投げる高さ」70）に出る。GP の `Start` に入ると Mario は y 136.2 で止まるので、足は Cappy の踏む位置より常に 50u 下にある。この入力では、平らな床と壁の前で `Trample` の条件（足が上・仰角 > 20°）を満たせない。
- 壁から 40〜190u（10u 刻み）× GP +8〜+10 の 48 試行は、1.0.0 と 1.3.0 の両方で CB 0 回だった。1.0.0 と 1.3.0 の差ではない。
- 片手の斜め振り（§8「カーブ角の効き方」）で Cappy を下げると、上寄りの斜め（LunaKit の gyro (−3, ±3, 0)）では、Cappy が 340u 飛んだ後に約 47u 下がる。一方、下寄りの斜めや真下の振りでは上へずれる [実測 1.3.0]。ずれが出るのは Cappy が飛んでいる間だけなので、壁で早く止まる距離では効かず、この geometry では足りない。
- LunaKit で Backflip（CT を跳んでから 3〜46 frame）と Triple Jump（B を 1 frame だけ押したもの。CT を TJ の開始から +10〜+44 frame）の空中CTを試したが、skew のずれ（`D`）は一度も出なかった（`D = 0`）。どの action のどの frame で root joint が 60° を超えるかは [未RE]（§8.1 の既存の [未RE] と同じ）。cascade の TJ は A を 10 frame 押していて、投げる前に stick を回している点が違う。

**初期の再現試験（後続の成功例は §10.4.1）**

動画（Xiivler 2024-06-21）は、小 jump からで skew が無いのに CB している。動画の overlay を 1 frame ずつ読むと、CT 中の Y・vY（毎frame −0.3）、GP に入る frame（SpinCap (8) の次、Y 10139.5）に加えて、SpinCap (7) から向いている方へ stick を入れた水平速度 0.5 → 1.0 → 1.5 まで、上の再現（壁から 60〜300u）とすべて一致させても CB は出なかった [実測 1.0.0]。Xiivler は当時 custom stage で試していたと書いている [Discord 2024-07-12]。動画の stage と見られる custom の `BikeSteelExStageMap`（Y 10000 の床、X −47000）に同じ位置から入れても、Y・Z・速度は動画と小数点まで一致したが CB は出なかった。GP に入った frame の Cappy は (−47000, 10206.2, −7060)、つまり Mario の 70u 上・148u 前で、Foot（Y 10179.5）は Trample（Y 10226.2）より約 47u 下にある [実測 1.0.0]。服装も動画と同じ（白い帽子と緑の甲羅）にして 4 通り流し直したが、結果は変わらなかった [実測 1.0.0]。overlay と地形と服装をそろえても再現しないので、この時点では動画の CB が何で起きているかは分からなかった。Mario の高さは上の再現と完全に一致するので、動画では Cappy が少なくとも 50u 低く出ているか、Mario が高い位置にいる理由がほかにあるはずだが、当時は未解決だった。§10.4.1 の Body → Catch の検証を参照。Discord では「slant shirane」（Xiivler 2026-03、Bela 2026-10）という語も使われているが、定義は書かれていない。

この資料では名称が見つかるまで**偽シラネ**と呼ぶ。

**滝の国のTTでの2通りの成立例**　[実行log 1.3.0] 295°への斜め投げではF708に空中CTに入り、3F目のF710でCappyが壁に止まった。F711（CT+3）にGPへ移り、F712に速度が0になった次のF713でvY 24。CT中に跳ねず、GPの攻撃が始まる前に通常CBになる（§10.2.1）。250°では発射前の線分が壁に当たり、斜め投げが手元に戻った（§8.4）。

一方、投げ入力をF705に早めた走りではSkewで上に約158 uずれ、GPで戻し切らなかった分だけMarioがCappyより高くなる。足元のYが約1865で静止し、F711にvY 24となった。同じ足場へ向かった別の2走（dss-773、dss-773b）を入力から再計算すると、足の中心はTrampleの中心より約65.25 u上。Footだけが条件を満たし、BodyとHeadは届かない。Foot → Trample経由と考えられるが、実際のmessageは [要再検証]。

元ソース: [smo-practice-3 RE（1.3.0の空中投げ・Skew・壁際の移動）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/05f0cb277462b368ac5c3d4ca143322bb3185f94/docs/re/kfr_physics_130.md) / [投げ別の位置と速度](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/6dbd9ac815b78089a5c93520cbf91dd65474ff6a/research/kfr-cascade/results/fs-tt.csv) / [滝の国の走行記録](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/6dbd9ac815b78089a5c93520cbf91dd65474ff6a/research/kfr-cascade/README.md)

#### 10.4.1 小ジャンプ型の再現（MCCT・2投目・通常ボタン）

[実測 1.0.0]（yuzu + LunaKit、DevTestShapesStage）上の小 jump の未再現例を再検証し、**Classic Skew も TT も使わず**動画の高さ・速度・state 遷移を再現した。壁に正対し、壁から 211u で B を1f、7f 無入力、片手の `m-d` を1f、続けて Y を保持。空中 SpinCap の開始を CT とし、CT+7 から壁方向へ全倒し、CT+9 に ZL を1f 加える。CT で床から 99u・vY 5、CT+9 で HipDrop（139.5u）、CT+10 で Jump（163.5u・vY 24）。上投げ後の2投目でも同じ遷移。仕込みなしの Y 投げは CT+9 に GP、CT+11 に Jump。各2回確認。

[Game code 1.0.0] `PlayerActorHakoniwa::attackSensor` の足以外の Player sensor からの `CapTouchJump` 送信は、空中 SpinCap の攻撃中に抑止される。共通の除外判定と送信直前の判定に HipDrop 自体の除外はない。通常の1Pで Cappy が Catch で受理するには ThrowStay、Y/X 保持、CB 使用可などが必要（§10.2.1）。

[Game code推定] 今回の MCCT は **Body → Catch** と整合する。GP 時の Cappy は Mario より 66.7u 上、148u 前。Foot は Trample より 46.7u 下、Head は Catch に届かない。一方 Body は高さの差が 8.3u で、中心間は約 148.23u（半径の和 150u）。壁距離の上限予測 212.77019u に対し 212.77002u で成功、212.77026u で失敗。Y 保持を外すか、壁方向への入力を外すと 211u でも不成立。上の「Cappy が少なくとも 50u 低く」という見積もりは踏みつけ経路に限られる。動画そのものの入力・message と再現時の message は未確認。

元ソース: [入力・対照試験・座標](research/fs/README.md#小ジャンプ型classic-skewtt-不要)、[LunaKit RE（送信）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f1/research/re/ghidra100/re100_bulk.c#L37736-L37765)、[共通の除外判定](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f1/research/re/ghidra100/re100_player.c#L8076-L8145)、[nerve の対応](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f1/research/re/re-batch2/player-physics/states.md#L17-L46)、[Cappy の受理条件](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f1/research/re/ghidra100/re100_bulk.c#L24654-L24696)

[実測 1.0.0] 壁距離 211u の MCCT で Y を保持し、X を押さずに壁方向へ 3f 全倒しした。GP を CT+9 に固定すると、前入力開始が CT+5〜8 の全例で CT+10 に Jump、頂点 439.5u。CT+4 開始では帽子が壁に残らず、CT+9 開始では Body と Catch の中心間が 150.73u になり届かなかった。前入力を CT+16、GP を CT+19 にすると CT+20 に Jump、頂点 456u。前入力で接触時刻を合わせると、GP 開始時の高さから 300u 上がる。

同じ小ジャンプの落下型 SB は CT+24 に Jump、頂点 454.2u。早い fs はこれより踏み切りが 14f 早く、14.7u 低い。Dive 型 SB では壁距離 234u、GP を CT+19、X を CT+20 に固定し、壁方向への 4f 入力を CT+16 から +17 へずらすと、踏み切りが CT+23 から +24 に移る。Dive の上昇をもう 1f 使えて頂点が 437u から 459u になる。WJ は含めない。

元ソース: [小ジャンプ型の入力と SB 比較](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/4a68fdd/research/fs/README.md)、[fs の前入力 22 試行](research/fs/fs-stick.csv)、[Dive 型の前入力 24 試行](research/fs/stick.csv)

#### 10.4.2 偽シラネと Dive CB の頂点到達差

[実測 1.0.0] yuzu + LunaKit、改造 BikeSteelExStage、scenario 1。床 Y = 10000、壁 Z = −7000。TJ の B を 10f 保持し、3段目の vY 25 初回を TJ+0、空中 SpinCap 初回を CT+0（TJ+35）とする。TT の仕込み時間は含めず、壁距離を各入力に合わせた。CB は Jump 初回、頂点は Jump 中に最高の Y を最初に記録した frame。

| 入力 | CT 時の壁距離 | GP / Dive | CB・初速 vY | 頂点到達 | 床からの高さ |
|---|---:|---|---|---:|---:|
| [TT＋fs](research/fs/bikeFS.tsv) | 235u | CT+4 / なし | TJ+40・24 | TJ+63 | 981.66u |
| [通常 CB・片手 m-u](research/fs/bikeCB.tsv) | 494.85u | CT+9 / CT+10 | TJ+65・21 | TJ+85 | 991.11u |
| [TT＋Dive](research/fs/bikeTT.tsv) | 540u | CT+19 / CT+20 | TJ+77・21 | TJ+97 | 963.00u |

**TT＋fs は通常 CB より踏み切りが 25f、頂点到達が 22f 早く、頂点が 9.45u 低い。** fs は CT+2 に帽子が壁の手前 60u に止まり、CT+4 の HipDrop で帽子との水平差が 164.74u。床から 681.66u の位置から 300u 上がる。通常 CB は Dive 開始の次から左 6f、前 9f、後ろの順に入れ、CT+29 に水平差が 0.34u まで縮む。760.11u からの上昇は 231u で、踏み切り位置の差 78.45u のうち 69u を fs が取り戻す。

RE裏付け: 一致（§10.2.1・§10.4 の GP Start 中の通常 CB と vY 24 が整合）。Discord の 22f と一致するのは頂点到達差。頂点の高さの差は fs と通常 CB の両方の入力をどこまで最適化したかで変わる。Discord の約 10.1u と今回の 9.45u はそれぞれの入力例での比較値。実際、Bike EX で通常 CB の壁距離を 492u に固定し、Dive 後に左へ 6f 入れると、横補正なしの 979.11u から 991.11u まで頂点が 12u 上がった。DevTestShapesStage の通常 Y では TJ+96 に 964u で、fs の方が 17.66u 高かった。同ステージの TT＋Dive で GP を CT+3 と +4 にした例はどちらも CT+32 に跳ねたが、後者は Dive が 1f 短く、頂点が 917.59u から 931.19u に上がった。

元ソース: [Bike EX と DevTestShapesStage の比較条件](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/cdf3fbe/research/fs/README.md)、[Bike EX の座標・state](research/fs/bike.csv)、[TJ 10f 保持の比較](research/fs/tj10.csv)、[Dive 開始時刻の比較](research/fs/regular.csv)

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

RE裏付け: 一致（定数）— 初速20 = `SlopeRollingSpeedStart`、+10.5 = `SlopeRollingStartJumpPower` 12 − 重力1.5。Roll 1f目の処理は §11.4（[Game code 1.0.0]）。— 元ソース: [LunaKit RE `re-batch2/player-physics/PlayerConst_table.tsv`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst_table.tsv)

[Game code 1.0.0]（master `PlayerJudgeStartRolling` / `PlayerInput::isTriggerRolling`、Matching）Rollの開始は次をすべて満たすframe。

- 物を持っていない、2Dでない、地面に衝突している、強制slide床（force slide code）の上ではない。
- **Crouch button（ZL/ZR）をhold**している。ただし**強制Roll床（force rolling code）の上ではholdが要らない**。
- その frame に **Y/X の押し下げ**、または**振り**がある。

「地面に衝突している」は直前の衝突結果で判定するので、地面を離れた後のcoyote（§3.4・§3.5）の間はRollを始められない。

GP着地からのRoll（`judgeCancelHipDrop`）も入力の条件は同じ。振りだけを見る別の判定（`isTriggerRestartSwing`）もあり、Crouch holdを要求しない。 [Game code 1.0.0]: Boostを起こすのはRoll開始と同じ判定で、`isTriggerRestartSwing` は起きたBoostが振りかボタンかを分けるのに使う（§11.4・§11.6）。

[Game code 1.0.0]（LunaKit RE、`PlayerActorHakoniwa` の無名関数）強制Roll床に着地・接触して Rolling へ移るときは、面の下り方向が計算できれば、Marioの姿勢を「front = 下り方向、up = 面の法線」に**その場で置き換えて**からRollを始める（Facingが真下りへsnapする）。

元ソース: [master PlayerJudgeStartRolling.cpp L17–35](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeStartRolling.cpp#L17-L35) / [master PlayerInput.cpp L108–142](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerInput.cpp#L108-L142) / [LunaKit RE `exe_flows.md` L179–180（強制Roll開始の無名関数）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/exe_flows.md#L179-L180)

#### 11.1.1 Rolling stateの内部（nerveとcounter）

[Game code 1.0.0]（`PlayerStateRolling` のGhidra decompile）

nerve名は型情報による [Game code 1.0.0]: 1.0.0 main のnerveクラスの型名は `PlayerStateRollingNrv{Start, Rolling, BoostStart, Jump, StandUp, EndSquat, UnRoll, Brake, Land}` の9つで、下の表の名前と遷移先（`exeStart` → `Rolling` / `UnRoll`、`exeBoostStart` → `Jump` / `Rolling`、`exeJump` → `Land`）がすべて一致する。— 元ソース: 1.0.0 main の型情報（nerveクラスの型名、命令・型情報での照合） / [re100_all.c `exeBoostStart`・`exeStart`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L7012-L7234)

Rollは9つのnerveを持つ。速度を作る処理はnerveで3種類に分かれる。

| nerve | 入る契機 | 毎frameの速度処理 | 主な出口 |
|---|---|---|---|
| `Start` | Crouch Roll開始、Roll Boost（成功・失敗とも） | 最初のframeに面の法線方向へ **+12**（`SlopeRollingStartJumpPower`）、以後は坂のRoll処理（§11.2.1） | `RollingStart` animation終了 → `Rolling` |
| `BoostStart` | GP Roll | 坂のRoll処理（hopなし） | 30 step（`SlopeRollingFrameMinBoost`）→ `Rolling`、Jump |
| `Rolling` | 上の2つの後、DirectRolling系 | 坂のRoll処理 | Boost、Stand-up、Jump、減速終了（§11.9の減速終了） |
| `Jump` | Roll中のJump | LJの値（`setupLongJumpVelocity` / `moveDivingJump`。§3.10「Roll中のJumpもLJ」） | 着地（§11.6の最後の箇条） |
| `Land` | Roll中Jumpの着地でCrouch hold | 坂のRoll処理 | Boost、Stand-up、Jump、animation終了 → `Rolling` |
| `UnRoll` | 平地で遅くなった（§11.9の減速終了） | `moveInertiaSlide`（前0.998、横0） | 5 step → `Brake`、Boost、Stand-up、Jump |
| `Brake` | `UnRoll` の後 | `moveInertiaSlide`（前0.95、横0） | 面に平行な速さ ≤ 10 → Crouchへ、Boost、Stand-up、Jump |
| `StandUp` | Crouch release | `moveInertiaSlide`（前0.998、横0） | animation終了で終わり |
| `EndSquat` | `Brake` の後 | — | actorがSquat（Crouch）へ |

Crouch Rollの `Start`（`RollingStart` animation中）では **Boost・Stand-up・Jump（LJ）をどれも判定しない**。GP Rollの `BoostStart` ではJumpだけ判定する。

[romfs 1.3.0] `RollingStart` は **6frame**（`ObjectData/PlayerAnimation.szs` 内 `PlayerAnimation.bfres` のskeletal animationのframe数）。`exeStart` はanimation終了で `Rolling` へ移り、再生速度の調整（`updateRollingAnimFrameRate`、`BoostStart`・`Rolling`・`UnRoll`・`Brake` だけが呼ぶ）は呼ばないので、`Start` は速さに関係なく step 0〜6 の **7frame** [Game code 1.0.0]。Crouch Rollの最初のBoostは `frame ≥ 15` の方が後に来るので、この長さはBoostの可能frameに効かない（§11.9）。

元ソース: [re100_all.c `exeStart`（L7153–7237）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L7153-L7237) / [`updateRollingAnimFrameRate` の呼び出し元（`exeBoostStart` L7051、`exeRolling` L7318、`exeUnRoll` L7822、`exeBrake` L7947）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L7051)

毎frame、exeの後に次のcounterを更新する。

```cpp
// PlayerStateRolling::control（exeの後）
if (frame <= max(SlopeRollingFrameMin 45, SlopeRollingReStartInterval 15)) frame++;   // 上限46
if (nerve != Jump) {
    if (pressGap <= SlopeRollingReStartCharge 40) pressGap++;     // 上限41
    if (Roll入力) pressGap = 0;                                   // PlayerJudgeStartRolling::judge
    sinceCharged = min(sinceCharged + 1, SlopeRollingReStartForce 60);
} else {
    pressGap = 0;  sinceCharged = 0;
}
```

「Roll入力」はRoll開始と同じ判定（接地・Crouch hold・Y/Xの押し下げか振り。強制Roll床ではhold不要、§11.1）。開始時の値は次のとおり。

| 開始のしかた | `frame` | `pressGap` | `sinceCharged` | `tier` | 最初のnerve | 開始時のFacing方向の速さ |
|---|---:|---:|---:|---:|---|---:|
| Crouch Roll | 0 | 0 | 0 | 0 | `Start` | 20 |
| GP Roll | 45 | 40 | 0 | 1 | `BoostStart` | 30 |
| DirectRolling系（Dive・LJ着地のRoll） | 45 | 40 | 0 | 1 | `Rolling` | 20 |

`frame` はBoostの間隔・Stand-up・減速終了の待ち（§11.6・§11.9）、`pressGap` / `sinceCharged` / `tier` はBoostの強さ（§11.6）に使う。GP RollとDirectRolling系を区別しているのは `PlayerTrigger` のaction trigger（値 0x11 / 8）である。0x11 = GP Roll は確定（actorの `exeHipDrop` が GP Roll（`judgeCancelHipDrop`）のときに立てる、§7.6 [Game code 1.0.0]）。8 がDirectRolling系であることは呼び出し元からの推定 [Game code推定]。DirectRolling系は、60°（`StandAngleMin`）より急な面の上なら上り方向の速度成分を切ってから始める（`setupCutSlideOppositeDir`）。

強制Roll床の判定が立っている間は、Stand-up・Jump・減速終了が無効になる [Game code推定: judgeの種類は使われ方から]。animationの再生速度は面に沿ったFacing方向の速さ 5〜35 を 0.2〜1.0倍へ線形に写す（`RollingAnimBorderSpeedMin/Max`・`RollingAnimFrameRateMin/Max`、見た目だけ）。

元ソース: [re100_all.c `PlayerStateRolling::appear` / `control`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L6649-L6862) / [`exeBoostStart` 〜 `exeEndSquat`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L7012-L8108) / [master NerveStateBase.cpp L6–15（exe → control の順）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Nerve/NerveStateBase.cpp#L6-L15)

### 11.2 GP / SP Roll

- initial horizontal **30 u/fr**。
- Boostできる時期はCrouch Rollより遅く、代表的に32f後。
- flat groundのRolling cap **35 u/fr**。
- flat decay **0.2%/fr**。
- ice decay **0.1%/fr**。
- flatでspeed <17程度になるとRoll終了。
- downhillでは現行Wiki上、加速度は **`0.02 * slopeAngle` u/fr²**、上限 **0.6 u/fr²**。ただしvery shallow slopeは挙動が異なる可能性が明記されている。
- uphillのexact deceleration式は現行Wikiでもunknown。joystickをslope方向へholdするとspeedをより保持できる。

RE裏付け: 一致（定数）— 30 = `SlopeRollingSpeedBoost`、35 = `SlopeRollingMaxSpeed`、0.2% / 0.1% = `SlopeRollingBrake` 0.998 / `BrakeOnSkate` 0.999、17 = `SlopeRollingSpeedEnd`、0.6 = `SlopeRollingAccel`。坂の加速式は §11.2.1（[Game code 1.0.0]）。— 元ソース: [LunaKit RE `re-batch2/player-physics/PlayerConst_table.tsv`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst_table.tsv)

#### 11.2.1 坂の上のRollの式

[Game code 1.0.0]（master `PlayerActionSlopeSlideControl::update`、Matching）+ [Game code 1.0.0]（Rollingが渡す引数。呼び出しは `PlayerStateRolling` 内の無名の補助関数、下の「引数の確定」。以前は [Game code推定]）

坂の上のRollは、毎frame次のように速度を作る。θは足元の面の傾き（度）。

```cpp
// 接地中、面が「slide終了」扱いでない（= 約10°以上）とき
down  = 面に沿った下り方向;
vDown = velocityのdown方向成分;   vRest = 残り（横方向など）;
s     = dot(vDown, down);                                    // 下り方向の速さ（上りなら負）
if (s < 0) vDown *= 0.998;                                   // SlopeRollingBrake
a     = 0.6 * min(θ / 30, 1);                                // SlopeRollingAccel / AnglePowerMax
up_in = clamp(-dot(down, stick), 0, 1);                      // stickの上り方向成分（長さ込み）
k     = clamp(s + 1, 1 - 0.5 * up_in, 1);                    // SlopeRollingAgainst 0.5
vDown += down * a * k;                                       // 35を超えない範囲で
vRest *= 0.985;                                              // SlopeRollingSideBrake
vRest += 横方向 * dot(横方向, stickの向き) * |stick| * 0.4;   // SlopeRollingSideAccel。10を超えない範囲で
v = limitLength(vDown + vRest, 35);                          // SlopeRollingMaxSpeed
velocity = v - 面の法線 * 7;                                 // GravityMove
```

- **下り**: 加速度 `0.6 · min(θ/30, 1)` = `0.02θ`、上限0.6（30°以上）。Wikiと一致。下りでは stick は加速に影響しない。
- **上り**: 下り方向成分に `0.998` を掛けた上で、下向きに `0.02θ`（上限0.6）を足す。上りへ1 u/fr以上で進んでいるときは、stickの上り方向成分 `u`（0〜1）に応じて下向きの加速が `(1 − 0.5u)` 倍になる。**stickを真上（上り）へ倒すと坂の減速が半分**になる。これがWikiの「joystickをslope方向へholdするとspeedをより保持できる」の正体。
- **横方向（下り方向以外の成分）**: 坂の上では毎frame **1.5%** 減る（平地の0.2%より大きい）。stickによる横加速は「坂を横切る向き」に対して0.4、その成分は10を超えて増やせない。
- **very shallow slope**: 面が「slide終了」扱い（`rs::isOnGroundSlopeSlideEnd`。`SlopeSlideAngleEnd` 10°以下 [Game code 1.0.0]（§2.7の表））のときは坂の加速を一切せず、平地の式（案D2）になる。旧sheetの「Flat rolling 0.998^x は0〜10°へ適用」と一致する。
- 全体の上限は35（坂でも35を超えない）。「35を超えない範囲で足す」（`al::addVectorLimit`）は、もともと35を超えている速度を削らない（下の [Game code 1.0.0]）。
- iceでは別の引数の組を使う（下の表）。

[Game code 1.0.0]（Ghidra decompile）

- **Rollingが渡す引数** [Game code 1.0.0]（無名の補助関数 `0x47b358`。`Start`・`BoostStart`・`Rolling`・`Land` が毎frame呼び、坂のRoll処理はこの中にある。引数の順は命令で確認）: 足元が ice（`rs::isOnGroundSkateCode`）かどうかで2組を使い分け、`PlayerActionSlopeSlideControl::update` を `isRolling = true` で呼ぶ。

  | 引数 | 通常 | ice（skate code） |
  |---|---:|---:|
  | accel | 0.6（`SlopeRollingAccel`） | **0.9**（`SlopeRollingAccelOnSkate`） |
  | brake（上り成分・平地の面内成分） | 0.998（`SlopeRollingBrake`） | 0.999（`SlopeRollingBrakeOnSkate`） |
  | against（上りstickの効き） | 0.5（`SlopeRollingAgainst`） | **0** |
  | anglePowerMax | 30（`SlopeRollingAnglePowerMax`） | **0** |
  | maxSpeed | 35 | 35 |
  | sideAccel | 0.4（`SlopeRollingSideAccel`） | 0.6（`SlopeRollingSideAccelOnSkate`） |
  | sideBrake | 0.985（`SlopeRollingSideBrake`） | **0.999**（`BrakeOnSkate` を流用） |
  | sideMaxSpeed | 10 | 10 |
  | turnDegree | 5（`SlopeTurnDegree`） | 5 |
  | gravity（空中側） | 1.5（`GravityAir`） | 1.5 |

  戻り値（振動の強さ）は `PlayerStateRolling` 側に保存されるだけ。

  **iceの坂で変わること**: `anglePowerMax` が0なので `anglePowerNorm = 1` になり、**10°を超える氷の坂では傾きに関係なく下り加速が毎frame 0.9**（通常は `0.02θ`、上限0.6）。`against` が0なので上り方向へstickを倒しても坂の減速は減らない（通常は最大半分）。坂を横切る成分の減衰は0.1%/fr（通常1.5%）。平地（10°以下）は面内成分 ×0.999、steering係数0.6。

  元ソース: [bulk `FUN_0047b358`（L76580–76630）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L76580-L76630) / [master PlayerActionSlopeSlideControl.cpp L49–160](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerActionSlopeSlideControl.cpp#L49-L160) / [LunaKit RE `PlayerConst_table.tsv`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst_table.tsv)

  RE裏付け: 一致（Wiki の flat decay 0.2%・ice decay 0.1%、下り `0.02θ` 上限0.6、§11.9 の 0.4·r·sin・5°/fr）。iceの坂の「傾きによらず0.9」と「上りstickが効かない」はWiki・Movement Dataに記載なし。
- **`al::addVectorLimit(v, add, limit)`**: `add` の向きの成分が `limit` 未満のときだけ、`limit` に届くまで（最大 `|add|`）足す。**減らすことは無い**。したがって下り加速・steeringの「35を超えない範囲」は、その向きの成分が35以上なら何もしないだけで、35を超えている速度を削るのは接地中の最後の `limitLength(35)` だけ。
- **空中（hop中・ledgeから出た後）は35で削られない**: 坂のRoll処理の空中側は重力を `addVectorLimit`（落下方向の成分35まで）で足すだけで、水平の上限は無い。Boostで35を超えた分は、hopの間は残り、接地した最初のframeに35へ切られる。
- **「slide終了」の判定**（`rs::isOnGroundSlopeSlideEnd`）: 接地していて、速度が面から離れる向きでなく（法線との内積 ≤ 0、またはほぼ0）、面の傾きが `SlopeSlideAngleEnd` **10°以下**。Boost直後のhopのように面から離れる向きに動いているframeは「slide終了」にならない。

元ソース: [re100_all.c `al::addVectorLimit`（L11529–11585）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L11529-L11585) / [`rs::isOnGroundSlopeSlideEnd`（L11487–11526）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L11487-L11526) / [`exeRolling` ほか（補助関数の呼び出し）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L7277-L7410)

RE裏付け: 一致（10°の閾値。「35を超えない範囲で足す」は削らない加算）。

RE裏付け: 一致（Xiivler 2026-10-05「坂でRollするときは上り方向へstickを入れると減速が最小」= 上りへ1 u/fr以上で進んでいるとき、stickの上り成分 `u` で下向きの加速が `(1 − 0.5u)` 倍）。

元ソース: [master PlayerActionSlopeSlideControl.cpp L49–132](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerActionSlopeSlideControl.cpp#L49-L132) / [master PlayerConst.cpp L147–189](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L147-L189) / [LunaKit RE `state_const_usage.tsv`（`PlayerStateRolling` が読む定数）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/state_const_usage.tsv)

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

RE裏付け: 一致（20 + 段×`SlopeRollingReStartMaxAdd` 3、判定間隔 `SlopeRollingReStartInterval` 15f）。— 元ソース: [LunaKit RE `re-batch2/player-physics/PlayerConst_table.tsv`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst_table.tsv) / [LunaKit RE `re-batch/player-input/TAS-quickref.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/TAS-quickref.md) §2（ローリング再加速）

RE裏付け: 一致（[Game code 1.0.0] `restartRolling`）。ただし各行の `max(s, …)` は、Boost前の面に平行な速さ `s` が十分大きいときの形。Gray（m=1）は `s < 17`、Small Yellow（m=2）は `s < 14`、Big Yellow（m=3）は `s < 11` で床値に届かず `s + 6m`（最低20）になる。どの行になるかは、そのBoostがchargedか・それまでのcharged Boostの回数・振りかで決まる（§11.6）。

### 11.4 Roll 1f目の特殊性

[Discord観測 2025-11-30]

Xiivlerの重要観測:

- **全Rollにuniqueな最初の1fがある**。
- horizontal boostはそのframeに適用されるが、vertical boostはまだ入らない。
- slope上のRoll boost / Sand Effectはこの1f目で通常式と大きく違う。
- Bowser’sの一例: frame1 total **38.735 u/fr**、direction **26.55° downward**。frame2でもtotal38.735のままhorizontal化し、そこから**10.5 vertical**が入る。
- fixed 30° slopeでもXiivlerは当時exact first-frame roll-boost equationを特定できなかった。

[Game code 1.0.0]（`PlayerStateRolling::appear` / `exeStart` / `exeBoostStart` / `restartRolling`）

Rollの開始とRoll Boostは、どちらも「Facing方向の成分だけを床値まで上げる」処理と、次のframeの「hop」の2段で速度を作る。

```cpp
// (1) Rollへ移るframeの最後（appear）、またはBoostを判定したframe（restartRolling）
n = 足元の面の法線（着地したそのframeなら重力の逆 = 真上）;
f = normalize(Facing を n に垂直な面へ射影);          // 面に沿ったFacing方向
add = max(floor - dot(velocity, f), 0);              // floor: Crouch Roll・DirectRolling 20、GP Roll 30、Boostは§11.6
velocity += f * add;                                 // Facing方向の成分だけを floor まで上げる。横・法線方向の成分はそのまま

// (2) 次のframe（Start nerveの最初のstep。Crouch RollとBoostだけ。GP Roll・DirectRollingには無い）
2f目の最初の補助関数（下の説明。`SlopeRollingStartSlideSpeed` 1 と面の法線を渡す）;
velocity += 面の法線（空中なら真上） * 12;              // SlopeRollingStartJumpPower
坂のRoll処理（§11.2.1）;                              // 面から離れる向きに動いているので空中側の分岐:
  //  面に沿った速度を、大きさを保ったまま水平へ組み替え（al::alongVectorNormalH）、
  //  前の面の法線方向の成分を真上へ移し、重力 1.5 を引く
```

- **1f目（Rollへ移るframe）**: Squat（またはRolling）のexeがRollを決めたframeの最後に (1) が走るので、そのframeの移動は「Facing方向だけ床値まで上がった、面に沿った速度」になる。縦のhopはまだ無い。Xiivlerの「horizontal boostは1f目に入るがvertical boostはまだ」と一致。
- **2f目**: (2) で面に沿った速度が同じ大きさのまま水平へ組み替えられ、`12 − 1.5 = 10.5` の上向き速度が入る。Bowser'sの例「frame1 total 38.735、斜面方向26.55°下向き → frame2 同じ38.735のまま水平化、そこから10.5 vertical」は、(1) が面に沿った向きへ上げること、(2) の組み替えが大きさを保つことでそのまま説明できる。10.5になるのは、(2) の最初の補助関数が面の法線方向の成分（接地中の押し付け）を消すためである [Game code 1.0.0]（下の補助関数）。
- **2f目の最初の補助関数** [Game code 1.0.0]（無名 `0x47b228`。`Start` と `BoostStart` の最初のstep、Roll中Jumpの最初のstepで呼ぶ。加算量は命令で確認。Ghidraの疑似Cは加算量を `speed − dot` と出すが、命令では `max(speed − dot, 0)`）:

  ```cpp
  n = 足元の面の法線（接地していなければ真上）;
  velocity = alongVectorNormalH(velocity, 前の面の法線, n);   // 前の面の法線方向の成分を捨て、大きさを保って今の面へ回す
  if (n が 60°（StandAngleMin）より急 = 床でない) {
      d = 坂の下り方向(n)へのvelocityの成分;
      velocity += 下り方向 * max(speed - d, 0);           // 下り成分を speed 以上にする（d<0 なら speed ちょうど）
  }
  // speed: Start = 1（SlopeRollingStartSlideSpeed）、BoostStart（GP Roll）= 30（SlopeRollingSpeedBoost）、Jump = 0
  ```

  前の面の法線方向の成分（接地中の −7 の押し付けを含む）がここで消えるので、その後の `+12` と空中側の −1.5 で縦は**ちょうど 10.5**になる。上の推定どおり。60°以下の普通の坂・平地では「面に沿わせ直す」だけで、1 や 30 は使われない。60°より急な面（壁に近い面）でRollを始めると下り成分が1以上、GP Rollなら30以上、Roll中Jumpでは上り成分が0に切られる。

  元ソース: [bulk `FUN_0047b228`（L76539–76579）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L76539-L76579) / [re100_all.c `exeBoostStart`・`exeStart`（呼び出し）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L7012-L7234) / [re100_all.c `exeJump`（呼び出し）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L7511-L7620)

  RE裏付け: 一致（Crouch Roll 2f目の +10.5 vertical、Bowser's の「frame2 で同じ 38.735 のまま水平化」）。
- 坂の上の1f目の式: Boostなら床値は§11.6の `target`、Facingを面へ射影した向きへ上げる。Xiivlerが30°坂で式を特定できなかったのは、(1) が水平ではなく面に沿った速さ（横成分込みの大きさ `h`）で床値を決め、Facing方向の成分だけを上げるためと考えられる [Game code推定]。
- **GP Roll**（`BoostStart`）: Facing方向の成分を **30**（`SlopeRollingSpeedBoost`）まで上げ、hopは無い。`BoostStart` 中もJump（LJ）はできる。30 step後に `Rolling` へ。
- **DirectRolling系**: 20まで上げてhopなしで `Rolling` から始まる。
- **Rolling中のBoostの入力**: Boostを起こすのはRoll開始と同じ判定（Crouch hold + Y/X押し下げか振り、接地中）。`isTriggerRestartSwing`（振りだけを見る判定）は、起きたBoostが振りかボタンかを分けるのに使う（§11.6）。ボタンと振りが同じframeなら振り扱い。接地していないとRoll入力にならないので、Boostのhopの滞空中は次のBoostを入れられない。
- **着地したframeのBoost（Bela・Intralの「1f目のRoll Boost」）** [Game code 1.0.0（式） / Game code推定（結果の大きさ）]: Rolling中に着地したframeは、exeの最初に坂のRoll処理（地上側）が走って速度が面に沿い（面の法線方向へ −7 押し付け付き）、その後にBoostの判定（`restartRolling`）が走る。`restartRolling` は床値 `target` を**面に沿った速さ** `h`（面の法線で垂直化した長さ）から決めるが、上げる向き `f` は `rs::calcGroundNormalExceptJustLandOrGravityDir` を使うので、**着地したそのframeだけ水平のFacing**になる。

  ```cpp
  h      = |velocity を面の法線に垂直化|;           // 面に沿った速さ
  target = §11.6 の式(h, tier);
  f      = 着地したframeなら 水平のFacing、それ以外は 面に沿ったFacing;
  velocity += f * max(target - dot(velocity, f), 0);
  ```

  Facingが真下りで傾きθ、面に沿った速さ `s` のとき、通常のframeは `dot = s` なので足す量は `target − s`。着地したframeは `dot = s·cosθ − 7·sinθ`（坂の縦成分と押し付けの分が水平成分から抜ける）なので、足す量は `target − s·cosθ + 7·sinθ` になり、**下り坂の縦の速さを残したまま、水平成分だけを `target` まで上げる**。例: θ=30°、s=29、target=29 なら、通常のframeは何も足さないが、着地したframeは水平へ約7.4足し、水平29・縦約−20.6（合計約35.6）になる。次のframeのhopで面に沿った速度が大きさを保って水平へ組み替えられる（§11.4 (2)）ので、坂に沿った速さが通常のBoostより大きく残ると読める [Game code推定]（次のframe以降の補助関数は §11.4 で解析済み）。上り坂（Facingが上り）では `dot = s·cosθ + 7·sinθ` となり、`s(1−cosθ)` と `7·sinθ` が打ち消し合うので、通常のframeとの差は小さい [推定]。
- **frame perfectなBoostでも横へずれる（Xiivlerの「地面の効果が入る1 frame」）** [Game code 1.0.0]: 上の着地frameで走る坂のRoll処理は地上側なので、stickの横成分が効く（坂の上なら坂を横切る向きへ `0.4 × 横成分`、10まで。10°以下の面なら速度に垂直な向きへ同じ係数で、全体35まで）。hopの空中側にはstickの項が無い。したがって**接地は着地の1 frameだけでも、その1 frameのstickの横成分が毎回足される**。横へstickを入れたままBoostを繰り返すと横へずれる、という観測と一致する。

RE裏付け: 一致（「1 frame地面の効果が入る」、「着地frameのBoostが速い」の向き）。§33の「Slope Roll first frame のfull equation」は、Boostのframeについては上の式、hop以降は上の補助関数と §11.2.1 [Game code 1.0.0]。

元ソース: [re100 `exeRolling`（坂のRoll処理 → Boost判定の順）L7277–7411](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L7277-L7411) / [re100 `restartRolling` L7413–7509](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L7413-L7509) / [master PlayerActionSlopeSlideControl.cpp L49–132（地上側のstick・空中側）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerActionSlopeSlideControl.cpp#L49-L132)

元ソース: [re100_all.c `appear`（L6649–6769）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L6649-L6769) / [`exeBoostStart`（L7012–7082）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L7012-L7082) / [`exeStart`（L7153–7234）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L7153-L7234) / [`al::alongVectorNormalH`（L11588–11677）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L11588-L11677) / [master PlayerActionSlopeSlideControl.cpp L122–132（空中側の分岐）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerActionSlopeSlideControl.cpp#L122-L132) / [master NerveKeeper.cpp L17–42（nerve切替とappearのframe）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Nerve/NerveKeeper.cpp#L17-L42)

RE裏付け: 一致（Crouch Roll初速20・+10.5 vertical・1f目にvertical無し、GP Roll 30）。Xiivlerの「frame2で同じ大きさのまま水平化」も一致。

元ソース: [master PlayerActionSlopeSlideControl.cpp L122–132](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerActionSlopeSlideControl.cpp#L122-L132) / [LunaKit RE `state_const_usage.tsv`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/state_const_usage.tsv)

### 11.5 Slope中のRoll tilt interpolation

[Discord観測]

Rollで新しいslopeへlandしてもMario rotationは即surfaceへsnapしない。観測modelでは、**毎frame surfaceとの差の約15%だけ近づく**。

30° slopeなら1f目のtiltは約4.5°。これはRCC/Slope Skew理解に重要。

[Game code 1.0.0] 坂の移動処理（`PlayerActionSlopeSlideControl::update`、Matching）は毎frameの最後に `rs::slerpUpFront(上方向, Facing, SlerpQuatRate, HillPoseDegreeMax)` を呼び、姿勢のupを**接地中は面の法線、空中は重力の逆（真上）**へ寄せる。`SlerpQuatRate` は **0.15**（既定値）、`HillPoseDegreeMax` は45。空中では真上へ毎frame15%ずつ戻る。

[Game code 1.0.0]（`rs::slerpUpFront(actor, up, front, rate, degMax)`）

```cpp
upT    = 真上を up の方へ最大 degMax（45°）だけ回した向き;   // 目標の傾きは真上から45°まで
frontT = front を upT に垂直になるよう組み替えた向き;
q      = slerpQuat(今の姿勢, 姿勢(upT, frontT), rate);       // 姿勢全体を球面補間で rate（0.15）だけ寄せる
姿勢   = (q のup, frontT);                                   // 向き（front）は毎frame目標どおりに置き直し、upだけ補間が残る
```

- 補間は**クォータニオンの球面補間**で、残りの角度が毎frame0.85倍になる（「差の15%だけ近づく」と同じ）。30°の面なら1f目4.5°、2f目8.3°…。
- 目標の傾きは**真上から45°で頭打ち**（`HillPoseDegreeMax` 45）。45°より急な面でもMarioの傾きは45°まで。
- 向き（Facing）は補間せず、その frame の目標（坂のRoll処理が5°/frで回した向き）に置き直す。補間が残るのはupだけ。
- Stand-up・`UnRoll`・`Brake` は別関数 `rs::slerpUp`（同じ 0.15 / 45 を渡す）を使う [Game code 1.0.0]。この関数は今のFacingをそのまま目標の前方向にして `rs::slerpUpFront` を呼ぶだけ（Facingが目標のupとほぼ平行なら、横方向とupの外積を前方向にする）。したがって Stand-up・`UnRoll`・`Brake` でも upは同じ15%/fr・45°上限で面へ寄り、**Facingは回らない**（Roll本体のような速度方向への5°/fr追従は無い）。— 元ソース: [bulk `rs::slerpUp`（L103599–103629）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L103599-L103629)

元ソース: [re100_all.c `rs::slerpUpFront`（L10689–10756）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L10689-L10756)

RE裏付け: 一致（毎frame約15% = `SlerpQuatRate` 0.15、30°で1f目4.5°）。45°の上限は確定。

元ソース: [master PlayerActionSlopeSlideControl.cpp L134–160](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerActionSlopeSlideControl.cpp#L134-L160) / [master PlayerConst.cpp L10–12](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L10-L12)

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

[Game code 1.0.0 / 値はPlayerConst既定値]

Roll再加速の判定はRoll開始からの経過が `SlopeRollingReStartInterval` = **15f** 以上で行う。強さの区分には、振りなら `SlopeRollingReStartSwing` = **0**、ボタンなら `SlopeRollingReStartForce` = **60** / `SlopeRollingReStartCharge` = **40** を閾値として使う。`SlopeRollingReStartAccel` = 6.0、`SlopeRollingReStartMaxAdd` = 3.0。

[Game code 1.0.0]（`PlayerStateRolling::exeRolling` / `exeLand` / `exeUnRoll` / `exeBrake` と `restartRolling`。counterは§11.1.1）

```cpp
// Rolling / Land / UnRoll / Brake の exe（Start・BoostStart・StandUpでは判定しない）
if (Roll入力 && frame >= SlopeRollingReStartInterval /*15*/) {
    swing   = 振りか（同じframeのボタンと振りは振り扱い）;
    charged = swing || sinceCharged >= 60 /*ReStartForce*/ || pressGap >= 40 /*ReStartCharge*/;
    if (charged) { tier = converge(tier, swing ? 3 : 2, 1); sinceCharged = 0; }   // 1段ずつ。ボタンは2まで
    m = charged ? tier : 0;
    frame = 0;
    h      = |velocityの、足元の面に平行な成分|;            // 横成分も含む大きさ
    target = clamp(h + 6*m, 20, max(20 + 3*m, h));      // ReStartAccel 6、ReStartMaxAdd 3、SpeedStart 20
    f      = normalize(Facing を面へ射影);
    velocity += f * max(target - dot(velocity, f), 0);  // Facing方向の成分だけを target まで上げる
    nerve = Start;                                       // 次のframeに +12 のhop（§11.4）
}
```

**chargedの条件**（`ReStartSwing` 0 は振りの閾値で、振りは常にcharged）:

| 入力 | charged になる条件 |
|---|---|
| 振り | 常に |
| ボタン | **前回のRoll入力（ボタン・振りとも。Boostが起きなかった早押しも含む）から41 frame以上**空いている、または**前回のcharged Boost（Crouch Rollならroll開始）から60 frame以上**たっている |

frame数はexe → controlの順から数えたもの [Game code推定: 数え方]。

**段（tier）**: charged Boostのたびに1段上がり、ボタンでは2で止まり、振りなら3まで上がる。tier 3でボタンのcharged Boostをすると2へ下がる。chargedでないBoostは `m = 0` で、tierは変えない。

| 開始 | 1回目 | 2回目 | 3回目以降 |
|---|---|---|---|
| Crouch Roll（tier 0） | 1（White/Gray、23） | 2（Small Yellow、26） | 振り: 3（Large Yellow、29）／ボタン: 2 のまま |
| GP Roll・DirectRolling（tier 1） | 2（26） | 振り: 3（29）／ボタン: 2 | 同左 |

**床値**（`h` は面に平行な速さ）:

| m | `target` |
|---|---|
| 0（unboosted / failed） | `h < 20` なら20、それ以上は `h`（変化なし） |
| 1 | `h < 14`: 20 ／ `14 ≤ h < 17`: `h + 6` ／ `17 ≤ h < 23`: 23 ／ `h ≥ 23`: `h` |
| 2 | `h < 8`: 20 ／ `8 ≤ h < 14`: `h + 12` ／ `14 ≤ h < 26`: 26 ／ `h ≥ 26`: `h` |
| 3 | `h < 2`: 20 ／ `2 ≤ h < 11`: `h + 18` ／ `11 ≤ h < 29`: 29 ／ `h ≥ 29`: `h` |

- 1回のBoostで上がるのは最大 `6m`。Movement Dataの `max(s, 20+3m)` は `h` が十分大きい（m=1なら17以上）ときの形。上り坂などで遅いときは `h + 6m` で頭打ちになる。
- 上げるのは**Facing方向の成分だけ**で、横の成分は残る。Facingと速度がずれていると、合計は `target` より大きくなる（Boost版のQT Roll）。Rollの向きはFacingが速度へ最大5°/frで追従するので、急な坂で速度の向きが変わり続けるとずれが生まれる（§11.7）。
- chargedでないBoost（failed boost）も `frame` を0に戻し、`Start`（hop）からやり直す。速度の得は床20だけで、Stand-upと次のBoostが遠のく。
- **ボタンを早押しすると次が失敗する**: Boostが判定されない時期（`Start` 中、`frame < 15`、空中）のRoll入力でも `pressGap` は0に戻る。ボタンでchargedを取るには前の入力から41 frame空けるか、前のcharged Boostから60 frame待つ。
- Boostの判定frameでは、exeの最初に坂のRoll処理（平地なら0.998倍）をしてから Boost を判定する。`h ≥ target` なら何も足さないので、その frame の減衰だけが残る（§11.9「perfect timingでも1f分のforward decay」と一致）。
- **Roll中Jump（LJ）の着地**: Crouchをholdしたまま走れる角度の地面に着地すると、`Land` nerveに入り `frame = 15`・`pressGap = 40` になる。着地の次のframeからBoostでき、そのBoostはボタンでもchargedで、**tierもJump前のまま**残る [Game code 1.0.0]。着地したframeそのものにRoll入力するとchargedが消える（そのframeはBoostを判定せず、`pressGap` だけ0に戻る）。

元ソース: [re100_all.c `exeRolling`（L7277–7410）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L7277-L7410) / [`restartRolling`（L7413–7508）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L7413-L7508) / [`exeJump`（L7511–7619、着地時の値）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L7511-L7619) / [`control`（L6805–6862）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L6805-L6862) / [master PlayerJudgeStartRolling.cpp L17–35](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeStartRolling.cpp#L17-L35) / [master PlayerInput.cpp L108–127](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerInput.cpp#L108-L127)

RE裏付け: 一致（MonsterDruide1のdecomp model: multiplier 0〜3、`max(h, 20+3m)` と `h+6m` のclamp、Facing方向の不足分を足す）。差異・補足: multiplierは「何回目のconsecutive rollか」ではなく、charged Boostのたびに1段ずつ上がる `tier` で、ボタンは2で止まり、GP Roll・DirectRollingは1から始まる。「chargedでない」はボタンを40 frame以内に再入力した場合（41 frame空けばcharged。60 frameたてば関係なし）。Wiki・Movement Dataの「Motion Roll Boostはfailed boostにならない」「Large Yellowはmotionのみ」と一致。

重要なのは、**この式だけがSlope Roll全体ではない**こと。ground判定、surface normal、`PlayerActionSlopeSlideControl`、first-roll frame、landing時のtilt interpolation等が別に作用する。旧簡易式は本文のcurrent formulaとして使わない。

元ソース: [LunaKit RE `re-batch/player-input/TAS-quickref.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/TAS-quickref.md) §2（ローリング再加速 `0x47bafc` 付近の比較） / [LunaKit RE `re-batch2/player-physics/PlayerConst_table.tsv`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst_table.tsv) / [LunaKit RE `re-batch2/player-physics/README.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/README.md) 「未解決」

### 11.7 Sand Effect / Grounded QT-like Roll

急slope上では一見「Sand Effect」「grounded QT」のような大speed Rollが出る。surface angle、first-frame roll処理、tilt state、boost tierが絡む。Intralは18.9 speed程度から、roll angleがexact90°でなくてもfull roll speedへ達した例を報告したが、**sand/slope context固有**で通常QT Roll一般則にしない。

[Game code推定]（[Game code 1.0.0] の §11.4・§11.6・§11.2.1 からの説明）次の3つが重なると、地上でQT Rollのような加速が出る。

1. Boostは**Facing方向の成分だけ**を `target` まで上げ、横の成分を残す（§11.6）。Facingと速度がθずれていれば、Boost後の合計は約 `√(target² + (h·sinθ)²)`。
2. RollのFacingは速度の向きへ最大5°/frしか追従しない（§11.9）。急な坂では下り方向への加速で速度の向きが変わり続けるので、Facingとのずれが自然に生まれる。
3. Boost後のhop（空中）では35で削られず（§11.2.1）、接地した最初のframeに35へ切られる。

例: `h = 18.9` でFacingが速度と90°ずれたまま振りのLarge Yellow（m=3）を出すと、Facing方向が29、横が18.9のまま残り、合計は約34.6。ずれが90°でなくても `target` と横成分の合成で35近くへ届く。Intralの例（18.9からfull roll speed、角度は90°でない）と矛盾しない。実際の値は、坂のRoll処理の引数（§11.2.1、[Game code 1.0.0]: 坂の上の横成分は毎frame ×0.985、Facingの追従は5°/fr、全体の上限35）とFacingの追従量に依存する。上の3要素による説明自体は [Game code推定]。

### 11.8 Goldfire

[Wiki] <https://smo.wiki/Roll>

**Goldfire**は、Marioがmidair Rolling中に**Rollからstand-upしながらlanding**したとき、slopeにparallelなvelocityをvertical component込みで保持する技。

- downward slopeならvertical componentをslope方向speedへ持ち込み、通常landingより速くなる。
- flat groundでも有用で、Fallingの30 u/fr capとgrounded Rollingの35 u/fr capの両方を避け、高speedをそのまま保持できる。

[Game code 1.0.0]（`PlayerStateRolling::exeStandUp` + `rs::moveInertiaSlide`、§3.3）+ [Game code推定]（これがGoldfireの正体であること）

Stand-up（`StandUp`）は坂のRoll処理ではなく `moveInertiaSlide` で速度を作る。この関数は:

- **空中**: 前方向の減衰も水平の上限も無い。重力1.5（`GravityAir`）と落下上限35だけ。
- **接地したframe**: 速度を「面に沿ったFacing方向」「面に沿った横方向」「面の法線方向」に分け、法線方向を捨てる。前方向は ×0.998、横方向は0（Stand-upの引数）、面へ3押し付ける。**速さの上限は無い**。

```cpp
front = Facing を面に沿うように傾けた向き;              // 下り坂へ向いていれば斜め下向き
v_land = dot(velocity, front) * 0.998;                 // 下りでは = (vH·cosθ + vDown·sinθ) · 0.998
```

Rollは空中でもCrouchを離せばStand-upに入れる（Stand-upの条件に接地が無い、§11.9）。空中のStand-upは落下stateではないのでFallingの水平30 capを受けず、着地しても坂のRoll処理の35 capを通らない。下り坂へFacingを向けて着地すると、落下速度のうち面に沿う分（`vDown·sinθ`）が前方向の速さに加わる。これがWikiの「slopeにparallelなvelocityをvertical込みで保持」「30と35のcapを避ける」にあたる [Game code推定]。Facingと速度がずれていると横方向の分は着地で失う。`UnRoll`・`Brake`（§11.9）も同じ関数なので、同じ着地の挙動になる。

元ソース: [re100_all.c `exeStandUp`（L8028–8090）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L8028-L8090) / [`rs::moveInertiaSlide`（L11134–11203）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L11134-L11203) / [master PlayerActionVelocityControl.cpp L10–76](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerActionVelocityControl.cpp#L10-L76)

**Goldfire Detach / Double Goldfire**等はDiscord研究で応用例があるが、統一した現行mechanic名・一般条件はまだ整理中。歴史的motion input cooldown値を現行仕様へ混ぜない。

[Discord研究 Intral / Xiivler 2026-10-13 / 要再検証] 通常のgoldfire地点ではgoldfire detachが出せなかった（Intral）。必要な坂の急さは分からず、改造stageで試す価値がある。Xiivler: 坂の曲率も関係するかもしれない。坂ではH velocityが誤解を招くのでobserved velocity（§2.2）を見ること。坂から早く離れるほど、坂に平行な速度を水平へ変えられる。

[Discord観測 Bela 2026-09-12] 意図せずcrouchの後に大きく加速した例を、Intralは「goldfireに見える」とした（動画のみ、条件の整理なし）。

元ソース: Discord `wip-showcase` 2026-10-13（Intral `1559605618887626783` `1559605686667579403` `1559605757996048416`、Xiivler `1559640794959188021` `1559641518904451097` `1559641983331471414`）/ `smo-research` 2026-09-12（Bela `1548383222356774963`、Intral `1548390267755692114`）

### 11.9 Roll steering / ledge / exit

[Wiki]

- Roll steering: sideways velocity additionは **`0.4 * stickRadius * sin(velocityAngle - stickAngle)` u/fr**。iceでは最大0.6。Velocity Angle変化へFacingが追従し、最大約 **5°/fr**。
- backward stickをholdしてもRoll自体のslowdownは発生しない。
- ledgeを出るとvY **-7 u/fr**を1または2f保持し、その後gravity **-1.5 u/fr²**。直前frameにfeet centerがまだledge上なら2f、より外なら1f。RC可能な最後のframeもこの区間に対応。
- Crouch releaseでRoll stand-up。stand-upは10fで、その間rotate / Jump / CT不可。speed decayはRoll同様0.2%/fr、into-ground velocityは7ではなく3。
- stand-up開始可能まで: GP/SP Roll **33f**、Crouch Roll **47f**、Roll Boost **46f**。
- flatでforward speed <17ならRollからCrouchへ戻る。→ コード上の過程は下の「Rollの減速終了」[Game code 1.0.0]。
- Roll Boostは**button inputと同frame**に発生する珍しいaction。
- Motion Roll Boostはfailed boostにならず、Large Yellow（29 floor）はmotionでのみ取得。
- subsequent boost最短intervalは15fだが、flatではairtimeの都合で通常16〜17f。15fはupward slope等で可能。
- speedがboost floorより高い場合、perfect timingでもboost開始時に**1f分のforward decay**を受ける。flatでLarge Yellow floor 29より速いなら、その開始frameに0.2% decay。

**Rollの減速終了** [Game code 1.0.0]（`isStartRollingBrake` / `exeUnRoll` / `exeBrake`）は3段で進む。

1. **開始条件**: 面が「slide終了」扱い（接地していて面から離れる向きに動いておらず、傾き ≤ `SlopeSlideAngleEnd` 10°）、直前の坂処理の**面に平行な速さ（横成分込み）≤ 17**（`SlopeRollingSpeedEnd`）、`frame ≥ 45`、強制Roll床でない。→ `UnRoll`
2. `UnRoll`（5 step、`SlopeRollingUnRollFrame`）: 前方向 ×0.998、Facingに対する横方向の速度は0、`RollingEnd` animation。→ `Brake`
3. `Brake`: 前方向 ×0.95/fr（`SlopeRollingEndBrake`）、横は0。面に平行な速さが **10以下**（`SlopeRollingEndBrakeEndSpeed`）になったframeにCrouch（Squat）へ。そこからCrouch Slide（§3.3、5%/fr、3.5で停止）が続く。`Brake` 中に地面から離れるとRoll stateが終わる。

`UnRoll`・`Brake` の間もBoost・Stand-up・Jump（LJ）は判定されるので、減速が始まってもBoostで `Start` へ戻せる。Crouch Rollの最初の45 frameは、17以下でもこの減速に入らない。

元ソース: [re100_all.c `isStartRollingBrake`（L7237–7274）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L7237-L7274) / [`exeUnRoll` / `exeBrake`（L7748–8025）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L7748-L8025) / [`rs::isOnGroundSlopeSlideEnd`（L11487–11526）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L11487-L11526)

RE裏付け: 一致（17でCrouchへ戻る）。差異: 閾値は「< 17」ではなく「≤ 17」で、forward成分ではなく面に平行な速さ全体。すぐCrouchになるのではなく、5 frameの `UnRoll` と、10まで5%/frで減る `Brake` を経る。

[Game code 1.0.0]（master `PlayerActionSlopeSlideControl::update` の「slide終了」扱いの面の分岐と向きの処理）+ [Game code 1.0.0]（Rollingの引数、§11.2.1。以前は [Game code推定]）

```cpp
// 平地（約10°未満）
vPlane *= 0.998;                                        // SlopeRollingBrake（iceは0.999、§11.2.1）
side    = cross(面の法線, normalize(vPlane));             // velocityに垂直な横方向
vPlane += side * dot(side, stick) * 0.4;                // = 0.4 · r · sin(角度差)。35を超えない範囲で
v = limitLength(vPlane, 35);  velocity = v - 法線 * 7;
// 向き（坂でも同じ）
Facing を水平velocityの向きへ、1frameに最大 5° 回す;   // SlopeTurnDegree
姿勢のupを面の法線へ SlerpQuatRate 0.15 で寄せる（最大45°）;
```

- steeringは「velocityに垂直な成分」だけを足すので、stickを後ろへ倒しても減速しない（Wikiと一致）。stick長 `r` と角度差の sin に比例し、係数0.4（iceは `SlopeRollingSideAccelOnSkate` 0.6、[Game code 1.0.0] §11.2.1）。
- Facingの追従は最大 **5°/fr**（`SlopeTurnDegree`）。
- 接地中は毎frame法線方向へ **7**（`GravityMove`）押し付ける。Roll stand-upが3なのは、stand-upが `Gravity` 3 を使うため（`exeStandUp` が読む定数）。

元ソース: [master PlayerActionSlopeSlideControl.cpp L56–83・L116–160](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerActionSlopeSlideControl.cpp#L56-L160) / [master PlayerConst.cpp L6–12・L62・L156](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L6-L62)

RE裏付け: 一致（0.4·r·sin、後ろstickで減速なし、5°/fr、7と3）[Game code 1.0.0]（Rollingの引数、§11.2.1）。

Rollingが読む定数のうち、最低継続frameは `SlopeRollingFrameMin` **45**（Crouch Roll・Rolling中の判定・stand-up判定で読む）と `SlopeRollingFrameMinBoost` **30**（GP Rollの開始 `exeBoostStart` で読む）。Crouchへ戻る閾値17は `SlopeRollingSpeedEnd`（`isStartRollingBrake` で読む）。

[Game code 1.0.0]（`PlayerStateRolling` の各exe。counterは§11.1.1）

Stand-upは「Crouchを離している」「`frame ≥ SlopeRollingFrameMin` 45」「立てる（天井判定と推定）」「強制Roll床でない」の全部で始まる。判定するのは `Rolling`・`Land`・`UnRoll`・`Brake` だけで、Crouch Rollの `Start` とGP Rollの `BoostStart` の間はできない。**接地は条件に無い**ので空中でも立てる（§11.8）。

| 開始 | `frame` の初期値 | 最初に立てるframe | Wiki |
|---|---|---|---|
| Crouch Roll | 0（Rollへ移ったframeの最後に0） | 移ったframeの46 frame後。Crouch入力はその1 frame前が最短（§3.3）なので、Crouch入力から47 frame後 | 47f |
| Roll Boost | Boostのframeに0（同じframeのcontrolで1） | Boostのframeの45 frame後（Boostのframeを1 frame目とすると46 frame目） | 46f |
| GP Roll | 45 | `BoostStart` の30 step（`SlopeRollingFrameMinBoost`）の後に `Rolling` に入った最初のframe = 移ったframeの32 frame後（33 frame目） | 33f |

GP RollのBoostも同じframe（32 frame後）から判定される（Wikiの「代表的に32f後」と一致）。Crouch RollのBoostは `frame ≥ 15` かつ `RollingStart` animationが終わってから（Wikiの16f）。差の1〜3 frameは、counterが増えるのがexeの後であることと、Crouch Rollでは移ったframeにcounterが進まないことで説明できる [Game code推定: frameの数え方]。

Stand-up中（`StandUp`）の速度処理は `moveInertiaSlide`（前方向0.998＝`SlopeRollingBrake`、横は毎frame0、接地中の押し付け `Gravity` 3、空中は `GravityAir` 1.5・落下上限35）。Wikiの「0.2%/fr、into-ground 3」と一致。**Facingに対する横方向の速度は最初のframeで0になる**（Wiki記載なし）。stand-upが10fなのは `RollingStandUp` animationの長さと推定 [Game code推定]。 → [romfs 1.3.0] `RollingStandUp` は **9frame**（`ObjectData/PlayerAnimation.szs` 内 `PlayerAnimation.bfres` のskeletal animationのframe数）で、step 0〜9 の **10f** と一致。`exeStandUp` はanimation終了で終わり、Rollのanimation再生速度の調整（`updateRollingAnimFrameRate`）は `StandUp` では呼ばれないので、速さで長さは変わらない [Game code 1.0.0]。RE裏付け: 一致（stand-up 10f）。

`SlopeRollingUnRollFrame` 5、`SlopeRollingEndBrake` 0.95、`SlopeRollingEndBrakeEndSpeed` 10 の用途は上の「Rollの減速終了」、`SlopeRollingStartSlideSpeed` 1（60°より急な面でだけ使う下り成分の下限）は §11.4 [Game code 1.0.0]。

元ソース: [re100_all.c `exeRolling`（L7277–7410）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L7277-L7410) / [`exeBoostStart`（L7012–7082）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L7012-L7082) / [`exeStandUp`（L8028–8090）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L8028-L8090) / [`control`（L6805–6862）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L6805-L6862)

RE裏付け: 一致（33f / 46f / 47f は 30 / 45 と counter の進み方で説明できる）。

元ソース: [master PlayerConst.cpp L163–189](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L163-L189) / [LunaKit RE `state_const_usage.tsv`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/state_const_usage.tsv)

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

RC後に空中CT → 落下 → 着地frameにCTして速度を保つ使い方は Framethrow（§8.12）。 [要再検証]（空中CT後の落下は SpinCap 内の Fall で、着地frameのCTは通らない。§8.12）

### 12.2 IRC

GP/SP Roll開始直後など、Rollへ入ったほぼ直後にRCするsetup。Roll開始初速とGrounded CT redirectを使う。

### 12.3 Edge RC / RCV

RCVという語はcommunityでEdge RC全般へ広く使われることがあるが、本来は**vectored Edge RC**。用語集ではこの意味を優先する。

RCVの核心:

1. Roll momentumを持つ。
2. ledge/ground境界でGrounded CT redirect。
3. FacingとVelocityを大きく分離。
4. airに出た後Vectoringでsideways speedを積む。

**hookの正体** [Game code 1.0.0（切り替え） / Game code推定（hookとの対応）]: 地上CTは最初の15 frame（`SpinBrakeFrame`、step 0〜14）は `rs::moveInertiaTurn` で慣性のまま動き、**step 15 から走りと同じ地上移動（`PlayerActionGroundMoveControl`）へ切り替わる**（§9）。地上CTの地上移動はvelocityの追従モードを有効にしないので [Game code 1.0.0]（`PlayerStateSpinCap` のconstructor、§3.1.1 の追記の表）、step 15 以降は**古い向きの横成分を残さず**、毎frame速度を「速さ `s` × 旋回後のFacing」に作り直す（古い向きの横成分を通常30%残すのはRunの場合、§3.1.2）。加速も平均加速の式ではなく一定の 14/40 = 0.35/frame。したがって **step 15 で速度の向きがFacing（＝投げ方向とその後の旋回の結果）へ一気に寄る**。これがRCの「hook」と読める。

RE裏付け: 差異（地上CTはRunと違い、古い向きの横成分を残さない）[Game code 1.0.0]。
元ソース: [LunaKit Ghidra 1.0.0（`PlayerStateSpinCap` のconstructor）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L78380-L78454)

- velocityがFacingの前側（90°未満）なら速さは保たれ（14超なら7/60ずつ減る）、後ろ側（90°超）なら目標0として1 frameで14減る（§3.1.1の表）。§3.11の「sharp RCのhook時、通常は14 u/fr失う」はこの後ろ側の場合と一致する。Movement Dataの81°（§12.6）とXiivlerの「約81°」は、この90°の境目の手前で最も横へ曲げられる角度として整合する [Game code推定]。
- 投げ方向がvelocityから約5°しかずれていなければ、step 15で向きが変わる量も小さい（hookがほぼ無い）。[Game code 1.0.0] step 0〜14の接地時はFacing方向の成分だけを0.95倍し、逆入力判定にかからなければ速度方向をstick側へ最大5°/frame回す（§9.0.1）。Facingの追従率は0.15 [Game code推定]。Xiivlerの「hook前の各frameで回せる」は RE裏付け: 一致。
- §3.11 の「hookのframeにbrakeすると1.4 u/frしか失わない」は、Run の Brake nerve ではなく**地上CT自身の地上移動（step 15以降）の brake の枝**で決まる。この枝は速度の向きを保ったまま `14 / BrakeFrame 10 = 1.4` だけ減らす（§3.11 の追記 [Game code 1.0.0]）。Wikiの「そのframeにbrakeする」と入力の対応、およびほかに経路が無いという判断は [Game code推定]。Brake nerve（`rs::moveBrakeRun`）の減速も常に1.4である [Game code 1.0.0]（§3.11）。

  **step 15（hook）の frame には、どの種類の地上CTでも Mario はまだ地上CT の state にいる** [romfs 1.3.0 + Game code 1.0.0]。地上CT（`PlayerStateSpinCap::exeSpinGround`）は最初のframeに `PlayerSpinCapAttack::startCapSpinAttack` で `SpinCapStart` 系の anim を始め、**`PlayerAnimator::isAnimEnd` かつ帽子の回転攻撃が終わった（`isCapSpinAttack` が偽）frame に state を終える**。その間の地上の取り消し先（`exeSpinCap`、`isEnableCancelGround` 成立後）は HipDrop・Squat（立てないとき）・崖つかまり・Jumpの先行入力・水・Pole・天井などで、Run へ移るのは水面走り（`PlayerJudgeStartWaterSurfaceRun`）のときだけ。Run state は CT が終わった後の `setNerveOnGround` から入り、`appear` は常に Run nerve から始める（Brake へは次の `exeRun` の判定で入る、§3.11）。

  anim 名は投げの種類から作られ（`%s%d%s` 形式、無名関数 `0x464c88`）、長さは次のとおり（romfs（1.3.0）`ObjectData/PlayerAnimation.szs` の `PlayerAnimation.bfres`。`ActionAnimCtrl.byml` に `SpinCapStart*` の項目は無く、anim の差し替え・速度指定は無いので、速度は既定の1倍 [Game code推定]）。

  | 地上CTの種類 | anim 名 | frame数 | step 15（hook）との関係 |
  |---|---|---:|---|
  | ボタン 1投目 | `SpinCapStart` | 22 | CT 中 |
  | 振り 1投目（左右） | `SpinCapStartLeft` / `Right` | 17 | CT 中（終わりは step 16 前後） |
  | 2投目 | `SpinCapStart2Left` / `Right` | 32 | CT 中 |
  | 3投目 | `SpinCapStart3Left` / `Right` | 42 | CT 中 |
  | 上下投げ（転がし投げ） | `SpinCapStartDoubleUp` / `Down` | 26 | CT 中 |
  | 回転投げ（Spiral） | `SpinCapStartDoubleLeft` / `Right` | 44 | CT 中 |

  （参考: 同じ bfres に `SpinCapStartRolling` 22・`SpinCapStartLong` 22・`SpinCapStartCapCatch` 20 もあるが、`0x464c88` はこれらの名前を作らない。使う所は未確認。）

  最も短い振りの1投目でも 17 frame なので、step 15 より前に地上CTは終わらない。振りの RC（17 frame）では、CT の state が終わるのは hook の 1〜2 frame 後。
  元ソース: romfs（1.3.0）`ObjectData/PlayerAnimation.szs` の `PlayerAnimation.bfres` / [LunaKit Ghidra 1.0.0（`exeSpinCap` の取り消し先）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L34341-L34537) / [LunaKit Ghidra 1.0.0（`exeSpinGround` の終わり）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L9357-L9422) / [LunaKit Ghidra 1.0.0（`PlayerStateRunHakoniwa::appear`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L8111-L8190) / [LunaKit Ghidra 1.0.0（`exeSpinGround`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L9357-L9422) / [LunaKit Ghidra 1.0.0（`startCapSpinAttack`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L65543-L65577) / [LunaKit Ghidra 1.0.0（anim 名を作る `0x464c88`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L13557-L13633)

[Discord観測 Xiivler / Intral 2026-10-06] hookを小さくしてhook後に横へholdすると、同じ着地速度角のまま前の距離が伸びる。Intralが試して1f短縮。button RCは理想的でない（motionの振りで投げた方がよい）。

元ソース: [re100 `updateSpinGroundNerve` L9522–9619（15 frameの分岐と地上移動への切り替え）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L9522-L9619) / [re100 `updateNormalMove` L1402–1493・L1536–1606](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L1402-L1606)

[Discord研究 Xiivler / Intral 2026-10-04〜06]（線取り、地形依存）

- 坂の上からではなく**坂の途中からRC**すると、角を大きく削れる（Xiivler）。
- Bowser'sのstairのQT roll: bridgeからのslopeboostでIntral 30.42、Xiivler 31.71。
- Intral: Bowser'sで最初の段を飛ばすのは、そうしないと線が悪い（RCの角度が >135° になる、飛ばせば116°）ため。

元ソース: Discord `wip-showcase`（Xiivler `1556887101553909772` `1556357819769557033`、Intral `1556355479930671205`）

### 12.4 RCJ

RC後すぐJump。Grounded CTがFacingを変えても、Jumpが元momentum方向を保つ性質を利用。

### 12.5 Motion RC

[Wiki] <https://smo.wiki/Roll_cancel>

Motion ThrowもGrounded CT redirect ruleを使い、redirect physics自体はstandard RCと同じ。motion inputには**small input delay**があるため、A/Bより少し早めにmotionを入れる必要がある。2PではCT buffer不可とmotionのtiming不精度が重なり難しい。

- **Motion RCJはstandard RCJより5f早くJump可能**。
- **UTRC**はCappyが周囲objectへ不要interactionするのを避けたい時に有用。
- Movement Dataのgrounded motion throwではJump/GP可能が8fで、standard Singleより短い。

[Game code 1.0.0]

- motion inputの「small input delay」は振り判定の仕組みで説明できる: ゲームは加速度の大きさの**6f移動平均がピークに達したフレーム**を振りとするため、加速度を入れたフレームでは成立せず、上昇が止まった次以降のフレームで成立する（§25.2.1）。現行TSV-TAS-2のmotion macroを1fだけ入れた場合は**ちょうど1f後**。
- 5f早いJumpは、振りの投げフレーム7とボタンの投げフレーム12の差（PlayerConst既定値）。

[Wiki] Roll cancel <https://smo.wiki/Roll_cancel>（rev 10864）/ Grounded cap throw <https://smo.wiki/Grounded_cap_throw>（rev 11068）: 「motion inputにはslight delayがある」「motion throw後は通常CTより**5f早くJump**できる」の2点のみ記載。delayのframe数・振り判定の仕組みは**Wiki記載なし**。→ code（6f移動平均のpeakで成立、macro 1f入力なら1f後／投げframe 7 vs 12）と矛盾なし。

元ソース: [LunaKit RE `JoyPadAccelPoseAnalyzer.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/JoyPadAccelPoseAnalyzer.md) §2.5 / [LunaKit RE `re-batch/analyzer/sim_result_default.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/analyzer/sim_result_default.md) （1fだけ入れたmotionが1f後に成立） / [LunaKit RE `re-batch/player-input/CapThrow.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/CapThrow.md) §2.3 / [LunaKit RE `README.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/README.md) §7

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

[Discord観測 Xiivler 2026-10-24] RC→spinpoundでは約81°横へ投げるのがよい（坂で変わる）。Movement Dataの81°と一致。

---

## 13. Quickturn Roll

[Wiki] <https://smo.wiki/Quickturn_roll>

Roll開始時の処理は §11.4（[Game code 1.0.0]）。

### 13.1 原理

[Wiki] <https://smo.wiki/Quickturn_roll>

Quickturn Roll（= **sideways crouch roll**）の定義は、**Facingとhorizontal Velocityがずれた状態でCrouch -> Roll**すること。名前に反して**Quickturn actionそのものとは直接関係しない**。

Roll開始時、Facing方向forward componentが20未満なら20へbumpされ、Facingにperpendicularな既存velocityは維持される。そのため最大gainはFacingとVelocityが約90°のとき。

RE裏付け: 一致（[Game code 1.0.0] `PlayerStateRolling::appear`、§11.4の(1)）。Facing方向の成分だけを20まで上げ、Facingに垂直な成分は変えない。ただし「Facing方向」は**足元の面に沿ったFacing**（着地したそのframeだけは水平面）で、20は面に沿った速さ。Roll Boostも同じ形で、Facingと速度がずれていればBoostでも同じ得がある（§11.6）。

ただしRollまでに最低1f Crouch decayを受ける。

- normal: forward **-5%**、sideways **-7%**。
- ice: forward **-1.5%**、sideways **-2.5%**。
- non-iceでstick non-neutralならsideways velocityはforwardの半分へhard capされやすいので、通常はCrouch frameで**neutral**が必要。RE裏付け: 一致（§3.3、[Game code 1.0.0] `rs::moveInertiaSlide`）。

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

[Discord研究 2026-10-05〜06] 上限が実用を決める例:

- 落下の上限30 u/fr（§11.8「Fallingの30 u/fr cap」）を超えている状態では、2回目のQT rollは効かない（Xiivler）。PlacidMinkは2Pでは jump / turnip / seed / rock からのQT rollばかりなので上限を忘れていた。
- Intral: 33→35は無理。stairのQT rollで37を夢見たが、grounded Rollingの35上限（§11.2.1）に当たる。
- RCBは必ずしもRCより速くない（Xiivler）。
- rocketのuncapture後は、地上の上限14 u/frまで加速してからspinする（Xiivler）。

RE裏付け: 一致（Rollの35は接地中の `SlopeRollingMaxSpeed`、§11.2.1。落下30はMASTERの既存記述）。

元ソース: Discord `wip-showcase` 2026-10-05〜06（Xiivler `1556889558828978257` `1556890181951422466` `1556713674704425036` `1556761471889834047`、PlacidMink `1556889741000187915`、Intral `1556890184350572566`）

### 13.3 近似式

normal ground / neutral前提のderived approximationとして:

`V_roll ≈ sqrt(max(20, 0.95 V cosθ)^2 + (0.93 V sinθ)^2)`

のようなモデルを使ってきた。これは「Crouch/transitionのcomponent lossを近似」したものなので、surface/ice/first-frame slope処理へそのまま適用しない。

RE裏付け: 一致（[Game code 1.0.0] §3.3のCrouch Slide 1frame + §11.4の(1)）。近似式は「Crouchの最初のframeの処理（≤14なら1.2倍、後ろ向き成分の除去）を受けず、Crouch Slideを1frame（前0.95・横0.93、neutral）受けてからRoll」の場合にあたる。厳密には:

- Crouchの最初のframeに地面平行速度が14以下で前向き成分が正なら全体が1.2倍され、後ろ向き成分（θ > 90°の分）は消える（§3.3）。
- Crouch Slideの横の減衰0.93は**横方向のstick成分が約0.11未満**（stick dead zone）のときだけ。stickを入れると減衰しない代わりに前の半分でhard capされる（§3.3）。
- Rollの20は**面に沿った**Facing方向の成分で、坂の上では水平の20ではない（§11.4）。

### 13.4 TurnPoint visualizer note

[Discord 2025-10-19]

XiivlerのQT Roll Desmos: <https://www.desmos.com/geometry/jp921xkloz>

Visualizerの「velocity before Mario crouches」は**TurnPoint中のvelocity**を意味し、Moving Pivotに入る際の**1.4 u/frを手動で引く**必要があるという説明があった。Iceでは定数が違うため、1.4を全surfaceへ普遍化しない。

### 13.5 Moving Pivot と QT Roll の実測

[実測 1.0.0] yuzu + LunaKit、改造 BikeSteelExStage の平地。40f 前進して B を 1f、さらに 21f 前進し、着地直前の 5f は強さ 0.25・91° で Facing を回す。f100 の Run で速度 14、f101 に 12.6 u/fr。f102 の AB 角だけを変え、f103 に ZL、f104 に ZL＋Y を入れる。両 frame の stick は neutral。

| f102 の AB | STAS の stick (X, Y) | f103 Squat の角度差 | f104 Roll 初速 |
|---|---|---:|---:|
| 226.703125° | (−22470, −23848) | 90.000283° | 23.17998 |
| 226.70529° | (−22470, −23849) | 89.999916° | 24.44849 |

RE裏付け: 一致（§3.3・§13.3）。速度 12.6 は 14 以下で、前向き成分が正の側では横成分にも 1.2 倍が掛かる。隣接する整数入力で初速が約 1.27 u/fr 変わった。90° ちょうどは未計測。角度差は Facing と水平速度方向のなす角で、AB の入力角とは区別する。

元ソース: [入力角の二分探索](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/78d8e73/research/qt-roll/binary.csv)、[単体入力](research/qt-roll/qtPivot.tsv)、[後続 11f の変位](research/qt-roll/exit.csv)

#### 13.5.1 Spinpound RCV からの接続と前進距離

[実測 1.0.0] Bike EX の落差 2000u。Spinpound 着地で f49 から向きを決め、f54 に ZL＋Y＋m-u、f55 に B。SpinCap の f55・56 とも 29.94 u/fr。中央入力では f126 に強さ 0.11 で旋回を始め、f138 の Run で角度差 100.17°、f140 に ZL、f141 に ZL＋Y で初速 37.018。旋回を 1f 遅らせると角度差 94.23° で f139 に速度方向が Facing に揃い、初速は 30.514 になる。RE裏付け: 一致（§6.2 の Moving Pivot の 95° 条件）。

同じ初速の RCV でも、Roll の目標方向に合わせて助走を斜めにすると、その間の前進距離が短くなる。各落差で開始点を揃え、Roll 後は ZL のみを保持した。前進距離は開始地点から目標軸への射影、横ずれはその直交成分の絶対値。

| 落差・目標方向 | f49 の AB | Roll 開始・初速 | 比較 frame | 前進距離 | 横ずれ |
|---|---:|---|---|---:|---:|
| 400u・−X | 159° | f96・31.523 | f144 | 2676.3u | 437.1u |
| 400u・−X | 139.022° | f95・33.039 | f144 | 2536.9u | 791.5u |
| 2000u・−Z | 92.2° | f142・35.935 | f190 | 4394.48u | 134.98u |
| 2000u・−Z | 89.34° | f142・35.459 | f190 | 4390.22u | 0.09u |

400u の 8 試行では f110 で旋回約 10°、f125 で 15°、f144 で 21° が先頭。2000u の表の 2 例は f158 でともに 35 u/fr に揃った。各値はこの入力と地形での比較で、別の落差には着地時刻の調整が要る。

元ソース: [Spinpound RCV の入力](research/qt-roll/spinpound-rcv.tsv)、[旋回と ZL の 1f 差](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/92d963f/research/qt-roll/bike-link.csv)、[400u の 8 試行](research/qt-roll/bike-arc400.csv)、[2000u の比較](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/34678f3/research/qt-roll/bike-arc2000.csv)

#### 13.5.2 落差別の到達予測と実測

[実測 1.0.0] DevTestShapesStage の平らな Cube から +X に進む。600・800・1000u の各 6 試行は f55・56 が 29.94 u/fr。冒頭の待機 10f を除いた共通の frame で比較する。落差と Roll 開始 frame ごとに f49 の AB 角から位置・速度・入力角を二次回帰し、到達時の横ずれ上限内で目標距離を初めて越える frame を探した。学習から外した 3 入力は、順に 2221u / 2500u / 2600u に f129 / f139 / f142 で到達し、予測と一致した。

200u は学習範囲外。400・600u の回帰式から外挿し、目標 2000u・許容横ずれ ±500u で f122 と予測したが、実際は f84 に接地し f85 の角度差が 79.78° で Pivot 不成立。f139 までに届かなかった。弱入力開始を f83 から f82 へ前倒しし、以降も 1f 早めると角度差は 103.36°。さらに f87・88 を AB 301.86° に合わせると f89 に 30.656 u/fr・89.996° で Roll に入り、f121 に前進 2001.16u、横ずれ +264.56u。これは実測を使った補正後の結果。

元ソース: [探索モデルと検証条件](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/e4fabbb/research/qt-roll/README.md)、[600〜1000u の記録](research/qt-roll/grid-arc.csv)、[200u の予測と補正](research/qt-roll/grid-200-check.csv)、[補正後の入力](research/qt-roll/qt200.tsv)

---

## 14. RCB / Shirane Bounce

[未RE] RCB・Shirane の個別 setup の解析状況は以下のとおり。CB の判定は §10.2.1（[Game code 1.0.0]）、偽シラネの成立条件と再現結果は §10.4〜§10.4.2、落下型・Dive 型 SB との実測比較は §10.4.1 を参照。RCB・Shirane の各setupの数値（RC速度の保持、WJへのつなぎ）は Mario の移動側で、この章の範囲では判定以外は [未RE] のまま。Shirane で「CB → WJ」の後は、WJ のflagが立つので次のCBは Cappy 側で拒否される（§10.3.1）。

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

坂の上のRoll・slope slideの速度は §11.2.1・§15.0 で確認済み（Decomp master）。Jumpfireは連続接地からRunへ移る経路が候補（§15.2、[Game code推定]）。Divefireは [未RE]。

### 15.0 slope slide（`Slope` state）

[Game code 1.0.0]（master `PlayerStateSlope` / `PlayerJudgeSlopeSlide` / `PlayerJudgeForceSlopeSlide` / `PlayerActionSlopeSlideControl`、すべてMatching）

**開始**

- 強制slide床（force slide code）: 入力に関係なく、着地（`setNerveOnGround`）や Wait / Run / Squat / Rolling / Dive / 空中の各stateから入る（captureを除く）。
- 強制でない坂: 「接地中に **Crouch button（ZL/ZR）をhold** し、足元が『slide開始』扱いの坂（`rs::isOnGroundSlopeSlideStart`。`SlopeSlideAngleStart` **26°** を**超える**面（または床でない面）。velocityが面から離れる向きなら偽 [Game code 1.0.0]、§2.7の表）」という判定 `PlayerJudgeSlopeSlide` はあるが、**どのstateも使わない** [Game code 1.0.0]。`initPlayer` で作られて actor に保持されるだけで、PlayerActorHakoniwa の関数・各stateからは**更新も判定もされない**（`movement` が毎frame更新するjudgeの組にも入っていない）。`PlayerJudgeSlopeSlideRun` は constructor の呼び出し元が decompile 済みの範囲に無く、`rs::isOnGroundSlopeSlideStart` を呼ぶのも `PlayerJudgeSlopeSlide::update` だけ。したがって1.0.0の通常のMarioでは、**Crouch holdで強制でない坂を滑り始める判定は使われていない**。Wait / Run / Squat から Slope へ移るのは強制slide床（`PlayerJudgeForceSlopeSlide`）だけである。（decompでも名前の無い小さな関数のうちPlayerの2つは未decompileなので、そこからの参照は否定できない [Game code推定]。）
  元ソース: [LunaKit Ghidra 1.0.0（`initPlayer` で作るだけ）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L28728-L29937) / [decomp `PlayerJudgeSlopeSlide.cpp`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeSlopeSlide.cpp#L18-L23)

  - [Game code 1.0.0]（`PlayerJudgeSlopeSlideRun::update`）別の判定 `PlayerJudgeSlopeSlideRun` は、**強制slide床**、または「**Crouch hold** かつ『slide開始』扱いの坂（26°超）で、水平の速度が0か、坂の下り側を向いている（水平速度と面の法線の水平成分の内積 ≥ 0）」で成立する。上り方向へ走っている間はCrouchを押しても成立しない。名前からRun中の判定と考えられるが、どのstateが読むかは未確認 [Game code推定]。— 元ソース: [bulk `PlayerJudgeSlopeSlideRun::update`（L60964–61019）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L60964-L61019)
- 入った瞬間: 強制slide床ならvelocityを下り方向の直線上へ射影（下り方向が無ければ0）。下り方向の速さが5未満なら**5まで足し**、全体を **22** に制限する。

**毎frame**（案D1と同じ関数を、次の値で呼ぶ）

| | 通常の坂 | 強制slide床 |
|---|---:|---:|
| 下りの加速 | **0.3**（`SlopeSlideAccel`。角度に依らない） | 同じ |
| 上りへ動いているときの下り方向成分 | ×0.9（`SlopeSlideBrake`） | ×0（**上りの動きは即消える**） |
| 上限 | 22（`SlopeSlideMaxSpeed`） | 同じ |
| 横加速 / 横の減衰 / 横の上限 | 0.6 / ×0.98 / 10 | 0.2 / ×0.96 / 3 |
| Facingの追従 | 5°/fr（`SlopeTurnDegree`） | 15°/fr（`SlopeSlideForceTurnDegree`） |

Rollと違い、stickを上りへ倒しても下りの加速は弱まらない（`against` が0）。

**終了**

- 「slide終了」扱いの面（`SlopeSlideAngleEnd` **10°以下**の床。接地 かつ velocityが面へ向いているとき [Game code 1.0.0]、§2.7の表）の上で、state開始から **30 frame**（`SlopeForceFrame`）以上たち、かつ水平の速さが **3以下**（`SlopeSlideSpeedEnd`）。
- または、30 frame以上空中にいた後に「slide終了」扱いの面へ着地したframe。
- slide中にJumpすると Vault（§3.11、Jump stateの種別）。slide中のRoll開始（案D5）も可能。

slope slide stateはCB flagを戻さない（案A1）。

元ソース: [master PlayerStateSlope.cpp L29–58（開始）・L79–143（毎frame・終了）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateSlope.cpp#L29-L143) / [master PlayerJudgeSlopeSlide.cpp L18–23](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeSlopeSlide.cpp#L18-L23) / [master PlayerActionSlopeSlideControl.cpp L84–121](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerActionSlopeSlideControl.cpp#L84-L121) / [master PlayerConst.cpp L147–162](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L147-L162) / [LunaKit RE `exe_flows.md` L107–121（Slope / Wait の判定順）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/exe_flows.md#L107-L121)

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


Jumpfireに関係する処理は、着地したframeのRun / Wait（`PlayerStateRunHakoniwa`、`PlayerActionGroundMoveControl::updateNormalAndSnap`）と、面の間でvelocityを組み替える `al::alongVectorNormalH` である（どれも decomp master で NotDecompiled、Run側の内容は下の [Game code 1.0.0]）。Divefire（Dive着地）は Dive 担当の範囲。なお §3.8 のとおり着地frameに先行入力Jumpが成立すると Run / Wait を経由しないので、「buffer jump + jumpfire」は通常の着地と別の経路になる [Game code推定]。

[Game code 1.0.0]（`al::alongVectorNormalH`、`PlayerActionGroundMoveControl::appear` / `updateNormalAndSnap`）Run側でのvelocityの組み替えは次のとおり。

```text
alongVectorNormalH(v, n_old, n_new):
    v_t   = v − (v·n_old) · n_old          // 古い法線方向の成分を捨てる
    return n_old を n_new へ重ねる最小回転で v_t を回したもの   // 大きさ |v_t| を保つ
```

- 着地してRunが始まるframe（`appear`）は `n_old` = 「着地直後なら真上（−gravity）」、`n_new` = 地面法線 [Game code 1.0.0]（`rs::calcGroundNormalExceptJustLandOrGravityDir`、§15.2末。以前は名前からの推定）。つまり**縦の速さ（vY）は捨てられ、水平の速さの大きさを保ったまま坂の面へ向きだけ回す**。Runの速さ `s` = 着地直前の水平の速さ。
- 以後毎frame（`updateNormalAndSnap`）も、前frameの法線から今の法線へ同じ組み替えをするので、坂の継ぎ目や縁で速さは変わらない。
- したがって **vYを水平の速さへ足す変換はRun側には無い**。衝突処理にも無い（下の「衝突処理とRunへの遷移での速度の扱い」）。
- 着地後、Jumpfireで得た14超の速さはstickを前側に入れている限り **7/60 ずつ**減る（§3.1.1）。逆へ95°以上入れるとBrake（1.4ずつ）。

元ソース: [re100 `al::alongVectorNormalH` L11588–L11677](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L11588-L11677) / [re100 `PlayerActionGroundMoveControl::appear` L584–L638](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L584-L638) / [re100 `updateNormalAndSnap` L1647–L1729](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L1647-L1729)

**衝突処理とRunへの遷移での速度の扱い**
- [Game code 1.0.0]（`rs::calcGroundNormalExceptJustLandOrGravityDir`）: 「着地したそのframeでなく、地面に当たっている」なら地面の法線、それ以外（着地したframe・空中）は重力の逆（真上）。
- **velocityは衝突処理で書き換えられない** [Game code 1.0.0]: `PlayerCollider::collide` は位置の変化を返すだけである（§20.9、§2.6）。`PlayerActorHakoniwa::updateCollider` も、velocity（SnapMoveエリアの中でだけ `rs::calcSnapVelocitySnapMoveArea` が補正）に外力・押し・world-endの補正を足した移動量を `PlayerCollider` に渡し、返った位置の変化を位置へ足すだけである。`movement`・`control` も velocity を読むだけ。

  一方、次の3つを組み合わせると、Run への入り方で縦の速さが残る経路がある [Game code推定]（`isOnGround` の条件は velocity·法線 ≤ 0、許容0.001）:
  1. Jump stateは「前frameの衝突で接地し、velocity·法線 ≤ 0（`isOnGround`）」になったframeに、水平の速さを空中の上限で切ってから終わり（`PlayerStateJump::exeJump`）、同じframeのうちに `setNerveOnGround` → Run の `appear` が走る（`al::NerveKeeper::update` は exe の後に次のnerveの state を開始する）。
  2. Run の `appear` は `alongVectorNormalH(v, n_old, 地面法線)` で、`n_old` は「着地の瞬間（`isJustLand` = 連続接地frame数 == 1）なら真上、そうでなく接地していれば**地面法線**」。
  3. 地面に当たっていても velocity が面から離れる向き（正のvYで当たった）なら `isOnGround` は偽で、Jump は続く。その間も接地が続けば連続接地frame数は2以上になる。

  ```text
  1frame目: 坂に当たる（連続接地=1）が v·n > 0 → Jump継続、重力でvYが減る
  2frame目以降: まだ当たっている（連続接地≥2）かつ v·n ≤ 0 → Run.appear
      n_old = 地面法線（isJustLandでない）
      v_t = v − (v·n)·n      // 縦の速さを含めたvelocityを坂の面へ直交射影
      |v_t| = sqrt(|v|² − (v·n)²) ≈ |v|（v·n は0に近い）
  ```

  ふつうの着地（最初に当たったframeに `v·n ≤ 0`）は `n_old` = 真上なので vY は捨てられる（§15.2の上の表）。正のvYで当たってから接地を保ったまま `v·n ≤ 0` になると、**縦の速さも含めて坂の面へ直交射影される**。これは Discord の「slopeへのorthogonal projection」「positive vYのまま当たる」「後のframeに当たるとvYが減っていてboostも小さい」と形が合う。ただし、正のvYで面から離れていく間も衝突で「接地」が続くか（足の矢印は足元の下まで伸びる。めり込みが余裕より浅い矢印の当たりは「支え」の結果として登録される、§20.9「判定本体の中身」）、Jumpの水平の上限の切り詰めがどれだけ影響するかは確かめていない。

  元ソース: [LunaKit Ghidra 1.0.0（`updateCollider`、velocityを書かない）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L32270-L32544) / [LunaKit Ghidra 1.0.0（`movement`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L30331-L31580) / [LunaKit Ghidra 1.0.0（`control`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L31994-L32181) / [LunaKit Ghidra 1.0.0（`PlayerStateJump::exeJump` の着地）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L71735-L71985) / [decomp `NerveKeeper::update`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Nerve/NerveKeeper.cpp#L37-L42) / [LunaKit Ghidra 1.0.0（`PlayerActionGroundMoveControl::appear`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L584-L638)

元ソース: [bulk `rs::calcGroundNormalExceptJustLandOrGravityDir`（L102850–102883）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L102850-L102883) / [re100_all.c `PlayerCollider::collide`（velocityを書かない）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L3004-L3270)

**滝の国のJumpfire → 高速TJ → QT Roll** [実行log 1.3.0]。yuzu / LunaKit の `WaterfallWorldHomeStage`、scenario 5、KFRCascade5 の例。以下はwatchのframe番号。442fにRCJのBを1f、473fにDouble JumpのBを1f入れる。476fは上昇中（vY 18、水平速度23.82 u/fr）で、坂に当たって478fにはRunで30.41 u/frになる。479fにTJを入力すると、480fはvY 25、水平速度24.00 u/fr。坂で得た30.41 u/frがそのまま空中に残るわけではない。

| TJのB保持 | 最高点Y | 519fのY | Y=1000の足場への到達 |
|---|---:|---:|---|
| 7f（479〜485f） | 1002.01 | 966.01 | 513fには既にY=999.01。足場の側面に当たり520fに水平速度5.91 u/fr |
| 8f（479〜486f） | 1027.01 | 999.01 | 520fにY=1000、521fにRun、522fにSquat、523fにRolling |

比較の2本は486fのBだけを変えた。7fでも最高点は足場より高いが、この踏み切り位置と進路では縁までの水平距離が足りない。別の進路での最短保持は未確認。

8fのまま、Absolute Joystickで487〜516fを121°、517〜518fを強さ0.11の267.1°、519〜520fを強さ0.11の325.12°、521〜522fを133.1°に調整した。522fはZL、523fはneutralでZL＋Y。522fの水平速度は22.60 u/fr、523fのQT Roll初速は調整前の26.52から28.83 u/frになった。524fはvY 10.5で浮く。

元ソース: [滝の国のwatch抜粋（7・8はB保持の比較、8-QTは調整後）](research/qt-roll/cascade.csv)

**Tree Triple（加速三段）と葉の上のJumpfire**

「加速三段」は Tree Triple の日本語名。失われた国のノコノコレース（Lost KFR、`ClashWorldHomeStage`）で、木の葉を坂として使うJumpfireの応用技。FJ後とSJ後の上昇中に葉に当たり、Runへ移るときに縦の速さを利用して、次の踏切での減速を抑える。風で葉の高さと傾きが変わるため、同じ入力でも接触のタイミングが変わる（[§30.1.4 木の葉の揺れ](#3014-lost-kingdomの木の葉の揺れtree-bobbendleaftree)）。

[実行log 1.3.0] yuzuの16.98秒の走り（風seed `1686976496`）では2回使っている。FJ後の245Fは縦16.5・水平23.4で、246FのRunは縦16.6・水平21.2（合成速度27.0）。SJ後の262Fは縦3.0・水平23.9で、264FのRunは水平24.6。次のジャンプの水平初速はSJが23.86（250F）、TJが23.76（269F）。

[計算] 同じ出発点から各50秒×3回探索すると、Jumpfire有効時のSJ・TJ初速は23.9・24.0、崖上への最速着地は382F。着地時に縦の速さを捨てると22.0・22.4〜23.0で387Fになった。約5Fはこの探索での最速同士の差。7,248種類の風seedで各段の水平初速は最大24.00にとどまり、Runで得た合成速度27.0がそのまま次の水平初速になるわけではない。

[実行log 1.3.0] 最初のRollから風seedまで含めて探索した結果、崖上への着地は375F（seed `599224189`、RC入力142F、FJ 236F・SJ 244F・TJ 262F、初速 23.59・24.00・24.00）。上の382Fとの差は、SJ・TJの初速ではなく木への到達が早いことによる。

元ソース: [375F着地の実測](research/tree-triple/tt_375.csv)・[16.98秒の実測](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/4117444/research/tree-triple/tt_goal_1698.csv)・[Jumpfireの有無を比較した探索](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/72b823e/research/tree-triple/README.md)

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

#### 15.6.1 KFR Cascade 5

[実行log 1.3.0] 滝の国のノコノコレース（WaterfallWorldHomeStage、scenario 5）では、3 段の Jumpfire で上段に Dive を使わずに届くと、着地前の旋回から QT Roll に入れる。上段で Rolling に入る F と、fs 前の岩で TJ が上がる F は別に評価する。以下は yuzu / LunaKit でレースのリトライ操作から再生した air133 の watch F。§15.2 の B 保持比較とは踏切位置・入力が異なる。

| F | 入力と挙動 |
|---|---|
| 437〜447 | F437 に右 DT 用の両手振り `m-dd`、F438 に Y+B+ZL、F439 に右向きの `ls(44)`。F442 に B を 1F 入れ、F447 に FJ の vY 17 |
| 473〜481 | F473 に B 1F、F474 に SJ の vY 21。上昇中に段の縁に乗り、F477 に Run、F478 の水平速度は 30.407 u/F。F480 から B 9F、F481 の TJ は vY 25、水平 24.002 u/F |
| 521〜527 | 左スティック強度 0.11 で F521〜523 は 4°、F524〜525 は 8°。F524 に Y≈1000 の上面に触れ、F525 に Run。F526 は Y+ZL と 133.1° で Squat、F527 は neutral と Y+ZL+X で QT Roll、初速 28.724 u/F |
| 528〜614 | 134° から F571 に 215° へ切り替える。F542 に X、F543 に Y を離して右手の振りを開始。この 87F の水平速度は最低 28.159、最高 32.336 u/F |
| 615〜668 | F615 の斜め振りから RC。F624 に FJ、F648 に SJ の B を入力。F625〜647 と F652〜666 の空中入力を 139° から 133° にすると岩上面への到達が F667 から F666 に早まった。F667 に B、F668 に TJ 上昇（Y=1225、vY=25）。133° で F666 に B を早めても上昇は同じ F668 |

右 UT 版の ru10 は F437 だけを `m-uu` に替えた。両手とも加速度 (0,3,0)、角速度 (−2,0,0) で、`SpinCapStartDoubleUp` と帽子が右上に飛ぶことを確認。F437〜668 の共通 229F で Mario の位置・速度・Facing・状態名断片が右 DT と一致した。片手の `m-u` で斜め投げになった試走は除外した。F439 の横入力や回収条件が違う場合にはこの一致を適用できない。

[実測 1.0.0] 10.31 の参考走は 2 段の Jumpfire と Dive で換算 F518 に上段へ着く。参考走の処理前 F287 と 1.3.0 の watch F299 で XZ と速度がほぼ揃うため、参考走に 12F を足して比較した。230° 方向で参考走が F579 に 134.1 u 先行し、air133 は坂後半で F624 に 57.6 u 差まで縮めた。両走とも岩の TJ は F668 だが、踏切 F667 の XZ は参考走 (6174.61, −768.94)、air133 (6236.28, −751.53) で、参考走が 58.4 u 先にいる。

[実行log 1.3.0] 早い QT の例では u1 が F522 に上段、F525 に初速 28.728 u/F を出したが F569 に被ダメージ。進路と振りを変えた u1k12 は被ダメージを回避した一方、F579 に 23.745 u/F まで落ち、岩の TJ は F680 推定（F679 と F681 の間が欠測）。この比較は岩の TJ まで。後述の fs 後の足場への着地とは別の試走で、完走タイムは未確認。[未RE] F475〜477 にほぼ同じ軌道でも接地継続が分かれる条件は、通常接触と支持の区別を含めて調査中。

元ソース: [実測比較と入力条件](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/cfc424e49fa472234f40a804088b84d0aa79145e/research/kfr-cascade/results/dec21/README.md)、[10.31・右 DT・右 UT・F525 候補の位置と速度](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/cfc424e49fa472234f40a804088b84d0aa79145e/research/kfr-cascade/results/dec21/checkpoints.csv)、[坂の振りと 133° の比較](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/cfc424e49fa472234f40a804088b84d0aa79145e/research/kfr-cascade/roll-grid.md)、[F477 の接触判定の切り分け](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/cfc424e49fa472234f40a804088b84d0aa79145e/research/kfr-cascade/simulator/src/jumpfire-notes.md)

[実行log 1.3.0] fs 後の dss の足場まで進んだ `find-772` は、F772 に (5440.43, 2649.65, −1549.96) に載った。このFの表示はまだ `Head` で、次のFに `RunH` になる。10.31 の参考走の同じ足場への到達は換算約F768で、差は約4F。

[Current code] 共通モデルで静止状態のF298から入力だけを与えると、F299〜772のうち記録のある472Fで、位置・速度の各成分の絶対誤差は最大0.00037。旧試作モデルで外れた air133 のF475〜477も共通モデルでは再現できる。失敗例 t1 との接地判定の分岐は別途確認が必要。

元ソース: [足場の位置と参考走](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/2e8caca42dbb4b5dbe2613edd3912c9aaa95c099/research/kfr-cascade/README.md#L37-L51)、[入力](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/2e8caca42dbb4b5dbe2613edd3912c9aaa95c099/research/kfr-cascade/results/find-772.tsv)、[着地前後の実測](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/2e8caca42dbb4b5dbe2613edd3912c9aaa95c099/research/kfr-cascade/results/find-772.csv)、[通し計算の比較方法](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/2e8caca42dbb4b5dbe2613edd3912c9aaa95c099/tools/smo_physics/sim_check.py#L9-L30)、[air133の照合](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/2e8caca42dbb4b5dbe2613edd3912c9aaa95c099/research/kfr-cascade/README.md#L5)

**足場の後の2回目のfsとゴール** [実行log 1.3.0]。雲ルートの完走（表示10.18、F909に停止）では、F763に足場へ載り、F767にSideflipで上昇、F794に2回目のfs、F804にDive、F823にRollとなる。足場の前に投げたCappyは壁沿いに離れていくため、何もしないとF808まで次を投げられない。F765着地の走でF770にスティックをニュートラルにして横へ振ると、F782から投げられた。1回目のfsの前でも、F657の横振りで帽子を呼び戻し、3投目を1F早めている。投げの振りからGPを受け付けるのは9F後で、ZLと同時に押したYを保持し、fsの前にYを押し直さない（押し直すとDiveになる）。Backflipは後ろへの速度が5で、壁との距離が足りずfsが成立しなかった。

**ノコノコレースのゴール判定** [Game code 1.3.0]。`RaceManGoal::receiveMsg` は、Mario側のセンサーの中心とゴールの水平距離が「250u + センサーの半径」未満になると成立する。半径は [romfs 1.3.0] `InitSensor` の `Body` が50、`SquatBody` が40なので、**Roll中は290u、立ち姿勢（RCの投げの間を含む）は300u**。ゴールの直前にRCすると、Rollのままより10u手前で入れる。[実行log 1.3.0] Rollでは289.7uで成立、296.6uで不成立。[実測 1.0.0] RC中は296.9uで成立。成立の次のFに位置が進み、速度が0になる。[実行log 1.3.0] RC中は296.8uで成立し、Rollのままの別の走より1F早く止まった（表示10.24 → 10.21）。

元ソース: [入力と区間の比較](research/kfr-cascade/cloud/README.md#完走-1018足場f763着地2026-12-29)、[ゴール判定のコード確認](research/tree-triple/goal-results.md)、[実測](tools/smo_physics/examples/cloud_run/goal909.csv)

### 15.7 RF Jumpfire等

Rocket Flower中はforward speedを保持しやすいが、あるtestではslope上を飛び越してJF成立しなかった。一般可否は未確定。「buffer jump + jumpfire」「perfect jumpfire」の完全条件も未整理。

[Game code推定] 先行入力Jumpで着地のframeにRunを経由しない場合は、§15.2 末の追記の「Run の `appear` での坂への直交射影」が起きない。

---

## 16. Water Movement

濡れ状態（水から出た後の濡れ表現）は移動に影響しない（§4.10のRE裏付け、Decomp PR #1395）。

数値基準: `Odyssey Movement Data v2.xlsx / Water Motion`

### 16.1 Surface Cap Throw

- horizontal soft cap **13**。
- accel **0.25**。
- decay **2.5%/fr**。RE裏付け: 一致（`SwimBrakeRateH` 0.975、§16.10 [Game code 1.0.0]）
- effect 46f。
- land同様のframe数後にJump可能。
- underwater Double/Triple Throwは不可だが、throw chainのcountには入る。
- water landing後 **9f**で可能。

RE裏付け: cap 13 は `SwimSurfaceSpinCapSpeedMaxH` と一致。差異: effect 46f に対し `SwimSurfaceSpinCapFrame` 既定値は 45（1f差、数え方の差か未確認）。— 元ソース: [LunaKit RE `re-batch2/player-physics/PlayerConst_table.tsv`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst_table.tsv)

### 16.2 Surface Swimming

- soft cap **9**。
- accel0.25。
- decay2.5%/fr。

Neutralでsurface swimから離れるとFalling from Surface Swimmingへ。

RE裏付け: 一致（定数）— `SwimSurfaceSpeedMaxH` 9、`SwimSurfaceAccelH` 0.25、`SwimBrakeRateH` 0.975（Appendix B-2）。— 元ソース: [LunaKit RE `re-batch2/player-physics/PlayerConst_table.tsv`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst_table.tsv)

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

[実測 1.3.0]（エミュ + LunaKit、実機計測ではない。`SeaWorldHomeStage` 海面での Dive → Cap Bounce を毎frame記録）: 20 u/fr保持の正体は **Dive（`PlayerStateHeadSliding`）から直接CBせず、入水で `PlayerStateSwim` を1 frame経由してからCB（`PlayerStateJump`）する** 遷移だった。水平速度だけでなく **初速 `vy` も通常CBの 24.0**（Dive CBの 21.0 より +3）になる。

| 遷移（Dive `hs = 20.00` から） | 観測回数 | CB初frameの `hs` | CB初frameの `vy`（重力1.0） | 備考 |
|---|---:|---:|---:|---|
| `HeadSliding` → `Jump` 直接（`Swim` 0f） | 10回 | **16.00** | **21.0** | 水面直近（`py = 431.3` 等）でも `Swim` に入らず当たれば通常Dive CB |
| `HeadSliding` → **`Swim` 1f** → `Jump` | 4回 | **20.00** | **24.0** | 入水初frameは `exeSwimHeadIn` の水中減衰（`×0.97`）前で `20.00` を完全保持。その後のVectoringで最大 `24.34 u/fr` を観測 |
| `HeadSliding` → **`Swim` 2f** → `Jump` | 1回 | **19.40** | **24.0** | `Swim` 2f目で `SwimHeadIn`（`vy = -13.80`、`hs = 20 × 0.97 = 19.40`、§16.10.1）が1回掛かり、`19.40` を保持して通常CB（Vectoringで最大 `22.55 u/fr`） |

- `Swim` 滞在がさらに長いケース（`Swim` 8f `hs = 16.28`、13f `hs = 14.01`）でも同様に `Swim` 時の水平速度を保持したまま `vy = 24.0` の通常CBへ遷移する例を観測。
- したがって `20.00 u/fr` 完全に保持できるのは **入水から 1 frame（`Swim` 1f）** で、2f目以降は `SwimDiveInBrakeH`（0.97）が毎frame掛かる。`PlayerStateSwim` 側のCB判定のコード確認は [未RE]。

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
- 実質「surface直上でDive入力が入水の処理で無効になる」movement。

[Discord Mar18] Placid/Xiivler系の研究でもPower Swimがsurface-water移動、cap-return setupに強いとされた。

### 16.10 Falling / Rolling into Water

- horizontal soft cap0、decay5%。
- initial vY -13.65、vertical 9% decay。
- low falling speed（roughly <15）では-6.5へcapされる。

RE裏付け: 一致（定数）— 横5% = `SwimFallInBrakeH` 0.95、縦9% = `SwimFallInBrakeV` 0.91、soft cap 0 の後の `SwimFallInSpeed` 15（「roughly <15」の境目と同じ値）。参考に、Dive into Water（§16.11）は `SwimDiveInBrakeH` 0.97（3%と一致）/ `SwimHeadInBrakeV` 0.92、Long-Fall Water Dive（§16.12）の縦は `BrakeV` 0.987（`SwimDiveIn` 系の値）。`SwimHeadInBrakeH` 0.98 は読まれていない。どの関数がどの値を使うかは §16.10.1（[Game code 1.0.0]）。

[Discord観測 Xiivler 2026-10-13] Rollで水に入り水面CTすると、減衰が5%（入水の処理）から2.5%（水面CT、§16.1）に変わる。RE裏付け: 一致 [Game code 1.0.0]。水面CTを出すとSwimの別nerve（`SwimSpinCapSurface`）へ移る。水面（`SwimSurface`）と水面CTは同じ水平移動の補助関数（無名 `0x48ac80`）を通り、この関数が読む減衰の定数は `SwimBrakeRateH` 0.975 だけ（加速は `SwimSurfaceAccelH` 0.25、上限は水面CTで `SwimSurfaceSpinCapSpeedMaxH` 13、水面で `SwimSurfaceSpeedMaxH` 9。使う定数は命令で確認）。したがって水面CTの2.5%は `SwimBrakeRateH`。Rollで入水して水面CTを出すと、`SwimFallIn` の0.95から外れてこの0.975になる（Xiivlerの観測と一致）。— 元ソース: [bulk `exeSwimSpinCapSurface`（L82001–82194）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L82001-L82194) / [bulk 補助関数 `FUN_004860cc`（L79848–79918）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L79848-L79918) / 補助関数 `0x48ac80`（decompile対象外、命令で確認）

元ソース: [LunaKit RE `PlayerConst_table.tsv`（Swim系の既定値）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst_table.tsv) / [LunaKit RE `state_const_usage.tsv`（`PlayerStateSwim` の各関数が読む定数）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/state_const_usage.tsv)

#### 16.10.1 入水の処理（1.0.0 code）

[Game code 1.0.0]（`PlayerStateSwim::appear` / `exeSwimFallIn` / `exeSwimHeadIn` / `exeSwimDiveIn` / `rs::moveDiveSwim`。nerve名は型情報で確認）

Swimに入ったframe（`appear`）で次のように分かれる。

| 条件 | 行き先 | その場の速度処理 |
|---|---|---|
| 空中、水面を検出、水面から120（`SwimSurfaceStartDist`）以内、**下向きの速さ > 15**（`SwimFallInSpeed`）、action trigger 9 | `SwimDiveIn`（Long-Fall Water Dive、§16.12） | なし |
| 同上で trigger 0xf | `SwimHeadIn`（Dive into Water、§16.11） | stickが無ければ**水平速度を0** |
| 同上でどちらでもない | `SwimFallIn`（Falling / Rolling into Water、§16.10） | stickが無ければ**水平速度を0** |
| それ以外（遅い入水・深い所） | 水面から120以内なら `SwimSurface`、それより深ければ `SwimMove` | 下の式 |

遅い入水の速度: 縦は上向き7.5（`SwimRiseSpeedMax`）〜下向き6.5（`SwimFallSpeedMax`）にclamp（§16.13の「7.5〜−6.5」と一致）。水平は、**stickが無ければ0**、stickがあり接地中なら `max(9, 0.75·|h|)` まで（9 = `SwimSurfaceSpeedMaxH`、9以下ならそのまま）、stickがあり空中ならそのまま。空中から水面へ入ったときはJump無効のcounterを8にする（§16.13）。trigger 9 / 0xf がどの動作で立つかは呼び出し元から読んでいない（9 = 高所からの落下Dive、0xf = Dive と推定 [Game code推定]）。

各nerveの毎frame（`moveDiveSwim(h倍率, v倍率)` は水平・縦をそれぞれ掛けるだけ）:

```cpp
// 共通: 最初のframeに下向きの速さを15までに制限（SwimFallInSpeed）
// SwimFallIn（§16.10）
if (下向き ≥ 6.5) { h *= 0.95; v *= 0.91; }            // SwimFallInBrakeH / BrakeV
else             { h *= 0.95; 重力0.25（下向き6.5まで）; 終了へ }
// SwimHeadIn（§16.11）
h *= (|h| > 7.5 ? 0.97 : stickあり ? 1 : 0.975);         // SwimDiveInBrakeH / SwimBrakeRateH
if (下向き > 6.5) v *= 0.92;                            // SwimHeadInBrakeV
else if (stickあり) { 下向きなら v *= 0.92; 上へ0.6ずつ、上向き10まで; }   // HeadInRisePower / RiseSpeedMax
else { 重力0.25（6.5まで）; 以後上昇しない; }
// SwimDiveIn（§16.12）: 同じ形で v *= 0.987、上昇0.5・上限3（SwimDiveIn* の値）
```

- 初速: 15 × 0.91 = **13.65**（§16.10）、15 × 0.92 = **13.8**（§16.11）、15 × 0.987 = **14.805**（§16.12）。Movement Dataの3つの初速は、最初のframeの15の制限と各減衰の積。
- 減衰が続くframe数: 下向き6.5を切るまで。13.8 × 0.92ⁿ < 6.5 → **約10 frame**（§16.11の「8%を10f」）、14.805 × 0.987ⁿ < 6.5 → **63 frame**（§16.12の「1.3%を63f」）、13.65 × 0.91ⁿ < 6.5 → 8 frame。
- §16.11の「decayからascentまでの中間式」: 下向き6.5以下になったframeから、stickがあれば「下向き成分 ×0.92 ＋ 上へ0.6」を同じframeに行う。stickが無ければ重力0.25のSwim Fallingへ（§16.11の「neutralなら上昇しない」と一致）。一度neutralにすると、その入水中は上昇へ戻らない。
- `SwimHeadInBrakeH` 0.98 は 1.0.0 の Player / rs の関数のどこからも読まれていない（未使用と推定）。Dive入水の水平3%は `SwimDiveInBrakeH` 0.97。

元ソース: [bulk `PlayerStateSwim::appear`（L78529–78717）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L78529-L78717) / [`exeSwimFallIn`（L80701–80831）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L80701-L80831) / [`exeSwimHeadIn`（L80832–81043）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L80832-L81043) / [`exeSwimDiveIn`（L81044–81265）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L81044-L81265) / [`rs::moveDiveSwim`（L107324–107362）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L107324-L107362)

RE裏付け: 一致（初速 −13.65 / −13.8 / −14.805、横5%・3%、縦9%・8%・1.3%、10f・63f、ascent 0.6 上限10・0.5 上限3、sideから入ると7.5〜−6.5、「roughly <15 は −6.5 へcap」= 15以下は遅い入水の経路）。

**新しい点（観測と照合が要る）**: Dive系以外で入水したframeに**stickが入っていないと水平速度が0になる**（命令で確認）。§16.13の「max horizontal speedを保つなら入水後Jumpまでneutral」は入水した後のframeの話と読める。入水のframe自体はstickを入れておく必要がある [要再検証: 実機・TASで確認]。

### 16.11 Regular Dive into Water

- horizontal soft cap7.5、decay3%。
- initial vY -13.8、ascent max10。
- 8% decayを10f。
- ascentは0.6 u/fr²。
- decayからascentまでの中間式はsheetでもunknown。→ §16.10.1（[Game code 1.0.0]）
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

- waterへsideから入るとvYは7.5〜-6.5へcap。RE裏付け: 一致（§16.10.1）
- surface付近なら入水後 **9f**でnormal Jump（CRJも可能）。
- max horizontal speedを保つなら入水後Jumpまでneutral。
- direction stickをholdするとJumpが**1f遅れる**。

[Game code 1.0.0] 入水後9fの理由: 空中から水面の深さ120以内へ入ると `PlayerStateSwim::appear` がcounterを `SwimFallInvalidJumpFrame` **8** にし、`PlayerStateSwim::control`（exeの後）が毎frame1ずつ減らす。`SwimSurface` のexeは counter が0のときだけ水面Jump（`EndSwimJump`）を判定する。入水したframe（appear）は減らないので、1〜8 frame目は無効、**9 frame目から**Jumpできる。Jumpの判定（`PlayerJudgeStartSwimJump`）は、Jumpを押してから8 frame（`SwimSurfacePreInputJumpFrame`）以内で、水面から160（`SwimSurfaceEnableJumpHeight`）以内なら成立するので、**無効の8 frameの間に押したJumpも最大8 frame持ち越される**。stickのholdで1f遅れる（neutralで1f早い、Xiivler 2026-10-13「うろ覚え」）理由は [未RE]（入水のframeのstickで水平速度が残るかが変わる点は §16.10.1）。RE裏付け: 一致（入水後9f）。— 元ソース: [bulk `PlayerStateSwim::appear`（L78529–78717）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L78529-L78717) / [`PlayerStateSwim::control`（L78858–78897）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L78858-L78897) / [`exeSwimSurface`（L79566–79847）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L79566-L79847) / [`PlayerJudgeStartSwimJump`（L61177–61225）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L61177-L61225)

元ソース: [LunaKit RE `PlayerConst_table.tsv`（Swim系の既定値）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst_table.tsv) / [LunaKit RE `state_const_usage.tsv`（`PlayerStateSwim` の各関数が読む定数）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/state_const_usage.tsv)

[Game code 1.0.0]（`PlayerJudgeStartWaterSurfaceRun`）RF等の強制dash中に水面へ下降すると、**強制dash中、水面を検出、水面からの距離 ≥ −0.001、velocityが重力方向（下降中）** の全条件で水面走り（Run state）へ入る。Jump中に成立した場合は着地処理を通らないので連続Jump chainが進まない（§4.10）。水面として検出されるのは `WaterArea` と自然水面（`Water` / `IceWater`）だけ。

元ソース: [LunaKit RE `re-batch2/player-physics/rocket-flower-continuous-triple-jump.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/rocket-flower-continuous-triple-jump.md) §2（`PlayerJudgeStartWaterSurfaceRun::judge`）・§5.1（水面検出の対象） / [LunaKit RE `re-batch2/player-physics/PlayerConst_table.tsv`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst_table.tsv)

### 16.14 underwater turn

sharp turn angular velocity **7.5**。Underwater Walkingでは **5.625**。

RE裏付け: 一致 [Game code 1.0.0]（Swimの向きの補助関数 `0x486308`）: 旋回の上限は `SwimRotSpeedMax` **7.5**（速さが遅いほど `SwimRotSpeedForward` 3 との間で補間、`SwimRotSpeedChangeStart` 3〜`SwimLowSpeedMaxH` 6.5 の速さ、`SwimHighAccelPermitFrame` 35 frameで効く）に倍率を掛けたもの。倍率は通常1.0、`SwimLand` と `SwimWalk`（Underwater Walking）だけ **0.75**。7.5 × 0.75 = **5.625**。— 元ソース: [bulk `FUN_00486308`（L79919–79978）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L79919-L79978)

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

### 16A.12 2Dでの振り入力

[Game code 1.0.0]

2Dエリア内では振りが**Jump trigger**として扱われる。さらに振りを検出すると2D用のJump holdカウンタが15になり、毎フレーム1ずつ減る間はJumpをholdしているのと同じ扱いになる。カウンタの更新は振り判定の更新より前に走るので、振りがフレームFで成立するとJump triggerはF、Jump hold扱いは **F+1〜F+15**。

[Game code推定] したがって2Dでは1回の振りで、A/Bを最大16f押したのと同等の可変Jumpになりうる。

```cpp
// PlayerInput::updateInput2D（振り解析器の update より前に呼ばれる = 前フレームの振りを読む）
// mJoyPadAccelPoseAnalyzer1（旧称 mPose1）= 1つ目の振り解析器
if (is2D(dim) && isIn2DArea(dim)) {
    if (!mIsDisableInput && mJoyPadAccelPoseAnalyzer1->isSwingAnyHand()) m2DSwingJumpHold = 15;   // m2DSwingJumpHold はこちらの名前（decomp仮名 _88）
    else m2DSwingJumpHold = al::converge(m2DSwingJumpHold, 0, 1);
} else m2DSwingJumpHold = 0;
// isHoldJump(): 2Dエリア内なら m2DSwingJumpHold > 0 でも true / isTriggerJump(): 2Dエリア内なら振りでも true
```

元ソース: [LunaKit RE `re-batch/player-input/PlayerInput.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/PlayerInput.md) §3「updateInput2D の振り→ジャンプ保持」・§5.1 / [LunaKit RE `re-batch/player-input/TAS-quickref.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/TAS-quickref.md) §2

---

# IV. Glitch / Collision / Skew

## 17. Classic Skew

[Wiki] <https://smo.wiki/Skew>

[Game code 1.0.0] Marioの押し戻し本体の `PlayerCollider::collide` / `moveCollide` / `findCollidePos` / `calcResultVec*` は1.0.0 decomp（master・未マージPRとも）で未実装だが、Ghidraでは読めた（§20.9）。地形側（`CollisionParts` / Octree / KCLの三角形判定）と汎用actorのcollider（`al::Collider`）は Decomp PR #1404 で読めるようになった（§2.7、§20.7、§20.8）。Marioについて分かっているのは次のとおり:
- [Game code 1.0.0]（master、Matching）Marioの掃引は `SpherePoseInterpolator` を使う: 位置・半径に加えて**姿勢（quaternion）も刻みごとに slerp で補間**する（汎用actorの `SphereInterpolator` は位置と半径だけ）。PlayerColliderは複数の形（`CollisionShapeKeeper`、球・矢印・円盤）を持つ。Skew・RCCで「姿勢の急変」が効くという §19.3 の観測と関係する可能性がある [推定]。
- RE裏付け: 差異（名前からの推定と違い、Marioは `checkStrikeSphereForPlayer` 系を使わない）。[Game code 1.0.0] 地形の判定は `CollisionMultiShape::check`（decomp未実装）から自前のcallbackで行い、動く部品にだけ背面除外を行う（§20.9「判定本体の中身」「設定の呼び出し側」）。§20.7のPlayer版の関数自体は動く部品の背面を除外しない。
- PlayerColliderには壁の縁の判定モード（`setWallBorderCheckTypeNone` / `NoFace` / `All`）、高速移動用の衝突エリア（`mIsInFastMoveCollisionArea`）、押し出し方向の制限（`onCutCollideAffectDir`）、動く部品の補正（`validateCorrectMovePartsCheck`）がある。各モードの設定元と効果は §20.9「設定の呼び出し側」を参照。
- **RE裏付け（1.0.0 Ghidra decompile、§20.9）**:
  - 刻み幅は `min(一番小さい形の刻み幅, 35)`。刻みの数は中心の移動距離だけで決まり、**姿勢の回転は数に入らない**。各刻みで姿勢を前回→今へslerpし、その行列で形の組（矢印・球・円盤）全体を回して置く。移動がほぼ0のframeは、前の姿勢と今の姿勢の2点しか判定しない [Game code 1.0.0]。
  - 壁の縁の判定モードは「`rs::calcExistCollisionBorder` が真の壁の当たりを無視する」設定、`onCutCollideAffectDir` は「その向きの移動をvelocityどおりにする」設定 [Game code 1.0.0]。`mIsInFastMoveCollisionArea` は押し出しの持ち越し値の一部の軸を0にするだけ [Game code推定]。`validateCorrectMovePartsCheck` は判定本体の印を下ろす。この印の意味と各設定を切り替えるstateは §20.9「設定の呼び出し側」で確認した [Game code 1.0.0]。

— 元ソース: [master PlayerCollider.h L19–L54, L81–L91](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerCollider.h#L19-L54) / [master KCollisionServer.cpp L66–L116（SpherePoseInterpolator）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Collision/KCollisionServer.cpp#L66-L116) / [LunaKit RE `re-batch2/player-physics/README.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/README.md) 「未解決」 / [LunaKit RE `re-batch2/actor-system/03_components.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/actor-system/03_components.md) §5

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

**CTの最初のframeの姿勢と位置** [Game code 1.0.0]（`PlayerStateSpinCap::updateSpinGroundNerve` / `updateSpinAirNerve`、`PlayerActionAirMoveControl::update`）

CTは最初のframeに、投げ方向（Facing）を決めた後、Marioの姿勢を次のように置き直す。

| 始まり | 条件 | 姿勢 | 位置 |
|---|---|---|---|
| 地上CT（RC・FTを含む） | — | up を**足元の面の法線へ一気に**（`slerpUpFront` の割合 1.0、真上から45°まで）。front = 投げ方向 | 変えない |
| 空中CT（接地していない） | modelのroot jointのupと真上のなす角 **60°未満** | up を**真上へ一気に**（割合1.0）。front = 投げ方向 | 変えない |
| 空中CT（接地していない） | root jointが **60°以上** 傾いている（flip中・Roll animationの逆さなど） | actorの姿勢を**root jointの向きに置き換え**、そこから投げ方向に合わせて組み替える（割合1.0、角度の上限180°） | root jointの世界での位置が動かないように、Marioの位置を **D** だけずらす |
| 空中CTだが接地中（急斜面など） | — | up を面の法線へ一気に（45°まで） | 変えない |

60°以上の場合の続き:

```cpp
// 最初のframe
D = (root jointの位置) - (新しい姿勢で置いたroot jointの位置);
trans += D;
// 最初のframeを含む10 frame（step 0〜9）、毎frame
trans -= D * 0.1;
// 空中の姿勢の補間の割合を SlerpQuatRateSpinAir 0.1 にする（通常は SlerpQuatRate 0.15）
```

- **位置**: 最初のframeに `D` ずれ、同じframeから `D/10` ずつ戻るので、見かけは `0.9D, 0.8D, …, 0` と**元の量の1/10ずつlinearに**減り、10 frameで0になる。§17.2のXiivlerの観測「position skew boostは元の量の約1/10ずつlinearに減る、decrementはfirst frameから（90u → 80u）」「最初は1/9と言ったが1/10が正しい」と**完全に一致**する。
- **回転**: 空中の移動制御（`PlayerActionAirMoveControl::update`）は毎frame姿勢のupを真上へ割合 `0.1` で寄せる（`slerpUpFront` または `slerpSkyPoseAir`、どちらになるかは旋回制御の設定による [Game code推定]。→ [Game code 1.0.0]（`rs::slerpSkyPoseAir`）: 目標の前方向がFacingの前側にあるか、今のupが目標のup側を向いていれば `slerpUpFront`（同じ割合）を呼び、逆さで後ろ向きのときだけ姿勢のquaternionを目標へ直接同じ割合でslerpする。**どちらの経路でも残りの角度は毎frame (1 − 割合) 倍**なので、下の `0.9·error` はどちらでも同じ。— [bulk `rs::slerpSkyPoseAir`（L103630–103691）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L103630-L103691)）。球面補間なので残りの角度が毎frame0.9倍になり、Xiivlerの「残り差の約10%/frを戻す（`error_next ≈ 0.9·error_current`）」と一致する。位置（linear、10 frameで終わり）と回転（exponential）が**別の処理**というXiivlerの推測もそのとおり。
- root jointの向き（modelのanimation）を使うので、actorの姿勢が直立でもanimationで逆さ・横向きなら大きなskewになる。§17.4の「Roll SkewのsourceはRoll animationのupside-down姿勢」と整合する [Game code推定: root jointのY軸を体のupとみなす読み]。逆さで投げると、root joint（腰のあたり）を固定したまま姿勢を逆さにするので、Marioの位置（足元）はroot jointの反対側へ大きく動く。§17.1の「upside-down / sideways状態でCTするとtracked positionがfeet側へ移る」と整合する [Game code推定]。
- SpinAirの最初の10 stepが終わる前に抜けると、残りの位置のずれは残る [Game code 1.0.0]。`D/10` を戻すのは `updateSpinAirNerve`（SpinAirのnerveの step 0〜9）の中だけで、ほかに保存した `D/10` を読むのは帽子の投げの開始位置の計算だけ（§8.1「出現位置」の追記）。したがって、step 9 より前に SpinAir を抜ける（actor がCTを取り消して別のnerveへ移る、CTが終わる）と、**残りのずれ（`(残りのstep数) × D/10`）は戻されずに残る**。GPで取り消すときは `cancelPoseInterpole` が姿勢だけを一気に直立へ直す（位置は戻さない。傾きが20°以上なら trigger 3 も立てる）。
  元ソース: [LunaKit Ghidra 1.0.0（`exeSpinAir` の投げ位置の補正）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L9665-L9750) / [LunaKit Ghidra 1.0.0（`cancelPoseInterpole`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L9096-L9148) / [LunaKit Ghidra 1.0.0（`exeSpinCap` のGP取り消し）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L34341-L34537)

- 傾きが20°（`CollisionResetLimit`）以上のときは別のtrigger（番号3）も立てる。このframeの衝突判定には新しい姿勢を使う。

**85°以上傾いている間の旋回** [Game code 1.3.0]（`PlayerActionTurnControl` の更新）

体のupと真上のなす角が85°以上の間（`dot(up, 真上) < 0.0872`）は、通常の旋回速度の上限がかからず、向きの目標がその場でスティックの向きになる。同時に旋回速度は最大値の 25°/frame になるので、85°未満へ戻ったあとは 22.5°、20°、17.5° と1 frameに 2.5° ずつ下がる上限で曲がる。スティックが中立なら、目標は今の前方向（逆さなら反対向き）になる。この扱いはスイッチで有効・無効が決まり、CT以外で有効かどうかは未確認。

[実行log 1.3.0] `Jump3`（Triple Jump）の逆さの姿勢から空中CTした2通り（滝の国KFR）で、CTの11 frameの位置・速度・姿勢が、この規則とTJの `JointRoot` のアニメから計算した値と、最後の桁まで一致した。

RE裏付け: 一致（上の「位置」と「回転」の規則を1.3.0の実測でも確認した）

  [Game code 1.0.0] trigger 3 は action trigger の3番で、`PlayerTrigger::isOnCollisionExpandCheck` が読む（GPの開始 `PlayerStateHipDrop::exeStart` も「upと真上のなす角が `CollisionResetLimit` 20°以上」で同じtriggerを立てる）。actor の `updateCollider` は衝突計算の前に `syncSensorAndCollision` を呼び、このtriggerが立っていれば `rs::resetCollisionExpandCheck` → `PlayerCollider::onInvalidate` を行う。`onInvalidate` は**前回の位置・大きさ・姿勢を今の値にし**、接触結果を消し、連続接地frame数を2にする（§20.9・§24.9）。
  - したがって、CTの最初のframeに姿勢を一気に置き直したframeは、**前の姿勢から新しい姿勢へのslerpを掃引しない**（新しい姿勢だけで判定する）。
  - 60°以上の空中CTでは、最初のframeの位置のずらし（`D − D/10`）も setTrans で入るが、同じframeの `onInvalidate` で「前回の位置」が新しい位置になるので、**ずらした移動は衝突の前処理の掃引（§20.9）で調べられない**。2〜10 frame目の `−D/10` は trigger が無いので通常どおり掃引される。
  - 同じtriggerを立てる所: 空中CT（接地中、または60°以上の置き換え、または20°以上の傾き）、GPの開始、Jumpの最初のframeの姿勢の置き直し、GP取り消し時の `cancelPoseInterpole`。
  - **地上のCT（RollからのRCを含む）にも、1.3.0では同じ処理がある** [Game code 1.3.0]。最初のframeで、姿勢を地面の法線に合わせる直前に `dot(up, 地面の法線) <= cos(しきい値)` なら trigger 3 を立てる。1.0.0の `updateSpinGroundNerve` には無い。
  - RollからのRCでは形がMiniからNormalへ替わるframeなので、triggerが立つと、Miniの大きさから新しい姿勢のまま拡大し直す。立たなければ前の姿勢から通常どおり掃引する。このため、同じ坂でも姿勢と地面の角度の差でRC直後の位置が数u変わる。
  - 1.3.0のしきい値は 12.9°と15.7°の間 [推定]: 失われた国の坂でのRC4種の実測は、15°と置いた計算と全frame一致した（12.9°では立たず、15.7°では立つ）。1.0.0の `CollisionResetLimit` の既定値は20°で、1.3.0の値は直接読んでいない。

  元ソース: [LunaKit Ghidra 1.0.0（`updateSpinAirNerve` の trigger 3）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L9751-L9984) / [LunaKit Ghidra 1.0.0（`isOnCollisionExpandCheck`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L86318-L86328) / [LunaKit Ghidra 1.0.0（`syncSensorAndCollision`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L30081-L30265) / [LunaKit Ghidra 1.0.0（`rs::resetCollisionExpandCheck`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L107649-L107693) / [LunaKit Ghidra 1.0.0（`PlayerCollider::onInvalidate`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L2772-L2827) / [decomp `PlayerStateHipDrop::exeStart`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateHipDrop.cpp#L102-L122)

RE裏付け: 一致（位置補正の1/10 linear・first frameから・10 frame、回転の約10%/fr、2つが別処理）。

元ソース: [re100 `updateSpinGroundNerve` L9455–9467（最初のframeの `slerpUpFront` 1.0）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L9455-L9467) / [re100 `updateSpinAirNerve` L9809–9974（root jointの判定・位置のずらしと10 frameの戻し）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L9809-L9974) / [re100 `PlayerActionAirMoveControl::update` L425–476（毎frameの姿勢の補間）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L425-L476) / [re100 `PlayerActionAirMoveControl::setup` L43–187（補間の割合の既定 `SlerpQuatRate`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L43-L187) / [re100 `rs::slerpUpFront` L10689–10756](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L10689-L10756) / [LunaKit RE `PlayerConst_table.tsv`（`HillPoseDegreeMax` 45・`CollisionResetLimit` 20・`SlerpQuatRateSpinAir` 0.1・`SlerpQuatRate` 0.15）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst_table.tsv)

**衝突処理から言えること** [Game code 1.0.0]（§20.9）:
- Marioの当たり判定の形（足の矢印・体の球など）は**Marioの位置を中心に、姿勢の行列で回して**置かれる。姿勢が大きく傾く・逆さになると、ふだん位置より上にある体の形が横や下へ回る。
- `PlayerCollider` が持ち越す状態は、前回の位置・大きさ・姿勢・接触結果だけで、**複数frameにわたって量を減らしていく値は無い**。したがって§17.2の「1/10ずつlinearに減る」位置補正と「残り差の約10%/frを戻す」回転の戻りは、衝突処理ではなく姿勢・model側の処理である。[Game code 1.0.0] その処理は空中CT（`PlayerStateSpinCap::updateSpinAirNerve`）の位置のずらしと10 frameの戻し、および空中移動（`PlayerActionAirMoveControl::update`）の姿勢の補間である（上の「CTの最初のframeの姿勢と位置」）。
- Marioが姿勢として渡す行列がactorのものかmodelのものかは [未RE]（KaronWingのcaptureはactorのbase行列を渡す）。→ actorの仮想関数の同じ位置（KaronWingの `getBaseMtx` と同じ）から取るので actor の base 行列と考えられる [Game code推定]（§20.9）。Hit sensor（攻撃・体の判定）は衝突とは別の仕組みで、今回の範囲外。

**Jump3から空中CTに移るときの姿勢**　[Game code 1.3.0] RE裏付け: 一致（最初から毎F `D/10` を戻す処理）。逆さなどで骨の傾きによる位置補正が入った空中CTをGPで終えるとき、`SpinAir` のstepが20以下なら、投げ始めに保存した向きで一気に直立に戻す。姿勢が戻っても、位置補正の残りはそのまま残る。体のupとアニメの骨のupは別で、§6.5の旋回判定は体のupを使う。

[実行log 1.3.0] Triple Jump（`Jump3`）では、CTの1F前の `JointRoot` と、投げ入力の次のFのstick方向を使うと、投げるFを変えた複数の走りで位置・速度が記録の最後の桁まで一致した。F696に受け取った2走では、F703の姿勢から各Fのアニメの姿勢へ、F704から5Fかけて毎F 20%ずつ補間すると合う。F703に受け取った走りではCTまで補間が見られなかった。受け取りの約8F後というのはこの例の間隔で、開始条件は [未RE]。

**骨の回転と移動量の計算**　[Game code 1.3.0] nn::g3d は隣り合うキーの時刻を F0、F1 として、16 bit整数の係数を使う3次曲線を単精度で次の順に評価する。

```
r = (t − F0) × (1 / (F1 − F0))
値 = (k0 + r × k1) + r × (r × (k2 + r × k3))
```

高次の項には内側から順に `r` を2回掛ける。先に `r²` を丸めると最下位桁が変わることがある。回転角のsin・cosは1周を256分割した表で線形補間し、行列の軸を正規化する。[推定] 再現計算では90°の倍数以外の節点を真値の約1.0000377倍とすると合う。係数の全点照合は [要再検証]。

元ソース: [smo-practice-3 RE（1.3.0の空中投げ・Skew・壁際の移動）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/05f0cb277462b368ac5c3d4ca143322bb3185f94/docs/re/kfr_physics_130.md) / [滝の国の走行記録](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/6dbd9ac815b78089a5c93520cbf91dd65474ff6a/research/kfr-cascade/README.md)

### 17.3 2P Skew

2PではCappyを独立操作できるため、Skewで得た高さをCBへ繋いで保持しやすい。2024当時Placidは「2Pではほぼ毎vertical jumpでSkewを使う」と表現した。1Pではtransition制約のため用途が限定され、偽シラネのような早CBが1P活用を増やした。

[Discord観測 PlacidMink 2026-10-26] 2PでHarrietの爆弾を使ったdamage clipで砂の国の戦闘から出ることは可能だが、非常に精密な動きが要る。Moon出現のcutscene（約8秒）があるため、ルートとしては速くならないと判断された。

### 17.4 Roll SkewのCT方向は未解明

[smo-related-help + strategy-routing / 2024-06〜08 / 後続一般式未発見]

- `LJ skew`と呼ばれるsetupでも、Relaxmasの整理では**skew sourceはRoll animation中のupside-down姿勢**で、LJの役割はその状態からCap Throwを可能にすること。ここでは`Roll Skew`と呼ぶ方がmechanic的に明確。
- Placidの実用指示では、CT方向を反映させるため**Cap Throw frameの次frameまで同方向stickをhold**する必要があるsetupがある。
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

  RE裏付け: 一致 [Game code 1.0.0]（「CTでdownward slopeへsnap」= 地上CTの最初のframeに姿勢のupを面の法線へ割合1.0で置き直す、§17.2。Spin中はupを真上へ寄せる、§7.1）。
- [Discord観測 PlacidMink 2026-08-29] 持ち物のSpinthrow clipは種（seed）ではできるが岩ではできない。seedはMarioを押すだけ（§2.6.1の押しのmessage）だが、岩は実体の当たり判定を持ち、投げ終わる前の約6 frameは必ずMarioを押し戻す。岩のクラスと当たり判定・持ち物の投げの処理（`PlayerCarryKeeper`）は [未RE]。Mario側では、押しのmessageによる押しは壁に5以上めり込むと壁の法線方向の量が減る（§2.6.1）一方、地形として当たる物の押し戻しにはその制限が無い、という違いはある [Game code推定: 岩が地形として当たるかは未確認]。

  → 未解決（岩がどの配置objectかの特定が要る）。補足 [Game code 1.0.0]（`PlayerCarryKeeper::updateCollideLockUp`、`updateCollider` の最後で毎frame）: 物を持って空中にいる間、衝突の押し（`calcOnlyCollidePushVec`）が上向きの成分を持ち、velocityが下向きで、基準位置から30以内しか動いていない状態が**10 frame続くと、持ち物を離す**（引っかかって動けないときの解除）。岩と種で押し戻しが違う理由はここには無い。
  元ソース: [LunaKit Ghidra 1.0.0（`updateCollideLockUp`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L41148-L41203)

**傾きが当たり判定に影響する仕組み** [Game code 1.0.0]（§20.9）:
- 当たり判定の形は姿勢で回るので、pitch/rollを持つと足の矢印も体の球も傾く。
- 床からの押し上げ（足の矢印）は、向きが地面の平均法線、量が「当たりの深さ × 矢印と平均法線のなす角のcos」。傾くほど同じ深さでも押し上げが小さく、矢印が地面に当たる位置もずれる。
- 傾きの変化（snap・補間）は、そのframeの掃引の中で前の姿勢から今の姿勢へslerpしながら判定される。刻みの数は移動距離だけで決まるので、**移動が小さいframeの大きなsnapは、ほぼ1刻みで一気に回る**。

観測（airborneでupright、GPで取り込み、Spinで速く戻る など）を作る姿勢の更新は衝突処理の外にある。CTの姿勢の置き直し（§17.2「CTの最初のframeの姿勢と位置」）と、GP・airborneでuprightへ戻る更新は [Game code 1.0.0] で次のとおり:
- airborne: 空中移動（`PlayerActionAirMoveControl::update`）が毎frame up を真上へ割合 `SlerpQuatRate` 0.15（CT後は0.1）で寄せる（§17.2）。
- GPの開始: 最初のframeに、姿勢を重力の逆へ向けて最大180°一気に回す（`turnQuatYDirRadian`）。傾きが20°以上なら trigger 3（§17.2、衝突の前回の姿勢を置き換える）も立てる。つまりGPの開始でslope skewは即座に消える。
- Spin: 空中Spin中は up を真上へ寄せる（§7.1）。
- 「GPで面のskewを大きく取り込む」「Spinpound landingで一気にfull slope skew」は着地側（GPの着地・`rs::landGroundPoseAndSnap` など）の処理で、呼び出し元を確かめていないので [未RE] のまま。

元ソース: [decomp `PlayerStateHipDrop::exeStart`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateHipDrop.cpp#L102-L122)

Marioの衝突処理のうち読めている範囲は§17冒頭と§20.9を参照。

---

## 19. RCC

[Wiki] <https://smo.wiki/Roll_cancel_clip>

[Game code 1.0.0] Marioの押し戻し本体はGhidraで確認した（§20.9）。 `PlayerCollider::collide` / `moveCollide` / `findCollidePos` / `calcResultVec*` は1.0.0 decompで未実装。地形側（`CollisionParts` / Octree / KCL）と汎用actorのcollider（`al::Collider`）はDecomp PR #1404で読めるようになった（§2.7、§20.7、§20.8）。Marioについて分かっていることは§17冒頭。— 元ソース: [LunaKit RE `re-batch2/player-physics/README.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/README.md) 「未解決」 / [LunaKit RE `re-batch2/actor-system/03_components.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/actor-system/03_components.md) §5

### 19.1 現行基本model

1. Roll等でsurface Aのtilt/stateを持つ。
2. 別surface Bへground contact。
3. Grounded CT / RCでMario tiltがBへ**即snap**。

   RE裏付け: 一致 [Game code 1.0.0]（§17.2「CTの最初のframeの姿勢と位置」）。地上CTは最初のframeに姿勢のupを足元の面の法線へ割合1.0で置き直す（真上から45°まで）。Roll中は毎frame15%ずつしか面へ寄らない（§11.5）ので、Rollで坂Aの傾きを持ったまま面Bに乗ってRCすると、残っていた傾きの差が1 frameで全部消える。この回転は §20.9 の掃引の中で前の姿勢から今の姿勢へ補間されるが、刻みの数は移動距離だけで決まるので、遅いframeでは大きな回転がほぼ1刻みで起きる。PlacidMink（2026-09-04）の「cap throwがuprightへ戻す。坂でRollを始めるとskewを持ち、平らな面へ出ても残り、RCで平らな面へsnapする」と一致。

4. sudden skew / sensor geometry changeが発生。
5. wallとの位置・speed・angleが十分ならwallを通過。

RCという名前だが、原理上**任意のGrounded CTでも成立し得る**。

Convexなsurface transitionが重要そうで、Bがflat / nearly flat / downwardなど大きいsnapを作る形が使われる。

[Discord研究 Intral / PlacidMink 2026-08-29] RCCに要る地形は「**壁へ向かう上り坂（A）→ 平らな面（B）→ 壁**」。上りのAで傾きを持ち、平らなBでRCする。「平ら → 壁へ向かう下り坂」も理論上はあり得るが未証明。Käsegebäckも同じ地点（CTTR area）で長く試して成功していない。

[Game code推定] 姿勢の点からの説明: 壁へ向かう上り坂Aの上では、Marioのupは面の法線へ寄る（Roll中は毎frame15%、§11.5）ので、頭側が壁と反対へ傾く。平らなBでRCすると、地上CTの最初のframeにupが真上へ一気に戻る（§19.1のRE裏付け）。当たり判定の形はMarioの位置（足元）を中心に姿勢で回して置かれる（§20.9）ので、この回転で**体の上の方の形が壁の方へ振り出される**。「平ら → 壁へ向かう下り坂」でRCする場合も、upが壁の方へ倒れる向きのsnapになるので、同じ向きの振り出しが起きる。どちらも「壁へ向かってupが前へ回るsnap」で、PlacidMinkの2つの地形と整合する。横向き（壁と平行な傾き）では振り出しが壁へ向かない（Intralの「壁へ向かう向き」）。どの形がどれだけ動けば壁を越えるかはMarioの形の寸法（§20.9、[Game code 1.0.0] で確定。RC中の組と振り出し量は §19.3）が要る。

[実行log 1.3.0] 森の国のRCCではMario本体がRollingからSpinCapに移ったF6972（step 0）にSquatHeadからHeadへ切り替わった。大きく姿勢が変わったのは次のF6973（step 1）。upは鉛直から6.90°の傾きから8.28°の傾きへ、水平成分の向きを変えながら13.48°回転した。この1更新で本体は水平に27.23u、Head中心は52.37u移動した。通常のHeadはactor間のHitSensorで、地形判定用の球とは中心位置が異なる。この値から壁の通過frameは特定できない。

元ソース: [森のRCCの実測とframeの対応](research/rcc-forest.md#130での姿勢とセンサーの切り替え) / [Mario本体の位置と姿勢](research/rcc-forest-130.csv) / [センサーの位置と有効状態](research/rcc-forest-sensors-130.csv)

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

**衝突処理のコードとの対応**

コードから言えること [Game code 1.0.0]（§20.9）:
1. 当たり判定の形は姿勢の行列で回して置かれ、このframeの姿勢の変化は前の姿勢から今の姿勢へslerpで補間しながら掃引される。
2. 刻みの数は中心の移動距離だけで決まり、回転は数に入らない。1刻みで動く量は、中心では刻み幅以下だが、**中心から離れた形の部分では「刻み幅 + 回転角 × 中心からの距離」まで**になりうる。移動がほぼ0なら、前の姿勢と今の姿勢の2点しか判定しない。
3. 最後の刻みで当たったときは、押し出した後に判定し直さない。
4. 壁の辺・角の押し出しは水平成分だけ、体の球が床の縁に当たったときも水平成分だけ。

観測との対応 [推定]:
- RC・Grounded CTの「即snap」は、1・2により、形の一部（体の球など）を1刻みで大きく動かし、壁の面を判定されないまま越えさせうる。§20.7のKCLの判定では、辺・角には面より低い位置から近づいても当たらず、面の裏側へ深く入った球が面に当たるかは `thickness` との比較で決まる（[要再検証]）。越えた部分が元の面に当たらなければ引き戻されず、壁の裏側の面（thin wall・別の面）に当たればそちら向きに押し出される、という形で「effective geometryがwall内部へ移る」と説明できる。
- 「speedが高いほど必要skewが少ない」は、2の「刻み幅 + 回転角 × 距離」の和で越えられる量が決まる形と矛盾しない。
- 「required skewがcollision shapeに依存」は、越えるのが中心からの距離が大きい形の部分である点と矛盾しない。
- Marioの形の寸法は確定している（§20.9、[Game code 1.0.0]）: RC中は形の組が Normal（体の球の中心65、頭の球の中心105、上端160）。足元を中心に姿勢が16°回ると、頭の球の中心は約29、上端は約44動く（`2·r·sin(8°)`）。刻み幅は30。1.2+での変化（§19.6）は1.0.0だけでは比べられない。
- **RCで組が切り替わる** [Game code 1.0.0]: Roll中は Mini の組（体の球1つ、中心55、上端110）で、RC（SpinCap nerve）に入ったframeに Normal の組へ切り替わり、**頭の球（中心105）が新しく現れる**。切り替えのframeは前の組の大きさから新しい組の大きさへ変えながら掃引する（§20.9）。姿勢のsnap（§19.1）と同じframeに形そのものも高く大きくなるので、§19.1の「sudden skew / sensor geometry change」の「geometry change」に当たる [推定]。1.3.0の実行logではHitSensorがstep 0、姿勢がstep 1で変わっており（§19.1）、地形判定用の形がどちらのframeで変わるかは未確認。
- §19.5の数値（16° snap、40.08uなど）は、壁の形と速度方向が分からないとまだ計算で再現できない（12.66 + 27.42 = 40.08 は skew と speed の単純な和）。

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

[Game code 1.0.0] Marioの押し戻し本体はGhidraで確認した（§20.9）。 `PlayerCollider::collide` / `moveCollide` / `findCollidePos` / `calcResultVec*` は1.0.0 decompで未実装。地形側（`CollisionParts` / Octree / KCL）と汎用actorのcollider（`al::Collider`）はDecomp PR #1404で読めるようになった（§2.7、§20.7、§20.8）。Marioについて分かっていることは§17冒頭。— 元ソース: [LunaKit RE `re-batch2/player-physics/README.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/README.md) 「未解決」 / [LunaKit RE `re-batch2/actor-system/03_components.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/actor-system/03_components.md) §5

### 20.1 まとめて一mechanismにしない

2026-07のPlacid/Intral議論では、RCC・Rocket Flower clip・Surface ClipなどをSlope Skewの広い観点で関連付けつつも、**speedが影響する理由は同じではない**と整理された。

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

**衝突処理から言えること（§20.2〜§20.5共通）** [Game code 1.0.0]（§20.9）:
- 形の組（`CollisionShapeKeeper`）を差し替えたframeは、前の組の大きさから新しい組の大きさへ変えながら掃引する。Marioはstateによって組を差し替える（§20.9「formと組の対応」、[Game code 1.0.0]: Swim・Roll・崖つかまり等で組が変わる）ので、組の形が急に変わるframeがある。Surface Clipの「swimming stateへの遷移」と関係するかは [推定]。
- 押し出しは軸ごとに「正の最大 + 負の最小」で合成する。seamで同じ平面の2枚に当たっても押し出しは2倍にならない。凸の角で2面に当たると、2つの押し出しの軸ごとの最大を合わせた向き・量になる。
- 壁の辺・角の押し出しは水平成分だけ。床の縁に体の球が当たった押し出しも水平成分だけで、矢印の地面から2.5以内の高さの床の縁は無視する。
- 最後の刻みで当たったときは押し出した後に判定し直さないので、角・seamで別の面へ押し込まれた位置がそのframeの結果になりうる。
- `setWallBorderCheckType` が `All` / `NoFace` の間は、`rs::calcExistCollisionBorder` が真になる壁の衝突（`NoFace` は辺・角だけ）が無視される。「縁」は当たった面のすぐ裏（約1以内）に逆向きの面がある所で、通常の組は `NoFace`（§20.9「設定の呼び出し側」、[Game code 1.0.0]）。ledge・corner・Cap Throw Clipとの関係は [推定]。
- thin wall（DSWC）: KCLの面は片側だけ当たる（§20.7）。形の一部が1刻みで壁の厚さを越えると、裏側の面に当たってそちらへ押し出される、という形は§19.3の「衝突処理のコードとの対応」と同じ [推定]。

[Discord研究]（Bela 2026-09-12 `1548249716863537163`、wallonice `1548265604497014854`、Vivian (jolly) `1548266354476322927`、Parxio `1548311174335041687`、relaxmas `1548424760273281135`、lim 2026-10-11 `1558853690985816176`）: 「Lake clip前のzipperの所の壁で double sided wall clip ができるか」という質問に、wallonice・Vivian・Parxioが「その壁は両面ではない」と答え、relaxmasは「その壁で、両面の壁でしか効かないと気づいた」と書いた。limは別の場面で「LJ skewでdswcしてMetroのRC car cageへ」と小文字の `dswc` を使った。

- 同じ会話の中で "double sided wall clip" という語句と略語 `dswc` が出るが、**略語の展開を明言した発言は無い**。`DSWC` の展開は引き続き確定させない [要再検証]。
- [Game code 1.0.0]（§20.9「設定の呼び出し側」）通常の組では、**当たった面のすぐ裏（約1以内）に逆向きの面がある壁**＝厚さのほとんど無い両面の壁では、球の**辺・角**への当たりを押し出さず記録もしない（`NoFace` の縁チェック）。面への当たりは押し出す。
- [推定] 「両面の壁（表と裏の両方に面がある壁）でだけ成立する」というDSWCの性質は、上の「通常の組では両面の薄い壁の辺・角が無視される」ことと、「KCLの面は片側だけ衝突する」ことに整合する。片面だけの壁ではこの無視が起きず、抜けた先に押し出す裏の面も無い。どの衝突の仕方で抜けるかは未検証。
- [romfs 1.3.0] Lake homeのzipper（`LakeWorldHomeFastenerParts000`〜`002`）のKCLは、どれも1枚の面だけでできている（000・001は床、002は壁で、面の向きはすべて同じ側。裏向きの面は無い）。Belaの言う壁がzipper自体（002）なら「両面ではない」と一致するが、どの壁かは特定していない（地形側の壁かもしれない）。

Cap Throw Clipの1.2 patch（§20.4）とRCCの1.2での変化（§19.6）は、1.0.0のコードだけでは比べられない [未RE]。

### 20.6 object由来の見えない壁（Moon Kingdom地下, 1.0.0 code）

地形（KCL）ではなく、objectの当たり判定が見た目と別に残る例。

**scaleによる見た目と当たり判定のずれ（一般則）** [Decomp PR #1404 / Matching・CI失敗]（`CollisionParts::makeEqualScale`）+ [Game code 1.0.0]（master `initActorCollisionWithFilePtr`、Matching）: 当たり判定の行列は常に**3軸同じscale**に直される。3軸のscaleがほぼ同じならそのまま。違う場合、通常のactor初期化（`initActorCollisionWithFilePtr`）が設定する `Average` では **3軸の平均scale** に揃える（`setForceCollisionScaleOne` を呼ぶactorは scale 1 に揃える）。したがって**配置で縦横比を変えたobjectは、見た目と当たり判定の大きさが一致しない**（伸ばした軸では判定が見た目より小さく、縮めた軸では大きい）。境界球の半径も揃えたscaleで計算される。どのobjectが非一様scaleで配置されているかは [未RE]（romfsの配置データ依存）。

元ソース: [CollisionParts.cpp L170–L205](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/CollisionParts.cpp#L170-L205) / [master ActorInitFunction.cpp L587–L592](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/LiveActor/ActorInitFunction.cpp#L587-L592)

**最後の部屋の見えない壁（`MoonBasementFinalGate`）** [Game code 1.0.0]（1.3.0も `receiveMsg` / `exeBreak` の構造が同じ）/ 実際に起きることはエミュ未再現

- 門（中心 (-54700, 13400, 58950)）は、透明な当たり判定 `BreakPillar1〜4.kcl` を持つ。4枚とも「門の中心から±2400の四角い壁、高さ0〜4209」で、中央の足場を囲む。ほかに `Break1〜5`（門のすぐまわり、±1000〜±720）があり、全9部品が最初から有効。部品は `CollisionAnimCtrl` が別actor（親の `"Collision"` sensor付き）として作り、外すときは `kill` する。
- `MoonBasementClimaxWatcher::control` は毎frame、倒れた柱の数を数える。増えたら `MoonBasementFinalGate::startBreakPillar(n)` を呼ぶ。この関数は `BreakPillar1〜(n−1)` を外し（取りこぼしの回収）、BreakPillar nerveへ移る。`exeBreakPillar` は **動き `BreakPillar n` が最後まで再生されたときだけ** n枚目を外す。
- 門の `receiveMsg` は、**倒れた柱が4本以上なら、どのnerve中でも** `isMsgKoopaHackPunchCollide` / `isMsgExplosionCollide` を受け付けてBreakへ移る（BreakPillarの途中かを見ない）。
- **条件:** 4本目の柱の後、動き `BreakPillar4` の再生中に門が1発目を受けると、BreakPillarが打ち切られて **`BreakPillar4` の壁が残る**。柱はもう増えないので回収されず、門を完全に壊すまで残る。1〜3本目の間は柱の数が4未満なので起きない。1発目になりうるのは、capture中のKoopaの炎の玉が透明な箱の外壁に当たること（箱は門のsensorにつながる）。パンチが箱の外から届くかは未確認。
- Breakの動きの途中に次の1発が来ると、前段の `Break k` も残る。5発目のBreak5の途中に6発目が来ると、BreakLastへ移り `Break5` が残る。このとき **`SwitchBreakEndOn` もONにならない**。そのため、これをSwitchStartにする床 `KeyMoveParts024〜026` が下がらず、落石の位置（`FallChangePosition`）も切り替わらない。門はBreak 5発 + BreakLast 12発の計17発で `kill` され、残った部品も全部消える [Game code推定]。
- 柱（`MoonBasementPillar`）は **Wait中しか攻撃を受け付けない** ので、柱では途中割り込みによる部品の取り残しは起きない。柱のswitch `SwitchFirst〜FifthPillarBreakOn` は、どの柱かではなく何本目かで入る。

**capture中のKoopaの攻撃** [Game code 1.0.0]: 炎の玉は16個のpool（`KoopaFireBall::createForHack`）。appear直後に前方の壁を `getFirstPolyOnArrow` で調べ、当たれば `sendMsgExplosionCollide` を送る。飛行中も `isCollidedWallVelocity` で壁に当たると爆発する。パンチは PunchStart / Punch の **step 3〜12** に、相手1 actorにつき1回 `sendMsgKoopaHackPunchCollide` を送る。この部屋の柱・門・落石は `isMsgKoopaFire` を見ない。

**落石（`MoonBasementFallObj`）** [Game code 1.0.0]: 出し手 `MoonBasementMeteorPointObj` が `DelayStep` / `IntervalStep` ごとに出す。透明でappearし、**毎frame 30の等速落下**（`setVelocityToGravity(30)`）。step 0〜15で不透明になる。接地、`DeathArea`、step 360以上、爆発・パンチ・衝撃波で `kill` される（当たり判定も消える）。**`KoopaHackFunction::isStopKoopaHack` が真の間は、落石と出し手のmovementが丸ごと止まる**（描画と `calcAnim` は止まらない）。

**脱出路の壁（`MoonBasementGate` / `GateParts`）** [Game code 1.0.0]: 当たり判定はinit時に1回だけ作った行列（`createCollisionObjMtx`）に付く。`moveSlideToTarget` でmodelを横へずらしても、**当たり判定は元の位置に残る**。壊れたら `kill` で消える（GatePartsは5 frame後）。

**2DSS（月の国の地下、2D Koopa脱出区間）** [外部記事 + ユーザー記述 / code未確認]: `MoonWorldBasement003Zone` の崩れる壁（可動部品 `MoonWorldBasementKeyMoveParts014〜021`）の切れ目に、見えない床の当たり判定が残る。Marioの位置はおよそ (-10400, 6250, 58831)（クッパをcaptureした時の位置で、床の高さではない）。どの部品のどの三角形かは未特定。 [未RE] → 部品と高さ、クッパの動きは[§20.12](#2012-2dsscapture中のクッパの移動と継ぎ目)で特定した。

元ソース: [smo-practice-3 月の国地下・最後の部屋の見えない壁（1.0.0静的解析）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/moon_basement_invisible_wall_opus.md) / [smo-practice-3 Collision View依頼（2DSSの目的と座標）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/collision_view_request.md)

### 20.7 地形collisionのデータ構造（1.3.0 code）

[Game code 1.3.0]（1.0.0 symbolと命令列で対応）。1.0.0は Decomp PR #1404（Matching・CI失敗）で同じ構造を確認。

- `al::Scene` → `LiveActorKit` → `CollisionDirector` → root octree（深さ上限8）。節は `octants[8]`、AABB、所属する `CollisionParts` のlistを持つ。球検索は、子の境界箱と検索球が重なる節だけをたどる。
- `CollisionParts`: world行列（行優先3×4。更新前の行列と比べてから更新する）、`KCollisionServer`、special purpose、境界球半径（= KCL最大頂点距離 × scale）、有効flag 2つ（user側 / system側）、「動く部品」の印。検索はspecial purpose付き・無効な部品を除外し、境界球が遠い部品を飛ばす。
- **「動いている」の判定と1 frameの移動量** [Decomp PR #1404 / Matching・CI失敗]（`CollisionParts::updateMtx` / `isMoving` / `calcForceMovePower`）: 部品は毎frame、同期先の行列と現在の行列を全12要素で比べる。違えば「前frameの行列」を保存して新しい行列に替え、静止カウンタを0にする。同じならカウンタを+1する。**`isMoving()` は静止カウンタが0のframe（行列が変わったframe）か、常時動く印（`mIsMoving`）があるときだけ真**。
  足場の移動量は「その点を前frameの足場ローカル座標に置き、今frameの行列で戻した位置 − 元の位置」:
  ```cpp
  movePower = BaseMtx * (PrevBaseInvMtx * pos) - pos;   // 平行移動と回転の両方を含む
  ```
  `forceResetAllMtxAndSetUpdateMtxOneTime`（行列の強制書き換え）は前frameの行列も同じ値に揃えるので、**その書き換えでは「動いた」扱いにならず、移動量も0**（瞬間移動する部品は乗っている物を運ばない・押し出しの掃引もしない）。
- **動いている部品との判定** [Decomp PR #1404 / Matching・CI失敗]（`CollisionParts::checkStrikeSphere` / `checkStrikeSphereForPlayer`）: 動いている部品に対しては、球を部品のローカル座標で「前frameの位置 → 今frameの位置」へ刻み幅 `min(0.9 × 半径, 35)`（ローカル座標の長さ）で動かしながら調べ、最初に当たった刻みで止める。そのとき「部品がまだ動く残り」を面法線方向へ射影したもの（`movingReaction`）が当たり情報に付く。汎用版は「動く向きと面法線の内積 > 0 の面（背面）」を最後の刻み以外で除外するが、**Player版（`ForPlayer`）はこの除外をせず、呼び出し側の移動方向も足さない**。

元ソース: [CollisionParts.cpp L256–L284（updateMtx）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/CollisionParts.cpp#L256-L284) / [L235–L245（強制書き換え）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/CollisionParts.cpp#L235-L245) / [L345–L392（checkStrikeSphere）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/CollisionParts.cpp#L345-L392) / [L482–L529（ForPlayer）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/CollisionParts.cpp#L482-L529) / [L633–L641（calcForceMovePower）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/CollisionParts.cpp#L633-L641) / [L657–L665（背面除外フィルタ）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/CollisionParts.cpp#L657-L665) / [CollisionParts.h L122–L126](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/CollisionParts.h#L122-L126)
  - [Game code 1.0.0] Marioは `CollisionParts::checkStrikeSphereForPlayer` を使わない（名前からの推定との差異）。掃引の各刻みは `CollisionMultiShape::check`（形の組・姿勢の行列・大きさ・残りの移動・部品フィルタを渡す。decomp未実装）を呼び、自前のcallback（`callbackFromParts` / `callbackFromServer`）で判定する。KCLの段の `KCHitSphereForPlayer` は使う（§20.9「設定の呼び出し側」「判定本体の中身」）。動く部品の衝突結果には `movingReaction` が付き、PlayerColliderはそれを押し出しの合成に使う。
- **可動部品の付け替え** [Decomp PR #1404 / Matching・CI失敗]（`CollisionPartsKeeperOctree::movement`）: `movement` は (1) 全節をたどって各部品の行列を更新し（`updateCollisionParts`）、**動いていて今の節の箱に境界球が収まらなくなった部品**を退避listへ移し、(2) **同じ `movement` の中で**退避listの部品をrootから入れ直す（無効な部品は外す）。したがって `movement` の後に検索から漏れている部品は無い。`movement` は `CollisionDirector::execute` から毎回呼ばれる。行列の同期・この更新・各actorの衝突計算の順序は一部が分かっている [Game code 1.0.0（実行表） / Decomp PR #1404（Matching・CI失敗） / romfs 1.3.0（各actorのリスト）]: actor の movement の末尾（と `calcAnim`）の `syncCollisionMtx` → `CollisionParts::syncMtx` は、**行列を `mSyncMtx` に写すだけ**。当たり判定に使う行列（`mBaseMtx`）・前frameの行列・「動いた」の判定は、`CollisionDirector::execute` → `CollisionPartsKeeperOctree::movement` → `updateCollisionParts` → `CollisionParts::updateMtx` で初めて更新される。つまり actor が動いた後の `syncMtx` は当たりの行列の「次の値」を置くだけで、実際の当たりの行列（と前frameの行列・1 frameの移動量）は **実行表の21番 `コリジョンディレクター` の1回の `movement` でまとめて入れ替わる**（21番は14〜20番の `コリジョン地形` 系の後、22番 `地形オブジェ`・25番 `乗り物`・30番 Mario・37番 `敵` の前）。したがって:
  - **14〜20番（`コリジョン地形` 系）に入る足場**は、同じ frame の director より先に動くので、**Mario（30番）はその frame の新しい位置**と、その frame の移動量（`movePower`）で判定する。動く足場の多くはこちら（romfs の `InitExecutor.byml`: `CommonLift4x4`・`BlockBrick`・`CloudWorldHomeHipDropMoveLiftParts000` は `コリジョン地形`。`Kuribo`・`Tank` は `敵`）。
  - **22番以降（`地形オブジェ`・`乗り物`・`敵` など）で当たりを持つ actor**は director の後に動くので、その frame の新しい行列は**次の frame の director で入る**。Mario はその frame、1 frame 前の位置の当たりで判定する（1 frame 遅れ）[Game code推定: 実行表と `updateMtx` の位置からの帰結。実機未検証]。
  - octree の付け替え（境界を出た部品の入れ直し）も同じ `movement` の中なので、21番より後の検索（Mario・敵・Cappy）で漏れる部品は無い（上の記述どおり）。
  - どの actor がどのリストかは archive の `InitExecutor.byml` かコードの `initExecutorUpdate` で決まり、全件は調べていない。
  元ソース: romfs（1.3.0）`ObjectData/CommonLift4x4.szs` ほかの `InitExecutor.byml` / [LunaKit RE `re-batch2/actor-system/execute_tables.tsv`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/actor-system/execute_tables.tsv) / [master LiveActor.cpp L180–L196（movement 末尾の `syncCollisionMtx`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/LiveActor/LiveActor.cpp#L180-L196) / [master ActorCollisionFunction.cpp L98–L111](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/LiveActor/ActorCollisionFunction.cpp#L98-L111) / [CollisionParts.cpp L247–L284（`syncMtx` / `updateMtx`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/CollisionParts.cpp#L247-L284) / [CollisionDirector.cpp L168–L171](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/CollisionDirector.cpp#L168-L171) / [CollisionPartsKeeperOctree.cpp L282–L300](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/CollisionPartsKeeperOctree.cpp#L282-L300) / [CollisionPartsCheck.cpp L157–L164（`updateCollisionParts`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/CollisionPartsCheck.cpp#L157-L164)
- Octreeの設定は `CollisionPartsKeeperOctree(節の上限 256, 深さ 8, 最小の箱 1000)`。子の箱は親と同じ大きさで中心を1/4ずらした「loose octree」で、`節の深さ+1 < 8` かつ `箱の辺 ≥ 2×1000` のときだけ子へ下りる。部品は「中心の座標で選んだ子の箱に境界球が丸ごと収まる」限り深く入る。
- 当たり情報の上限: 球・矢印・円盤の検索結果は各 **512件**、`al::Collider` 用の作業配列は **64件**。満杯になると残りの部品は調べない。

RE裏付け: 一致（深さ上限8、子の箱と検索球が重なる節だけをたどる、special purpose付き・無効な部品の除外）。補足: special purpose付きの部品が除外されるのは**検索に部品フィルタが付いていないときだけ**。「境界球が遠い部品を飛ばす」判定（`isFarAway`）は球ではなく**軸ごとの距離**（|dx|, |dy|, |dz| のどれかが `境界球半径 + 検索半径` を超えたら除外）。球の判定でも `L ≤ 0` のprismは使わず、同じprismを2回数えない。

元ソース: [CollisionPartsKeeperOctree.cpp L111–L162](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/CollisionPartsKeeperOctree.cpp#L111-L162) / [L282–L329](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/CollisionPartsKeeperOctree.cpp#L282-L329) / [CollisionDirector.cpp L13–L33, L168–L171](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/CollisionDirector.cpp#L13-L33) / [CollisionPartsCheck.cpp L61–L81, L158–L179](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/CollisionPartsCheck.cpp#L61-L81) / [CollisionUtil.cpp L510–L540](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/CollisionUtil.cpp#L510-L540) / [KCollisionServer.cpp L304–L408](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/KCollisionServer.cpp#L304-L408)
- KCL model: headerの先頭4つのu32が、頂点・法線・prism・内部octreeへのoffset。頂点・法線はfloat×3。prismは20 B（`+0` 長さ L(float)、`+4` 頂点index、`+6` 面法線index、`+8/+10/+12` 辺法線index N1〜N3）。件数は `(octreeOffset − prismOffset)/20`。`checkPoint` はLが正のprismだけを使う。
- **prismから三角形を戻す式**（`calcPosLocal`）: A = 頂点、F = 面法線とする。
  `B = A + cross(F, N2) · (L / max(dot(cross(F, N2), N3), 2^-23))`
  `C = A + cross(N1, F) · (L / max(dot(cross(N1, F), N3), 2^-23))`
  ゲームは分母に下限 2^-23 を掛ける。LunaKitの `CustomKCollisionServer` はBの外積の順序が逆で、下限が無い（下限が効かない範囲では符号が打ち消し合うので結果は同じ）。
- **球とprismの当たり方** [Decomp PR #1404 / NonMatching]（`KCollisionServer::KCHitSphere`、NonMatchingMinor）[要再検証]: 球の中心をprismの頂点Aからの相対位置 p として、3本の辺法線への距離 `e1 = p·N1`、`e2 = p·N2`、`e3 = p·N3 − L` と、面からの高さ `h = p·F` を求める。どれかの `e ≥ 半径 r` なら外れ。めり込み量の初期値は `r − h`（負なら外れ）。
  - 中心が三角形の内側（3つの e がすべて0以下）なら**面**に当たる。
  - 一番外に出ている辺 `e` について、隣の辺との角度から**辺**か**角**かを決める。辺は **`e ≤ h` のとき（中心が辺の外側へ出ている量より面からの高さの方が大きい = 辺から面側へ45°以内）だけ**当たり、めり込み量は `sqrt(r² − e²) − h`。角は角までの水平距離 `d` が `d < r` かつ `d × √2/2 ≤ h` のときだけ当たり、めり込み量は `sqrt(r² − d²) − h`。
  - つまり、**中心が面の高さより低い位置から辺・角に横から近づいた球は、その三角形に当たらない**（その場合は隣の壁など別の三角形が受け持つ）。
  - 押し出しベクトルは2種類ある（master `SphereHitInfo::calcFixVectorNormal` / `calcFixVector`、Matching）: 面法線方向へめり込み量だけ押すもの、または辺・角の当たりでは「当たった点 → 球の中心」の向きへ `(F × めり込み量)·向き` だけ押すもの。汎用actorがどちらを使うかは案4-1（床は常に前者）。
- **面に当たる条件と `thickness`** [Game code 1.0.0]（Ghidra decompile）: 面の衝突判定は「めり込み量（`r − h`）≤ KCL headerの `thickness × 部品のscale`」のときだけ成立し、超えた場合は衝突しない。点の判定 `checkPoint`（Matching、「0 ≤ 面の下への深さ ≤ thickness」で衝突）と同じ向きである。[Decomp PR #1404] のコードは「めり込み量 > thickness」で衝突としていて、この比較の向きは誤り（PR自身も「この比較の命令の順序が違う」とコメントしている）。RE裏付け: 差異（PRのコードと）。
  元ソース: [LunaKit Ghidra 1.0.0（`KCHitSphere`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_alphys.c#L67151-L67380)

- [Game code 1.0.0]（Ghidra decompile）`KCHitSphereForPlayer` は `KCHitSphere` と分岐・計算が完全に同じ（Ghidraの疑似Cでラベル名以外の差が無い）。`checkSphereForPlayer` も `checkSphere` と同じ探索で、関数サイズの差（1196 B と 1204 B、8 B）は命令の並びの違いだけと読める。[Decomp PR #1404] のPRコードでも汎用版と一字一句同じ処理（`KCHitSphereForPlayer` と `KCHitSphere` の関数サイズはどちらも 1252 B）。したがって**KCLの段ではMario用の特別な処理は無い**。
  元ソース: [LunaKit Ghidra 1.0.0（`KCHitSphereForPlayer`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_alphys.c#L68146-L68375)

元ソース: [KCollisionServer.cpp L11–L18（checkHitFace）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/KCollisionServer.cpp#L11-L18) / [L214–L277（checkPoint、Matching）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/KCollisionServer.cpp#L214-L277) / [L441–L607（KCHitSphere）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/KCollisionServer.cpp#L441-L607) / [L927–L1202（ForPlayer版）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/KCollisionServer.cpp#L927-L1202) / [master CollisionPartsTriangle.cpp L240–L270（押し出しベクトル）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Collision/CollisionPartsTriangle.cpp#L240-L270)

元ソース: [smo-practice-3 Collision View解析A（octree・CollisionParts・KCL）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/collision_view_sol_a.md)

### 20.8 汎用actorの衝突処理（al::Collider, 1.0.0 code）

Mario本体は別クラス `PlayerCollider`（decomp未実装、Ghidraで確認、§20.9）を使う。Marioの衝突処理の中身と、この `al::Collider` との違いは §20.9。ここは敵・objectなど**LiveActor共通のcollider**（`al::isOnGround(actor)`・`al::isCollidedWall(actor)` 等が結果を読む）。capture中の各actorがどちらを使うかはactorごとで [未RE]。Cappyは `PlayerColliderHackCap` で、これとも別。

[Decomp PR #1404] 分岐・ループは `preCollide` / `findCollidePos` / `storeContactPlane` / `calcMovePowerByContact` が Matching・CI失敗、全体をまとめる `collide` と押し出しを合成する `obtainMomentFixReaction` は NonMatchingMinor（命令順・レジスタの違いとPRは説明）[要再検証]。作業ブランチ `Collider`（別の作者の独立した実装）も同じ刻み幅・同じループになっている。

1回の `collide(velocity)` の流れ:

| 順 | 処理 | 内容 |
|---|---|---|
| 1 | 足場の移動量 | 前回の接地面が動く部品なら、その1 frameの移動量（§20.7、案2-1の式）を求める。地面から離れる向きなら法線成分を除く |
| 2 | 前処理の掃引（`preCollide`） | **前回の衝突後の位置 → 今の判定位置（actorの現在位置 + 足場の移動量）** を刻みながら当て、めり込みを押し出す。setTrans等で位置を書き換えた分もここで掃引される |
| 3 | 本体の掃引（`findCollidePos`） | velocity分を刻み幅 **`min(0.9 × 半径, 35)`** で進め、**最初に何かに当たった刻みで止まる** |
| 4 | 押し出しと滑り | 当たった面すべての押し出しを合成して位置に足す。残りの移動から押し出し方向へ食い込む成分を除き、**残りの移動がもとのvelocityと逆向き（内積 < 0）なら終了**、そうでなければ残りを再び掃引（3へ） |
| 5 | 接触面の記録 | 床・壁・天井（§2.7の70°/110°分類）ごとに、**めり込み量が最大の1枚**をその種類の接触面にする |

- 戻り値は「位置の変化量」だけで、**velocityは書き換えない**（§2.6のMarioと同じ形）。何にも当たらなければ `位置の変化 = (preCollide後の位置 − 判定位置) + velocity`。
- **押し出しの合成**: 面ごとの押し出しベクトルを、**軸ごとに「正の最大値 + 負の最小値」** で合成する（和ではない）。同じ向きに押す面が何枚あっても、その軸の押し出しは一番大きい1枚分。**床の分類の面は、辺・角の当たりでも常に面法線方向へ押す**（例外flag `mIsDisableGroundNormalCheck` はPRで「常にfalseに見える」とされる）。壁・天井の分類の面は、同じ分類の面に1枚でも「面」で当たっていれば面法線方向、そうでなければ辺・角の当たりは「当たった点 → 中心」の向きへ押す。動く部品の押し返し（`movingReaction`）は、押し出しと同じ向き（内積 ≥ 0）のときだけ同じ合成に加わる。
- 接触なしの距離は **−99999**（MarioのPlayerColliderは −100000、§24.9。別クラス）。RE裏付け: 一致（Marioの −100000、[Game code 1.0.0]: `PlayerCollider::clear` / `onInvalidate` / `collide` の先頭が地面・壁・天井と足の矢印の3つの枠を −100000 にする）。
- 接地の法線の猶予: `getRecentOnGroundNormal(coyoteTime)` は接地中は接地面の法線、離れてから `coyoteTime` frame以内は最後の接地面の法線、それ以降は (0, 1, 0) を返す。
- 1回に覚えられる当たり面は64枚（`CollisionDirector` の共有配列）。超えた分は押し出しに入らない。

```cpp
// al::Collider::collide（要約）
step = min(0.9 * radius, 35);
preCollide(prevPos -> checkPos + platformMove);            // 前回位置からの掃引
if (!findCollidePos(pos -> pos + velocity, step)) return pos - checkPos + velocity;
do {
    fix  = combine(axis-wise max + min of each plane's push);
    pos += fix;
    remain -= min(dot(remain, dir(fix)), 0) * dir(fix);   // 押し出し方向へ食い込む成分を除く
    if (dot(velocity, remain) < 0) break;
} while (findCollidePos(pos -> pos + remain, step) && !done);
```

元ソース: [Collider.cpp L115–L143](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/Collider.cpp#L115-L143) / [L183–L274（合成・接触面）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/Collider.cpp#L183-L274) / [L277–L376（collide）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/Collider.cpp#L277-L376) / [L378–L462（preCollide・findCollidePos）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/Collider.cpp#L378-L462) / [SphereInterpolator.cpp L5–L37（刻み）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/SphereInterpolator.cpp#L5-L37) / [ブランチ Collider.cpp L304–L395（独立実装）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/branch-Collider/files/lib/al/Library/Collision/Collider.cpp#L304-L395)

補足: 刻みは「移動距離 + 半径の変化」を `step` で割った割合で進む（`SphereInterpolator`、masterでもMatching）。1刻みが半径の0.9倍以下なので、**汎用actorは1刻みで自分の半径より薄い壁を飛び越えない**。ただし刻みの上限35は半径に関係なく効く。

### 20.9 Marioの衝突処理（PlayerCollider, 1.0.0 code）

[Game code 1.0.0]（Ghidra decompile。`PlayerCollider::collide` / `moveCollide` / `findCollidePos` / `calcResultVec` / `calcResultVecArrow` / `calcResultVecSphere` / `calcResultVecDisk` / `calcGroundArrowAverage`。decomp masterでは未実装）

Marioの押し出しは、汎用actorの `al::Collider`（§20.8）とは別の `PlayerCollider` が行う。Marioの当たり判定は1つの球ではなく、**矢印・球・円盤をまとめた形の組**（`CollisionShapeKeeper`）で、組全体を**Marioの姿勢の行列で回して**置く。矢印は足元へ下向きに伸びる線（地面を探す）、球・円盤は体。Marioの形の寸法（何本・どこに・どの大きさ）は `PlayerColliderHakoniwa::init` 側で [未RE]。

参考（Marioではない）: decomp済みの capture `KaronWingStateHack` は同じ `PlayerCollider` を使い、足の矢印3本（`LegFront` / `LegLeft` / `LegRight`、中心から半径40の位置に120°おき、原点の40上から60下向き）、体の球（半径70、中心の高さ90）、頭の球（地面を無視）を作り、actorの base 行列を姿勢として渡し、床・壁・天井の分類角を60°にしている。

**Marioの形の寸法の所在** [Game code 1.0.0（所在） / 値は下の「Marioの形の寸法」で [Game code 1.0.0]]

- Marioの形の組を作るのは `PlayerColliderHakoniwa::init`。ctorが受け取る `PlayerConst` の既定値（`CollisionRadius` 55・`CollisionRadiusSquat` 45・`CollisionRadiusStand` 45・`CollisionSmallStepHeight` 25）とは別に、init内の定数から寸法が決まる。
- 形の組は状態で切り替わる: `PlayerColliderHakoniwa` に `changeCollisionNormal` / `changeCollisionMini` / `changeCollisionSwim` があり、`PlayerActorHakoniwa` の更新の中で `PlayerFormSensorCollisionArranger` が Squat・WallGrab・GrabCeil・PoleClimb・Swim・Hack・Recovery・Abyss などの姿（form）を設定する（`setFormAction…`、`setCollisionShapeOffsetGround`）。各formの組とオフセットは下の「formと組の対応」を参照。
- romfsには地形用の形のデータは無い [romfs 1.3.0]: `PlayerActorHakoniwa.szs` の中身は `InitClipping` / `InitPose` / `InitEffect` / `InitExecutor` / `ActorHitReactionCtrl` / `InitAudio` / `PlayerConstMoon` / `InitSensor` / `InitDebug` だけ。`InitSensor.byml` にある球は**hit sensor**（物・敵との接触、地形の押し戻しとは別の仕組み、§2.5）で、通常姿勢は `Foot`（半径40、高さ40）・`Body`（50、75）・`Head`（40、110）、Squatは `SquatFoot`（30、30）・`SquatBody`（40、40）・`SquatHead`（30、50）。

**Marioの形の寸法** [Game code 1.0.0]（`PlayerColliderHakoniwa::init` と無名の補助関数 `0x43657c` / `0x4367b8`。浮動小数の定数は命令で確認。座標はMarioの位置（足元）が原点、yが上、+zがFacing）

寸法は PlayerConst ではなく init の中の定数（半径55は `CollisionRadius` と同じ値だが、そこからは読んでいない）。足の矢印は3本で、**中心から30離れた所に120°おき（1本はFacing方向 = `LegFront`）、足元の40上から下へ60（足元の20下まで）、余裕20**。3本は**どれも真下へ平行**に伸びる。

| 組（切り替え関数） | 足の矢印 | 体 | 頭 | 組の値（`_54` / `_58`） |
|---|---|---|---|---|
| Normal（`changeCollisionNormal`。Hack・Abyss・Recovery(3D) も同じ組） | 3本（上記） | 球 r55、中心y=65、接地支持（支持半径14.5） | 球 r55、中心y=105 | 25 / 25 |
| Mini（`changeCollisionMini`） | 3本 | 球 r55、中心y=55、接地支持（14.5） | なし | 0 / 25 |
| Swim（`changeCollisionSwim`） | 3本 | 球 r55、中心y=55、**地面を無視** | 球 r55、中心y=105 | 25 / 0 |
| GrabCeil | 3本を (0,−140,0) ずらす | 球 r55 (0,−75,0)、接地支持（30） | 球 r55 (0,−35,0)、地面を無視 | 0 / 0 |
| WallGrab | 3本を (0,−140,−50) | 球 r55 (0,−75,−50)、地面を無視 | 球 r55 (0,−35,−50)、地面を無視 | 0 / 0 |
| PoleClimb | 3本を (0,−35,−50) | 球 r55 (0,30,−50)、地面を無視 | 球 r55 (0,60,−50)、地面を無視 | 0 / 0 |
| 2DNormal（Recovery(2D) も同じ） | 3本 `LegLeft`/`LegCenter`/`LegRight` を z=+40/0/−40、同じ長さ | 円盤 r55 (0,55,0)、法線x、半厚5、接地支持（14.5） | 円盤 r55 (0,130,0) | 0 / 0 |
| 2DMini | 同上 | 同上 | 円盤 r55 (0,55,0) | 0 / 0 |

- 組の値 `_58` は「体の球が床の縁に当たったとき、矢印の地面からこの高さ以内なら地面として支える」高さ（下の球の行の「一定」）で、Normal・Miniは**25**。`_54` は円盤の辺・角を無視する高さ（KaronWingの35に当たる値）で、Marioの円盤（2D）の組では0。
- **刻み幅**: 矢印の境界球の半径は長さの半分の30（`CollisionShapeInfoArrow` のctor、命令で確認）なので、3Dの組の形の刻み幅は **30**（35の頭打ちより小さい）。
- **分類角**: `PlayerCollider` のctorの既定値が **70°** で、`PlayerColliderHakoniwa` は変えない。Marioの床・壁・天井の境界は `al::calcPolygonType` と同じ（§2.7）。
- 円盤の半厚は5（`getColliderDiskHalfHeight`）。

**formと組の対応** [Game code 1.0.0]（`PlayerActorHakoniwa::syncSensorAndCollision` → `PlayerFormSensorCollisionArranger::syncForm`）: 毎frame、今のnerveからformを選び、変わったときだけ組を差し替える。

| nerve・条件 | form | 組 |
|---|---|---|
| Squat、Slope、Rolling（Roll中Jumpと終わりを除く `isRolling`）、2DでSquat姿のJump、Squat姿のDamage | Squat | Mini（2Dは2DMini） |
| WallCatch（崖つかまり姿） | WallGrab | WallGrab |
| GrabCeil | GrabCeil | GrabCeil |
| PoleClimb | PoleClimb | PoleClimb |
| Swim | Swim | Swim |
| Hack | Hack | Normal |
| 復帰の判定中 / Abyss / Dead / Bind | 各form | Recovery / Normal / Normal |
| それ以外（Wait・Run・Jump・Fall・**Dive**・**SpinCap**・HipDrop・LongJump など） | Standup | Normal（2Dは2DNormal） |

したがって **Roll中は体の球1つ（中心55）の低い組、Rollを抜けると（RCを含む）頭の球（中心105、上端160）がある Normal の組に1 frameで切り替わる**（§19.3）。砂に沈んでいる間は全部の矢印を沈んだ深さだけ上へずらし、球の接地支持を切る（`setCollisionShapeOffsetGround`）。

元ソース: [bulk `PlayerColliderHakoniwa::init`・補助関数（L43680–43935）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L43680-L43935) / [`changeCollision*`（L44091–44346）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L44091-L44346) / [`getColliderDiskHalfHeight`（L44391–44401）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L44391-L44401) / [`PlayerCollider::PlayerCollider`（分類角70、L41962–42216）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L41962-L42216) / [`syncSensorAndCollision`（L30081–30265）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L30081-L30265) / [`syncForm`（L48538–48721）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L48538-L48721) / [`setCollisionShapeOffsetGround`（L48304–48336）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L48304-L48336) / [re100_all.c `calcResultVecSphere`（`_58` の使い方）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L4559-L5035) / [master CollisionShapeKeeper.cpp L74–L111](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/CollisionShapeKeeper.cpp#L74-L111)

RE裏付け: 一致（MonsterDruide1の「2つ重ねた球と三角形の底」は、体と頭の球と、120°おきの3本の足の矢印に当たる [Game code 1.0.0]、上の「Marioの形の寸法」）。足の矢印が120°おきなので、ledgeの縁との衝突の仕方は**120°周期**で同じになり、§3.6.1の「60°/180°/300° が有利、0°/120°/240° が不利」（どちらも120°おき）と整合する。差異: Xiivlerの「下へ伸びて交わる3本の線」— 3本は**どれも真下へ平行**に伸び、交わらない。romfs `InitSensor.byml` の hit sensor（Foot 40・Body 50・Head 40）とは別の寸法。

元ソース: [LunaKit RE `collision.md` §1.1（PlayerColliderHakoniwaのctor・init）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/collision.md) / [LunaKit RE `exe_flows.md`（`PlayerFormSensorCollisionArranger::setFormAction…` の呼び出し列）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/exe_flows.md) / [LunaKit RE `PlayerConst_table.tsv`（`CollisionRadius` 等）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst_table.tsv) / [master KaronWingStateHack.cpp L44–L111](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Enemy/KaronWingStateHack.cpp#L44-L111)

**1回の `collide(velocity)` の流れ**

| 順 | 処理 | 内容 |
|---|---|---|
| 1 | 足場の移動量 | 前回の衝突で接地していて、その地面が動く部品なら、今の位置での足場の1 frameの移動量を求める（`calcForceMovePower`。地面から離れる向きなら法線成分を除く）。`al::Collider` と同じ式 |
| 2 | 結果のreset | 地面・壁・天井のめり込み量を −100000（接触なし）に戻す。押しつぶしの印も消す |
| 3 | 前処理の掃引 | 「前回の衝突後の位置 → 今の判定位置 + 足場の移動量」がほぼ0（0.001）でないか、当たり判定の大きさが変わったときだけ掃引する。刻み幅 `min(0.99 × 形の刻み幅, 35)` |
| 4 | 本体の掃引 | velocity分を刻み幅 `min(形の刻み幅, 35)` で掃引する（3を行ったときは開始点の判定を省く） |
| 5 | 結果の保存 | 戻り値 = 最終位置 − 判定位置。前回位置・大きさ・**姿勢（今のMarioの行列）**を保存する。接地なら連続接地frame数を+1（上限100000）、接地していなければ0 |
| 6 | 押し出し方向の制限 | `onCutCollideAffectDir` の向きが設定されていれば、その向きの移動をvelocityの成分に置き換える（下記） |
| 7 | 押し出し量の記録 | `getCollidedFixReaction` = 最終位置 −（判定位置 + 足場の移動量 + velocity） |

- **velocityは書き換えない**。返すのは位置の変化だけ（§2.6）。足場の移動量は戻り値に含まれ、FixReactionには含まれない。
- 普通のframeは「前回の衝突後の位置 = 今の位置」なので3は飛ばされる。setTrans等で位置を衝突計算の外から書き換えた分は3で掃引される（§24.9の「旧位置から新位置への掃引」）。
- `mIsDuringRecovery` が真の間は衝突計算を丸ごと飛ばし、位置の変化 = velocity（足場の移動も足さない）。このflagを立てる側は下の「設定の呼び出し側」（[Game code 1.0.0]: GrabCeil と Recovery の組）。

**刻み幅と姿勢の補間**（`SpherePoseInterpolator`）

- 「形の刻み幅」は `CollisionShapeKeeper::updateShape` が決める: 形の組全体の境界球の半径と、各形の値（球は半径、矢印は自分の境界球の半径、円盤は専用の値）の**最小値**。`collide` がさらに35で頭打ちにする。したがって**1刻みは一番小さい形の大きさ以下、かつ35以下**。Marioの3Dの組では **30**（矢印の境界球、上の「Marioの形の寸法」[Game code 1.0.0]）。
- 刻みの割合は `刻み幅 / (|中心の移動| + 終わりの大きさ − 始めの大きさ)`（分母が0以下なら1刻みで終点）。**刻みの数は中心の移動距離（と大きさの増分）だけで決まり、姿勢の回転は数に入らない。**
- 各刻みで、位置は線形、姿勢（quaternion）は **slerp** で補間し、その行列で形の組全体を置いて判定する。姿勢の始点は**前回の `collide` の終わりに保存したMarioの行列**、終点は今のMarioの行列。つまり**このframe中に変わった向き・傾きは、velocityの掃引と同時に少しずつ回しながら判定**される。
- **移動がほぼ0のframeは1刻みで、前の姿勢（始点）と今の姿勢（終点）の2つしか判定しない。** 回転の途中は調べない。
- 形の大きさは刻みごとに「補間中の大きさ / 終わりの大きさ」倍。形の組を差し替えた（`setCollisionShapeKeeper`）frameは、前の組の大きさから新しい組の大きさへ変えながら掃引する。
- `resetPose(quat)` は保存した「前回の姿勢」を指定の向きに置き換える（次の掃引の回転を消す）。`onInvalidate` は前回の位置・大きさ・姿勢を今の値にする（§24.9）。 trigger 3（§17.2）が立ったframeは、衝突計算の前に `onInvalidate` が走るので前回の姿勢ごと置き換わり、そのframeの回転は掃引されない [Game code 1.0.0]。

**当たった後の反復**（`moveCollide`）

```cpp
// PlayerCollider::moveCollide（要約）
interp.start(pos, pos + move, size, sizeEnd, quatPrev, quatNow, step);
if (!findCollidePos(interp)) { pos = interp.end(); return; }      // 何にも当たらない
for (n = 0; ; n++) {
    pos = interp.current(); remain = interp.remainMove();            // 当たった刻みまで進む
    calcResultVec(&fix, ...); pos += fix;                            // 押し出す
    if (interp.rate >= 1) break;                                     // 最後の刻みで当たった: 押して終わり（判定し直さない）
    dir = normalize(fix); d = dot(dir, remain);
    remain -= dir * (d < 0 ? d : min(d, |fix|));                    // 押し出し方向の成分を調整
    if ((dot(velocity, remain) < 0 && !nearZero) || (remain ≈ 0 && dot(dir, prevDir) < 0)) break;
    interp.start(pos - fix, pos + remain, ...); interp.next();       // 押し出す前の位置から「押し出し+残り」を掃引し直す
    if (!findCollidePos(interp)) { pos = interp.end(); break; }
    if (n >= 100) break;
}
```

- 当たった刻みの位置まで進んでから押し出す点は `al::Collider` と同じ。
- **掃引し直しの始点は押し出す前の位置**なので、押し出しの移動そのものも刻みで判定される（`al::Collider` は押し出し後の位置から残りだけを掃引）。
- 残りの移動のうち、押し出し方向へ食い込む成分は全部除き、外向きの成分は押し出した量の分だけ差し引く。
- 終了: 残りがvelocityと逆向き、残りがほぼ0で今回の押し出しが前回と逆向き（2面の間で往復）、最後の刻みで当たった、反復が100回を超えた、のどれか。
- **最後の刻みで当たったときは、押し出した後に判定し直さない。** 押し出した先が別の面にめり込んでいても、そのframeはそのままで、次frameの掃引の開始点で初めて判定される。

**押し出しの合成**（`calcResultVec`）

- 当たったすべての形の押し出しを、**静止した部品と動く部品に分けて**、それぞれ**軸ごとに「負の最小 + 正の最大」**で集める（`al::Collider` と同じ方式。同じ向きに押す面が何枚あっても、その軸はいちばん大きい1枚分）。
- 動く部品: 押し出しと部品の押し返し（`movingReaction`）が逆向きなら、押し出しをその分減らす（0未満にしない）。そうでなければ押し返しも同じ軸ごとの最大・最小に加える。
- 最終の押し出しは両方をまとめた「負の最小 + 正の最大」。ただし静止した部品が押した軸・向き（6方向の印）では静止した部品の分だけを使う。印の立て方 [Game code 1.0.0]（無名 `0x4338f0`）: 静止した部品の当たりごとに、その押し出しベクトルを長さで割り、**世界のx・y・zの各成分のうち大きさが長さの5%以上のもの**について、符号ごとに印（+x / −x / +y / −y / +z / −z）を立てる。押し出しが0のときは代わりの向き（矢印は地面の平均法線）で同じことをする。つまり印は「静止した部品が押した向きの、主な軸と符号」で、ほぼ水平な壁に押されたら水平の2軸、床に押されたら主に +y が立つ。
  元ソース: [LunaKit Ghidra 1.0.0（`0x4338f0`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L42217-L42297) / [LunaKit Ghidra 1.0.0（呼び出し元 `calcResultVecArrow`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L4293-L4557)

- 同じ掃引の中の2回目以降の押し出しは、軸ごとに前回の値で上限がかかる（前回と同じ向きに押すとき、前回の静止部品の押し出しから掃引し直しの1刻み分を引いた値まで）[Game code推定]。高速移動用の衝突エリア（`mIsInFastMoveCollisionArea`）の中では、この持ち越し値の一部の軸を0にする（条件は上の印による。効果は [Game code推定]、§20.9「設定の呼び出し側」）。

**形ごとの押し出し**（`calcResultVecArrow` / `Sphere` / `Disk`）

| 形 | 床に当たったとき | 壁に当たったとき | 天井に当たったとき |
|---|---|---|---|
| 矢印 | 押す。向きは**地面の平均法線**（下記）、量 =（当たりの深さ − 矢印ごとの余裕）×（矢印の向きと平均法線のなす角のcos）。地面として記録 | 無視 | 無視 |
| 球 | `mIsValidGroundSupport` が偽なら無視。「地面を無視」の球も無視。矢印を持つ組（Marioはこれ）では: 接地支持の球で、当たり点が球の中心から水平に支持半径以内（または矢印の地面より一定以上高くない）なら面法線方向に押して地面として記録。それ以外は、矢印の地面から2.5以内の高さなら無視、それより高ければ「当たり点 → 中心」の向きの**水平成分だけ**押す（地面にも壁にも記録しない） | 壁の縁チェック（下記）で無視されうる。どれかの球が壁の面に当たっていれば面法線方向、そうでなければ辺・角の当たりは「当たり点 → 中心」の向きの**水平成分**で押す | 「天井を無視」の球は無視。どれかの球が天井の面に当たっていれば面法線方向、そうでなければ辺・角の向き |
| 円盤 | 球と同じく `mIsValidGroundSupport` が偽なら無視、「地面を無視」も無視。矢印を持つ組では: 接地支持の円盤だけが、矢印が床を見つけていないときに限り、支持半径以内（または面の当たり）なら面法線方向に押す | 縁チェックで無視されうる。どの円盤も壁の面に当たっていないとき: 接地中（矢印が床）の接地支持の円盤なら、Marioの位置からある高さ（組ごとの値。KaronWingは35、Marioの2Dの組は0（[Game code 1.0.0]、上の「Marioの形の寸法」））より高くない辺・角の当たりは無視。それ以外は面法線の**水平成分**で押す | 常に面法線方向 |

- **上向きの押し出しを作るのは、足の矢印（平均法線の向き）と接地支持の球・円盤だけ。** 壁の辺・角の押し出しと、体の球が床の縁に当たったときの押し出しは水平成分だけ。
- 床・壁・天井の分類は、三角形の面法線 n と重力方向 g（下向き）の内積 `c = n·g` と、PlayerColliderの分類角 θ で決まる: **床 = `c < 0` かつ `|c| ≥ cos θ`、壁 = `|c| < cos θ`、天井 = それ以外**。θ=70°なら §2.7 の `al::calcPolygonType` と同じ境界。θはメンバー（decomp未命名）で、KaronWingのcaptureは60°に設定する。Marioの値は **70°**（`PlayerCollider` のctorの既定値、`PlayerColliderHakoniwa::init` は変えない。[Game code 1.0.0]、§2.7）。

**接触面の記録**

- 地面・壁・天井それぞれ、**当たりの深さが最大の1枚**を記録する（`isCollidedGround` 等はこれが0以上か）。種類ごとに、**同じ部品（CollisionParts）からは最も深い当たり1つ**を一覧に残す。
- 地面の位置と法線（`getCollidedGroundPos` / `getCollidedGroundNormal`）: 足の矢印などが入れる最大3つの枠の床の当たりから求める。法線は**向きが違う法線だけ**（ほぼ同じ向き = 0.01以内は1回だけ）を足して正規化した平均、位置は条件を満たす枠の当たり位置の平均。枠に何も無ければ、記録した地面（最も深い1枚）の面法線と当たり位置。
- **そのframeの掃引で何かに当たったのに地面が無ければ、地面の法線・位置は0ベクトルになる。** 何にも当たらなかったframeは前の値が残る。

**その他の設定**

- `onCutCollideAffectDir(dir)`: dirが0でない間、位置の変化からdir方向の成分を除き、代わりにvelocityのdir成分を入れる。**dir方向の移動は衝突・足場に関係なくvelocityどおり**になる（その向きの押し出しが効かない）。FixReactionは制限前の値。`offCutCollideAffectDir` で0に戻す。呼び出し側は下の「設定の呼び出し側」（[Game code 1.0.0]）。
- `setWallBorderCheckType{None, NoFace, All}`: 球・円盤の**壁**の当たりについて、`All` なら全部、`NoFace` なら辺・角の当たりだけ `rs::calcExistCollisionBorder(当たり位置, 面法線)` を調べ、真なら**その壁の当たりを無視する（押し出さず、記録もしない）**。`None` は調べない。床・天井・矢印には効かない。`calcExistCollisionBorder` の中身とどのstateが設定するかは下の「設定の呼び出し側」（[Game code 1.0.0]）。
- `validateCorrectMovePartsCheck` は判定本体 `CollisionMultiShape::check`（decomp未実装。部品ごと・KCL prismごとのcallbackを持つ）の印を1つ下ろすだけである。印の意味と、`CollisionParts::checkStrikeSphereForPlayer` を使わないこと（差異）は、下の「設定の呼び出し側」にある [Game code 1.0.0]。
- 押しつぶし: 反対向きの押し出しが打ち消し合った量（挟まれ量）を重力方向と水平に分け、collision code が Press の面に挟まれているかを記録する（`rs::getPressCollisionNormal` 等が読む）。最終的に押しつぶしとするのは、その面の押し返しがMarioの方を向いているときだけ。Pressの面に挟まれたとき、形の組の中心から35上の点と押す面の当たり位置との（面に沿った）距離 d が50未満なら、その向きへ `(50 − d)` ずらした所から面の法線の逆向きに長さ200の矢印を調べ、何にも当たらなければ押し出しに `(50 − d) × 0.05` 分だけ横向きの移動を足し、押しつぶし扱いを取り消す [Game code 1.0.0]。押す面の端から外へ逃がす処理と読める [Game code推定]。

**設定の呼び出し側** [Game code 1.0.0]（`PlayerColliderHakoniwa::changeCollision*` / `updateCollider`、`rs::calcExistCollisionBorder`、`CollisionMultiShape::check` / `callbackFromParts`）

| 組 | 壁の縁チェック | 向きの制限（`onCutCollideAffectDir`） | `mIsDuringRecovery` |
|---|---|---|---|
| Normal・Mini・Swim・2D・Hack | `NoFace` | なし | 下ろす |
| WallGrab（崖つかまり） | `All` | 崖の正面方向 | 下ろす |
| GrabCeil | `All` | つかまりの正面方向 | **立てる** |
| PoleClimb | `All` | Poleの正面方向 | 下ろす |
| Abyss | `NoFace` | **重力方向** | 下ろす |
| Recovery | `NoFace` | なし | **立てる** |

- **縁の判定** `rs::calcExistCollisionBorder(当たり位置, 面法線)`: 当たり位置の「法線の逆へ1」から「法線へ1」まで長さ2の線を調べ、**法線がほぼ逆向き（0.01以内）の面**に当たれば真。つまり**当たった面のすぐ裏（約1以内）に逆向きの面がある所**＝厚さのほとんど無い両面の壁・板。通常の組（`NoFace`）では、そういう壁の**辺・角**への球の当たりを無視し、崖つかまり・ceiling・Poleの組（`All`）では面の当たりも無視する（DSWCとの関係は §20.5）。
- **向きの制限**: 崖つかまり・ceiling・Poleでは正面方向、Abyssでは重力方向の移動が衝突に関係なくvelocityどおりになる。
- **`mIsDuringRecovery`**: GrabCeil と Recovery の組で立ち、他の組への切り替えと `prepareCollisionEndRecovery` で下りる。立っている間は位置の変化 = velocity（上）。
- **高速移動用の衝突エリア**: 毎frame、Marioの位置が `FastMoveCollisionArea` という名前のエリアの中かで決まる。中にいる間は、上の持ち越し値のうち「静止した部品が押した軸」（上の「押し出しの合成」の印、[Game code 1.0.0]）を0にする。この効果の解釈は [Game code推定]。
- **判定本体**: `CollisionMultiShape::check` は形の組を姿勢の行列で置き、部品ごと・KCLのprismごとに自前のcallbackで判定する。`CollisionParts::checkStrikeSphereForPlayer` は**使わない**（§17冒頭・§20.7の「Player版を使う」推定とは差異）。動く部品は、部品の前frame→今frameの動きをMarioから見た相対の動きとして刻み（`0.99 × 組の半径`、上限35）で掃引して当たりを集める。`validateCorrectMovePartsCheck` が下ろす印は「最初に当たった刻みで打ち切る」かどうかで、Marioは init でこれを呼ぶので**動く部品の動きを最後の刻みまで全部調べる**。
- 姿勢として渡す行列は、actorの仮想関数の同じ位置（KaronWingの `getBaseMtx` と同じ）から取るので actor の base 行列と考えられる [Game code推定]。

  **判定本体の中身** [Game code 1.0.0]（`CollisionMultiShape::callbackFromParts` / `callbackFromServer`、無名 `0x3f78a8`）

  - 部品ごとに、形（矢印・球・円盤）ごとに、部品の境界球と形の大きさで遠いものを外す。止まっている部品は今の位置で1回、動いている部品は相対の動きを刻みで掃引しながら、形の近くのKCL prismを探す（無名 `0x3f78a8`: 矢印は線、円盤は円盤、球は「半径 × 部品のscale」の球でprismを集める）。
  - prismごとの当たりは KCL の関数をそのまま使う: 矢印 = `KCHitArrow`、球 = `KCHitSphereForPlayer`、円盤 = `KCHitDisk`。`CollisionParts::checkStrikeSphereForPlayer` は通らない（KCLの段の `ForPlayer` 版は使う。中身は汎用版と同じ、§20.7 の追記）。
  - **動いている部品だけの背面除外**: 「部品に対する形の相対の動き + Marioの残りの移動」が0でなく、三角形の面法線とその向きの内積が正（面の裏から表へ抜ける向き）なら、その三角形を無視する。掃引の最後の刻みではこの除外をしない。止まっている部品には除外が無い。つまり §20.7 の「Player版は背面除外をしない」は `CollisionParts` の関数の話で、Marioは自前の判定で同じ種類の除外を（動く部品にだけ）行う。
  - **動いている部品の当たりは、前の位置と今の位置の両方で調べ、部品が離れた分だけ押し出しを減らす**。途中の位置での当たりには、そこから今の位置までの部品の移動量のうち**面法線の成分** `react` が付く。押し出しの向き `d` と逆向きなら押し出し量は `max(0, |押し出し| + d·react)` になる。**0になっても「当たった」ことには変わりがない**ので、その刻みの浅い足の当たりの法線が枠に残り、横の移動は消えずに残りの掃引へ進む。
    - [実行log 1.3.0] Lost Kingdomの木の葉（`BendLeafTree`、§30.1.4）で確認。木の上のJump直後に、速度の分より **25.0 u** 高く上がるframeがある。25は定数ではなく、葉の面と幹の上面の法線を平均した向き（`calcGroundArrowAverage`）へ、前足の深さ約53.1 − 余裕20 = 約33.1 を射影して押された量。上の処理と「葉の行列は1 frame遅れ（前 = F−2、今 = F−1 の角度）」を入れた計算は、風のseed 3通りを含む4つの走りの8 frameすべてで実測との差が0.001 u以下だった。動く部品の処理だけを省くと、25 u上がるframeで約13.7 u、ほかの7 frameでは0.03 u以下ずれる。Marioの姿勢の傾き（直前のRunで幹の法線へ15%傾く）を省いて直立で計算すると、同じ8 frameで約0.6〜27 uずれる。
  - **足の矢印の浅い当たりは押し出さない**: 矢印が当たった点より先の長さ（めり込み）が矢印ごとの余裕（Marioは20）より小さい当たりは、押し出し用ではなく「支え」の結果として別に登録される。押し出し（`calcResultVecArrow`）には入らないが、地面の平均（`calcGroundArrowAverage` の各矢印の枠。無名 `0x433d98`）には押し出し用と同じく入り、矢印ごとに**床として分類された最も深い当たり**が枠に残る。

  元ソース: [LunaKit Ghidra 1.0.0（`callbackFromParts`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L13954-L14188) / [LunaKit Ghidra 1.0.0（`callbackFromServer`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L14189-L14521) / [LunaKit Ghidra 1.0.0（prismの探索 `0x3f78a8`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L1309-L1375) / [LunaKit Ghidra 1.0.0（矢印の枠 `0x433d98`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L42298-L42403)

元ソース: [bulk `changeCollision*`・`prepareCollisionEnd*`（L44091–44375）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L44091-L44375) / [`PlayerColliderHakoniwa::updateCollider`（L43936–43980）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L43936-L43980) / [`rs::calcExistCollisionBorder`（L104747–104795）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L104747-L104795) / [`CollisionMultiShape::check`・`callbackFromParts`（L13890–14188）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L13890-L14188) / [`PlayerColliderHakoniwa::init`（L43680–43847）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L43680-L43847) / [re100_all.c `PlayerCollider::collide`（flagの読み方）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L3004-L3270)

**`al::Collider`（§20.8）との違い**

| | `al::Collider` | `PlayerCollider`（Mario） |
|---|---|---|
| 当たり判定 | 球1つ | 矢印・球・円盤の組を姿勢で回して置く |
| 刻み幅 | `min(0.9 × 半径, 35)` | `min(一番小さい形の刻み幅, 35)`（前処理は0.99倍） |
| 姿勢 | なし | 前回→今の姿勢をslerp。回転は刻みの数に入らない |
| 掃引し直し | 押し出し後の位置から残りを | 押し出す前の位置から「押し出し + 残り」を |
| 合成 | 軸ごとに正の最大 + 負の最小 | 同じ方式を静止・動く部品に分けて行い、静止部品が押した向きは静止部品を優先。2回目以降は前回の値で上限 |
| 床の押し出し | 面法線 | 矢印は地面の平均法線の向き。体の球が床の縁に当たると水平にだけ押す |
| 壁の辺・角 | 当たり点 → 中心 | その水平成分（円盤は面法線の水平成分）。縁チェックで無視されることがある |
| 分類角 | 70°固定 | メンバー（Marioは70°、ctor既定値 [Game code 1.0.0]） |
| 接触なし | −99999 | −100000 |

元ソース: [PlayerCollider::collide（1.0.0 decompile）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L3004-L3270) / [moveCollide・findCollidePos](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L3304-L3561) / [calcResultVec（分類・合成・挟まれ量）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L3563-L4140) / [calcGroundArrowAverage（地面の平均）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L4142-L4291) / [calcResultVecArrow](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L4293-L4557) / [calcResultVecSphere](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L4559-L5035) / [calcResultVecDisk](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L5037-L5484) / [collectHitInfoArray・壁の縁モード・validateCorrectMovePartsCheck](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L5486-L5721) / [onCutCollideAffectDir・clear・resetPose](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L2889-L3002) / [master CollisionShapeKeeper.cpp L74–L111（形の刻み幅）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/CollisionShapeKeeper.cpp#L74-L111) / [master KCollisionServer.cpp L66–L128（SpherePoseInterpolator）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Collision/KCollisionServer.cpp#L66-L128) / [master KaronWingStateHack.cpp L44–L111（PlayerColliderの使用例）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Enemy/KaronWingStateHack.cpp#L44-L111)

### 20.10 Tree zip（pole属性の面からのzip）

[Discord研究]（Bela 2026-09-20 `1551154613531578389` `1551339789121487000`、relaxmas 2026-09-20 `1551204745203548272` `1551317923203776523` `1551377116342263910` `1551377786021617716`、Intral 2026-11-23 `1574567734744711299`）: Lost・Metroなどで、木から遠くへzipする現象。Lostは易しく、Sandは難しいが意図して出せる。仕組みは誰も分かっていない。Belaが見た2つのclipはどちらも木に乗る前にbonkしていた（偶然かもしれない）。木以外の登れる物（Lostの柱、Metroの街灯）でも起きるかもしれない、という推測がある。Wiki <https://smo.wiki/Tree_zipping> がある（未確認）。

[romfs 1.3.0] + [Game code推定]（symbol名）

- 登れる木・街灯は、actorの種類ではなく**collisionの属性**で決まる。Lostの木（`ClashWorldHomeTree000`、class `BendLeafTree`）の幹 `Stem.kcl` も、Metroの街灯（`CityWorldHomeStreetlight001`、`FixMapParts`）も、属性が `FloorCode: Pole`・`WallCode: Wall`。同じ三角形がPoleでもあり壁でもある。Sandのヤシ（`SandWorldHomeTreePalm000`）も `BendLeafTree`。
- Pole登りの開始判定には、地面・**壁**・天井それぞれでPoleの面に触れたかを見る関数がある（`rs::isCollisionCodePoleClimbGround` / `...Wall` / `...Ceiling` / `...Any`）。登り始めは `PlayerStatePoleClimb::setup` に**当たったcollision部品と位置**を渡す。したがって、幹に壁として当たること（bonkを含む）がPole登りの開始につながる経路はある。Belaの「bonkしてから」の観測と整合しうる。
- Pole登りの吸い付き距離はPlayerConstの既定値で `PoleClimbCatchRange` 50（Min 10、Max 100）[Game code 1.0.0]（コード上の既定値。romfs `PlayerConst` の実値とは別）。
[Game code 1.0.0]（`PlayerJudgePoleClimb::update`・`rs::findPoleClimbStartPos`・`PlayerStatePoleClimb::setup`）

- 判定: 物を持っていない・外力が無い状態で、地面・壁・天井のどれかで **Pole属性の面に当たった** frameに調べる（壁 → 天井 → 地面の順。壁・天井の場合、接地していればその地面もPoleでないと不可）。向きは通常Facing（特定のtriggerのときはstickを深く倒した向き）で、**Facingが当たった面へ向いている**こと、かつ**velocityが面へ向かっている**こと（snapの外力があれば不要）。当たった部品・位置・法線と `PoleClimbCatchRange` 50・`CatchRangeMax` 100・`PoleClimbUpMargine` 40 を `findPoleClimbStartPos` へ渡し、見つかれば開始する。壁として幹に当たる（bonk）だけで判定に入るので、Belaの「bonkしてから」と矛盾しない（上の「経路はある」は [Game code 1.0.0] で確認）。
- 開始位置の探索（`findPoleClimbStartPos`）[Game code 1.0.0]: 壁として当たったときは、当たり位置から重力方向の上下に `CatchRange/2 + 1` の線で同じ面を探して幹の上下方向を決める。後半は面の外25から内へ長さ50の線を、幹の上下 ±40 で引いて基準点を決める。幹を横切って両側の面を探し、その中点を取るのは無名の関数 `0x560f18`（3116 B）の球の掃引である（下の「探索の後半」「幹の中心の計算」）。RE裏付け: 差異（面の内側へ `CatchRange` だけ入った所から幹を横切る線を引くという以前の読みは不正確）。`setup` はその結果をsnapの目標として渡すだけ。

- [推定] zipは、ここで見つかった「Poleの位置」へMarioがsnapされることで起きると考えられる。木の幹の形（太さ・継ぎ目）によって探索の線が離れた面に当たれば、遠くへ移る。未検証。snapは `resetPosition` による1frameのteleportで、途中の壁は衝突で調べられない [Game code 1.0.0]（下の「幹の中心の計算」）。

元ソース: [bulk `PlayerJudgePoleClimb::update`（L60401–60626）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L60401-L60626) / [`rs::findPoleClimbStartPos`（L105694–105899）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L105694-L105899) / [`PlayerStatePoleClimb::setup`（L74194–74212）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L74194-L74212)

Poleに登れると判定された後の移動先 [Game code 1.0.0]（`findPoleClimbStartPos` の後半・無名 `0x560f18`・`PlayerStatePoleClimb::appear`・`PlayerActionCollisionSnap::start`。zipの実例との対応は [推定]）:

  **探索の後半**（`findPoleClimbStartPos`、壁として当たったとき）: 幹の上下方向 `a` を決めた後、当たり位置から面の外 `CatchRange/2`（25）の所を、`a` の方向に ±`PoleClimbUpMargine`（40）ずらした2点から、面へ向かって長さ `CatchRange`（50）の線を引く。上の線が面に当たればそのまま、当たらず下の線が当たれば下の当たり位置を基準点 `P` にする。どちらも当たらなければ登れない。

  **幹の中心の計算**（無名 `0x560f18`）: `n` = 当たった面の法線、`c = a × n`（面に沿って幹を横切る向き）。

  ```text
  P0 = P − (CatchRange/4)·n                 // 面の12.5内側
  掃引A: 半径 CatchRange/8（6.25）の球を P0 + 100·c から −c 向きに 250 動かす（100 = CatchRangeMax）
  掃引B: 同じ球を P0 − 100·c から +c 向きに 250 動かす
  各掃引で、Pole属性で、法線と n のなす角が約95°以内の三角形のうち、
      A は法線が最も +c を向く面、B は最も −c を向く面を選ぶ（部品は問わない）
  選んだ面ごとに: 法線が幹の向き a から10°以内（上下の蓋の面）なら、その近くから c 向きの線で側面を探し直す
      off = (P を通る c 向きの直線と、その面の平面との交点) − P の c 成分、長さを 250 で打ち切り
  両側とも見つかった: 目標位置 = P + (offA + offB)/2（幹の向きの成分を除く）
                      幹の向き = 2面から作った向きの平均、幅 = |offA| + |offB|
  片側だけ:            目標位置 = P + off ∓ 12.5·c
  どちらも無し:        登れない
  ```

  - `updatePoleDepth` は幅を `[CatchRangeMin 10, CatchRangeMax 100]` に収め、それと `CatchRange` 50 との比で腕の関節の角度（`JointAngleMin/Max`・`JointRangeMin/Max`）を補間するだけで、**位置には効かない**。
  - `setup` が目標位置・正面（−n）・幹の向きを snap に渡し、Pole登りの `appear` が `PlayerActionCollisionSnap::start` を呼ぶ。`start` は**Marioの位置を目標位置へ `resetPosition` で直接置き**、`rs::resetCollision`（`onInvalidate`）で衝突の前回位置も置き換え、姿勢を一気に（割合1.0）幹へ合わせ、velocityを0にする。したがって**目標位置への移動は1 frameのteleportで、途中の壁は衝突で調べられない**。
  - zipとの対応 [推定]: 目標位置は当たり位置から幹を横切る向きに最大250までずれうる。(1) 掃引は250の長さで部品を問わずPole属性の面を拾うので、近くの別のPoleの面（別の木・枝・同じ幹の離れた面）を選ぶと中心が大きくずれる、(2) 選んだ面の平面が横切る線とほぼ平行だと交点が遠くなり250で打ち切られる、のどちらでも遠くへ置かれる。Belaの「bonkしてから」は、幹に壁として当たる（判定の入口）ことと整合する。どの木でどちらが起きるかは未検証。

  元ソース: [LunaKit Ghidra 1.0.0（`findPoleClimbStartPos`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L105694-L105899) / [LunaKit Ghidra 1.0.0（幹の中心の計算 `0x560f18`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L29364-L29790) / [LunaKit Ghidra 1.0.0（`PlayerStatePoleClimb::appear`・`setup`・`updatePoleDepth`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L73958-L74273) / [LunaKit Ghidra 1.0.0（`PlayerActionCollisionSnap::setup`・`start`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L27683-L27826)

元ソース: [master PlayerConst.cpp L342–L344](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L342-L344) / Discord（上記id）

### 20.11 Moon Clip / Triple Moon Clip

[Wiki] 未取得のPower Moonに触れる瞬間にClassic Skew（§17.2）を作る。壁や天井側へずれた足元を基準に取得演出でMarioが直立し、hit sensorが足元の上に並び直すため、通常は入れない位置に体が出る。取得済みのMoonでは同じ演出を使えない。復帰後は壁の奥へ進む。天井抜けではCap Bounceで上に残る場合もある。

| 型 | 足元を抜けたい側へ向ける方法 | Cap Throw（CT）を合わせる目印 |
|---|---|---|
| Backflip | 壁に背を向けて静止し、ZL＋Jump。回転で足が壁側を向く時点を使う | [Wiki] 出現させるMoonなら取得判定が有効になる瞬間にCTによるずれが出るよう、跳び始めを調整する |
| Triple Moon Clip | Triple Jump（§4.4〜4.5）の前転を使う。踏切位置で壁との距離、A/Bのholdで接触高度を調整する | [RTA手順] Moonに触れる1f前にCT入力。壁に近すぎると先に壁に当たり、遠すぎると足が届かない。1fは紹介された手順の入力目安で、全地点共通の受付幅は[未RE]。STASでは、CTがなければMoonに触れるframeの**3f前**に振る（下の [実行log 1.3.0]） |

[Game code 1.0.0] RE裏付け: 一致（空中CTの位置補正と取得時の速度リセット）。非接地でCT開始時のroot jointの傾きが60°以上なら、rootを動かさずに姿勢を変えたときの足元の変位を D として、SpinAirのstep 0で0.9D、step 1で0.8Dが残る（§17.2）。壁抜けに効くのはこのうち壁の奥向きの成分。CTを1fずらすと、取得までに戻す量に加え、回転中の姿勢から決まるD自体も変わる。通常のMoon取得で `startDemoShineGet` から入る `startPlayerPuppet` は速度をゼロにする。取得判定がどのstepの座標を使うか、直立後にどちら側へ押し出されるかは[未RE]。

**取得演出で直立する位置** [Game code 1.0.0] RE裏付け: 一致（通常の3D取得で直立し、衝突判定の基準位置を更新する）。通常の3D Moonは `Shine::receiveMsg` で ShineGet を受け、取得可能な状態なら AckGetShine を返す。取得の応答と、演出で姿勢を決める処理は別に実行される。

非capture時の通常取得では、`StageSceneStateGetShine::exeDemoGetFirst` の最初のstepで、演出用のプレイヤー更新後に重力の逆向きを上、演出用プレイヤーからカメラへの方向を正面の基準にする。`rs::replaceDemoPlayer` に渡す座標は、この時点の `getDemoPlayerTrans`。Moonの中心やCT前の座標に合わせる処理はここにはない。Marioの姿勢、位置の順に反映し、衝突判定があれば `rs::resetCollision` → `PlayerCollider::onInvalidate` で接触情報を消し、現在の位置・姿勢を前回値にする。その後に取得用actorの姿勢と位置を合わせ、GetShineSubを開始する。

[Game code推定] このリセットによって、直立前から直立後までの移動を次の衝突判定で掃引するための履歴は残らない。すでに壁側へずれた位置で直立できる理由の一つになる。取得応答時と直立時の座標が同じか、復帰後の重なりをどちらに解消するかは別途確認が必要。

[yuzu観測・version未確認] [Backflip型の2例目](research/moon-clip-forest-2.csv)と[Triple Moon Clip](research/tmc-forest.csv)では、SpinCapの翌行からそれぞれF5523〜5730、F8372〜8579の208fにわたりXYZが一定だった。固定開始から次の行で向きは90.0°→270.1°、301.3°→242.3°と変化した。位置の固定と向きの変化を別々に観測できる。ログの向きだけでは直立したframeやroot jointの傾きは分からない。

元ソース: [Moonの取得応答](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_mapobj.c#L6447-L6506) / [通常取得の直立処理](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_scene.c#L38953-L39013) / [演出用座標の取得と姿勢の反映](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L111443-L111535) / [衝突判定のリセット](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L107619-L107631) / [前回位置の更新](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L2772-L2828)

[yuzu観測・version未確認] 森の国の[Backflip型の記録](research/moon-clip-forest.csv)では、F5082→5084の2fで位置が約 (−50.91, +160.73, −51.20) u 変化し、速度がゼロになった。直前の上昇速度18から通常の減速だけなら2fの上昇は17＋16＝33u。差の約128uは通常の上昇だけでは説明できない。F5083は欠測で、差には衝突や演出開始の補正も含み得る。Dや壁への侵入量はこの差から直接求められない。

[実行log 1.3.0] 森の国のBackflip型2例とTriple Moon Clipの1例では、本体位置が大きく変化した次の更新に、本体XYZを保ったままFootからHeadへの軸が鉛直に戻った。3例とも位置が変化した行から208fにわたり本体XYZが一定だった。Triple Moon ClipではF8370→8371に本体がX方向へ+80.11u動き、センサー軸が鉛直から89.12°傾いた。F8371→8372の直立時はHead中心がX方向へ+109.98u移動した。これはセンサー中心の移動量で、壁への侵入量は未計測。

[実行log 1.3.0] ForestWorldWaterExStageのTriple Moon Clipも、上のForestWorldHomeStageと同じく本体のJump step 32の次にSpinCap step 0へ移った。このときのvYはそれぞれ−6と−20。次の更新でFoot→Head軸は両例とも鉛直から約89.12°傾き、本体のYはそれぞれ+86.41uと+86.46u動いた。今回は主に−Z方向へ移動し、208fの座標固定後、最初の2更新でXは元に戻り、Zの変位は残った。両例で一致したstepが必須かは未確認。

[実行log 1.3.0] **CTの猶予**: ForestWorldWaterExStageで踏切の位置、Aのhold、空中で引き始めるframeを変え、前後1fも試した12条件では、CTがMoonの取得に間に合う入力はどれも1fだけだった（CTがなければMoonに触れるframeの3f前）。1f早いと取得されずに体が戻り、約30f後に普通に取得する。1f遅いとCTが出る前に普通に取得する。

[実行log 1.3.0] **位置の条件**: CTで本体が壁側へ大きく動くのは踏切から31〜33f目（約82〜89u）で、34f目で51u、35f目で23uに減る。この回転の時期とMoonに最初に触れるframeが重なる位置から跳ぶ必要があり、この軌道で抜けた踏切は連続する3f分だった。空中で引き始めるframeで位置を細かく変えると、32〜33f目に取得した条件では、演出中のZが621.8以下（壁の手前で止まる位置は667.4）で抜け、626.4では抜けなかった。演出後にスティックを壁の奥へ入れないと、いったん壁側に出ても落下中に手前へ押し戻される場合がある。ほかの場所での猶予と、holdごとに踏切を合わせ切った場合は未計測。

[実行log 1.3.0] **引いてからCTまで**: 壁へ向かうTriple Jumpの空中でスティックを後ろへ引き、2f以上たってからCTすると壁側へ約80〜96u動く（踏切から31〜33f目）。1f以内だと逆の手前へ約70〜78u動き、Moonを取っても抜けない。37〜38f目は例外で、引かないCTが壁側へ動く。

[実行log 1.3.0] **ボタンの長さ**: ForestWorldWaterExStageの奥の足場から助走してFJ → SJ → TJで狙う場合、成立するTJのholdは2f・3f・4fだった。1fと5f以上は、Moonに触れる時期が、体がほとんど傾いていないstep 24〜30や43以降に当たるので、この足場の高さからは踏切の位置に関係なく成立しない。2fは前転の1周目（踏切から32〜33f目）、4fは2周目（40〜41f目）で、CTの変位が壁側へ向く時期とMoonに触れる時期が重なる。3fはその間の38f目に触れる。引いてからCTすると壁側へほとんど動かないが、**引かずに**CTすると約62u動くので、触れる瞬間にちょうど壁へ着く位置（踏切Z 1190〜1209で確認）から跳べば抜ける。FJとSJでずっと前へ入れ続ける場合の総当たりでは、組は2fで14通り（すべてyuzuで抜けた）、4fで21通り（7通りをyuzuで確認）。CTの猶予はどれも1fだが、引き始めの幅は2fで最大3f、4fで最大11fあり、助走と踏切の幅も4fのほうが広い。4fでは、スティックを奥へ入れたまま壁に着くと壁につかまって失敗する。

[実行log 1.3.0] **引く半径**: 空中で後ろへ引くと、1fごとに半径×1.0ずつ減速する。CTの変位は半径でほとんど変わらないので、浅く引けば速度を残したまま向きだけ変えられる。このステージでは半径0.50以下の引きは無視される。Moonは、触れる前にカメラに映っていないと取得できない（約2秒と言われる。下限は未計測）。

[実行log 1.3.0] **踏切位置の合わせ方**: SJの空中で後ろへ引いて前へ戻すと、速度を戻したまま踏切を手前にできる（k f引くと約1.5×k²）。引くのは1〜3fか7f以上で、4〜6fでは次がTJになりにくい。これを使うと、FJとSJのholdの組（各1〜10f、100通り）のうち、TJ 2fで99通り、3fで86通り、4fで100通りが計算上成立し、試した8本はすべて抜けた。止まった状態から助走なしでFJを始めても成立し、足場の端からはTJ 4fが使える（無作為に選んだ8本はすべて抜けた）。このFJはAから1f遅れて跳び、holdも実質1f短い。元の森TASのように速度約16で足場に入る場合も、2段目とTJの長さを同じように選べる。

元ソース: [FJ・SJ・TJの長さの組み合わせ](research/tmc-forest.md#fjsjtjの長さの組み合わせ水中ステージ2026-12-25) / [水中ステージでのCTの猶予](research/tmc-forest.md#水中ステージでのctの猶予2026-12-25)

元ソース: [Backflip型の上昇中と下降中の比較](research/moon-clip-forest.md#130での再走と直立の時期) / [Triple Moon Clipの本体移動と直立](research/tmc-forest.md#130の再走と横方向の移動) / [TMCの2地点比較](research/tmc-forest.md#水中ステージでの再走とtmcの比較)

元ソース: [SMO Wiki「Moon clip」](https://smo.wiki/Moon_clip) / [Triple Moon Clipの入力と場所別の違い](https://goryuyaodyssey.hatenablog.com/entry/2023/05/23/193826) / [LunaKit RE（空中CTの位置補正）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L9809-L9974) / [取得開始](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/24bdcf3/research/re/re-batch2/player-physics/s/exe/startDemoShineGet.s) / [速度リセット](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/24bdcf3/research/re/re-batch2/player-physics/s/exe/startPlayerPuppet.s) / [森の国の観測条件](research/moon-clip-forest.md)

### 20.12 2DSS（capture中のクッパの移動と継ぎ目）

2DSSは、月の国の地下（`MoonWorldBasementStage`）で、captureしたクッパを2Dの土管に入れず、崩れる壁の継ぎ目を足場にして登る技。1段目は、床でFJ、右の岩でSJ、継ぎ目でTJと続けて越える。床からのFJは約870しか上がらず、1段目（高さ7650）に届かない。

**クッパの空中の動き** [Game code 1.0.0]:

```text
横: v = (v + 3.5 × stick) × 0.9            // 最高速 31.5
縦: vy = (vy − g) × 0.975                  // 初速 FJ 60 / SJ 67.5 / TJ 75
g : jumpボタンを押す間（最大6f）は 0。その後 1 → 4 へ増える
```

- **段数**: 着地後14f以内に跳べば次の段になる。横の速さが最高速の8割（25.2）以下だと2段までで、次はFJに戻る。落下（`Fall`）に入るか、空中で攻撃すると0に戻る。
- **先行入力**: jumpボタンは押してから10f有効。着地後は3f経つまで跳べない。早く押しても離陸のframeは変わらないが、早く離すと低くなる。
- **着地中に足場から離れた場合**: 着地の処理（`exeJumpEnd`）の間は `Fall` にならず、段数が残る。継ぎ目から滑り落ちながらTJが出せる理由。
- **空中の攻撃**: パンチか炎が出たframeに、上向き速度が10未満なら10へ上がる（減衰後9.75）。

高さは、離陸から6f以上押してFJ 870、SJ 1019、TJ 1173。離陸前に離したFJは458。

RE裏付け: 一致（TAS「Escape」のFJ・SJ・TJ・空中の攻撃を毎frame比べ、縦の速度の差は0.000。横は9区間でRMS 0.01。重力の増え方 `1.5t − 0.5t³` は `al::easeOut` の命令でも確認した）。

**足場** [romfs、おそらく1.3.0]: 7か所の足場は、崩れる壁の部品 `MoonWorldBasementKeyMoveParts014`〜`021` の上向きの面と高さが一致する（7650、7650、8050、8850、9450、10050、10950）。手前の床と右の岩は、岩を壊すと倒れてくる `MoonBasementPillarBridge`。1段目は014の上端で、壁から20だけ出た段がZ 57850〜59450に付いている。クッパの足は継ぎ目の30〜60下で止まる。

**見えない床の正体** [Game code 1.0.0 + romfs]: 当たり判定データの細長い三角形。ゲームは三角形を3本の辺の向きで表すので、辺がほぼ平行な三角形は本来の範囲の外でも反応し、上向きの面なら離れた所で床として働く。クッパの球（半径225、中心は足元の225上）が触れると、上へ `√(225² − d²) − h` 押し上げられる（d: いちばん遠い辺からの距離、h: 面から中心までの高さ。`h ≥ d` の時だけ）。1段目の三角形は、壁に着くframeの移動先が、止まる位置（X −10850）より4以上奥でないと調べる範囲に入らない。めり込みすぎても外れるので、乗れるかは壁へ向かう速さと着くframeで決まる。

**継ぎ目からのjump** [Game code 1.0.0]: 着地したframeをLとすると、スティックを倒したままで跳べるのは L+4〜L+5 に離陸の処理へ入る場合だけ。横の速さが25.2を超えていればTJ、以下ならFJになる。離陸から19f後までは床に触れても着地にならない（20f後からは着地する）[romfs + 実行log 1.0.0・1.3.0]。TASは滑って加速し、最後のframeで押してTJにしている。

**壁沿いの補正** [Game code 1.0.0]（`PlayerInput::updateWallAlong` / `snapWallAlongInput`）: 壁の面に触れていると、スティックが壁沿いに寄せられる。壁へ向かう入力は、壁との角度が50°以内なら完全に壁沿い、50〜80°は0〜90°へ比例、80〜100°は垂直のまま。離れる向きの入力は境目が25°。強さは触れている間 `w += (1 − w) × 0.1`、離れると約5f後から `w ×= 0.95`。壁に張り付いて奥へ進む時は、50°以内ならどの角度でも速さがほとんど変わらない。

RE裏付け: 一致（この判定と補正を組み込んだモデルで、TASの1〜6段目を通しで再現。モデルが見つけた1段目から最上段までの操作は、1.3.0のゲームでもそのまま登れた。別に流した1段目の7条件も、跳べたかどうかが一致。記録の座標から1fずつ計算すると、1859f中1855fが一致する）。

**1段目** [実行log 1.3.0]: 壁に着いた位置がZ 57756〜57864、足の高さ7541以上で継ぎ目に乗れた。Z 57874より奥で着いた例は落ちた。Z 57827付近で跳ぶと上昇がすぐ止まるので、奥（+Z）へ滑ってから離れる。原因は見えない天井で、部品017の下面（高さ8050）の角にある細長い三角形が、見えない床と同じ理由で広く反応する [Game code 1.0.0 + romfs]。TASはZ 57986から離れる。継ぎ目のjumpボタンは、TASの操作に対して9f前から押しても跳べた（FJを含む）。スティックは、SJの離陸から295°（270°が−X、360°が+Z）に倒し続け、壁に着いてから奥へ倒す形でも跳べる。

**版の差** [実行log]: 同じTASを1.0.0と1.3.0で流し、比べられた2548frameで位置の差は0だった。

**1段目の後**: 空中でパンチ（Y）を出して高さを保たないと2段目に届かない [ユーザー記述]。人間の22本の記録では、パンチが効いて上向き速度が9.75になったのは離陸の52〜54f後 [実行log 1.3.0]。効く時刻は押した時刻で決まり、49〜50f後の操作でも登れた。

**2段目以降** [計算 + 実行log 1.3.0]: パンチは1段目からの跳びの1回だけで、最上段（高さ11350）まで登れる。継ぎ目の足場は正面の壁だけでなく横の壁にもあり、4・6段目を横（Z 60575）で踏んでも着地と離陸ができた。6→7段目は上昇中に高さ10850と10950の見えない床へ続けて触れると、2fで約220上がる（TAS）。操作の表は[2DSSの調査](research/dss2.md)。4・6段目を正面で踏む人間のルートも、同じくパンチ1回でゲームで確認した。計算では人間のルートのほうが6→7段目が緩い。

**jumpボタンの長さ** [計算]: 離陸後6fの長押しで最高の高さになり、それ以上は変わらない。7段目までの跳びはこの長押しが要る。

元ソース: [2DSSの調査（式・猶予・TASの再生手順）](research/dss2.md) / [LunaKit RE（Koopaのジャンプ・空中・着地、1.0.0）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_boss.c#L81600-L81900) / [空中の計算](tools/dss2/koopa.py)

## 21. Upwarp

Marioの押し戻し本体と地形側の衝突処理の解析状況は、§20の冒頭を参照。

**上向きの押し出しの出どころ** [Game code 1.0.0]（§20.9）:
- 上向き（床の向き）の押し出しを作るのは、**足の矢印**と接地支持の球・円盤だけ。壁の辺・角の押し出しは水平成分だけなので、ledgeの角に当たっても壁としては上へ押されない。体の球が床の縁に当たったときも水平成分だけ（矢印の地面から2.5以内の高さの縁は無視）。
- 足の矢印の押し上げ = 向きは地面の平均法線、量 =（当たりの深さ − 矢印ごとの余裕）×（矢印の向きと平均法線のなす角のcos）。矢印は始点がMarioの位置より上にあり下へ伸びるので、ledgeの上面が矢印の範囲に入ると、その深さだけ持ち上げる。

[Game code 1.0.0] Marioの足元には中心から30u離れた位置に120°間隔で3本の矢印があり、足元の40u上から下向きに長さ60uだけ伸びる（§20.9）。どの矢印がledgeにかかるかで向きによる上限の違いが生じる。§21.0の式で§21.1の表を再現できる。§21.2の大きな下向き速度での値の説明は [推定]。

### 21.0 Upwarpの式（1.0.0 code）

[Game code 1.0.0]（形の寸法、§20.9）+ [Game code推定]（式の導き方）

Dive中の形の組は Normal（体の球 r55・中心65、足の矢印は中心から30、足元の40上から60下へ、余裕20、§20.9）。矢印の押し上げ量は「当たりの深さ − 余裕20」で、ledgeの上面が足元より `h` 高ければ押し上げは `h`（矢印の始点の40が上限）。

速さ `s` でFacingの方向へ進み、Facingがledgeの壁の法線から角度 φ ずれているとき、

```text
前のframeの終わりに体の球がledgeの縁にまだ当たっていない:  d0 ≥ √(55² − (65 − h)²)
このframeで前の矢印（Facing方向に30先）が壁の面を越える:      d0 ≤ (s + 30)·cos φ
⇒ 最大upwarp  h(φ) = min( 65 − √(55² − ((s + 30)·cos φ)²) − vY, 40 )
```

（`d0` = 前のframeの終わりのMarioの中心と壁の面の距離、`vY` = そのframeの上向きの速さ。この式は `(s + 30)·cos φ ≤ 55` の範囲）

`s = 20`（Dive）でMovement Dataの表（§21.1）の**全20個の値を小数3桁まで再現する**:

| φ | 式 vY=0 | 表 vY=0 | 式 vY=2 | 表 vY=2 |
|---:|---:|---:|---:|---:|
| 0° | 40（42.09で頭打ち） | 40 | 40 | 40 |
| 5° | 40（41.68） | 40 | 39.676 | 39.676 |
| 10° | 40（40.50） | 40 | 38.497 | 38.497 |
| 15° | 38.685 | 38.685 | 36.685 | 36.685 |
| 20° | 36.409 | 36.409 | 34.409 | 34.409 |
| 25° | 33.831 | 33.831 | 31.831 | 31.831 |
| 30° | 31.088 | 31.088 | 29.088 | 29.088 |
| 35° | 28.292 | 28.292 | 26.292 | 26.292 |
| 40° | 25.529 | 25.529 | 23.529 | 23.529 |
| 45° | 22.869 | 22.869 | 20.869 | 20.869 |

- 角度による減少は、**体の球が縁に先に当たる前に、Facing方向へ30先の矢印がどこまで深く壁を越えられるか**で決まる。速いほど（`s` が大きいほど）大きいupwarpが残る。
- Roll中は組が Mini（体の中心55、§20.9）なので、同じ考え方なら `55 − √(55² − ((s+30)·cos φ)²)` になる [推定、未検証]。
- §21.2 の「40を超えるupwarp（−28で43.58など）」: 縦の速さが大きいと1 frameの移動が刻み幅30を超え、掃引が2刻み以上に分かれる。押し出し後に残りを掃引し直す（§20.9）ので、矢印の押し上げが1 frameに2回入りうる [推定、未計算]。

元ソース: [bulk `PlayerColliderHakoniwa::init`・矢印の補助関数（L43680–43898）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L43680-L43898) / [re100_all.c `calcResultVecArrow`（押し上げ量）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L4293-L4557) / [re100_all.c `moveCollide`（掃引し直し）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L3304-L3561)

RE裏付け: 一致（Movement Data `Upwarp` 表の全値、0°で40、注記「vY + listed upwarp」）。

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

「|vY| > horizontalだと特殊big upwarpかも」という仮説が出たが一般式未確定。（コード側の候補: 縦の速さが大きいと1 frameの移動が刻み幅30を超えて掃引が2刻み以上に分かれ、矢印の押し上げが2回入りうる [推定、未計算]。§21.0）route optimizationではbig upwarpを狙って減速するより、速いまま1f早くlandする方が速い場合が多い。

### 21.3 狙ったupwarpが出せるかの判定（距離と高さの範囲）

[Upwarp Calculator]（Xiivlerの計算ツール）+ [Game code 1.0.0]（形の寸法、§20.9）+ [Game code推定]（式の導き方）

§21.0は角度ごとの最大値だけを出す式。routeを組むときは「この高さ・この距離から乗れるか」が必要なので、条件を分けて書く。対象は Normal の組（Dive・Jump・SpinCap・Fall など）で、1 frameの移動が30以下のとき。30を超える場合は§21.4。

| 記号 | 意味 |
|---|---|
| `h0` | upwarpの1 frame前の、Marioの足元から床の上面までの高さ |
| `vY` | upwarpするframeの縦の速さ（上が正） |
| `u` | upwarpの量 = `h0 − vY`。画面上のY変化は `u + vY = h0` |
| `d0` | 1 frame前の、Marioの中心から縁（壁の面）までの水平距離 |
| `vn` | 縁へ向かう水平の速さ。Diveは進行方向とFacingが同じなので `速さ × cos φ`。空中で横へ流れているときは、Facingと無関係に速度の縁へ向かう成分 |
| `φ` | Facingと、縁の正面とのずれ（0°が正面、90°が縁と平行） |

```text
A       = 30 × cos( ((φ + 60) mod 120) − 60 )      // 縁に一番近い足の矢印が、中心より前に出ている距離
touch   = √(55² − (65 − h0)²)   (10 < h0 < 65)      // 体の球が縁に触れる距離
          55 (h0 ≥ 65) / なし (h0 ≤ 10)

乗れる条件:  u < 40   かつ   max(A, touch) ≤ d0 ≤ A + vn
2 frame前の距離（水平の速さが一定のとき）:  max(A, touch) + vn  〜  A + 2·vn
```

- 下限は「前のframeで体の球が縁に触れない」こと。触れると水平に押し戻される。上限は「このframeで足の矢印が縁を越える」こと。`u < 40` は矢印の始点が足元の40上にあるため。
- 下限と上限が等しくなるところが最大で、`h0 = 65 − √(55² − (A + vn)²)`、`u = h0 − vY`（40で頭打ち）。φ ≤ 60° のDiveでは `A = 30·cos φ` なので§21.0の式と同じになる。
- 足の矢印は120°おきに3本あるので、`A` は φ = 0°・120°・240° で最大の30、60°・180°・300° で最小の15。後ろ向きに縁へ流れるときの `A` は15で、正面を向いているときより15 u近づく必要がある。
- upwarpの量は `h0` で決まり、上昇中でも下降中でもよい。Diveの頂点まで待たなくても、`h0` が上の範囲に入ったframeで乗れる。

例（水平20、`vY = 0`、正面）: `u = 40` なら `d0` は49.0〜50.0で、余裕は1 u。`u = 30` なら42.4〜50.0、`u = 20` なら31.6〜50.0。**upwarpを小さくするほど距離の余裕が広がる。**

計算ツールとの違い: ツールは `h0 > 55` で `touch = 55` とし、本来の54.1〜55より最大0.92 u厳しい。最大値の計算では、水平5〜24・`vY` −15〜12・全角度を比べて、上の式とツールの結果の差は0.001未満だった [計算]。ツールの説明にも「縦の速さが負のときは、これより大きいupwarpが出ることがある」とあり、その分は§21.4。

元ソース: [Upwarp Calculator `main.js`](https://github.com/xiivler/upwarp-calculator/blob/1f1db187c6749e90c90750b76945740fe63b9c85/main.js) / [bulk `PlayerColliderHakoniwa::init`・矢印の補助関数（L43680–43898）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L43680-L43898)

RE裏付け: 一致（ツールの定数30・55・65・40・10・120°周期は、足の矢印の距離、球の半径、球の中心の高さ、矢印の始点、球の下端の高さ、矢印3本の配置と同じ）。

### 21.4 下向きの速さが大きいときの40を超えるupwarp

[Game code 1.0.0]（形の寸法・刻み幅・接地支持、§20.9）+ [Game code推定]（式の導き方）+ [Discord観測 2025-12-22]（§21.2の値）

§21.2の「40を超えるupwarp」には2つの仕組みがある。どちらも既存の寸法だけで§21.2の値を再現する。`|vY| > 水平の速さ` かどうかは条件ではない。

**1. 移動の途中の刻みで矢印が当たる（1 frameの移動 `V = √(vh² + vY²)` が30を超えるとき）**

当たり判定は移動を刻み幅30ごとに調べる。最初の刻みは移動の `r = 30 / V` の割合の位置にあり、そこではまだ `vY` の全部は落ちていない。この刻みで矢印が床の上面を見つけると、残りの落下は押し出しで消えて床の上に残る。

```text
最大  u = 40 + |vY|·(1 − r)          条件: 縁までの距離  d0 ≤ A + r·vn
```

**2. 体の球の接地支持で乗る（`V ≤ 30` でも起きる）**

体の球は、中心から水平に14.5以内で床に当たると、足の矢印と同じように上へ押される。この場合は矢印の「40まで」の制限を受けない。

```text
最大  u = 65 − √(55² − (14.5 + r·vn)²) − vY      条件: d0 ≤ 14.5 + r·vn   （V ≤ 30 なら r = 1）
```

水平20・正面での計算値と、§21.2の観測値。「縁まで」は、前方の矢印の位置から縁までの距離（`d0 − 30`）。

| `vY` | 仕組み1の最大 | 縁まで | 仕組み2の最大 | 縁まで | 観測（§21.2） |
|---:|---:|---:|---:|---:|---|
| −28 | **43.59** | 17.44以内 | **48.22** | 1.94以内 | 17.45から43.58、近ければ48.22 |
| −26 | **42.22** | 18.29以内 | 46.84 | 2.79以内 | 18.3から42.2 |
| −24 | **40.95** | 19.21以内 | 45.54 | 3.71以内 | 19.2から40.95 |
| −22 | 40（`V` = 29.7で刻みは1つ） | 20以内 | **44.17** | 4.50以内 | 通常の距離では普通、4.4から44 |

- 水平20なら、仕組み1が出るのは `vY` が約 −22.4 より下のとき。仕組み2が40を超えるのは `vY` が約 −17.8 より下のとき。
- 仕組み2はほとんど縁の真上まで近づく必要があり、距離の余裕は最大値の付近でほぼ0。前のframeに体の球が縁に触れない条件（§21.3の `touch`）は同じ。
- 上昇中や頂点では、仕組み2の最大は正面・水平20・`vY = 0` で22.17なので、矢印によるupwarp（40）の方が大きい。
- 観測値との一致は確認したが、ゲーム内で他の速さ・角度は試していない。自作の衝突モデルでは仕組み2の値（45.5 / 46.8 / 48.15）は再現し、仕組み1は再現できていない [要再検証]。

元ソース: [bulk `PlayerColliderHakoniwa::init`・矢印の補助関数（L43680–43898）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L43680-L43898) / [re100_all.c `calcResultVecArrow`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L4293-L4557) / [re100_all.c `moveCollide`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L3304-L3561)

RE裏付け: 一致（§21.2の5つの値）。§21.0・§21.2の「矢印の押し上げが1 frameに2回入りうる」という推定は、この計算では不要だった（途中の刻みで1回当たるだけで値が合う）。

---

## 22. 2P Cappy / CRC

[Wiki] <https://smo.wiki/Cappy_return_cancel>

[Game code 1.0.0] CRCの成立には、Cappyが頭へ戻ったときにMarioがキャッチの反応をせず、旧位置が残ることが関わる。§22.2でReturnの時間、Mario側の条件、投影の式、Blocked CRCの判定の所在を扱う。通常の追従時に旧位置を利用できるのはF+1の1 frameと推定される。初期資料の範囲は2Pの入力関数。— 元ソース: [LunaKit RE `re-batch/player-input/PlayerInput.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/PlayerInput.md) §5.3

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
- too-far standard CRCでcancelできるのは、return開始から **180〜184f**の5 frame（Wikiの cancel window）。
- standard timed CRC後はCappyが**flight mode**へ戻る。

[Game code 1.0.0]（Ghidra decompile、`HackCap::exeReturn` / `hide`）Cappy が頭へteleportする（`hide`）のは `Return` 中の次のとき。

- `Return` の **step > 180**（181 frame目、= 3 s）。RE裏付け: 一致（Wiki「too far: 3 s」「cancel window 180〜184f」の始まり）。受付が5 frameであることはコードと照合していない。旧位置のまま投げられるのは1frameという推定（下の [Game code推定]）との関係も未確認。
- 目標（頭）と逆向きの面へ押し付けられた frame が連続 **46** frame（≈ 0.77 s）。RE裏付け: 一致（Wiki「stuck: roughly 0.75 s」）。

2P の分離中は、`Return` 中に 2P の入力があると `ThrowStay`（2Pが操作する状態）へ戻る処理がある（飛行モードへの復帰）。CRCで旧位置を使う条件はMario側の更新、投影（§22.5）は2Pで投げ始める処理にある。Mario側の条件、投影の式、A/BでCappyが元位置に残る理由、Blocked CRCの判定の所在は以下のとおり [Game code 1.0.0]。CappyとMarioの更新順で決まる、cancelできるframe数は [Game code推定]。

**頭へ戻った直後の扱い（Mario側の条件）**: Cappy が `Return` から頭へteleport（`hide`）すると Hide の状態になる。Mario の `movement` は毎frame最初に「Hideで、まだ頭に載っていない」か（`HackCap::isNoPutOnHide`）を見て、Mario の action がキャッチの反応を許すか（無名 `0x41f8f4`）で分ける。

| Mario の action | 処理 | Cappy |
|---|---|---|
| 物を持っていない・投げていない、かつ Wait（area animationの例外を除く）・Run・SpinCap・HipDrop・Fall・ほか1つのnerve（名前未特定）、または Jump state の特定の1つのnerve（通常のJumpと推定 [Game code推定]）・WallAir の Wall Jump・Swim | キャッチのanimationを始める（`startCatch`） | Catch の状態へ。位置はMarioに合わせられる |
| それ以外（Squat、Rolling、Dive、Backflip・Sideflip などJumpの他のnerve、崖・Pole・壁すべり など） | 即座に頭へ載せる（`forcePutOn`） | Hide の状態のまま、**位置は頭へteleportする直前の場所に残る** |

2P の投げ（`tryActionSeparateCapThrow`）は Cappy が Hide か Catch のときに出せる（`isEnableThrowSeparate`）。投げの開始位置の基準（`startThrowSeparatePlay`）は、**Hide なら「Cappyの今の位置 − Marioの位置」**（`calcSeparateThrowOffset`）、それ以外なら「体の位置 − Marioの位置」。したがって**キャッチの反応を許さない action では、Cappy が元の位置 `C_old` を持ったまま投げ直される** = CRC。許す action では Catch へ移って位置がMarioに合わさり、普通の投げになる。RE裏付け: 一致（Wiki「CappyをMarioの頭へ戻すanimationを許さないactionにいる必要がある」。Crouch・Roll・Dive・Backflip・Sideflip・Wall Slide 等の列挙とも合う）。
元ソース: [LunaKit Ghidra 1.0.0（`movement` の冒頭）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L30331-L30560) / [LunaKit Ghidra 1.0.0（キャッチの反応の可否 `0x41f8f4`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L7499-L7548) / [LunaKit Ghidra 1.0.0（`startThrowSeparatePlay`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L16881-L16938) / [LunaKit Ghidra 1.0.0（`isEnableThrowSeparate`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L18274-L18298)

**投影の式**（`HackCap::exeThrowStart` の2P分岐、`tryActionSeparateCapThrow`）:

```text
U = Marioの地面法線（空中なら真上）
F = 2Pのstickを U に垂直な面へ写した向き（正規化）。stickが無ければ Facing を面に沿わせた向き
o = C_old − M
X/Y（通常投げの原点）: P = M + (o·F)·F + h·U,   h = min(H, max(60, o·U))
             60 = Cappyの当たりの半径、H = 通常の投げの開始の高さ（下記のromfsでは70）
A/B（Cappy Jump、startThrowSeparatePlayJump）: C_new = C_old（投げの開始位置を置き直さない）
```

[Game code 1.0.0 + romfs 1.3.0] `H` は Cappy の投げparam `投げる高さ`（`HackCap::init` が作って `mHackCapThrowParam` に置く `HackCapThrowParam` の最初の項目 `mHackThrowHeight`。`exeThrowStart` の2P分岐が `min` の上限に読む）で、値は **70**（`ObjectData/MarioCapCommonInfo.szs` の `ActorParam.byml` / `ActorParamMoon.byml`。月面も同じ）。1P の通常の投げの出現位置の高さ（§8.1）と同じ値。下限 60 は `PlayerColliderHackCap::getColliderRadius()`。したがって X/Y の CRC では、`C_old` の面の法線方向の高さ `o·U` が **60〜70 の範囲に収められる**（60 = Cappy の衝突球の半径）。
元ソース: [LunaKit Ghidra 1.0.0（`exeThrowStart` の2P分岐、`min(H, max(60, o·U))`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L19121-L19150) / [LunaKit Ghidra 1.0.0（`HackCap::init`、投げparamを置く）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L15184-L15186) / [master HackCapThrowParam.h L15–16](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/HackCapThrowParam.h#L15-L16) / [master HackCap.h L238（`mHackCapThrowParam`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/HackCap.h#L238)

RE裏付け: 一致（§22.5 の `C_new = M + ((C_old − M)·F)F`、stickを立っている面へ写した `F`、§22.4「A/Bはほぼ元位置にkeep」）。差異（§22.5 と）: 面の法線方向の高さ `h` が加わり、`C_old` の法線方向の高さが60未満なら60へ持ち上げ、`H` を超えれば `H` に抑える。
元ソース: [LunaKit Ghidra 1.0.0（`exeThrowStart` の開始位置）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L18973-L19531) / [LunaKit Ghidra 1.0.0（`tryActionSeparateCapThrow` の `F`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L33753-L33854)

**Blocked CRC の所在** [Game code 1.0.0]。通常の2P X/Y投げでは、投影点 `P` を基準に `HackCap::checkEnableThrowStartSpace` が投げる空間を調べる。何にも当たらなければ `resetPosition` に渡す座標は `P + 150F`。衝突時は旧位置を採用して成功を返す場合もある（§22.6）。
元ソース: [LunaKit Ghidra 1.0.0（`checkEnableThrowStartSpace`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L19612-L19905)

- cancelできるframe [Game code 1.0.0 / romfs 1.3.0]: `hide` の後、2Pの分離中は Hide の state が次の更新で「分離待ち」（`SeparateWait`）に入り、Cappy を Mario の近くへ置き直す（`tryForceFollowSeparate`）。その前に 2P の投げが入れば `C_old` が使われる [Game code推定]。1 frame の中では **Mario（実行表の更新30番 `プレイヤー[Movement]`）が Cappy（35番 `帽子(武器)`）より先に更新される**。実行表はコードに埋め込まれた定数の表で（romfs の `SystemData/` に実行表のファイルは無い）、romfs にあるのは各 actor がどのリストに入るかだけ。Mario のリストは romfs の `ObjectData/PlayerActorHakoniwa.szs` の `InitExecutor.byml`（`Updater: プレイヤー[Movement]`）、Cappy のリストはコード（`PlayerFunction::initCapModelActor` が `initExecutorUpdate(…, "帽子(武器)")` を渡す）で決まる。したがって、Cappy が `Return` から頭へ teleport（`hide`）した frame を F とすると:
  - F の Mario の更新は `hide` の前なので、Cappy はまだ `Return` で、2P の投げ（`isEnableThrowSeparate` は Hide / Catch が条件）は出せない。
  - **F+1 の Mario の更新**で初めて Cappy が Hide に見え、キャッチの反応を許さない action ならこの更新の中の2P投げが `C_old`（Cappy の今の位置）を基準にする。Cappy 自身の F+1 の更新はこの後。
  - [Game code 1.0.0] F+1 の Cappy 更新まで2P分離が続く場合、`HackCapStateHide` は内部nerveが `Hide` のままでも `SeparateWait` でも `tryForceFollowSeparate` と `updateSeparateWaitMove(30, 0, 170)` を呼ぶ。`SeparateWait` の初回は強制追従を有効にしてMario基準の待機位置に置き直す。強制追従が無効でも、後者は入力による変位の上限が0で、**待機位置とCappyの現在位置の差を速度に設定する**。待機位置はMarioの姿勢と天井までの空間（170u、Cappyの半径60u）によって変わる。
  - [Game code推定] したがって、旧位置と待機位置が異なり、衝突などに妨げられず通常どおり追従するなら、**旧位置のまま投げられるのはF+1のMario更新1回**。`SeparateWait` への移行を待つ必要はない。内部nerveの選択に使う分離以外のフラグの意味と、追従が妨げられる場合のframe数は [未RE]。実測は未確認。

  元ソース: [分離時のnerve選択](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L25903-L25986) / [強制追従と待機移動](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L26019-L26165) / [待機点との差を速度に設定](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/re-batch2/hackcap/s/HackCapFunction.s#L247-L306) / [待機点の計算](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/re-batch2/hackcap/s/HackCapFunction.s#L564-L684)

  | 更新表の順 | リスト | 誰が入るか（確認方法） |
  |---:|---|---|
  | 14 | コリジョン地形 | 動く足場など（romfs `InitExecutor`: `CommonLift4x4`・`BlockBrick` ほか） |
  | 21 | コリジョンディレクター | 地形 octree の更新（`CollisionDirector::execute`） |
  | 30 | プレイヤー[Movement] | **Mario 本体 `PlayerActorHakoniwa`**（romfs `InitExecutor.byml`。`initPlayer` が `initActorWithArchiveName` で読む） |
  | 31 | プレイヤー | Mario の model actor（`initMarioModelActor` 系が `initExecutorUpdate(…, "プレイヤー")`） |
  | 35 | 帽子(武器) | **Cappy `HackCap`**（`initCapModelActor` → `initExecutorUpdate(…, "帽子(武器)")`） |
  | 37 | 敵 | Goomba・Sherm など（romfs `InitExecutor`） |
  | 46 | 帽子装着位置更新 | （Functor） |

  元ソース: romfs（1.3.0）`ObjectData/PlayerActorHakoniwa.szs` の `InitExecutor.byml` / [LunaKit RE `re-batch2/actor-system/execute_tables.tsv`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/actor-system/execute_tables.tsv)（更新表の順序） / [master ExecuteTablesImpl.h L293–L380（`updateTableArr`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Execute/ExecuteTablesImpl.h#L293-L380) / [master ActorInitUtil.cpp L223–L245（`InitExecutor` の読み方）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/LiveActor/ActorInitUtil.cpp#L223-L245) / [LunaKit Ghidra 1.0.0（cap model actor の `initExecutorUpdate`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L9873-L9935) / [LunaKit Ghidra 1.0.0（`initPlayer` の `initActorWithArchiveName`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L28913-L28921) / [LunaKit Ghidra 1.0.0（`HackCapStateHide::exeHide`・`tryForceFollowSeparate`・`exeSeparateWait`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L26019-L26170)

元ソース: [bulk `exeReturn`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L23596-L23869) / [bulk `hide`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L15364-L15404)

**Automatic return / ICRC**

- Story Moon、boss start、same-stage loading transition等のforced head returnをcancel。
- 入力の受付は**1 frame**。
- ICRC後は通常**return mode**。ただしshake inputでcancelした場合はflight modeになる。
- OCRCはCheckpoint warp後、Cappyが一瞬Odyssey近くへinitialiseされた後のforced returnを使う特殊ICRC。 （checkpoint warpの到着デモの流れは §29.11 の追記 [Game code 1.0.0]。Cappyを置く処理は [未RE]）

### 22.3 Mario側action requirement

return teleportをcancelする瞬間、MarioはCappyを頭へ戻すanimationを許さないactionにいる必要があり、capture中は不可。WikiではCrouch / Roll / Dive / Backflip / Sideflip / Spin Jump / Bonk / Wall Slide / slope slide / ledge states / pole states / damage / scooter / Jaxi等、多数のactionが列挙されている。通常はCrouchが最も扱いやすい。

RE裏付け: 一致 [Game code 1.0.0]: キャッチの反応を許さないactionでは、Cappyが頭へteleportする直前の位置を持ったまま2Pの投げが始まる（§22.2 の追記の表）。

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

RE裏付け: 一致・差異 [Game code 1.0.0]（§22.2 の追記の「投影の式」）: `F` の作り方は一致。X/Yの投げではさらに面の法線方向の高さ `h = min(H, max(60, o·U))` が加わる。A/Bでは位置を置き直さない。

RE裏付け: 差異（座標の意味）。この射影は投げ原点を求める途中の計算。射影だけで距離が増えないという性質を、前方150uの配置や衝突補正を含む実際の出現位置にそのまま適用することはできない。

→ [romfs 1.3.0]: `H` = Cappy の投げparam `投げる高さ` = **70**（月面も同じ、§22.2 の追記）。したがって `h` は 60〜70 の範囲になる。

### 22.6 Blocked CRC

flight inputを使ってもjump-input CRCのようにCappyが元位置へ残る場合がある。exact causeはunknownだがMarioとtarget Cappy positionの間のcollisionと関係する。旧`reverse collision theory`は一部caseを予測するが反例があり、完全則ではない。

[Game code 1.0.0] **通常の2P X/Y投げ（rolling・lock-onを除く）**。§22.2の投げ原点を `P`、旧位置を `C = M + o` とする。`checkEnableThrowStartSpace` は `P − 5F` を始点に、変位 `(210 − o·F)F` の線分を調べる。終点は `M + hU + 205F`。内積が210を超えると逆向きに調べる。RE裏付け: 一致（投げ方向の衝突が関係する）。差異（検査する線はMarioと投影点を結ぶ線とは始点・終点が異なる）。

- 当たらなければ `P + 150F` に置く。壁以外に当たると、面法線と投げ軸から補正方向を作り、原点からその方向へ5u戻した点から同じ符号付き距離で再検査する。通れば投げ軸と上方向を回転し、補正した軸 `F′` で `P + 150F′` に置く。
- 壁に当たった場合、補正方向を作れない場合、補正後にも当たった場合は旧位置側を調べる。初回の衝突点を Q、面法線を N とし、符号付き距離 `d = (C − Q)·N` を計算する。

| 条件 | 呼び出し元の処理 |
|---|---|
| `d ≥ 60` | **成功を返し、旧位置 C に置き直す** |
| `d < 60` | `B = C + (60 − d)N` まで押し出す。`B − dN` から変位 `(60 + d)N` の線が通れば B に置く |
| 押し出しの再検査でも衝突 | `collideThrowStartArrow` の後に失敗を返し、呼び出し元は `resetPosition` を省く |

したがって元位置に残ったという観測だけでは成功と失敗を区別できない。個々の観測例でどの面に当たったかは [未RE]。

元ソース: [投げ原点と初期位置](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L19125-L19156) / [判定後の位置設定](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L19279-L19294) / [線分と壁の判定](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L19666-L19688) / [補正方向の再検査](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L19719-L19825) / [旧位置の採用と押し出し](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L19826-L19902)

### 22.7 SCRC / distance generation

Cappyはhorizontal rangeには制限がある一方、Marioより下方向へは**voidへ繰り返しCappy GPしてarbitrarily large vertical separation**を作れる。これをslopeでdiagonal distanceへ変えるのがSCRC。

- ideal geometryでは**45° slope**がhorizontal conversion最大。
- first SCRCでvertical -> diagonalへ変換し、その後ほぼlevelな地面でsecond CRCを行い主にhorizontalへ変える`double CRC`が典型。

[Discord研究 2024]（relaxmas 2024-09-02 `1280208156735045768` `1280208545790296104` `1280208779077615700` `1280208856554934394`、Supported4 `1280208391180124180` `1280208644205445262` `1280208678548668416`）: 目標へ直接CRCするより、Marioを動かした方が速い場面の議論。1回のCRCでは距離が0（relaxmas）。180°向きを変えると大きく距離を失う。CRCを重ねるほど遅くなり、無限にCRCしても届くか分からない、という結論。

### 22.8 Timed vs S2W

- **Timed CRC**: cancel時にX/Yを一度だけ押す。Cappyはflight modeへ戻るため、Cappy GPや次CRC preparationに自由度が高い。
- **S2W (Shake-to-win)**: shake/X/Yを繰り返し、受付のframeに入力が当たるようにする。teleport後すぐreturn/homing側へ入りやすくcapture/flag狙いに便利だが、Cappy GP等ができずmulti-CRC setupでは制約になる。

# V. TAS制作 / Tool

## 23. Vector Calculator

### 23.1 役割

VCのrepo: <https://github.com/xiivler/vector-calculator>（作者 Xiivler、Java。照合したのは commit `0fa6d00`、2026-10-14）。


- midair physics simulator
- Initial Angle設計
- vectoring input列
- Coyote Time
- RCV / falling / landing位置予測
- yankを解く（§5.5.5 Yank）

### 23.2 Calculate / Solve

- **Calculate**: 入力列を与え、結果を追う。
- **Solve**: end condition等からinputを探索。

単純な一vector区間ではCalculateが速く扱いやすい場合がある。複数constraintではSolveが便利。

#### 23.2.1 v2.2の変更とSpeedrun solver mode

[Discord研究]（Xiivler 2026-09-03 `1545099018688925768` `1545099292170264707` `1545099434231336960` `1545101355671228457`、strategy-routing `1545113855200460832`、2026-09-04 `1545255230541791412` `1545255307104751746`、2026-09-17 `1549934103028174909` `1549934141586407462`、2026-10-02 `1555437883974877346` `1555438014128201739` `1555438116657958983` `1555438317133111407`）

- **v2.2の主な変更**（Xiivler。詳しくはchangelog）: CTの落下部分のvectoringの改善、**yank**（動きの終わりに後ろをholdして次の動きを整える。§5.5.5）、Dive CB前のCTをわざとundervectorしてtimingをよくする場合の対応、**2P対応**。
- Xiivlerは「残りの最適化はほとんどの場合、1ジャンプ全体で1u程度」と見ている。
- custom midairs modeでは空中の動きを個別に外せるが、Solverとはまだ併用できない（2026-09-04時点）。
- **Speedrun solver mode**（開発中）: coyote frame数やA/Bをholdするframe数も変数にする（小さな隙間をtripleで越えるだけなら、短いholdやcoyoteを減らした方がよいことがある）。動きの部品ごとの距離を前もって計算して足し合わせ、概算で候補を絞ってから少数を正確に試す。

元ソース: Discord（上記id）

### 23.3 Initial Velocity Angle +90°

Xiivlerは「initial velocity angleから+90°へstickを入れるとほぼperfect vectorになる」と実用tipを出したが、より正確には**VCにInitial Angleをsolveさせ、その結果にMario angle/setupを合わせる**方がよい。

### 23.4 Absolute Joystickとの組み合わせ

Absolute Joystickを使うとcameraの微小差を気にせずabsolute game angleを指定でき、VCのnear-perfect vectorを再現しやすい。ただしphysical Joy-Con legality / spin validationとの問題がある。

### 23.5 VC Coyote model

- Running Coyote
- Moonwalk Coyote
- Crouching coyote

を別stateとして扱う。Moonwalkは本資料3.6参照。

[Current code: VC 0fa6d00] VCは jump前のcoyoteを3種類の別movementとして扱う。

| 種類 | VCの式 | ゲーム側との照合 |
|---|---|---|
| Running | vY −7 定速。速さ > 14 なら毎frame −7/60（下限14）。`n` frameで減速は `n−1` 回。最大6f | 7/60 は [Wiki] のrunning decel と一致。−7 は `GravityMove` 7 と値一致 [Game code 1.0.0]（§3.4: `updateNormalMove` が毎frame `−GravityMove·法線` を作り直す。14超の減速は `NormalMaxSpeed / StickOnBrakeFrame`） |
| Moonwalk | 水平は速さ保持・加速なし、重力3（月も3）。最大5f | VC README は「idle animation中のcoyote」と説明しており、§3.7 の Waiting-state coyote（減速なし・−3 u/fr²）と同じものと読める。3 は `Gravity` 3（月の上書きなし）と値一致 [Game code 1.0.0]（`rs::waitGround`、§3.7） |
| Crouching（LJ前） | Running後は −7 → 重力1.5、Moonwalk後は −3n から。水平は速さ保持（+20%なし）、最大4f | 縦は §3.3 の −8.5 の例と一致。+20% を入れないが、LJ初速は `min(v+4, 14)` なので結果は変わらない |

[Game code 1.0.0]（`rs::waitGround`、§3.7）Moonwalk（= Waiting-state coyote）は、接地していなければ法線の代わりに真上を使い、velocityに `−Gravity·上` を足して落下速度を35（`FallSpeedMax`）までに制限するだけで、**水平の減衰は無い**（壁などに当たったときの跳ね返り処理は係数0で呼ぶ）。VCの「水平は速さ保持、重力3、上限なし」と一致する（VCは35に届く前に終わる）。RE裏付け: 一致。— 元ソース: [bulk `rs::waitGround` L107363–L107449](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L107363-L107449)

Moonwalkの詳細は §3.6、Waiting-state coyoteは §3.7。

### 23.6 rotation model

[Current code: VC 0fa6d00] 空中の旋回（`SimpleVector.calcRotationStep`）は §6.5 の `PlayerActionTurnControl` の読みとほぼ同じ形になっている。

- 加速 0.3°/fr²、上限 6°/fr。入力とrotationの差 ≥ 135° で 25°/fr（solverは安全側に137°）。
- `ω ≥ 上限` で −2.5°/fr²（上限付近で鋸歯状に振れる）。VCは空中Cap Throw中だけ `>` にしている（「CT中は上限に届き切らない」とのコメント。VCで別扱いにした理由は未確認）が、ゲームでは空中CTもJumpと同じ設定・同じ `≥` である（§5.4・§23.8 [Game code 1.0.0]）。[実測 1.3.0]（エミュ + LunaKit、§6.5）でも空中CT中の `SpinAir` step 20 の `6.0°/fr` から step 21 の `3.5°/fr` へ減衰し、VCの空中CTだけの `>` はゲーム実挙動と一致しない（`SpinAir` 終了の 24f 目 `Fall` 遷移で `ω` は 0 へリセットされる）。
- 差 < 1° と入力なしで −0.6°/fr²。stickを逆回しすると、加減速の前に `ω` を回した角度だけ減らす（0未満は0）。前frameと同じ向きに 3° 以上回し続けると回転方向を保つ（ゲームは `δ > 3°` または5frame平均 > 10°）。
- stick長による `k` 倍（§6.5）は通常範囲の旋回に入れていない。VCが最小半径（0.11）を使うのはQuickturnのframeだけ（`k` に依らない）なので、出力には影響しない。
- RCVのhook後の旋回は地上用で、加速 1.3°/fr²（小さい角度では 0.325）、上限 6.5°/fr。[Wiki] の Running rotation（上限6.5、差45〜95°で上限/5、0.5〜45°で上限/20）と一致する。VCはさらに摩擦項 `0.01°·n²` を入れている（VCのみ）。

  [Game code 1.0.0] 地上CTの step 15 以降はRunと同じ `PlayerActionGroundMoveControl::updateNormalMove` が旋回を設定する（§9・§12.3、地上stateの旋回の一覧は §6.4）。上限 `L(s)` はそのframeの速さ `s` で決まる: `s ≤ 14` で 8.5、`14 < s < 16` で `22.5 − s`、`s ≥ 16` で 6.5（`DashBorderSpeed` 15・`DashBlendRange` 1 はPlayerConstの値で、SpinCapが `GroundMoveControl` に渡す `setup` の値は使わない。§3.1.2）。VCの「上限 6.5・加速 1.3（= 6.5/5）・小さい角度 0.325（= 6.5/20）」は `s ≥ 16` のときのゲームの値と一致する。速さが16未満ならゲームの上限は大きくなる（`s ≤ 14` で 8.5、加速 1.7 / 0.425）。VCの摩擦項 `0.01°·n²` に当たる処理はゲームには無い（ゲームの減速は「0.5°未満」または「`ω ≥ k·L`」のときの `−L/20` だけ、§3.1.2）。stick長の `k`（0.5〜45°の枝だけ）もVCには無い。
  元ソース: [LunaKit Ghidra 1.0.0（`updateNormalMove` の旋回上限と `setup`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L1258-L1295) / [LunaKit Ghidra 1.0.0（地上CTの step 15 の切り替え）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L9522-L9619)

### 23.7 VCの物理定数とゲームコードの照合

[Current code: VC 0fa6d00] + [Game code 1.0.0] / PlayerConst既定値 / [romfs 1.3.0]

VCは Movement Data と実測から作られたmodelだが、主要な定数と式はゲームコードと独立に一致する。

- **Jump系の初速**: `calcJumpSpeed(v, 3, 14, pMin, pMax)` と同じ補間（Single 17〜19.5、Double 19.5〜21、Triple 19.5〜25、RF 18、CRJ 22）。hold延長は最大10f（`ExtendFrame`）で、その間 vY 一定。TJ max 550 / min 325 を再現する。
- **水平**: 初速 `min(h, 24)`、cap `max(初速, 14)`、前・横の各軸を cap で制限（合計 `cap·√2`）。§3.8 の `PlayerActionAirMoveControl::setup` / `update` と一致（静止した足場のとき）。加速 0.5 / 1.0 / 0.3、stickの倒し具合 `m` で比例。
- **各action**: Backflip、Sideflip、LJ、Spin Jump、Dive（20固定・横0.125・後ろ0.5）、Vault、2P Midair Vault、CB、NPC bounce、Bouncy Object、空中CT（6 / 0.3、cap 7、24fでFalling）、Falling（cap `max(v0,11)`、上限30、−35）、Reverse Bonk が PlayerConst既定値と一致。Dive CB の初速22・重力1（月0.6）・水平16は `CapHeadSpringJumpPowerHigh` / `CapHeadSpringJumpGravityHigh` / `CapHeadSpringSpeedMax` と一致する。`HeadSliding` 中にCappyへ当たるとjump種別10になり、この定数を使う [Game code 1.0.0 + Decomp PR #1327 / Matching]。
- **月面**: 各actionの月重力・跳躍力（Jump 0.4 / 0.4 / 0.3、RF 0.35、CRJ 0.6、GPJ 32、Vault 30、LJ 0.2、Backflip・Sideflip 0.45、Dive 17 / 18 / 0.8、Spin Jump 0.18、WJ 0.3・入力無効30f など）は PlayerConstMoon（Appendix B-2）と一致する。
- **Cappy**: 発射frame（9 / 8 / 3）と Fully Thrown（30 / 29 / 16）、高さ70は §8.1–8.2.1 と一致。前方の到達位置（678 / 694）と横ずれ（MCCT ±6.988、上下MCCT 10.332）はVCの実測値。コード側も [Game code 1.0.0] で一致（§8.0・§8.1）:
  - **Marioの速度はCappyに加わらない。** 投げ始めのframeに、Cappyの速度を「投げの向き × 初速（種類ごとの設定値）」で**上書き**する（`setVelocity`）。初速はMarioの速度と無関係。
  - **発射位置** = Marioの位置 + 投げる側（Mario側）から渡されたoffset + 「`投げる高さ` 70 × 上方向」から、投げ方向へ **150u 先**（壁があれば手前）。[Game code 1.0.0] Mario側が渡すoffsetは地上CT・水中CTでは0。空中CTだけ、最初のframeに姿勢を立て直したときのずれのうち、まだ戻していない分 `−max(9 − t, 0) × D/10`（`t` = 投げるstep）を渡す。つまりCappyはMarioが10 frameの補正を終えた後の位置から出る。詳細と元ソースは §8.1「出現位置」。どのactionからの空中CTで姿勢が60°を超えるかは調べていない [未RE]。

  - **等速区間のframe数**は、設定の到達距離 `R`・初速 `v`・減速frame数 `T` から `N = floor((R − v·T/2) / v)` で決まり、等速の移動は step 0〜N の N+1 frame（§8.1）。678 / 694 は「150u + ThrowStart の1frame + 等速 N+1 frame + 減速」の原点からの距離と完全に一致する（§8.1「投げ始めの位置と移動距離」）。直線の到達距離（480 / 448）との差198 / 246は、Marioが進む分ではなく、出現位置150u・ThrowStartの1frame・等速の1frame多い分・減速距離の差で説明できる（D7案の「Marioが進む分を含む」という推定は採らない）。
  - 横ずれ: `addCurveOffset` の計算で、真横の振り **6.98u**・上下 **10.32u**（§8.0「1.0.0 decompileでの確認と10.332uの再現」）。VCの ±6.988 / 10.332 と一致。
  - 元ソース: [bulk `HackCap::startThrow` L16656–L16878](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L16656-L16878) / [bulk `HackCap::exeThrowStart`（発射位置 L19058–L19098、初速・等速frame数 L19313–L19420）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L19058-L19420)

### 23.8 VCとゲームコードの差異（注意点）

[Current code: VC 0fa6d00] と ゲームコード / PlayerConst の照合で見つかった差。

| 項目 | VC | ゲーム | 影響の例 |
|---|---|---|---|
| Facingが速度と逆向き（\|rotation\| > 90°）のjump初速 | `v = h·cos(rotation)` を符号付きで使い、負なら最小初速 | `v = |mVelocityFront|`（§4.3） | 速さ14の後ろ向きTJ（hold 10）で頂点 550 → 375.5u、滞空 −11f。Backwards TJ（§4.8）をVCで計算するときは注意 |
| 月面の GP Object/Enemy Bounce | 初速35 | `TrampleHipDropJumpPower` 月30 | VCが頂点を約404u、滞空を25f多く見積もる |
| 月面の Flip Forward（WJ / Pole系）の入力解禁後 | vY −0.75 から再開（地上の値） | 23 − 0.3×30 = +14 から続く | 解禁後20fで高さ −295u。VC内部の不整合 |
| 着地frame | 最終速度は `√(F²+S²)`（最大 `cap·√2`） | 着地frameに合計を `min(合計, cap)` へ切る（§3.8） | VCの最終速度を次の初速に流用すると最大 9.94 u/fr 過大 |
| Grounded CT（RCV）の最初15f | 速さ一定 | Facing成分に 5%/fr decay（§9.2 [Movement Data]）。コード [Game code 1.0.0]: 15f（`SpinBrakeFrame`）の間 `rs::moveInertiaTurn` に 0.95（`SpinBrakeRate`）と stick の向きを渡す。step 15 から通常の地上移動で14超は −14/120（§9） | Facingが直交から10°ずれると15fで約25u・速さ0.36の差。0.95はFacing成分だけに掛かり、redirectは5°/fr（stickが速度から95°以内のとき）[Game code 1.0.0]（§9.0.1）。VCの「速さ一定」は、Facingが速度に直交しているときだけ正しい |
| 空中CT / CT後の落下 | （VCの既定どおりなら一致） | CT開始で水平 = min(h,7)・軸 = 直前の速度の向き、24f後の落下で軸を作り直し cap 11・重力1.5（§5.4） | VCが「CT後の落下で軸をresetする」計算はコードと一致 |
| 軸ごとの制限 | 正方向だけ切る | 成分の長さで切る（正負とも） | VCの最適化入力では到達しない |
| Grounded CT（RCV）のhook後の旋回 | 上限6.5・加速1.3で固定 | 速さ `s` で上限が変わる（`s ≥ 16` で6.5、`s ≤ 14` で8.5、§23.6の追記） [Game code 1.0.0] | 速さ16未満のRCVでは、VCが曲がれる角度を少なく見積もる |
| 空中CT中の旋回角速度上限 | `ω > 6°/fr`（上限到達で減衰しない） | Jumpと同じ **`ω ≥ 6°/fr`** で −2.5°/fr² 減衰（`6.0 → 3.5` の鋸歯、§6.5） [Game code 1.0.0] + [実測 1.3.0] | 空中CT中に 20f 以上通常旋回し続けると step 21〜23 で差が出る（24f目の `Fall` 遷移で `ω = 0` リセット） |

[Game code 1.0.0] 空中CT中の Facing の旋回は水平加速の軸には効かない（§5.1）。`PlayerStateSpinCap` は空中移動用の `PlayerActionAirMoveControl` を作って壁に当たったときの速度倍率を設定するだけで、`setupTurn` で旋回設定を上書きしないので、`PlayerActionAirMoveControl` のconstructorが `PlayerActionTurnControl::setup` に渡すJumpTurn系の値（通常旋回の上限はPlayerConst既定値で6°/fr）を使う（§5.4。実測は §6.5 [実測 1.3.0]）。

元ソース: [bulk `PlayerStateSpinCap::PlayerStateSpinCap` L78380–L78452](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L78380-L78452) / [空中移動の初期化と旋回設定（1.0.0）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L7257-L7311)

VC README の既知の制限: Skewを扱わない、地面・液体の上のjump（月面・水上など）の計算は常に最適・確実ではない、Solveはcustom midairに非対応で距離だけを最適化する。2D area、動く足場の慣性（`JumpInertiaRate`）、Triple Jump成立条件（13.86 / 45°、月 6.93 / 90°）は判定しない。

実際にVCの出力をLunaKitで流すときの合わせ方（camera、初速の向き・大きさ、motion入力の1fずれ、総当たり）は §29.18。

詳細と計算例: [research/vector-calculator-accuracy.md](research/vector-calculator-accuracy.md)

元ソース: [VC Movement.java（各actionの定数）](https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/Movement.java#L182-L977) / [VC SimpleVector.java L149–240（旋回）](https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/SimpleVector.java#L149-L240) / [VC ComplexVector.java L50–91（軸ごとの加速と制限）](https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/ComplexVector.java#L50-L91) / [VC CoyoteTime.java](https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/CoyoteTime.java#L20-L49) / [VC GroundedCapThrow.java](https://github.com/xiivler/vector-calculator/blob/0fa6d00/src/main/java/com/vectorcalculator/GroundedCapThrow.java#L27-L283) / [VC readme.md L191–197（Current Limitations）](https://github.com/xiivler/vector-calculator/blob/0fa6d00/readme.md#L191-L197) / [PlayerStateJump.cpp L614–618・L654–661（PR #1327）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L614-L661) / [master ActorMovementFunction.cpp L609–619（`limitVelocityDir`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/LiveActor/ActorMovementFunction.cpp#L609-L619) / [PlayerActionTurnControl.cpp L36–344（作業ブランチ）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/branch-PlayerActionTurnControl/files/src/Player/PlayerActionTurnControl.cpp#L36-L344) / [LunaKit RE `PlayerConst_table.tsv`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst_table.tsv)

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

[Game code 1.0.0] 1 host frameで1回しか走らず、倍率回数走らないもの: HID入力更新（hold/trigger/release以外のrepeat・押し続けframe数・stick由来button bitを含む）、motion addonの更新、`GameSystem` のaudio system更新、描画。倍率回数走るもの: scene更新全体（hitstop counter、actor、`control()`、play time）、Sequence更新、振動pattern。STASはscene更新ごとにhold/trigger/releaseを書くのでbutton入力自体は1 frameずつ正しく入る。[Game code推定] menuのrepeat操作などrepeat値に依存する処理はspeedup中に1xと異なり得る。

元ソース: [LunaKit RE `re-batch2/scene-stop/lunakit-frame-control.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/scene-stop/lunakit-frame-control.md) §3（1 frameに1回だけ走るもの / orig ごとに走るもの） / [LunaKit RE `re-batch/frame-loop/frame-loop.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/frame-loop/frame-loop.md) §1–§2 / [LunaKit RE `re-batch/frame-loop/tas-frame-mapping.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/frame-loop/tas-frame-mapping.md) §2.2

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

[Current code + Game code 1.0.0、影響は推定・実機未確認] Stage Pauseはscene更新を止めずsceneのnerveだけを差し替える方式で、コマ送り1回 = scene更新1回。一方hitstop counterはnerveと無関係にscene更新ごとに減る（§29.6）。そのため**hitstop中に手動pause・コマ送り・Speed Until Frameの自動pauseをかけると、pause中にhitstopの残りが消費され、pauseなしの再生とactor更新timingがずれ得る**。編集地点をhitstop中に置かない、またはhitstop区間は通し再生で確認する方が安全。Stage Pause中もplay timeは加算され、「Camera during Stage pause」を有効にするとpause中にカメラが動き、解除後のカメラ基準stick入力が変わり得る。

元ソース: [LunaKit RE `re-batch2/scene-stop/lunakit-frame-control.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/scene-stop/lunakit-frame-control.md) §2.1–§2.3 / [LunaKit RE `re-batch2/scene-stop/hitstop.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/scene-stop/hitstop.md) §1.1

### 24.7 Speedupとdesyncの可能性

[実装からの推定]

HakoniwaSequence updateをN回進めても、async file I/O、別thread、GPU、audio、OS/system tick等が必ずN倍進むとは限らない。これによりloading付近でspeedup再生と1x再生がdesyncする可能性はmechanism上あり得る。各subsystemを個別に証明したわけではない。

[Game code 1.0.0] game logicで実時間（`nn::os::GetSystemTick`）を読むのは `KickStone` 初期化、ムーン取得state生成、TimeBalloonの待機、`al::initRandomSeedByTick`、World resource loader、audio level検出だけで、CPU counterの直接読みもない。**hitstop・ポーズ・デモ等のframe単位timerはspeedupでもずれない**。 system tick以外に、日時（RTC）を読む経路もある（植木鉢、§30.2.2）。

一方、BGMの拍を読む処理（`al::isTriggerBeat` / `isTriggerMeasureTop` / `getCurBeat` / `BgmBeatCounter`）の利用者に、2Dコイン（`Coin2DCityDirector`）、`CandlestandBgmDirector`、`SessionMusicianBgmController`、`RhyhtmInfoWatcher`、`IndicatorDirector`、NPCダンス等のBGM同期animation、Marioの効果音制御がある。[Game code推定] 拍がaudioの実再生位置から来る場合、speedup・slow・コマ送り・処理落ちでgame frameと拍の対応が変わり、拍依存objectの再現性に影響し得る（拍の取得元は未確認）。

元ソース: [LunaKit RE `re-batch2/scene-stop/lunakit-frame-control.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/scene-stop/lunakit-frame-control.md) §3（注意点3・4） / [LunaKit RE `re-batch2/scene-stop/README.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/scene-stop/README.md) 「LunaKit で使うときの要点」10

### 24.8 TAS frameとgame更新回数の対応

[Current code `735cb18` + Game code 1.0.0]

- LunaKitは全sceneのscene更新の**直前**にscriptを進め、入力をcontrollerへ直接書く（TASが持つcontrollerではHID由来の上書きを止める）。したがって入力はそのframeのactor更新で使われる。
- counterは開始時 −1 で、scene更新ごとに+1。**`FRAME F` のcommandは開始後 F+1 回目のscene更新で適用される**。[Game code推定/実機未計測] scriptが `FRAME 0` から始まる場合、開始後最初のscene更新ではcommandがなく、trigger/releaseは0、hold/stickは開始前の実入力が残る（1更新の遅れ）。

| 状況 | TAS frame |
|---|---|
| Stage中（ゲームのポーズ、マップ、デモ、hitstopを含む） | 1更新ごとに+1 |
| LunaKit Stage Pause | 進まない |
| ロード中（生存sceneなし） | 進まない |
| ロード画面（TitleMenuScene LoadWait） | 進まない |
| 国移動演出scene（オデッセイ移動、ワープ穴、墜落デモ）、タイトルメニュー | **進む** |

- `GO` を `FRAME G` に置くと、旧stageは FRAME G の入力で最後のactor更新をして遷移し、**新stageの最初のactor更新に FRAME G+1** が使われる。同一stage内のロードはcounterが止まるのでずれない。
- **国移動演出の間はcounterが進み、その長さは読み込み時間で変わる**（§29.9）ので、国をまたぐ区間は入力位置がずれ得る。
- hitstop中もTAS frameは進むが、その入力はMarioに読まれない（§29.6）。

元ソース: [LunaKit RE `re-batch/frame-loop/tas-frame-mapping.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/frame-loop/tas-frame-mapping.md) §2.1–§2.3 / [LunaKit RE `re-batch/frame-loop/frame-loop.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/frame-loop/frame-loop.md) §3

### 24.9 TP後のMarioの状態

LunaKitのTP（STAS `TPMARIO`、actor list、scene reload等）は、Marioを一時的にdemo puppet状態にして位置・回転を書き、puppetを解除する。STAS commandはそのframeのscene更新より前に実行されるので、TPはそのframeのMario処理より前に完了する。puppet開始/終了でゲーム側に起きること:

（ここでいうpuppetは demo puppet（`startDemoPuppetable`、Marioのstateは `Demo`）。土管・乗り物などがMarioを掴む `PlayerPuppet`（stateは `Bind`、Decomp PR #1316）とは別で、TP・`/demo` はBindを使わない。Bind中の挙動は§29.8。）

[Game code 1.0.0]（`PlayerActorHakoniwa::startDemoPuppetable` / `endDemoPuppetable`）

| 項目 | TP後 |
|---|---|
| velocity | **0** |
| 外力（moving platform慣性等） | **残る**。次の移動で加算されるので、動くplatform上のTPでは1f以上流され得る [Game code推定]。補助関数も触らない [Game code 1.0.0]（下記） |
| state | 足元 **7**（`GravityMove`）以内に地面があれば **Wait**、なければ **Fall**。bind中はBind、水中はSwim |
| 直前のstate（Jump/GP等） | 終了処理が走ってWait/Fallへ |
| 衝突結果 | 2回reset（地面・壁・天井とも「接触なし」）。**旧位置から新位置への掃引（sweep）は起きない** |
| 着地扱い | Waitで開始した場合は連続接地数が「継続中」扱いで始まり、**着地反応（isJustLand）は起きない**。Fallで開始した場合は空中で数え直されるので普通に着地扱いになる [Game code推定]。collider側 [Game code 1.0.0]: puppet解除の直後は連続接地frame数が2で、Fallで開始しても次の衝突計算でそのまま接地すれば着地扱いにならない（下記）。stateの反応は [Game code推定] |
| Cap jump / 高さ制限（CapActionHistory） | **reset**（空中で再びCap jump可能） |
| Wall jump履歴 | **reset** |
| 被damage後の無敵時間 | **reset**（capture開始デモ中のcaptureを除く）RE裏付け: 差異（下記。以前の「capture中を除く」より狭い） |
| 投げた帽子 | capture中でなければ帽子の行動を取り消して戻す（[Game code推定] → 詳細: `HackCap::cancelCapState` を試す。成功するのはSpinAttack / Catch等の一部のnerveだけで、飛行中の帽子は取り消されない [Game code 1.0.0]、下記） |
| 持ち物 | 放す |
| Combo counter | 0 |
| 連続Jump chain | 直接は触らない。Waitなら猶予が進み10fで消える、Fallなら次frameでclear [Game code推定]。補助関数も触らない [Game code 1.0.0]（下記） |
| camera | puppet処理はcameraを触らない。通常の追従で新位置へ動く |
| capture中 | capture対象へdemo開始の通知を送る（checkpoint warp中は転送通知）。多くのcaptureは自分でcaptureを終える。受け付けなければMario側が強制解除 [Game code 1.0.0]（下記） |

rotを指定しないTPでは向きがそのまま残る。

**puppetを使わない位置の書き換え** [Game code 1.3.0] / 現象は[実行log 1.3.0]

- 上の表の「衝突結果2回reset・掃引なし」の正体は `rs::resetCollision` → `PlayerCollider::onInvalidate` である。接地・壁・天井までの距離を未接触（−100000）に戻し、**現在の位置と姿勢を「前の位置」にコピー**し、接触cacheを消す。 RE裏付け: 一致（1.0.0）。
- RE裏付け: 一致（1.0.0、[Game code 1.0.0]、`PlayerCollider::onInvalidate`）。地面・壁・天井と足の矢印の3つの枠を −100000、押し出し量を0にし、**前回の位置 = 今の位置、前回の大きさ = 今の大きさ、前回の姿勢 = 今の姿勢の行列**にする。したがって次の衝突計算は位置の掃引も**姿勢の回転の掃引もしない**。連続接地frame数は **2** にする。
- `al::setTrans` だけで位置を書き換えたときの「旧位置から新位置への掃引」は、1.0.0では `PlayerCollider::collide` の前処理の掃引（前回の衝突後の位置 → 今の位置、刻み幅 `min(0.99 × 形の刻み幅, 35)`、§20.9）にあたる。RE裏付け: 一致（[実行log 1.3.0] の観測と同じ動き）。
- 着地扱い [Game code 1.0.0]（collider側）: `endDemoPuppetable` は最後にもう一度resetするので、puppet解除の直後は連続接地frame数が2。次の衝突計算で接地すれば3になり `isJustLand`（== 1）にならない。接地しなければ0になり、その後の着地で1になる。したがって **Fallで開始しても、puppet解除の次の衝突計算でそのまま接地したときは着地扱いにならない**。— 元ソース: [PlayerCollider::onInvalidate](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L2772-L2826) / [collide の前処理の掃引・連続接地](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L3107-L3157)
- この処理を通さずに `al::setTrans` だけで位置を書き換えると、次の衝突計算が **旧位置から新位置への掃引** になり、間にある壁で止められる（エミュで観測）。汎用の `al::offCollide` / `onCollide` は、MarioのPlayerColliderには実質効かない。
- [Game code推定] puppetを使わない場合はMarioのstateがそのまま続く。reset直後の1 frameは未接地なので、地面の上でも落下の姿勢になりうる。pole・壁・ledgeにつかまっている最中だと、stateが元の場所へ引き戻しうる。動く足場との接続（`PlayerConnector`）はresetで切れないので、次のframeに足場の移動量で引っ張られうる。いずれも未検証。
- capture中のactorの速度を外から書き換えても効かない。capture対象は毎frame自分で速度を作り直す（Moon Jump実装時のエミュ観測）。

元ソース: [smo-practice-3 全体レビュー（Fable、resetCollisionの中身）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/re_review_full_fable_2026-11-25.md) / [smo-practice-3 全体レビューfix C（S11・G17）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/re_review_full_fix_C_2026-11-25.md) / [smo-practice-3 全体レビュー依頼（壁に止められた件）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/REVIEW_REQUEST_2026-11-25_full.md)

```cpp
// PlayerActorHakoniwa::endDemoPuppetable（抜粋）
endPlayerPuppet();                                         // PlayerCapActionHistory::clearLandLimit など
if (bind中) { /* sendMsgBindKeepDemoEnd */ al::setNerve(this, &NrvBind); return; }
if (rs::updateJudgeAndResult(mJudgeInWater[0])) { al::setNerve(this, &NrvSwim); return; }
rs::resetCollision(mCollider);                             // 接触なし・前回位置 = 現在位置（旧位置からのsweepなし）
mCollider->updateCollider(gravity * GravityMove);          // 重力方向へ 7 だけ試しに衝突計算（移動量は捨てる）
if (rs::isCollidedGround(mCollider)) { al::setNerve(this, &NrvWait); /* EDemoEndTrigger */ }
else                                 { al::setNerve(this, &NrvFall); }
rs::resetCollision(mCollider);
```

[Game code 1.0.0]（`PlayerActorHakoniwa::startDemoPuppetable` / `startPlayerPuppet` / `endDemoPuppetable` / `endPlayerPuppet`、`PlayerSpinCapAttack::tryCancelCapState`、`HackCap::cancelCapState`）

```cpp
// startDemoPuppetable（抜粋）
if (持ち物あり) carry->startReleaseDemo();
if (capture中) {
    if (hackKeeper->mIsHackDemoStarted) { startPlayerPuppet(); return; }   // Demo nerveにしない
    checkpoint warp中 ? sendMarioCheckpointFlagWarp() : sendMarioDemo();
}
startPlayerPuppet();  setNerve(Demo);

// startPlayerPuppet（抜粋）
if (!capture中) spinCapAttack->tryCancelCapState();   // HackCap::cancelCapState → 成功なら帽子をかぶせる
bindKeeper->cancelBindByDemo();  demoActionFlag->reset();  wallActionHistory->reset();
if (!(capture中 && mIsHackDemoStarted)) damageKeeper->reset();   // 無敵時間を0に
equipment->cancelEquip();  hackCap->startPuppet();  setVelocityZero();
```

- **無敵時間のreset**: 飛ばされるのは「capture中」全体ではなく、**capture中かつcapture開始デモ中**（`PlayerHackKeeper` の `mIsHackDemoStarted`。メンバー名はdecomp masterのheaderの並びから当てた [Game code推定]）だけ。通常のcapture中のTPでも無敵時間は0になる。RE裏付け: 差異（表の旧記述「capture中を除く」より狭い）。
- **capture開始デモ中のTP**: `startDemoPuppetable` はpuppetの開始処理だけを行い、MarioのnerveをDemoにしない。`endDemoPuppetable` もpuppetの終了処理の直後に戻り、Bind / Swim / Wait / Fall の判定をしない（§27.3）。
- **投げた帽子**: 取り消し（`HackCap::cancelCapState`）が成功するのは、帽子が `SpinAttack`・`Catch` のnerveにいるとき、または `ThrowStay` でMarioから200以内かつ分離プレイ用のflag条件を満たすときだけ（nerve名は Decomp PR #1415 の同関数との対応。構造は1.0.0のdecompileと一致）。**飛んでいる途中の帽子（Throw・Brake・Return等）はこの関数では取り消されない**。取り消した場合は帽子を隠してMarioにかぶせる。puppet中の帽子は `HackCap::startPuppet`（puppet中の印を立てるだけ）以降、帽子側の処理に任される [未RE]。
- **外力・連続Jump chain** [Game code 1.0.0]: `startPlayerPuppet` / `endPlayerPuppet` / `endDemoPuppetable` は `PlayerExternalVelocity` も連続Jumpのcounterも直接触らない。`startPlayerPuppet` が呼ぶ無名の補助関数は2つで、どちらも**2人プレイの帽子の分離状態と帽子のmodelの表示**だけを扱う。`0x420438` は分離プレイ中か・帽子を投げられるか・天井の高さなどから分離用のflag（`PlayerSeparateCapFlag`）を決め直し、`HackCap::updateSeparateMode` を呼び、帽子のlocal offsetを補間する。`0x42983c` はflagに合わせて帽子のmodelを外す（`forceCapOff`）か、かぶせる（`putOnCapPlayer`）。**`PlayerExternalVelocity` と連続Jumpのcounterには触らない。** `startPlayerPuppet` 本体がほかに0にするのはcombo counter（表の「Combo counter 0」）と、colliderの部品の2つの値（意味は未確認）だけである。したがって表の「外力: 残る」「連続Jump chain: 直接は触らない」は、補助関数を含めて成り立つ（その後の流れ方・消え方は [Game code推定]）。
  元ソース: [LunaKit Ghidra 1.0.0（`startPlayerPuppet`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L32808-L32885) / [LunaKit Ghidra 1.0.0（分離flagを決める無名関数 `0x420438`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L7549-L7628) / [LunaKit Ghidra 1.0.0（帽子modelの表示 `0x42983c`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L7929-L7962)

- **capture中** [Game code 1.0.0]（代表例で確認。全captureは網羅していない）: 送るのは `sendMarioDemo`（checkpoint warp中は `sendMarioCheckpointFlagWarp`）だけである。`sendMarioDemo` はcapture対象へ `HackMarioDemo` を送り、**対象が受け付けなかったら、続けて `CancelHack` を送ってcaptureを強制的に終える**（それも受け付けなければhit reactionだけ出す）。受け付けたcapture対象の多くは、その場で**自分からcaptureを終える**:

  | capture | `HackMarioDemo` を受けたとき |
  |---|---|
  | Goomba（`KuriboStateHack`） | `endHack`（塔の場合は指定位置から）、modelを隠す |
  | Lava Bubble（`Bubble`） | effectを消して `forceEndHack` |
  | Fork（`HackFork`） | `endHack`、`HackEnd` actionで揺れ戻る |
  | `Megane` | 主観cameraを終え、`endHack`、modelを隠して速度0 |
  | `KaronWingStateHack` | `Damage` へ移って消える（`kill`） |
  | 文字（`AnagramAlphabetCharacter`） | `endHack` |

  ほかに `Bros`・`Bull`・`Byugo`・`CarryMeat`・`Gamane`・`Gotogoton`・`Hosui`・`Imomu`・`JugemFishing`・`Kakku`・`Killer`・`KuriboWing`・`PackunFire`・`Pukupuku`・`Senobi`・`Tank`・`TRex`・`Tsukkun`・`Wanwan`・`ElectricWire`、bossの `Koopa`・`BossKnuckleHand` が `isMsgHackMarioDemo` を見る（Tankの解除処理は下記）。**したがってTP（§27.3）やデモがcapture中に始まると、通常はcaptureが解除される**。capture開始デモ中だけは `sendMarioDemo` を送らない（上の `startDemoPuppetable`）。解除後のMarioの状態は各captureの `endHack` の引数による [Game code推定]。
  元ソース: [LunaKit Ghidra 1.0.0（`PlayerHackKeeper::sendMarioDemo`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L51238-L51265) / [LunaKit Ghidra 1.0.0（Goomba `KuriboStateHack::receiveMsg`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_capture.c#L76803-L77013) / [master Bubble.cpp L461–L465](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Enemy/Bubble.cpp#L461-L465) / [master HackFork.cpp L234–L240](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/MapObj/HackFork.cpp#L234-L240) / [master Megane.cpp L310–L318](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Enemy/Megane.cpp#L310-L318) / [master KaronWingStateHack.cpp L214–L218](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Enemy/KaronWingStateHack.cpp#L214-L218)

  [Game code 1.0.0] **Sherm（`Tank`）の解除位置**。`TankStateHack` は `HackMarioDemo`・`CancelHack`・`HackMarioDead` で同じ解除処理を通る。Tankの位置を P、姿勢から求めた上方向を U とすると、P + 50U から上へ250uの線分で衝突を調べる。衝突点 H があれば、Tankと衝突点の中点 `(P + H) / 2` を `endHackFromTargetPos` に渡す。衝突がなければ位置指定なしで `endHack` を呼ぶ。解除後のMarioの最終座標とstateは [未RE]。

  元ソース: [Tankの参照と姿勢](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_capture.c#L101154-L101194) / [解除要求と位置判定](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_capture.c#L101474-L101556)

  [Game code 1.0.0] **ほかのcaptureでのデモ開始**。`HackMarioDemo` と自分で解除する `CancelHack` で、位置・向きの指定が変わる対象がある。表は受信側が渡す引数を示す。解除後のMarioの最終姿勢・速度・stateは [未RE]。

  | capture（受信処理） | デモ開始時の指定と違い |
  |---|---|
  | [PackunFire](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_capture.c#L83822-L83863) | 本体の上方向 U と世界の上方向 Y が `isParallelDirection(U, Y, 0.01)` を満たせば `endHack`。それ以外は `makeQuatFrontUp(U, Y)` で作った姿勢と U を `endHackTargetQuat` に渡す |
  | [RadiconNpc](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_capture.c#L152224-L152239) | 保持する姿勢をY軸まわりに180°回し、元の前方向の逆ベクトルとともに `endHackTargetQuat` へ渡す。続けて `RadiconCar::endHackMove` |
  | [Senobi](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_capture.c#L96461-L96523) | デモ・死亡では `endHack`。自分で解除すると `calcBodyPos` の胴体位置を `endHackFromTargetPos` に渡す |
  | [Byugo](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_capture.c#L10136-L10180) | デモ・死亡では `HackOff` を開始して `endHack`。自分で解除すると方向指定または位置・方向指定を使う |
  | [Bros](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_capture.c#L5449-L5455)・[CarryMeat](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_capture.c#L10909-L10923)・[Gamane](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_capture.c#L20693-L20718)・[Killer](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_capture.c#L64880-L64899) | 位置・方向指定なしの `endHack`。Brosはその後モデルを隠し、CarryMeatは解除前に `reset` する |

元ソース: [bulk `startDemoPuppetable` L32772–L32805](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L32772-L32805) / [bulk `startPlayerPuppet` L32808–L32885](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L32808-L32885) / [bulk `endDemoPuppetable` L32910–L32960](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L32910-L32960) / [bulk `endPlayerPuppet` L32963–L33007](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L32963-L33007) / [bulk `tryCancelCapState` L65759–L65776](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L65759-L65776) / [bulk `HackCap::cancelCapState` L17125–L17165](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L17125-L17165) / [PR #1415 `HackCap::cancelCapState` L863–L884（1.0.0 decompileと構造一致）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L863-L884) / [master `PlayerHackKeeper.h` L126–L144（メンバーの並び）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerHackKeeper.h#L126-L144)

元ソース: [LunaKit RE `re-batch2/player-physics/teleport.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/teleport.md) §1–§4 / [LunaKit RE `re-batch2/scene-stop/demo.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/scene-stop/demo.md) §4

### 24.10 TASの巻き戻しとセーブ

LunaKit `port/smo130`（SMO 1.0.0 / 1.3.0 共通実装）では、目標TAS frame以前で再入場できる最新のチェックポイントからsceneを作り直し、目標まで入力を再生する。再入場できない到着地点は飛ばして前の記録へ戻る。Restart Sceneは現在frame以前のチェックポイントからそのまま再生を続ける。

| 保存対象 | 再現に必要な処理 |
|---|---|
| セーブ本体 | ゲームの `GameDataFile::tryWriteByByaml` と `al::ByamlWriter` でメモリ上に書き出し、`tryReadByamlData` で読み戻す。 |
| `TempSaveData` | `setPlayingFileId` で両方の一時データが消える。国間移動で入れ替わる2組のworld・scenarioと、world / minigame / scenario別のobjectのstage名・IDを退避する。 |
| その他の実行時状態 | コイン数・HP・最大HP増加状態を別に記録する。入力もhold・trigger・release・repeatとrepeatの待ち時間を戻す。乱数は§30.8参照。 |

**ショップの後の再入場**

ショップでムーンや最大HPのハートを買うと、同じstageに入り直す。その時に出る開始イベントは、購入の種類で決まる [Game code 1.0.0]。

| 購入の種類（`rs::setShopStatus...` が書く値） | 入り直した時のイベント（`ShoppingWatcher::init`） |
|---|---|
| 0（なし。着替えで入り直した時もこの値） | 着替えの後（`ShoppingWatcherStateWear`） |
| 1 ムーン / 2 ムーン10個 | ムーン購入の後 |
| 3 最大HPのハート | ハート購入の後 |

イベントが出るのは、開始位置のIDがショップのobjectと一致し、ミスからの再開でない時だけ。購入の種類は `StageScene::init` の終わりで0に戻り、セーブ本体（`GameDataFile`）には入っていない。

このため、開始位置だけを戻して入り直すと、ムーン購入の後が着替えの後のイベントに変わり、動けるようになるframeがずれる。LunaKit `b952a81` のReload Sceneがこれに当たる。森の国のTASでは、本来3565fで動き出すところが3435fになり、演出中で効かないはずの入力が効いて位置がずれた [実行log 1.3.0、1回]。どのイベントが出たかは、コードと利用者の観察（開始のイベントが変わった）による。

元ソース: [ShoppingWatcherの開始イベント（1.0.0）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_mapobj.c#L155326-L155366) / [購入の種類の書き込み（1.0.0）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_scene.c#L32708-L32726) / [消去（1.0.0）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_scene.c#L29038-L29046) / [LunaKit の入場状態と巻き戻し](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/32a73ec2ff16c0dfe0e0a4053315aa03f6918878/src/smo-tas/Checkpoint.cpp) / [セーブ関数の版別対応](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/32a73ec2ff16c0dfe0e0a4053315aa03f6918878/syms/rewind.sym)

### 24.11 シナリオ開始カメラの復元

[Game code 1.3.0] `GameDataFile::isPlayScenarioCamera` は開始カメラを再生済みかどうかを実行時のバイト列で判定する。`resetScenarioStartCamera` で記録が消えるため、セーブを読み直しても元の入場時と同じ分岐になるとは限らない。

元ソース: [LunaKit の入場状態と巻き戻し](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/32a73ec2ff16c0dfe0e0a4053315aa03f6918878/src/smo-tas/Checkpoint.cpp) / [版別の実行時データ](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/32a73ec2ff16c0dfe0e0a4053315aa03f6918878/include/compat/Layout.h)


### 24.12 LunaKitの使い方（TAS再生の手順と注意）

[Current code]（LunaKit `port/smo130`、SMO 1.3.0）+ [実測 1.3.0]（このrepoの作業での経験）

**scriptの置き場所と読み込み**

- STASは SD の `smo/tas/scripts/` に置く（yuzu なら `<yuzuのデータフォルダ>/sdmc/smo/tas/scripts/`）。TSV-TAS-2で `python3 tsv-tas.py -s in.tsv out.stas` と変換する（§27）。`-sdm` にすると、毎frameの入力を書いた `out.stas-debug.csv` と行番号の対応表も出る。
- TASウィンドウの `Scripts` 一覧から選ぶと読み込まれ、`Loaded Script:` に名前が出る。`Detect File Changes` を付けておくと、ファイルを置き換えたときに読み直す。一覧に出ないときは `Refresh Directories`。
- TSVの先頭に `$stage` / `$scenario` / `$entrance` を書くと、Start時にそのstage（・scenario・入口）へ移ってから再生が始まる。書かなければ今いる場所からそのまま始まる。

**再生**

- `TAS`（再生）・`Record`（入力の記録）・`Replay`（記録の再生）のcheckboxで始めるものを選び、`Start`。止めるのは `End All`。状態は `TAS is running (今のframe/全frame)` と出る。
- `Speed Mult`（1〜10）で早送り。早送りの注意は§24.2〜24.7。
- `Absolute Joystick` はstickの向きをcamera基準でなく絶対の向きで解釈する（§26）。scriptが前提にしているかどうかに合わせる。
- `Stage Pauser` の `Toggle Scene Pause` / `Advance Frame` でsceneを止めてコマ送りできる。ただしhitstopのcounterは止まらない（§29.6）。
- `Rewind to Frame` は途中のframeまで巻き戻して入力を再生し直す（§24.10）。

**状態を見る**

- `Info Viewer` の `Player` タブに、State・State Nrv・NRV-Step・Anim（今のframe/全frame）と、Dead・Demo・Grounded の印が出る。デモ中は `Demo` に印が付き、Marioの処理が止まっていればNRV-StepとAnimのframeが進まない（§25.2.2のPeople Room V2で、止まりの原因がMoonのデモだと分かった方法）。
- `Normal` / `Observed` を開くと位置・速度が出る（§29.3）。

**気をつけること（実測で困ったこと）**

- **マップやポーズを開いたままStartしない。** マップが開いたままだとsceneが止まった状態でTAS frameだけが進み、最初からずれる。前の再生の最後にマップが開いて終わることもあるので、Startの前に画面を確認する。
- **同じ名前のscriptが既にあるときは、上書きしたか確かめてから流す。** 置き換えに失敗したまま流すと、古いscriptが再生される（ファイル名を変えるのが安全）。
- **`Always Manually Skip Cutscenes` は、scriptを作った時と同じ設定にする。** `Settings` の項目で、既定はOFF。ONにすると、演出を初めて見るかどうかの判定5つ（演出全般、シナリオ開始カメラ、国の紹介カメラ、ムーンロックを開けた後、初めてのcapture）が常に「初めて」になる。演出の出方とスキップの操作が変わるので、設定が違うとずれることがある。ONの時に2DSSの実験で使ったスキップは ＋ → ＋ → A。
- **国をまたぐ `$stage`**: SMO 1.3.0では、別の国のsubstageへのSTAS GOで固まっていた。`274f72e` で、移る前に行き先の国（`mCurrentWorldId`）を設定するよう直した。この修正の前のbuildでは、行き先の国にいる状態からStartする。
- smo-practice（Practice Mod）用のnx-TAS scriptはそのままでは同じ動きにならない（motionの扱いが違う、§25.2.2）。

元ソース: [LunaKit TASウィンドウ](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/274f72e/src/devgui/windows/WindowTAS.cpp) / [演出スキップの設定](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/b952a81/src/devgui/settings/DemoSettingsHooks.cpp) / [国をまたぐSTAS GOの修正](https://github.com/Asitano-Syuyaku/Lunakit-private/commit/274f72e)

### 24.13 yuzu MCPでLunaKitとゲームを操作する

[Current code]（eden-tas `feat/mcp-control`、yuzu v1.0.0 fork + LunaKit `port/smo130`）+ [実測 1.3.0]

エージェントがyuzuとLunaKitを非対話で操作し、毎frameの値を記録するための仕組み。yuzuの中の制御server、MCP bridge（`tools/yuzu-mcp/`）、LunaKitの命令の受け口（mailbox）の3つでできている。

**準備**

- yuzuの設定（Debugging）で `mcp_control_enabled` を有効にする（port既定 26765、`127.0.0.1` だけで待つ、同時接続1本）。serverは起動のたびに `<yuzuのデータフォルダ>/mcp-control.json` にportと認証tokenを書き、bridgeはそれを読んで接続する。tokenは表示・記録しない。
- bridgeを登録する: `claude mcp add --transport stdio yuzu-mcp -- "$PWD/tools/yuzu-mcp/server.py"`。bridgeはemulatorの起動・停止をしない。yuzuは人が起動する（複数起動しない）。
- 人がいつでも操作を取り戻せる: hotkey「Take Control from Agent」（既定 `Ctrl+F10` / `Home+ZR`）。取り戻している間、エージェントの入力は `taken_over` で断られる。

**主なtool**

| やりたいこと | tool | 注意 |
|---|---|---|
| TSVをSTASに変換して置く | `tas_build` → `tas_deploy` | 同じ名前があると `already_exists` で失敗する（`overwrite=true` か別名）。失敗したまま `start` すると古いscriptが流れる |
| scriptを流す・止める | `yuzu_lunakit_start`（`name` で先に読み込む）/ `yuzu_lunakit_end` | |
| 状態を見る | `yuzu_lunakit_status` | TAS frame・Marioの位置・速度・向き・state・stage・scenarioなど |
| stage移動・TP | `yuzu_lunakit_go` / `yuzu_lunakit_teleport` | `go` はmailboxの経路で、上の国またぎ修正（STAS GO）の対象外 |
| 画面を見る | `yuzu_screenshot` | `crop` で Info Viewer だけ切り出すと読みやすい。一時停止中は撮れないことがある |
| 毎frameの値を記録 | `yuzu_watch_add` → `yuzu_watch_export` | 下の「記録の取り方」 |
| メモリを探す | `yuzu_pause` → `yuzu_scan_start` / `refine` / `results` | 検索は一時停止中だけ（`needs_pause`） |
| 読む・書く・固定 | `yuzu_mem_read` / `yuzu_mem_write` / `yuzu_freeze_*` / `yuzu_pointer_chain` | アドレスは `"main+0x..."` の形も使える |
| 直接入力 | `yuzu_input`（`steps`）/ `yuzu_input_release` | TAS再生中は `busy` で断られる |
| scene停止・コマ送り | `yuzu_lunakit_scene_pause` / `yuzu_lunakit_scene_advance` | |

**記録の取り方（TASの毎frameの位置を比べる）**

- mailboxの場所は**yuzuを起動するたびに変わる**（例: `0x82482b10`、`0x828f7b10`）。`yuzu_lunakit_status` の `address_hex` から毎回計算する。mailbox内のoffset: TAS frame u32 `+0x1B4`、位置 f32[3] `+0x2E0`、速度 `+0x2EC`、向き `+0x2F8`、state名 char[64] `+0x310`（先頭8byteを u64 でwatchすると区別に使える）、heartbeat `+0x1A8`。
- `yuzu_watch_add` で上のアドレスを登録してから `start`。終わったら `yuzu_watch_export`（JSONL形式で出力、1行1表示frame）。
- exportには**前の再生の分も入っている**。TAS frameが0に戻るところで区切り、最後の再生だけを使う。`since` は表示frameではなくsampleの番号。大きく取るときは `limit` を増やす。
- 計画（debug CSV）と記録を比べるときは、記録の方が1frame後ろにずれる（`tas_compare` の既定 `frame_offset` +1、bridge README）。

**つまずきやすい点**

- 値に2^53を超える整数（u64の検索値など）を渡すと `invalid_argument`。十進の文字列で渡すか、u32の下半分で探す。
- 命令はゲームが一時停止中だと送れない（`needs_running`）。`status` は一時停止中も読める。
- yuzuが落ちた後や接続が変になったときは、yuzuを起動し直すとmailboxを探し直す。

元ソース: [yuzu-mcp bridge README](https://github.com/Asitano-Syuyaku/eden-tas/blob/5322ddcbd9/tools/yuzu-mcp/README.md) / [mailbox 版2の仕様](https://github.com/Asitano-Syuyaku/eden-tas/blob/5322ddcbd9/docs/yuzu-v1.0.0/mcp/P3_LUNAKIT_MAILBOX.md) / [制御serverの仕様](https://github.com/Asitano-Syuyaku/eden-tas/blob/5322ddcbd9/docs/yuzu-v1.0.0/mcp/P1_CONTROL_SERVER.md)

---

## 25. STAS input injection

### 25.1 Controller

[Current code]

STAS `CONTROLLER` commandではinteger stickを:

`float = int / 32767.0f`

で`NpadController::mLeftStick / mRightStick`（基底 `sead::ControllerBase` のメンバー）へ直接書く。

buttonsはSTAS bitflagからsead controller maskへ変換し、`Trig / Release / Hold`も再構成する。

STAS実行中はhookした`NpadController::calcImpl_()`のoriginalをskipするため、physical controller readingに上書きされにくい。

#### 25.1.1 ゲーム本来のcontroller処理とSTASとの差

[Game code 1.0.0] 実機経路のゲーム側処理:

- スティック: `int / 32767.0f` の後、**長さが1を超えたら単位円へ縮める**。**ゲーム側のdeadzoneは無い**（軸ごとのclampも無い）。例: `(32767, 32767)` → `(0.70711, 0.70711)`、`(16384, 0)` → `0.50002`。
- Marioの「移動入力あり」はスティック長 **0.1以上**。
- スティック方向ボタン（メニュー等が使うLStick Up/Down/Left/Right bit）: 8方向・各45°。**hold 0.9 / release 0.7** のヒステリシス（seadの既定 0.5 / 0.25 はSMOでは上書きされる）。
- trigger = 今押していて前フレーム押していない、**release = 前フレーム押していて今フレーム離した（1回だけ）**。repeatは押して30f目から毎フレーム。
- ボタン対応: Plusは Plus と Start の両方、Minusは Minus のみ。

[Game code 1.0.0] releaseを使うゲーム処理は1Pでは2つだけ: **Chain Chomp capture の地上待機（Y/Xを離すかA/Bでジャンプ）** と **Bowser capture のアニメ制御**。**Marioの可変Jumpはreleaseではなくholdで判定する**。`isReleaseJump` 系には呼び出し元が無い。

[Current code + Game code推定] STAS（LunaKit）との差:

| 項目 | ゲーム本来 | STAS |
|---|---|---|
| スティック長 | 1でclamp | clampなし。`(32767,32767)` は長さ√2のまま渡る |
| release | 離したフレームに1回 | `buttons & prev`（両フレームで押している間ずっと立ち、離したフレームには立たない）。旧TAS playerとの互換で維持 |
| スティック方向bit | floatスティックから毎フレーム | CONTROLLER commandのあるフレームは立たない |
| repeat | 同フレームのholdから | 1f遅れ |

- STASでY/Xをholdし続けると、Chain Chomp待機中は「Y/X release」が毎フレーム成立する。実機と逆に近い挙動なので、Chain Chomp/Bowser captureのrelease依存の入力はSTASと実機で結果が変わりうる。Marioのmovementには影響しない。
- 斜め最大入力（√2）は実機で到達できない。§25.3のlegality議論では「STAS integer pairは長さ1以下に収める」ことを前提にする。
- [Game code 1.0.0]（`PlayerInputFunction::getMoveInputStick`）この関数は**再clampしない**。`al::getLeftStick(port)` をそのまま返す（例外: 2人プレイで1本持ちJoy-Conのとき、特定の引数でXをholdしている間は0）。したがってSTASの√2はここではそのまま渡される。
- [Game code 1.0.0]（`PlayerInput::calcMoveInput` → `calcMoveInputImpl`）後段の処理で**長さは1に収められる**。`calcMoveInputImpl` は生のスティック値（`getMoveInputStick`、再clampなし）をカメラ基準の3Dベクトルへ変換した後、**スティックの長さ `L` を `min(L, 1)` にし、`L < 0.1` なら0ベクトル**にして、変換後のベクトルをその長さに正規化する。2D区間（`calcHoldMoveInput2D` 等）でも同じ処理を通る。

    ```cpp
    // PlayerInput::calcMoveInputImpl（3D、抜粋）
    stick = getMoveInputStick(port);                 // STASなら長さ√2もそのまま
    v     = stick.x * camSide + stick.y * camFront;  // 重力に垂直な面へ射影した基底
    L     = min(|stick|, 1.0);
    if (L < 0.1) v = 0; else v = v * (L / |v|);      // 長さを L にそろえる
    snapWallAlongInput(v); snapAreaInput(v);         // 壁沿い・エリアの入力補正
    ```

  - Run（`PlayerActionGroundMoveControl::updateNormalMove`）・空中移動（`PlayerActionAirMoveControl`）・captureの `rs::calcHackerMoveVec` / `addHackActorAccelStick`（§8.11.1）の移動入力はこの `calcMoveInput` の結果なので、**`r` は最大1で、Runの目標速度は最大14**。STASの `(32767, 32767)` でも約18.6にはならない。RE裏付け: 一致（実機と同じ「長さ1でclamp」がPlayer側でも行われる）。
  - 一方、生のスティック値をそのまま使う判定もある。`PlayerInput::isMoveDeepDown`（長さ > 0.8。Sideflip等、§3.11）、`isMove`（長さ ≥ 0.1）、Spin入力（`al::SpinInputAnalyzer` へ生の値を渡す、§7.1）、`getMoveInputRaw` / `getStickMoveRaw`（captureの `rs::calcHackMovePower` など）。閾値判定は閾値との比較なので、√2は「閾値を超えやすい」以上の差を生まない。SpinInputAnalyzerが長さを閾値以外に使うかは §7.1 の判定式による。
  - 元ソース: [bulk `calcMoveInputImpl` L52451–L52657](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L52451-L52657) / [bulk `calcMoveInput` L53540–L53554](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L53540-L53554) / [bulk `PlayerInput::update`（`isMove`・SpinInputAnalyzerへ生の値）L51933–L52142](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L51933-L52142) / [bulk `isMoveDeepDown` L53195–L53237](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L53195-L53237) / [re100 `updateNormalMove` が `calcMoveInput` を呼ぶ L1295–L1310](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L1295-L1310)
  元ソース: [re100 `PlayerInputFunction::getMoveInputStick` L5756–L5791](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L5756-L5791) / [re100 `updateNormalMove` L1408–L1441（`r` をclampせずに使う）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L1408-L1441)

元ソース: [LunaKit RE `re-batch/input/02_NpadController_calcImpl.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/input/02_NpadController_calcImpl.md) 「スティック変換」・「ボタン対応表」・「ctor で設定するスティック閾値」 / [LunaKit RE `re-batch/input/03_Controller_calc.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/input/03_Controller_calc.md) 「updateDerivativeParams_」・「getStickHold_」 / [LunaKit RE `re-batch/input/05_al_input_functions.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/input/05_al_input_functions.md) / [LunaKit RE `re-batch/input/06_tas_injection_comparison.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/input/06_tas_injection_comparison.md) 「比較表」 / [LunaKit RE `re-batch/player-input/TAS-quickref.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/TAS-quickref.md) §3（releaseを使う判定）

### 25.2 Motion

STAS `MOTION` commandはcurrent hakkunでaccelerometer valueとgyro angular velocityを書き、**gyro directionは任意orientationをscriptから注入せず`Matrix33f::ident`へ強制**している。したがってcurrent STAS motionを「実Joy-Conのorientation matrixまで完全再生」と解釈しない。

`JoyPadAccelerometerAddon::calc()` / `PadGyroAddon::calc()`もSTAS running中はoriginalをskip。

RE裏付け: 一致（STAS実行中は姿勢 = 単位行列、addonの `calc()` をskip）。— 元ソース: [LunaKit RE `JoyPadAccelPoseAnalyzer.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/JoyPadAccelPoseAnalyzer.md) §3 / [LunaKit RE `README.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/README.md) §7

#### Motion macroとraw STAS MOTIONを分ける

[Discord current-tool clarification / MrKatzenGaming 2026-08-11]

`m-u` / `m-d`等の**motion macroはgyroを触らず、accelerometerだけを変更**する実装だと説明されている。一方TSV/STAS format自体はaccel・gyro angular velocity・direction matrix fieldを持つ。

したがって:

- **raw STAS MOTION data** = formatとしてgyro/accelを保持できる。
- **current motion throw macro** = accelerometer preset中心で、gyro orientationを物理的に振るmacroではない。

両者を「motion input」と一括りにしない。

> **差異:** [Current code] 2026-09同期のTSV-TAS-2（`tsv-tas.py`）の非nx-tasモードのmotion macroは**加速度と角速度の両方**を書く（例 `m-u` = accel (0,3,0)・angular velocity (−3,0,0)、`m-d` = accel (0,3,0)・angular velocity (3,0,0)）。上の「accelerometerだけ」という発言がどの実装（nx-tasモード／LunaKit側／旧版）を指していたかは未確認 [要再検証]。ゲーム側では振りの向きは角速度だけで決まるので、加速度だけのmacroでは `m-u` と `m-d` を区別できない（§25.2.1）。

#### 25.2.1 ゲームの振り判定（JoyPadAccelPoseAnalyzer）

[Game code 1.0.0]

振り判定はMario用（1P）と2P Cappy用の2系統があり、Mario用の閾値は **peak 1.3 / rise 0.2**（クラス既定値 1.6 / 0.2 をPlayerInputが上書き）。

強さ:

```text
w = R · a              // R = 姿勢行列（列 side/up/front）、a = 加速度
m = |(1.5·w.x, w.y + 1, 1.5·w.z)|
avgM = mの6f移動平均    d = 2·(avgM − 前フレームのavgM)
```

`+1` は重力（静止時 w.y ≈ −1）の打ち消しと読める [Game code推定]。実機の静止状態では m ≈ 0。

片手の振り（左/右それぞれ）:

- 立ち上がりフラグ: 前フレームの d が **0.2** を超えたら立ち、以後 d > 0 の間維持。
- **振り成立 = フラグが立っている ∧ 今フレームの d ≤ 0（avgMのピーク）∧ avgM ≥ 1.3**。
- したがって振りはavgMのピークで**1fだけ**真になる。

両手の振り: 加速度センサーが**2個以上**のときだけ判定する。片手がピーク条件を満たし、もう片手がフラグ付きで avgM ≥ 1.3 なら成立。両手の振り方向の内積 > 0（なす角90°未満）なら「同方向」、cos110°未満なら「逆方向」（逆方向系は1.0.0のゲーム内で実質未使用 [Game code推定]）。センサーが1個のときは左右が同じセンサーを読むので左右の片手判定が同時に立ち、両手判定は不成立。

**振りが成立するかは加速度だけで決まり、振りの向きは角速度（gyro）だけで決まる。** 向き = 角速度の6f平均 `(−ω.y, −ω.x)` を姿勢のロール角で回して正規化したもの。

向きの長さが0.001未満なら向きは (0, 0) になり、その振りは向きなしの片手投げ（ボタン投げのように直進、投げフレームは7）になる（§8.0「角速度がほぼ0の振り」）。

[Game code推定] STASでは姿勢 = 単位行列なので:

```text
m   = |(1.5·ax, ay + 1, 1.5·az)|
dir = normalize(−gy, −gx)          // gは角速度、x>0 = 右, y>0 = 上
```

- 加速度 `(0,0,0)` で m = 1。静止フレームが `(0,0,0)` の状態から1fだけ加速度を入れる場合、立ち上がり `(m−1)/3 > 0.2` → m > 1.6、ピーク `(5+m)/6 ≥ 1.3` → **m ≥ 2.8** が必要。直前6f以内に別のmotionがあるとこの閾値は変わる。
- 静止フレームの加速度が `(0,−1,0)`（実機風の重力）だと基準 m = 0 になり、下のmacroはどれも不成立。**macroは静止値 `(0,0,0)` が前提**（TSV-TAS-2の既定accelは `(0,0,0)`）。

現行TSV-TAS-2 macroの値（`tsv-tas.py`）とゲーム式での再現結果（30f静止後にframe 10で1fだけ入力、センサー2個）:

| macro | accel（左[/右]） | gyro角速度（左[/右]） | m | 成立 | 判定 | 方向 |
|---|---|---|---:|---:|---|---|
| m-u | (0,3,0) | (−3,0,0) | 4 | 11 | 左手 | 上 |
| m-d | (0,3,0) | (3,0,0) | 4 | 11 | 左手 | 下 |
| m-l | (−3,0,0) | (0,2,0) | 4.61 | 11 | 左手 | 左 |
| m-r | (3,0,0) | (0,−2,0) | 4.61 | 11 | 左手 | 右 |
| m-uu / m-dd | 両手 (0,3,0) | 両手 (∓2,0,0) | 4 | 11 | 両手同方向 | 上 / 下 |
| m-ll / m-rr | 両手 (∓3,0,0) | 両手 (0,±2,0) | 4.61 | 11 | 両手同方向 | 左 / 右 |

- **macroを入れた1f後に1fだけ成立**する。
- 連続2fのmacroは1回扱い（後のフレームの1f後に成立）。1f空けると2回成立。
- センサー1個扱いなら片手macroでも左右両方が立ち、Cap Throwでは片手の横振り・上振りが両手扱いへ格上げされる（8.2.1）。LunaKit `port/smo130` は `8a54aa6` 以降、左右2組のaddonが取れれば個数を2・Joy-Con 2本持ちとしてゲームに渡す [Current code]。ゲームが実際に2個と認識するかは未実測。

```cpp
// JoyPadAccelPoseAnalyzer::update 冒頭（立ち上がりフラグ。mHist1 は前フレームの calcHistory の結果）
thrL = mIsSwingLeft ? 0 : mSwingBorder.y;          // rise 0.2。立った後は 0（d > 0 の間維持）
mIsSwingLeft = thrL < histL.mHist1;                // mHist1 = 2·(avgM − 前のavgM)
// 判定（右手も同形）
bool isSwingLeftHand() const {
    return mIsSwingLeft && histL.mHist1 <= 0       // 上昇が止まった = avgMのピーク
        && histL.mHist0 >= mSwingBorder.x;         // peak 1.3（PlayerInput ctor の setSwingBorder(1.3, 0.2)）
}
```

元ソース: [LunaKit RE `JoyPadAccelPoseAnalyzer.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/JoyPadAccelPoseAnalyzer.md) §1.1・§2.1–§2.6 / [LunaKit RE `re-batch/analyzer/queries.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/analyzer/queries.md) / [LunaKit RE `re-batch/analyzer/sim_result_default.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/analyzer/sim_result_default.md) （macro表の再現） / [LunaKit RE `re-batch/analyzer/sim_result_dev1.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/analyzer/sim_result_dev1.md) （センサー1個） / [LunaKit RE `re-batch/player-input/PlayerInput.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/PlayerInput.md) §2

#### 25.2.2 smo-practice（Practice Mod）のTAS motionとの違い

[Current code: smo-practice（MonsterDruide1）438922e] smo-practice のTAS Script Player（nx-TAS形式。1.0.0・1.3.0で動く）は、motionを**ボタンで表し、振り判定を通さずに結果を直接書く**。TAS再生中は `JoyPadAccelPoseAnalyzer::update` を呼ばず（`motionUpdate` で置き換え）、そのframeに次のボタンが押されていれば、振りのflag（`mSwingLeft` / `mSwingRight` / `mSwingAny`）、振りの向き（`mAccel…Vel`）、履歴（`hist0` 1.4・`hist1` −0.5）を書く。

| nx-TASのボタン | TSV-TAS-2の名前（nx-tasモードの変換） | smo-practiceでの振り | 向き |
|---|---|---|---|
| L＋十字上 | `m-u` | **右手** | 上 |
| L＋十字下 | `m-d` | **右手** | 下 |
| L＋十字右 | `m-r` | **右手** | 右 |
| L＋十字左 | `m-l` | 左手 | 左 |
| Lだけ | `m` | **右手** | 上 |
| 十字上・下・左・右だけ | `m-uu` / `m-dd` / `m-ll` / `m-rr` | 両手 | 各方向 |

「Old Motion Mod」（menuのTAS）を有効にすると、Lは向きに関係なく右手・上になる。

LunaKit（STAS）のmotionは加速度・角速度を書いてゲームの振り判定に任せる（§25.2・§25.2.1）。そのため、同じnx-TASのscriptをTSV-TAS-2で変換しても、次の2点で同じ動きにならない。

- **遅れ**: smo-practiceは押したframeに振りが成立する。STASは振りが入力の**1f後**に成立する（§25.2.1）ので、motionを1f前に置く必要がある（VCの「TSV-TAS (Lunakit)」出力が自動で行う、§29.18）。振りを成立させたいframeの直前が、sceneが止まっているframe（ヒットストップなど、Marioの位置が変わらないframe）だと、1f前に置いたmotionが止まっているframeに入って振りにならない。ずらさなければ振りにはなるが、1f遅れる。この場合はSTASでは再現できない [推定: 止まっているframeの間は振り判定が進まないと読める。1回の比較からの推定]。
- **手**: TSV-TAS-2（非nx-tasモード）の片手macroは左手の加速度を書く（`m-u` = 左手 accel (0,3,0)、§25.2.1）。smo-practiceでは同じ名前の多くが右手になる。片手の振りでは、曲がる向きと量は振りの**方向**で決まる（§8 の MCCT、Appendix E [Game code 1.0.0]）。どちらの手で振ったかでも変わるという指摘は未決着（§8 [Discord観測]）。右手の振りはmacroではなく、右手の加速度・角速度を直接書けば作れる（例: 右手・上 = `ar(0;3;0)` と `gr(0;0;0;-3;0;0)`。`gr` は (pitch; yaw; roll; 角速度x; 角速度y; 角速度z)）。こちらは変換で直せる [要再検証: ゲームで未確認]。

[実測 1.3.0] People Room V2（Xiivler・Intral、smo-practice用nx-TAS script）を、smo-practiceとLunaKitで流し、毎frameの位置を比べた。smo-practiceの2回の再生は完全に一致した。LunaKit版（nx-TASをTSVへ変換。frame番号はLunaKitの方が1大きい）は次のとおり。

| LunaKit版の作り方 | 一致したframe | 最初のずれ |
|---|---|---|
| motionを全部1f前に置く | 302まで | 303: 空中CTが起きない（302の直前、152〜301はMoonが出るデモでMarioが止まっていた） |
| motionをずらさない | 67まで | 68: 地上での両手の振り（`m-rr`）が1f遅れ、Rollの向き替えの代わりにCTになった |
| 1f前に置き、直前が止まっている振りだけずらさない | 302まで | 303: CTは起きるが1f遅れ、Facingも違う（smo-practice −49°、LunaKit 352°） |
| 上と同じで、片手の振りを右手（`ar`・`gr`）にする | 302まで | 303: 左手のときと全く同じ（CTが1f遅れ、Facing 352°） |

Facingのずれも1fの遅れから来ている。このscriptではstickが振りと同じ1frameにしか入っておらず、smo-practiceではそのframeにCTが始まってstickの方（−49°）を向くが、1f遅れたSTASではCTの開始時にstickがもう離れている。手の違いは変換で直せるが、sceneが止まった直後のframeに振りを成立させることは、今のSTASのmotionではできない。smo-practice用のscriptを完全に同じように再生するには、LunaKit側にsmo-practiceと同じ「振りの結果を直接書く」motionが必要 [未実装]。

[実測 1.3.0 / Game code 1.0.0] この止まりはヒットストップではなく、人を踏んだジャンプ（`JumpNpcTrample`）の途中で始まる**Moonが出るデモ**（150frame）。

- [Game code 1.0.0] 振り判定（`JoyPadAccelPoseAnalyzer::update`）は `PlayerInput::update` からだけ呼ばれ、`PlayerInput::update` は `PlayerActorHakoniwa::movement` の先頭で条件なしに呼ばれる。デモ中の `StageScene::exeDemoNormal` は全actorを動かす `ExecuteDirector::execute` ではなく `al::updateDemoActorForPauseEffect`（デモに登録したactorだけ）を使う。
- [実測 1.3.0] デモ中のMarioはNRV-Step 22・アニメ 21/54 のまま進まない（Info ViewerのDemoに印が付く）。デモ中のframeに入れた振りは、判定に一度も読まれずに消える（上の表の1行目）。
- [実測 1.3.0] デモの直前のframe（LunaKitのrow 149〜152のどこか1つ）に振りを入れても、デモ明けにCTは起きなかった。判定の状態がデモをまたいで残るなら起きるはずなので、デモの前後でどこかがリセットされていると考えられる [未解決: 判定のメモリを直接は見ていない]。
- [推定] したがって、デモ明けに振りを成立させる最も早い方法は、デモ明けの最初のframeに振ることで、CTはLunaKitの「ずらさない」版と同じframe（smo-practiceより1f遅い）になる。実機のJoy-Conでも同じで、smo-practiceのこの振りは実機では作れないtimingの可能性が高い。

元ソース: [smo-practice `motionUpdate`（TAS中の振りの直接書き込み）](https://github.com/MonsterDruide1/smo-practice/blob/438922e/source/main.cpp#L308-L420) / [TSV-TAS-2 の motion macro](https://github.com/Asitano-Syuyaku/TSV-TAS-2-GUI/blob/aeced01/tsv-tas.py#L1013-L1085)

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

[Current code `735cb18` + Game code 1.0.0] `/demo true` は `startDemoPuppetable`、`/demo false` は `endDemoPuppetable` を直接呼ぶ。TP（`/tp`）も内部で `startDemoPuppetable` → 位置設定 → `endDemoPuppetable` を同じframe内で行う。

- `/demo true` 中もStageSceneは通常プレイのままなので、Marioのmovementと入力読み取りは走り、state machineだけがDemo（中身なし）で止まる。これがMarioを動かさずに入力をbufferできる理由と整合する。[Game code推定]
- [Game code 1.0.0] 例外: **capture開始デモの最中**（capture直後の演出）に `/demo true` / TPを使うと、`startDemoPuppetable` はnerveをDemoにせずに戻り、`/demo false` / TP終了の `endDemoPuppetable` もWait / Fall等の判定をしない（§24.9）。この区間ではstateが止まらない。— 元ソース: [bulk `startDemoPuppetable` L32772–L32805](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L32772-L32805) / [bulk `endDemoPuppetable` L32910–L32960](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L32910-L32960)

- [Game code 1.0.0] capture中（capture開始デモの最中を除く）に `/demo true` / TPを使うと、capture対象へ `HackMarioDemo` が送られ、通常はcaptureが解除される（§24.9 の「capture中」の追記）。

- **`/demo false` とTP直後のstateは、その位置でのBind / Swim / Wait（接地）/ Fall（非接地）判定で決まる**（§29.8）。TP前のaction stateは引き継がれない。
- puppet開始で持ち物は離される。puppet終了で `PlayerCapActionHistory::clearLandLimit` が呼ばれる。
- commandはそのframeのactor更新の前に適用されるので、state変更はそのframeのMario更新から反映される。[Game code推定]

元ソース: [LunaKit RE `re-batch2/player-physics/teleport.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/teleport.md) §1–§4 / [LunaKit RE `re-batch2/scene-stop/demo.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/scene-stop/demo.md) §4 / [LunaKit RE `re-batch/frame-loop/tas-frame-mapping.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/frame-loop/tas-frame-mapping.md) §2.1

### 27.4 2P switching

[Current code]

`tryStartScript()`はscriptのplayer count / 2P flagとsceneのSeparatePlay modeを比較し、必要ならcontroller connectionとSeparatePlay modeを切り替える処理を持つ。したがって**2024年の「1P/2PをTAS途中で切れない」認識はcurrent toolにはそのまま当てはまらない**。

ただし1 script内で任意frameに1P<->2P modeを何度もtoggleするfeatureとは別問題。script start時のauto setupとして理解する。

### 27.5 EOF edge

commandがlast durationの「直後index」にだけ置かれ、後続frameが存在しない場合にcommandが読まれないedgeが報告された。final frame commandにはfollow-up frameを置く方が安全な場合がある。

[Current code `735cb18`] LunaKitはscript headerのframe数までのFRAMEしかcommandを読まず、最終frameのcommandを適用した同じ更新でscriptを終了する。header frame数を超える位置のcommandは実行されない。

#### 27.5.1 既知の不具合と仕様の議論（2026-08〜10）

[Discord観測]（Harrison 2026-08-24 `1541299403950661683`、PlacidMink 2026-08-24 `1541281970934259794`、StarlessCat 2026-10-01 `1555244947656151063` `1555245026299224083` `1555245124483551274`、psyGamer 2026-10-25 `1563846997436534867`、Xiivler 2026-10-25 `1563927540676952235` `1563927554975473817`、2026-10-29 `1565388812279091243` `1565389046543425648`、psyGamer 2026-10-29 `1565389543564116029`、StarlessCat `1565389546533818411`）

- entranceを指定したstage開始で、entrance名の最初の3〜4文字が読み飛ばされる。先頭に文字を足すと動く（Harrison、2026-08時点）。
- script開始のたびに約5%でgameがcrashする（PlacidMink、2026-08時点）。
- 新しいSTAS commandはscriptのどこにでも置ける。stage warp（`go` 系）だけはscriptの先頭に限る（StarlessCat）。
- 空行が1 frameの待ちになるTSV仕様は、Xiivler自身も「後悔している」が、既存のscriptが使っているので変えない。
- 2026-10-29時点で、psyGamerは開始時の変数（`$is2p`、`$title` など）をdeprecatedにした（まだ動く）。Xiivlerは `$independent_gyro` の完全削除と、gyroの向きを直接操作しなくなったのでgyro構文の一部の削除を提案した。StarlessCatは「gyroはまだ不安定なので構文は残すべき」と反対した。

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

[Game code 1.0.0] orientation（姿勢行列）がゲームで使われる場所:

1. 振りの強さ m の計算で、加速度をworld系へ回して重力を打ち消す（25.2.1）。
2. 姿勢からロール角（Joy-Conを持つ傾き）を求め、振り方向を画面上の上下左右に合わせて回す。ロール角は [0,360) の度数でも公開され、**Motorcycle（scooter）のride操作**がこれを読む。

加速度・角速度・姿勢の座標変換（nn → ゲーム）は `C(v) = (−v0, v2, v1)`。横持ち単体Joy-Conでは別の並べ替えになる。姿勢軸ごとの回転履歴を取る機構（PoseAxisDir）はクラス内に存在するが、**Playerでは無効化されていて1.0.0では使われない**。

[Game code推定] 現行STASは姿勢を単位行列に固定するのでロール角は常に0。**Motorcycleの傾け操作のようにロール角を読む処理は、現行STAS MOTIONでは再現できない**。振りの成否・向きは加速度と角速度だけで決まるので、姿勢固定の影響はロール補正の有無に限られる。

[Game code 1.0.0] capture側の振り利用: 左右方向（振り方向のx符号）を読むのはTsukkun・Hosui・Yukimaru等、左右の手を区別するのはKoopaCapのパンチ・Sphinx ride・Bros・Pukupuku・CornBoy（右のみ）・IceClimber。一般のcapture中の振りは左右どちらの手でも同じ判定。

[Decomp PR #1241 / Matching] `al::isPadConnectedJoyPadDouble()`（Joy-Con 2本持ち）で入力の経路が変わるcapture入力:

| 関数 | 2本持ち | それ以外 |
|---|---|---|
| `isTriggerFlutter(t)` | **左右両方のJoy-Conを同じframeに振る**（ボタンでは出ない） | メインコントローラーの振り、**または A/B・X/Y のtrigger** |
| `isTriggerIceClimberClimbLeft/Right` | 左手/右手の振り | ZL / ZR |
| `isTriggerIceClimberFall` | jump または action のtrigger | jump のtriggerのみ |
| `getPoleJumpPadAcceleration` | 2本目（index 1）の加速度 | メインコントローラーの加速度 |

RE裏付け: 一致（[Game code 1.0.0]）。表の5関数は 1.0.0 のdecompile（`rs::isTriggerFlutter` ほか）でも同じ分岐になっている。Joy-Con 2本持ち（`al::isPadConnectedJoyPadDouble`）なら、Flutterは2本の加速度でそれぞれ振り（`isShakePadAcceleration` の index 0 と 1）、IceClimberの左右は左手 / 右手の振り、IceClimberFallはjump または action、PoleJumpは2本目の加速度。それ以外は、Flutterはメインコントローラーの振り か jump / action のtrigger、IceClimberの左右はZL / ZR、Fallはjumpだけ、PoleJumpはメインコントローラーの加速度。Decomp PR #1241 の実装と一致する。— 元ソース: [bulk `rs::isTriggerFlutter` L113225–L113261](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L113225-L113261) / [bulk `getPoleJumpPadAcceleration` L113345–L113366](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L113345-L113366) / [bulk `isTriggerIceClimberClimbLeft` L113369–L113389](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L113369-L113389) / [bulk `isTriggerIceClimberFall` L113415–L113436](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L113415-L113436)

STASでどのコントローラー種別として扱われるかで、これらの関数の入力手段が変わる。— 元ソース: [PlayerHackInputFunction.cpp L373–433](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1241/files/src/Util/PlayerHackInputFunction.cpp#L373-L433)

これらを使うcapture [Game code 1.0.0]: `rs::isTriggerFlutter`・`isTriggerIceClimberClimbLeft/Right`・`isTriggerIceClimberFall`・`getPoleJumpPadAcceleration` を呼ぶ処理は、1.0.0のdecompile（Player・HackCap・rs、Enemy・capture、MapObj・Item、Boss、Scene・System、al）とdecomp masterのsourceのどこにも無い。decompの関数一覧にも `Flutter`・`IceClimber`・`PoleJump` という名前のclassは無い。**製品版のcaptureからは使われていない入力関数（開発中のcaptureの名残）である可能性が高い** [Game code推定]。decompileしていない範囲（Npc・Layout・関数にされていない小さなアドレス）が残るので断定はしない。
元ソース: [LunaKit Ghidra 1.0.0（`rs::isTriggerFlutter`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L113225-L113263)

元ソース: [LunaKit RE `JoyPadAccelPoseAnalyzer.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/JoyPadAccelPoseAnalyzer.md) §1.1・§2.4（ロール角と方向） / [LunaKit RE `re-batch/input/04_addons.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/input/04_addons.md) 「JoyPadAccelerometerAddon::calc」・「PadGyroAddon::calc」（座標変換 C(v)） / [LunaKit RE `re-batch/analyzer/users.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/analyzer/users.md) §2（capture側の利用者） / [LunaKit RE `re-batch/analyzer/PoseAxisDir.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/analyzer/PoseAxisDir.md) （PlayerInputでは無効）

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

### 29.5 状況別: 何が止まり何が進むか

[Game code 1.0.0] Stage中は、ポーズ・マップ・デモ・hitstopの間も scene更新（`Scene::movement`）と `StageScene::control` は毎frame走る。変わるのはactor更新の範囲だけ。ロード中だけは生存sceneがなくscene更新自体が呼ばれない。

| 状況 | scene更新 | Mario | 一般actor（敵・object） | カメラ | hitstop残り | play time |
|---|---|---|---|---|---|---|
| 通常プレイ | ○ | ○ | ○ | ○ | 減る | 加算 |
| ポーズメニュー（待機中） | ○ | × | × | ○（開始アニメ中は×） | 減る | **加算しない** |
| マップ / コレクション | ○ | × | × | × | 減る | 加算 |
| スナップショット | ○ | × | × | ○（専用） | 減る | **加算しない** |
| ムーン取得デモ（DemoEnd区間より前。§29.12） | ○ | ○ | × | ○ | 減る | 加算 |
| ムーン取得デモのDemoEnd区間（操作が戻ってから `StartStageBgm` まで、[Game code 1.0.0] §29.12。長さ約210 frame = step 90 + `ResultNormal` の `End` 120、[romfs 1.3.0] §29.12） | ○ | ○ | ○ | ○ | 減る | 加算 |
| Mario込みデモ（DemoWithPlayer系、Hack開始、ワープ等） | ○ | ○ | デモ用のみ | ○ | 減る | 加算 |
| Marioなしデモ（DemoNormal系、StageStart等） | ○ | ×（movement自体なし） | デモ用のみ | ○ | 減る | 加算 |
| 会話中（`exeTalk`） | ○ | NormalTalkは×、ほかは○ | デモ用のみ | ○（Mario込みではカメラ更新無効時を除く） | 減る | 加算 |
| hitstop中 | ○ | × | × | × | 減る | 加算 |
| amiibo touch（60 step、[Game code 1.0.0]、下の追記） | ○ | × | × | × | 減る | 加算 |
| ロード中 | **×** | × | × | × | 止まる | 止まる |

- 「つづける」後のポーズ解除は WaitDraw 3 step → menu終了アニメ完了まで End、その後Playへ戻る。

[Wiki] Pause buffering <https://smo.wiki/Pause_buffering>（rev 10958）/ Snapshot buffering <https://smo.wiki/Snapshot_buffering>: ポーズを閉じるときには**解除の遅れ（unpause delay）**があり、button入力がまだ解除中に入ってしまうことがある。**スナップショットモードの終了には遅れがない**ので、button入力のbufferにはsnapshot buffering、button無しの精密なstick操作（capless trickjump等）には遅れを準備時間に使えるpause bufferingが向く。→ code（ポーズ解除は WaitDraw 3 step + End）と一致。スナップショット終了のstep数、解除までの正確なframe数は**Wiki記載なし**。

- スナップショット中は表示が30fps（VBlank間隔2）になるが、logic 1回 : draw 1回は変わらない。frameの数え方は同じで、実時間あたりのframe数が半分になる（`setVBlankWaitInterval`）。
- **デモ・ポーズ中にもhitstopの残りが消費される**（hitstop counterはscene更新ごとに減り、sceneのstateと無関係なため）。
- ポーズ・マップ・スナップショット中はMarioが更新されないので、Marioの入力読み取り・速度・timer・buffer・Cappyはすべて止まる。HIDの入力更新だけは毎frame走るが、Marioには読まれない。
- TASでの影響: ポーズを挟んでもMarioのstateは進まないが、ゲーム側のhitstop残りとplay timeの扱いは状況で違う。ロード中のframeはscene側に存在しない。

[Wiki] <https://smo.wiki/Moon_animation_skip>（rev 11016, stub）: **Moon animation skip（MAS）**は、Moonを出すcutsceneを起こし、frame timeが再開する瞬間にcapture中のactorが死ぬ（例: Lava Bubbleが地面に当たる、Cheep Cheepが水外に長くいる）ことで、そのcaptureがMoonに触れているとMoon取得cutscene中にMarioが放り出され、**通常playのように操作できる**glitch。cutsceneは通常の長さから30秒以上まで延びる。cutsceneを継続させる条件は不明。code側のMoon取得デモ中の更新範囲（上表: Marioは○、一般actorは×）との関係は未RE。

- 会話デモ（DemoTalk）の更新範囲、amiibo touch・skip guideのstep数は次のとおり。

  [Game code 1.0.0]:
  - **amiibo touch**: 通常プレイ中にamiiboが読まれる（`AmiiboFunction::isTriggerTouchAmiiboAll`）と、sceneは `Amiibo` nerveへ移る [Game code推定: `exePlay` が移す先のnerveと `exeAmiibo` の対応]。`exeAmiibo` は **60 step** 続き、その間は帽子の装着位置の更新とeffect・振動・描画だけを回す（`updateKitListPrev` / `updateKitListPost`）。**Mario・一般actor・cameraは更新されない**（ポーズと同じ扱い）。報酬の種類（ハート・コイン・無敵など、§29.7.1）に関係なく同じ60 stepである。play timeは加算される（`isIgnoreAddPlayTime` はスナップショットとポーズだけ）。
  - **skip guide**: guideが出る条件は「デモがskip可能（`isDemoEnableSkip` / `isEnableSkipDemo`）で、world mapのwipeが開き終わっている」こと。初めて見るデモは、さらにguideを出すための入力（`rs::isTriggerAppearSkipGuide`）が要る。**skipを受け付けるのは、guideのlayout（`PlayGuideSkip`）が `Appear` animationを終えて `Wait` に入った後**で、かつ sceneのwipeが開き終わっていて、`rs::isTriggerDemoCancel`（+。Joy-Con 2本の分離プレイでは条件により−）が押されたとき。初めて見るデモは確認（`ConfirmSkip`）へ、それ以外は即skipへ進む。guideがskip可能になるまでのframe数はこの `Appear` animationの長さで決まり、コードに数値は無い。
    [romfs 1.3.0]（`LayoutData/PlayGuideSkip.szs` の `layout.lyarc` 内 `anim/PlayGuideSkip_*.bflan` の `pai1` の frameSize。`LocalizedData/<言語>/LayoutData` には `FontData.szs` しか無いので、`initLayoutActorLocalized` でも layout 本体は `LayoutData` のもの）: `PlayGuideSkip` の `Appear` animationは **8 frame**（`End` も8 frame、`Wait` は0 frameの静止）。guideの nerve は「`Appear` の再生が終わったら `Wait`」なので（`PlayGuideSkip::exeAppear`）、**guideが出てから約8 frame後に skip（+）を受け付け始める**。guideが出たframeを数えるか、layoutの更新とsceneの判定のどちらが先かで ±1 frame ずれうる [Game code推定]（`LayoutActor` の更新順は decomp・Ghidra 出力に無い）。初めて見るデモは、この前に guide を出す入力（`isTriggerAppearSkipGuide`）が要るので、その入力から数えて約8 frame。
    元ソース: romfs（1.3.0）`LayoutData/PlayGuideSkip.szs` の `anim/PlayGuideSkip_Appear.bflan` / [master PlayGuideSkip.cpp L47–L56](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Layout/PlayGuideSkip.cpp#L47-L56) / [master LayoutActionFunction.cpp L69–L74（`isActionEnd`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Layout/LayoutActionFunction.cpp#L69-L74)
  - **DemoTalk** [Game code 1.0.0]。`tryChangeDemo` は会話をまとめて `DemoTalk` に振り分ける。実際の更新範囲は `StageSceneStateTalk::exeTalk` が毎frame選ぶ。**NormalTalkではMarioのmovementが止まり、それ以外の会話では動く**。後者はプレイヤー前処理・movement・装飾・後処理を含むが、操作できるかは別の判定。どちらも通常の敵・objectの更新リストは回さず、デモ用actorとステージスイッチディレクターを更新する。Giant Wander Boss戦開始時は「波」も先に更新する。

    `StageScene::exeDemoTalk` の初回には、フラグが立っていれば `updateKit` と `updateGraphicsPrev` だけを呼んでフラグを下ろし、会話stateを進めずに戻る分岐がある。会話中にMoon取得やリスト表示などの別stateに移った区間には、上の `exeTalk` のルールを適用しない。

    元ソース: [会話への入口と更新リスト本体](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L28811-L28965) / [会話ごとの切り替え](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_scene.c#L54835-L54999) / [デモ更新関数](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L87745-L87786)

  元ソース: [LunaKit Ghidra 1.0.0（`StageScene::exeAmiibo`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_scene.c#L30937-L30970) / [LunaKit Ghidra 1.0.0（`exePlay` のamiiboでの遷移）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_scene.c#L30717-L30726) / [LunaKit Ghidra 1.0.0（`tryAppearSkipDemoLayout`・`tryStartSkipDemo`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_scene.c#L52600-L52704) / [master PlayGuideSkip.cpp L47–L56](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Layout/PlayGuideSkip.cpp#L47-L56) / [master SceneUtil.cpp L817–L825（`updateKitListPrev` / `Post`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Scene/SceneUtil.cpp#L817-L825)

元ソース: [LunaKit RE `re-batch/frame-loop/frame-loop.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/frame-loop/frame-loop.md) §2.2–§2.3 / [LunaKit RE `re-batch2/scene-stop/pause-menus.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/scene-stop/pause-menus.md) §2 / [LunaKit RE `re-batch2/scene-stop/lunakit-frame-control.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/scene-stop/lunakit-frame-control.md) §2.1 / [LunaKit RE `re-batch2/scene-stop/hitstop.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/scene-stop/hitstop.md) §3

### 29.6 ヒットストップ（scene stop）

[Game code 1.0.0] 攻撃hit等でsceneを数frame止める仕組みは `al::SceneStopCtrl`（`{stop, delay}`）1つだけで、要求元はHitReaction（actorごとのBYML `ActorHitReactionCtrl` の `StopSceneFrame` / `IsStopSceneForHitEffect`）だけ。delayは `IsStopSceneForHitEffect` なら2、それ以外は0。下の主なactor・bossの抜粋はdelay 2。全件の照合ではdelay 0も4件ある。

- 残りはscene更新1回ごとに1減る（delayが残っていればdelayから）。sceneのnerve（ポーズ・デモ）と無関係に減る。
- 停止中に別の要求が来ても加算されず、`max(残り, N)` に延長されるだけ。

[Game code推定]（更新規則からの計算、実機計測なし）

| 要求 | 要求frame F | 停止するframe | 停止frame数 |
|---|---|---|---|
| `StopSceneFrame=N`, delay 0 | フル更新 | F+1〜F+N−1 | **N−1** |
| `StopSceneFrame=N`, delay 2 | フル更新 | F+2〜F+N+1（F+1は通常） | **N** |

停止中の更新（[Game code 1.0.0] `rs::updateNormalStateExcludeGraphics`）:

| 対象 | 停止中 |
|---|---|
| Mario・敵・object、collision、area、カメラ、クリッピング | 停止 |
| Marioの入力読み取り（`PlayerInput::update`） | **停止**（Marioのmovementが走らないため） |
| HID入力更新、`StageScene::control`、layout、振動、play time | 進む |
| ポーズ・マップ・stage遷移・デモ開始の判定 | 判定しない |
| スナップショットモード | 停止中でも開始できる |

- [Game code推定] **hitstop中のframeに入れたtriggerはMarioに読まれずに失われる**。holdは解除後にholdとして読まれる。TASではhitstop中のframeの入力は無駄になる前提で組む。
- 実際にactorが止まるのはStageSceneが通常プレイ（またはミス・ワープ終端など通常更新を使うstate）のときだけ。デモ・ポーズ中はcounterが減るだけで止まらない。
- TASでの影響: hitstop中もゲームのframeは進むので、LunaKitのTAS frameも1ずつ進む。hitstop明けに必要なtriggerは、解除後の最初の通常更新frameに置く。LunaKitのStage Pause・コマ送りはhitstop counterを止めないため、hitstop中にpauseすると再生とずれ得る（§24.6追記）。
[romfs 1.3.0]（`ObjectData/PlayerActorHakoniwa.szs`・`MarioCapCommonInfo.szs`・`Kuribo.szs` の `ActorHitReactionCtrl.byml`）`StopSceneFrame` を持つreaction:

| actor | reaction | `StopSceneFrame` | 停止frame数（delay 2） |
|---|---|---:|---:|
| Mario | `踏みつけヒット`（敵を踏んだとき）/ `踏みつけヒット[2D]` | 2 | **2** |
| Mario | `泡復帰開始` | 3 | **3** |
| Cappy | `帽子ヒット` / `帽子反射ヒット` | 2 | **2** |
| Goomba | `吹き飛びヒット[硬直]` | 2 | **2** |

- [romfs 1.3.0 / Game code 1.0.0] 上の4 reactionは、どれも `IsStopSceneForHitEffect: true` を持つ（`StopSceneDelayFrame` というキーはそもそも無い）。1.0.0 の `al::HitReactionKeeper::start` は `StopSceneFrame ≥ 1` のとき `stopScene(ctrl, StopSceneFrame, IsStopSceneForHitEffect << 1)` を呼ぶ（delay は `IsStopSceneForHitEffect ? 2 : 0`。ctor は `StopSceneFrame`（int）と `IsStopSceneForHitEffect`（bool）を BYML から読む）ので、**delay 2 の行が当てはまり、停止frame数は `StopSceneFrame` そのまま**。敵を踏んだとき・Cappyが当たったとき・Goombaを吹き飛ばしたときの hitstop は **2 frame**（要求frame F の次のframe F+1 は通常どおり更新され、F+2・F+3 が止まる）、泡からの復帰開始は3 frame [Game code推定: どのreactionがどの場面で呼ばれるかは名前からの推定]。`StopSceneDelayFrame` が無くてもdelay 0ではないので、1 frameにはならない。
  元ソース: [LunaKit Ghidra 1.0.0（`HitReactionKeeper::start` の `stopScene`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_alphys.c#L84468-L84471) / [LunaKit Ghidra 1.0.0（ctor が `StopSceneFrame`・`IsStopSceneForHitEffect` を読む）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_alphys.c#L84635-L84636)
- Goombaの踏まれ・capture開始（`憑依開始`）・帽子での吹き飛びには `StopSceneFrame` が無い。要求が重なっても `max` なので、Goombaを踏んだときの停止は Mario 側の2 = **2 frame**。
- 他の敵・objectのreaction [romfs 1.3.0]（`ObjectData/<表のarchive>.szs` の `ActorHitReactionCtrl.byml`。MASTER に名前が出る actor・主な capture 対象・boss に絞った。全件は下記）: **この抜粋で `StopSceneFrame` を持つ reaction はすべて `IsStopSceneForHitEffect: true`（delay 2）で、停止frame数 = `StopSceneFrame`**。どれも要求の2 frame後（F+2）から止まる。

  | actor（archive） | reaction | `StopSceneFrame` = 停止frame数 |
  |---|---|---:|
  | Mario（`PlayerActorHakoniwa`） | `踏みつけヒット` / `踏みつけヒット[2D]` | 2 |
  | Mario | `泡復帰開始` | 3 |
  | Cappy（`MarioCapCommonInfo`） | `帽子ヒット` / `帽子反射ヒット` | 2 |
  | Goomba（`Kuribo`） | `吹き飛びヒット[硬直]` | 2 |
  | Frog（`Frog`） | `[初キャプチャーデモ用]帽子ヒット` | 4 |
  | Lava Bubble（`Bubble`） | `金網通過` | 2 |
  | Pokio（`Tsukkun`） | `突きヒット` / `突きヒット[敵]` / `突き反射攻撃成功` | 3 |
  | Cheep Cheep（`Pukupuku`） | `命中` | 1 |
  | `Wanwan` | `吹き飛びコリジョンヒット` | 10 |
  | `WanwanBig` | `吹き飛びコリジョンヒット` / `吹き飛び連続コリジョンヒット` | 10 / 3 |
  | Sherm（`Tank`） | `ヒップドロップされた` | 10 |
  | `Chorobon` | `帽子通過` | 1 |
  | `TRex` | `小ジャンプ両足着地` | 1 |
  | `MoonRock` | `ヒット` | 3 |
  | `Koopa` | `バリア破壊` / `ダメージ` / `ダメージとどめ` / `壁衝突` | 3 / 5 / 2 / 4 |
  | `BreedaWanwan` | `ブリーダにヒット` / `帽子飛ばされ` | 10 / 3 |
  | `CapThrower` | `踏まれ` / `反撃中：帽子くらい` / `反撃中：踏まれ` | 8 / 4 / 7 |
  | `Stacker` | `踏まれ` / `背中踏まれ` / `帽子飛ばされ` | 10 / 10 / 2 |
  | `BombTail` | `帽子反射[ゲートキーパー]` / `踏まれ` / `ダメージ` / `UFOダメージ` | 3 / 6 / 7 / 6 |
  | `BossKnuckleL` | `命中` | 20 |
  | `BossKnuckleBody` | `ダメージ` | 10 |
  | `BossForest` | `ダメージ` / `死亡` | 10 / 10 |
  | `BossMagma` | `バブルでダメージ` / `バブルで触った` | 15 / 4 |
  | `GiantWanderBoss` | `ヒップドロップ着地` / `ダメージ` | 8 / 15 |
  | `GolemClimb` | `ダメージ` / `弱点ヒット` / `命中` / `装甲壊れ(左足)` / `装甲壊れ(右足)` | 2 / 8 / 2 / 2 / 2 |
  | `BossRaid` | `ダメージ` | 10 |

  `StopSceneFrame` を持たない（hitstop を起こさない）: Bullet Bill（`Killer`）、Uproot（`Senobi`）、`HammerBros`、`Gamane`、`Fastener`、`Megane`、Tropical Wiggler（`Imomu`）、Parabones（`KaronWing`）、Glydon（`Kakku`）、Chargin' Chuck（`Bull`）、Paragoomba（`KuriboWing`）、`Byugo`、`FireBros`、`PackunPoison`、`RadiconCar`、`Jugem`、`Breeda`、`Pecho`、`Bird`、`BlockQuestion`、`BlockBrick`、`Coin`、`Shine`、`TreasureBox`、`LifeUpItem`。`ActorHitReactionCtrl.byml` 自体が無い: `KillerLauncher`、`Yoshi`、`ElectricWire`、`Doshi`、`BossKnuckleHead`、`Hosui`。

  - 表の actor 名は archive 名（Wiki の英語名は MASTER で対応が分かっているものだけ付けた）。reaction の名前から場面を読んでいるので、どのコードがいつ呼ぶかは個別には確かめていない [Game code推定]。capture 中の actor が自分の archive の reaction を使うかも未照合。
  - 要求は `max` で延長されるだけなので、同じframeに Mario の `踏みつけヒット`（2）と相手の reaction が重なれば長い方になる。
  - TAS で考慮する必要があるもの: Pokio の突き（3）、Sherm を GP したとき（10）、Chain Chomp が吹き飛んで壁などに当たったとき（10）、boss のダメージ（多くは10〜20。Koopaは5・とどめ2、GolemClimbは2・弱点8）。Bullet Bill・Uproot・Glydon・Chargin' Chuck・Hammer Bro などは hitstop を起こさない。
  元ソース: romfs（1.3.0）`ObjectData/<表のarchive>.szs` の `ActorHitReactionCtrl.byml` / [LunaKit Ghidra 1.0.0（`HitReactionKeeper::start` の `stopScene`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_alphys.c#L84468-L84471) / [LunaKit Ghidra 1.0.0（ctor が `StopSceneFrame`・`IsStopSceneForHitEffect` を読む）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_alphys.c#L84635-L84636)

**ObjectData全件の照合** [romfs 1.3.0 / Game code 1.0.0]。調査した `ObjectData/*.szs` 全3,637件のうち、588件が `ActorHitReactionCtrl.byml` を含み、84件で計178 reactionに正の `StopSceneFrame` がある。同名reactionもarchiveごとに数えた。

RE裏付け: 差異（上の抜粋での「すべてdelay 2」は全体には当てはまらない）。`IsStopSceneForHitEffect` は166件が明示的に true、4件が false、8件がキー省略。1.0.0の `HitReactionKeeper` はこのフラグを **true で初期化**してからBYMLを読む。省略時もこの既定値を使うと、174件がdelay 2、次の4件だけがdelay 0になる。

| archive | reaction | 設定 N | delay | 単独で要求した場合の停止区間（計算） |
|---|---|---:|---:|---|
| `FireBlower` | `帽子はずれる` | 6 | 0 | F+1〜F+5（5 frame） |
| `KoopaCap` / `KoopaCapPlayer` / `KoopaCapRsv` | `スピン跳ね返し[強]` | 3 | 0 | F+1〜F+2（2 frame） |
| `MoonBasementPillar` / `MoonBasementPillarBridge` | `ひび割れ1`〜`ひび割れ4`（キー省略） | 5 | 2 | F+2〜F+6（5 frame） |

例えば `FireBlower` の `ダメージ` はdelay 2で10 frame。同じactorでもreactionごとに停止開始が変わる。以下は設定値で、ゲーム内での呼び出しや、他の要求と重なった場合の実際の停止時間は未計測。

<details>
<summary>全84 archiveのreaction別設定値（178件）</summary>

表の数値は `StopSceneFrame`。注記なしは明示的なdelay 2。「省略」は `IsStopSceneForHitEffect` キーがないもの。同じ設定のarchiveを1行にまとめた。

| archive | reaction → 設定値 N |
|---|---|
| `BombTail` | `帽子反射[ゲートキーパー]` → 3、`踏まれ` / `UFOダメージ` → 6、`ダメージ` → 7 |
| `BombTailBomb` | `反射` → 2、`反射[チャンス]` → 6 |
| `BossForest` | `ダメージ` / `死亡` → 10 |
| `BossKnuckleBody` / `BossRaid` / `Joku` / `SmallWanderBoss` | `ダメージ` → 10 |
| `BossKnuckleL` | `命中` → 20 |
| `BossMagma` | `バブルでダメージ` → 15、`バブルで触った` → 4 |
| `BossRaidRivet` / `StakeLava` | `ON` → 2 |
| `BreedaWanwan` | `ブリーダにヒット` → 10、`帽子飛ばされ` → 3 |
| `Bubble` | `金網通過` → 2 |
| `CactusMini` | `コンボ4以上` / `コンボ2以上` → 3 |
| `CapSwitch` | `起動` → 5 |
| `CapThrower` | `踏まれ` → 8、`反撃中：帽子くらい` → 4、`反撃中：踏まれ` → 7 |
| `CapThrowerCap` | `踏まれ` → 3 |
| `CarryMeatSalt` | `ダメージ` → 1、`破壊` → 2 |
| `Chorobon` | `帽子通過` → 1 |
| `ChurchDoor` | `ヒット1回目` → 2、`ヒット2回目` → 3、`ヒット3回目` → 4 |
| `CollapseSandHill` | `破壊` → 4 |
| `CrystalBreakableIce` / `CrystalSmallBreakableIce` | `破壊` → 1 |
| `DonkeyKong2D` | `ダメージ` → 3、`ダウン` → 30 |
| `Donsuke` | `踏みつけヒット` → 10、`踏みつけはじめ` → 1、`刺しヒット` → 5 |
| `DoorAreaChange` | `ヒット` → 2 |
| `FireBlower` | `ダメージ` → 10、`帽子はずれる` → 6（delay 0） |
| `Frog` | `[初キャプチャーデモ用]帽子ヒット` → 4 |
| `GiantWanderBoss` | `ヒップドロップ着地` → 8、`ダメージ` → 15 |
| `GolemClimb` | `ダメージ` / `命中` / `装甲壊れ(左足)` / `装甲壊れ(右足)` → 2、`弱点ヒット` → 8 |
| `GrowFlowerBerry` / `GrowFlowerCoinBerry` | `接触` → 1 |
| `HipDropSwitch` | `ヒップドロップされた` → 1、`スイッチ押しこみ終わり` → 6 |
| `Jango` | `ヒット` → 4 |
| `KickStone` | `キック` → 2 |
| `Koopa` / `KoopaRsv` | `バリア破壊` → 3、`ダメージ` → 5、`ダメージとどめ` → 2、`壁衝突` → 4 |
| `KoopaBig` | `ヒップドロップ着地[復帰]` / `しっぽ反撃予兆` → 8、`ダメージ` → 10、`ダメージとどめ` → 15、`壁衝突` → 12 |
| `KoopaCap` / `KoopaCapRsv` | `ノックバック` → 10、`ヒップドロップつぶされ` / `クッパ左とどめパンチアタック` / `クッパ右とどめパンチアタック` → 5、`スピン跳ね返し[強]` → 3（delay 0） |
| `KoopaCapPlayer` | `ノックバック` / `クッパ左とどめパンチアタック` / `クッパ右とどめパンチアタック` → 6、`ヒップドロップつぶされ` → 5、`スピン跳ね返し[強]` → 3（delay 0）、`クッパとどめパンチ＋飛行` → 18 |
| `KoopaDamageBall` | `命中` → 4 |
| `KoopaDamageBallBomb` | `爆発` → 3、`命中` → 4 |
| `KoopaFireBall` / `KoopaFireBallRsv` / `KoopaHackFireBall` | `パンチヒット` → 2 |
| `KoopaHack` / `KoopaHackRsv` | `[初キャプチャーデモ用]帽子ヒット` → 8 |
| `KoopaHackStart` | `出現` → 8 |
| `Kuribo` | `吹き飛びヒット[硬直]` → 2 |
| `MarioCapCommonInfo` | `帽子ヒット` / `帽子反射ヒット` → 2 |
| `MofumofuHead` | `パニック開始` → 3、`ダメージ` → 7 |
| `MoonBasementFinalGate` | `柱ヒット4` → 3、`ひび割れ1` / `ひび割れ2` / `ひび割れ3` / `ひび割れ4` → 7、`ひび割れ5` / `ひび割れラスト1` / `ひび割れラスト2` / `ひび割れラスト3` / `ひび割れラスト4` / `ひび割れラスト5` / `ひび割れラスト6` / `ひび割れラスト7` / `ひび割れラスト8` → 8、`ひび割れラスト9` → 9、`ひび割れラスト9-2` → 10、`ひび割れラスト9-3` → 11、`とどめ開始` → 17、`破壊` → 13 |
| `MoonBasementGate` | `破壊` / `破壊[壁]` → 3 |
| `MoonBasementGateHard` | `破壊` → 15、`ひび割れ1` / `ひび割れ2` / `ひび割れ3` / `ひび割れ4` → 8、`ひび割れ4-2` → 9、`ひび割れ4-3` → 10 |
| `MoonBasementGatePartsA` / `MoonBasementGatePartsB` / `MoonBasementGatePartsC` | `破壊` → 5 |
| `MoonBasementPillar` / `MoonBasementPillarBridge` | `ひび割れ1` / `ひび割れ2` / `ひび割れ3` / `ひび割れ4` → 5（省略）、`ひび割れ5` → 9 |
| `MoonBasementRock` | `破壊` → 2 |
| `MoonRock` | `ヒット` → 3 |
| `PackunFireFireBall` | `炎攻撃[ひょうい]ヒット` → 1 |
| `PackunPoisonBall` | `毒攻撃[ひょうい]ヒット` → 1 |
| `PlayerActorHakoniwa` / `PlayerActorHakoniwaRsv` | `踏みつけヒット` / `踏みつけヒット[2D]` → 2、`泡復帰開始` → 3 |
| `PlayerActorYoshi` | `ヨッシー食べる` → 2 |
| `Pukupuku` | `命中` → 1 |
| `Rabbit` | `投げ物ヒット` / `接触` → 2 |
| `RocketFlower` / `RocketFlowerRsv` | `花が取れた` → 2 |
| `SneakingManCore` | `ヒップドロップ食らい` → 6 |
| `SphinxRide` | `スフィンクス突進ヒット` → 1、`スフィンクス壁突進` → 3 |
| `Stacker` | `踏まれ` / `背中踏まれ` → 10、`帽子飛ばされ` → 2 |
| `Stake` | `ON` → 4 |
| `StatueJizo` | `地蔵ドロップ` → 4 |
| `TRex` | `小ジャンプ両足着地` → 1 |
| `Tank` | `ヒップドロップされた` → 10 |
| `Tsukkun` | `突きヒット` / `突きヒット[敵]` / `突き反射攻撃成功` → 3 |
| `VolleyballBall` | `スマッシュ` → 2 |
| `Wanwan` | `吹き飛びコリジョンヒット` → 10 |
| `WanwanBig` | `吹き飛びコリジョンヒット` → 10、`吹き飛び連続コリジョンヒット` → 3 |
| `YoshiFruit` | `土管の栓引っ張り` → 10 |
| `YoshiTongue` | `ヨッシー舌ヒット` / `ヨッシー舌接着` → 2 |

</details>

元ソース: romfs（1.3.0）`ObjectData/<archive>.szs` 内の `ActorHitReactionCtrl.byml` / [1.0.0の初期値とBYML読み込み](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_alphys.c#L84581-L84636) / [停止要求時のdelay計算](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_alphys.c#L84468-L84471)
- 未解明: 停止frame数の実機計測。

```cpp
// al::SceneStopCtrl（decomp Matching、バイナリと一致）。update は al::Scene::movement の先頭で毎回1回
void SceneStopCtrl::reqeustStopScene(s32 stop, s32 delay) {   // 綴りは原文のまま
    if (mStopFrames <= 0 && mDelayFrames <= 0) mDelayFrames = delay;  // delay = IsStopSceneForHitEffect ? 2 : 0
    if (mStopFrames < stop) mStopFrames = stop;                       // 加算せず max へ延長
}
void SceneStopCtrl::update() {
    if (mDelayFrames >= 1)      mDelayFrames--;
    else if (mStopFrames >= 1)  mStopFrames--;
}
bool isStop() { return mDelayFrames == 0 && mStopFrames > 0; }
```

元ソース: [LunaKit RE `re-batch2/scene-stop/hitstop.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/scene-stop/hitstop.md) §1–§4 / [LunaKit RE `re-batch2/scene-stop/README.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/scene-stop/README.md)

**森の塔でのA入力と2f停止** [実測 1.0.0、yuzu + LunaKit]。RE裏付け: 一致（delay 2、stop 2の更新順）。ForestWorldTowerStageで、停止1f目にNpadのAがtrigger・holdともに1、2f目と解除時にはtrigger 0・hold 1だった。Marioは公開F10641〜10642で位置が止まり、F10643にSpinCapのまま移動を再開した。この例ではAの押し始めが停止に重なり、押し続けてもJumpに移らなかった。停止を要求したactorは未特定。

[実行log 1.3.0] 同じ塔の再走では、Aのtriggerは1.0.0と同じ公開F10640の行で立ち、F10641でJumpに入った。stop / delay が2 / 2になったのはF10644（1.0.0はF10638）。Marioの公開座標はJump中のF10647〜10648に2f止まった。両走で停止時期に6fの差があったが、同じactorが停止を要求したかは未確認。

元ソース: [1.3.0の停止・入力・Cappy座標](research/forest-tower-hitstop-130.csv) / [森の塔の計測条件とframeの対応](research/forest-tower-entry.md#100の停止カウンターとa入力の実測) / [停止カウンターと入力の実測値](research/forest-tower-hitstop-100.csv) / [LunaKitのtrigger生成](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/274f72e/src/smo-tas/STAS.cpp#L526-L535)

**森の塔のセノビーと帽子攻撃の受付** [Game code 1.0.0] [Game code 1.3.0]。RE裏付け: 一致（6f差と整合する受付条件の版差）。セノビーが生成地点から出現する AppearFromGeneratePoint 中、1.0.0 の SenobiStateEnemy::receiveMsg は step 60 未満でも帽子攻撃を判定できる。1.3.0 は出現予約中と、この状態の step 60 未満でロックオン・帽子攻撃・Hack 開始を拒否する。両版とも帽子攻撃で敵の帽子を飛ばすと攻撃側へヒット反応を要求する。

[推定] 初接触の直前 F10637 のセノビーの親 Enemy は両版とも step 54。1.3.0 で反応する直前 F10643 は step 60。内部の出現状態も同期していれば、6更新の差が生じ、同じ F10640 の A trigger が1.0.0 だけ停止に重なる。内部 step と受信結果は未計測。6f はこの走行の接触時期による。

元ソース: [1.0.0 の SenobiStateEnemy::receiveMsg](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_capture.c#L94420-L94480) / [1.3.0 の出現中の帽子攻撃受付](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/732b97d/docs/re/forest_tower_cap.md) / [森の塔の接触と親のstep](research/forest-tower-entry.md#セノビーの出現と6f差)

#### 29.6.1 クッパ戦のパンチ間隔と本物の帽子

[Game code 1.3.0] 既存の解析メモでは、帽子を取った後の連続パンチはボタンだけなら8 step、左右どちらかの振りを入れると7 stepで次につながる。必要数はCloudで53発、Moonで75発。1 step差が効くのは次のパンチに連続してつなげる箇所で、戦闘全体の短縮量は未計測。

各段階で最後に投げる帽子の列は、見せる並びに乱数を使う一方、本物の位置はその段階で何回目の列かで決まる。**各段階の初回**はCloudの第2・第3段階とMoonの第2段階がMarioから見て左端、Moonの第3段階が中央。いずれも1.3.0の調査記録に基づき、元関数の再照合と実測は未実施。

元ソース: [パンチの間隔](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/f2c96fe/research/side-techniques.md#L58-L62)、[帽子の列](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/f2c96fe/research/side-techniques.md#L84-L86)、[解析の記録先](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/a125532/docs/re/anyp-search-2026-12-24/opus-report.md#L60)

### 29.7 メニュー / スナップショット / デモの開始判定順

[Game code 1.0.0] 通常プレイ中（`StageScene::exePlay`）は、**actor更新の後**に次の順で判定し、最初に成立した1つだけが遷移する。押したframeはフル更新され、menuは次frameから。

1. stage遷移（`tryChangeNextStage`）
2. デモ開始（`tryChangeDemo`）
3. checkpointワープ開始
4. スナップショット（十字キー下）
5. ポーズ（+。2P時はJoy-Conの向きにより−も）
6. マップ / コレクション（−。設定により十字キー上も）
7. TimeBalloon等
8. amiibo touch

- 同じframeでstage遷移やデモ開始が成立すると、ポーズ・マップは開かない。
- ムーン取得デモの終わりからもマップ・ポーズを開ける。（詳細は§29.12）
- amiiboヘルプモード（十字キー右を8 frame hold）の間はマップとスナップショットを開けない。
- ポーズ・マップの開始には wipeが開き切っていること、switch-onアニメ中でないこと等も必要。
- hitstop中はこの判定自体を行わない（スナップショットだけは開ける）。
- TASでの影響: menu用buttonを押したframeのMarioは通常どおり動く。押下frameにMarioがstage遷移・デモ開始を起こすとmenuは開かない。

元ソース: [LunaKit RE `re-batch2/scene-stop/pause-menus.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/scene-stop/pause-menus.md) §1（1.1–1.4）

#### 29.7.1 amiiboヘルプの報酬（1.0.0 code）

[Game code 1.0.0]（`HelpAmiiboDirector` / `HelpAmiiboCountUpCoin`、Matching）

amiiboヘルプ（十字キー右を8 frame holdしてから読む、§29.7）の報酬は、読んだamiiboのキャラクターで4つに分かれる。上から順に、最初に当てはまったものが実行される。

| amiibo | 報酬（executor） |
|---|---|
| Mario・Dr. Marioの系統 | 無敵（`HelpAmiiboPlayerInvincible`） |
| Peachの系統 | ライフアップ（`HelpAmiiboLifeMaxUpItem`） |
| Koopaの系統 | コインを集める（`HelpAmiiboCoinCollect`） |
| それ以外（Yoshiを含む） | 乱数でハートかコイン（`HelpAmiiboCountUpCoin`） |

当てはまっても、その報酬が今使えない（`isEnableUse` が偽。例: ランダム報酬は `HelpAmiiboFunction::calcIsHitArrowItemAppearPos` が真のとき。名前から、出現位置が地形に当たるときと推定）と次の行へ進み、どれも使えなければ拒否音で終わる。「それ以外」は `al::getRandom(4)` を1回引く（**GlobalRandom**、§30.7の `(int)(F*4)`）。

```cpp
n = al::getRandom(4);                  // 0〜3、各1/4
if (n == 0) ハート（LifeUpItem）をMarioの近くに出す; // 真上へ14 u/frで飛び出し、出現から40 stepは取れない（下の追記）
else { 60 step待つ; その後10 stepごとにコインを1枚ずつ出す（appearCountUp）。n枚で終わり; }   // 1・2・3枚
```

- 2P（`rs::isSeparatePlay`）中と雪玉レースの開始後はamiiboヘルプを使えない。1回使うと、次に使えるようになるまで受け付けない。

  再び有効になる条件 [Game code 1.0.0]: `HelpAmiiboDirector::execute` は毎回 `rs::isPlayerEnablePeachAmiibo` を見て、真なら使用可に戻す。中身は `PlayerJudgeEnablePeachAmiibo` → `PlayerStateDamageFire::isEnablePeachAmiibo` で、**炎のdamage state（溶岩・炎で跳ね上がる状態）が動いていないか、動いていても特定の1つのnerveでなければ真**。したがって**通常は次の更新ですぐ再び使える**。使えないのは炎のdamageの途中（その1つのnerve。名前は未確認）の間だけ。amiiboを続けて読むには、そのつど十字キー右の8 frame holdからやり直す（§29.7）。stateが動いていないことを示すflagの読みは [Game code推定]（`NerveStateBase` のfieldの並びから）。
  元ソース: [LunaKit Ghidra 1.0.0（`PlayerJudgeEnablePeachAmiibo::judge`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L60040-L60051) / [LunaKit Ghidra 1.0.0（`PlayerStateDamageFire::isEnablePeachAmiibo`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L67316-L67332) / [master HelpAmiiboDirector.cpp L104–L107](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Amiibo/HelpAmiiboDirector.cpp#L104-L107)

- **amiiboを読むとGlobalRandomが1回進む**ので、以後の敵・bossの抽選がずれる [Game code推定]。
- [Discord観測]（PlacidMink 2026-10-14 `1560021330345201726` `1560021650303361157` `1560021672898334823` `1560021712676855820`）: ハートは約2秒損し、コインは時間を止めない。

  - [Game code 1.0.0]: `LifeUpItem`（ハート）には、sceneを止める・デモを要求する処理は無い（取ったときは酸素の回復、hit reaction、HPが満タンでなければ `recoveryPlayer`。満タンならコインを5枚出す）。amiiboのハートは次のように出る:
  - 出現と同時に真上へ **14 u/fr**、毎frame重力 **0.4**（下向きの上限20）で飛ぶ。約35 frameで約245u上の頂点に達し、約70 frameで元の高さへ戻る。
  - **出現から40 step（`AmiiboTouch` の飛行中のnerveの step ≤ 40）は、Marioが触れても取れない**（`isMsgItemGetAll` を無視する）。

  加えて、amiiboを読むとどの報酬でもscene全体が60 step止まる（§29.5の追記）。ハートはこの停止の後に飛び始め、すぐには取れないので、「60 step止まる + 降りてくるのを待つ（約40〜70 frame）」で約1.7〜2.2秒になる。Discordの「ハートは約2秒損」はこれで説明できる [推定]。コインは60 step待ってから10 stepごとに出るだけで、出たコインはすぐ取れる。Discordの「コインは時間を止めない」と、コードの「amiiboの読み取りで60 step止まる」は食い違う（コインの報告が停止を数えていない可能性）[要再検証]。ハートの飛行nerveと `exePopUp` の対応は [Game code推定]。
  元ソース: [LunaKit Ghidra 1.0.0（`LifeUpItem::appearAmiiboTouch`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_mapobj.c#L2274-L2289) / [LunaKit Ghidra 1.0.0（`exePopUp` の重力0.4）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_mapobj.c#L2330-L2387) / [LunaKit Ghidra 1.0.0（`receiveMsg` の40 step）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_mapobj.c#L2559-L2590) / [LunaKit Ghidra 1.0.0（`get`・`exeGet`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_mapobj.c#L2290-L2329) / [LunaKit Ghidra 1.0.0（`StageScene::exeAmiibo` 60 step）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_scene.c#L30937-L30970)

元ソース: [master HelpAmiiboDirector.cpp L56–L70（報酬の順）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Amiibo/HelpAmiiboDirector.cpp#L56-L70) / [L140–L170（使えない条件・1回の制限）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Amiibo/HelpAmiiboDirector.cpp#L140-L170) / [HelpAmiiboCountUpCoin.cpp L63–L69（対象）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Amiibo/HelpAmiiboCountUpCoin.cpp#L63-L69) / [L80–L109（抽選）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Amiibo/HelpAmiiboCountUpCoin.cpp#L80-L109) / [L123–L154（コインの出方）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Amiibo/HelpAmiiboCountUpCoin.cpp#L123-L154)

RE裏付け: 差異（Discordは「1 coin・3 coin・heart」。codeは1・2・3枚のコインとハートの4通りで、各1/4）。

### 29.8 デモ（cutscene）の仕組み

[Game code 1.0.0]

- デモは actorの要求 → `StageScene::tryChangeDemo` で種類別nerveへ切り替わり、**要求成立の次frameから**動く。
- `WithPlayer` 系ではMarioはdemo puppet（`startDemoPuppetable`）でstate machineがDemo（中身なし）に固定され、位置・animationはデモ側が動かす。Marioが更新されるかはpuppetではなくStageSceneのデモ種類で決まる（§29.5）。puppet開始時に持ち物は離され、stickの移動方向keep状態はresetされる [推定]。
- **デモの長さは処理落ち・音と無関係**（音側をデモに合わせて止めるだけ）。

**デモ明けのstate**（`endDemoPuppetable`）: Bind中ならBind、水中判定ならSwim、それ以外は重力方向へ1回押し付けて接地判定し、接地ならWait（`EDemoEndTrigger`を立てる）、非接地ならFall。**この終了処理を通る場合、デモ明け1 frame目のstateはこの判定で決まる**。puppet終了時に `PlayerCapActionHistory::clearLandLimit` も呼ばれる（[Game code推定] 着地まで1回系のCappy action制限のclear、中身未読）。

**Bind（`PlayerPuppet`）とデモ**（[Decomp PR #1316 / Matching]）: 土管・乗り物などMarioを掴む物体は `rs::startPuppet(物体のsensor, Marioのsensor)` で `PlayerPuppet` を取得してMarioを操り、Marioのstateは `Bind`（`PlayerStateBind`）。上の demo puppet（state `Demo`）とは別の仕組み。

- **Bind中にデモが挟まる場合**（通知 `BindKeepDemoStart` / `BindKeepDemoEnd`）: 物体は `rs::tryStartBindKeepDemo` で**開始時のMarioの位置と向きを保存**し、`rs::tryEndBindKeepDemo` で**その姿勢を書き戻し、保存位置へ `resetPosition`** する。デモ明けに Bind へ戻るときのMarioの位置・向きは、デモ中に動かされても**デモ開始時の値に戻る**。`endDemoPuppetable` が Bind中に `BindKeepDemoEnd` を送るのはこのため。

  [Game code 1.0.0]: `rs::tryStartBindKeepDemo` / `tryEndBindKeepDemo` を呼ぶのは **椅子（`Chair`）とMotorcycle（scooter）だけ**（1.0.0のdecompile全体とdecomp masterで検索）。座っている・乗っているときにデモが挟まると、デモ明けに座った位置・乗った位置へ戻される。土管・扉・ワープ穴などほかのBind物体は使わない（その物体のBind中にデモが始まった場合の扱いは、各物体の `BindKeepDemoStart` の扱いによる [未RE]）。
  元ソース: [LunaKit Ghidra 1.0.0（`Chair::receiveMsg`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_mapobj.c#L44961-L45078) / [LunaKit Ghidra 1.0.0（`Motorcycle::receiveMsg`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_mapobj.c#L106220-L106609)

- **Bindの終わり方**: 地上で終わる（`setBindEndOnGround`）、jumpで終わる（`setBindEndJump(終点, 終了までのframe数)`）、wall jumpで終わる（`setBindEndWallJump(終点, frame数)`）、帽子投げで終わる（`setBindEndCapThrow`）の4種類を物体側が選ぶ。それぞれの後にMarioがどのstateで再開するかは下の表。

  [Game code 1.0.0]（`PlayerStateBind` はdecomp masterでMatching、actor側は `PlayerActorHakoniwa::exeBind`）:

  | 終わり方 | `PlayerStateBind` | Marioのstate |
  |---|---|---|
  | 地上（`setBindEndOnGround`） | `EndOnGround`: 重力 `GravityAir` 1.5・上限 `FallSpeedMax` 35 を足すだけ | **同じframeに地上の遷移**（`setNerveOnGround`: Wait / Run 等） |
  | 帽子投げ（`setBindEndCapThrow`） | `EndCapThrow` | 投げられれば（帽子あり・持ち物なし・2Dでない等）**SpinCap**。投げられなければ空振りの動作を出して地上の遷移 |
  | jump（`setBindEndJump(速度, N)`） | `EndJump`: 速度を物体の指定値にし、空中移動（水平の上限なし・下限 `JumpMoveSpeedMin` 11、重力 `JumpGravity` 1.5、延長 `N`） | **`Bind` stateのまま空中を動く**（下） |
  | wall jump（`setBindEndWallJump(速度, N)`） | 同上（重力だけ `WallJumpGravity`） | 同上 |
  | どれも指定なし | `EndFall`: 重力 `JumpGravity` の空中移動 | 同上 |

  jump・落下で終わった後、Marioは**着地か次のactionまで `Bind` stateのまま**で、毎frame次の順に判定する（最初に成立したものへ移る）。

  1. 強制Slope（坂滑り） 2. 入力無効落下area（Fall＋入力無効1f、Appendix D） 3. 立てない天井（Squat） 4. CT（`EndJump` の最初の `N` frameは不可） 5. 走れる角度の地面に着地（地上の遷移） 6. GP（最初の `N` frameは不可） 7. 壁キープ 8. pole 9. 天井つかまり 10. 壁つかまり 11. CapCatchPop 12. Swim

  **jumpの判定は無い**ので、Bindから飛び出した後は着地するまでjumpできない（CTからのjump等は可）。Bind開始の最初のframeに、Cap系の高さ制限（`clearLandLimit`）と壁jumpの履歴をresetする。PlayerConstのgetter名（重力の名前）はvtableの並びから当てた [Game code推定]（値1.5はAppendix Bの観測と合う）。
  元ソース: [LunaKit Ghidra 1.0.0（`PlayerActorHakoniwa::exeBind`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L36863-L37024) / [LunaKit Ghidra 1.0.0（`setBindEndJump`・`setBindEndWallJump` の重力）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L63375-L63418) / [master PlayerStateBind.cpp](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateBind.cpp)

- **Bind終了後のForceRun**: 物体は `rs::setForceRunAfterEndBind(frames, speed)` で、bind終了後 `frames` frameのForceRun（Rocket Flowerと同じ `PlayerCounterForceRun`、1frameに1ずつ減る）を設定できる。ForceRun中は、通常jumpの初速が `JumpPowerForceRun`（既定18、段数・速度に関係なく。§4.3のRF行と同じ）、空中の速度上限が `max(JumpBaseSpeedMax, speed)`、stickが無くても走り出し判定が立ち、Crouch・直接Roll・壁つかまり（WallCatch・WallKeep）はできない。

  使う物体 [Game code 1.0.0]: master decompに呼び出し元は無い。1.0.0のdecompile（MapObj・Enemy・Boss・Scene・Player・al）にも `rs::setForceRunAfterEndBind` の呼び出しは無い。Bindを終える物体が使うのは `endBindAndPuppetNull`・`endBindOnGroundAndPuppetNull`・`endBindJumpAndPuppetNull`・`endBindCapThrow` で、wall jumpで終える `endBindWallJumpAndPuppetNull` も呼び出しが見つからない。**製品版では使われていない可能性が高い** [Game code推定]。
  元ソース: [LunaKit Ghidra 1.0.0（`rs::setForceRunAfterEndBind`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L114260-L114271)

- **Bind中の入力・落下**: 物体が読む入力はMarioの `PlayerInput` そのもの（入力無効タイマー・stick長0.1の移動判定も同じ）。jumpのtriggerだけはMarioの先行入力judge（`getJudgePreInputJump`）を使うので、bind中もjumpは先行入力で受け付けられる。帽子投げは `isTriggerSpinCap`、振りは左右どちらかの手のswing trigger。物体が落下させるときの重力は `addPuppetVelocityFall`: 毎frame `velocity += gravity × GravityAir`（既定1.5）、落下速度上限 `FallSpeedMax`（既定35）で、Marioの通常の空中値と同じ。

元ソース: [PlayerPuppetFunction.cpp L135–170（BindKeepDemo）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1316/files/src/Util/PlayerPuppetFunction.cpp#L135-L170) / [L264–312（終わり方・ForceRun）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1316/files/src/Util/PlayerPuppetFunction.cpp#L264-L312) / [L314–430（入力・落下）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1316/files/src/Util/PlayerPuppetFunction.cpp#L314-L430) / [master PlayerCounterForceRun.cpp L7–14](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerCounterForceRun.cpp#L7-L14) / [master PlayerJudgeStartSquat.cpp L13](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeStartSquat.cpp#L13)・[PlayerJudgeDirectRolling.cpp L27](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeDirectRolling.cpp#L27)・[PlayerJudgeWallCatch.cpp L37](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeWallCatch.cpp#L37)・[PlayerJudgeStartRun.cpp L19](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeStartRun.cpp#L19)

**デモスキップ:**

| デモ | 操作 |
|---|---|
| 初めて見るデモ | **+** でskip guide表示 → guideがskip可能になってから **+** → 確認（はい/いいえ）|
| 2回目以降 | guideは自動で出る → **+** で即skip |

[Game code推定] 「初めてか」はsave dataのdemo skip記録由来。**新規saveと既視saveでskipに必要な入力・frame数が違う**。guideがskip可能になるのは、guideのlayout（`PlayGuideSkip`）の `Appear` animation（**8 frame**、[romfs 1.3.0]）が終わった後（[Game code 1.0.0]、§29.5を参照）。

[romfs 1.3.0 / Game code 1.0.0] **skip後の暗転**: `StageScene::init` は `WipeSkip` を `al::WipeSimple` として作って登録する。skip が決まると `StageSceneStateSkipDemo::exeSkip` が `WipeHolder::startClose("WipeSkip", -1)` を呼び、閉じ終わり（`isCloseEnd`）を待って `WaitSkipEnd` へ進み、そこでデモを飛ばして（`rs::skipDemo`）wipe を開け始める（`startOpen(-1)`）。`WipeSimple` は frame 指定が0以下なら再生速度1.0で、閉じは `Appear`、開きは `End` を流す。`LayoutData/WipeSkip.szs` の animation は `Appear` **45 frame**・`Wait` 0・`End` **30 frame**。したがって + を受け付けてからデモが飛ぶまで約45 frame、その後明転が30 frame [Game code推定: `WipeHolder::startClose` が登録した `WipeSimple` の `startClose` を呼ぶだけであること、±1 frame の数え方]。明転の30 frameとゲームの再開の重なりは未確認。
元ソース: romfs（1.3.0）`LayoutData/WipeSkip.szs` の `anim/WipeSkip_Appear.bflan`・`WipeSkip_End.bflan` / [LunaKit Ghidra 1.0.0（`StageScene::init` の `WipeSkip` 登録）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_scene.c#L28497-L28501) / [LunaKit Ghidra 1.0.0（`exeSkip`・`exeWaitSkipEnd`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_scene.c#L52961-L53073) / [master WipeSimple.cpp L28–L90](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Play/Layout/WipeSimple.cpp#L28-L90)

[Game code 1.3.0] 上の推定を裏付ける。save dataの `SequenceDemoSkipData` は国ごとに11 byte（[0] = `IsFirstWorldIntroCamera`、[1..10] = `IsFirstScenarioStartCamera[0..9]`、true = まだ見ていない）。scenario start cameraの場合、この記録は「cameraを流すか」ではなく **「skip時に確認（`ConfirmSkip`）を出すか」** だけを決める。添字はscenario番号ではなく、現在のquest番号である。書き込みはcameraの開始時。

[実行log 1.3.0] 都市の昼（既視）のscenario cameraはstep 19で確認なしのskip（`StageSceneStateScenarioCamera.Skip` → `StageSceneStateSkipDemo.Skip`）→ `StartStageBgm` → Play になった。夜の初回と滝では、同じ操作でも `ConfirmSkip` を通った。

元ソース: [smo-practice-3 reset stage第2段（A8 demo skip記録）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/reset_stage_stage2.md) / [smo-practice-3 reset stage第4段（帽子・都市昼のlog）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/reset_stage_stage4_cap_metroday.md)

[実行log 1.3.0] scenario start cameraのskipは、**A連打中**（log上 `pad down=A`）に確認なし・確認ありのどちらでも成立した。上の表の「+」と食い違う。logではボタンを切り分けていないので、scenario cameraとそれ以外のdemoで受け付けるボタンが違うのか、A・+の両方が有効なのかは未確認。 [要再検証]

元ソース: [smo-practice-3 reset stage第4段（都市昼のskip log）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/reset_stage_stage4_cap_metroday.md)

- デモ中もhitstop counterは減り、play timeは加算される。
- TASでの影響: 通常のpuppet終了時はデモ前のaction・速度を原則引き継がず、Bind中・水中を除いてWait/Fallから再開する。Regaining Control（Appendix D）の数値はこの再開state以降のaction可能frame。
- デモの振り分けと要求元の例は以下のとおり。

  [Game code 1.0.0]:

  **デモの振り分け**（`StageScene::tryChangeDemo`、上から順）: damageで止まるデモ → scene開始の歩き → 鳥と肉 → 家へ戻る → 地形の上昇 → Moonのかけら完成 → capture開始（初回は別nerve）→ BazookaElectric → **会話（`DemoTalk`。Mario込みかどうかより先）** → タイトルロゴ → ライフアップ取得 → Multi Moon取得 → Moon取得 → Grand Moon取得 → コインを使うMario込み → **Mario込み（`WithPlayer`・`KeepCarry`・`CinemaFrame`）** → それ以外は **Marioなし（`DemoNormal`）**。

  **要求の種類と要求元**（1.0.0のdecompileとdecomp master）:

  | 種類 | 要求元 |
  |---|---|
  | Marioなし（`requestStartDemoNormal`） | BossKnuckle、BossMagma、CageShineWatcher、CageSwitch、CameraDemoGateMapParts、CameraDemoKeyMoveMapParts、CandlestandSaveWatcher、CityWorldUndergroundMachine、ForestWorldFlowerCtrl、Jango、Joku、LifeUpItemStateAutoGet、NoteObjDirector、PeachWorldMoatWater、Pyramid、SaucePan、SkyWorldKoopaFrame、SnowWorldBigIcicle、TreasureBoxSequentialDirector、WaterfallWorldBigBreakableWall、YoshiFruitWatcher、AppearSwitchTimer、TrampleSwitch、TreasureBoxKey、WeightSwitch、KuriboGirl、EventDemoCtrl、StageSceneStateGetShineMain（Sand含む） |
  | Marioなし・黒帯（`NormalWithCinemaFrame`） | BossForestStateDemoBattleStart、BossMagma |
  | Mario込み（`requestStartDemoWithPlayer`） | BossForestStateDemoBattleEnd、BossKnuckle、BossRaid、Breeda、Closet、GiantWanderBoss、GolemDemoBattleEndState、KoopaDemoExecutor、ShineTowerRocket、ShoppingWatcherStateWear、StackerCapWorldCtrl、WaterfallWorldFallDownBridge、StageScene（家からの出発・Mario倒れ）、checkpoint warp到着、Multi Moon取得（最後を含む）、RaceManRace、RecoverLife |
  | Mario込み・黒帯（`WithPlayerCinemaFrame`） | BossRaid、GolemDemoBattleStartState、Mofumofu、StateGateKeeperBattleEndDemo、MoonRock |
  | Mario込み・持ち物そのまま | HintPhoto |
  | 会話（`*Talk`） | StageSceneStateTalk・EventDemoCtrl（会話の中でNormal / WithPlayerCinemaFrame / KeepBind / KeepCarry / UseCoinを選ぶ。どれも `DemoTalk` nerveへ行く） |

  **puppetの開始 / 終了の呼び出し元** [Game code 1.0.0]。RE裏付け: 一致（`ProjectDemoDirector` からの仮想呼び出し）。`requestStartDemo` は最初に全playerの `isEnableDemo` を調べる。Marioが圧死（`Press`）中か `isPlayerDeadStatus` が真なら開始できない。既にデモが進行中の場合も拒否する。基底クラスが開始を受け付けると、同じ呼び出しの中で各playerの開始処理を呼ぶ。§29.5のsceneの更新リストが切り替わる時点とは区別する。

  | DemoType | 要求の例 | Mario側の開始 / 終了処理 |
  |---|---|---|
  | 1・2・9 | 1 Normal・NormalTalk、2 NormalWithCinemaFrame、9 SceneStartPlayerWalk | `startDemo` / `endDemo`。この開始処理自体はpuppetを開始しない |
  | 3・4 | 3 WithPlayer・WarpToCheckpoint・HackStart、4 WithPlayerCinemaFrame・同Talk | `startDemoPuppetable` / `endDemoPuppetable` |
  | 5 | 通常のShineGet・AchievementShineGet・ShineDotGet | `startDemoShineGet` / `endDemoShineGet` |
  | 6 | ShineMainGet・ShineGrandGet | `startDemoMainShineGet` / `endDemoMainShineGet`。開始時に汚れ処理へ通知し、開始・終了ともPuppetableの処理に進む |
  | 7 | WithPlayerKeepCarry・UseCoin・Warp | `startDemoKeepCarry` / `endDemoKeepCarry`。持ち物がなければ開始はPuppetableと同じ |
  | 8 | KeepHackTalk | `startDemoHack` / `endDemoHack`。capture側にデモ開始を伝え、Marioの速度を0にする |
  | 10 | WithPlayerKeepBindTalk | `startDemoKeepBind` / `endDemoKeepBind`。Bind中は相手に開始を通知してpuppetを開始する |

  RE裏付け: 差異（名称）。decompヘッダの `ShineGet = 6` は通常取得の番号として使えない。1.0.0では通常取得が5、Main・Grandが6。上表の3〜8・10では、開始処理直後にcapture中でも2Dでもない場合にMarioとCappyのeffectを消す。`requestEndDemo` は保存していた種類とカウンタをクリアし、終了要求の引数の種類で終了処理を選ぶ。

  **デモと同期するイベント**。開始成功時のカウンタは0。`updateDemoActor` は呼び出し時にデモが有効なら1を足し、基底クラスのactor更新を実行する。更新後もデモが有効で同期イベントの管理対象があれば、そのカウンタを渡す。したがって更新中にデモが終了した回は同期イベントを進めない。種類1・2・9の終了処理はplayerの処理後に戻るため、この関数末尾の同期イベント終了処理を通らない。

  元ソース: [デモ開始と受付条件](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f170dc1/research/re/ghidra100/re100_demo_picture.c#L27-L203) / [終了時の分岐](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f170dc1/research/re/ghidra100/re100_demo_picture.c#L206-L319) / [actorと同期イベントの更新順](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f170dc1/research/re/ghidra100/re100_demo_picture.c#L2-L24) / [Mario側の判定と開始・終了処理](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f170dc1/research/re/ghidra100/re100_bulk.c#L32545-L33245) / [各要求の引数](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f170dc1/research/re/ghidra100/re100_bulk.c#L93610-L94860) / [仮想関数とMain・Grandの照合](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f170dc1/research/re/ghidra100/README.md#L22-L28) / [decompのDemoType定義](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f170dc1/research/OdysseyDecomp/src/Demo/ProjectDemoDirector.h#L19-L31)

  元ソース: [LunaKit Ghidra 1.0.0（`StageScene::tryChangeDemo`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_scene.c#L29130-L29285) / [LunaKit Ghidra 1.0.0（`rs::requestStartDemoWithPlayer`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L93739-L93768)

元ソース: [LunaKit RE `re-batch2/scene-stop/demo.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/scene-stop/demo.md) §1–§4 / [LunaKit RE `re-batch2/player-physics/teleport.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/teleport.md) §1・§3

### 29.9 stage遷移とロードのframe構造

[Game code 1.0.0]

1. 旧stageの通常プレイ中、actor更新の後に遷移判定が成立 → 旧sceneがその場でkill。同じframeの `control()` は走る。
2. 次frame以降: 旧scene削除（非同期）→ 新scene生成・init thread開始。毎frame完了を確認。
3. init完了かつwipe閉じ完了のframeで新sceneをappear（遷移の種類によっては最低210 stepの待ちがある）。 → どの遷移かは下の「210 step待ち」の追記（[Game code 1.0.0]）。
4. その次のframeで新sceneの最初のscene更新。

- **ロードのframe数は固定ではない**（file I/Oとthread timing依存）。ロード中はscene更新もscene描画も呼ばれないが、HID入力更新は毎frame走る。

[Wiki] <https://smo.wiki/List_of_notable_version_differences>（rev 12960）: **1.3.0以降はloading timeが速い**。本節のframe構造は1.0.0 codeのものなので、1.3.0+でロードの段数・待ちが変わっているかは未RE（§32.1の「1.3.0+: loading time改善」と同じ事実）。

- 旧sceneがデモ・ポーズ等の通常プレイ以外にいると、遷移判定は通常プレイに戻るまで評価されない。
- 国をまたぐ移動では、条件により `DemoChangeWorldScene`（オデッセイ移動演出）/ `WorldWarpHoleScene`（ワープ穴）/ `DemoSceneWithCinemaCaption`（墜落デモ）/ `TitleMenuScene`（演出なしロード画面）のどれかが現在sceneとして毎frame更新され、その裏で次の国のresource読み込みを待つ。**これらの演出sceneが続くframe数も読み込み時間で変わる**。
- 新stageの最初のframeは、ロード中に固まっていたholdが前frameのholdとして扱われるため、ロード中から押し続けたbuttonはtriggerにならない [Game code推定]。新stageで必要なtriggerは最初の更新以降に押し直す。
- TASでの影響: 同一stage内・stage間のロードはscene更新が止まるのでgame側のframeはずれないが、ロード時間そのものは一定でない。国移動演出は毎frame更新されるsceneなので、その長さのばらつきが入力位置のずれになる（LunaKitでは §24.8）。演出なしのロード画面（`TitleMenuScene`）は、LunaKitではTAS frameが進まない。

**scene破棄とresourceの再利用** [Game code 1.3.0]

- `HakoniwaSequence::exeDestroy` は最初のstepでCPU boost（`nn::oe::SetCpuBoostMode(1)`）を入れる。その後 `HakoniwaStateDeleteScene` を Prepare → FinalizeAudio（音を消すframe数は0か75）→ DeleteScene（別thread `DeleteScene` で `StageScene` を破棄し、`al::destroySceneHeap`）の順に進める。DeleteSceneが終わった判定には、**World resource loaderのthreadが止まっていること** も含まれる。
- **同じstage・同じscenarioへの再loadでは、scene resource（SceneHeapResource）を捨てずに再利用する**。次のstage名またはscenarioが違うとき、または国間移動の依頼があるときは両方を捨てる。[Game code推定] 同じstage・同じscenarioのreload（race retryなど）は、別stageへの遷移よりloadが短くなりうる（未計測）。
- **国resource（WorldResource）は国番号だけで再読込を決める**。読み込み済みの国と同じなら何もしない（scenarioは比べないので、都市の夜→昼でも読み直さない）。国resourceを捨てるのは国間移動デモへ進む経路だけ。
- **新規gameの帽子の国（国0・scenario 1）だけの特別経路**: 「ワールド常駐[帽子]」と「ワールド常駐[滝]」の2つのheapを作り、帽子の国にいる間に滝の国のresourceを裏で先に読む。帽子 → 滝の電線遷移（国間移動ではない通常遷移）では、帽子側だけを捨てる。[Game code推定] この経路を通らずに同じ遷移をすると、電線の後に滝を読むのでloadが長くなりうる。
- exeDestroyの最後で、`isPlayDemoWorldWarp`（国間移動の印）が真なら国間移動デモへ、ワープ穴の印が真なら同じく国間移動デモへ進む。どちらも偽ならLoadStageへ進む。1.3.0には、この判定をせずにLoadStageへ行く別のDestroy経路がある（VR / Labo mode用と推定）。
- [実行log 1.3.0] 帽子の国の1例では、遷移要求（f=3696）の次のframe（f=3697）に sequence が Destroy へ入った。scene破棄（f=1942）からloadの開始（f=1959）までは17 frameだった。

**210 step待ち** [Game code 1.3.0]: `LoadStage` と `LoadStageAfterOpening` は同じ `exeLoadStage` を実行するが、オープニングムービーの後（`LoadStageAfterOpening`）にだけ、wipe終了待ちの扱いと **step 210までの待機** がある。オープニングのサブ状態が終わると `setRequireSave` を呼んでからここへ進む。オープニング以外の遷移は1.3.0では [未RE]。

元ソース: [smo-practice-3 reset stage解析A1/A2/A7/A12（scene破棄）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/reset_stage_analysis_a1_a2_a7_a12.md) / [smo-practice-3 reset stage第3段（WorldResourceとload）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/reset_stage_stage3.md) / [smo-practice-3 Astra調査（オープニング後のLoadStage）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/reset_stage_astra.md) / [smo-practice-3 reset stageレビュー（Fable、log frame）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/re_review_reset_stage_fable_2026-11-24.md)

[Game code 1.0.0]: 1.0.0の `exeLoadStage` は、init threadが終わり、wipeが閉じ終わったうえで、次の2つの場合には **step 210を超えるまで**（step 211以降）新sceneを始めない。
  1. **オープニングの後**（`LoadStageAfterOpening`。wipeの確認は省く）。1.3.0と同じ [Game code推定: nerveの対応]。
  2. **国間移動の演出が「待ちが必要」の印を立てたとき**（`HakoniwaStateDemoWorldWarp::isNeedWaitLoadStage`）。この印を立てるのは **Odysseyの墜落デモ（`DemoCrashHomeFallStage`、cinema caption付き）** と **家への襲撃デモ（`DemoChangeWorldBossRaidAttackStage`）** だけ。通常の国間移動（`DemoChangeWorldStage`）、Koopa船の発見（`DemoChangeWorldFindKoopaShipStage`）、ワープ穴（`DemoWorldWarpHoleStage`）、演出なしのロード画面（`TitleMenuScene`）は立てない。

印は使った時点（とPlayStageの開始）で消える。国移動演出の長さのばらつきは読み込み時間で決まり、コードからは数えられない（ばらつき幅は実測が必要）。
  元ソース: [LunaKit Ghidra 1.0.0（`HakoniwaSequence::exeLoadStage` の210 step）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_scene.c#L77186-L77200) / [LunaKit Ghidra 1.0.0（`HakoniwaStateDemoWorldWarp::exeLoad` の演出の選択）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_scene.c#L80018-L80075)

元ソース: [LunaKit RE `re-batch/frame-loop/frame-loop.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/frame-loop/frame-loop.md) §3.1–§3.2 / [LunaKit RE `re-batch/frame-loop/tas-frame-mapping.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/frame-loop/tas-frame-mapping.md) §2.2

[Discord観測]（PlacidMink 2026-10-14 `1560018073338122352`、2026-10-15 `1560206643931914296` `1560206719039315989`、Bela 2026-10-16 `1560719200001990659`）: 公開するTAS動画は**load-adjusted**で、loadの部分のframeを削ってSwitch 2のload程度にしている。scriptからinput displayを作るprogramはあるが、lagとloadでずれる。TASを2回流して（input displayなし / あり）重ねる案は、load中の乱数（§30.3.1）で2回の結果が一致しないため使えない（Bela）。

### 29.10 Stage遷移・scenarioの挙動（1.0.0 code）

[Game code 1.0.0 / 推定部分は個別に明記]

- 遷移要求（扉・pipe・ChangeStageArea等）は、まずsave data上の次stage・入口・scenarioを書き換えてflagを立てるだけで、sceneを止めるのは `StageScene` のPlay nerveや各種demo/talk/race nerveが遷移flagを確認したとき。**Pause・map表示中などは遷移が保留**され、保留中の2回目の要求は無視される。[Game code 1.0.0]（呼び出し元一覧）/ [Game code推定]（保留の挙動）

- [Game code 1.3.0] 上の「2回目の要求は無視」を命令で確認した。`GameDataHolder::changeNextStage` は先頭で「次stage確定済み」flagを読み、立っていれば何もせずに戻る。立っていなければ必ず受理してflagを立てる。つまり遷移要求が拒否されるのは、行き先がすでに決まっているときだけ。Grand Moonの進行先や扉の遷移が先に決まっていれば、menu等からの後の要求は捨てられる。flagを下ろすのは `StageScene` の初期化（とEnding系）。国間移動つきの依頼も同じflagを見て、最後に下ろす。

元ソース: [smo-practice-3 reset stage triage（1.3.0で確かめたこと）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/re_review_reset_stage_triage_2026-11-24.md) / [smo-practice-3 全体レビューfix E（S09）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/re_review_full_fix_E_2026-11-25.md)

- 次のscenario: override → 配置で指定されたscenario（checkpoint warp中は使わない）→ 行き先がsub stageなら今のkingdomの進行 → kingdom homeならそのkingdomの進行。City / Lavaが未解放ならscenario 10。scenario未指定（-1）の扉は、Ex / Small / MoonEx / BossRevenge stage → 1、MoonFarSideEx → 2、それ以外（home・MainRoute・Pathway・Shop等）はkingdomの進行に従う。[Game code 1.0.0]
- **kingdom homeへscenario指定で遷移すると、save data上のkingdom進行が書き換わり、値が変わればautosave要求が立つ**（boss Lv3 data等もreset）。sub stageへのscenario指定はそのloadだけ。[Game code 1.0.0]

**国の番号** [Game code 1.0.0]（`GameDataFunction::getWorldIndex*` と romfs `WorldListFromDb.byml` の並び）: 0 Cap / 1 Cascade / 2 Sand / 3 Wooded / 4 Lake / 5 Cloud / 6 Lost（Clash）/ 7 Metro / **8 Seaside** / **9 Snow** / 10 Luncheon / 11 Ruined（WorldName `Attack`、home `BossRaidWorldHomeStage`）/ 12 Bowser's（Sky）/ 13 Moon / 14 Mushroom（Peach）/ 15 Dark Side / 16 Darker Side。

WorldListの値（ScenarioNum / ClearMain / AfterEnding / MoonRock）: Cap 6/2/3/4、Cascade 7/7/3/4、Sand 7/3/4/5、Wooded 7/3/4/5、Lake 6/2/3/4、Cloud 4/2/3/4、Lost 6/2/3/4、Metro 12/4/5/8、Seaside 6/2/3/4、Snow 6/2/3/4、Luncheon 8/3/7/8、Ruined 4/2/3/4、Bowser's 6/2/3/4、Moon 5/2/2/3、Mushroom 5/1/2/0、Dark/Darker 2/0/0/0。

**scenario番号とquest進行は別の値** [Game code 1.3.0]: `GameDataFile` は国ごとに「scenario番号」（`getScenarioNo`。配置・map・Moon一覧・Moon Rock・クリア判定が読む）と「quest進行」（`getMainScenarioNoCurrent`。`setMainScenarioNo` は大きい方を取る＝上がるだけ）を持つ。scenario番号の大小は物語の進み具合の順と一致しない。

**`GameDataFile::startStage` の自動補正** [Game code 1.3.0]（新しい国のhomeに入るたび）

| 条件 | 書き込み |
|---|---|
| 新しい国 ≥ 1 | Capのscenarioを2以上にする |
| 新しい国 > Cascade かつ Cascadeのscenarioが1か2 | Cascadeを7にする |
| 新しい国 > Lost かつ Lostのscenarioが1 | Lostを2にする（Jango関係とみられるbyteも0にする [要再検証]） |
| （ほかに）Cloud ≥2、Moon ≥2 | 同様の下限補正 |
| 常に | その国のquest進行 = max(今の値, `WorldList::getMainQuestMin(国, 配置scenario)`) |

- Mushroom訪問済みのsaveでは、Odysseyで飛ぶたびに **値が `ClearMain` とちょうど同じ国だけ** `AfterEnding` へ上げる。Sand・Wooded・Lake・Metro・Seaside・Snow・Luncheon・Ruined・Bowser'sは自動では直らない。Moon Rock後の値（`MoonRock`）へは戻らない。
- [要再検証] Cascadeのscenarioが7の状態でOdysseyでCascadeへ飛ぶと、国間移動の依頼（`changeNextStageWithDemoWorldWarp`）が7を3へ書き換え、Moon Rockが閉じた配置になる（レビューの命令読み。triageは結論だけを採用）。例: Cascade 4 → 1 → 7 → 3。
- scenario未指定（−1）の遷移は、`calcNextScenarioNo` がこのscenario番号の配列を読む（§29.10の決定則）。値が変わると `resetTempSaveDataInSameScenario`・`BossSaveData::resetLv3Data`・`setRequireSave` が走る（上の箇条の裏付け）。
- `StageScene::init` は `getMainScenarioNoCurrent` を `QuestInfoHolder::initAfterPlacementQuestObj` に渡す。quest進行が配置と合わないと、進行中questのlistが空になりうる（scenario camera・Cascadeの橋に影響。§29.14）。

[棄却] 「scenario番号は大きい方で戻せば安全」。上の自動補正（Cascadeの7）があるため、triageで否定された。

元ソース: [smo-practice-3 初到着の解析（国番号・WorldList・scenario）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/reset_stage_first_arrivals_fable.md) / [smo-practice-3 reset stage triage（K2 startStageの補正）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/re_review_reset_stage_triage_2026-11-24.md) / [smo-practice-3 reset stageレビュー（Gemini、7→3の読み）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/re_review_reset_stage_gemini_2026-11-24.md)

**scenario番号の中身**（MonsterDruide1版practice modの記録。1件ずつの検証は無い）[要再検証]

| 国 | scenario 1〜 |
|---|---|
| Cap | 1 first visit / 2 plot complete / 3 post-game / 4 moon rock / 5 Balloon / 6 KFR / 7 trailer / 8〜15 common layer |
| Cascade | 1 first / 2 plot complete / 3 post-game / 4 moon rock / 5 KFR / 6 Balloon / 7 post-game copy / 8 trailer |
| Sand | 1 first / 2 night / 3 plot complete / 4 post-game / 5 moon rock / 6 Balloon / 7 KFR / 8 E3 demo / 9 trailer / 10 night E3 / 11〜15 crash |
| Metro | 1 night / 2 day / 3 festival / 4 plot complete / 5 post-game / 6 Balloon / 7 festival revisit / 8 moon rock / 9 KFR / 10 morning / 11 festival 8-bit / 12 morning missing wire / 13 day trailer / 14 festival trailer / 15 night copy |
| Luncheon | 1 first / 2 evening / 3 plot complete / 4 KFR / 5〜6 incomplete / 7 post-game / 8 moon rock / 9 Balloon / 10 bruncheon |
| Ruined | 1 first / 2 plot complete / 3 post-game / 4 moon rock / 5〜15 crash |
| Mushroom | 1 rushroom / 2 first visit / 3 post-game / 4 KFR / 5 Balloon |
| Moon | 1 first / 2 post-game / 3 moon rock / 4 Balloon / 5 KFR |

Wooded（1 first / 2 night / … / 8 first visit copy）とほかの国（1 first visit / 2 post-game …）は省略形。「crash」は元作者の記録で、個別には未確認。CascadeのClearMain = 7 = 「post-game copy」、AfterEnding = 3 は上のWorldList値と整合する。

元ソース: [smo-practice-3 v0.2 triage（P05-001 scenario表の扱い）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/audit/triage_v0.2_2026-11-27.md) / [smo-practice-3 scenario説明表（MonsterDruide1版由来）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/include/pe/Menu/StageInfo.h)

- `IsReturnPrevStage` 付きの扉で入ったsub areaでは、**次の遷移は行き先に関係なく「前のstageへ戻る」に置き換わる**。戻り先の入口は、明示の入口IDがあればそれ、なければ入ってきた扉。[Game code 1.0.0]

- [Game code 1.0.0 / 1.3.0 offset確認] `GameDataFile::returnPrevStage` は、前のstage名で `changeNextStage` を呼ぶだけで、「今の国番号」は書かない。ゲームが国番号を書くのは、行き先がkingdom homeのときだけ。[Game code推定] sub areaから戻る遷移では、国番号はそのまま残る。

元ソース: [smo-practice-3 reset stageレビュー（Fable 指摘20）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/re_review_reset_stage_fable_2026-11-24.md) / [smo-practice-3 reset stage triage（O2）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/re_review_reset_stage_triage_2026-11-24.md)

- 入口の決まり方: restart点（checkpoint名）→ 遷移で指定された入口ID（配置の `ChangeStageId` と完全一致）。通常の扉/pipe遷移ではrestart点が消されるので入口IDが使われる。一致する配置がなければ既定のplayer配置に出ると推定。[Game code 1.0.0]（順序）/ [Game code推定]（fallback）

- [Game code 1.3.0] 順序:`StageScene::init` は再開点（`tryGetRestartPointIdString`。無ければcheckpoint名）→ 入口ID（`getPlayerStartId`）の順に見る。saveの読み込み（`initializeData` → `tryReadByamlData`）は `CheckpointName` を読まないので、**save読み込み直後は再開点もcheckpoint名も空** になる。国間移動の依頼は入口を `""` にする。
  - 「つづきから」の開始入口 [Game code 1.0.0]（1.3.0で同じかは未確認）: saveを読む `GameDataFile::tryReadByamlData` は、`PlayerStartIdForSave` を読み、最後に **それを入口ID（`PlayerStartId`）へ写す**。したがって「つづきから」は、save時の入口IDの配置から始まる（再開点・checkpoint名は空なので、上の順序で入口IDが使われる）。例外として、今の国が **Snowなら常に、Metro（`City`）なら条件付きで** 両方を空にする（条件のsave項目の意味は未確認）。空なら既定のplayer配置から始まる [Game code推定]。`PlayerStartIdForSave` を書き換えるのは主に `setGotShine`（話が進むMoonを取ったとき、そのMoonの入口IDを入れる。Multi Moonなどでは空にする）。§29.12の「次の再開位置がそのMoonの位置になる」の裏付けになる。
  元ソース: [LunaKit Ghidra 1.0.0（読み込みと入口IDへの写し）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_scene.c#L83075-L83077) / [LunaKit Ghidra 1.0.0（Snow・Metroで空にする）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_scene.c#L83544-L83558) / [LunaKit Ghidra 1.0.0（`setGotShine` での書き換え）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_scene.c#L86510-L86535)

元ソース: [smo-practice-3 reset stage第3段（開始位置とsave読み込み）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/reset_stage_stage3.md)

- race・風船のretryは `endStage` を経ずに同じstage・同じ入口で再loadする（`GameDataFunction::reenterStage`）。[Game code 1.0.0]
- sub scenarioの種類によって、stage開始時にHPが通常modeへ戻る（LifeRecover）か、minigame dataがresetされる。sub scenario中は `ChangeStageArea` による遷移が無視される。[Game code 1.0.0]
- 新sceneのload frame数は固定でない（sceneのkill → 削除 → 別threadでinit → 完了した次のframeから新sceneのmovement）。§29.9参照。

元ソース: [LunaKit RE `re-batch2/stage-gamedata/stage-transition.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/stage-gamedata/stage-transition.md) §1.3–§1.5・§2–§5

#### 29.10.1 Painting（ワープ穴）の行き先と未解放の国への到着

[Game code 1.0.0]（`GameDataHolder` / `GameProgressData` / `rs::calcWorldIdByWorldWarpHole`、Matching）+ [romfs 1.3.0]（`ObjectData/WorldWarpHole.szs` の `WorldWarpHoleInfo.byml`、各home stageの配置）

国と国をつなぐpaintingは `WorldWarpHole`（配置の `ChangeStageId` が `Go` = 入口、`Come` = 出口）。Mushroomのboss用painting（`PictureStageChange`）とは別のobjectである。行き先は配置ではなく、次の2つで決まる。

1. **穴の番号（slot）→ 行き先の穴の番号**の固定表（`WorldLinkInfo`）。
2. **穴の番号 → 国**の対応（`GameProgressData::updateList` → `calcWorldIdByOrderUnlock`）。穴の番号は基本は国番号と同じだが、分岐の国だけ「先に選んだ方」で入れ替わる。slot 3 = 先に選んだ方（未選択ならWooded）、slot 4 = もう一方。slot 8 = Seaside/Snowの先に選んだ方（未選択ならSeaside）、slot 9 = もう一方。

```cpp
// GameDataHolder::calcWorldWarpHoleLabelAndStageName（"Go" の穴）
slot   = calcWorldWarpHoleIdFromWorldId(今の国);          // 国 → 穴の番号
dest   = mWorldWarpHoleDestIds[slot];                     // WorldLinkInfo
world  = GameProgressData::getWorldIdForWorldWarpHole(dest); // 穴の番号 → 国（分岐の順で入れ替え）
行き先 = WorldWarpHoleInfo のうち worldId == world かつ Name が "Come" の行の StageName（その国のhome stage）
```

`WorldLinkInfo` [romfs 1.3.0]: 1→12、2→7、3→2、4→10、7→4、8→1、9→3、10→14、12→9、14→8。これを国に直すと次のとおり。

| paintingのある国 | Wooded先（または未選択） | Lake先 |
|---|---|---|
| Cascade | Bowser's | Bowser's |
| Sand | Metro | Metro |
| Wooded | **Sand** | **Luncheon** |
| Lake | **Luncheon** | **Sand** |
| Metro | Lake | Wooded |
| Luncheon | Mushroom | Mushroom |

| paintingのある国 | Seaside先（または未選択） | Snow先 |
|---|---|---|
| Seaside | Cascade | Wooded/Lakeの先に選んだ方 |
| Snow | Wooded/Lakeの先に選んだ方 | Cascade |
| Bowser's | Snow | Seaside |
| Mushroom | Seaside | Snow |

- **Lakeを先に選ぶとLakeのpaintingはSandへ、Wooded先ならLakeのpaintingはLuncheonへ**つながる（Vivian (jolly) 2026-10-13 `1559671434433921095` の「Lake先ならSandへ」と一致）。どちらを先に選んだかは最初に解放した方で決まり（`unlockForest` / `unlockLake` は分岐の値が未設定のときだけ書く）、後から変わらない。
- 入口（`Go`）が開くのは、その国のscenario番号が `WorldWarpHoleInfo` の `ScenarioNo` 以上のとき（Cascade 3、Sand・Wooded・Metro・Seaside・Snow 2、Bowser's 3。Lake・Luncheon・Mushroomは指定なし = 常に）。どのnerveで開閉するかは `WorldWarpHole` がNotDecompiledのため [Game code推定]（→ 開閉は `WorldWarpHole::init` で決まる [Game code 1.0.0]、下の表）。配置側にも `IsAfterClearOnly`（CascadeのGoとBowser'sのCome）がある。
- **未解放のLuncheonへpaintingで入るとscenario 10になる**: scenario指定の無い遷移は `GameDataFile::calcNextScenarioNo` で決まり、行き先がMetroかLuncheonで、その国が未解放なら10を返す（§29.10）。Luncheonのscenario 10は「bruncheon」と記録されている（§29.10の表、[要再検証]）。
- 到着時の最初のnerveは、ワープ穴からなら `AppearFromWorldWarpHole`（§29.14の判定順で2番目。「今の国が未解放 → `StartStageBgm`」より先）。

[Discord観測]（sknoll 2026-08-18 `1539281294167646228`、PlacidMink 2026-08-18 `1539297001399779348`、2026-08-24 `1541259357055094824` `1541259397613887600` `1541259432728465418`）: 未解放のLakeへpaintingで入るとcameraが固定され、多くの物が読み込まれない。multi moonを取ると直り、Rango戦の間も直らない。Lake未解放のままLuncheonへpaintingで入っても固定cameraになり、cameraで読み込まれるPodobooが出ないのでBruncheonができない（死ぬしかない）。

- camera基準のclipping（§30.6）では、cameraの視界から外れたactorは動き・sensorが止まる。cameraが固定されたままなら、Marioの近くでもcameraから見えない物は止まったまま、という説明は立つ [Game code推定]。
- cameraが固定される原因（出口の穴 `Come` は配置の `IsValidEntranceCamera` が真） [Game code 1.0.0]（固定の見た目との対応は [Game code推定]、入場cameraの扱いは下）: 閉じたnerve（`CloseWait`）は待機のanimationとCappyの会話の確認をするだけで、ほかのnerveへ移らない。`receiveMsg` は `CloseWait` などの4つのnerveでは（ホーミング攻撃の無視を除き）**すべてのmessageを受け付けない**。到着した出口の穴は `initAfterPlacement` でMarioへBindを要求するが、閉じた穴は `BindInit` を受け付けないので、Bindも `OutBefore` / `Out` も始まらない。したがって **入場cameraを終わらせる `validateEndEntranceCamera` は一度も呼ばれない**。固定cameraの見た目との対応だけが [Game code推定] のまま。
  元ソース: [LunaKit Ghidra 1.0.0（`WorldWarpHole::receiveMsg`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_mapobj.c#L189359-L189449) / [LunaKit Ghidra 1.0.0（`exeCloseWait`・`initAfterPlacement`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_mapobj.c#L189340-L189487)

[Game code 1.0.0]（`WorldWarpHole::init` / `exeOutBefore` / `exeOut`、`StageScene::exeAppearFromWorldWarpHole`）

**穴が閉じる条件**（`init`）。次のどれかなら、穴は最初から「閉じた」nerve（以後Marioを出し入れしない。nerve名はシンボル無し [Game code推定]）になる。

| 条件 | 対象 |
|---|---|
| 穴の行き先（`rs::calcWorldIdByWorldWarpHole`）が求まらない | すべて |
| `Come`（出口）で、**つながる相手の国が未解放**（`GameDataFunction::isUnlockedWorld` が偽） | 出口 |
| `Go`（入口）で、今の国のscenarioが `WorldWarpHoleInfo` の `ScenarioNo` 未満（`rs::checkIsOpenWorldWarpHoleCurrentScenario`） | 入口 |
| 配置の `IsAfterClearOnly` が真で、まだクリア前（`isGameClear` が偽） | 両方 |

出口の「つながる相手の国」は、`GameDataHolder::calcWorldWarpHoleLabelAndStageName` の `Come` 側の計算（この国の穴の番号を行き先に持つ穴の番号 → その国）で決まる。つまり**ワープ元の国**である。

**到着時のcamera**:

```cpp
// WorldWarpHole::init（抜粋）
if (この穴がMarioの開始位置) { al::invalidateEndEntranceCamera(this); }  // 入場cameraを終わらせない
if (閉じる条件) setNerve(閉じた状態);

// WorldWarpHole::exeOutBefore: 90 step 待ち → 穴のcamera ticketを終える → Out へ
// WorldWarpHole::exeOut
if (最初のstep) {
    Marioのpuppetを穴の位置へ（床の穴なら位置 −100）、
    速度 = 穴の向き × 10 + (0, 26, 0) を与えてBindを終える;   // 向き: 壁の穴は前、床の穴は上
}
if (step >= (水中 ? 180 : 60)) { al::validateEndEntranceCamera(this); setNerve(…); }
```

入場camera（stage開始時のcamera）を終わらせてよい、と戻すのは `exeOut` だけである。**到着した出口が「閉じた」nerveだと `exeOut` が走らないので、入場cameraが終わらないまま残る**（閉じたnerveから `OutBefore` / `Out` へは移らない、上の項目、[Game code 1.0.0]）。これが「未解放の国へpaintingで入るとcameraが固定される」の正体と読める [Game code推定: 入場cameraが残ることと固定cameraの見た目の対応]。`StageScene::exeAppearFromWorldWarpHole` は国名の表示（120 step）とscenario start cameraを出すだけで、cameraの固定には関与しない。

実例への当てはめ（上の表）:

- **Lake未解放のままLuncheonへpaintingで入る**: Luncheonの出口のワープ元は「Wooded / Lakeの後に選んだ方」の穴で、Wooded先ならLake。Lakeが未解放なので出口が閉じ、cameraが固定される。Discord観測と一致。
- **未解放のLakeへpaintingで入る**: Lakeの出口のワープ元はMetro。Metroが未解放（SandのpaintingでMetroへ入った状態。到着時はscenario 10、§29.10）なら出口が閉じる。観測の経路がこれかは未確認 [推定]。
- **ワープ元が解放済みなら**、行き先の国が未解放でも出口は開き、cameraは通常どおり戻る。

Painting出口から出たMarioは、穴の向きに10・上に26の速度を持ってBindから外れる（壁の穴）。床の穴では上向きに 10+26。出口のcameraが戻るのは出てから60 step（水中180）後。

未解明: multi moonを取ると直る理由（取得デモのcameraが入場cameraを置き換える等が候補 [推定]）。

元ソース: [bulk `WorldWarpHole::init` L11610–L11706](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L11610-L11706) / [bulk `exeOutBefore` L11709–L11741](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L11709-L11741) / [bulk `exeOut` L11744–L11813](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L11744-L11813) / [bulk `StageScene::exeAppearFromWorldWarpHole` L87236–L87325](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L87236-L87325) / [master `GameDataUtil.cpp` L344–L364（`calcWorldIdByWorldWarpHole`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/System/GameDataUtil.cpp#L344-L364) / [master `GameDataHolder.cpp` L1126–L1166（`Come` 側のワープ元の計算）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/System/GameDataHolder.cpp#L1126-L1166)

元ソース: [master GameDataHolder.cpp L418–L445（表の読み込み）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/System/GameDataHolder.cpp#L418-L445) / [L1091–L1198（行き先の計算・開く条件）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/System/GameDataHolder.cpp#L1091-L1198) / [GameProgressData.cpp L37–L100（`updateList`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/System/GameProgressData.cpp#L37-L100) / [L275–L341（分岐の記録）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/System/GameProgressData.cpp#L275-L341) / [L406–L434（`calcWorldIdByOrderUnlock`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/System/GameProgressData.cpp#L406-L434) / [GameDataUtil.cpp L344–L364](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/System/GameDataUtil.cpp#L344-L364) / [LunaKit RE `re-batch2/stage-gamedata/stage-transition.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/stage-gamedata/stage-transition.md) §4.1（未解放のMetro・Luncheonは10）

RE裏付け: 一致（Lake先ならLakeのpaintingはSand）。C10のcamera固定は、ワープ元の国が未解放で出口の穴が閉じ、入場cameraが終わらないため [Game code 1.0.0 / 対応は推定]（上）。

### 29.11 Checkpoint warpの条件とframe（1.0.0 code）

[Game code 1.0.0 / 推定部分は個別に明記]

Checkpoint warpは2段階で判定される。

| 段階 | 条件 |
|---|---|
| mapを開けるか | map禁止stageでない / map openが許可されている / 雪玉race開始中でない / Cappyに出会っている / Cappyを奪われていない（Jango） / boss戦scene statusでない。満たさないとmapボタンでbuzzer音だけ鳴る |
| warpを決定できるか | 決定入力 / 対象iconがcheckpoint系 / checkpoint warpが有効（GateKeeper系boss戦のstart demoで無効化、end demoで再有効化） / Cappyを奪われていない / flag race開始中でない |

- 決定後、`StageScene` はwarp nerveへ入り、Cappyを放物線で飛ばす演出を出す。**step 60でwipeを閉じ、step 120以降に遷移してsceneを終える**（その後にload）。[Game code 1.0.0]

- [Game code 1.3.0] 1.3.0でも同じ構造を確認した。
  - 決定すると `WaitWarpToCheckpoint` に入る。step 0でmapの後始末・`DemoWarpStart`・出発位置と目的地を用意し、**Cappyのactionが終わるのを待ってから** `WarpToCheckpoint` へ進む。
  - `WarpToCheckpoint` はCappyの放物線（`DemoWarpFly`）を毎tick評価する。**step 60** でwipe `中間ワープ` を閉じ始め、**step ≥120** で行き先を設定してsceneをkillする。
  - 行き先は、飛んでいるCappyの座標ではなく、mapの種類（home = Odysseyか旗か）とcheckpoint番号を読み直して決める。同じmap内・別mapのどちらも、座標の書き込みではなく再loadの経路になる。
  - 新sceneは `exePlayStage` の最初のtickで `WipeHolder::startOpen(-1)` を呼ぶ。到着は `ArriveAtCheckpoint`（子状態 Fly / Land / FlyToEnd / End の完了待ち）→ `StartStageBgm` → Play。
- [Game code 1.3.0] **wipeが閉じている間はPauseへ移れない**。`WipeSimple::startClose(frames)` は、framesが正なら速さ = `animationMax / frames`、0以下なら既定の速さになる。`HakoniwaSequence` と `StageScene` はそれぞれ `WipeHolder` を持ち、どちらにも同じ5種類（`WipeCircle` / `FadeBlack` / `FadeWhite` / `WipeMiss` / `WipeSkip`）がある。
- [Game code 1.3.0] 行き先のsetter（旗用・home用）は「次stage確定済み」flagを立てるが、自身は確定済みかを見ない。通常の `changeNextStage` は確定済みなら何もしない（§29.10）。

元ソース: [smo-practice-3 checkpoint warp短縮の調査（1.3.0の確定事項）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/checkpoint_warp_short_sol.md) / [smo-practice-3 Neon監査の後始末（N17 wipe）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/neon-audit-followup_progress.md)

- 行き先は**常に現在kingdomのhome stage**で、選んだflag（またはOdyssey = `"Home"`）の位置から開始する。sub areaからでも同じ。`IsReturnPrevStage` の状態は解除される。scenarioは配置指定ではなくkingdomの進行で決まる。[Game code 1.0.0]
- flag indexは「現在scenarioで有効なflagの何番目か」で数えられる（warp処理自体は取得済みかを見ない）。[Game code 1.0.0]

- [Game code 1.3.0] 上の数え方を1.3.0でも確認した。国ごとのcheckpoint表は **17枠** で、今のscenarioで有効な枠（scenario bit）だけを前から数える。範囲外や空き枠なら空文字列を返す。**scenarioが変わると同じ番号が別の旗を指しうる**。
- [Game code 1.0.0 / 1.3.0] 触れた旗の記録は、**全国共通の1本の配列**（1件 = stage名 + 配置ID文字列）。同じ旗がすでにあれば足さない。最後に触れた旗（復活地点）は毎回書く。この記録を読むのは3か所。
  - `CheckpointFlag::init`: 取得済みなら旗を立った姿（`After`）で開始する。旗の姿は初期化時に1回だけ決まる。
  - map: アイコンとwarp先。
  - 実績の集計。
  SaveObjInfo（§29.12追記）とは無関係である。
- [Game code 1.3.0] 配置ID文字列は `al::makeStringPlacementId` の形式で、次のどれかになる。
  - CommonIdがあればそのまま。
  - 無くてzoneに置かれていれば `obj1323(LakeWorldTownZone[objNN])` のように「物のId(zoneのUnitConfigName[zoneのId])」。
  - どちらも無ければIdだけ。
  zone内に旗がある国は、Lake（`LakeWorldTownZone` に6本、home本体に0本）、Seaside（zone 4本、home 5本）、Bowser's（`SkyWorldCastleZone` 6本・`SkyWorldWallZone` 1本、home 4本）。ほかの国はhome本体に全部ある。

元ソース: [smo-practice-3 初到着の解析（checkpoint flagの記録）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/reset_stage_first_arrivals_fable.md) / [smo-practice-3 reset stage triage（C1 ID文字列）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/re_review_reset_stage_triage_2026-11-24.md) / [smo-practice-3 全体レビューfix E（S23 scenarioと旗番号）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/re_review_full_fix_E_2026-11-25.md)

- checkpoint flagに触れると、**60 frame後のautosave要求**が立つ（29.12）。[Game code 1.0.0]
- 22.2のOCRC（checkpoint warp後のforced return）は、このhome stage + flag開始の再loadの後に起きる。[Game code推定]（OCRC自体はcode未確認） [未RE]

  [Game code 1.0.0] checkpoint warpの到着デモ（`ArriveAtCheckpoint`）は Mario込みのデモで、帽子の姿のMarioを、旗（Odysseyなら「Home」）からcameraとともに **40 step** 飛ばし（`Fly`）、着地の動作の終わりまで待ち（`Land`）、Marioの頭の位置まで放物線で **45 step** 飛ばし（`FlyToEnd`）、`DemoWarpEnd` の動作の終わりでcameraを戻す（`End`）。この間、本物の帽子（`HackCap`）は `startPuppetCheckpointWarp` で隠され、effectも消される。OCRCで帽子が一瞬Odyssey近くに置かれ、強制的に戻る処理（`HackCap` 側の位置の初期化）は今回特定できなかった [未RE]。
  元ソース: [LunaKit Ghidra 1.0.0（到着デモ `Fly`〜`End`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_scene.c#L33225-L33544) / [LunaKit Ghidra 1.0.0（`HackCap::startPuppetCheckpointWarp`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L17750-L17762)

元ソース: [LunaKit RE `re-batch2/stage-gamedata/checkpoint.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/stage-gamedata/checkpoint.md) §1–§3 / [LunaKit RE `re-batch2/stage-gamedata/savedata-autosave.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/stage-gamedata/savedata-autosave.md) §4.1

### 29.12 Moon取得の記録とautosave（1.0.0 code）

[Game code 1.0.0 / 推定部分は個別に明記]

**Moon取得**

- [Game code 1.3.0] **Moonのsave dataへの記録（`GameDataFunction::setGotShine`）は、取得デモが始まる前に済む**。呼び出し元は5か所で、すべてShine自身の中にある（`getDirect` / `receiveMsg` / `get` / `getDirectWithDemo` / `exeWaitRequestDemo`）。通常の取得では、`exeWaitRequestDemo` がデモ要求の受理を確かめたその場で記録し、その後でsceneが `DemoShineGet` に入る。したがって取得デモの途中でsceneが終わっても、Moon数とflagは残る。

元ソース: [smo-practice-3 全体レビューfix C（S02 ムーン取得中のReset）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/re_review_full_fix_C_2026-11-25.md)

- 取得済みMoonを取り直した場合、Moon数はshopのMoonだけ加算され、それ以外は増えない。story進行・再開位置も変わらない。[Game code 1.0.0]
- 新規取得: 通常Moon +1、**Multi Moon（Grand Moon）+3**。Multi Moonの新規取得中は、次のstage開始までautosaveが禁止される。[Game code 1.0.0]
- **話が進むMoon**（hint表でstory進行を持つMoon）を取ると、そのkingdomのstory進行が更新され、**次の再開位置がそのMoonの位置になる**（Multi Moonの場合は再開位置を空にする）。checkpoint由来のrestart点も消える。[Game code 1.0.0]（記録）/ [Game code推定]（次loadがMoon位置から始まる点）
- Moonが取得済み（半透明）で出るかはそのMoonのactor初期化時に一度だけ決まる。scene再loadまで表示は変わらない。[Game code 1.0.0]

- [Game code 1.3.0 / 1.0.0] **一般の配置物も同じ型**: 壊した物・開けた扉・押したレバーなどの永続状態は `SaveObjInfo` で持つ。種類は4つ（saveに書く / 同じ国の間だけ / minigameで消える / 同じscenarioの間だけ）。actorは作られたときに値を読み、`isOn` はその1 byteを返す。そのため、**物の姿は `StageScene::init` の中の配置物の初期化で1回だけ決まり**、save側の値が変わっても次のloadまで変わらない。
  - SaveObjInfoを読む例: `Coin`、`ShineChip`（Moon shard）、`BlockHard`、`BreakablePole`、`BreakMapParts`、`ChurchDoor`、`DoorAreaChange`、`PeachWorldGate`、`QuestObj`、`TreasureBox`、`WaterfallWorldBigBreakableWall`、`SphinxQuiz`、`RiseMapPartsHolder`、`AppearSwitchSave`、`StageEventDemo`、到着時のCappy会話。
  - SaveObjInfo以外の記録: Moon取得、quest進行、scenario番号、checkpoint（§29.11）、boss記録（`isAlreadyDeadGK` 等）、HomeStatus（§29.13）、国の初訪問byte、`isObjStarted`、扉の錠、数値記録、purple coin、植木鉢の植えた時刻（§30.2.2追記）、`isEnableCap` など。
- [Game code 1.3.0] **Cascadeの石橋はSaveObjInfoではなくquestで決まる**。`WaterfallWorldHomeStoneBridge`（`obj980`）はscenario 1〜4の配置すべてにある。Moon取得state（`StageSceneStateGetShineMainWaterfallWorld::init`）が、進行中questが0件か、先頭のquest番号が0以外なら橋を落とす。進行中questからは、取得済みMoonのquestがinit時に除かれる。
- [Game code 1.0.0 / 1.3.0] **Broodalの戦闘のMoon**: `GateKeeperDataHolder` がMoonを作る。**未取得なら `makeActorDead`（撃破まで出ない）、取得済みならscene開始時からその場で `rs::appearWaitShine`** で待たせる。撃破後のMoonは `isGot` を見ずに `appearPopupShineGrandByBoss` で出す。boss撃破で上がる地形（`RiseMapPartsHolder`）は `rs::isAlreadyDeadGK` を見る別経路。

元ソース: [smo-practice-3 初到着の解析（SaveObjInfoの4種と記録一覧、滝の橋）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/reset_stage_first_arrivals_fable.md) / [smo-practice-3 ボスムーンの解析](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/boss_reset_moon_2026-11-24.md) / [smo-practice-3 全体レビューfix C（S07 SaveObjInfoの読む時点）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/re_review_full_fix_C_2026-11-25.md) / smo-practice-3 参照: BTT-Studio TODO（永続状態actorの一覧）（smo-practice-3 のローカル参照資料 `reference/BTT-Studio/TODO.md`、git管理外のためリンクなし）

- 画面のMoon数は `取得数 − Odysseyに納めた数`（0未満は0。クリア後は全kingdomの和）。coin所持数の上限は9999。[Game code 1.0.0]
- Moon取得デモの終了時にautosave要求（即時）が立つ。デモ中に遷移を要求するMoonは、デモ終了と同時にsceneを終える。[Game code 1.0.0]

**通常Moonの取得デモの流れ** [Game code 1.3.0] / [実行log 1.3.0]

- sceneのnerve `DemoShineGet` は、state `StageSceneStateGetShine` を DemoGetFirst → DemoGet →（DemoLifeRecover）→ DemoShineCount → DemoEndWaitScreenFader → **DemoEnd**（またはDemoEndAndWait）の順に回す。
- DemoEndの1 frame目に取得デモの実行表を終える。ここでMarioがpuppetから放され、次のframeからFall/Waitで動く（§29.8のデモ明け判定）。
- **sceneは「stateがDemoEnd かつ step ≥2」の間、毎frame Playと同じ遷移判定（pipe・ミス・ポーズ等）を呼ぶ**。つまりゲーム自身が、DemoEndのstep 2以降をPlay扱いにしている。
- stateが終わると `StartStageBgm`（1 frame）→ Play。Playへ入るときにMarioのnerveは変えられない。
- **Multi Moon（`DemoShineMainGet`）とGrand Moon（`DemoShineGrandGet`）には、このPlay扱いの区間が無い**。stateが終わるまで回すだけである。

[実行log 1.3.0] 1例: DemoEnd（f=19854）→ Mario `Fall`（f=19855）→ Marioが自分でJump / Run / WallAirする間もsceneは `DemoShineGet` のまま → `StartStageBgm`（f=20065、prevStep=417）→ Play（f=20066）。**操作が戻ってからPlayまで約210 frameはscene上「取得デモ中」**。

[Game code 1.0.0]: `StageSceneStateGetShine::exeDemoEnd` は毎frame `rs::updateNormalStateExcludeGraphics` を呼ぶ。これは通常プレイ・hitstop中と同じ更新（Mario・敵・object・collision・area・camera、§29.6）である。したがって **DemoEndの区間（Marioが操作できるようになってから `StartStageBgm` まで）は、一般actorも通常どおり動く**。§29.5の表の「ムーン取得デモ」行（一般actor ×）は、DemoEndより前（`DemoGetFirst`〜`DemoEndWaitScreenFader`）にだけ当てはまる。

DemoEndは最初のframeにcameraと取得デモを終え（Marioがpuppetから放される）、**step 90** で結果表示のlayout（`ResultNormal`、下記）に終わりを指示し、そのlayoutが消えたframeにstateを終える（遷移の依頼があればそこで次のstageへ）。log上の約210 frameは「90 step + layoutの終わりのanimation」で、animationの長さはromfs。`isDemoEnd`（step ≥ 2）でPlayと同じ遷移判定を呼ぶ点は1.3.0と同じ。hitstopもこの区間ではPlayと同様に効く [Game code推定]。
元ソース: [LunaKit Ghidra 1.0.0（`StageSceneStateGetShine::exeDemoEnd`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_scene.c#L39403-L39479) / [LunaKit Ghidra 1.0.0（`isDemoEnd`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_scene.c#L39560-L39578) / [LunaKit Ghidra 1.0.0（`StageScene::exeDemoShineGet`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_scene.c#L31676-L31769)

[romfs 1.3.0 / Game code 1.0.0] 終わりを待つ layout は Moon数のカウンターではなく、**Moonの名前と取得日時を出す `ResultNormal`**（`StageSceneStateGetShine` の ctor が `al::SimpleLayoutAppearWaitEnd(…, "ResultNormal", …)` として作り、`exeDemoGet` が `TxtScenario`（Moonの名前）・`TxtDay`（取得日時）を設定して出す）。Moon数のカウンター（`StageSceneLayout` の `CounterShine`）は別物で、DemoEnd はそれを待たない。RE裏付け: 差異（終わりを待つのはMoon数の表示ではなく `ResultNormal`）。`LayoutData/ResultNormal.szs` の animation は次のとおり（`pai1` の frameSize）。

| layout | `Appear` | `Wait` | `End` |
|---|---:|---:|---:|
| `ResultNormal`（Moonの名前・日付。DemoEndが待つもの） | 74 | 0 | **120** |
| `CounterShine`（参考: Moon数のカウンター） | 20 | 0 | 20 |

`exeDemoEnd` は step 90 で `end()` を呼んで再生速度を1.0にするので、**DemoEnd 区間は 90 + 120 ≈ 210 frame**（`End` を始めるframeの数え方で+1）。[実行log 1.3.0] の「DemoEnd（f=19854）→ `StartStageBgm`（f=20065）」の211 frameと一致する。RE裏付け: 一致（log）。
- `DemoEndAndWait`（`setModeEndAndWait` のとき、またはMoon側のflagが立っているとき。`exeDemoShineCount` の分岐）は、step 10 で `end()` を呼び、**再生速度2.0**にする。`End` 120 frame を2倍速で流すので、約 10 + 60 = 70 frame で state を終える [Game code推定: 再生速度2.0が frame を2ずつ進めること]。こちらはMarioをデモ用の `Wait` に置いたままで、Playと同じ遷移判定（`isDemoEnd`）の対象外。
- hitstop中は `exeDemoEnd` が `updateNormalStateExcludeGraphics` の戻り値で早く return するので、layout が消えたframeが hitstop 中なら state の終わりは hitstop 明けまで延びる [Game code推定]。
**Multi Moon・Grand Moonの表示時間** [romfs 1.3.0]。通常のMoonとは別のlayoutを使う。下の数値は各animationのframe数。

| 取得デモ | Resultの `Appear` | wipeの `Appear` / `End` | Marioの `Start` / `CloseUp` / `End` |
|---|---:|---:|---:|
| Multi Moon（Main） | 230 | 66 / 30 | 240 / 144 / 92 |
| Grand Moon（Grand） | 642 | 48 / 30 | 632 / 150 / 247 |

[Game code 1.0.0] **表示時間を足してもデモの総尺にはならない**。`DemoGetStart` でMainはstep 3、Grandは初回にResult表示を開始し、Marioのactionと並行して進める。次の `DemoAppearShineGetLayout` はどちらもstep 60以上かつMarioのaction終了を待つ。`DemoWipeWait` もstep 60以上が条件。MainにはShineCount終了を待つ経路があり、Grandの `DemoEnd` はMarioとcameraの両方の終了を待つ。GrandのLava・配置scenario 2では `DemoWipeWait` から `DemoWipeOpen`・`DemoEnd` を経ずに終了する。各経路の総frame数と、Grandの開始action（Normal / Empty）と素材の対応は [未RE]。

元ソース: romfs 1.3.0 `LayoutData/Result{Main,Grand}{,Get,Start}.szs`・`WipeResult{Main,Grand}.szs` の `layout.lyarc` 内のBFLAN、`ObjectData/PlayerAnimation.szs` の `DemoGetShine` / `DemoGetShineGrand` 系のskeletal animation / [Mainの取得と遷移](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_scene.c#L40670-L41437) / [Grandの取得と遷移](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_scene.c#L39887-L40365)

元ソース: romfs（1.3.0）`LayoutData/ResultNormal.szs` の `anim/ResultNormal_End.bflan` / [LunaKit Ghidra 1.0.0（`StageSceneStateGetShine` ctor の `ResultNormal`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_scene.c#L38664-L38737) / [LunaKit Ghidra 1.0.0（`exeDemoShineCount` の分岐）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_scene.c#L39275-L39340) / [LunaKit Ghidra 1.0.0（`exeDemoEnd`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_scene.c#L39403-L39479) / [LunaKit Ghidra 1.0.0（`exeDemoEndAndWait`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_scene.c#L39480-L39558) / [master SimpleLayoutAppearWaitEnd.cpp L47–L74](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Play/Layout/SimpleLayoutAppearWaitEnd.cpp#L47-L74)

元ソース: [smo-practice-3 ムーン取得後のnoclip調査（DemoEnd step≥2とlog）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/noclip_after_shine_get.md)

- [要再検証] 1.3.0向けのレビュー資料は、取得デモ中にすでにautosave要求（GameDataHolder側）が保留されている前提で書かれている。上の「デモ終了時に立つ」と食い違う可能性がある。この資料は要求を立てる位置を示しておらず、別の契機（stage開始時の即時要求など）の残りという可能性もある。確実なのは、save要求がsceneではなくGameDataHolderにあり、scene killでは消えないことだけ。 [Game code 1.3.0]

元ソース: [smo-practice-3 全体レビュー（Gemini #14）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/re_review_full_gemini_2026-11-25.md) / [smo-practice-3 全体レビューfix C（S02）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/re_review_full_fix_C_2026-11-25.md)

**Autosave**

- autosaveの書き込みを始める場所は1か所だけで、条件は「save要求あり（遅延counterが0）」「sequenceがplay中でscene破棄中でない」「save禁止stage・Multi Moon取得直後・save禁止scene statusでない」「`StageScene` がsave可能」。[Game code 1.0.0]
- `StageScene` がsave可能なのは: opening demo中 / **Pause中** / **Play nerveに入って10 frame以降**。`MoonWorldBasementStage` と `SnowWorldLobby001Stage` ではautosaveしない。[Game code 1.0.0]
- 要求の種類:

| 種類 | 主な契機 |
|---|---|
| 即時 | Moon取得デモ終了、kingdom homeのscenario変更、stage開始、key取得、collect coin使用、kingdom解放、hint解放、Sphinxへの支払い、save load後 |
| 60 frame後 | checkpoint flag、collect coin取得、`setStartedObj`、shop購入、kingdom移動demoのload |

- 60 frameの遅延counterはPlay nerve中だけ減る。pause menuのsaveとoptionのsave/copyはこの経路を通らない。[Game code 1.0.0]

**save fileとload** [Game code 1.3.0]

- `FileN.bin` の構成: 0x00 CRC32（対象は [0x04, size)）/ 0x04 version 1 / 0x08 fileSize 0x20000C / 0x0C BYAML長（0x200000超なら失敗）/ 0x10〜 BYAML（v3）。**読み込み側のCRC検査は実質効いていない**。BYAMLの検証に通ればよく、無いキーは初期値のまま残る。`IsPlayDemoOpening` が真のsaveは、空ファイル扱い（もう一度初期化）になる。
- 1.3.0で1.0.0から増えたキー: `FootPrintIdx`、`JumpingRopeBestCount2`、`IsExistRecordJumpingRope2`、`FirstBalloonGame`、`BgSpecifyHistory`、`Vr`系、`HuntingBandMan*`。どれもtry系の取得なので、1.0.0のsaveも読める。1.0.0が書く `TimeBalloonSaveData` は1.3.0では読まれない。`IsUnlockAchievement` が真のsaveを読むと、1.3.0だけhint状態を直してから60 frame後のautosaveを予約する。
- **optionの「ロード」**: sceneをkillし、Destroyの後で **5 file全部を初期化してから読み直す**。その後 `setPlayingFileId` → 即時save要求 → BootLoadData → LoadStage と進む。読み込み後にquest・scenario・HomeStatusを直す専用の処理は無く、stage開始（`startStage`）で作り直される。
- **`resetTempSaveData(false)`** はsession状態を初期化する。対象はTempSaveData、CapMessageのboss data、地名表示、**scenario start cameraの既再生16個**、`QuestInfoHolder`、Koopa船の有無。呼ばれるのは `setPlayingFileId`、file切り替え、国間移動の依頼の中。

元ソース: [smo-practice-3 1.3.0のsave/load解析](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/reset_stage_save_load_130.md) / [smo-practice-3 reset stage設計（option load経路）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/reset_stage_design_fable.md)


- [Game code 1.3.0] 1.3.0でも同じ構造を確認した。`HakoniwaSequence::update` が「要求flagあり かつ 遅延counter 0」→ Destroy系でない → `SaveDataAccessSequence::isEnableSave` → PlayStage中なら `StageScene::isEnableSave` の順に見てから書き込みを始める。
  - 即時要求 `setRequireSave`: counter 0。呼び出し元35か所。
  - 遅延要求 `setRequireSaveFrame`: counter 60。呼び出し元15か所。**すでにcounterが動いていれば何もしない**（延長されない）。
  - 国間移動デモのscene初期化が終わると、遅延要求（60 frame）が立つ（上表の「kingdom移動demoのload」）。
- [Game code 1.3.0] **`setStartedObj` の表**（「一度始めたobject」の記録）は512件。同じ (stage名, ObjId) があれば何もしない。無ければ先頭から最初の空きに書いて遅延要求を出す。**空きが無ければ黙って捨てる**。読み込み時に件数の上限を確認しないので、513件以上のsaveはheapを壊す。
- [Game code 1.3.0] **save禁止flag**（`SaveDataAccessSequence` 内）: 起動時の `NoUse.bin`（約10 MB）の試し書きが失敗したときだけ1になり、play中に0へ戻す処理は無い。1の間はautosave・pause save・copy・deleteが要求を下ろして即座に戻る（windowもsave中iconも出ない）。
- [Game code 1.3.0] 書き込みは「今のfile」と `Common.bin` を積む。playing fileが−1だとCommonが2回積まれ、`FileN.bin` は書かれない。

元ソース: [smo-practice-3 reset stage解析A1/A2/A7/A12（autosave・StartedObj・save禁止）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/reset_stage_analysis_a1_a2_a7_a12.md) / [smo-practice-3 1.3.0のsave/load解析](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/reset_stage_save_load_130.md) / [smo-practice-3 国間移動デモの解析（reset stage第2段）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/reset_stage_stage2.md)

- autosaveの書き込みがgame frameの進行やRNGに影響するかは未確認。

元ソース: [LunaKit RE `re-batch2/stage-gamedata/shine.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/stage-gamedata/shine.md) §2–§3 / [LunaKit RE `re-batch2/stage-gamedata/savedata-autosave.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/stage-gamedata/savedata-autosave.md) §4

#### 29.12.1 ムーン取得演出中の死亡

[Game code 1.3.0] 通常ムーンは演出開始前に取得を記録する。演出中に死亡状態へ入ると演出を打ち切るが、メインのムーンとマルチムーンには同じ死亡判定がない。生身のMarioは演出専用状態で落下死の対象外になり、ダメージも無効。capture中は専用状態に入らないが、対象の更新が止まりMarioの位置も固定される。

[実行log 1.3.0] 砂の On the Leaning Pillar の取得演出中に LunaKit の Kill Player で強制死亡させた1例では、コインが46枚から36枚になり、約410F後にオデッセイ号前で操作が戻った。復帰後の表示はムーン1個で、再接触時にはコインが出た。RE裏付け: 一致（演出を中断しても取得済み）。通常操作で演出開始後に死亡する方法は未確認。取得と死亡を同時に起こす場合とは成立条件を分ける。

元ソース: [死亡と復帰の実測](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/a125532/docs/re/anyp-search-2026-12-24/neon-results.md#L55-L63)、[死亡判定の調査](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/a125532/docs/re/anyp-search-2026-12-24/neon-report.md#L7-L75)、[演出ごとの差](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/9e0dae0/research/moon-get-death.md)

#### 29.12.2 ヒントアートと操作復帰

[実行log 1.3.0] 湖の2P TASで `DemoShineGet` の開始をstep 0、座標が最初に動いたstepを操作復帰とした。Hip Dropで取った湖の通常ムーン（F3419）はstep 209、湖に埋まった都市のヒントアートのムーン（F6069）はstep 138で、復帰までが71F短い。§29.12の操作復帰後のDemoEnd区間はこの比較に含めない。

[Game code 1.3.0] `StageSceneStateGetShine::exeDemoShineCount` は、ゲームクリア前で対象ムーンの特定のフラグが立っていると枚数表示を開始せず次へ進む。[Game code推定] このフラグが「他国のムーン」を表すかは [未RE]。ヒントアート全件やクリア後にも同じ差が出るかは未確認。

元ソース: [湖の2P TASとカウント表示](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/a125532/docs/re/anyp-search-2026-12-24/opus-results.md#L21-L35)

#### 29.12.3 取得記録からムーン演出開始までの1F

[実行log 1.3.0] 取得記録を国別の枚数が増えた更新、演出開始をsceneが `DemoShineGet` になった更新として比べる。湖の2P TASでは次の差があった。

| 取得時の状態 | 枚数増加F | 演出開始F |
|---|---|---|
| 生身 | 3011、3419、3862、6069 | それぞれ同じF |
| capture中、直前がPlay | 4505 | 4506 |
| capture中、直前がStartStageBgm | 5403 | 5404 |

砂の国では生身でも、前の演出の `StartStageBgm`（F495）に2個目の接触を合わせるとF496にPlayで枚数が増え、F497に演出が始まった。接触を1F遅らせると両方F497。両試行で演出開始Fは同じで、このずれだけで演出を省略できた例はない。[未RE] capture中の遅れと生身の遅れが同じ処理に由来するかは未確定。

元ソース: [砂の比較と湖の取得ログ](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/a125532/docs/re/anyp-search-2026-12-24/opus-results.md#L3-L35)、[砂のキラーでの追試](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/a125532/docs/re/anyp-search-2026-12-24/opus-results.md#L37-L43)

#### 29.12.4 ムーンの加算先と重複判定

[Game code 1.3.0] `setGotShine` は登録上の国に加算する。ムーンの登録一覧に該当項目がない場合は現在の国に通常1個、マルチ3個を加算する。登録一覧と取得済み一覧は別で、この場合も取得済み記録は残る。ステージ名とObjIdが一致する通常ムーンの再取得では増えない。

[Game code 1.3.0] 店のムーンには取得済みでも1個加算する例外があり、この加算処理自体はクリア状態を問わない。購入の印は `exeBuy` で支払い時に立つ。[Game code 1.0.0] 店側の `ShopItemState::isBuyAlreadyShineBeforeGameClear` は、クリア前にその店の購入印か取得済み記録のいずれかがあれば購入済みと判定する。クリア前の二重購入は実証されていない。

元ソース: [国別の加算と店の購入判定](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/a12553207a614bb120bf67c2cfaf6d2359500efe/docs/re/anyp-search-2026-12-24/opus-warp-extras.md#L3-L21)

#### 29.12.5 滝の国のscenarioと自動取得

[実行log 1.3.0] 滝の国の初回訪問（0/5）からF46240〜54537（8,298F）の記録。ステージのscenarioと、ムーンの自動補完が参照する本編進行の番号は別々に変わる。

| 操作 | ステージ | 本編進行 |
|---|---|---|
| LunaKitで死亡させて復帰、または地図から旗へワープ | 1のまま | 0のまま |
| LunaKitでセーブを再読込 | 1のまま | 0 → −1 → 5F後に0 |
| LunaKitでscenario 2を指定して再入場 | 要求時に1 → 2 | 要求から43F後の開始処理で0 → 2 |

表は毎Fの値の比較で、同じ値の再書き込みは区別できない。最後の例では `startStage` が「初めてのムーン」（`obj214`）とBroodeのマルチムーン（`obj21`）の2件を記録し、表示は **0/5 → 4/5**。開始位置はオデッセイ号前。通常操作によるscenario 2への変更、5個の支払いと出発は未確認。

元ソース: [滝の国の自動取得と進行番号の記録](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/a12553207a614bb120bf67c2cfaf6d2359500efe/docs/re/anyp-search-2026-12-24/opus-warp-results.md#L19-L44)

### 29.13 国間移動（Odyssey飛行）とHomeStatus（1.3.0 code）

[Game code 1.3.0]（1.0.0名は照合による）

**HomeStatus**（`GameProgressData` のint 1つ。原則上がるだけ）

| 値 | 意味 | 書く場所 |
|---|---|---|
| 1 | ActivateHome | Cascadeで起動 |
| 2 | LaunchHome | Sand以降のhome開始時（`startStage`） |
| 3 | FindKoopa | world mapでMetroへ向かうときCloudが未解放 |
| 4 | CrashHome | CloudでKoopa Lv1撃破直後（`HakoniwaSequence::exePlayStage`）。Lostのscenario 1開始時も |
| 5 | RepairHome | Lostの修理デモ、またはLostのscenario 2開始 |
| 6 | BossAttackHome | world mapでBowser'sへ向かうときRuinedが未解放 |
| 7 | RepairHomeByCrashedBoss | Ruinedの修理デモ |

- 書き込み関数は「値が上がるときだけ書く」（例: `crashHome` は3以下のときだけ4にする）。例外として `checkAndChangeCorrectStatus`（`startStage` から）が、**Cloud以外の国で3→2、Ruined以外で6→5に下げる**。つまり3と6は「その国にいる間だけ」の値。

**国間移動の依頼**（`GameDataFile::changeNextStageWithDemoWorldWarp`）は次の順に処理する。
1. Boss Lv3 dataをresetする。
2. **HomeStatus 3なら行き先をCloudへ、6ならRuinedへ差し替える**（要求した国と着く国が一致しない）。
3. Mushroom訪問済みsaveなら、クリア済みの国のscenarioを上げる（§29.10追記）。
4. 前の国 = 今の国にする。
5. 入口 `""` で `changeNextStage` を呼ぶ。
6. 国間移動の印と次の国を書く。

この関数は途中で抜ける道が無い。holder側は、この前に `resetTempSaveData(false)` を呼ぶ。

**移動デモsceneの選択**（`HakoniwaStateDemoWorldWarp::exeLoad`）

| 順 | 条件 | stage |
|---|---|---|
| 1 | HomeStatus 4 | `DemoCrashHomeFallStage`（Koopaの攻撃〜墜落） |
| 2 | ワープ穴からの移動 | `DemoWorldWarpHoleStage` |
| 3 | WipeSkip中（下記） | 短い `DemoChangeWorldStage` |
| 4 | HomeStatus 3 | `DemoChangeWorldFindKoopaShipStage` |
| 5 | HomeStatus 6 | `DemoChangeWorldBossRaidAttackStage` |
| 6 | それ以外 | `DemoChangeWorldStage` |

- **WipeSkip中の短い飛行**: exePlayStageで次の3条件がそろうと、短い別sceneになる。
  - 国間移動の依頼がある。
  - wipeがすでに動いていて、その名前が `WipeSkip`。
  - Mushroomが解放済みかつ訪問済み。
  wipeが動いていなければ `FadeBlack` を始めるだけになる。
- 飛行デモの種類（`DemoChangeWorldScene::init`）: 1 = Sandへの初めての前向き飛行 / 5 = FindKoopa / 4 = BossRaid / 6 = Moon側へ（Moon未訪問）/ 7・8 = Moon側へ（訪問済み。前がMoon側か）/ 10 = Moon側から出る / 2 = それ以外。「前向き」は解放順の表での比較による。
- 移動デモの最初のstepで最大HP（3/6/9）を書く。全回復かは [Game code推定]。
- 着いた側の `StageScene` 初期化で `IsPlayAlreadyWorldWarp` が立ち、国間移動の印が下りる。

**飛行中のCappy会話**（`TalkDemoMoveWorld`）: save dataの `WorldWarpTalkData`（Prev[国]・Next[国]・Tips）を読み、前の国の話（未話かつMoon数が条件以上）・次の国の話（初めてか）・豆知識を決める。話した後にPrev/Nextを立て、**Tipsを1増やす（16で止まる）**。Tipsが16のときは豆知識の番号を乱数で引く（乱数の系統は未確認。§30）。会話で次の国の話を出すかは、`isAlreadyGoWorld`（未訪問か）で決まる。LostへのCrash飛行とMoonへの飛行では会話が起きない。国別save（Sand→Lake→Wooded→Cloud→Lost→Metro→Snow→Seaside→Luncheon→Ruined→Bowser's→Moon）でのTipsの値は 1/2/3/4/4/5/6/7/8/9/10/10。 → 乱数はGlobalRandom [Game code 1.0.0]（§30.1.2 の「国間移動中のCappyの豆知識」の追記）。

元ソース: [smo-practice-3 初到着の解析（HomeStatus）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/reset_stage_first_arrivals_fable.md) / [smo-practice-3 reset stage解析A1/A2/A7/A12（移動デモsceneと飛行の種類）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/reset_stage_analysis_a1_a2_a7_a12.md) / [smo-practice-3 reset stage第2段（A5 HomeStatus・A6 飛行会話）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/reset_stage_stage2.md) / [smo-practice-3 reset stage設計（国間移動の依頼）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/reset_stage_design_fable.md) / [smo-practice-3 NPC会話の調査（WorldWarpTalkData）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/npc-talk-refresh-research-2026-11-27.md)

#### 29.13.1 地球儀の地図を閉じたときの国の解放

[実行log 1.3.0] 湖を先に訪問し、森で16個支払った1例。地図が開いた時点の解放数は5。行き先を選ばずBで閉じると雲の国が解放されて6になった。手持ち0個で再度地球儀に帽子を投げると通常の移動確認になり、地図を開閉しても6のまま。支払い後に手持ちが残る条件は未測定。

元ソース: [森での支払いと地球儀の再操作](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/a12553207a614bb120bf67c2cfaf6d2359500efe/docs/re/anyp-search-2026-12-24/opus-warp-results.md#L3-L17)

### 29.14 初到着デモ・scenario camera・到着会話（1.3.0 code）

[Game code 1.3.0]（配置はromfs、見た目は個別に明記）

**国の初訪問byte**: `isAlreadyGoWorld` は国ごとのbyteを見る。0を書くのは `GameDataFile::startStage` の中だけなので、**着いた国のbyteは到着sceneの初期化の最初で必ず0になる**。「未訪問」として効くのは、出発から `startStage` まで（飛行デモの間）だけ。Capは新規dataの時点ですでに訪問済み。stage resourceの読み込み（`initAndLoadStageResource`）は `startStage` より前なので、resourceを選ぶ時点ではbyteはまだ立っている。

**到着時の最初のnerve**（`StageScene::init` 末尾。上から順に判定）

1. checkpoint warpで来た → `ArriveAtCheckpoint`
2. ワープ穴 → `AppearFromWorldWarpHole`
3. 今の国が未解放 → `StartStageBgm`（演出なし）
4. Capの起床actorが有効 → `DemoStageStartOpening`
5. 電線のactorが有効で名前が一致 → `DemoWorldIntroCameraBeforeAppearElectricDemo`
6. `StageEventDemo` の開始時演出 → `DemoStageStart`
7. 国間移動の到着（種別1または2）→ `DemoWorldIntroCamera`
8. `tryChangeDemo`、scenario camera、raceなど
9. Moon地下の倒れデモの条件 → `DemoPlayerDown`
10. 到着会話あり → `DemoStageStartCapManHeroTalk`

- `DemoWorldIntroCamera` の後の分岐:
  - `isCrashHome` 真: Odysseyから降りる演出（`DemoAppearFromHome`）を飛ばす。
  - それ以外: 降りる演出の後、scenario cameraがあれば `DemoScenarioCamera` → 到着会話。**scenario cameraが無い国では、到着会話を始めずに操作へ直行する**。
  - 降りる演出は、`ShineTowerRocket::initAfterPlacement` が「国間移動の到着、かつHomeStatusが4でも6でもない」ときだけ登録する。

**国ごとの初到着**（配置と分岐からの読み。Sand・Cascade・Capはlog確認済み）

| 国 | 初到着 |
|---|---|
| Cap | 起床デモ（`OpeningStageStartDemo`） |
| Cascade | 電線 → camera → 会話 `WaterFallStart` |
| Sand | 飛行 → 降りる → camera 3つ → 会話 `SandStart` |
| Wooded / Lake | 飛行 → 降りる → camera 2つ / 1つ |
| Cloud | FindKoopa飛行 → 降りる → Koopa Lv1戦 |
| Lost | 墜落ムービー → 倒れた会話 `ClashStart` |
| Metro | 飛行 → 降りる → camera 1つ → 会話 `CityStart` |
| Seaside / Snow / Bowser's | camera 1つ |
| Luncheon | camera 3つ |
| Ruined | BossRaid飛行 → 降りる演出なし → 紹介camera → 操作（推定） |
| Moon | camera 1つ → 会話 `MoonStart` |
| Mushroom | 飛行なしで紹介camera → 会話 `PeachSecond`（scenario 2） |
| Dark / Darker | 飛行 → 降りる |

- **Lostの初回**: CloudでKoopa Lv1を倒すと、`exePlayStage` が `crashHome` → `unlockWorld(Lost)` → Lostへの国間移動を依頼する。到着会話 `ClashStart`（scenario 1だけの配置）は `DemoPlayerDown` イベントを送り、**Marioが倒れたままUIキャンセルボタンを待つ**。墜落中のOdysseyはドアに入れない。
- **Cloudの初回**: `StageScene::init` は、FindKoopaのときだけ `KoopaLv1` を覚える。`exePlayStage` が毎frame「覚えたKoopaが死んでいるか」を見て、墜落へ進む。FindKoopaの間、Odysseyは出発させない分岐に入る。
- **Mushroomの初回はscenario 2**: scenario 1の配置にはOdysseyも到着演出も無い。Ending後の `exePlayStage` が `unlockWorld(Mushroom)` を呼び、Mushroomのscenarioを2以上にする。移動デモ種別2（飛行なし・紹介cameraだけ）で着く。MushroomのClearMainは1なので、scenario 1を指定してもすぐ2へ上がる。
- **Moon地下の倒れデモ**（`StageScene::exeDemoPlayerDown`）: save flag `IsPlayDemoPlayerDownForBattleKoopaAfter` が立っていて、stageが `MoonWorldBasementStage` のときだけ出る。決定かキャンセルの入力で終わり、一度出るとflagが下りる。[Game code 1.0.0]

**scenario start camera**: `exeDemoAppearFromHome`（または電線演出）の後で `StageSceneStateScenarioCamera::tryStart` を試す。候補（配置の `ScenarioStartCameraList`）は毎回先頭から走査し、link先の `QuestInfo` について次をすべて満たせば流す（Metroは追加条件あり）。
1. sessionの既再生配列（save dataではない。`resetTempSaveData` で消える）でまだ流していない。
2. 進行中questが1件以上ある。
3. 配置の `IsMainQuest` が非0。
4. そのquestがactiveか、進行中listの先頭と同じquest番号。

cameraとquestの対応は、cameraの `NoDelete_Shine` link先の `QuestNo` で決まる（例: Sand `obj1620→QuestNo 0`、`obj1621→1`、`obj1823→2`）。`tryStart` の呼び出し14か所のうち8か所はmain Moon取得後の場面にある。

**到着時のCappy会話**（`StageTalkDemoNpcCap`）: SaveObjInfoを、initのときと開始のときの2回読む。保存済みなら出ない。`isGameClear` かつ配置の `IsSkipAfterEnding` でも出ない。会話を見ると、そのactorが `StartedObj` に記録される（Cascade `obj1721`・`obj3069`、Sand `obj4878`、Lost `obj2594`、Metro夜 `obj13307`、Seaside `obj1388`、Moon `obj1293`。Wooded・Lake・Cloud・Snow・Luncheon・Ruined・Bowser'sは記録なし）。

**Capの起床デモ**（`OpeningStageStartDemo`、scenario 1の `obj327`）の内部進行:

| nerve | 内容 |
|---|---|
| `exeCameraAuto` | 500 step |
| `exeCameraTutorial` | step 180でRStickガイドを出す。**step 360以降、cameraの平面角が60°を超えると次へ**（無入力では進まない場合がある） |
| `exeWaitStandUp` | 自身のstep 45を超えてから、決定/キャンセルの **新規入力** を受け付ける |
| `exeStandUp` | step 155で子のCappyが逃げ出す。Marioのaction終了 かつ 子の逃げ出し開始で終了 |

- 子（`OpeningStageStartCapManHero`）は、`isEnableCap` が真なら即座に非活動になる。
- `IsPlayDemoOpening` byteを読むのは、sequenceの初期化とsave読み込み後の2か所だけ。`startStage` がこのbyteを0にする。

[実行log 1.3.0] 本物の初回のnerve列:
- Cap → Cascade: `DemoWorldIntroCameraBeforeAppearElectricDemo` → `DemoStageStartElectricDemo` → `DemoScenarioCamera` → `DemoStageStartCapManHeroTalk`
- Cascade → Sand: `DemoWorldIntroCamera` → `DemoAppearFromHome` → `DemoScenarioCamera` → `DemoStageStartCapManHeroTalk`

[棄却] 「起床デモは親のSaveObjInfoを未保存にすれば流れる」（`DemoStageStartOpening` に入るが進まなかった）、「Sandでcameraが出ないのはsessionの既再生配列だけが原因」。

元ソース: [smo-practice-3 初到着の解析（nerve順・国別一覧・Lost/Ruined/Cloud/Mushroom）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/reset_stage_first_arrivals_fable.md) / [smo-practice-3 Astra調査（scenario camera条件・起床デモ）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/reset_stage_astra.md) / [smo-practice-3 Astra調査依頼（本物の初回のlog）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/astra_reset_stage_request.md) / [smo-practice-3 reset stage第4段（Cap起床・Metro昼）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/reset_stage_stage4_cap_metroday.md) / [smo-practice-3 reset stage設計（初訪問byte・StartedObj）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/reset_stage_design_fable.md)

### 29.15 落下死（DeathArea）と即死床の処理順（1.3.0 code）

[Game code 1.3.0]（1.0.0名は照合による）

**落下死** は `PlayerActorHakoniwa::movement` → `PlayerActorBase::movement`（`LiveActor::movement` の後に `checkDeathArea`。decomp masterでMatching）→ `PlayerActorHakoniwa::checkDeathArea`（override）の順に呼ばれる [Game code推定: Hakoniwa側の `movement` が基底の `movement` を呼ぶ部分]。旧版の「`PlayerActorBase::control`」はdecompに存在しない名前なので改めた。
1. 死亡中・demo・Abyss・captureの除外を見る。
2. `al::isInDeathArea` が、自分の位置がstage dataの **`DeathArea` グループ** のareaに入っているかを調べる。
3. capture中なら `PlayerHackKeeper::sendMarioDeathArea` が、まずcapture対象へ `HackDeathAreaSelfCheck` を送る。**受け付けられればMarioは死なない**（例: Goombaの塔は一番下が安全なら死を拒否）。拒否されなければ `HackMarioDead` → 強制解除 → actorのkill。
4. Mario自身は、**安全地点への復帰が可能で HP が1より大きければ復帰経路**、それ以外は `PlayerDamageKeeper::dead` → 死亡記録 → `Abyss`。復帰経路はおたすけモードか復帰areaの中の非致死救済で、HP −1・無敵20f（[Game code 1.0.0]、下。`PlayerRecoverySafetyPoint::isEnableRecovery` はおたすけモードでは常に真、§2.10.1）。`ForceRecoveryKidsArea` は別のassist経路。

[Game code 1.0.0]（`PlayerActorHakoniwa::checkDeathArea` / `executePreMovementNerveChange`、`PlayerRecoverySafetyPoint::isValid`、`HackCap::isEnableRescuePlayer`）1.0.0でも同じ順序で、「復帰可能」の中身まで確認した。

```cpp
// PlayerActorHakoniwa::checkDeathArea（抜粋）
if (死亡中 || Demo || (Abyss && !落下からの復帰中) || capture開始デモ中) return;
if (ForceRecovery系のareaの中) { 復帰areaと安全地点を記録; if (isValid && HP > 1) goto 復帰; 復帰areaを外す; }
if (!isInDeathArea) return;
if (capture中 && !hackKeeper->sendMarioDeathArea()) return;     // capture対象が死を引き受けない
if (!recovery->isValid() || HP == 1) { dead(); …; setNerve(Abyss); return; }
復帰: damageForce(DamageInvalidCountRecovery 20);  // HP −1、無敵20f
      泡で安全地点へ戻す;
```

- `isValid` = `isEnableRecovery` かつ安全地点が記録済み。`isEnableRecovery` = **おたすけモード、または有効な復帰area（`ForceRecovery` 系）の中、または `HackCap::isEnableRescuePlayer`**。1.0.0の `HackCap::isEnableRescuePlayer` は**常に偽**（Decomp PR #1415 の `return false` と一致。仮実装とされていたが1.0.0でも `return false`）。したがって通常モードでの泡の救済は、復帰areaの中だけで起きる。RE裏付け: 一致（復帰経路 = おたすけモードの救済、と復帰areaの救済）。
- 復帰すると**HPが1減り、無敵20f**（`DamageInvalidCountRecovery`）。HP 1のときは救済されず死ぬ。
- 流砂で沈み切ったとき（`PlayerSandSinkAffect::isSinkDeathHeight`）も同じ「`isValid` かつ HP > 1 なら復帰、それ以外は死亡」の分岐を通る。**押しつぶし（`rs::isPressedCollision`）は復帰の判定をせず即死亡**。即死床（bit 6）の経路は §2.10 の判定順（[Game code 1.0.0]）で、damageの適用は無名関数（§2.10.1）。
- 死因の記録値は DeathArea 1、押しつぶし 3、流砂 4。[Game code 1.0.0] 値は `PlayerJudgeDeadWipeStart` の死因（`DeathType`: 0 Damage、1 Abyss、2 AbyssWithCapMsg、3 Press、4 SandSink、5 NoOxygen、6 IceWater）で、**死亡からwipe（`WipeMiss`）を始めるまでのframe数と、wipeの待ち**を決める。死亡状態のframeを数え、次のPlayerConst（コード上の既定値。romfs BYMLの実値は別）以上でwipeを始める。

  | 死因 | 記録する場所 | wipe開始 | wipeの待ち | コインの輪 |
  |---|---|---:|---:|---|
  | Damage（HP 0） | 既定 | 30 | 96 | 出る |
  | Abyss（DeathArea） | `checkDeathArea` | 30 | 30 | 出る |
  | AbyssWithCapMsg | `exeAbyss` の最初のframe（落下死のCappyの会話を出すとき） | 90 | 30 | 出る |
  | Press（押しつぶし） | `executePreMovementNerveChange` | 40 | 96 | **出ない** |
  | SandSink（流砂） | 同上 | 30 | 96 | 出る |
  | NoOxygen / IceWater | （今回の範囲外） | 30 | 96 | 出る |

  Abyss以外は前向きに描く（`isDeadTypeDrawForward`）。**落下死は30 frameでwipeが始まり、Cappyの会話が出るときだけ90 frame**。
  元ソース: [LunaKit Ghidra 1.0.0（`checkDeathArea`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L37173-L37270) / [LunaKit Ghidra 1.0.0（`exeAbyss`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L37133-L37161) / [master PlayerJudgeDeadWipeStart.cpp](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeDeadWipeStart.cpp) / [master PlayerConst.cpp L604–L617（既定値）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L604-L617)

元ソース: [bulk `checkDeathArea` L37173–L37268](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L37173-L37268) / [bulk `executePreMovementNerveChange`（押しつぶし・流砂）L31700–L31735](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L31700-L31735) / [bulk `HackCap::isEnableRescuePlayer` L18052–L18060](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L18052-L18060) / [master `PlayerRecoverySafetyPoint.cpp` L190–L201・L234–L236](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerRecoverySafetyPoint.cpp#L190-L236) / [master `PlayerDamageKeeper.cpp` L67–L78（`damageForce`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerDamageKeeper.cpp#L67-L78) / [PR #1415 `isEnableRescuePlayer` L3852–L3854](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L3852-L3854)
- 即死床（毒・2Dの火。§2.10 のbit 6）も、`executePreMovementNerveChange` 側で同じ「復帰可能かつHP>1なら復帰、それ以外は死亡」の分岐を通る。Abyssと一般の死亡処理は、死因を区別しない。

  溶岩（collision triggerの bit 3）も同じ「`isValid` かつ HP > 1 なら復帰」の分岐を通る。おたすけモードでは溶岩で跳ねずに泡で戻る（§2.10.1 の「溶岩・毒」の追記、[Game code 1.0.0]）。

- **captureが自分でDeathAreaを見て先に死ぬ経路**: Gamane、Goomba（塔の一番下も評価）、Paragoomba（`KuriboWingNrvDie`）、Megane、Tsukkun（`deathAndReset`）、Frog（`NrvDie`）。汎用の `tryKillByDeathArea` は、Koopaの攻撃の玉とLifeUpItemが使う。Koopa（capture）は `HackMarioDead` を受けると、DeathArea内なら `DeadFall`、外なら `Dead` になる。
- 1.0.0の `ForceAbyss` messageは参照0本で、未使用と推定。

元ソース: [smo-practice-3 落下救済の調査（DeathAreaの処理順・capture側の判定）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/fall_rescue_sol.md) / [smo-practice-3 毒救済の調査（即死bitの消費側）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/poison-rescue_sol.md)

### 29.16 NPCの初回会話と進行flag（1.3.0 code）

[Game code 1.3.0]（EventFlowの中身はromfs未展開）

- **一般NPCの「話しかけ済み」はsaveされない**。普通の `TalkNpc` とminigame受付NPC（`FigureWalkingNpc`、`RaceManStart`、`SnowManRaceNpc`、`JumpingRopeNpc`、`VolleyballNpc`、`RadiconNpc`、`CapSlotNpc` など）は、初回かどうかをactor内のboolでしか持たない。そのため、**stageを読み直すと初回の会話に戻る**。`TalkNpc::init` がsaveから初回flagを読むのは、Toad Brigade（`KinopioBrigade`）のときだけ。

| NPC | flag | 読むタイミング |
|---|---|---|
| Toad Brigade | `isOnFlagKinopioBrigadeNpcFirstTalk` | `TalkNpc::init` で1回 |
| amiiboおじさん（`AmiiboNpc`） | `isTalkFirstAmiiboNpc`（**true = 未会話**） | init で1回 |
| Glydon（`Kakku`） | `isTalkKakku` | init / `exeWait` ×2 / respawn復帰（1.3.0は4か所、1.0.0は2か所） |
| Music Toad（`CollectBgmNpc`） | `isTalkCollectBgmNpc` | 話しかけるたび |
| 旅するPeach | `isTalkWorldTravelingPeach` | 話しかけるたび |
| Hint Toad（`HintNpc`） | `isOnFlagHintNpcFirstTalk` | `judgeQuery`（ほかの状態より先に判定し、未会話なら必ず `"First"`） |
| Crazy Cap店員 | `isEnableExplainShopCoin`（国別） | 地域coinの説明は **最大3国まで** |
| amiiboヘルプ | `isEnableExplainAmiibo`（**saveされずRAMだけ**） | — |

- 会話に見えるが進行状態そのものであるflag:
  - `isStartWorldTravelingPeach`（旅するPeachの出現条件）
  - `isPayCoinToSphinx`（Sphinx・taxiへの支払い）
  - `isTalkedCapNearHomeInWaterfall`（CascadeのOdyssey付近のCappy会話。Cascadeの進行に直結）
  - Pauline（`TokimekiMayorNpc`）、New Donkのband集め（`SessionEventProgress`）
- 旅するNPC（`WorldTravelingNpc`）は status `Init` → `CityWorld0` → `WaterfallWorld0` → `LavaWorld0` → `MoonWorld0` → `PeachCastleWorld0` → `Last` → `LastAfter`。今のstatusに対応するEventFlow entryが今の国に無ければ、initで消える（`Init` はSandだけ）。
- 1.2.0/1.3.0で増えた会話系flagは `FirstBalloonGame`（Balloon Worldの説明）と、Labo VR関係（`IsVrPlayAlready` / `IsVrPlayInvited`）だけ。
- [Game code推定] Glydonの読み出しが1.3.0で増えた点（respawn復帰state）と、§32.1の Glydon Corner Clip（≤1.1）/ Skew Clip（1.2+）の関係は資料に無い。 [未RE]

元ソース: [smo-practice-3 NPC会話リフレッシュの調査](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/npc-talk-refresh-research-2026-11-27.md) / smo-practice-3 参照: BTT-Studio notes（World Traveling Status）（smo-practice-3 のローカル参照資料 `reference/BTT-Studio/notes.md`、git管理外のためリンクなし）

#### 29.16.1 Picture Match（Fukuwarai）の分岐と必要点数

[romfs 1.3.0]（`EventData/FukuwaraiNpc.szs` の会話flow、`LocalizedData/USen/MessageData/SystemMessage.szs` の `FukuwaraiMessage`）

Picture Matchの会話flowは、次の判定で分岐する（判定の中身はcode側）。

| 判定 | 使われ方 |
|---|---|
| `JudgeIsPlayFirstTimeThisScene` / `...Lv2` | このscene（今回のstage滞在）で初めてか。初回の説明を出すか |
| `JudgeIsGotShineFirst` / `JudgeIsGotShineSecond` | 1つ目・2つ目のMoonを取ったか。「Moonがある / もう無い」の会話、成功後に渡すかを分ける |
| `JudgeLv` | 今のlevel（1 / 2）。成功時にどちらのMoon（`ShineActor` / `ShineActorMoonLockOpened`）を渡すか |
| `JudgeSuccess` | 結果を5段階（0〜4）で返し、0・1が成功、2〜4が失敗（境界は下記） |

- 1つ目のMoonを取った後は「I made it a little harder!」（`ClearAndNextGame`）で次のlevelを勧める。合格点はmessageの中で `SuccessScore` という値で差し込まれ、romfsには数値が無い。[Game code 1.0.0] 合格点はLv1が60、Lv2が80（下記）。
- したがって**取得済みMoonのflag（save data）を変えると、会話の分岐と挑戦するlevelが変わる**。psyGamerの「必要scoreと会話に影響する」（2026-10-29 `1565315389607645225` `1565351550086422669`）と一致。
- levelの決め方（`FukuwaraiNpc::getNextLv`）、合格点と5段階の境界（`FukuwaraiNpc::judgeQuery` / `FukuwaraiWatcher::calcTotalScore`）は下記。

[Game code 1.0.0]（`FukuwaraiNpc::getNextLv` / `judgeQuery` / `init` / `receiveEvent`、`FukuwaraiWatcher::calcTotalScore`）+ decomp master（`FukuwaraiFaceParts`）

**level**: `Lv2` になるのは「1つ目のMoon（配置の `ShineActor`）を取得済み」かつ「Moon Rockが開いている、またはNPCごとのflagが立っている」とき。それ以外は `Lv1`。flagは顔モデルから決めてconstructorに渡す。flagの無いNPCでは、**1つ目を取っていてもMoon Rockを開くまでLv1のまま**（2つ目のMoonは `ShineActorMoonLockOpened` = Moon Rock後のMoon）。

[Game code 1.0.0] `FukuwaraiWatcher::init` はリンク先 `FukuwaraiFace` のモデル名が `FukuwaraiMarioFace` と一致したときだけ、`FukuwaraiNpc` の最後の引数にtrueを渡す。同じ値を各パーツの採点表の選択にも使う。RE裏付け: 一致（1つ目のMoon取得が両方に必要）。顔によってMoon Rockの条件が変わる。

| 顔 | 1つ目が未取得 | 取得済み・Moon Rock未開放 | 取得済み・Moon Rock開放済み |
|---|---|---|---|
| Mario | Lv1（60点） | **Lv2（80点）** | Lv2（80点） |
| Goomba（Kuribo） | Lv1（60点） | **Lv1（60点）** | Lv2（80点） |

[romfs 1.3.0] 両ステージの配置データを各15要素すべて確認した。顔はそれぞれ `FukuwaraiMarioFace` と `FukuwaraiKuriboFace`。2つ目のMoonへのリンク `ShineActorMoonLockOpened` はMarioでは全15要素にあり、Kuriboでは配列の4番目だけにある。リンクの有無と、コードのlevel判定に使う顔のflagは別の値。

元ソース: [顔のモデル名とNPCの生成](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f170dc1/research/re/ghidra100/re100_demo_picture.c#L397-L420) / [初期化時のMoon判定](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f170dc1/research/re/ghidra100/re100_bulk.c#L12959-L12982) / [次のlevel](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f170dc1/research/re/ghidra100/re100_bulk.c#L12998-L13024) / romfs 1.3.0 `StageData/FukuwaraiMarioStageMap.szs`・`StageData/FukuwaraiKuriboStageMap.szs` 内の同名BYML（`ObjectList` → `FukuwaraiWatcher` → `Links`）
元ソース: [LunaKit Ghidra 1.0.0（`FukuwaraiNpc::FukuwaraiNpc`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L1189-L1247)

**合格点（`SuccessScore`）** [Game code 1.0.0]: Lv1は **60**、Lv2は **80**。constructorが60にし、`init`（と会話の `End`）はLv2のときだけ80にする。80から60へ戻す処理は無い。したがって **Lv1は60点以上で成功**（60〜89が `Good`、90以上が `VeryGood`）、50〜59が `Normal`（失敗）。
元ソース: [LunaKit Ghidra 1.0.0（`FukuwaraiNpc::FukuwaraiNpc`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L1189-L1247) / [LunaKit Ghidra 1.0.0（`FukuwaraiNpc::init` のLv2で80）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L12970-L12982)

**判定（`JudgeSuccess`）**: 合計点 `S` から次の順に決める。

| 条件（上から順に判定） | 結果 | 成否 |
|---|---|---|
| `S ≥ 90` | `VeryGood` | 成功 |
| `S ≥ SuccessScore` | `Good` | 成功 |
| `S ≥ 50` | `Normal` | 失敗 |
| `S ≥ 30` | `Bad` | 失敗 |
| それ以外 | `VeryBad` | 失敗 |

したがって**90点以上は合格点に関係なく成功**、Lv2は80〜89点が `Good`。

**合計点**: 置いた各パーツの点を足して **+0.5 してから0〜100に収め、整数に切り捨てる**（= 四捨五入）。各パーツの点は `基本点 + 位置の点 × 位置の率 + 角度の点 × 角度の率`（decomp master、`calcScore` はNonMatchingMajor）。

| 顔 | パーツ | 基本 / 位置 / 角度の点（満点） |
|---|---|---|
| Mario | 眉L・眉R・目L・目R・口・ひげ | 3 / 9 / 3（15） |
| Mario | 鼻 | 2 / 6 / 2（10） |
| Goomba | 眉L・眉R・目L・目R・口 | 4 / 12 / 4（20） |

- 位置の率 = `(1 − min(水平距離 / 500, 1))²`（目標位置との水平距離。高さは無視）。
- 角度の率 = `1 − 角度差 / 180`（差は最大180°）。**Marioの鼻だけは180°対称**で `1 − min(差, 180−差) / 90`。
- 置いていないパーツは0点、名前が一致しないパーツは −5点。満点はどちらの顔も100。

RE裏付け: 差異 [Game code 1.0.0]。旧表の「角度9・位置3」はdecompの構造体のfield名に従ったもの。1.0.0の `calcScore` で各係数がどの率に掛かるかを全12パーツの定数表と照合すると、**位置の配点が角度の3倍**。上表は訂正済み。例えばMarioの眉は角度が正しくても水平距離が500u以上なら6点、位置が正しく角度が180°ずれていれば12点になる。

全パーツを正しい顔の採点対象として置いた場合、どちらの顔も基本点20・位置60・角度20。**水平位置が全て正確なら角度の得点が0でも80点でLv2に合格する**。逆に全ての水平距離が500u以上なら、角度が全て正しくても40点でLv1に届かない。

元ソース: [1.0.0の採点式](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f170dc1/research/re/ghidra100/re100_player.c#L1046-L1187) / [定数表との照合](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f170dc1/research/re/ghidra100/README.md#L22-L28) / [decompのfield順](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f170dc1/research/OdysseyDecomp/src/Npc/FukuwaraiFaceParts.h#L12-L18)

RE裏付け: 一致（psyGamerの「取得済みMoonのflagが必要scoreと会話に影響する」。Moonのflagでlevelが変わり、Lv2で合格点80）。

元ソース: [bulk `FukuwaraiNpc::init` L12910–L12995](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L12910-L12995) / [bulk `getNextLv` L12998–L13024](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L12998-L13024) / [bulk `receiveEvent` L13027–L13154](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L13027-L13154) / [bulk `judgeQuery` L13157–L13262](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L13157-L13262) / [bulk `FukuwaraiWatcher::calcTotalScore` L13265–L13304](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L13265-L13304) / [master `FukuwaraiFaceParts.cpp` L46–L58（配点）・L193–L269（各パーツの点）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Npc/FukuwaraiFaceParts.cpp#L46-L269)

元ソース: Discord（上記id）

#### 29.16.2 一人称からの会話とカメラ補間

[Game code 1.0.0] 一人称に入っても、カメラの補間中はまだ `PlayerJudgeActiveCameraSubjective::judge` が真にならない。判定先の `PlayerStateCameraSubjective::isStateActiveCamera` が真になるのは、状態が終了しておらず、nerve が `Wait` のときだけ。開始時の `Start` ではカメラを起動し、補間が終わると `Wait` に移る。RE裏付け: 一致（PR #1416 の判定先）。[未RE] 1.3.0 の会話開始時に同じ判定を使うかは未確認。以下の実測からは、短縮が生じる理由までは決まらない。

[実行log 1.3.0] 森の国で会話のAをF0、B連打をF+10から2F周期とし、右スティックを1Fだけ押し込む。数字はAからsceneのPlay復帰まで。押し込むために事前に立ち止まる時間は含まない。

| 相手 | 通常 | F−1に押す | F−2に押す | 補間終了F（通常 → F−2） |
|---|---:|---:|---:|---:|
| ガーデナ人（X −7950、Z −13014） | 148 | 148 | 98 | 60 → 10 |
| amiibo案内ロボ | 166 | 166 | 130 | 46 → 10 |
| 看板（X −4500、Z 約−2050） | 158 | 158 | 156 | 35 → 33 |

ガーデナ人と案内ロボはF−1でも一人称状態を観測したが、短縮はF−2で生じた。短縮量50F・36Fは補間終了の差と一致する。看板前で開始Zを−2113から−2112に変えると一人称が不発から成功に変わったが、復帰は両方158Fだった。

店員はAからShopまでを比較した。カメラ約72°、Mario 145°からAの4F前に押し込みを始めると8Fから4Fに短縮した。逆にカメラ145°、Mario 72°から同じ操作をすると1Fから4Fに延びた。向きも変わるため、会話相手ごとに同じ開始姿勢で比較する。[未RE] 補間時間を決める分岐と、会話以外のデモに適用できる条件は未確認。

元ソース: [主観カメラ判定の実装](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/5b61077f4cf5c461fdf128173be82166c182b498/research/OdysseyDecomp/src/Player/PlayerStateCameraSubjective.cpp#L86-L103)、[判定の呼び出し先](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/5b61077f4cf5c461fdf128173be82166c182b498/research/re/ghidra100/re100_bulk.c#L59852-L59880)、[OdysseyDecomp PR #1416](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/5b61077f4cf5c461fdf128173be82166c182b498/research/OdysseyDecomp-prs/pr-1416/files/src/Player/PlayerJudgeActiveCameraSubjective.cpp#L6-L11)、[森の国の25試行](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/5e0deb0/research/side-techniques/wooded-talk-130.csv)、[入力と計測条件](https://github.com/Asitano-Syuyaku/smo-tas-reference-private/blob/5e0deb0/research/side-techniques.md#L102-L116)

### 29.17 60 FPS clip timing cue（外部資料）

[要再検証] 外部spreadsheet「60 FPS Clip Adjustment Cues - General Adjustments」の訳から、ゲーム側の間隔として読める値だけを抜き出した。動画retime用の目安で、code確認も実機計測もしていない。値は「Synced（映像とゲーム更新が揃っている）」の列のもの。

| cue | 間隔 |
|---|---|
| Pylon（電柱）の発射 | 火花の **30 frame後**。別の測り方: Type 1 cutsceneのcueから **16 frame後**（Desyncedでは15） |
| sub areaの暗転 | M形wipeが正面を向いた画面の **14 frame後**（最小になった画面の6 frame後）。暗転の最初のframeでMが正面なら **52 frame後** |
| sub areaの明転 | fadeの最後のframeの **18 frame前** |
| checkpoint warpの暗転 | マークが消える最初のframeから「2:48」後（単位は原文のまま） |
| Moon tick | Moonが持ち上がる前に、所持数へ加算される |
| 国の選択 | 名前の枠が真っ白になった **次のframe** から黒が閉じ始める |
| KFR | 「GO」のframeでcounterは0.00。timerは1 frameに .01〜.02 進む |

白い暗転・絵画の暗転には確かなcueが無い。Multi Moonの暗転・Mechawiggler・Robobrood・cannon・doorなどは画像前提で、数値が無い。

元ソース: [smo-practice-3 60 FPS clip補正の目安（日本語訳）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/CLIP_TIMING_CUES_ja.md)

### 29.18 Trick jumpの作り方と実測の注意点

[実測 1.3.0] SandWorldUnderground000Stage（scenario 4）の edge triple（ledgeからTriple Jumpで対岸へ渡るtrick）を、Moonwalk triple（§3.6・§3.7）で奥へ着地させた作業から分かった手順と注意点。数値はこの足場での値で、一般値ではない。考え方（どこから調整するか、何が限界を決めるか）は他のtrick jumpにも使える。

#### 手順

| 段階 | やること | 確認する値 |
|---|---|---|
| 1. 開始状態 | `/tp`（位置と姿勢の quaternion）でsegment開始を固定し、`/absStick on` を入れる（§26）。TSVに書いた区間だけ自動で有効になる | TP直後の位置・Facing |
| 2. 地上〜踏み切り | TSV-TAS-2（§27）で入力を書き、LunaKitで再生する。毎frameの位置・state名・Facing（yaw）を記録し、前回と比べる | 最後の接地frameの位置、踏み切りframeの位置・速さ・速度の向き |
| 3. 空中 | 実測した踏み切り（位置・速さ・速度の向き）をVCに入れてSolveし（§23.2）、出力をTSVへ展開して踏み切りの後ろへつなぐ | 1回目のCB、Dive CB、着地位置 |
| 4. 限界探し | 1要素ずつ動かす（TP位置を1u単位、Facing、stickの強さ）。成功と失敗の境目を細かく調べる | 成功する最大値と、失敗したときの失敗の種類 |
| 5. 解き直し | 踏み切りが変わったらVCを解き直し、ゲームで流し直す | 着地位置の差 |

失敗は早い段階から順に切り分ける。今回の失敗は次の順に出た。coyoteに入らない → 踏み切りが浅い → 1回目のCBが外れる → Dive CBが外れる → 着地が届かない。前の段階が合っていないまま後ろを直しても直らない。

#### 踏み切り（Moonwalk / Waiting-state coyote）

- 二段目（Double Jump）を **縁のぎりぎり外** に着地させる。着地frameに足がすでに足場の外にあれば、Waitのままcoyoteに入る（§3.7）。水平の速さは保たれ、縦は −3, −6, −9, −12, −15（合計 −45、§3.6の5f）と落ちる。5f目にTriple Jumpを押す。
- 着地が縁の内側だと、Waitで止まって速さを失い、Triple Jumpが弱くなって落ちる。外へ出しすぎると、着地せずに落ちるか、WallCatch（ledge grab）になる（§3.7）。
- 境目は1u単位で動く。TP位置を1uずつずらして、成功する最大値を探す。今回は「最後の接地X」で、Facing yaw 253°で 29269.1（+1uで落下）、yaw 270°（真後ろ）で 29269.9（+1uで落下、+3uでWallCatch）、速さ24.00・yaw 273°で 29270.3 だった。
- この足場では、Facingを真後ろへ17°回しても、限界は0.8uしか外へ出なかった。§3.6.1のrotation依存（最大約30u）は、ledgeの形で効き方が大きく変わる。

#### 速さ

- Jump系の水平初速は `min(h, 24)` で、着地frameに合計速度を `cap` へ切る（§3.8）。ベクトリングで超えた分は着地で失われ、Moonwalkの速さは二段目の着地の速さそのものになる。なので、踏み切りの速さの上限は **24** で、前半を作り直しても24を超えられない。
- 速さを削る原因は、速度と逆向きのstick成分。前後成分が逆向きだと加速は Back 1.0（§5.1）なので、小さなstickでも影響が大きい。今回は二段目の踏み切りframeに入れた、Facingを回すための `ls(.11; 180)` で、1frameに約0.03〜0.08減速していた。stickを `.02` に弱めると、速さは 23.999 になった（Facingは回りきらずyaw 273°）。着地は約3.7u奥になった。
- Facingを合わせる入力を増やすと速さが落ちる。Facingを変えても限界の位置があまり変わらない足場では、速さを優先する。

#### VCに合わせるときの注意

- **camera**: `/absStick on` で使うなら、VCは `cameraType` を ABSOLUTE にする。出力の `ls()` 角度がそのまま使える。CUSTOM（90°）で解くと180°ずれた。
- **初速の向き**: Solveでは、初速の向きをtargetの方位から決める。実測の速度の向きに合わせるには、targetを踏み切り点のまわりで回す（今回は1.5°）。Calculate（INITIAL_ANGLE）に切り替えても、うまくいかなかった。`SOLVE_DIVES` は「Could not reach target height」で止まった。
- **初速の大きさ**: 実測23.97ではなく、`initialHorizontalSpeed` 23.2 を入れて合わせた。縦（y）はVCとゲームで完全に一致した [要再検証: 23.2が必要だった理由は切り分けていない。同時に下のmotionのずれも直している]。
- **initialRotation**: 独自の値を入れると、jumpの縦のmodelが崩れた。使わない。
- **motion入力のframe（script type）**: VCの出力形式（`scriptType`）は **「TSV-TAS (Lunakit)」（2）** を選ぶ。この形式では、VCがmotion（`m-u` など、帽子投げの振り）を自動で **1f前** に置く（`VectorDisplayWindow` の `shiftMotion`、コードのコメントは「newer mods where motion inputs have to be 1f earlier」）。「TSV-TAS (Practice Mod)」（1）で出力してLunaKitで流すと、振りが1f遅れ、帽子投げのFacingが約40°ずれ、Dive CBが外れた。1fの差は、ゲームが振りを入力の1f後に認識すること（avgMのピークで成立、§25.2.1）で説明できる。smo-practice（Practice Mod）は振り判定を通さずに、押したframeに振りの結果を直接書く（§25.2.2）。LunaKitの不具合ではない。
- **予測と実測の差**: VCの予測より、ゲームの方が約16u奥に着地した（予測33110.9、実測33127）。縦は一致し、ずれは水平だけ。
- **Edge Cap Bounce Angle Tolerance**（`diveCapBounceTolerance`、既定0.01°、0〜1）: CBが成立する角度の範囲の幅がこの値以上あるときだけ、その投げ方を採用する安全側の設定。距離は伸びない。今回は0〜1のどれでも出力が同じだった。
- **解き直しの効き**: 踏み切りが約6u・速さが0.03変わっても、VCの解き直しで変わったのはstick角の0.01〜0.02°だけで、着地の差は0.2u（誤差の範囲）だった。踏み切りが少し変わっただけなら、前の空中入力がそのまま使える。

#### VCの総当たり

[Current code: VC 0fa6d00 + headless実行]

- VCのSolveは **single-thread** で動く。独立した入力候補は複数のJVMで並列に計算できる。
- 今回は、midair preset（6種）× `framesMoonwalk`（4/5）× `rightVector` × `tripleThrow` × `hctType`（3）× `vectorAngle`（60/75/90）× `diveTurn` × `optimizeCT1Falling` × turnarounds の3456通りを比較した。
- 結果（この足場）: 最良は MCCT First・5f・`tripleThrow` YES・`diveTurn` YES・`optimizeCT1Falling` YES・turnarounds あり。CB Firstは約5u短く、Simple Tech / Rainbow / Spinless は target高さに届かなかった。midair「None」はすべてエラーになった（`Index 0 out of bounds`）。`hctType`・`vectorAngle` は結果に影響しなかった。
- 総当たりは、踏み切りを決めてから1回やれば足りる。踏み切りの小さな変化では、最良の設定は入れ替わらなかった。

#### どこが限界かの判断

trick jumpの到達距離は、(1) 踏み切り位置（縁の限界）、(2) 踏み切りの速さ（Jumpの上限24）、(3) 空中の動き（VCの最適解）の3つで決まる。3つとも限界に届いていれば、そのrouteでの最大。それ以上は、route（入り方・使う技）を変える必要がある。今回は、最初の版から X で約100u、Z で約160u奥に着地した。

---

## 30. RNG / Desync

### 30.1 known RNG-sensitive examples

- Goomba movement: RNG dependence。
- Mechawiggler:比較的controllable。
- Seaside tide。
- Lost Kingdom tree bob等。

初期のRE資料では、上の4例と個別の抽選処理の対応は未整理だった。— 元ソース: [LunaKit RE `re-batch2/rng/03_users.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/rng/03_users.md) §1.1・§5

[Game code 1.0.0] Goombaの徘徊と潮の初期化では、使う乱数が異なる。

- **Goomba**: 歩き回り（`KuriboHack::exeWander`）は共通の `EnemyStateWander` を使う。待機は `120 + getRandom(60)` step、歩きは `100 + getRandom(50)` step で、歩き始めに `isHalfProbability` で左右どちらに **1°/frame** 曲がるかを決める。1回の「待機→歩き」で **GlobalRandomを3回**進める（`al::getRandom` はGlobalRandom）。どこで止まり、どちらへ曲がるかが乱数で変わる。
- **tide**: seedの経路は §30.1.3で解決（`RandomTextureKeeper` のtick seed。GlobalRandomとは別）。
- **tree bob**: 葉の揺れは `BendLeafTree`（§30.1.4）。
- **Mechawiggler**（初期の記述では「Mechawiggler・tree bob」）: 対応するclassを特定できなかった [未RE]（§30.1.2の `Mofumofu` がMechawigglerかは未確認のまま）。

元ソース: [LunaKit Ghidra 1.0.0（`KuriboHack::exeWander`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_capture.c#L67689-L67812) / [master EnemyStateWander.cpp L29–L60](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Enemy/EnemyStateWander.cpp#L29-L60) / [master MathUtil.cpp L891–L910（`getRandom` はGlobalRandom）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Math/MathUtil.cpp#L891-L910)

#### 30.1.1 RNGを進める処理（1.0.0 code）

[Game code 1.0.0]

GlobalRandomを使う処理はMapObj・NPC・敵・bossに集中する（直接呼び出し530か所程度）。**見た目・音だけの処理もGlobalRandomを進める**ので、間接的にboss等の抽選結果を変える。

| 処理 | 進むタイミング |
|---|---|
| 土管迷路（`DokanMazeDirector`） | 正解の土管が未確定の間、**毎frame 1回**消費して捨てる |
| 雨（`al::RainTextureKeeper`） | 雨が有効な間、**毎frame**最低1回 |
| 鳥の集まる場所（`BirdGatheringSpotDirector`） | 選択可能な地点がN個なら、領域選択に max(N−1, 0) 回。出現位置等は別（§30.6） |
| 敵・NPC・動物の徘徊、待機action抽選 | 各自のtimer・状態遷移時 （Goombaの徘徊は「待機→歩き」の1回で3回、§30.1の追記） |
| 効果音の要求（乱数parameterが無いものも） | 要求ごとに2〜3回、設定により最大7回 [Game code 1.0.0]（§30.6） |
| BGM区間の抽選（`al::BgmLine::update`） | 再生中の区間が終わったとき（30.3.1） |
| 回転補間（`al::turnQuat` 系） | 今の向きと目標が**ほぼ真逆**のときだけ、微小な乱数摂動で3回消費 |
| 待機animの開始frame（`al::startActionAtRandomFrame`）、破片の回転、コインの飛び出し速度 | actor出現時など |

元ソース: [LunaKit RE `re-batch2/rng/02_timing.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/rng/02_timing.md) §3 / [LunaKit RE `re-batch2/rng/03_users.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/rng/03_users.md) §1–§1.1 / [LunaKit RE `re-batch2/rng/01_rng_core.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/rng/01_rng_core.md) §3（`turnQuat` 系）

#### 30.1.2 個別の抽選（1.0.0 code）

- **土管迷路:** 各階層の正解出口は出口数の一様抽選。最上位の最初の正解はstage init時に決まるが、最初の出口に入るまで毎frameRNGを進める。下の階層は、前の階層で正解に入って出たframeで確定するので、**入るframeを変えると下の階層の正解が変わる**。はずれて最初に戻ると全階層を確定し直し、Moon出現時のbonus item条件も失う。[Game code 1.0.0]（処理）/ [Game code推定]（play上の意味）
- **Bowser戦の帽子投げ（`KoopaStateThrowCap`）:** 帽子の「種類」をslotへ配るshuffleだけが乱数（damage段階ごとの種類数1/2/3、個数はlevelにより {1,3,5} または {1,2,3}）。**本物の帽子の位置は乱数を使わず**、shuffle結果と「同じdamage段階で何回目か」から決定的に選ばれる（最後の種類の個数が3〜6なら固定pattern表、それ以外は回数のmod）。[Game code 1.0.0]
- **Mofumofu（壁に沈んで出てくる移動、どのbossかは未確認）:** 次のrailを一様抽選 → 半々でrail逆走 → rail上の開始点を抽選。[Game code 1.0.0]（処理）/ boss名は未確認
- **amiiboヘルプ（Mario・Peach・Koopa以外のamiibo）:** `al::getRandom(4)` で0ならハート、1〜3ならその枚数のコイン（§29.7.1）。[Game code 1.0.0]

- **国間移動中のCappyの豆知識:** 豆知識の番号は通常、save dataのcounter（Tips）順に進み、counterが上限16に達した後は乱数で引く（§29.13）[Game code 1.3.0]。1.0.0も同じ [Game code 1.0.0]: `addTipsId` はcounterを1ずつ増やして16で止め、`getTipsId` はcounterが16のときだけ `al::getRandom(16)`（0〜15）を返す。`al::getRandom` は **GlobalRandom**。したがって**豆知識を16回見た後のsaveでは、国間移動の会話で豆知識を引くたびにGlobalRandomが1回進む**（何回呼ばれるかは呼び出し元がdecompile出力に無く [未RE]）。
  元ソース: [LunaKit Ghidra 1.0.0（`getTipsId`・`addTipsId`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_scene.c#L98844-L98876)

元ソース: [smo-practice-3 reset stage第2段（A6 飛行会話）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/reset_stage_stage2.md)

- 30.1のexampleのうち、Mechawiggler・tree bobはcode上の抽選処理との対応が未整理（Goombaとtideは30.1で解決）。

元ソース: [LunaKit RE `re-batch2/rng/03_users.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/rng/03_users.md) §2–§4

#### 30.1.3 Seaside・Lakeの潮（OceanWave）とAirswim

**異常な水位が起きる仕組み（2026-12-25に確認）**

特定のseedでは、波の計算がNaN（非数）になり、**水面全体が同じ高さの平らな面になって、描画では水面が見えなくなる**。場所による高低の分布は無い。

1. 潮の初期化shader（`alOceanInitSpectrum`）は、乱数textureを元に `GpuRandom` で一様乱数を作り、`sqrt(-2*log(u1))*cos(2*PI*u2)` で正規乱数にする。0のcheckが無いので、`u1`（1組目）または `u3`（2組目）がちょうど0だと `log(0)` になる [romfs 1.3.0のshader source]。
2. 1マスでも壊れると、FFTで64×64の全マスに広がる。seed `4473966` を固定した1.3.0では、変位texture（64×64×4成分）の全要素が `0x7fff`（NaN）だった [実行時メモリ 1.3.0]。
3. CPUがtextureを読む `al::getF32FromLinearTextureF16` は、NaNと無限大を特別扱いせず、普通の数として変換する。`0x7fff` は **131008** になる [Game code 1.0.0 / 1.3.0]。

| version | 波の高さ | 結果 |
|---|---|---|
| 1.0.0 | 131008 × 倍率。制限なし [Game code 1.0.0] | 水面がstageのはるか上になり、空中でも水中と判定される（Airswim）。seed `4473966` で水面が消え、湖の空中（(-3709, 1505, -420) 付近）でSwim stateになることを確認した [実行 1.0.0、yuzu]。スタート地点の真上（(700, 1491, 6350)）ではSwimにならず落下したので、**泳げる場所は限られる**。範囲と理由（深さの倍率など）は未確認 |
| 1.3.0 | 倍率を掛けた後、−200〜+200に制限 [Game code 1.3.0] | 上限の+200で一定 [Game code推定]。ゲームでも水面が消え、水位が通常より高いことを確認した [実行 1.3.0、yuzu]。水面の正確な高さは測っていない |

- どちらのversionも、波の高さには水の深さによる倍率（深さ²）が掛かる場所がある。そこでは高さが下がりうる（1.3.0の制限は倍率の後）。
- **異常になるseed**: 約3.3万個に1個（最初の2^28個のうち8025個）[計算]。最小は `14202`（[一覧](research/ocean-nan-seeds.md)）。`14202`・`4473966`・`15938116` は1.3.0、`4473966` は1.0.0のゲームでも異常になることを確認した。計算で正常となる `11593`・`182552` は、ゲームでも正常だった。
- **壊れないが極端なseed**（[一覧](research/ocean-extreme-seeds.md)）: 0〜120秒の最高・最低は、湖では普通のseedで約±24 u、最も極端なもので約±40 u、最も穏やかなもので約±19 u。海の国では普通で約±144 u、極端で約±290 u（1.3.0では±200 uで切られる）、穏やかで約±56 u。seedで選ぶ効果は海の国の方がずっと大きい。水面全体の平均の高さはseedで変わらない。
- Discordの頻度 約0.003（本人が未確認と付記）は、この計算の約0.00003より2桁高い。差の理由は分かっていない。
- **計算の再現**: 波は、seedと、stageを読み込んでからの時間だけで決まる。乱数textureの読み方を「座標は折り返し（mirror）、補間の重みは8bitの最近接、結果は16bit浮動小数へ丸め」とすると、1.3.0（yuzu）の湖で読んだ波の高さと相関0.993・0.996で一致した（2つのseed、各256点）。波の時計は200から始まる（湖は実時間と同じ速さ、海の国は0.6倍）。補間の丸めはGPUに依存しうるので、実機で同じになるかは未確認。
- **1.0.0の倍率**: 波の高さの倍率は `setGridMeshParam` の2番目と3番目の引数の積で、presetにより約2〜4 [Game code 1.0.0]。NaNのときの水面は、深さによる倍率が1なら基準より約30万〜50万 u上になる計算 [Game code推定]。
- **seedの固定**: LunaKit（1.0.0 / 1.3.0）の `Param Editor` → `Ocean` → `Fix Wave Seed`。次のstage読み込みから反映される。1.0.0と1.3.0で動作を確認した。元ソース: [LunaKit `8817936`](https://github.com/Asitano-Syuyaku/Lunakit-private/commit/8817936)
- NaNの符号とbitはGPUに依存しうる。上の `0x7fff` はyuzuでの値で、実機では未確認。
- 下の [Discord研究]・[Game code 1.0.0] のうち、「高さがNaNになり水中と判定されない」「要素が0になる確率から約6.1%」という記述は、この結果と合わない（各所に訂正を付けた）。

[Discord研究]（Intral 2026-11-23 `1574327505945362485` `1574327647822155860` `1574328489862107169` `1574328518664519762` `1574328670267637761`、Intral 2026-11-28 `1576042650711228630` `1576043043176448084`、`.-.-.` 2026-11-28 `1576186309934977250` `1576187121763356844` `1576211588342616215` `1576211803761934397` `1576212366805307487` `1576212519494885537` `1576212671211110451`、Xiivler 2026-11-25 `1575289501507526677`）

- Lake・Seasideの潮（波の高さ）は乱数で決まる。stageへ入った時点のsystem tickをseedにし、そのstageを出るまで変わらない。seedを固定するmodでは、reload stageで同じ潮が戻る（Intral、`.-.-.`）。
- 潮はGaussian関数で作られ、`log` が0にならないようにするcheckが無い。特定のseedでNaNになり、1.0ではAirswimになる。tetraの「計算は shader の中か」に `.-.-.` は「yes」と答えた。見えない水・陰影の乱れも同じ原因、とも言う。Airswimの確率約0.003は本人が「確認していない」と付けている。
- 1.1以降で直ったはずなのに弱いAirswimが残る理由は分かっていない（Intral）。`.-.-.` は「1.2は水を±200にhard capする」と言う。
- Xiivlerは「波がCT / home stratの速さに影響する」と推測（自分のSeaside TASのばらつき。他の部分が原因の可能性も本人が付記）。seedを固定してもSeaside KFRのscriptの再生は約50%（Intral）。

[Game code 1.0.0]（decompのheader・symbol）+ [romfs 1.3.0]（配置）

- 潮の水面は `al::OceanWave` で、`al::IUseFluidSurface`（流体面の共通interface: `calcIsInArea` / `calcPos` / `calcNormal` …）を実装している。Marioや敵の水面探索（`al::WaterSurfaceFinder` → `al::calcFindWaterSurface*`）は `FluidSurfaceHolder` に登録された流体面から、位置を含み、平らな水面までの距離が最も近い面を選び、その面の `calcPos` で水面の位置を得る（`FluidSurfaceHolder::tryFindFluidSurface` はdecompでNonMatching。`calcFindWaterSurface*` 自体はNotDecompiledで、これが `FluidSurfaceHolder` を引くのは [Game code推定]）。つまり **Marioが触れる水面の高さは、描画用の波と同じ `al::OceanWave` が返す値**である。
- `al::OceanWave` は `OceanWaveTexture`（`drawInitSpectrum` / `drawUpdateSpectrum` / `drawDispToNrmFold` を持つ）で波の変位textureを作り、CPU側は `tryCalcWaveHeight` / `tryCalcWaveDisplacement` と `OceanWaveTexture::getDisplacementTextureData` で高さを読む。**波の形はGPUの描画passで作ったtextureをCPUが読み戻し、そのまま高さに足して当たり判定に使う** [Game code 1.0.0]（下の「高さの式」）。初期spectrumをGPUで作るなら、`.-.-.` の「NaNはshaderの中」と矛盾しない。shaderの中の計算は実行ファイルからは確認できない。
- 配置: Lake・Seasideのhome stageに `OceanWave`（`NatureList`、`ConfigPreset` 0 / 1 / 3、基準の高さ Y=470）がある。Intralの「Lakeとseaside」と一致。
- [未RE] 1.0.0で確認したのは乱数textureの生成と、波の高さがSwim判定に入る経路。shader内で実際に `log(0)` が起きるか、1.2で報告された±200の制限がどこで掛かるかは未確認。 → 1.3.0ではどちらも解決（節の先頭）。±200の制限は `al::OceanWave::tryCalcWaveHeight` の中にある。1.2.0は未確認。

[Game code 1.0.0]（`al::OceanWave::tryCalcWaveHeight` / `calcPos` / `tryCalcWaveDisplacement`、`al::OceanWaveTexture`（constructor・`drawInitSpectrum`）、`al::RandomTextureKeeper::makeRandomTexture`、`al::isInWaterPos`、`OceanWaveActor::control`）

**高さの式**（CPU側）:

```cpp
// al::OceanWave::tryCalcWaveHeight（抜粋）
h = 0;
if (波のsimulation有効) h = FluidSimulateWave の高さ × 倍率;        // 波紋
depthRate = (深さtexture有効) ? 深さ² : 1;
cell = 水面meshの格子のうち位置を含む枠（無ければ false を返す）;
h += 基準の高さ + depthRate × 振幅1 × 振幅2 × 変位texture(cellの中の位置).y;  // GPUで作ったtextureをCPUで読む
if (深さ補正有効) h -= (深さ − 0.5) × 係数;
return true;   // calcPos は false のとき基準の高さを使う
```

- **変位textureの値をそのまま足す。NaNのcheckも上下のclampも無い**（1.0.0）。textureにNaNが入れば、Marioが触れる水面の高さもNaNになる。Discordの「1.2で±200にhard cap」は、1.0.0にcapが無いことと矛盾しない（1.2側の位置は1.3.0の命令で確認する）。RE裏付け: 一致（1.0.0にcapなし）。
- **初期spectrumの乱数**: 波の初期spectrumは、sceneの描画初期化（`al::GraphicsSystemInfo::init`）で作られる `al::RandomTextureKeeper` の乱数textureを使う。`drawInitSpectrum` はshaderの variant `USING_GAUSS_RANDOM = 1` を選び、`uRandomTex1D` に `RandomTextureKeeper` の乱数textureを渡す。したがって**潮の形は `RandomTextureKeeper` の乱数で決まる**。`RandomTextureKeeper` は自前のRandomをtickでseedする（§30.2.2）ので、Intral・`.-.-.` の「stageに入った時点のtickで決まる」と一致する。RE裏付け: 一致（GlobalRandomとは別系統。§30.2.1でstage名からseedし直すGlobalRandomを固定しても、この経路の乱数は固定されない）。
- **0が入る確率**: `makeRandomTexture` は `[0,1)` の一様乱数（23bit）を作り、16bit浮動小数に変換してtextureへ書く。変換は**2^−14 未満の値を0にする**（非正規化数を使わない）。したがって各要素が**ちょうど0になる確率は 2^−14 ≈ 6.1×10^−5**。Gaussianの作り方（Box–Muller等で `log(u)` を取る）がshaderの中にあり、0のcheckが無ければ、ここで `log(0)` が起きる。shaderの中は実行ファイルから読めないので、この先は [推定]。要素数は一部が分かっている [Game code 1.0.0]: `RandomTextureKeeper` は幅 **256** の1次元textureを作り（`LutTexture(形式, 256, 0, 0)`）、`makeRandomTexture` は1 texelに4成分ずつ乱数を書く。したがって要素は **256 × 4 = 1024個** [Game code推定: 書く回数が幅の値で決まる読み]。各要素が0になる確率は 2^−14 なので、**1024個のどれかが0になる確率は約 6.1%**（`1 − (1 − 2^−14)^1024`）。shaderがどの成分を `log` に渡すか（全部か、Box–Mullerの片方だけか）で実際の確率は変わる [推定]。 **訂正（2026-12-25）**: texture の値が0なだけでは `log(0)` にならない。値は `GpuRandom` で変換されてから使われ、その出力が0のときだけ壊れる。6.1%という見積もりは誤り。
  元ソース: [LunaKit Ghidra 1.0.0（`RandomTextureKeeper::RandomTextureKeeper`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L31635-L31655) / [LunaKit Ghidra 1.0.0（`makeRandomTexture`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L123475-L123542)

- **Swim判定**: `al::isInWaterPos` は、まず `WaterArea` のareaを調べ、無ければ `FluidSurfaceHolder::calcIsInFluid(位置, "Water")` で「位置を含む水面」を探す。潮の場合、含むかどうかは `al::OceanWave::calcIsInArea` が決める。[Game code 1.0.0] `calcIsInArea(位置)` は `tryCalcWaveHeight` で高さ `h` を求め（格子の外なら基準の高さ）、`isNearZeroOrLess(位置.y − h, 0.001)`、つまり **`位置.y − h ≤ 0` または `|位置.y − h| < 0.001` のとき真** を返す。`h` がNaNなら差もNaNになり、**どちらの比較も偽なので「水の中ではない」** になる。したがって `al::isInWaterPos` の潮の経路は、NaNの潮ではMarioを水中と判定しない。この関数の判定ではAirswimを説明できない。RE裏付け: 差異（NaNで水中と判定されるという以前の推定と逆）。NaNの潮でAirswimが起きるなら、別の経路（水面探索 `WaterSurfaceFinder` の距離の比較、Swim stateの水面の高さの扱いなど）による [未RE]。 **訂正（2026-12-25）**: textureを読む時点でNaNは131008などの普通の数に変わるので、`h` はNaNにならない。1.0.0では `h` が非常に大きくなり、`calcIsInArea` は真を返す。Airswimはこの経路で説明できる [Game code推定]。

  ```cpp
  // al::OceanWave::calcIsInArea（1.0.0）
  if (!tryCalcWaveHeight(&h, pos)) h = 基準の高さ;
  return isNearZeroOrLess(pos.y - h, 0.001);   // (pos.y - h) <= 0 || |pos.y - h| < 0.001。NaNなら偽
  ```

  元ソース: [LunaKit Ghidra 1.0.0（`al::OceanWave::calcIsInArea`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L31612-L31634) / [master MathUtil.cpp L202–L228（`isNearZero` / `isNearZeroOrLess`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Math/MathUtil.cpp#L202-L228)

- `OceanWaveActor::control` は波紋の中心をMario（またはcamera）の位置へ動かし、音を鳴らすだけで、乱数を使わない。

元ソース: [bulk `tryCalcWaveHeight` L122462–L122567](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L122462-L122567) / [bulk `calcPos` L122570–L122591](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L122570-L122591) / [bulk `tryCalcWaveDisplacement` L122594–L122713](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L122594-L122713) / [bulk `OceanWaveTexture` constructor L122773–L123356](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L122773-L123356) / [bulk `drawInitSpectrum` L123359–L123472](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L123359-L123472) / [bulk `makeRandomTexture` L123475–L123542](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L123475-L123542) / [bulk `al::isInWaterPos` L122429–L122459](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L122429-L122459) / [bulk `OceanWaveActor::control` L8672–L8857](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L8672-L8857) / [master `FluidSurfaceHolder.cpp` L22–L70](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Project/Fluid/FluidSurfaceHolder.cpp#L22-L70)

RE裏付け: 一部一致（潮の水面が当たり判定に使われ、波の形をGPU側で作る構造は関数名と整合）。差異: Discordの「stage読み込み時にtickを読んで『乱数の値』にする」は、GlobalRandomについては §30.2.1（stage名でseed）と食い違う。潮が使うのは `RandomTextureKeeper` のtick seedの乱数 [Game code 1.0.0]（上）。

元ソース: [master OceanWave.h L24–L76](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Play/Graphics/OceanWave.h#L24-L76) / [IUseFluidSurface.h L5–L19](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Fluid/IUseFluidSurface.h#L5-L19) / [FluidSurfaceHolder.cpp L22–L70](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Project/Fluid/FluidSurfaceHolder.cpp#L22-L70) / [WaterSurfaceFinder.cpp L14–L48](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Nature/WaterSurfaceFinder.cpp#L14-L48) / [LunaKit RE `re-batch2/rng/01_rng_core.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/rng/01_rng_core.md) §4（`RandomTextureKeeper` のtick seed） / [LunaKit RE `re-batch2/rng/callers_by_dir.tsv` L124–L125](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/rng/callers_by_dir.tsv#L124-L125)（`GraphicsSystemInfo::init` が作る）

#### 30.1.4 Lost Kingdomの木の葉の揺れ（tree bob、BendLeafTree）

[Game code 1.0.0]（`BendLeafTree::control` / `exeWait` / `movement` / `receiveMsg` / `initBendInfo`）+ [romfs 1.3.0推定]（`BendInfo`）

Lost Kingdom（内部名 `ClashWorld`）の、上に乗れる葉を持つ木は `BendLeafTree`。1本に葉が6枚（`LeafA`〜`LeafF`）あり、葉ごとに独立した角度を持つ。葉は付け根を軸に回り、先端までの長さは700 u（木のscale倍）。角度は度で、負が下向き [Game code推定: Marioが乗ると負になることから]。

```cpp
// 葉1枚の1Fの更新。ang: 角度(度)、vel: 角速度
vel += ang * -0.01;                       // 元の角度へ戻す力
if (al::getRandom() < 0.05) vel -= 0.05;  // 風。5%の確率で下へ押す
ang = ang * 0.92 + vel;
```

Marioが葉に与える影響（`ratio` = 葉のsensorからMarioまでの距離 / 葉の長さ）:

| きっかけ | 角速度への加算 |
|---|---|
| 乗っている間、毎F | `-0.12 × (距離 + 100 × scale) / (長さ + 100 × scale)` |
| jumpで離れたとき | `-3.2 × ratio`。葉は1F止まってから動く |
| ヒップドロップ | `-3.2 × ratio` |

**動きの大きさ**（上の式で計算した値）:

| 状況（先端、ratio = 1） | 角度 |
|---|---|
| 乗って1 / 5 / 10 / 20F後 | −0.12° / −1.58° / −4.8° / −11.6° |
| 乗り続ける | 33F前後で最も下がり −14.9°、その後 −12.0° に落ち着く |
| 静止した葉からjump | 12F後に −19.5°、34F後に元の角度へ戻り、46F後に +4.8° まで上がる |
| 風だけ | 平均 −0.25°、98%の時間は −1.0°〜+0.2°。先端の高さで約 −12〜+2 u |

揺れの周期は約67Fで、1Fごとに約4%ずつ弱まる。

**乱数との関係**:

- 風はGlobalRandomを使う。葉1枚につき1Fに1回、木1本で **1Fに6回** 進める。葉が止まっているF（jumpの直後）は、その葉の分を進めない。
- 木が動くのは、cameraから木（`LeafA` の付け根）までが **3500 u × scale 以内** のときだけ。範囲内の木の本数はcameraの位置で変わるので、**cameraの動きが違うと、GlobalRandomの進む回数が変わり、以後の乱数がずれる**。
- clip中の木も動かず、乱数を進めない [Game code推定]。

**ゲームでの確認** [実行 1.3.0、yuzu]: 葉4枚の角度と速度を約1500F記録し、上の式と一致した。速度の変化は、戻す力を除くと「なし」か「−0.05」（風）だけで、風が当たったFは4.9〜6.4%。

**Tree Triple（加速三段、Lost KFR）**

KFRの序盤で、毒沼の手前の木に着地し、葉の先の方からTriple Jumpして崖へ渡る技。日本語名は「加速三段」。FJ後とSJ後に葉の上で[Jumpfireを2回使う例と実測値](#152-jumpfire)は§15.2を参照。— [Xiivler「Lost Kingdom KFR TAS progress」（2021-05-19）](https://youtu.be/Is5tx-Itl0Q)

- **使う木**: `(2850, 390, 8150)`。KFRのスタート `(6100, 400, 13500)` から約6260 u。使う葉は `LeafB` で、幹からほぼ−X方向へ伸びる（葉の上の `(2674, 1312, 8179)` にMarioを立たせ、`LeafB` だけが下がることを確認）。
- **風による高さの違い**: 角度0から動き始めて30F以降は、分布がほぼ変わらない。先端の高さは平均 −3 u、98%が約15 uの幅に入る [式による計算]。

| 角度の順位 | 上位0.05% | 上位1% | 上位10% | 中央 | 下位10% | 下位1% |
|---|---|---|---|---|---|---|
| 角度（動き始めて90F後） | +0.30° | +0.19° | +0.06° | −0.22° | −0.62° | −1.03° |
| 先端の高さ | +3.7 u | +2.3 u | +0.7 u | −2.7 u | −7.6 u | −12.6 u |

- **葉に乗っているF数による沈み**（静止した葉から）:

| 付け根からの距離 | 1F | 2F | 3F | 4F | 6F | 8F |
|---|---|---|---|---|---|---|
| 300 u | −0.3 u | −0.9 u | −1.8 u | −2.9 u | −5.6 u | −8.9 u |
| 500 u | −0.8 u | −2.3 u | −4.4 u | −7.1 u | −14.0 u | −22.2 u |
| 700 u（先端） | −1.5 u | −4.3 u | −8.3 u | −13.3 u | −26.1 u | −41.5 u |

- **読み取れること** [推定]: 着地後1〜3Fで跳ぶなら、沈みは先端でも数 uで、高さの違いは主に風で決まる。4F以上乗ると沈みの方が大きくなる。葉が上がる余地は小さい（+4 u程度まで）が、下がる余地は大きい（−13 u以上）。葉をjumpで蹴ると、その46F後に先端が約59 u上がるので、もし事前に蹴れれば風より大きな効果がある。KFRの経路でそれができるかは未検証。
- 木はcameraが3500 u以内に入るまで動かない。stageの読み込み直後の角度は0なので、KFRでは、cameraが範囲に入ったFからの風だけが影響する [Game code推定]。
- **同じ入力でも風は毎回変わる** [実行 1.3.0、yuzu]: 2回流すと、乱数の総消費回数はほぼそろうが、1F単位で前後し、葉の角度が違った。共通の乱数を複数のthreadが取り合うためと考えられる [推定]。LunaKitの `Leaves` タブ（`Fix Leaf Wind`、[`987b8b4`](https://github.com/Asitano-Syuyaku/Lunakit-private/commit/987b8b4)）で木の抽選だけを切り離すと、2回の再生で角度が一致し、式からの計算とも一致した。
- 木は画面の外（半径1500 uの球で判定）にあるときも動かない [Game code 1.0.0（clip） / romfs]。
- 転がりからこの木に届くまでの最適化、計算モデル、続きの手順は [research/tree-triple](research/tree-triple/README.md)。
- どの高さで最もよい結果になるか（Discordでは「最も高いとき」と「jumpfireが出る範囲で最も低いとき」の2説）は未検証。

RE裏付け: 一致（Discordの「木は風で動く」「上下の揺れは乱数」）。— 元ソース: [LunaKit Ghidra 1.0.0（`BendLeafTree`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_mapobj.c#L17379-L17920)

### 30.2 RNG initializationは一系統ではない

[Discord + RE / tetra 2025-01〜2026-07]

以前の「stage nameからseedされるので同stage reloadはほぼ同じ」という説明は**一部だけ正しい**。

- stageが**fully initializedした後**にglobal/random stateを**stage name由来でseedし直す**系統がある。これにより同stage reloadで再現性を持つRNGは存在する。
- 一方、stage initialization前を含め**current system tickをseedへ使うRandom instanceが複数存在**する。
- 2026-02のREでは、**1つのIL内でも複数RNG instanceがsystem tickからinitializeされる**例が確認された（Seaside TASが例示）。
- realisticな再現には「run startのtick」だけでなく、**各instanceがtickを取得する時点の相対時間**も整合させる必要がある可能性。

したがって`same stage name => RNG完全固定`とは書かない。

RE裏付け: 一部一致 — tick seedの独立instanceが複数あることは一致。差異: 再seedの位置はRE上 `StageScene::init` の前半（actor生成より前）で、「fully initializedした後」ではない（§30.2.1の差異注記）。— 元ソース: [LunaKit RE `re-batch2/rng/01_rng_core.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/rng/01_rng_core.md) §4 / [LunaKit RE `re-batch2/rng/02_timing.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/rng/02_timing.md) §1

#### 30.2.1 1.0.0 codeで見たGlobalRandomとstage-name seed

[Game code 1.0.0]

ゲームプレイの乱数はほぼすべて**1個の共有乱数（`sead::GlobalRandom`）**から出る。ゲーム側のcodeはこれを直接読まず、必ずalの乱数API（`al::getRandom`系）を経由する。

| 項目 | 1.0.0の挙動 |
|---|---|
| algorithm | xorshift128（状態 u32×4）。`t = x^(x<<11); x=y; y=z; z=w; w = w^(w>>19)^t^(t>>8)` |
| seed展開 | MT19937の初期化定数 `0x6C078965` で4語へ展開（`sead::Random::init`） |
| boot時 | **system tickでseed**（`GlobalRandom::createInstance`） |
| stage-name再seed | `StageScene::init` の中で `hash = h*31 + byte` をstage名に適用した値でseedし直す（`al::initRandomSeedByString`）。ゲーム内で再seedするのはこの1か所だけ |
| seedに入るもの | **stage名だけ**。scenario番号・save data・時刻・outfitは入らない |
| 例 | `CapWorldHomeStage` → seed `0xb1396e3f` |

[Wiki] <https://smo.wiki/RNG>（rev 12710, 2026-10-03）: gameplayに効く処理の大半は**`GlobalRandom`（同時に1個だけ）**を使い、**stage load時にstageの内部名をhashした値でseed**される。そのため同じgameplayなら同じ敵挙動になり、TASが成立する。→ code（`al::initRandomSeedByString`、seedはstage名のみ）と一致。Wikiはalgorithm・hash式・seed値を記載していない。

- 再seedの位置はStageScene initの**前半**（actor・layout生成より前）。その後のinit中にactorがRNGを消費する（例: 土管迷路の正解決定）。したがって**gameplay最初のframeのRNG状態 = stage名hashの状態 + init中の消費回数**で、actor構成が同じなら消費回数も同じになる。[Game code 1.0.0]（再seed位置）/ [Game code推定]（消費回数が一定であること）
- StageSceneはstage入場・ミス後の再開・別stageへの移動のたびに作り直されるので、そのたびに再seedされる。[Game code推定]（ミス再開も新StageSceneである点）
- **StageScene以外のscene（title、kingdom移動デモscene等）は再seedしない**。boot時のtick seedからの続きで動く。[Game code 1.0.0]
- **Mario本体の移動にはRNGが入らない。** Player側でGlobalRandomを使うのは着水reaction（`PlayerStateSwim::tryReactionWaterIn`）、死亡animの選択、水面rippleの3処理だけ。[Game code 1.0.0]
  このうち着水reactionがGlobalRandomを進めるのは**炭酸水への着水だけ**で、1回につき4回進める [Game code 1.0.0]。そのため、炭酸水への着水の有無・回数は以後の敵/boss抽選をずらす [Game code推定]。消費回数と条件は次の表のとおり [Game code 1.0.0]。

  | 処理 | 消費 | 条件 |
  |---|---|---|
  | 着水reaction（`PlayerStateSwim::tryReactionWaterIn`） | **4回**（振動の強さ2つ × 2回） | **炭酸水（`al::isInSodaWater`）に入ったときだけ**。通常の水では乱数を使わない |
  | 死亡anim（`PlayerAnimator::startAnimDead`） | 1回（1/20で `Dead04`）、外れたら更に1回（`Dead01`〜の3択） | 死亡animの開始時 |
  | 落下死のCappyのmessage（`rs::showCapMsgPlayerFallDead`） | 1回（11択） | DeathAreaで死んだとき、帽子がMarioの手元に戻っていて（`HackCap::isCatched`。意味は名前から [Game code推定]）、main stageのとき |
  | 植木鉢を初めて見たときのCappyのmessage（`rs::tryCheckShowCapMsgGrowFlowerPotLookFirst`） | 1回（3択） | そのmessageを出すとき |

  被弾中の着水（`PlayerStateDamageSwim::tryReactionWaterIn`）は乱数を使わない。Marioの移動・判定に乱数が入らないことは変わらない。したがって「着水の有無・回数が抽選をずらす」のは**炭酸水（Seasideなど）に入ったときだけ**。死亡・落下死は、ミス後にStageSceneが作り直されて再seedされる（上記）ので、ミスの後の抽選には影響しない [Game code推定]。RE裏付け: 差異（「着水reaction」は全ての着水ではなく炭酸水だけ）。

  元ソース: [bulk `PlayerStateSwim::tryReactionWaterIn` L78718–L78830](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L78718-L78830) / [bulk `PlayerAnimator::startAnimDead` L39674–L39696](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L39674-L39696) / [bulk `rs::showCapMsgPlayerFallDead` L5453–L5476](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L5453-L5476) / [bulk `rs::tryCheckShowCapMsgGrowFlowerPotLookFirst` L4129–L4174](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L4129-L4174) / [bulk `checkDeathArea`（`isCatched` のとき message）L37173–L37268](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L37173-L37268)

> **差異:** 30.2のDiscord + RE（tetra）は「stageが**fully initializedした後**にstage name由来でseedし直す」と書く。1.0.0 code解析では、再seedはStageScene initの**前半（actor生成より前）**にあり、その後のactor initがRNGを消費する。「init完了後に再seed」と読むとinit中の消費を見落とすので、両記述を併記して、どちらの時点のことかはsourceごとに確認する。[Game code 1.0.0]
>
> 30.2の「1つのIL内でも複数RNG instanceがsystem tickからinitializeされる（Seaside TASが例示）」は、code側でもtick seedの独立instanceが複数確認できた（30.2.2）。ただしSeaside Kingdomの具体例にあたるinstanceはこの解析では特定していない。

```cpp
// sead::Random::init(u32)（seed展開）と al::calcHashCode（stage名hash）
const u32 C = 0x6C078965;                                  // MT19937 の初期化定数
mX = C * (seed ^ (seed >> 30)) + 1;   mY = C * (mX ^ (mX >> 30)) + 2;
mZ = C * (mY ^ (mY >> 30)) + 3;       mW = C * (mZ ^ (mZ >> 30)) + 4;
u32 h = 0; for (u8 c : stageName) h = h * 31 + c;          // StageScene::init → al::initRandomSeedByString(stageName)
```

元ソース: [LunaKit RE `re-batch2/rng/01_rng_core.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/rng/01_rng_core.md) §1–§3 / [LunaKit RE `re-batch2/rng/02_timing.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/rng/02_timing.md) §1 / [LunaKit RE `re-batch2/rng/03_users.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/rng/03_users.md) §1.1（Player側の使い手）

#### 30.2.2 GlobalRandomとは別のtick seed Random

[Game code 1.0.0]

以下はGlobalRandomとは独立した自前のRandomを持ち、**system tick（実時間）でseedする**。入力が完全に同じでも実行ごとに結果が変わり、GlobalRandomを保存・固定しても制御できない。GlobalRandomへは波及しない。

| 処理 | gameplay上の影響 |
|---|---|
| 段ボール箱の被弾（`al::calcRandomDirInCone` を使用） | 飛ぶ方向 |
| 段ボール箱の落下、GrowFlowerSeed | — |
| 雪玉レース（Shiverian Racer）の相手（`YukimaruRacerTiago::calcMoveVector`） | 移動の揺らぎ。毎回tickで作り直して1回だけ引く [Game code推定: 用途] |
| `BossMagmaBulletDropper` | 弾の落下順のshuffle |
| 積みコインの生成（`CoinStackGroup`） | 積みコインの配置 |
| KickStone、WorldTravelingPeach、Moon Basement落下物の飾り | — / 見た目 |
| Moon取得デモ（`StageSceneStateGetShine`） | グー/パー/チョキのposeを3択で選ぶ。条件によっては固定pose |
| BGMの複数再生制御、light・noise texture | 音・描画のみ |

> **差異:** [Wiki] <https://smo.wiki/RNG>（rev 12710）は、system clock tickでseedされるlocal `Random` を「fog・環境effect等、**gameplayに影響しない効果**に使う」と説明する。1.0.0 codeでは、tick seedの独立Randomのうち**段ボール箱の飛ぶ方向、雪玉レース相手の移動、`BossMagmaBulletDropper`の弾の順、積みコイン配置**などgameplayに効くものも確認できる（上表）。Wikiの説明は一般論として併記し、TAS再現性の判断ではcode側の表を優先する。

[Game code 1.3.0] system tickとは別に、**日時（RTC）を読むgame logic** がある。`sead::DateTime::diff` の直接の呼び出し元は2つで、どちらも `GrowFlowerPot`（植木鉢）。差は秒で返る。植えた時刻はsave data（`GameDataFile`）に書かれる。したがって **種の成長はgame frameではなく本体の時計の差で進み**、speedupやframe単位の再生とは無関係 [Game code 1.0.0]（1.0.0でも同じ仕組み、下の `calcGrowLevelFromImplantTime`）。鉢はID文字列で区別される。

元ソース: [smo-practice-3 全体レビュー（Fable、DateTimeの呼び出し元）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/re_review_full_fable_2026-11-25.md) / [smo-practice-3 全体レビューfix C（F12）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/re_review_full_fix_C_2026-11-25.md)

[Discord研究]（Bela 2026-10-14 `1560022221320360067` `1560023050169225228`、Intral `1560021278696538243`、wallonice `1560022204836741171` `1560022286252253256`）

- 1つ目の種を植え、ネットで本体の時刻を同期し、見て育て、次の種を植えると、実時刻の `DSTA` が起きる（Bela）。上の「種の成長は本体の時計の差で進む」と整合する。 鉢の成長間隔は180秒（下の [Game code 1.0.0]）。
- `NSCA` についてIntralは「network system clock abuse iirc」と答えた（本人も「iirc」と付けているので、略語の確定には使わない）。
- 電池を減らすと追加の `DSTA` が得られる、という話も出たが、冗談混じりで未確認。
- [Game code 1.0.0] 1.0.0の `GrowFlowerPot` も1.3.0の `DateTime::diff` と同じ仕組みである。`setGrowFlowerTimeLocal` は `sead::DateTime::setNow` の値を植えた時刻としてsave data（`rs::setGrowFlowerTime`、鉢の配置IDごと）へ書く。`calcGrowLevelFromImplantTime` は `今 − 植えた時刻`（`DateTime::diff`、秒）を鉢ごとの間隔で割り、最大段階で頭打ちにする（特定のflagが立っていれば0）。`level = min(diffSeconds(now, implantTime) / interval, maxLevel)`。— 元ソース: [bulk `setGrowFlowerTimeLocal` L7142–L7166](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L7142-L7166) / [bulk `calcGrowLevelFromImplantTime` L7169–L7201](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L7169-L7201)
  間隔と最大段階 [Game code 1.0.0]: 間隔は**どの鉢も180秒**（`GrowFlowerPot::init` の最後で固定値を入れる）。E3体験版のmode（`rs::isModeE3LiveRom`）だけ `600 / 段階数` 秒。最大段階は鉢の部品の数で、茎（`GrowFlowerStem`）が通常6本（配置の `isLong` が真なら24本）、実（`GrowFlowerBerry`）が1つなので **通常7、`isLong` で25**。したがって植えてから **通常21分、`isLong` で75分**で育ち切る。0にするflagは配置の `IsGrowGamaneBullet`（Gamaneの弾で育てる鉢は時刻では育たない）。
  元ソース: [LunaKit Ghidra 1.0.0（`GrowFlowerPot::init`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_mapobj.c#L74668-L74841) / [LunaKit Ghidra 1.0.0（`calcGrowLevelFromImplantTime`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L7169-L7203)

- 雲・雷の描画、描画effectの一部は**固定seed**の自前Randomで、毎回同じ。[Game code 1.0.0]
- TAS再現性に影響しうるのは主に段ボール箱、雪玉レース相手、BossMagmaBulletDropper、積みコイン。Moon取得poseはposeが違うだけで、デモ長が同じなら無害と推定。[Game code推定]

元ソース: [LunaKit RE `re-batch2/rng/01_rng_core.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/rng/01_rng_core.md) §4

### 30.3 Async call order / Outfit influence

stage-name seedで同じstateへ入った系統でも、async loading / resource timing等により**random callの順序**が変われば結果はずれ得る。Moon/Bowser fight等ではMario outfit変更に伴ってdesync/behaviorが変わった経験報告もある。

候補mechanism:

- mesh/resource loading timing
- async job ordering
- RNG call orderingの変化
- system-tick seeded instanceの初期値差

どのoutfit caseがどの原因かは未確定。

RE裏付け: 一部一致 — load中のinit threadとmain threadの競合、BGM区間抽選によるずれはRE資料にある（§30.3.1）。outfit依存の経路は [未RE]。— 元ソース: [LunaKit RE `re-batch2/rng/02_timing.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/rng/02_timing.md) §2・§4

[Discord観測]（PlacidMink 2026-09-08 `1546745907238928434` `1546745987580559380` `1546746030064668683`）: PlacidMinkのscript（cloudboostを含む。国はmessageに書かれていない）はreload fileから始めると同期しない。cloudboostの部分は小さなずれで済むが、見えない壁を抜けるdiveで死ぬ。原因は特定されていない。

#### 30.3.1 Load中の競合とBGM区間抽選（1.0.0 code）

[Wiki] <https://smo.wiki/RNG>: 同じ入力でもGlobalRandomの呼び出し回数が変わることがあり、原因はよく分かっていない。仮説として「さらに呼ぶかどうかを決める呼び出し」と**thread間のrace condition**が挙げられている。→ 下の1.0.0 code所見（init threadとmain threadがlockなしで同じ乱数を引く、BGM区間抽選が実時間依存）はこのrace condition仮説の具体的な経路候補にあたる。

- StageSceneのinitは**別thread（init thread）**で走り、その間もmain threadは毎frame sequence・audio・load layoutを回す。乱数にはlockがないので、init threadの消費とmain threadの消費の順番はloadごとに入れ替わりうる。[Game code 1.0.0]（構造）/ [Game code推定]（実際の入れ替わり）
- load中にmain thread側でGlobalRandomを引く経路として確認できたのは**BGM区間の重み付き抽選**（`al::BgmLine::update`）。sequence側のaudio更新はload中も動き、抽選は「再生中のBGM区間が終わったとき」に起きる。区間の終わりはaudio側の再生位置で決まるので、**このRNG消費はgame frame数ではなく実時間に依存する**。[Game code 1.0.0]（経路・条件）/ [Game code推定]（実時間依存）
- したがって、random継続付きBGMが流れたままloadすると、GlobalRandomが1回ずれる可能性がある。ずれると以後の全抽選がずれる。[Game code推定]
- load画面のlayoutはRNGを使わない。[Game code 1.0.0]
- outfitについて: GlobalRandomのseedにoutfitは入らない（30.2.1）。outfitがRNGを動かす直接の経路として確認できたのはrandom着せ替えmode（`GameDataFunction::wearCostumeRandom`、ミス時にも呼ばれる）だけで、通常playでのoutfit依存desyncの原因は未特定。mesh/resource loadの時間差がload中の消費順に効く、という30.3の候補mechanismとは矛盾しない。[Game code推定]

元ソース: [LunaKit RE `re-batch2/rng/02_timing.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/rng/02_timing.md) §2 / [LunaKit RE `re-batch2/rng/03_users.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/rng/03_users.md) §1.1（`wearCostumeRandom`）

#### 30.3.2 開始経路で位相が変わるactor（Lake startのDorrie）

[Discord観測]（Bela 2026-10-15 `1560320795589353485` `1560320837406425199`、PlacidMink 2026-10-15 `1560330094625562706` `1560330210652586025` `1560330399043952733` `1560330885952311459`、Bela 2026-10-16 `1560637202147573812` `1560637453642244258`）

- Lake startで、mashingで開始したときとreloadで開始したときで結果が違う、とBelaが報告。PlacidMinkは「違うのはDorrieの周期だけ」と答えた。
- 1f目にstickを前へ入れるとMarioが少し歩く（STASなら `/demo` でも避けられる、§27.3）。Belaは1f目にstick角を入れないようにしたら2つの開始で一致した。つまりBelaのずれの原因は1f目のstickで、開始経路ではなかった。
- Dorrie（`Doshi`）は**乱数を使わず**、時刻にも依存しない [Game code 1.0.0]（`Doshi::init` / `exeRun` / `control`）。railがあれば初期化でrailの始点に置き、`Run` の間は「最初の60 step で速さ0→4へ上げ、以後4」でrailに沿って進む（`al::moveSyncRailTurn`）。したがってDorrieの位置（周期の位相）は、**stage初期化から `Run` が何回更新されたか**だけで決まる。開始経路で位相が変わるなら、原因は開始までにDorrieが更新されたframe数の違いと読める（Marioなしデモの間は一般actorが止まる、§29.5。cameraから外れたactorも止まる、§30.6）。開始経路ごとの更新回数の差は未計測。RE裏付け: 一致（以前の候補の説明 [推定] を支持）。`speed = calcNerveValue(step, 60, 0.0, 4.0); al::moveSyncRailTurn(this, speed); al::turnToRailDir(this, 0.8);` — 元ソース: [bulk `Doshi::init` L6545–L6732](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L6545-L6732) / [bulk `Doshi::exeRun` L6735–L6776](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L6735-L6776) / [bulk `Doshi::control` L6779–L6939](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L6779-L6939)

元ソース: Discord（上記id）

### 30.4 System Tick control

[Discord RE 2026-01〜02]

tetraはboot後system tickが0起点に見える箇所を調査し、TASでrealistic RNGを扱う案として**初期tickを実機であり得るrangeから選び、その後のtick取得も経過時間に合わせる**modelを提案した。

これはRNGを「好きなseedに直接固定」するより実機再現性を意識したarchitecture idea。まだ一般TAS workflowとして完成していない。

RE裏付け: 一致（boot時のGlobalRandomと複数のRandomがsystem tickでseedされる）。tick固定のhook位置はRE資料にある。— 元ソース: [LunaKit RE `re-batch2/rng/01_rng_core.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/rng/01_rng_core.md) §2・§4 / [LunaKit RE `re-batch2/rng/04_lunakit_hooks.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/rng/04_lunakit_hooks.md) §4

[Discord研究]（`.-.-.` 2026-11-28 `1576186309934977250` `1576186767541932273`、Intral 2026-11-28 `1576042650711228630` `1576043043176448084` `1576043085601837259` `1576043968800624801`、wallonice 2026-11-23 `1574421047434813502`、Intral 2026-11-23 `1574567550942191709` `1574567616008290335` `1574567734744711299`）

- seed固定modの正当性について、`.-.-.` は「KFRではreload時のsystem tickがその値だったと仮定できるので正当。any%では問題があるかもしれない」と書いた。
- seedを固定してもSeaside KFRのscriptの再生は約50%（Intral）。波が低いseedは別の人がbrute forceで探している。
- LostのTree Triple（加速三段）では、最適なseed探しに19時間かかった（wallonice）。Intralは「木が最も高いとき、またはjumpfireが出る範囲で最も低いときがよい」という仮説を出したが、tree zip（§20.10）が使えれば不要になるかもしれない、とも書いた。
- 差異: `.-.-.` は「stage読み込み時にtickを読んで乱数の値にする」と一般化しているが、GlobalRandomはstage名でseedし直す（§30.2.1）。tickでseedするのは独立の乱数（§30.2.2）。seedを固定するmodが効くのは後者で、どの処理がそれを使うかは個別に確認が要る（潮は§30.1.3）。

### 30.5 Speedupとの関係

LunaKit speedupはlogical updatesを多重実行する一方、async systemsがwall-clock依存ならcall orderingが1xと変わり得る。RNG desyncのpotential contributorだが、一般式は未解明。

1.0.0 code解析からの補足:

- **描画（draw）でGlobalRandomを消費する処理は通常playでは見つからなかった**（描画側の乱数使用はdebug camera用や自前Randomのみ）。speedupで描画を飛ばすこと自体ではRNGはずれないと考えられる。[Game code 1.0.0]（条件）/ [Game code推定]（全関数の網羅証明ではない）
- 一方、BGM区間抽選は実時間（音声再生位置）で起きる（30.3.1）。speedupでは実時間あたりのgame frame数が変わるので、**BGM区間が切り替わるframeが1xと変わり、その時点からGlobalRandomがずれる**。speedup起因RNG desyncの具体的なmechanism候補。[Game code推定]

元ソース: [LunaKit RE `re-batch2/rng/02_timing.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/rng/02_timing.md) §3–§4

### 30.6 Camera / clipping依存の消費

[Game code 1.0.0 / 推定部分は個別に明記]

- 敵・MapObj等のうちclipping対象のactorは、camera視界から外れるとclipされ、**movement・sensor・音が止まる**（`LiveActor::startClipped`）。clip判定はcamera更新の直後に毎frame行われる。[Game code 1.0.0]
- clipされている間はそのactorの乱数消費も止まるので、**camera位置・向きが変わると、同じ入力でもGlobalRandomの消費回数と敵の挙動が変わりうる**。[Game code推定]
- 鳥の集まる場所の処理（`BirdGatheringSpotDirector`）は、明示的にcamera位置でclipping判定し、候補を絞る。[Game code 1.0.0]
- 実用上: TAS中にcamera入力を変えるとRNG desyncの原因になりうる。Camera入力を変えた後に敵/bossの挙動が変わった場合はこの経路を疑う。[Game code推定]

RE裏付け: 差異（従来の「見えている場所の数だけ引く」は最初の候補も数えていた）。[Game code 1.0.0] 待ち時間が切れたとき、clipされず有効で生存数が上限未満の地点が候補になる。最初は無抽選で採用し、2個目以降はk番目の候補で `getRandom(k) == 0` なら置き換える。候補N個の領域選択は **max(N−1, 0) 回**。候補が1個から0個になっても選択の消費は変わらない。出現位置・角度・次の待ち時間の抽選は別に数える。

[Game code 1.0.0] 効果音要求 `al::SeRequest::setNew` はばらつき幅が0でも2回抽選し、設定によりさらに1回引く。後段を含め確認した経路で最大7回。間接呼び出し全体の上限と、1.3.0の再入場時の消費内訳（§30.8）は未確定。

元ソース: [LunaKitの乱数消費の照合結果](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/72ca869530505fb6adbc95b3872ceb63afb20150/research/re/port130/O-rewind.md#L5-L13)

元ソース: [LunaKit RE `re-batch2/rng/02_timing.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/rng/02_timing.md) §3 / [LunaKit RE `re-batch2/actor-system/02_execute.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/actor-system/02_execute.md) §5

#### 30.6.1 クリッピング球と描画

[Game code 1.0.0] [Game code 1.3.0] RE裏付け: 一致（§30.6のclip開始に伴い描画登録も外れる）。`LiveActor::startClipped` はactorを描画一覧から外し、`endClipped` はモデルの表示条件を確認して再登録する。`ClippingActorInfo` の球は `mTransPtr` が指す中心と `mClippingRadius` で決まり、既定半径は300。中心が画面外でも球の一部は視野に残りうる。

LunaKitのObserverCameraは、ゲーム側でclipされたactorも観察用の広めの視錐台に球が交われば描画対象にできる。独自の登録がない子actorではactor座標と既定半径を使う。観察画面に映ることだけではmovementや乱数消費の再開を判定できない。

元ソース: [描画登録の解除と復帰](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/32a73ec2ff16c0dfe0e0a4053315aa03f6918878/include/camera/ObserverClippedDraw.h) / [ObserverCamera の球判定](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/32a73ec2ff16c0dfe0e0a4053315aa03f6918878/src/camera/ObserverCamera.cpp)

### 30.7 乱数値の変換式（予測用）

[Game code 1.0.0]

alの乱数APIは、どれも基本1回だけ乱数を進めて変換する。変換は共通で `F(u) = float((u >> 9) | 0x3F800000) - 1.0`（上位23bitだけを使う[0,1)）。

| API | 消費 | 式 |
|---|---|---|
| `getRandom()` / `getRandom(a)` / `getRandom(lo,hi)` | 1 | `F` / `F*a` / `F*(hi-lo)+lo` |
| `getRandom(int n)` | 1 | `(int)(F*n)`（切り捨て） |
| `getRandom(int lo, int hi)` | 1 | `(int)(lo + F*(hi-lo))` |
| `getRandomDegree` / `getRandomRadian` | 1 | `F*360` / `F*2π` |
| `isHalfProbability` | 1 | `F < 0.5`（＝乱数の最上位bitが0） |
| `isPercentProbability(p)` | 1 | `F*100 < p` |
| `getRandomVector` | 3 | 各成分 `F*2a - a` |
| `getRandomDir` | 3×試行 | 長さがほぼ0の間くり返す |

- 整数の範囲抽選はfloat経由の切り捨てで、seadの `(u*max)>>32` 方式とは結果が一致しない場合がある。予測計算にsead側の式を使わない。
- decompソースの `getRandomRadian` は定数 `6.2832f` と書かれているが、1.0.0の実際の定数は2π（`6.2831855`）。

元ソース: [LunaKit RE `re-batch2/rng/01_rng_core.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/rng/01_rng_core.md) §3・§5

### 30.8 再入場直後の乱数消費

[Game code 1.3.0] `sead::Random::getU32` はxorshift128で4語の状態を進める。RE裏付け: 一致（§30.2.1の1.0.0と同じ更新式）。ステージ開始時に共有乱数をステージ名から再シードする。1.0.0で確認した呼び出し元は `StageScene::init`（§30.2.1）。[未RE] 1.3.0での再シード命令と `GameDataHolder::startStage` の正確な前後関係は要照合。

LunaKitは両版で `GameDataHolder::startStage` の呼び出し前に共有乱数の4語を復元する。配置やactor初期化でも抽選があるため、最初のmovementの入口で乱数を合わせても、既に決まった配置や行動は戻らない。

[Game code 1.0.0] `BirdGatheringSpotDirector::execute` はカメラ位置と各地点のclip判定に応じて抽選する（§30.6）。[Game code推定] 再入場時にカメラが違えば鳥の抽選回数も変わりうる。[未RE] 1.3.0で入場直後の初回movementに乱数を引く要求元、効果音名、鳥の抽選が占める回数は未特定。

元ソース: [LunaKit の入場状態と巻き戻し](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/32a73ec2ff16c0dfe0e0a4053315aa03f6918878/src/smo-tas/Checkpoint.cpp)（初回movementの呼び出し元別計測） / [共有乱数の取得](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/32a73ec2ff16c0dfe0e0a4053315aa03f6918878/include/smo-tas/TasRandom.h) / [1.0.0の乱数初期化](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/rng/01_rng_core.md)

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
  - 原因の研究（潮の `log(0)` によるNaN、[Discord研究]）は §30.1.3。 → NaNの潮は `al::OceanWave::calcIsInArea` では水中にならない（§30.1.3 の追記、[Game code 1.0.0]）。

**Nut Jumping** [Discord研究]（psyGamer 2026-10-20 `1562143689814442108` `1562144056275107841` `1562158566755008512`、tetra `1562144485012414644`）: psyGamerがコードで1.0と1.2の条件を比べ（画像。中身はDiscord JSONに無い）、"connecting" は「地面に接している」の意味と説明してWikiを更新した。その過程で、**水に沈んでいる途中のseedから跳ねられる「reverse nut jump」**を見つけた（本人は「たぶん100%役に立たない」）。条件の文面はWikiの現行版で確認する [要再検証]。

- [Game code 1.0.0]（`GrowPlantSeed::receiveMsg` / `attackSensor`、`GrowFlowerSeed::receiveMsg`）Marioの踏みつけ（`isMsgPlayerTrampleReflect` 系）とGP（`isMsgPlayerAndCapObjHipDropReflectAll`）を種が**受け付けた（`true` を返した）ときだけMarioが跳ねる**。受け付ける条件は2種類の種で違う。

    | 種 | 踏みつけ / GPを受け付ける条件 | 受け付けた後 |
    |---|---|---|
    | `GrowPlantSeed`（植物の種。鉢 `GrowPlantPot` に入れる種） | 種の状態が特定の3つのnerveのどれか、前回から10 frame以上、かつ **地上用または水中用の待機状態のどちらかが「connecting」** | 10 frameの間は再び受け付けない、`ReactionTrumple` |
    | `GrowFlowerSeed`（花の種） | 種が特定の1つのnerve、**地上用の待機状態が「connecting」**、2つのtimerがともに8 frame以上 | timerを0に戻す、`ReactionTrumple` |

    種は待機状態 `GrowSeedStateWait` を2つ持ち、水中にいるときは2つ目を見る処理がある（`attackSensor`）ので、2つ目を水中用と読んだ [Game code推定]。「connecting」は `GrowSeedStateWait` のnerveの名前（`isConnecting`）で、psyGamerの「connecting = 地面に接している」はこのnerveを指すと読める [Game code推定]（`GrowSeedStateWait` 本体は範囲外）。**水中用の待機状態でも受け付けるのは `GrowPlantSeed` だけ**なので、「水に沈んでいる途中の種から跳ねる reverse nut jump」は `GrowPlantSeed` 側の条件と整合する [推定]。どちらがWikiの「nut」かは、この表からは決められない。
  - 関連: `GrowFlowerSeed` は、Marioが触れて弾いたとき（`isMsgItemGetAll` の経路）に飛ぶ角度を `al::getRandom` で決める（30〜45°・左右半々。GlobalRandomを2回進める）。
  - 元ソース: [bulk `GrowPlantSeed::receiveMsg`（踏みつけの分岐）L8109–L8434](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L8109-L8434) / [bulk `GrowPlantSeed::attackSensor` L7968–L8106](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L7968-L8106) / [bulk `GrowFlowerSeed::receiveMsg` L7440–L7798](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L7440-L7798) / [bulk `GrowFlowerSeed::exeSink` L7204–L7309](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L7204-L7309)
  - [Game code 1.0.0]（`GrowSeedStateWait`）: `isConnecting` は `Connecting` nerveかどうか。種は通常 `NoConnect`（転がる・落ちる）にいて、地面のcollision部品に当たるとその部品に接続し、**接続先の部品が動いていない**（`CollisionPartsConnector::isMoved` が偽）ときに `Connecting` へ移る。`Connecting` の間は当たり判定を切り（`offCollide`）、速度0で部品に貼り付いて一緒に動く。接続が切れると `NoConnect` に戻る。つまり **connecting = 動いていない地面の部品の上に止まっている状態** で、psyGamerの「地面に接している」と一致する（「動く床の上を転がっている間は含まない」という細部が加わる）。RE裏付け: 一致。1.2での変更点は [未RE]（1.3.0の命令との比較が要る）。
    元ソース: [LunaKit Ghidra 1.0.0（`GrowSeedStateWait::exeConnecting`・`exeNoConnect`・`isConnecting`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_player.c#L357-L685) / [master PartsConnector.cpp L29–L35（`isMoved`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Collision/PartsConnector.cpp#L29-L35)

- code上で見えた1.0.0 → 1.3.0の差（いずれもgame codeの比較。TASへの影響は個別に未確認）:
  - PlayerConstに `CollisionResetLimitHigh` が追加されて616項目になった（1.2.0からと推定）。
  - Glydon（`Kakku`）の初回会話flagの読み出しが2か所から4か所に増え、respawn復帰stateが加わった。
  - saveのキーに `FirstBalloonGame`・Labo VR関係などが追加され、`TimeBalloonSaveData` は読まれなくなった。
  - `IsUnlockAchievement` が真のsaveを読むと、60 frame後のautosaveが予約される。
  - sequenceにVR用と推定されるDestroy経路が追加された。
  - `GameDataFile` のsizeは0xb68から0xbb0になった。
  [Game code 1.3.0]

元ソース: [smo-practice-3 speed edit調査](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/speed_edit.md) / [smo-practice-3 NPC会話の調査（Kakku・追加flag）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/npc-talk-refresh-research-2026-11-27.md) / [smo-practice-3 1.3.0のsave/load解析](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/reset_stage_save_load_130.md)

各mechanic本文にも`<=1.1` / `1.2+`等のlocal noteを置き、この章は横断referenceとして使う。

### 32.2 RCC 1.2差

Discord slope-skew研究の大半は1.0で行われた。1.2以降で「なぜprecisionが増したか」のexact constant / collision changeはまだ完全には解かれていない。

---

## 33. 研究中・未解明事項

| Topic | 現在の状態 |
|---|---|
| TJ speed threshold | §4.5.1で解決: 閾値は **13.86**（`14 × 0.99`、[Game code 1.0.0] と [実測 1.3.0] が一致。実機計測は未）。Wiki 13.84 は差異。 |
| RF連続Triple Jump | 未実測: RF 2本以上での10連続通し・RF切れ直後 `vy = 25`・経路B（ホウスイ）、実機のframe境界。原因と条件はcode、`mCount`・`mTimer`の境界は [実測 1.3.0] で §4.10 にて解決。 |
| Walking exact acceleration | [Game code 1.0.0] `calcAccelRate` の平均加速式は提供式と一致。通常Runでは上限14・40f、Brake後のRunAfterTurnではBrake開始時の速さを14〜17に収めた上限・30fを使う（§3.1.1・§3.2・§3.11、PlayerConst既定値）。 |
| Moonwalk coyote | §3.6.2・§29.18（実行条件・再生入力・踏み切り手順）と§3.7・§23.5（[Game code 1.0.0] `rs::waitGround`）で解決。−7 は `GravityMove`（§3.4）、−3 は `Gravity`（§3.7）。 |
| Moonwalk ledge geometry | rotation 60/180/300°が有利、0/120/240°が不利というledge test。直線の縁は§3.6.3の式で解決（1 ULPまで照合）。任意の形の縁への一般化は未完成。 |
| Waiting-state Coyote | 未解決: trigger geometryとledge-grab条件の一般化。重力3（0.117 decayなし）は§3.7（[Game code 1.0.0] `rs::waitGround`）、ledge grabの角度60°は§7.7で解決。−3 は `Gravity`。 |
| Angular Velocity Storage | 未解決: 全state共通の挙動かどうか。空中の加減速と Crouch Walk・Run・地上CT等の旋回設定は§6.4–6.5で解決（[Game code 1.0.0]）。 |
| First Grounded Frame | 未解決: action別の統一model。着地時の遷移順（先行入力JumpがRun / Waitより先）、前frameの衝突結果を読む順序、CB refreshが起きない理由は§3.8・§2.6で解決（[Game code 1.0.0]）。各stateの復活条件は§10.3.1。 |
| Observed vs Internal Velocity | 未解決: 原因の一般化。原因候補の一つは、移動量に足されてvelocityに入らない外力・押し出し・world-end補正（§2.6）。 |
| Moving-platform inheritance | [Game code 1.0.0] 接地Jumpで引き継ぐ足場の水平移動量は、水平速度3以上なら移動方向のなす角αに応じて `0.7 × max(0, cos α)` 倍、3未満なら一律0.7倍（既定値）。Runのcoyote中は別処理でFacing側だけを引き継ぐ。両者は重複しない（§5.5.2）。 |
| Dive cap calculation order | §4.9で解決（[Game code 1.0.0] `rs::controlDirectionalVelocity`）: 前方向をcapしてから横の加速を足すので、合計の速さは約 `20.0004` になる。VC exact modelへの反映は候補。 |
| Surface-water Dive CB | 未解決: `PlayerStateSwim` 側のCB判定のコード確認 [未RE]。入水の1f後にCBすると `20.00` を保持し `vy = 24.0` になることは§16.7.1で解決（[実測 1.3.0]、実機計測は未）。 |
| Jumpfire / Divefire | [Game code推定] Jumpfireは接地が2f以上続いてRunへ移ると、縦成分を含む速度を坂へ直交射影できる（§15.2）。Divefireへの適用は [未RE]。 |
| Slope Roll first frame | [Game code 1.0.0] 1f目は面に沿ったFacing方向の成分を引き上げる。Crouch Rollの2f目は水平化の後に縦が `12 − 1.5 = 10.5`。GP Rollはhopなし。着地frameのBoostでは先に坂の地上処理が入る（§11.2.1・§11.4）。 |
| Roll tilt interpolation | RE裏付け: 一致 [Game code 1.0.0] `rs::slerpUpFront` は姿勢を球面補間し、Facingを目標に戻す。upの補間率は0.15、目標は真上から最大45°（PlayerConst既定値、§11.5）。 |
| Slope Skew | RCC等を統一する有力model。Classic Skewとの用語分離が必要。 |
| Spinthrow / Surface / RF clips | skew changeとの関連有力。version/collision条件未完成。 |
| Upwarp | baseline table・一般式あり（§21.3）。high-vY特殊caseも観測値と合う式あり（§21.4）。他の速さ・角度でのゲーム内確認は未実施。 |
| Motion Throw handedness | 未解決: joystickのleft/right依存観測の原因（current STAS motion macroで再検証）。アニメの左右が振り方向のx符号で決まること（x=0はLeft）はAppendix Eで解決（[Game code 1.0.0]）。 |
| Absolute Joystick legality | 未解決: 全inputの物理到達性（integer STASはhardware-like）。STASはclampしないが、Marioの移動入力は長さ1に収まり、閾値判定だけが生の長さを使うことは§25.1.1で解決（[Game code 1.0.0]）。 |
| Spinpound + Absolute Joystick | raw-stick Spin validationとAbsolute view-matrix patchを同時使用した際のhardware-equivalent input解釈が未確認。 |
| Gyro/orientation | 未解決: real orientation equation、実Joy-Conでの物理的な到達可能性、STAS中のセンサー個数の扱い。振りの強さ式・方向式・姿勢の用途は§25.2.1・§28で解決（[Game code 1.0.0]）。 |
| RNG/desync | post-init stage-name seed系と複数system-tick instanceが併存。async/outfit/call-orderを含む再現modelは未完成。 game logicの実時間読み出し箇所は限定的（§24.7追記）で、frame単位timerはspeedupでずれない。 |
| RNG/desync（1.0.0 code解析） | GlobalRandom（xorshift128）1個 + stage名hash再seed（init前半）+ tick seed独立instance群まで判明（30.2.1–30.2.2）。desync候補としてload中のBGM区間抽選（実時間依存）、camera/clipping依存の消費（30.3.1, 30.6）を特定。BGM抽選の実時間依存の裏付け、1 frameあたり・init中の消費回数の実測、outfit依存の経路は未解決。 |
| Checkpoint warp / autosave timing | 未解決: autosaveの書き込みがframe進行・RNGへ影響するか。Moon取得中のautosave要求がいつ立つかは資料間で差異（§29.12、[要再検証]）。warpの条件とframe、autosaveの条件は§29.11・§29.12で解決（1.0.0と1.3.0で同じ構造）。 |
| Roll Skew CT direction | 2024 logsではstick history依存らしいが決定則不明。後続6-channel auditでも一般式未発見。 |
| Goldfire Detach / Double Goldfire | Discordで応用あり。一般定義/code model未整理。 |
| RCC version 1.2 | harder/more preciseになる根本差を未特定。 |
| OdysseyPhysics | partial/private寄り研究lead。現行制作toolとしては扱わない。 |
| 被弾後に立てない物 | [Discord観測]（wallonice 2026-10-24 `1563580968713986151` `1563662829221970001` `1563662851191873660`、Grey `1563651338892738652`、Intral `1563652268673474745`、psyGamer `1563653284533772479`）: Sandのscriptで、被弾した物（Checkerchampによれば箱）に着地してwarpする案は、被弾後はcollisionが無く立てないので成立しない（walloniceが確認）。Cappyは被弾後も当たる（Grey）。対象actorは未特定。decompでは被弾・破壊時に `al::invalidateCollisionParts` を呼ぶ物がある（例 `BlockQuestion`、`PoleClimbParts` の壊れる版）が、この物がどれかは分からない。[未RE] |
| Night Metroの見えない坂 | [Discord観測]（ajcmzlx_ 2026-11-27 `1575848552565837864`、wallonice `1575849293611401217`、Bela `1575849382534975611`、Vivian (jolly) 2026-11-29 `1576620568361435167`）: 坂（ramp）があり歩けるが、Night Metroでは見えない。Day Metroではtextureがある。smallantが紹介した既知の現象。[romfs 1.3.0] Metro homeの配置では、夜（scenario 1）と昼（scenario 2）で地形部品の組が別（夜だけ `CityWorldHomeGround000`・`CityWorldHomeWall000`〜`007`・`CityWorldHomeStep015`/`020`、昼だけ `CityWorldHomeGround003`・`CityWorldHomeStep002`〜 など）なので、夜の部品のmodelとKCLが一致していない箇所がある、という説明は立つ [推定]。坂の場所が分からないため、どの部品かは特定していない。[未確認] |

| Hitstop frame数 | 未解決: 実機計測。停止frame数の規則とreactionごとの設定値は§29.6で解決（delay 2は `StopSceneFrame` そのまま、delay 0は N−1。[romfs 1.3.0] / [Game code 1.0.0]）。 |
| LunaKit開始直後の1更新 | `FRAME 0` 始まりのscriptで開始後最初の更新がcommandなし（実入力holdが残る）になるsource上の推論。実機未計測。 |
| 国移動演出のframe数 | オデッセイ移動・ワープ穴演出の長さが読み込み時間で変わり、その間TAS frameが進む。ばらつきの大きさは未計測。 |
| BGM拍依存object | 2Dコイン等が拍を読む。拍が実再生位置由来ならspeedup/処理落ちで再現性が変わる。取得元未確認。 |
| Stage Pause中のhitstop消費 | code経路上はpause中もhitstop残りが減る。desyncへの実影響は未確認。 |
| Moon取得デモの「Play扱い」区間 | §29.12で解決: DemoEnd区間は一般actorも通常どおり動く（[Game code 1.0.0]）。長さは約210 frame（[romfs 1.3.0]）。 |
| 月の国地下の見えない壁 | `BreakPillar4` 再生中に門が1発目を受けると壁が残る（§20.6、1.0.0 code）。`BreakPillar4` の長さ（この現象が起こり得るframe数）、門のsensorの大きさ、炎の玉の壁判定の角度条件は未解析。エミュ未再現。 |
| DamageSwimの着水硬直 | §2.8で解決: step 41から泳ぐボタンで抜けられ、押さなければ146 frame（[Game code 1.0.0] / [romfs 1.3.0] と [実測 1.3.0] が一致。実機計測は未）。 |
| 210 step待ち | 1.0.0はオープニング後・Odyssey墜落・家への襲撃で確認。1.3.0はオープニング後を確認し、他の遷移は未照合（§29.9）。 |
| scenario start camera / skip | 流す条件はcodeで確定（§29.14）。skipのボタン（A / +）は資料間で差異（§29.8）。 |
| 国間移動の行き先差し替え | HomeStatus 3 / 6でCloud / Ruinedへ差し替え（§29.13）。Cascadeの7→3変換は命令読みが1件だけ [要再検証]。 |

---

# Appendix A. Horizontal Movement Data

数値は `Odyssey Movement Data v2.xlsx / Horizontal Motion`。`F/B/S` = max forward/backward/sideways acceleration。

| Action | Forward max | Total max | Initial v0 | Velocity cap | F/B/S accel | Vectorable | Fully vector | TJ chain | Notes |
|---|---:|---:|---|---|---|---|---|---|---|
| Ledge Grab Jump | 3 | 4.2426 | 1.5 | 3 | .5 / 1 / .3 | Yes | 10f | No | first11f accel不可 |
| Backflip | 9 | 9 | 5 | 9 | .2 / .2 / .2 | No | N/A | Jump1 | |
| Air CT | 7 | 9.8995 | min(v1,7) | 7 | .5 / 1 / .3 | Yes | 24f | No | 24f後Falling |
| Rainbow Spin | 7 | 9.8995 | min(v1,7) | 7 | .5 / 1 / .3 | Yes | 24f | No | 31f後Falling （= `CapCatchPop`、§8.8。初速・重力はAppendix Bの追記） |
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
| Uncapture | ? | ? | default5 | max(v0,14) | .5 / 1 / .3 | Yes | ? | No | capture依存 （初速の式はAppendix Bの追記） |
| Falling | 30 | 42.4264 | min(v1,30) | max(v0,11) | .5 / 1 / .3 | Yes | 100f | No | |
| Rocket Flower Jumps | 38 | 53.7401 | 38 | 38 | .5 / 1 / .3 | Yes | 127f | | |
| Sideflip | 9 | unlimited | 9 | 9 forward | .25 / .5 / .075 | Yes | unlimited | No | sideways uncapped。0までdecel可、reverse不可 |
| Bonk/Damage | 2 | 2 | 2 | 2 | 0 / 0 / 0 | No | N/A | No | |

RE裏付け: 一致（Jump系の `Initial v0 = min(v1,24)`・`Velocity cap = max(v0,14)`・`Total max = cap·√2`、Spin Jump 8、RF 38）— `PlayerActionAirMoveControl::setup` / `update`（§3.8）。

### A.1 Uncaptureと送電線の解除初速

[Game code 1.0.0] 速度指定がなく倍率1の通常解除では、水平5・上20から始まり、最初のFに重力1.5を引いて上18.5になる（Appendix B）。キラーもこの経路を使う。例外として、ワンワンをBroodeが叩くと水平40・上50、ワンワンが敵にぶつかると水平15・上15。送電線・ジッパー・発射装置には着地点との距離から速度を決める経路がある。

[Game code 1.3.0] `PlayerStateEndHack::exeJump` が空中制御に渡す上限は10000。この値だけでは解除直前の速度を引き継ぐかは決まらない。上記の対象別初速は1.3.0では未照合。

[Game code 1.0.0] 送電線を自分で解除するとき、端で待機中の `MoveEnd` では `rs::endHackElectricWireToDestination` が配置の着地点を使う。移動中に解除すると通常解除になる。式の座標は送電線の端と実際に飛び出す位置を区別する。

- 水平速度ベクトル = 0.04 × (着地点のXZ − 飛び出す位置のXZ)
- 初回の鉛直速度 = 8 − 重力1.5 = 6.5

[実行log 1.3.0] 砂の国scenario 1の `rail15` で、キャプチャを保ったままLunaKitで端から遠ざけて解除。飛び出す位置XZ (24492.8, −13378.3)、着地点XZ (17150, −13750) から求めた水平成分 (−293.7, −14.9) は実測と一致。水平速度294.1/Fを壁に当たるまで6F維持した。入力記録がなく、Vectoringの効果は判定できない。

[Game code推定] 1.3.0の44ステージの配置で、端から着地点へ50だけ進んで出ると近似した通常時の最大値は同じ砂の端の **26.8/F**。次点はクッパの国 `rail120` の20.0/F。向きのずれを無視した計算値で、全ステージの実測上限は未確定。

[Game code 1.0.0] デモでキャプチャ対象ごと動かすには、対象側が `HackDemoStart` を受理し、`rs::replaceDemoPlayer` が対象を移す条件を満たす必要がある。受理を確認したのは肉・釣りのジュゲム・レースのユキマル。送電線・ジッパー・発射装置は受理しない。キャプチャ開始演出中にデモが始まって解除を免れても、この経路で移るのはMario側。通常操作で送電線の端から大きく離れて解除する方法は未確認。

RE裏付け: 一致（表のUncaptureの既定水平初速5）。[未RE] 送電線から出た後に横入力が効き始めるFと、表の速度上限を適用できる範囲。

元ソース: [解除初速の追跡結果](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/a12553207a614bb120bf67c2cfaf6d2359500efe/docs/re/anyp-search-2026-12-24/queue.md#L58-L62)、[砂の送電線と配置比較](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/a12553207a614bb120bf67c2cfaf6d2359500efe/docs/re/anyp-search-2026-12-24/opus-warp-results.md#L46-L55)、[デモ中の移動対象](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/a12553207a614bb120bf67c2cfaf6d2359500efe/docs/re/anyp-search-2026-12-24/opus-warp-extras.md#L23-L30)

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

RE裏付け: 一致（延長0のjumpは Initial vY = PlayerConst跳躍力 − 重力、延長ありはPlayerConst値そのもの。§4.1、Appendix B-2）。B-2に対応する定数が無い行のうち、Ledge Release は入力無効8 + release frame = first 9f（§7.7 [Game code 1.0.0]）、GPの25f空中停止は `HipDropStart` animationの長さ（§7.6 [romfs 1.3.0]）、Uncapture と Rainbow Spin は次のとおり。— 元ソース: [LunaKit RE `re-batch2/player-physics/PlayerConst_table.tsv`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst_table.tsv) / [LunaKit RE `re-batch2/player-physics/states.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/states.md) §3.2・§3.5

[Game code 1.0.0]:
- **Uncapture**（`PlayerStateEndHack`）: capture終了のparameterが速度を直接渡さないとき、速度 = `倍率 × (5 × 水平の向き + 20 × 上)`。最初のframeに重力 `JumpGravity` 1.5 が掛かるので、表の **Initial vY 18.5 = 20 − 1.5**、水平の既定 **5** と一致。空中移動は水平の下限 `NormalMaxSpeed` 14（Appendix Aの `max(v0,14)`）、重力 1.5、延長frame数と倍率はcapture側のparameter（`HackEndParam`）。capture側が速度そのものを渡す経路もある。
- **Rainbow Spin** = 空中で帽子を受け止めたときの **`PlayerStateCapCatchPop`**（§8.8 Cap Return Spin と同じstate、animation `JumpCapCatchAir`）[Game code推定: 名前の対応。数値はすべて一致]: 跳躍力 `CapCatchPopPower` **10**、重力 `CapCatchPopGravity` **0.8**（表の 9.2 = 10 − 0.8、重力 .8）、水平の上限と下限は `SpinAirSpeedMax` **7**（Appendix Aの `min(v1,7)`・7）。animationが終わり、かつ **step 30以上**で終わる（表の「31f後Falling」）。
  月面は `PlayerConstMoon` が `CapCatchPopGravity` だけを **0.6** に上書きし（跳躍力 10 と水平 7 は同じ）、Vector Calculator の月面の重力 0.6 と一致する [romfs 1.3.0]（`ObjectData/PlayerActorHakoniwa.szs` の `PlayerConstMoon.byml`）。RE裏付け: 一致（VC）。
- **Pole（capture、`HackFork`）の flick** [Game code 1.0.0]（decomp master `HackFork::shoot`（NonMatchingMinor: 命令の順序と register だけの違い）・`exeHackBend`・`trySwingJump`）: Pole の capture から飛び出す速さは定数で、ActorParam ではない（romfs（1.3.0）`ObjectData/HackFork.szs` に ActorParam は無い）。通常の flick は **55.7**、振りで発射した**Swinging Jump は 61.27**。通常の引き始めには、引く向きと Pole の上下どちらかの軸との角度が **45° 未満**であることが必要（`exeHackWait` の内積の絶対値 > cos45°、`getJumpRange`。`LimitterFree` の Pole は 180°）。真下側へ深く引いたときは front の逆向きへ最大 8 の補正が加わる。Vector Calculator の 39.385849 / 43.324432 は、55.7 / 61.27 を45°に引いたときの成分（× cos45°）と float32 で一致する。RE裏付け: 一致（VC の 61.27・39.385849・43.324432）。発射後の Mario 側の空中移動（`endHackAirVelocity` → EndHack）と VC の「15 u/fr 11f」の対応は [未RE]。VC の「Pole Flick」「Fork Flick」がそれぞれ `HackFork` か `PoleClimb` かは VC のソースで未確認 [推定: `HackFork` の capture 対象が Pole であることは §24.9 の表の `Fork（HackFork）` と archive 名からの判断]。

  ```cpp
  // HackFork::shoot（発射の速度）
  launchDir = 引いた向き mPullDirection（真下から110°より下を向くなら −Y を足して正規化）;
  scale = 引いた向きが真下から45°以内なら −8 × (1 − (1 − t)²)（t = 45°から真下までの割合）、それ以外 0;
  launchSpeed = mIsSwingJump ? 61.27 : 55.7;
  velocity = scale × front − launchSpeed × launchDir;   // 引いた向きの反対へ飛ぶ
  rs::endHackAirVelocity(…, velocity, mEndHackDelay);
  ```

  `HackWait` の全 step と `HackBend` の step 0–15 では `trySwingJump` が優先される。振りを検出したとき、または記録済みの振りの経過カウンタが加算後も 10 以下なら、引く向きを再設定する。`mIsHorizontal` なら真下、それ以外なら水平に設定する。水平なら上の式で水平単位ベクトルに −Y が足され、反転後の水平速度と vY がともに 43.324432 になる。別経路として、`HackBend` で発射準備が済み、引く入力を保ったまま振りを検出すると、`mEndHackDelay` を 60 にして Swinging Jump に移る。この 60 は `trySwingJump` 成功時には設定されない。

  元ソース: romfs（1.3.0）`ObjectData/HackFork.szs` / [master HackFork.cpp L359–388（`trySwingJump`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/MapObj/HackFork.cpp#L359-L388) / [L412–414（`getJumpRange`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/MapObj/HackFork.cpp#L412-L414) / [L428–467（`shoot`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/MapObj/HackFork.cpp#L428-L467) / [L612–669（`exeHackWait` / `exeHackBend`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/MapObj/HackFork.cpp#L612-L669)

- **capture しない Pole からの jump** [Game code 1.0.0]（`PlayerStatePoleClimb`）: 側面の待機中と頂上の待機中は、つかんでいる面が有効なら移動・旋回より先に jump を判定する。頂上に上がる途中（`TopStart`）も animation 終了を待たずに跳べる。側面の `Jump` は **step 1 から**、頂上の `TopJump` は **step 0 から** `isPoleJump` と `isEnableTrample` がともに真になる。ここから Mario は空中の遷移判定（`tryChangeNerveFromAir`）に入り、踏みつけも許可される。初速・重力・入力制限が WJ と共通かは [未RE]。

  元ソース: [LunaKit 1.0.0（側面の待機）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L74774-L74807) / [頂上への移行と待機](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L75175-L75268) / [jump と踏みつけの判定](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L74297-L74367) / [空中遷移](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L35236-L35265)

PlayerConstのgetter名はvtableの並びから当てた [Game code推定]（値が観測と一致することで確認）。
元ソース: [LunaKit Ghidra 1.0.0（capture終了の速度 `receiveMsg`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L38485-L38516) / [LunaKit Ghidra 1.0.0（`PlayerStateEndHack::exeJump`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L68393-L68449) / [LunaKit Ghidra 1.0.0（`PlayerStateCapCatchPop::exePop`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L67004-L67048) / [master PlayerConst.cpp L251–L252（`CapCatchPop`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L251-L252)

### Downward actions

- Falling: `vY_new = previous -1.5`、gravity1.5、cap **-35**。
- GP: **25f vY=0**、その後instant **-45**。
- Spindrill: initial **-36.5**、gravity1.5、cap **-45**。
- default downward capは-35だがGP/SPは超える。

## B-2. PlayerConst既定値とMovement Data / Wikiの照合

[Game code 1.0.0] PlayerConst（615項目）の**コード上の既定値**。実際のゲームはromfs BYML `PlayerConst`（Moonステージは`PlayerConstMoon`）を読み、BYMLにあるキーは上書きされる。

[romfs 1.3.0]（ユーザー提供のromfs。`ObjectData/PlayerActorHakoniwa.szs`・`ObjectData/MarioCapCommonInfo.szs` 内のBYML。romfsのファイルそのものはこのrepoに置かない） `PlayerActorHakoniwa.szs` には **`PlayerConstMoon.byml` だけがあり、`PlayerConst.byml` は無い**。`createMarioConst` は `PlayerConst%s` のBYMLが無ければ既定値のコンストラクタを使うので、**通常ステージのPlayerConstはコード上の既定値がそのまま実値**になる（このromfsの場合）。1.0.0のromfsに `PlayerConst.byml` があるかは未確認だが、下表の多くの項目で既定値がMovement Dataの実測を再現していることと整合する。月面ステージで上書きされる44項目は下の「PlayerConstMoon の実値」。下表の「一致」は既定値が観測値を再現することを示し、その項目はBYMLでも同値と推定できる [Game code推定]。

[Game code 1.3.0] 1.3.0のPlayerConstは **616項目**。`CollisionResetLimitHigh`（slot 25）が追加され、それより後ろのfieldは1.0.0から4 byteずれる（例: `NormalMaxSpeed` 0xEC → 0xF0）。LunaKitも1.2.0で同じ1 float分のずれを入れているので、追加は1.2.0からと推定 [Game code推定]。追加項目の意味は未調査 [未RE]。既定値は1.3.0でも `NormalMaxSpeed` 14 / `JumpBaseSpeedMax` 24 / `JumpMoveSpeedMax` 30 / `SquatWalkSpeed` 3.5 で、下表と一致する（BYML実値は未確認）。

[Game code 1.3.0] PlayerConstは共有の定数表ではない。`PlayerActorHakoniwa::initPlayer` が `PlayerFunction::createMarioConst` でsceneごと・playerごとにheapへ作る（Yoshiは `createYoshiConst` で別に作る）。2Dの最高速は別項目 `NormalMaxSpeed2D`。毎frame getterで読むかは推定（LunaKitが値を書き換えると効くことからの推定）。

元ソース: [smo-practice-3 speed edit調査（PlayerConstの1.3.0 layout）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/speed_edit.md)

**PlayerConstMoon の実値**（[romfs 1.3.0]（ユーザー提供のromfs。`ObjectData/PlayerActorHakoniwa.szs`・`ObjectData/MarioCapCommonInfo.szs` 内のBYML。romfsのファイルそのものはこのrepoに置かない））。月面ステージでは次の44項目だけが上書きされ、ほかは通常ステージと同じ既定値。

| キー | 既定値（1.0.0 code） | Moon（romfs） |
|---|---:|---:|
| `AnimFrameRateMaxDash` | 4 | 3.5 |
| `AnimFrameRateMaxDashFast` | 5 | 4.5 |
| `AnimFrameRateMaxRun` | 3.5 | 3 |
| `CapCatchPopGravity` | 0.8 | 0.6 |
| `CapHeadSpringJumpGravity` | 1.2 | 0.8 |
| `CapHeadSpringJumpGravityHigh` | 1 | 0.6 |
| `CapLeapFrogJumpGravity` | 1 | 0.4 |
| `CapLeapFrogJumpPower` | 32 | 30 |
| `CapLeapFrogJumpPowerAir` | 26 | 25 |
| `CenterTiltRateMax` | 0 | 1 |
| `GrabCeilLeavePopGravity` | 1.2 | 0.6 |
| `GravityAir` | 1.5 | 1 |
| `GravityDamage` | 0.95 | 0.7 |
| `GravityWallSlide` | 0.5 | 0.2 |
| `HeadSlidingGravityAir` | 2 | 0.8 |
| `HeadSlidingJump` | 28 | 17 |
| `HeadSlidingSpeed` | 20 | 18 |
| `HipDropGravity` | 45 | 1.5 |
| `HipDropSpeed` | 45 | 0 |
| `JumpGravity` | 1.5 | 0.4 |
| `JumpGravity2nd` | 1.5 | 0.4 |
| `JumpGravity3rd` | 1 | 0.3 |
| `JumpGravityCapCatch` | 1.3 | 0.6 |
| `JumpGravityForceRun` | 1 | 0.35 |
| `JumpHipDropPower` | 40 | 32 |
| `JumpPowerMax2DArea` | 27.5 | 24 |
| `JumpPowerMin2DArea` | 23.5 | 20.5 |
| `LongJumpGravity` | 0.48 | 0.2 |
| `SpinFlowerJumpDownFallInitSpeed` | 15 | 0 |
| `SpinFlowerJumpDownFallPower` | 2 | 1.5 |
| `SpinJumpDownFallInitSpeed` | 35 | 0 |
| `SpinJumpGravity` | 0.4 | 0.18 |
| `SquatJumpGravity` | 1 | 0.45 |
| `TrampleGravity` | 1.75 | 0.5 |
| `TrampleGravity2D` | 1.75 | 0.5 |
| `TrampleHighGravity` | 1 | 0.4 |
| `TrampleHighGravity2D` | 1 | 0.4 |
| `TrampleHighJumpPower2D` | 32 | 27 |
| `TrampleHipDropGravity` | 1.5 | 0.4 |
| `TrampleHipDropJumpPower` | 35 | 30 |
| `TurnJumpGravity` | 1 | 0.45 |
| `WallClimbJumpGravity` | 1.5 | 0.8 |
| `WallJumpGravity` | 0.95 | 0.3 |
| `WallJumpInvalidateInputFrame` | 25 | 30 |

- `NormalMaxSpeed` などの速度系は上書きされないので、§4.7 の月面TJの速度条件はコードの `×0.5` だけで決まり、14 × 0.5 × 0.99 = **6.93**（既定値14のまま）。
- 主な違いは重力系（Jump系・LJ・Spin Jump等がおおむね1/3〜1/4）と、`WallJumpInvalidateInputFrame` **30**（月面のWJ後の入力無効）。

延長0のjumpでは初frameから重力が掛かるため、Movement Dataの「Initial vY」= 跳躍力 − 重力。

**Spin Flower jump**（jump種別13、`JumpSpinFlower` nerve）[Decomp PR #1327 / Matching]（`PlayerStateJump::exeJumpSpinFlower` / `exeJumpSpinFlowerDownFall` / `updateNerveDownFall`）

- 初速は**花の側から届くjump要求の値**（`mJumpMessageRequest->jumpPower`）で、PlayerConstには無い。開始frameに縦成分を捨て、上向きにその値を足す。

  [Game code 1.0.0] **`CapTrampoline`** は、配置引数 `IsMoon` と踏み方に応じて次の初速を `rs::sendMsgRequestPlayerSpinJump` で送る。数値はSMO 1.0.0のデータ領域にある2つの定数表で確認した。

  | `TrampleHit` での判定経路 | 通常 | 月（`IsMoon`） |
  |---|---:|---:|
  | `attackSensor`（速さ1.45以上、再発動の待ち時間が終了） | 60 | 50 |
  | `receiveMsg`（速さ8.5以上、Rolling・踏みつけ・Sphinx Jump Attack） | 60 | 50 |
  | `receiveMsg`（速さ8.5以上、`isMsgPlayerAndCapObjHipDropAll` が真） | **68** | **55** |

  いずれも花のstateによる制限があり、接触した側の3次元速度と花へ向かう方向の内積が0以上のときに判定を通る。Hip Drop系で初速が上がるのは、花を踏むときの判定。跳んだ後のFlower Spinpoundの下降初速とは別に決まる。

  `CapTrampoline` がSpin Flowerであることは、`IsMoon` と `sendMsgRequestPlayerSpinJump` からの [Game code推定]。bossの `CapThrowerCap` も同じjump要求を送り、`lerp(P, 1.3P, 水平距離 / 2300)` で距離に応じて最大1.3倍にする。

  元ソース: [LunaKit Ghidra 1.0.0（`IsMoon` の読み込み）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_mapobj.c#L42174-L42199) / [`CapTrampoline::attackSensor`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_mapobj.c#L42250-L42321) / [`receiveMsg` のHip Drop分岐](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_mapobj.c#L42322-L42405)

- 重力は**上昇中は `JumpGravity`**（1.5、月0.4）で、縦速度が0以下になると `SpinFlowerJumpGravity` **0.1**。下降に入ってから **80frame**（`SpinFlowerJumpStayFrame`）は落下上限が `SpinFlowerJumpStaySpeedMax` **1**、その後は `SpinFlowerJumpFallSpeedMax` **8**。上昇中は毎frameこのcounterを80に戻す。
- 水平は `rs::moveParallelJump`（accel 1、上限 `SpinFlowerJumpVelMax` **9**）。stickを入れていないframeは水平速度×**0.95**（`SpinFlowerJumpNoInputBrake`）。
- **Flower Spinpound**（GP、`JumpSpinFlowerDownFall`）: 最初のframeに重力方向（下向き）の速度を **15** に設定（`setVelocityToGravity`、月面は0）、以後毎frame +2（月1.5）、上限30。`DownFallFrameMin` 5 frame以上たってGPを離すと、空中ならSpin Flower jumpへ戻る。戻ったときはanimation `SpinJumpLoop` から始まり、下向きに8を足す。
- 天井に当たると跳ね返す（他のjumpと同じ処理）。接地で終わる。

RE裏付け: 一致（通常の踏み方でVCの初速60 / 月50と一致。「最初の40f / 月125f」= 初速 ÷ 上昇中の重力 = 60 / 1.5、50 / 0.4。`SpinFlowerJumpDownFallInitSpeed` 15 は下向き）。

元ソース: [PR #1327 PlayerStateJump.cpp L188–L192（種別13）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L188-L192) / [L713–L781（`exeJumpSpinFlower` / `DownFall`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L713-L781) / [L783–L801（`updateNerveDownFall`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L783-L801)

### Vertical

| Action | PlayerConst（既定値） | 計算 | Movement Data / Wiki | 照合 |
|---|---|---|---|---|
| Single | `JumpPowerMin/Max` 17 / 19.5、重力1.5、延長10 | v=3→17、v=14→19.5 | 17 / 19.5、max312 / min136.5 | 一致 |
| Double | `ContinuousJumpPowerMin` 19.5 / `JumpPowerMax2nd` 21、1.5 | | 19.5 / 21、max346.5 | 一致 |
| Triple | 19.5 / `JumpPowerMax3rd` 25、`JumpGravity3rd` 1.0 | | 25、550 / 325 | 一致 |
| RF jump | `JumpPowerForceRun` 18 / `JumpGravityForceRun` 1.0、延長10 | | 18、1、333 / 171 | 一致 |
| CRJ | `JumpPowerCapCatch` 22 / 1.3、延長10 | | 22、0 then 1.3 | 一致 |
| Backflip | `SquatJumpPower` 32 / 1.0 | 32−1 = 31 | 31 / 1 / 496 | 一致 |
| Sideflip | `TurnJumpPower` 32 / 1.0 | 31 | 31 / 1 / 496 | 一致 |
| Vault | `CapLeapFrogJumpPower` 32 / 1.0 | 31 | 31 / 1 | 一致 |
| 2P Midair Vault | `CapLeapFrogJumpPowerAir` 26 / 1.0 | 25 | 25 / 1 / 325 | 一致 |
| GPJ | `JumpHipDropPower` 40 / `JumpGravity` 1.5 | 38.5 | 38.5 / 1.5 / 513 | 一致 |
| GP CB / GP enemy bounce | `TrampleHipDropJumpPower` 35 / 1.5 | 33.5 | 33.5 / 1.5 / 390.5 | 一致 |
| Normal CB / Large Bounce | `TrampleHighJumpPower` 25 / `TrampleHighGravity` 1.0 | 24 | 24 / 1 / 300 | 一致（通常のCBはjump種別11で、この定数を使う [Game code 1.0.0 + Decomp PR #1327 / Matching]） |
| Small Bounce | `TrampleJumpPower` 20 / `TrampleGravity` 1.75 | 18.25 | 18.25 / 1.75 | 一致 |
| Bouncy Object Bounce | `TrampleJumpCodePower` 57 / 1.5 | 55.5 | 55.5 / 1.5 | 一致 |
| Spin Jump | `SpinJumpPower` 20 / `SpinJumpGravity` 0.4 | 19.6 | 19.6 / 0.4 | 一致 |
| Air CT | `SpinAirJumpPower` 6 / `GravitySpinAir` 0.3 | 5.7 | 5.7 / 0.3 | 一致。RE裏付け: 一致（SpinCap が setup に渡す値、§5.4） |
| Dive | `HeadSlidingJump` 28 / `HeadSlidingGravityAir` 2 | 26 | 26 / 2 / peak13 | 一致 |
| LJ | `LongJumpJumpPow` 12 / `LongJumpGravity` 0.48 | 11.52 | 11.52 / 0.48 | 一致 |
| WJ / Pole | `WallJumpPower` 23 / `WallJumpGravity` 0.95 | 22.05 | 22.05 / 0.95 | 一致 |
| Roll Boost (vertical) | `SlopeRollingStartJumpPower` 12 / 1.5 | 10.5 | 10.5 / 1.5（§11.1 +10.5） | 一致 |
| Damage / Bonk | `HopPowerDamage` 12 / `GravityDamage` 0.95 | 11.05 | 11.05 / 0.95 | 一致 |
| Dive CB | `CapHeadSpringJumpPowerHigh` 22 / 1.0 | 21 | 21 / 1 | 一致（`HeadSliding` 中にCappyへ当たると種別10。[bulk `attackSensor`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_bulk.c#L37712-L37830)） |
| Falling cap | `FallSpeedMax` 35 | | −35 | 一致 |
| GP | `HipDropSpeed` / `HipDropSpeedMax` 45 | | −45 | 一致 |
| Spindrill | `SpinJumpDownFallInitSpeed` 35、`DownFallPower` 1.5、`DownFallSpeedMax` 45 | 初frame 35+1.5 | −36.5 / 1.5 / cap −45 | 一致 |
| 水中vY cap | `SwimRiseSpeedMax` 7.5 / `SwimFallSpeedMax` 6.5 | | 7.5〜−6.5（§16.13） | 一致 |
| Underwater GP | `SwimDiveStartSpeed` 26.5、`SwimDiveBrake` 0.875 | | −26.5、0.875 decel（§16.6） | 値一致（対応は名前からの推定） |
| Underwater GPJ | `SwimJumpHipDropSpeed` 27、`BrakeV` 0.98、`Gravity` 0.2、`MoveSpeedH` 3、`AccelH` 0.25、`PopJumpAdd` 7 | 27×0.98−0.2 = 26.26 | 26.26、2% decay後0.2、cap3 / .25、水面で+7（§16.6） | 値一致（対応は名前からの推定） |

元ソース: [LunaKit RE `re-batch2/player-physics/PlayerConst.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst.md) §1–§2 / [LunaKit RE `re-batch2/player-physics/PlayerConst_table.tsv`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst_table.tsv) / [LunaKit RE `re-batch2/player-physics/states.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/states.md) §3.2–§3.5

### Horizontal / ground

| Action | PlayerConst（既定値） | Movement Data / Wiki | 照合 |
|---|---|---|---|
| Running cap | `NormalMinSpeed` 3 / `NormalMaxSpeed` 14 | `11r + 3`、14 | 一致 |
| RunAfterTurn | `RunAfterTurnSpeedMax` 17 | 17（§3.1） | 一致 |
| Ice accel | `IceAccelFrame` 60（14/60） | 0.233 | 一致 |
| Jump系 cap / accel | `JumpBaseSpeedMax` 24、`JumpAccelFront/Back/Turn` 0.5 / 1 / 0.3 | 24、.5 / 1 / .3 | 一致 |
| Falling cap | `JumpMoveSpeedMax` 30、`JumpMoveSpeedMin` 11 | 30、max(v0,11) | 一致。RE裏付け: 一致（空中CT後の落下で SpinCap が setup に渡す値、§5.4。Fall stateも同じ値、`exeFall`、表の下） |
| Backflip | `SquatJumpBackPower` 5、`SquatJumpMoveSpeedMax` 9、`MovePowerFront/Side` 0.2 | 5 / 9 / .2 | 一致 |
| Sideflip | `TurnJumpVelH` 9、`TurnJumpAccel/Brake/SideAccel` .25 / .5 / .075 | 9、.25 / .5 / .075 | 一致 |
| Long Jump | `LongJumpSpeed` 23、`LongJumpInitSpeed` 14、`LongJumpMovePow` 4、`LongJumpSpeedMin` 2.5、accel .25 / .5 / .25 | 23、min(v1+4,14)、2.5 | 一致 |
| Dive | `HeadSlidingSpeed` 20、`SpeedMin` 2.5、`Brake` .5、`SideAccel` .125 | 20 / 2.5 / 0 / .5 / .125 | 一致 |
| Air CT | `SpinAirSpeedMax` 7 | 7 | 一致。RE裏付け: 一致（SpinCap が setup に渡す値、§5.4） |
| Spin Jump | `SpinJumpMoveSpeedMax` 8 | 8 | 一致 |
| Spinning（地上） | `GroundSpinMoveSpeedMax` 8、`GroundSpinBrakeRate` 0.95 | 8、5%/fr | 一致 |
| WJ | `WallJumpHSpeed` 8.6、入力無効25f | 8.6、first25f（Moon30f） | 通常は一致。Moonの30fは `PlayerConstMoon` の `WallJumpInvalidateInputFrame` 30（下の月面の表） |
| RF | 強制dash 38 | 38 | 一致 |
| Crouch | `SquatAccelRate` 1.2、`SquatBrakeRate` 0.95、`SquatBrakeEndSpeed` 3.5、side `0.93` / `0.25` / 上限率0.5、ice `0.985` / `0.975` / 0.1、`SquatWalkSpeed` 3.5、`SquatWalkTurnSpeed` 30 / `TurnFrame` 10 | +20%、5%、3.5、7% / .25 / 半分、1.5% / 2.5% / .1、3.5、30°/fr・3°/fr² | 一致 |
| Rolling | `SlopeRollingMaxSpeed` 35、`Brake` 0.998、`BrakeOnSkate` 0.999、`SpeedEnd` 17、`SpeedStart` 20、`SpeedBoost` 30、`Accel` 0.6、`SideAccel` 0.4 / skate 0.6 | 35、0.2%、ice 0.1%、<17終了、Crouch Roll 20、GP Roll 30、downhill上限0.6、steering 0.4 / ice 0.6 | 一致 |
| Roll Boost floors | `SpeedStart` 20 + 段×`ReStartMaxAdd` 3、`ReStartAccel` 6、`ReStartInterval` 15 | 20 / 23 / 26 / 29、最短15f | 一致（§11.6のdecomp式と整合） |
| Surface swim | `SwimSurfaceSpeedMaxH` 9、`SwimSurfaceAccelH` 0.25、`SwimBrakeRateH` 0.975 | 9 / .25 / 2.5% | 一致 |
| Surface CT | `SwimSurfaceSpinCapSpeedMaxH` 13、`SwimSurfaceSpinCapFrame` 45 | 13、effect 46f | capは一致。frame数は1f差（数え方の差か未確認） |
| Running coyote | `GravityMove` 7 | −7定速 | 一致（`GravityMove`、§3.4） |
| Waiting / Moonwalk coyote | `Gravity` 3 | −3 u/fr² | 値一致（対応は推定 → [Game code 1.0.0]、`rs::waitGround`、§3.7） |

RE裏付け: 一致（Jump系の `Initial v0 = min(v1,24)`・`Velocity cap = max(v0,14)`・`Total max = cap·√2`、Spin Jump 8、RF 38）— `PlayerActionAirMoveControl::setup` / `update`（§3.8）。

[Game code 1.0.0]（`PlayerStateFallHakoniwa::exeFall` の最初のframe）Fall stateは開始時に `PlayerActionAirMoveControl::setup` を次の値で呼ぶ（式は§3.8）。

| 引数 | 値 |
|---|---|
| 水平の最大 | `JumpMoveSpeedMax` 30 |
| 基本cap | `JumpMoveSpeedMin` 11 |
| 縦の初速 | 今の縦速度そのまま（`calcSpeedV`） |
| 重力 | **`JumpGravity`** 1.5（月面 0.4） |
| 入力無効frame | 通常0。特定のtriggerで入ったときだけ8（§7.7の Ledge Release の注） |

- Fallの重力キーは `GravityAir`（月1）ではなく **`JumpGravity`（月0.4）**。VCの月0.4と一致。
- `setup` はFallに入るたびに呼ばれ、開始時の水平速度の向きを新しい軸にする（§3.8）。Air CT → Falling でvectorの軸は作り直される（VCの扱いと一致）。
- cap = `max(min(h,30), 11)`（足場の慣性が無いとき）は Movement Data の「Falling cap max(v0,11)、上限30」と一致。

元ソース: [re100_all.c `PlayerStateFallHakoniwa::appear` / `exeFall`（L6074–6117・L6261–6301）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L6074-L6301)

既定値のまま観測値を再現しない項目は今回の照合範囲では見つからなかった（Surface CTの1f差を除く）。走行加速（§3.2の式）、地上rotation、Roll first frame・tilt補間（§11.4/11.5）は、使うstate（Run / GroundMoveControl / Rolling）の中身が未解析で照合していない。→ 走行加速（§3.2）・地上rotation（§3.1.2）・Brake（§3.11）・Wait coyote（§3.7）・wall slide（§7.7）は 1.0.0 decompileで既定値との一致を確認した（[Game code 1.0.0]）。Roll の1f目・tilt補間は §11.4・§11.5（[Game code 1.0.0]）を参照。

元ソース: [LunaKit RE `re-batch2/player-physics/PlayerConst_table.tsv`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst_table.tsv) / [LunaKit RE `re-batch2/player-physics/state_const_usage.tsv`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/state_const_usage.tsv)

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

[Game code 1.0.0] cutscene/NPC等のdemo puppet終了時、Marioは接地判定でWait（`EDemoEndTrigger`付き）かFall、またはSwim/Bindから再開する（§29.8）。表の各frame値とこのtriggerの対応は未照合。

[Game code 1.0.0] Marioの入力判定には1f単位の入力無効タイマーがあり、Marioのstate処理（Jump・Fall・WallAir・Slope・Rolling・空中からのnerve変更・capture終了・Bind・配置直後・特定のcollision message）がこれを1にする。フレームFで1にされると**F+1の間はPlayerInputの全判定（ボタン・振り・スティック）が無効**、F+2で解除。Fの判定には影響しない。各stateが1にする条件は未解析なので、上表の1f差との対応は未確認。→ 1にする条件は下で解決。

[Game code 1.0.0]（一括decompileの `PlayerActorHakoniwa` 各exe）入力無効timerを1にする所は次の2種類だけ。

1. **`InvalidateInputFall` areaの中で空中にいる**とき（`PlayerJudgeInvalidateInputFall`: 地面に当たっていない間、その位置が `InvalidateInputFall` areaの中なら成立）、Jump・Slope・Rolling・WallAir・capture終了・Bind・空中共通の遷移（`tryChangeNerveFromAir`）は Fall へ移り、同時に1fの入力無効を立てる。Fall stateも、自分の持つarea・フラグが立っている間は毎frame立て直す（意味づけは [Game code推定]）。
2. **配置直後**（`initAfterPlacement`）で、colliderが接地を返さないとき（action trigger 7 も立てる）。

したがってLZ・NPC・ヒントアートなどのデモ明けの Regaining Control の差（表の値）は、この入力無効timerでは説明できない。デモ明けのstate（Wait / Fall / Swim / Bind、§29.8）と、各stateの着地硬直・`isEnableCancelAction`（Waitの硬直中はCT・Run・Jumpを判定しない、§3.5）の側で決まる [未RE: 表の各値との対応]。

元ソース: [bulk `initAfterPlacement` L30266–L30330](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L30266-L30330) / [bulk `exeJump` L34693–L34910](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L34693-L34910) / [bulk `exeSlope` L34141–L34212](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L34141-L34212) / [bulk `exeRolling` L34213–L34340](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L34213-L34340) / [bulk `tryChangeNerveFromAir` L34538–L34680](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L34538-L34680) / [bulk `exeWallAir` L34958–L35073](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L34958-L35073) / [bulk `exeFall` L35595–L35832](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L35595-L35832) / [bulk `exeEndHack` L36746–L36862](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L36746-L36862) / [bulk `exeBind` L36863–L37024](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L36863-L37024) / [master PlayerJudgeInvalidateInputFall.cpp L19–23](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeInvalidateInputFall.cpp#L19-L23)

[Game code 1.3.0] この入力停止（`PlayerInput::update` がcounterを見て立てる印）は、capture解除の入力 `PlayerInput::isTriggerHackEnd`（`HackFunction::isTriggerHackEnd` から呼ばれる）の先頭でも見られる。したがってMario操作だけでなく、**capture解除（ZL/ZR）にも同じ1f無効が効く**。capture中のstick読みも同じ経路を通るかは [Game code推定]。

[Game code 1.3.0] 一方、**ゲームのcameraは右stickを `PlayerInput` を通さずに読む**（`al::SimpleCameraInput::calcInputStick` が `al::getRightStick` を直接読む。`ProjectCameraInput` は `PlayerCameraFunction::calcCameraMoveInput` を使う）。ほかにgyroとreset入力の経路がある。入力無効timerやMarioが止まる場面（menu以外）でもcameraは右stickで回り、cameraの向きはclippingを通してRNGとactorの動作に効く（§30.6）。

元ソース: [smo-practice-3 全体レビュー（Fable、入力停止とcamera入力）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/re_review_full_fable_2026-11-25.md) / [smo-practice-3 全体レビューfix A（1.3.0で確かめたcamera入力経路）](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/re_review_full_fix_A_2026-11-25.md)

元ソース: [LunaKit RE `re-batch2/scene-stop/demo.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/scene-stop/demo.md) §4 / [LunaKit RE `re-batch2/player-physics/teleport.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/teleport.md) §3 / [LunaKit RE `re-batch/player-input/PlayerInput.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/PlayerInput.md) §1「入力無効タイマー」

[未RE] 表の各frame値とデモ明けstate・入力無効タイマーの対応は未照合（各stateが入力無効タイマーを1にする条件は未解析 → 上で解決。残りは表の各値との対応）。

→ 未解決（表の各行の場面ごとに、どの終わり方で再開するかの照合と観測が要る）。手掛かり [Game code 1.0.0]: 扉・絵（`DoorWarpPuppetController::exeOut`・`PictureStageChange::exeBindOut`）と土管（`DokanPuppetController::exeOut` の地上へ出る枝。もう1つの枝は終わり方の指定なし）は `endBindOnGroundAndPuppetNull` でBindを終え、**同じframeに地上の遷移**へ進む。ワープ穴の出口（`WorldWarpHole::exeOut`）は速度（穴の向き × 10 + 上へ26）を渡してから `endBindAndPuppetNull`（終わり方の指定なし = `EndFall`）でBindを終えるので、着地まで `Bind` stateのまま（jumpの判定が無い）。どちらも §29.8「Bindの終わり方」の追記。
元ソース: [LunaKit Ghidra 1.0.0（`DokanPuppetController::exeOut`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_mapobj.c#L58637-L58800) / [LunaKit Ghidra 1.0.0（`DoorWarpPuppetController::exeOut`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_mapobj.c#L62308-L62350) / [LunaKit Ghidra 1.0.0（`PictureStageChange::exeBindOut`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_mapobj.c#L121703-L121858) / [LunaKit Ghidra 1.0.0（`WorldWarpHole::exeOut`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L11744-L11815) / [LunaKit Ghidra 1.0.0（`rs::endBind*AndPuppetNull`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L113456-L113497)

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

[Game code 1.0.0] 1投目の片手motion throwのアニメ（`SpinCapStartLeft` / `Right`）は、**振り方向（gyro角速度の6f平均から作る2D方向）のx成分が正ならRight、それ以外はLeft**で決まる。純粋な上下の振り（x = 0）は**Left**になり、x成分がわずかでも正ならRightになる。投げの種類（左手/右手）は振った手で決まり、アニメの左右とは別。片手の振りではさらに横からの角度に応じたカーブ角（最大±70°、純粋な上下で最大）が付く（8.2.1）。

[Game code 1.0.0] 観測の「direct up/downはleft-handed」「tiny rightward componentでright」はこの規則と一致する（ずれの大きさも一致、§8.0）。ゲームコード上はjoystickではなく**gyro角速度**が左右を決めるので、観測時のjoystick依存はPractice Mod側のmotion入力の作り方（joystickからgyro値を作っていた可能性）による [要再検証]。現行TSV-TAS-2の `m-u` / `m-d` は角速度 x 成分のみ（方向 x = 0）なので、どちらもLeftになる。

[Game code 1.0.0]（§8.0「1.0.0 decompileでの確認と10.332uの再現」）アニメの左右と同じ規則（x > 0 なら −1、それ以外 +1）が `addCurveOffset` の符号になり、上下MCCT（カーブ角 70°）は**最後に左へ約10.32u（x ≤ 0）、右へ約10.32u（x > 0）**残る。観測の「left-handedで約10.332u left」「わずかな右成分で約10.332u right」と、向き・大きさとも一致する。joystickの依存がPractice Modのmotion入力の作り方によるという点は [要再検証] のまま。

[Wiki] <https://smo.wiki/Forward_motion_throw>: forward motion throwは「下へ振る」投げで、わずかにカーブする（§8.0 A-1）。左右（handedness）、10.332uの横ずれ、中間方向の投げについては**Wiki記載なし**。

元ソース: [LunaKit RE `re-batch/player-input/CapThrow.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/CapThrow.md) §2.2（アニメ名の左右）・§2.1（カーブ角） / [LunaKit RE `JoyPadAccelPoseAnalyzer.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/JoyPadAccelPoseAnalyzer.md) §2.4（向き = 角速度） / [LunaKit RE `re-batch/player-input/PlayerInput.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/PlayerInput.md) §6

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

## LunaKit RE（SMO 1.0.0 game code）

本文の `[Game code 1.0.0]` / `[Game code推定]`、各節末尾の「元ソース」「RE裏付け」の根拠資料。LunaKit private repo の `research/re/`（以下のリンクは commit 固定）。

- 対象バイナリ: SMO **1.0.0** `main-100`（NSO、build ID `3ca12dfaaf9c82da064d1698df79cda1`）。他versionで同じとは限らない。
- decomp: OdysseyDecomp `696db2f`（Matching関数はdecomp source、NotDecompiled関数は逆アセンブルから起こした疑似C++）。
- LunaKit commit: `0d3eb30`（private repo。リンクは閲覧権限が必要）。
- **PlayerConst値はコード上の既定値（`PlayerConst::PlayerConst()`）で、romfs BYML（`PlayerConst` / Moonステージは `PlayerConstMoon`）の実値ではない。** BYMLにあるキーは上書きされる。本文の「一致」は既定値が観測値を再現することを示すだけ。
- RE資料のラベル: [検証済み]（逆アセンブルかMatching decompで確認）/ [推定] / [未検証]。`re-batch2/hackcap/` は作業途中で検証ラベルが無い（[未検証] 扱い）。

| 領域 | 資料（リンク） | 対応するMASTER節 |
|---|---|---|
| RE全体の索引・照合 | [LunaKit RE `README.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/README.md)、[LunaKit RE `decomp-diff.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/decomp-diff.md) | Appendix H |
| フレームループ・TAS frame対応 | [LunaKit RE `re-batch/frame-loop/README.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/frame-loop/README.md)、[LunaKit RE `re-batch/frame-loop/frame-loop.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/frame-loop/frame-loop.md)、[LunaKit RE `re-batch/frame-loop/tas-frame-mapping.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/frame-loop/tas-frame-mapping.md) | §2.4、§24.2、§24.8、§29.5、§29.9 |
| controller入力パイプライン | [LunaKit RE `re-batch/input/README.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/input/README.md)（`01`〜`06`） | §25.1.1、§28 |
| 振り判定（JoyPadAccelPoseAnalyzer） | [LunaKit RE `JoyPadAccelPoseAnalyzer.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/JoyPadAccelPoseAnalyzer.md)、[LunaKit RE `re-batch/analyzer/README.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/analyzer/README.md) | §12.5、§25.2.1、§28 |
| PlayerInput・Cap Throw入力 | [LunaKit RE `re-batch/player-input/README.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/README.md)（[LunaKit RE `re-batch/player-input/PlayerInput.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/PlayerInput.md)、[LunaKit RE `re-batch/player-input/CapThrow.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/CapThrow.md)、[LunaKit RE `re-batch/player-input/TAS-quickref.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/TAS-quickref.md)） | §2.9、§3.9、§8.0、§8.2.1、§8.7、§8.10、§11.6、§16A.12、Appendix E |
| Mario物理・state・jump | [LunaKit RE `re-batch2/player-physics/README.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/README.md)（[LunaKit RE `re-batch2/player-physics/layout_and_frame.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/layout_and_frame.md)、[LunaKit RE `re-batch2/player-physics/states.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/states.md)、[LunaKit RE `re-batch2/player-physics/collision.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/collision.md)、[LunaKit RE `re-batch2/player-physics/PlayerConst.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/PlayerConst.md)、`PlayerConst_table.tsv`） | §2.6–§2.8、§3.3–§3.11、§4.1–§4.10、§5.5.2、§7.6、§7.7、§8.9、Appendix B-2 |
| RF中の連続TJ・ホウスイ | [LunaKit RE `re-batch2/player-physics/rocket-flower-continuous-triple-jump.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/rocket-flower-continuous-triple-jump.md) | §4.10、§16.13 |
| TP / puppet | [LunaKit RE `re-batch2/player-physics/teleport.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/teleport.md) | §24.9、§27.3、§29.8 |
| ヒットストップ・ポーズ・デモ | [LunaKit RE `re-batch2/scene-stop/README.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/scene-stop/README.md)（[LunaKit RE `re-batch2/scene-stop/hitstop.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/scene-stop/hitstop.md)、[LunaKit RE `re-batch2/scene-stop/pause-menus.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/scene-stop/pause-menus.md)、[LunaKit RE `re-batch2/scene-stop/demo.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/scene-stop/demo.md)、[LunaKit RE `re-batch2/scene-stop/lunakit-frame-control.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/scene-stop/lunakit-frame-control.md)） | §24.6、§24.7、§29.5–§29.8 |
| 乱数 | [LunaKit RE `re-batch2/rng/README.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/rng/README.md)（`01`〜`04`） | §30.1.1–§30.7 |
| stage遷移・save・Moon・checkpoint | [LunaKit RE `re-batch2/stage-gamedata/README.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/stage-gamedata/README.md)（[LunaKit RE `re-batch2/stage-gamedata/stage-transition.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/stage-gamedata/stage-transition.md)、[LunaKit RE `re-batch2/stage-gamedata/checkpoint.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/stage-gamedata/checkpoint.md)、[LunaKit RE `re-batch2/stage-gamedata/savedata-autosave.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/stage-gamedata/savedata-autosave.md)、[LunaKit RE `re-batch2/stage-gamedata/shine.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/stage-gamedata/shine.md)） | §29.10–§29.12 |
| actor更新・sensor・clipping | [LunaKit RE `re-batch2/actor-system/README.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/actor-system/README.md)（[LunaKit RE `re-batch2/actor-system/02_execute.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/actor-system/02_execute.md)、[LunaKit RE `re-batch2/actor-system/03_components.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/actor-system/03_components.md)） | §2.5、§30.6 |
| HackCap（作業途中） | [LunaKit RE `re-batch2/hackcap/README.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/hackcap/README.md)、[LunaKit RE `re-batch2/hackcap/hackcap_nerve_refs.txt`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/hackcap/hackcap_nerve_refs.txt) | §8.11（[未検証]） |


---

# Appendix I. 今後sourceを見直す優先順位

1. **Slope Skew / RCC**: 傾きの補間率0.15と目標の上限45°は確認済み（§11.5）。RCCでのsnap処理との関係を調べる。
2. **Jumpfire / Divefire**: Jumpfireの射影候補（§15.2）を接地frameごとに検証し、Divefireでも成立するか確認する。
3. **Mario rotation**: Angular Velocity Storageの現象は強く確認済み。state別constantとVC/current decompの一致をさらに確認する。
4. **Goldfire family**: Goldfire Detach / Double Goldfireを現行mechanicへ整理。
5. **Absolute Joystick**: current global hookのcaller impactとSpin validation legalityを再test。
6. **Gyro**: orientation matrix updateとreal Joy-Con feasibility。
7. **RNG/desync**: post-init stage-name seed系 / 複数system-tick instance / async call order / outfit / speedup差を切り分け。
8. **Upwarp**: Movement Data baselineとhigh-vY testを統一するformula。→ §21.3・§21.4に追加（2026-12-26）。他の速さ・角度でのゲーム内確認が残り。
9. **TJ Moon condition**: 月面の速度係数0.5と角度条件cos 90°を確認済み（§4.7）。速度閾値は既定値14で6.93。§4.5.1で比較したWikiには月面条件の記載がない。
10. **Walking acceleration**: 通常Run・RunAfterTurnの加速式を確認済み（§3.2・§3.11）。
11. **Waiting-state Coyote / First Grounded**: 着地時の遷移順とCB refreshは§3.8・§10.3.1で確認済み。ほかのactionも接地初frameの受付条件を照合する。
12. **Dive / water edge**: 20.0004になる計算順は§4.9で確認済み。Swimを1f経由したDive CBの速度20保持（§16.7.1、1.3.0エミュ実測）をコードで確認する。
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

1.0.0 code解析で、stage-name再seedは `StageScene` initの前半（actor生成より前）にあり、init中のactor消費が後に続くこと、Mario本体の移動はRNGを使わないこと、描画側はGlobalRandomを消費しないことを確認した（30.2.1, 30.5）。tick seed instanceの具体的な一覧は30.2.2。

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
- 監査時点ではWalking acceleration式は`[User-supplied / 要code確認]`。その後、§3.2で1.0.0の平均加速式と一致を確認。`v=7`の計算例は約`0.400062`。

## L-3. まだ「抜け」ではなく未解明として残すもの

以下は監査時点の課題。後続の確認状況は§33を参照。Roll tiltの補間率は§11.5で確定し、Jumpfireの射影は§15.2、着地時のCB refreshは§10.3.1に追記した。

- 2D `Run2D`内部のfull decomp、aerial recovery targetを保持するfield、Crouch multiplierのcurrent code位置。
- 2D Jump/Hover raw rowのcolumn semantics。
- 2D exit ICRC不可のexact reason / current reproducibility。
- Jumpfire/Divefireのexact projection/collision式。
- Roll tilt interpolation約15%/frのexact constant。
- Angular Velocity Storageのfull state-independent model。
- First Grounded Frameのaction別統一model。
- RNG async/outfit/system-tick instanceを含む完全再現model。
- Motion Throw handedness / real Joy-Con legal input / gyro orientation。
- Upwarp high-vYの式（§21.4）の、他の速さ・角度でのゲーム内確認。
- Goldfire Detach / Double Goldfireの統一定義。

**監査結論:** 今回確認したsource set内では、上記未解明事項を確定仕様へ誤昇格させる新しい矛盾は見つからなかった。ただし「全SMO code・全Discord会話に対して絶対に抜けがない」とは保証せず、未解明項目は明示的に残す。

