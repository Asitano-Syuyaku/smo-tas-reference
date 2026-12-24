# Framethrow（FT）調査メモ兼MASTER反映案（2026-12-07）

対象は SMO 1.0.0。現在の説明は [MASTER §8.12](../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#812-framethrowft) と [Cappy の索引](../index/cappy/README.md)を参照。以下は反映前の案と調査時の根拠を残したもの。

## 1. 要約

- **Wikiには定義が無い。** 略語一覧に `FT = Framethrow` の行はあるが、リンク先 `Framethrow` は未作成（redlink）。全文検索で "framethrow" "frame throw" が出るのは略語一覧の1件だけで、Grounded cap throw・Roll cancel のページにも記述が無い。
- **Discordにも明示の定義は無い。** 使われ方（「平らな地面でframethrowすれば速度を保つ」「斜面では速度の `cos(角度)` 倍しか残らない」「Jumpからは普通FTできない」「急斜面に当たったちょうどのframeに投げた」）から、**着地したframeに帽子を投げ、空中の水平速度を地上の帽子投げ（Grounded CT）へ持ち込む技**と読める。名前の "frame" は1frameしか受け付けないことから来ている可能性があるが、由来を書いた発言は見つからない [推定]。
- **ゲームコード（1.0.0、LunaKit REの逆アセンブル）で裏付けられる部分:** `exeFall`（落下中）は、着地・崖つかまり・坂すべりの判定より**先に**帽子投げを判定する。一方 `exeJump`・`exeLongJump` は「Jump stateが終わった（着地）」を先に処理し、帽子投げの判定まで進まない。これは「Fallの着地frameにはCTが着地処理に勝つ」「Jump・LJの着地frameにはCTが入らない（Discordの "u usually cant ft out of a jump"）」とそのまま対応する。exeが見る接地は前frameの衝突結果なので、FTの入力frameは**接地した移動の次のframeの1f**になる [Game code推定]。
- **コードで未確認の部分:** 地上のSpinCap（`PlayerStateSpinCap`、decompも未着手）が着地frameの速度をどう扱うか（斜面での `cos` 倍、上限、最初15fの5% decay）、急斜面でのFTでCB refreshが起きる理由は[未RE]。
- Discordで「FT」は人名（TASer）の略としても使われている（"ft's tas" など）。技のFTとして扱えるのは本文で挙げた発言だけ。

---

## 2. MASTER反映案

挿入位置案: §8.11.2の後（§9の直前）に `### 8.12 Framethrow（FT）` として置く。内容は§9（Grounded CT）と§12（RC）に強く依存するので、§9・§12.1・§3.8からこの節への参照を1行ずつ足すとよい。以下を本文としてそのまま貼れる形で書く。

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
| 遅すぎる場合 | 着地frameにCTが無ければ、Fallは同じframeで `setNerveOnGround`（Run / Wait / Squat / 先行入力Jump等、§3.8）へ移る。次のframeのCTは普通の地上CT | [Game code 1.0.0]（判定順）／効果の差は[未RE] |
| 直前のstate | **Fall（落下）からの着地**であること。Fallになるのは、足場から歩いて・走って出たとき、空中CT（RC後の空中CTを含む）が終わったとき、など | [Game code 1.0.0]（判定順） |
| Jump・LJからは不可 | Jump（Single/Double/Triple、Backflip等の各Jump）とLong Jumpは、着地でstateが終わるとそのframeに着地処理へ進み、CT判定まで行かない。押したCTは先行入力として残り、**次のframeのRun/Wait等で普通の地上CT**になる（着地で `min(合計, cap)` に切り詰められた後の速度、§3.8） | [Game code 1.0.0]（判定順）＋[Discord観測 Intral 2026-06-17]「u usually cant ft out of a jump」 |
| Cappy | CTできる状態（Cappyを持っている）であること。Double FT（下）では2投目までにCappyが戻っている必要がある | [Game code 1.0.0]（`tryActionCapSpinAttackImpl` の条件、§8.2.1） |
| 着地面 | 走れる角度の床でも、**急斜面（立てない坂）でも**成立する。Fallでは坂すべり判定よりCTが先なので、急斜面でも着地frameのCTはすべり出しより先に通る | [Game code 1.0.0]（判定順）＋[Discord観測 wyatt_theg0at / Parxio / Bela 2026-06-17] |

着地frameにJumpの先行入力とCTが両方生きている場合: Fallの着地frameではCT判定が `setNerveOnGround`（先行入力Jumpを含む）より先なので、**CTが勝つ** [Game code 1.0.0（判定順）]。

#### ゲームコード（なぜ着地frameだけCTが勝つのか）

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

- `exeFall` は着地しているかどうかに関係なく**毎frame最初にCTを判定**する。着地frameに特別な処理をしているのではなく、「CTを判定する → 成立しなければ着地処理」という順序のため、着地を処理するframeに入れたCTだけが着地処理に勝つ。新しいSpinCap stateはそのframeの最後に始まり、衝突情報はまだ「接地」のままなので、地上の帽子投げとして始まると考えられる [Game code推定]。SpinCapが地上 / 空中のどちらで始まるかを決める処理（`PlayerStateSpinCap::appear`、decomp未着手）は [未RE]。
- `exeFall` は `rs::isJustLand` も呼ぶが、逆アセンブル上その戻り値は分岐に使われていない。PlayerTriggerに渡す値は `isLandGroundRunAngle`（速度21以下なら60°、26以上なら70°までの坂を床とみなす判定。LunaKit RE `collision.md` §3）が真なら1、偽なら2。1・2の意味（`EActionTrigger` の名前）はdecompでも未命名 [未RE]。
- 1frameの順序は「入力 → exe（判定と遷移）→ updateCollider（移動と衝突）」で、exeが読む `isJustLand` は前frameの衝突結果（§3.8）。したがってFTの入力frameは「接地した移動の次のframe」になる。
- 空中CTの最中（SpinCap state中）に着地した場合: `exeSpinCap` は「再投げ可能（`isEnableReThrowCap`）でCT入力があれば再投げ」を着地処理より先に調べ、そうでなければ走れる角度の床で `setNerveOnGround` へ進む。SpinCap stateが空中で終わるとFallへ移るので、RC → 空中CT → 落下 → 着地、という流れでは通常Fallの着地frameがFTのframeになる。`isEnableReThrowCap` の条件は [未RE]。

元ソース: [LunaKit RE `exeFall.s`（CT判定が先、L7–L24・L58–L81）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/s/exe/exeFall.s#L7-L81) / [`exeJump.s`（state終了で `setNerveOnGround`、L19–L33。CT判定はL69–L71）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/s/exe/exeJump.s#L19-L71) / [`exeLongJump.s`（L5–L29）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/s/exe/exeLongJump.s#L5-L29) / [`exeSpinCap.s`（L6–L94）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/s/exe/exeSpinCap.s#L6-L94) / [LunaKit RE `states.md` §2.2（各exeの判定順）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/states.md#L67-L78) / [`layout_and_frame.md` §3（exeは前frameの衝突結果を読む）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/layout_and_frame.md#L146-L155) / [`collision.md` §3（立てる坂の角度）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/collision.md#L80-L90) / [`CapThrow.md` §1・§1.1（CT先行入力とImplの条件）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch/player-input/CapThrow.md#L20-L101)

#### 数値・速度

| 状況 | 結果 | 根拠 |
|---|---|---|
| 平らな地面でFT | 着地前の水平速度をそのまま保つ（例: 35 u/fr → 35） | [Discord観測 Xiivler 2025-06-02]（下の斜面の式から読める値） |
| 傾き θ の斜面でFT | 「これから走る方向の速度だけが残る」。35 u/fr で30°の斜面なら **35·cos30° = 30.31 u/fr** | [Discord観測 Xiivler 2025-06-02] |
| 下り斜面でFT | 上り斜面と**同じだけ悪い** | [Discord観測 Xiivler 2025-06-02] |
| 柵（斜めの面）でFTしてから平らな橋へ着地 | 速度を保てない。斜面に着地するときもFTと同じ形で速度を失う | [Discord観測 wallonice / Xiivler 2025-06-02] |
| FT後の地上CT中 | Grounded CTの規則がそのまま効く: 最初15fは**Facing方向成分に5%/fr decay**、以後 **-0.1167 u/fr²**（§9.2）。そのため速度方向から横（約90°）へ投げて保持する。FTを続けると進路はジグザグになる | [Movement Data]（§9.2）＋[Discord観測 Xiivler 2025-06-02]「zigzagging」／コードは[未RE] |
| 着地前の速度の上限の目安 | 地上のRollは約35 u/fr で（緩く）capされ、Rollから落ちて空中になると30でcapされる。空中のcrouch roll（Rollのまま空中にいる場合）はcapされない | [Discord観測 Xiivler 2024-08-26] |
| 受け付けframe | 1f（接地した移動の次のframe） | [Game code推定] |

斜面での `cos θ` 倍は、地上CTが着地時の速度を地面に沿う方向へ直すと考えると合う形だが、地上SpinCapの速度処理はRE資料に無い [未RE]。

#### 効果・用途

- **RC → 空中 → FT**: RCで得た速度を着地後も保つ。どのRCを選ぶかは「最も遠くへ行けるRC」ではなく「FT時点で速度が多く残るRC」がよい場合がある [Discord観測 Xiivler 2024-07-18]。
- **RCV → FT**: Cap Kingdom KFR（Koopa Freerunning）の開始でRCV後のFTを試したところ速度の残りが悪く、原因が斜面（柵・橋）でのFTだった。「FTはなるべく平らな地面で」 [Discord観測 Xiivler 2025-06-02]。
- **Double framethrow**: FTの後、**次のCTをできるだけ早く**投げて、地上CTの速度保持をさらに延ばす（代わりに2回ジグザグする）。Bowser's KFRでは「ほぼ速い（約2f負け、うろ覚え）」だった [Discord観測 Xiivler 2025-01-22, 2025-06-02]。2投目を早く投げるためにCappyを早く戻す案として、DT（Downthrowの後はしばらく再投げできないので不可）、UT、MCCTを早くhomingする、「MCCTを右へhoming → 次に左へMCCT」が挙がり、Xiivlerは最後の案が最善だろうとしたが速さは未検証 [Discord仮説 Intral / Xiivler 2025-06-02]。
- **急斜面（立てない坂）でのFT**: 急斜面に当たったframeにFTすると、すべり落ちずに地上CTになる。BTT（Best Theoretical Time）でBoundbowlのエリアへ入るのに使われている既知のtech [Discord観測 wyatt_theg0at / Parxio 2026-06-17]。急斜面の縁にちょうど当たったframeに投げたら、**すべらずにCB refreshが起きた**というRTAでの記憶もある（2024年頃、動画なし）[Discord観測 Bela 2026-06-17][要再検証]。
- **FTの後のJump**: 急斜面FTの後にJumpできれば（RCB・DT・TTRCBにつなげれば）速いかもしれない、という案がある。未検証 [Discord仮説 Parxio / Intral / PlacidMink 2026-06-17]。
- **Metro**: 「FTまでCappyを使わない」ルート案 [Discord観測 Parxio 2025-05-28]、「FTすればToadにほぼ即座に話しかけられる」 [Discord観測 PlacidMink 2026-07-17]。
- **FT後のRoll**: 坂やFTで余分な速度を持っているときは、Rollのタイミングの良し悪しが時間に効く（そうでなければほとんど差が無い） [Discord観測 Xiivler 2025-04-05]。

#### 関連技との関係

| 技 | 関係 |
|---|---|
| Grounded CT（§9） | FTは「開始frameが着地frameと同じGrounded CT」。redirect規則・15fの5% decayは同じと考えられる [推定]。 |
| RC（§12.1） | RC = Roll → Grounded CT、FT = Fall着地 → Grounded CT。どちらも高い速度を地上CTへ入れる入口。RC後の空中CTが終わって落下 → 着地でFT、という組み合わせが多い。 |
| RCJ（§9.3、§12.4） | FT直後のJumpがRCJと同じく元の速度方向を保つかは未検証。 |
| First Grounded Frame（§3.8） | FTは着地処理のframeそのものを使う。Fallの着地frameではCT判定が `setNerveOnGround`（先行入力Jumpを含む）より先。 |
| CB refresh（§10.3.1） | 急斜面FTでCB refreshが起きたという観測がある（上）。理由は[未RE]。 |

#### 未解明

- Wiki・Discordに明示の定義・名前の由来が無い。本節の定義は使われ方とコードの判定順からの推定 [推定]。
- 地上SpinCap（`PlayerStateSpinCap::appear` / `exeSpinGround`）が着地frameの速度をどう扱うか（斜面での `cos θ`、上限の有無、15f decay）[未RE]。
- 着地frameにCTしなかった場合（Fall → Run / Wait）に速度をどれだけ失うか。FTの得をframe・速度で比べる基準が無い [未RE]。
- `exeFall` がPlayerTriggerに入れる1 / 2（走れる角度の床か）がSpinCap側で何に使われるか、急斜面FTの後に何が起きるか [未RE]。
- Double FTの2投目を最短何frameで投げられるか（`PlayerStateSpinCap::isEnableReThrowCap` / `isEnableCancelGround` の条件）[未RE]。
- 急斜面FTでのCB refresh（Bela）の再現と理由 [要再検証][未RE]。
- FT直後のJumpの方向・速度 [未検証]。

元ソース（Discord）: smo-research（Xiivler・PlacidMink 2024-08-26、Xiivler・wallonice・Intral 2025-06-02、wyatt_theg0at・Parxio・Bela・Intral・PlacidMink 2026-06-17）／ strategy-routing（Xiivler 2024-07-18、Xiivler 2025-01-22、Parxio 2025-05-28、PlacidMink 2026-07-17）／ smo-related-help（Xiivler 2025-04-05）。

---

## 3. 索引への追加案

### 3.1 `index/cappy/README.md` の用語表（「Grounded CT / Cap Throw Redirect」の行の直後）

```markdown
| FT | Framethrow。着地したframe（接地した移動の次の1f）にCTし、空中の水平速度をGrounded CTへ持ち込む。Fallからの着地だけで成立し、Jump・LJの着地では不可。斜面では速度が `cos θ` 倍になる | `PlayerActorHakoniwa::exeFall`（CT判定が着地より先）、`PlayerStateSpinCap` | [§8.12 Framethrow（FT）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#812-framethrowft)、[§9 Grounded Cap Throw / Cap Throw Redirect](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#9-grounded-cap-throw--cap-throw-redirect) | 部分（判定順は済、速度処理は未RE） | [Wiki略語一覧](https://smo.wiki/List_of_common_abbreviations)（ページなし）、Discord、[Marioの各stateの遷移条件と数値][pp-states]、[exeFallの分岐順][pp-exefall] |
| Double framethrow | FTの直後にできるだけ早く次のCTを投げ、地上CTの速度保持を延ばす | `PlayerStateSpinCap::isEnableReThrowCap` | [§8.12 Framethrow（FT）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#812-framethrowft) | 未RE | Discord |
```

### 3.2 同READMEの「質問→参照先」表に追加

```markdown
| Framethrow（FT）とは何か・どのframeに投げるか | [§8.12 Framethrow（FT）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#812-framethrowft)、[§3.8 First Grounded Frameの特殊性](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#38-first-grounded-frameの特殊性) | [exeFallの分岐順][pp-exefall]、[Marioの各stateの遷移条件と数値][pp-states] |
| Jumpの着地でFTできないのはなぜか | [§8.12 Framethrow（FT）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#812-framethrowft)、[§3.9 先行入力・入力無効・state遷移の優先順](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#39-先行入力入力無効state遷移の優先順) | [exeJumpの分岐順][pp-exejump]、[Marioの各stateの遷移条件と数値][pp-states] |
| 斜面でFTすると速度が落ちるのはなぜか | [§8.12 Framethrow（FT）](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#812-framethrowft)、[§9.2 最初15fの5% decay](../../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#92-最初15fの5-decay) | Discord |
```

末尾の参照リンク定義に追加:

```markdown
[pp-exefall]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/s/exe/exeFall.s#L7-L81
[pp-exejump]: https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/s/exe/exeJump.s#L19-L71
```

### 3.3 その他

- ルート `README.md` のカテゴリー表、「Cappy・帽子投げ・Cap Bounce」行のキーワード列に `FT（Framethrow）`、`Double framethrow` を追加。説明列の「Grounded CT」の後に「・Framethrow」を追加。
- `index/roll-and-slope/README.md`（RC・Rollの索引）にも、RCの用語行の説明か質問表に「RC後の着地でFTして速度を保つ → [§8.12]」の1行を足すとRC側からも辿れる（任意）。
- MASTER本文の参照: §9冒頭、§12.1末尾、§3.8末尾に「着地frameのCTは §8.12（FT）」の1行。

---

## 4. 調べた根拠の一覧

### 4.1 Wiki（2026-12-07確認）

| ページ | 内容 |
|---|---|
| [List of common abbreviations（oldid 13071）](https://smo.wiki/w/index.php?title=List_of_common_abbreviations&oldid=13071) | `FT` = `Framethrow`。リンク先は `Framethrow/edit?redlink=1`（ページ未作成） |
| `https://smo.wiki/Framethrow` | 404（ページなし） |
| Special:Search "framethrow" | ヒットは略語一覧の1件のみ |
| Special:Search "frame throw" | ヒットなし |
| [Grounded cap throw（oldid 11068）](https://smo.wiki/w/index.php?title=Grounded_cap_throw&oldid=11068) | 着地frameの投げ・着地速度の保持・斜面での射影・FTについての記述なし |

一般Web検索（"framethrow" Super Mario Odyssey）でも該当ページは見つからなかった。

### 4.2 Discord（時系列。日時はUTC、channel名はexport名）

技のFTとして読めるもの:

| 日付 | channel | 発言者 | 要約 |
|---|---|---|---|
| 2024-08-26 | smo-research | Xiivler / PlacidMink / sknoll | Rollから坂を落ちると空中速度はRollをやめた時点で30にcapされる（Xiivler）、という話の直後に、XiivlerとPlacidMinkが同時に「you could framethrow」。地上Rollは約35でcap、空中のcrouch rollはcapなし（Xiivler） |
| 2024-07-18 | strategy-routing | Xiivler | 「optimal distance RC」機能の話で、RC後にframethrowするなら最後に速度が多く残る方がよいので、最遠のRCを選ぶのが正解とは限らない |
| 2025-01-22 | strategy-routing | Xiivler | 「double framethrow was almost fast in Bowser's KFR」（約2f負け、うろ覚え） |
| 2025-04-05 | smo-related-help | Xiivler | Rollのタイミングは、坂やframethrowで余分な速度を持っていなければほぼ時間に影響しない |
| 2025-05-28 | strategy-routing | Parxio | Metroのルート案で「Doesnt use cappy till frame throw」 |
| 2025-06-02 | smo-research | Xiivler | Cap KFR開始でRCVを試してframethrowの速度残りが悪かった（以前wallonice が見ていた現象）。**平らでない地面でFTすると速度を失う。走る方向の速度だけが残り、35で30°の斜面なら35cos30 = 30.31**。「平らな地面でFTせよ」 |
| 2025-06-02 | smo-research | wallonice → Xiivler | wallonice「柵でFTしてから橋に着地しても速度を保てなかった」。Xiivler「同じ現象。斜面に当たるとFTと同じように速度を失う」 |
| 2025-06-02 | smo-research | Intral → Xiivler | 下り斜面でのFTは？→「上りと同じだけ悪い」。Cap KFRの最善は退屈、ただしdouble FTが最適なら別 |
| 2025-06-02 | smo-research | Xiivler / Intral | double FT = 「できるだけ早くもう一度投げる。ジグザグする代わりに速度を長く保つ」。DTで柵に当ててCappyを戻す案 → Xiivler「DTの後はしばらく投げられない」。UT、MCCTの早いhoming、「MCCT右homing → MCCT左」が最善だろう（速さは不明） |
| 2026-06-17 | smo-research | wyatt_theg0at / Parxio | 「Ft on a unstandable slope」の動画。Parxio「既知で、BTTでboundbowlのエリアに入るのに使われている」「FTしてJumpできたら面白い」 |
| 2026-06-17 | smo-research | Bela | 2024年頃RTAで、slopevaultの最後に縁へちょうど当たったframeに投げたら、すべらずにCB refreshが起きた（動画は消失）。後でTASで再現を試すと発言 |
| 2026-06-17 | smo-research | Intral / PlacidMink | Intral「framethrow + jumpは速いかも」「u usually cant ft out of a jump」。PlacidMink「DTやTTRCBができれば」 |
| 2026-07-17 | strategy-routing | PlacidMink | Metroで「framethrowすればToadにほぼ即座に話しかけられる」 |
| 2026-08-03 | wip-showcase | sknoll / PlacidMink | ある区間の2P TASで「framethrowの角度が変」→PlacidMink「左側ではframethrowできない。RCCのRoll部分が必要」（区間名は文脈から特定できない） |

仮説が訂正された経緯: 2025-06-02に、Cap KFRでのFTの速度残りが悪い原因が「FTそのもの」ではなく「斜面でFTしたこと」だと分かった（wallonice の古い観測「柵でFTしてから橋に着地しても速度が残らない」も同じ現象とXiivlerが整理）。それ以降、FTが斜面で弱いことを否定する発言は見つからない。Double FTの速さは2025-06-02時点で未検証のまま、その後の結論は見つからない。

人名の「ft」（技ではない）: strategy-routing 2024-06-23（"FT, have you tried moon cave skip…" の引用）、tas-tool-development 2026-06-18（"ft would be able to aswell"）、wip-showcase 2026-07-13（"ft's tas"、"ft's uproot movement"、"ft's midairs"）。これらは本文に使わない。

検索方法: 5つのraw JSONの `content` を `framethrow|frame throw|frame-throw|\bFT\b|\bFTs\b`（大文字小文字無視）で検索し、ヒットの前後を読んだ。別表現（landing frame + throw、same/exact frame + throw、keep/retain speed など）も検索したが、FTを定義する発言は無かった。

### 4.3 ゲームコード（1.0.0）

| 資料 | 読んだ内容 |
|---|---|
| LunaKit RE `re-batch2/player-physics/s/exe/exeFall.s`（0d3eb30） | 先頭で `tryActionCapSpinAttackImpl(true)` → 成立なら `isLandGroundRunAngle` で PlayerTrigger 1/2 → `NrvSpinCap`。崖つかまり・ForceSlopeSlide・着地処理はその後。`isJustLand` の戻り値は未使用 |
| 同 `exeJump.s` | `updateNerveState` が真（Jump state終了）なら `setNerveOnGround` へ。CT判定（`tryActionCapSpinAttackImpl`）はその後の空中側の分岐にだけある |
| 同 `exeLongJump.s` | state終了なら DirectRolling / `setNerveOnGround`、継続中は `tryChangeNerveFromAir` |
| 同 `exeSpinCap.s` | state終了 → `setNerveOnGround`（空中ならFallへ）。継続中は `isEnableCancelGround` → `isEnableReThrowCap` → CT → SpinCap が着地処理（`isLandGroundRunAngle` → `setNerveOnGround`）より先。`PlayerStateSpinCap+120` が0のとき毎frame `PlayerCapActionHistory::clearLandLimitStandAngle` |
| `states.md` §2.2、`layout_and_frame.md` §3、`collision.md` §3、`CapThrow.md` §1 | 各exeの判定順、exeが前frameの衝突結果を読むこと、立てる坂の角度、CT先行入力10fとImplの条件 |
| OdysseyDecomp master（`f7b2ae1`）・保存済みPR | `PlayerActorHakoniwa.cpp` は空、`PlayerStateSpinCap` は未着手で、FTに関係する処理は無い。`PlayerTrigger::EActionTrigger` の1・2は未命名 |

---

## 5. `research/re-todo.md` に足すべき項目

| 項目 | MASTERの節 | 関係する関数・クラス | 現状 | Wiki | 優先度案 |
|---|---|---|---|---|---|
| FTの速度処理: 地上SpinCapが着地frameに始まったときの速度（斜面での `cos θ`、上限、15f decay）と、地上 / 空中の選び方 | §8.12, §9 | `PlayerStateSpinCap::appear`（`0x481958`）、`exeSpinGround`（`0x482088`） | 判定順（Fallは着地よりCTが先、Jump/LJは着地が先）は確認済み。速度処理は未解析。既存A項目「Grounded CTのredirectと最初15fの5% decay」と一緒に解析できる | なし（FTページ未作成） | A |
| 通常着地（Fall → Run / Wait）で失う水平速度。FTの得を数値で比べる基準 | §8.12, §3.1, §3.8 | `PlayerStateFallHakoniwa`、`PlayerStateRunHakoniwa`（appear）、`setNerveOnGround`（`0x42184c`） | 未解析 | なし | B |
| `exeFall` がPlayerTriggerに入れる `EActionTrigger` 1 / 2 の意味と、それを読む側（SpinCap等） | §8.12 | `PlayerTrigger::set`、`rs::isLandGroundRunAngle`（`0x569ac8`、接地を含むか） | 値の入れ分けだけ確認 | なし | C |
| Double FTの最短間隔: SpinCap中の再投げ・地上cancelの可能frame | §8.12 | `PlayerStateSpinCap::isEnableReThrowCap`（`0x481f98`）、`isEnableCancelGround`（`0x481ea4`） | 分岐順のみ。既存A項目（HCT）の `isEnableReThrowCap` と同じ関数 | なし | B |
| 急斜面FTでのCB refresh（Bela 2026-06-17の観測） | §8.12, §10.3.1 | `PlayerCapActionHistory::clearLandLimitStandAngle`（`0x42ddd8`、exeSpinCapで `PlayerStateSpinCap+120 == 0` のとき毎frame呼ばれる）、`clearLandLimit` | 呼び出し位置だけ確認。refresh flagとの関係は未解析（既存§3.8・§10.3.1の[未RE]と同じ根） | なし | B |
