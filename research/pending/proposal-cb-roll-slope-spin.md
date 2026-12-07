# 反映案: Cap Bounce refresh / Roll / Slope / Spin / Crouch / Quickturn Jump（OdysseyDecomp master による解決）

- 対象: MASTER（`SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md`）の §3.3、§3.5、§3.8、§3.11、§7.1、§7.3、§8.9、§10.3.1、§11.1〜§11.9、§13、§15、Appendix J-1 にある `[未RE]`・`[要再検証]`・`[Game code推定]`・理由の書かれていない `[Discord観測]` / `[Wiki]` 記述。GP・Dive・LJ・壁は別担当なので扱わない（壁の flag は §10.3.1 の CB 判定に直接関わる部分だけ触れる）。
- 照合先:
  - OdysseyDecomp master（ローカル snapshot `696db2f`。LunaKit `3e71f89` の `research/OdysseyDecomp/` と `src/Player` は同一）。関数の状態は `data/file_list.yml` で確認した。
  - 未マージPR: `research/OdysseyDecomp-prs/`（PR #1327 `PlayerStateJump` は CI 成功、PR #1415 `HackCap` は CI 失敗を含み `receiveMsg` は Wip）。
  - LunaKit RE（commit `0d3eb30`、SMO 1.0.0 の逆アセンブル）: `research/re/re-batch2/player-physics/exe_flows.md`（`PlayerActorHakoniwa` の各exeの呼び出し列）と `s/exe/*.s`・`s/movement.s`。`PlayerActorHakoniwa` は decomp master で全132関数が NotDecompiled なので、state遷移と History の呼び出し位置はこちらで確認した。`exe_flows.md`・`s/` は `0d3eb30` から現在の HEAD まで変更なし。
- 値: 通常ステージの PlayerConst は既定値がそのまま実値（`PlayerConst.byml` が無い。Appendix B-2）。月面（`PlayerConstMoon`）で上書きされるキーのうち本書に関係するのは `GravityAir` 1.5→1、`SpinJumpDownFallInitSpeed` 35→0、`SpinJumpGravity`・`TurnJumpGravity`・`SquatJumpGravity` だけ。Slope / Rolling / Squat / GroundSpin の定数は月面でも既定値。
- ラベルの方針: master で `Matching` の関数から読んだ処理は `[Game code 1.0.0]`。呼び出し元が NotDecompiled で「どの state がどの引数で呼ぶか」を名前・定数名から推したもの、NotDecompiled の小関数（`rs::isOnGroundLessAngle` など）の意味を名前から取ったものは `[Game code推定]`。PR の Wip 関数は `[Decomp PR #n / Wip] [要再検証]`。
- リンクの基点:
  - decomp master: `https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/...`
  - PR: `https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/...`
  - LunaKit RE: `https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/...`

---

## A. Cap Bounce の refresh

### 案A1: CB flag（`mIsCapJumpPossible`）を落とす・戻す条件 — 解決

**疑問**

- §3.8 末尾: 「buffered JumpでCB refreshが起きない点については、refresh flag（CapActionHistory）をどのstateで戻すかが未解析で、まだcodeで説明していない。 [未RE]」
- §10.3.1: 「各flagを戻す条件（landing・ledge・pole等）は [未RE]（puppet時の `clearLandLimit` / `reset` のみ確認）。」
- §10.3.1 の観測「buffered immediate Jumpではrefreshされない」「Slope Vaultはfirst possible frameを避ければrefresh可能」「GPからground接触直前last-frame Diveでもrefresh」の理由。

**挿入先**: §10.3.1 の「RE裏付け: 一致（別flagであること）…」の段落の直後に新しい段落として追加。§3.8 末尾の `[未RE]` の1文は、下の「§3.8 用の置き換え文」に置き換える。

**追記本文（§10.3.1）**

[Game code 1.0.0]（master `PlayerCapActionHistory`（Matching）+ LunaKit RE の `PlayerActorHakoniwa` 逆アセンブル）通常CB・GP CB・capture exitで失う「CB ability」の実体は `PlayerCapActionHistory::mIsCapJumpPossible` という1つのbool。Cappy側は `ThrowStay`（Cappyが止まって回っている状態）で踏まれたとき、このboolが false ならCBを拒否する [Decomp PR #1415 / Wip] [要再検証]。

**falseにする所（CBを使った扱いになる）**

| 契機 | 条件 |
|---|---|
| Cappyを踏んだ（`CapTrample`）= 通常CB | Cappy側が受理したら無条件 |
| GPでCappyに当たった（`CapHipDrop`）= GP CB | Cappy側が受理したら無条件 |
| Cappyに触れてjump（`CapTouchJump`） | 受理され、かつ **60°未満の床に接地していない**とき [Game code推定: `rs::isOnGroundLessAngle(StandAngleMin 60)` の意味は名前から] |
| capture解除（`EndHack` stateの最初のframe） | 無条件 |

**trueに戻す所（refresh）**

| 戻す関数 | 戻すframe | 呼ぶstate |
|---|---|---|
| `clearLandLimit`（無条件にrefresh） | stateの**最初のframe** | WallCatch（ledge grab）、PoleClimb、GrabCeil（天井）、Swim、DamageSwim、Rise、Bind、puppet終了 |
| `clearLandLimitStandAngle`（**60°未満の床に接地しているときだけ**refresh） | stateの**最初のframe** | Run、Wait、Squat（Crouch）、Damage、SandSink |
| 同上 | **接地している毎frame** | Rolling、HeadSliding（Dive）、HipDrop（GP）、SpinCap（地上CT。stateの条件付き） |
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
- **60°以上の床**: Run等に入ってもrefreshされない [Game code推定]。Run可能な角度は速度で60〜70°まで広がる（§2.7）ので、60〜70°の急坂をRunしてもCB flagは戻らない可能性がある [要再検証]。
- **wall slide**: WallAirは高さ制限だけ解除し、CB flagは戻さない。
- **slope slide**: Slope stateは何も戻さない。「Slope Vaultはfirst possible frameを避ければrefresh可能」という観測は、Slope state単体では説明できない（slideの前後に Wait / Run / Squat / Rolling のどれを経由したかで決まるはず）。 [要再検証]

補足 [Game code推定]: 同じオブジェクトの `_39`（decompのコメントは「常にtrue」）は、Cap Catch Pop（空中でCappyを受け止めたときの小さな跳ね）の最初のframeに false にされ、`clearLandLimit` / `clearLandLimitStandAngle` / `clearWallAirLimit` で true に戻る。空中のCap Catch Popは着地・wall slide等までに1回だけ、という制限の可能性がある（判定側 `PlayerJudgeCapCatchPop` は NotDecompiled）。 [未RE]

元ソース: [master PlayerCapActionHistory.cpp L20–44（`clearLandLimit` / `clearLandLimitStandAngle` / `clearWallAirLimit`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerCapActionHistory.cpp#L20-L44) / [master PlayerCapActionHistory.h L32–36（メンバー）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerCapActionHistory.h#L32-L36) / [LunaKit RE `exe_flows.md` L38–126（各exeの呼び出し列）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/exe_flows.md#L38-L126) / [LunaKit RE `s/exe/attackSensor.s` L341–346・L450–455・L529–540（CB成立時にflagをfalseにする命令）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/s/exe/attackSensor.s#L341-L540) / [LunaKit RE `s/exe/exeEndHack.s`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/s/exe/exeEndHack.s) / [PR #1415 HackCap.cpp L1427–1432（ThrowStayで踏まれたときの判定）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L1427-L1432)

**§3.8 用の置き換え文**

[Game code 1.0.0] buffered JumpでCB refreshが起きないのは、CB flagを戻す処理が Run / Wait / Squat の**最初のframe**（または接地中の Rolling / Dive / GP / 地上CT）にしか無く、着地frameに先行入力Jumpが成立すると上の順序でそれらのstateを経由せずJumpへ移るため（§10.3.1）。一方、WJ側のflagは接地しているframeならstateに関係なく毎frame戻る（§10.3.1）ので、buffered Jumpでも戻る。

**ラベル操作**

- §3.8 の「… まだcodeで説明していない。 [未RE]」→ 上の置き換え文（`[Game code 1.0.0]`）。
- §10.3.1 の「各flagを戻す条件（landing・ledge・pole等）は [未RE]」→「RE裏付け: 一致（landing・ledge・poleでrefresh、buffered Jumpでrefreshしない、GP直前Diveでrefresh）」を追加。「Slope Vault」の観測には `RE裏付け: 差異（Slope state自体はrefreshしない）[要再検証]` を付ける。

### 案A2: WJ側flag（`PlayerWallActionHistory::mIsJumpStored`）とCBの関係 — 部分解決（壁担当と重複するので最小限）

**疑問**: §10.3.1「WJ側flag: landing/ground movement/poleではresetされるが**ledgeではresetされない**。一方、trampoline/taxi/umbrella等のvery bouncy objectでresetされる。」のcode上の理由。

**挿入先**: §10.3.1、案A1の段落の後。

**追記本文**

[Game code 1.0.0] WJで失うCB abilityの実体は `PlayerWallActionHistory::mIsJumpStored`（WJで true）。Cappy側は、これが true の間は踏まれても触れられてもCBを拒否する [Decomp PR #1415 / Wip] [要再検証]。

- 戻す処理 `PlayerWallActionHistory::update` は、Marioの毎frameの更新（state処理の後）で**地面に衝突していれば無条件に** false へ戻す。stateに依存しないので、buffered Jumpの着地frameでも戻る（CB flagとの違い）。
- このほか PoleClimb・GrabCeil・Swim・DamageSwim・Bind・Hack（capture）の最初のframeと puppet開始で `reset`。**WallCatch（ledge grab）は呼ばない** → 「ledgeではresetされない」と一致。
- trampoline等のbouncy objectで戻る経路は、`PlayerActorHakoniwa` の各exeの呼び出しには見当たらない。 [未RE]

元ソース: [master PlayerWallActionHistory.cpp L7–15](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerWallActionHistory.cpp#L7-L15) / [LunaKit RE `s/movement.s` L1373–1375（毎frameの `update`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/s/movement.s#L1373-L1375) / [LunaKit RE `exe_flows.md` L38–126](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/exe_flows.md#L38-L126) / [PR #1415 HackCap.cpp L1406・L1500–1505](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1415/files/src/Player/HackCap.cpp#L1500-L1505)

**ラベル操作**: §10.3.1 のWJ側の記述に「RE裏付け: 一致（landing・pole・ledgeの扱い）」。bouncy objectの部分は `[未RE]` を付ける。

---

## B. Spin

### 案B1: Spin判定（`al::SpinInputAnalyzer`）— 解決

**疑問**: §7.1「[未RE] スティック回し判定 `al::SpinInputAnalyzer`（`PlayerInput::isSpinInput` 系）の中身はRE資料では未解析。」

**挿入先**: §7.1、「Validation後は**30f buffer**…」の段落の後（`[未RE]` の行を置き換える）。

**追記本文**

[Game code 1.0.0]（master `al::SpinInputAnalyzer::update`、Matching）Spin判定は毎frame、stickの位置を128frame分の履歴に積み、次の処理をする。

```cpp
change[now] = cross(stick[now-1], stick[now]) * 0.5;   // 原点と連続2点の三角形の符号付き面積（CCWが正）
sum = 0;
for (i = 0; i < 70 && i < usable; i++) {
    if (i >= 30 && |sum| >= 5 && dot(normalize(stick[now-i]), normalize(stick[now])) > 0.7) {
        direction = sign(sum);  timer = 30;  usable = 0;   // 成立
        break;
    }
    sum += change[now-i];
}
if (timer > 0 && --timer == 0) direction = 0;
```

- windowは「現在を含む直近 31〜70 frameのstick位置」で、**短いwindowから順に**調べ、最初に条件を満たしたもので成立する。Wikiの「31f〜70f、area ≥ 5、first/last角度差 `acos(0.7)` 以内」と一致する。
- 面積はstickの生の位置（長さ込み）で計算するので、小さい半径の回転は面積が小さい。一方、window の**最初と最後のframeのstickは正規化して比べる**ので、どちらかがneutral（長さ0）だと内積0で成立しない。
- 成立すると方向（CCW / CW）が**30 frame**保持される（Wikiの30f buffer）。class自体に「消費」する処理が無いので、Spinを開始してもbufferは減らない（Wikiの「Crouch/SJ等で中断してもbufferが残っていれば再Spin可能」と整合）[Game code推定: `PlayerInput` 側の読み出しは NotDecompiled]。
- 成立と同時に履歴の使用数が0に戻るので、**次の成立は最短でも31 frame後**。30f bufferは31 frame目の更新で切れるので、stickを回し続けても方向が0になる更新が少なくとも1回挟まる [Game code推定: 読み出しと更新の順序は未確認]。

**ラベル操作**: §7.1 の `[未RE]` 行を削除し、上を `[Game code 1.0.0]` として追加。Wikiの記述に「RE裏付け: 一致（31〜70f window、area ≥ 5、`acos(0.7)`、30f buffer）」。「Spin validationではnon-zero radiusなら対象」に「ただしwindowの最初と最後のframeはneutral不可」を差異として追記（Wikiの文と矛盾はしないが条件が1つ増える）。`isSpinInput` が左stickの生値を渡すかは `[未RE]`（`PlayerInput::update` が NotDecompiled）。

元ソース: [master SpinInputAnalyzer.cpp L15–53](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Controller/SpinInputAnalyzer.cpp#L15-L53)

### 案B2: 地上Spinの水平物理と開始条件（`PlayerStateGroundSpin`）— 解決（開始するnerveだけ未）

**疑問**: §7.1「Spin horizontal physics」（Wiki由来、RE裏付けなし）と「Spin自体はinterruptionがなければ **91f**」「Spin中Facingは毎frameVelocity Angleへsnapする」の理由。Appendix B-2 で定数（`GroundSpinMoveSpeedMax` 8、`GroundSpinBrakeRate` 0.95）の一致だけ確認済み。

**挿入先**: §7.1「Spin horizontal physics」の箇条書きの後。

**追記本文**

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
- Facingは毎frame、加速後の水平velocityの向きにする → 「Facingは毎frameVelocity Angleへsnap」と一致。姿勢のupは地面法線ではなく重力の逆（真上）へ寄せるので、坂の上でもSpin中は直立に戻る [Game code推定: `rs::slerpUpFront` は NotDecompiled]。
- 開始判定 `PlayerJudgeStartGroundSpin` は「Spin判定が成立中 かつ 接地」だけ。Wikiの「Run / Brake / Turn / Pivotへ入る最初のframeに開始」は、この判定を呼ぶ Run state（`PlayerStateRunHakoniwa2D3D`、decomp未実装）側の条件で、 [未RE]。

**ラベル操作**: §7.1 の Spin horizontal physics に「RE裏付け: 一致（5% decay、cap 8、0.5j、91f、Facing snap）」。開始タイミングは `[未RE]` のまま。

元ソース: [master PlayerStateGroundSpin.cpp L33–66](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateGroundSpin.cpp#L33-L66) / [master PlayerJudgeStartGroundSpin.cpp L11–13](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeStartGroundSpin.cpp#L11-L13) / [master PlayerConst.cpp L367–370](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L367-L370)

### 案B3: Spindrill の6fとcancel後の速度 — 解決

**疑問**: §7.3（[Wiki/Movement Data]、RE裏付けなし）「1f目 horizontal velocity 0」「最初の6fはSpin Jumpへ戻れない。この6f以内にreleaseしても6f Spindrillになる」「cancel後 downward velocity 35」。

**挿入先**: §7.3 の末尾。

**追記本文**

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
- 月面: `SpinJumpDownFallInitSpeed` が **0** なので、月面のSpindrillは初frameが **−1.5** から始まる。cancel後の35は `FallSpeedMax`（月面でも35）なので変わらない [romfs 1.3.0推定の値]。

**ラベル操作**: §7.3 に「RE裏付け: 一致（−36.5、6f、cancel後35）」。月面の差を追記。

元ソース: [PR #1327 PlayerStateJump.cpp L783–837（`updateNerveDownFall` / `exeJumpSpinGroundDownFall`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L783-L837) / [L903–950（`exeJumpSpinGround`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L903-L950) / [master PlayerConst.cpp L278・L281・L374–376](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L278-L281)

---

## C. Crouch（Squat）の残り

### 案C1: Crouch開始frameの速度処理 — 解決（差異1件）

**疑問**: §3.3「ground-parallel speedが **<=14 u/fr**なら開始時にvelocity **+20%**」「通常groundではbackward velocityを失う」の正確な条件。§13.1「Facingにperpendicularな既存velocityは維持される」「最大gainはFacingとVelocityが約90°のとき」の理由。

**挿入先**: §3.3、`[Game code 1.0.0]（PlayerStateSquat::isEnableLongJump）…` の段落の前。

**追記本文**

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

**ラベル操作**: §3.3 に「RE裏付け: 一致（≤14で+20%、後ろ向き成分を失う）」。「差異: iceでは後ろ向き成分を失わない」を追記。§13.1 に「RE裏付け: 一致（Crouch開始で後ろ向き成分だけ消え、横成分は残る）」。

元ソース: [master PlayerStateSquat.cpp L98–135](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateSquat.cpp#L98-L135)

### 案C2: Crouch Slideの減衰・横加速・重力 — 部分解決（定数と呼び方まで）

**疑問**: §3.3 Crouch Slide / Ice の各数値（forward 5%、sideways 7%、横加速0.25、横cap=前の半分、gravity 1.5、into-ground 3、ice 1.5% / 2.5% / 0.1）の根拠。「coyote time中はforward decayなし」「non-neutralならhard cap / iceではsoft cap」の理由。

**挿入先**: §3.3 の Ice の箇条書きの後、既存の「RE裏付け: 一致（定数）」の段落を置き換える。

**追記本文**

[Game code 1.0.0]（master `PlayerStateSquat::exeBrake`、Matching）Crouch Slide（`Brake`）は毎frame `rs::moveInertiaSlide`（iceは `moveInertiaSlideOnSkate`）に次の値を渡す。

| 引数 | 通常 | ice |
|---|---:|---:|
| 前方向の減衰率 | `SquatBrakeRate` 0.95 | `SquatBrakeRateOnSkate` 0.985 |
| 横加速 | `SquatBrakeSideAccel` 0.25 | `SquatBrakeSideAccelOnSkate` 0.1 |
| 横の減衰率 | `SquatBrakeSideRate` 0.93 | `SquatBrakeSideRateOnSkate` 0.975 |
| 横の上限（前に対する比） | `SquatBrakeSideMaxSpeedRate` 0.5 | 同じ |
| 重力（接地 / 空中） | `Gravity` 3 / `GravityAir` 1.5 | 同じ |

戻り値の速さが **3.5以下**（`<=`）になったframeに水平velocityを0にしてCrouch Waitへ移る。姿勢のupは地面法線へ毎frame15%寄る（`SlerpQuatRate` 0.15、最大45°）。

Wikiの数値はすべてこの表と一致する。月面は `GravityAir` が1なので、空中のCrouch Slide（crouch coyote）の重力は1になる [Game code推定: 引数の役割は名前から]。coyote中に前方向の減衰が止まる理由と、hard cap / soft cap の違いは `rs::moveInertiaSlide`（NotDecompiled）の中にあり [未RE]。

**ラベル操作**: 既存の「RE裏付け: 一致（定数）」を上に置き換え（元ソースはmasterへ）。「coyote time中はforward decayなし」「hard cap / soft cap」に `[未RE]`。

元ソース: [master PlayerStateSquat.cpp L137–167](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateSquat.cpp#L137-L167) / [master PlayerConst.cpp L377–386](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L377-L386)

### 案C3: Uncrouch（`StandUp`）とCrouch Walkからの解除 — 部分解決

**疑問**: §3.3 Uncrouch「horizontal velocityを即0」「neutralなら14f、direction stickありなら1f後にwalkingへ移れる」の理由。

**挿入先**: §3.3 Uncrouch の箇条書きの後。

**追記本文**

[Game code 1.0.0]（master `PlayerStateSquat::exeStandUp` / `exeBrake` / `exeWalk`、Matching）

- Crouch buttonを離すと（`StartSquat` 判定が不成立 かつ 立てる）`StandUp` へ移り、その最初のframeに水平velocityを0にする。
- `StandUp` は **Run開始の判定（stick入力）が成立したframe** か **`SquatEnd` animationの終わり** で終わる。stickありで1f、neutralで14fになるのはこのため。14fはanimationの長さでcodeの定数ではない [Game code推定]。
- `StandUp` 中に立てなくなった（天井など）ら Crouch Slide に戻る。
- Crouch Walk中に離した場合、decompが「BUG: missing return」と注記しているとおり処理が続き、**stickがneutralならCrouch Waitへ上書きされ**、次のframeに改めて `StandUp` へ移る。neutralでCrouch Walkから立つと1frame遅れる。

**ラベル操作**: §3.3 Uncrouch に「RE裏付け: 一致（即0、stickで1f）」。14fには `[Game code推定]`（animation長）。

元ソース: [master PlayerStateSquat.cpp L190–258](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateSquat.cpp#L190-L258)

### 案C4: Crouch開始が1f後で、Rollまで最低1fのCrouch減衰を受ける理由 — 解決

**疑問**: §3.3「CrouchはZL/ZRを押した**1f後**に開始」、§13.1「ただしRollまでに最低1f Crouch decayを受ける」の理由。

**挿入先**: §3.3 の最初の箇条書きの後、§13.1 の該当文の後（参照だけ）。

**追記本文**

[Game code 1.0.0]（LunaKit RE の exe呼び出し列 + master `PlayerStateSquat`）Run / Wait のexeは、まず自分のstate処理（移動）を実行し、その後に「Crouch button hold → Squat」を判定して次のstateを決める。Squatの処理（案C1・C2）が始まるのは次のframeから。Squatのexeも、Crouch Slideの処理（その frame の減衰）を先に実行してから「Roll開始（Y/X または振り）」を判定するので、RollはSquat stateに入ったframeの終わりが最速で、それまでに必ず1回Crouchの開始処理と減衰を受ける。

**ラベル操作**: §3.3 の「1f後」と §13.1 の「最低1f Crouch decay」に「RE裏付け: 一致」。

元ソース: [LunaKit RE `exe_flows.md` L98–116（exeRun / exeSquat）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/exe_flows.md#L98-L116)

### 案C5: Running Coyote / Crouch Coyoteの猶予frame — 部分解決

**疑問**: §3.5「VCでの既知modelでは **Running最大5f + Crouch 1〜4f** … 実質最大約9f」「action開始frameの数え方が異なる」、§3.4「代表的に **6f** のcoyote」のcode上の数え方。

**挿入先**: §3.5 の末尾（§3.4 からは参照）。

**追記本文**

[Game code 1.0.0]（master `PlayerJudgeSpeedCheckFall`、Matching + LunaKit RE の exe呼び出し列）地上stateから落下へ移る判定は次のcounterだけで決まる。

```cpp
update: if (走れる角度の地面に衝突していない) counter = min(counter + 1, 5); else counter = 0;
judge : counter > 4 && 水面走りでない;      // 5frame連続で地面なし → Fall
```

- Run / Wait / Squat はそれぞれ**stateの最初のframeでこのcounterを0に戻し**、毎frame state処理（移動）の後にこの判定をする。
- したがって地面を離れてから、そのstateのままでいられるのは4 frame、5 frame目はそのstateの移動処理を実行した後にFallへ移る（5 frame分はそのstateの物理）。
- RunからSquatへ移るとcounterが0に戻るので、Squatでさらに最大5 frame（うち最後のframeでFallへ）延ばせる。ただしRunの5 frame目はFall判定がSquat判定より先なので、Squatへ移るにはRunの4 frame目までにCrouchを入れる必要がある。合計はRun 4 + Squat 5 = 9 frame前後で、Discord/VCの「実質最大約9f」と一致する。数え方（地面を離れたframeを1とするか）による±1は [要再検証]。
- 「走れる角度」は速度で60〜70°（§2.7）。それより急な面の上は地面なしとして数える。

**ラベル操作**: §3.5 に `[Game code 1.0.0]` として追加、「RE裏付け: 一致（約9f）」。§3.4 の「代表的に6f」は「code上は state内4 frame + 5 frame目に移動後Fall」と併記して `[要再検証]`（数え方の差）。§3.4 の −7 u/fr 定速は Run の中身（NotDecompiled）なので `[未RE]` のまま。

元ソース: [master PlayerJudgeSpeedCheckFall.cpp L19–30](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeSpeedCheckFall.cpp#L19-L30) / [LunaKit RE `exe_flows.md` L98–121（exeRun / exeSquat / exeWait の最初のframeの `resetJudge(SpeedCheckFall)`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/exe_flows.md#L98-L121)

---

## D. Roll / Slope

前提: `PlayerStateRolling` は master で全関数 NotDecompiled、未マージPRにも無い。LunaKit RE も `PlayerActorHakoniwa` 側のexeと、`PlayerStateRolling` の各関数が読む定数名の一覧（`state_const_usage.tsv`）だけ。一方、坂の上の移動を計算する `PlayerActionSlopeSlideControl::update` は master で Matching で、引数に `isRolling` があり、引数名が `SlopeRolling*` 定数と1対1で対応する。以下の D1〜D3 は「Rolling がこの関数を `SlopeRolling*` 定数で呼ぶ」という前提での推定で、関数の中身は確定。

### 案D1: 坂の上の加速・減速の式（Roll） — 解決（Rolling側の引数は推定）

**疑問**

- §11.2「downhillでは現行Wiki上、加速度は **`0.02 * slopeAngle` u/fr²**、上限 **0.6 u/fr²**。ただしvery shallow slopeは挙動が異なる可能性が明記されている」「uphillのexact deceleration式は現行Wikiでもunknown。joystickをslope方向へholdするとspeedをより保持できる」「坂の加速式は [未RE]（`PlayerStateRolling` は未解析）」
- §15「[未RE] 本章（slope上の速度・Jumpfire / Divefire）の処理はRE資料では未解析」
- Appendix J-1「Sloped uphill rolling: `a(x) = c * 0.998^x` と旧sheetに記載（notation自体や意味は再検証が必要）」「Uphill/Downhill with joystick等はUnknown」

**挿入先**: §11.2 の「RE裏付け: 一致（定数）…」の段落の後に新しい小節「11.2.1 坂の上のRollの式」として追加。§15.1 から参照。

**追記本文**

[Game code 1.0.0]（master `PlayerActionSlopeSlideControl::update`、Matching）+ [Game code推定]（Rollingが渡す引数。`PlayerStateRolling` は NotDecompiled）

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
- **very shallow slope**: 面が「slide終了」扱い（`rs::isOnGroundSlopeSlideEnd`。`SlopeSlideAngleEnd` 10°と推定）のときは坂の加速を一切せず、平地の式（案D2）になる。旧sheetの「Flat rolling 0.998^x は0〜10°へ適用」と一致する [Game code推定: 角度の閾値は関数名と定数名から]。
- 全体の上限は35（坂でも35を超えない）。ただし「35を超えない範囲で足す」（`al::addVectorLimit`、NotDecompiled）が、もともと35を超えている速度をどう扱うかは [未RE]。
- iceでは `SlopeRollingAccelOnSkate` 0.9 / `SlopeRollingSideAccelOnSkate` 0.6 / `SlopeRollingBrakeOnSkate` 0.999 が別にあるが、どの引数に入るかは Rolling 側なので [未RE]。

**TASで効く点:** 上り坂のRollではstickを上り方向へ倒し続けると、坂による減速が最大で半分になる。坂を横切るRollは、横切る成分が毎frame1.5%失われる。

**ラベル操作**: §11.2 の「坂の加速式は [未RE]」→「RE裏付け: 一致（`0.02θ`、上限0.6、stickで保持）[Game code推定: Rollingの引数]」。「uphillのexact deceleration式は現行Wikiでもunknown」の後に上の式を追加（Wikiの記述は残す）。J-1 の uphill / joystick の Unknown に「→ §11.2.1」の参照を追加。§15 冒頭の `[未RE]` は「坂の上のRoll / slope slideの速度は §11.2.1・§15.0 で確認済み。Jumpfire / Divefire は [未RE]」へ書き換える。

元ソース: [master PlayerActionSlopeSlideControl.cpp L49–132](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerActionSlopeSlideControl.cpp#L49-L132) / [master PlayerConst.cpp L147–189](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L147-L189) / [LunaKit RE `state_const_usage.tsv`（`PlayerStateRolling` が読む定数）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/state_const_usage.tsv)

### 案D2: 平地のRoll steering・Facing追従・押し付け — 解決（Rolling側の引数は推定）

**疑問**: §11.9「Roll steering: sideways velocity additionは **`0.4 * stickRadius * sin(velocityAngle - stickAngle)` u/fr**。iceでは最大0.6。Velocity Angle変化へFacingが追従し、最大約 **5°/fr**」「backward stickをholdしてもRoll自体のslowdownは発生しない」「into-ground velocityは7ではなく3」（RE裏付けなし）。

**挿入先**: §11.9 の箇条書きの後。

**追記本文**

[Game code 1.0.0]（master `PlayerActionSlopeSlideControl::update` の「slide終了」扱いの面の分岐と向きの処理）+ [Game code推定]（Rollingの引数）

```cpp
// 平地（約10°未満）
vPlane *= 0.998;                                        // SlopeRollingBrake（iceは0.999と推定）
side    = cross(面の法線, normalize(vPlane));             // velocityに垂直な横方向
vPlane += side * dot(side, stick) * 0.4;                // = 0.4 · r · sin(角度差)。35を超えない範囲で
v = limitLength(vPlane, 35);  velocity = v - 法線 * 7;
// 向き（坂でも同じ）
Facing を水平velocityの向きへ、1frameに最大 5° 回す;   // SlopeTurnDegree
姿勢のupを面の法線へ SlerpQuatRate 0.15 で寄せる（最大45°）;
```

- steeringは「velocityに垂直な成分」だけを足すので、stickを後ろへ倒しても減速しない（Wikiと一致）。stick長 `r` と角度差の sin に比例し、係数0.4（iceは `SlopeRollingSideAccelOnSkate` 0.6 と推定）。
- Facingの追従は最大 **5°/fr**（`SlopeTurnDegree`）。
- 接地中は毎frame法線方向へ **7**（`GravityMove`）押し付ける。Roll stand-upが3なのは、stand-upが `Gravity` 3 を使うため（`exeStandUp` が読む定数）。

**ラベル操作**: §11.9 に「RE裏付け: 一致（0.4·r·sin、後ろstickで減速なし、5°/fr、7と3）[Game code推定: Rollingの引数]」。

元ソース: [master PlayerActionSlopeSlideControl.cpp L56–83・L116–160](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerActionSlopeSlideControl.cpp#L56-L160) / [master PlayerConst.cpp L6–12・L62・L156](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L6-L62)

### 案D3: Roll tilt interpolation の15% — 解決（推定）

**疑問**: §11.5「観測modelでは、**毎frame surfaceとの差の約15%だけ近づく**。30° slopeなら1f目のtiltは約4.5°。」「[未RE] tilt補間の定数はRE資料では未解析。」

**挿入先**: §11.5 の `[未RE]` 行を置き換える。

**追記本文**

[Game code推定] 坂の移動処理（`PlayerActionSlopeSlideControl::update`、Matching）は毎frameの最後に `rs::slerpUpFront(上方向, Facing, SlerpQuatRate, HillPoseDegreeMax)` を呼び、姿勢のupを**接地中は面の法線、空中は重力の逆（真上）**へ寄せる。`SlerpQuatRate` は **0.15**（既定値）で、観測の「毎frame約15%」「30°で1f目4.5°」と一致する。`HillPoseDegreeMax` 45 は傾きの上限と推定され、45°より急な面でもMarioの傾きは45°で止まる可能性がある。空中では真上へ毎frame15%ずつ戻る。`rs::slerpUpFront` の中身（線形の15%か球面補間か）は NotDecompiled で [未RE]。

**ラベル操作**: `[未RE]` → `[Game code推定]` + 「RE裏付け: 一致（15% = `SlerpQuatRate` 0.15）」。

元ソース: [master PlayerActionSlopeSlideControl.cpp L134–160](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerActionSlopeSlideControl.cpp#L134-L160) / [master PlayerConst.cpp L10–12](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L10-L12)

### 案D4: Roll 1f目・Roll開始時の速度処理・QT Roll — 未解決（手掛かりだけ）

**疑問**: §11.1「Roll 1f目の処理は [未RE]」、§11.4「[未RE] Roll 1f目の処理（`PlayerStateRolling`）」、§13「[未RE] 本章のQT Roll（Rolling開始時の向き・速度処理）」、§11.7 Sand Effect、§11.8 Goldfire。

**挿入先**: §11.4 の `[未RE]` 行の後に1段落。

**追記本文**

[未RE] Rollの開始処理（`PlayerStateRolling::appear` / `exeStart` / `exeBoostStart`）は decomp master・未マージPRとも NotDecompiled。読む定数だけ分かっている: `appear` は `SlopeRollingSpeedStart` 20・`StandAngleMin` 60・`SlopeRollingFrameMin`・`SlopeRollingReStartCharge`、`exeBoostStart` は `StandAngleMin`・`SlopeRollingFrameMinBoost`。

[Game code推定] 手掛かり: 坂の移動処理は、地面を離れたframeに「前の面に沿ったvelocity」を、大きさを保ったまま重力基準へ組み替え（`al::alongVectorNormalH`、NotDecompiled）、前の面の法線方向の成分を真上方向へ移す。Xiivlerの観測「frame1は斜面方向38.735、frame2で同じ大きさのまま水平化し、そこから10.5 vertical」は、この組み替えと `SlopeRollingStartJumpPower` 12 − 重力1.5 の形と整合するが、Rolling側の呼び出しを確認していない。

**ラベル操作**: `[未RE]` のまま。上の推定を `[Game code推定]` で追記してよい（任意）。

元ソース: [master PlayerActionSlopeSlideControl.cpp L122–132](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerActionSlopeSlideControl.cpp#L122-L132) / [LunaKit RE `state_const_usage.tsv`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/state_const_usage.tsv)

### 案D5: Roll開始の入力条件と強制Roll床 — 解決（Roll開始の入力）

**疑問**: §11.x にRoll開始の入力条件のcode裏付けがない（Rolling / Roll cancelページの「X/Yを押す」程度）。§11.7（急slope・Sand Effect）で使う強制Roll床の扱い。

**挿入先**: §11.1 の箇条書きの前に1段落。

**追記本文**

[Game code 1.0.0]（master `PlayerJudgeStartRolling` / `PlayerInput::isTriggerRolling`、Matching）Rollの開始は次をすべて満たすframe。

- 物を持っていない、2Dでない、地面に衝突している、強制slide床（force slide code）の上ではない。
- **Crouch button（ZL/ZR）をhold**している。ただし**強制Roll床（force rolling code）の上ではholdが要らない**。
- その frame に **Y/X の押し下げ**、または**振り**がある。

GP着地からのRoll（`judgeCancelHipDrop`）も入力の条件は同じ。振りだけを見る別の判定（`isTriggerRestartSwing`）もあり、Crouch holdを要求しないが、Rolling中の再加速でどちらが使われるかは [未RE]。

[Game code 1.0.0]（LunaKit RE、`PlayerActorHakoniwa` の無名関数）強制Roll床に着地・接触して Rolling へ移るときは、面の下り方向が計算できれば、Marioの姿勢を「front = 下り方向、up = 面の法線」に**その場で置き換えて**からRollを始める（Facingが真下りへsnapする）。

**ラベル操作**: §11.1 に追加（`[Game code 1.0.0]`）。

元ソース: [master PlayerJudgeStartRolling.cpp L17–35](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeStartRolling.cpp#L17-L35) / [master PlayerInput.cpp L108–142](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerInput.cpp#L108-L142) / [LunaKit RE `exe_flows.md` L179–180（強制Roll開始の無名関数）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/exe_flows.md#L179-L180)

### 案D6: Roll stand-upまでのframeと `SlopeRollingFrameMin` — 部分解決（推定）

**疑問**: §11.9「stand-up開始可能まで: GP/SP Roll **33f**、Crouch Roll **47f**、Roll Boost **46f**」「flatでforward speed <17ならRollからCrouchへ戻る」の理由。

**挿入先**: §11.9 の箇条書きの後。

**追記本文**

[Game code推定] Rollingが読む定数のうち、最低継続frameは `SlopeRollingFrameMin` **45**（Crouch Roll・Rolling中の判定・stand-up判定で読む）と `SlopeRollingFrameMinBoost` **30**（GP Rollの開始 `exeBoostStart` で読む）。Wikiの 47f / 46f と 45、33f と 30 の差（1〜3f）が開始の数え方か別の待ちかは [未RE]。Crouchへ戻る閾値17は `SlopeRollingSpeedEnd`（`isStartRollingBrake` で読む）。ほかに `SlopeRollingUnRollFrame` 5、`SlopeRollingEndBrake` 0.95、`SlopeRollingEndBrakeEndSpeed` 10、`SlopeRollingStartSlideSpeed` 1 があるが用途は [未RE]。

**ラベル操作**: §11.9 に `[Game code推定]` で追加。

元ソース: [master PlayerConst.cpp L163–189](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L163-L189) / [LunaKit RE `state_const_usage.tsv`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/state_const_usage.tsv)

### 案D7: slope slide（`PlayerStateSlope`）の数値 — 解決（新しい節）

**疑問**: MASTER には `Slope` = slope slide（§2の state表）と、Vault・Vaultfire（§15.3）の名前があるが、slope slideそのものの開始条件・速度・終了条件の節が無い。

**挿入先**: §15.1 の前に新しい小節「15.0 slope slide（`Slope` state）」。

**追記本文**

[Game code 1.0.0]（master `PlayerStateSlope` / `PlayerJudgeSlopeSlide` / `PlayerJudgeForceSlopeSlide` / `PlayerActionSlopeSlideControl`、すべてMatching）

**開始**

- 強制slide床（force slide code）: 入力に関係なく、着地（`setNerveOnGround`）や Wait / Run / Squat / Rolling / Dive / 空中の各stateから入る（captureを除く）。
- 強制でない坂: 「接地中に **Crouch button（ZL/ZR）をhold** し、足元が『slide開始』扱いの坂（`rs::isOnGroundSlopeSlideStart`。`SlopeSlideAngleStart` **26°** と推定 [Game code推定]）」という判定 `PlayerJudgeSlopeSlide` はあるが、LunaKit RE の `PlayerActorHakoniwa` の各exeはこの判定を直接読んでいない（Wait / Run / Squat からSlopeへ移る経路は強制slide床の判定だけ）。どのstateがこれを使うかは [未RE]。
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

- 「slide終了」扱いの面（`SlopeSlideAngleEnd` **10°** 未満と推定）の上で、state開始から **30 frame**（`SlopeForceFrame`）以上たち、かつ水平の速さが **3以下**（`SlopeSlideSpeedEnd`）。
- または、30 frame以上空中にいた後に「slide終了」扱いの面へ着地したframe。
- slide中にJumpすると Vault（§3.11、Jump stateの種別）。slide中のRoll開始（案D5）も可能。

slope slide stateはCB flagを戻さない（案A1）。

**ラベル操作**: 新しい節として `[Game code 1.0.0]` で追加。角度26° / 10° は `[Game code推定]`（判定関数は NotDecompiled、定数名から）。カテゴリーREADME（slope系の用語辞書）と、ルートREADMEのキーワードに「slope slide」を追加する。

元ソース: [master PlayerStateSlope.cpp L29–58（開始）・L79–143（毎frame・終了）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateSlope.cpp#L29-L143) / [master PlayerJudgeSlopeSlide.cpp L18–23](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerJudgeSlopeSlide.cpp#L18-L23) / [master PlayerActionSlopeSlideControl.cpp L84–121](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerActionSlopeSlideControl.cpp#L84-L121) / [master PlayerConst.cpp L147–162](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L147-L162) / [LunaKit RE `exe_flows.md` L107–121（Slope / Wait の判定順）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/exe_flows.md#L107-L121)

### 案D8: Jumpfire / Divefire — 未解決

**疑問**: §15.2「Placidの説明では『vertical speedがslopeによってhorizontal speedへ変換される』」「slopeへのorthogonal projection」、§15.7「『buffer jump + jumpfire』『perfect jumpfire』の完全条件も未整理」。

**挿入先**: §15.2 の末尾に1行。

**追記本文**

[未RE] Jumpfireの変換は、着地したframeのRun / Wait（`PlayerStateRunHakoniwa`、`PlayerActionGroundMoveControl::updateNormalAndSnap`）と、面の間でvelocityを組み替える `al::alongVectorNormalH` の中にあると考えられるが、どれも decomp master で NotDecompiled。Divefire（Dive着地）は Dive 担当の範囲。なお §3.8 のとおり着地frameに先行入力Jumpが成立すると Run / Wait を経由しないので、「buffer jump + jumpfire」は通常の着地と別の経路になる [Game code推定]。

**ラベル操作**: `[未RE]` のまま。re-todo に行を追加（下記）。

### 案D9: §11.6 Roll再加速 — 変更なし

`PlayerStateRolling::restartRolling` / `exeRolling` は NotDecompiled のまま。§11.6 の `[Game code推定]`（閾値0の振りは常にcharged）と `[未RE]` は維持。

---

## E. Quickturn Jump（Sideflipの受付）

### 案E1: Sideflipになる猶予（`PlayerCounterQuickTurnJump`）— 部分解決

**疑問**: §3.11「Sideflipになる切り返しの角度・速度条件はコード解析資料に無く未解明。 [未RE]」「Sideflipになる**最低速度、Turn中の受付frame範囲、"apparently"部分の条件は未RE・Wiki記載なし**」。Wikiの「brakeの途中で一度後ろを入れていれば、Jump時点で後ろを入れていなくてもSideflipになる『らしい（apparently）』」。

**挿入先**: §3.11、Wiki Braking / Sideflip の箇条書きの後。

**追記本文**

[Game code 1.0.0]（master `PlayerCounterQuickTurnJump`、Matching）Sideflipの受付には専用のcounterがある。

```cpp
update(): if (QuickTurn trigger が立った) counter = QuickTurnJumpFrame;   // 20
          else counter = max(counter - 1, 0);
isEnableTurnJump(): QuickTurn trigger が立っている || counter > 0;
```

- このcounterは毎frame、state処理の後に更新され、Run state（`PlayerStateRunHakoniwa2D3D`、引数にこのcounterを受け取る）がSideflip（turn jump）を試すときに読む。
- QuickTurn triggerが立ったframeから **20 frame** の間（triggerのframeを含めて約21 frame）はSideflip可能。Jumpの時点でstickが後ろに入っていなくてもよい。これがWikiの「brakeの途中で一度後ろを入れていればJump時点で後ろでなくてもSideflip」の正体と考えられる [Game code推定]。
- QuickTurn triggerを立てる処理（何度以上の切り返し・最低速度）と、Run側の `tryTurnJump` は decomp未実装で [未RE]。

**ラベル操作**: §3.11 の「Turn中の受付frame範囲 … 未RE」→「受付は QuickTurn trigger から20 frame（`QuickTurnJumpFrame`）[Game code 1.0.0]。triggerの条件と最低速度は [未RE]」。Wikiの "apparently" に「RE裏付け: 一致（20 frameの猶予）[Game code推定]」。

元ソース: [master PlayerCounterQuickTurnJump.cpp L12–21](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerCounterQuickTurnJump.cpp#L12-L21) / [master PlayerConst.cpp L80](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerConst.cpp#L80) / [LunaKit RE `s/movement.s` L1267–1268（毎frameの更新）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/s/movement.s#L1267-L1268)

### 案E2: 地上のQuickturn — 未解決

§6.3「地上（Run中）のQuickturn相当が同じ値かは [未RE]」と「significant skew中にはQuickturnが使えない例があり、exact criterionは未整理」は、Run state（`PlayerStateRunHakoniwa`・`PlayerActionPivotTurnControl`）が NotDecompiled のため変更なし。

---

## F. 関連: CRJの猶予（`PlayerCounterAfterCapCatch`）— 解決

**疑問**: §4.3「CRJになる猶予は catch後 `EnableActionFrameCapCatch`（既定10f）と推定 [Game code推定]」、§8.9「catch後の有効frameは `EnableActionFrameCapCatch` 既定 **10f** と推定 [Game code推定]」。

**挿入先**: §8.9 の該当文の直後（§4.3 は参照だけ）。

**追記本文**

[Game code 1.0.0]（master `PlayerCounterAfterCapCatch`、Matching）cap catch後のcounterは毎frame（state処理の後）+1され、catchのtriggerが立ったframeに0へ戻る。「catch直後」は「今frameにcatch trigger が立っている、または counter ≤ `EnableActionFrameCapCatch`（10）」。catchしたframeの更新で0、以後1, 2, … 10 まで有効なので、**catchしたframeとその後10 frame**の間にJumpを始めればCRJになる [Game code推定: CRJ判定（`PlayerJudgeCapCatch`、decomp未実装）がこの関数を呼ぶことは LunaKit RE の関数表による]。

**ラベル操作**: §8.9 と §4.3 の `[Game code推定]` を `[Game code 1.0.0]` へ（判定側の呼び出しだけ推定を残す）。

元ソース: [master PlayerCounterAfterCapCatch.cpp L10–23](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerCounterAfterCapCatch.cpp#L10-L23) / [LunaKit RE `s/movement.s` L1232–1233（毎frameの `PlayerCapActionHistory::update`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/s/movement.s#L1232-L1233)

---

## 一覧表

| 案 | MASTERの節 | 疑問 | 結果 | 根拠の確度 |
|---|---|---|---|---|
| A1 | §3.8, §10.3.1 | CB flagを戻す条件、buffered JumpでrefreshしないCode理由、GP直前Dive | 解決 | master Matching + LunaKit RE（Slope Vaultの観測は説明できず要再検証） |
| A2 | §10.3.1 | WJ flagがledgeで戻らない、CBを止める仕組み | 部分解決 | master Matching + RE + PR #1415 Wip（bouncy objectは未RE） |
| B1 | §7.1 | `SpinInputAnalyzer` の中身 | 解決 | master Matching |
| B2 | §7.1 | 地上Spinの物理・91f・Facing snap | 解決（開始nerveは未RE） | master Matching |
| B3 | §7.3 | Spindrill 1f目・6f・cancel後35 | 解決 | PR #1327 Matching |
| C1 | §3.3, §13.1 | Crouch開始の+20%と後ろ向き成分 | 解決（ice差異） | master Matching |
| C2 | §3.3 | Crouch Slideの減衰・横加速・重力 | 部分解決（`moveInertiaSlide` は未RE） | master Matching |
| C3 | §3.3 | Uncrouchの即0、1f / 14f | 部分解決（14fはanimation長） | master Matching |
| C4 | §3.3, §13.1 | Crouchが1f後、Rollまで最低1f減衰 | 解決 | RE + master Matching |
| C5 | §3.4, §3.5 | coyoteのframe数、Run + Crouchで約9f | 部分解決（±1fの数え方は要再検証） | master Matching + RE |
| D1 | §11.2, §15, J-1 | 坂の加速・上りの減速・stick・very shallow slope | 解決（Rollingの引数は推定） | master Matching + 推定 |
| D2 | §11.9 | steering式、5°/fr、7と3 | 解決（同上） | master Matching + 推定 |
| D3 | §11.5 | tilt 15% | 解決（推定） | master Matching + 推定 |
| D4 | §11.1, §11.4, §13, §11.7, §11.8 | Roll 1f目・QT Rollの開始処理・Sand Effect・Goldfire | 未解決 | `PlayerStateRolling` NotDecompiled |
| D5 | §11.1, §11.7 | Roll開始の入力、強制Roll床 | 解決 | master Matching + RE |
| D6 | §11.9 | stand-upまでのframe、17 | 部分解決（推定） | 定数名のみ |
| D7 | §15（新節） | slope slideの開始・速度・終了 | 解決 | master Matching（角度は推定） |
| D8 | §15.2, §15.7 | Jumpfire / Divefire | 未解決 | Run / GroundMoveControl NotDecompiled |
| D9 | §11.6 | Roll再加速 | 未解決（変更なし） | NotDecompiled |
| E1 | §3.11 | Sideflipの受付frame、"apparently" | 部分解決 | master Matching + 推定（trigger条件は未RE） |
| E2 | §6.3 | 地上Quickturn | 未解決 | NotDecompiled |
| F | §4.3, §8.9 | CRJの猶予10f | 解決 | master Matching（判定側の呼び出しはRE関数表） |

### 集計

上表の22件の内訳。

| 区分 | 件数 | 案 |
|---|---:|---|
| 解決（確定） | 9 | A1、B1、B2、B3、C1、C4、D5、D7、F |
| 解決（関数の中身は確定、Rollingが渡す引数・意味づけは推定） | 3 | D1、D2、D3 |
| 部分解決 | 6 | A2、C2、C3、C5、D6、E1 |
| 未解決 | 4 | D4、D8、D9、E2 |

解決は合計12件（うち推定込み3件）。D7 の強制でない slope slide の開始経路は未RE。

---

## `research/re-todo.md` の行の更新案

**優先度A「Roll（1f目、tilt補間、坂の加速、再加速カウンタ）」**

| 項目 | MASTERの節 | 関係する関数・クラス | 現状 | Wiki |
|---|---|---|---|---|
| Roll（1f目、開始時の速度処理、再加速カウンタ、stand-upまでのframe） | §11.1, §11.4, §11.6, §11.9, §13 | `PlayerStateRolling`（appear / exeStart / exeBoostStart / restartRolling） | 坂の加速・上りの減速・steering・Facing追従・tilt係数は `PlayerActionSlopeSlideControl::update`（master Matching）で式まで判明（§11.2.1、Rollingの引数は推定）。`PlayerStateRolling` は master・PRとも NotDecompiled | 一部の観測値のみ |

**優先度B「CB refresh flagを戻す条件（first grounded frameでrefreshしない理由）」** → 行を削除し、残りを次の行にする。

| 項目 | MASTERの節 | 関係する関数・クラス | 現状 | Wiki |
|---|---|---|---|---|
| CB flagの残り（Slope Vaultの観測、bouncy objectでのWJ flag reset、`isOverLimitHeight` を読む側、Cap Catch Pop の1回制限） | §10.3.1 | `HackCap::recordCapJump`、`PlayerJudgeCapCatchPop`、bouncy object側 | refresh条件・buffered Jump・ledge / pole は master `PlayerCapActionHistory` + LunaKit RE で解決（§10.3.1） | 記載なし |

**優先度B「Spin判定」** → 次に置き換え。

| 項目 | MASTERの節 | 関係する関数・クラス | 現状 | Wiki |
|---|---|---|---|---|
| Spinの開始タイミング（Run / Brake / Turn / Pivotの最初のframe）と `isSpinInput` の入力元 | §7.1 | `PlayerStateRunHakoniwa2D3D`、`PlayerInput::isSpinInput` / `update` | 判定本体 `al::SpinInputAnalyzer` と地上Spinの物理は master Matching で解決（§7.1） | 31〜70f、area 5、30f |

**優先度B「Sideflipの条件（最低速度、Turn中の受付frame）」** → 現状を「受付は QuickTurn trigger から20 frame（`PlayerCounterQuickTurnJump`、master Matching）。trigger を立てる条件・最低速度・`tryTurnJump` は未」に更新。

**新規（優先度B）**

| 項目 | MASTERの節 | 関係する関数・クラス | 現状 | Wiki |
|---|---|---|---|---|
| Jumpfire / Vaultfireの着地時の速度変換 | §15.2〜§15.7 | `PlayerActionGroundMoveControl::updateNormalAndSnap`、`al::alongVectorNormalH`、`PlayerStateRunHakoniwa` | すべて NotDecompiled | Discord観測のみ |
| Crouch Slideの中身（coyote中に前の減衰が止まる理由、横capのhard / soft） | §3.3, §13 | `rs::moveInertiaSlide` / `moveInertiaSlideOnSkate` | 渡す定数は master Matching で確認（§3.3） | 値のみ |
| 坂・姿勢の判定関数の閾値 | §2.7, §10.3.1, §11.2.1, §15.0 | `rs::isOnGroundSlopeSlideStart` / `End`、`rs::isOnGroundLessAngle`、`rs::slerpUpFront`、`al::addVectorLimit` | NotDecompiled。閾値（26° / 10° / 60°）と補間（15%・45°）は定数名からの推定 | — |

---

## 名前の対応（MASTER・RE資料の独自名 → decomp名）

| MASTER / RE資料での呼び方 | decompの名前 | 出典 | 備考 |
|---|---|---|---|
| CB ability / CB refresh flag（通常CB・capture側） | `PlayerCapActionHistory::mIsCapJumpPossible` | master `PlayerCapActionHistory.h` | 戻す関数は `clearCapJump` / `clearLandLimit` / `clearLandLimitStandAngle` |
| CB flagを落とす処理 | `PlayerActorHakoniwa::attackSensor` 内の直接書き込み（直後に `HackCap::recordCapJump`）、`exeEndHack` の最初のframe | LunaKit RE `attackSensor.s` / `exeEndHack.s` | `recordCapJump` 自体は master NotDecompiled、PR #1415 では空関数 |
| WJ側flag | `PlayerWallActionHistory::mIsJumpStored` | master `PlayerWallActionHistory.h` | 毎frame `update` で接地なら false |
| 「常にtrue」のメンバー `_39` | decomp仮名 `_39` | master `PlayerCapActionHistory.h` | Cap Catch Popで false になる（RE）。仮称を付けるなら「Cap Catch Pop可能」[推定] |
| Spin validation / Spin buffer | `al::SpinInputAnalyzer`（`mSpinDirection`・`mSpinTimer`・`mNumUsableEntries`） | master `lib/al/Library/Controller/SpinInputAnalyzer.h` | RE資料の `mSpin` = `PlayerInput::mSpinInputAnalyzer`（name-map.md 既出） |
| Spinning（地上Spin） | `PlayerStateGroundSpin`（"地上スピン"、nerve `GroundSpin`） | master | 開始判定 `PlayerJudgeStartGroundSpin` |
| Spindrill | `PlayerStateJump` の nerve `JumpSpinGroundDownFall`（処理は `updateNerveDownFall`） | PR #1327 | Spin Jump は nerve `JumpSpinGround` |
| Crouch / Crouch Slide / Crouch Walk / Crouch Wait / Uncrouch | `PlayerStateSquat`（"しゃがみ"）の nerve `Brake` / `Walk` / `Wait` / `StandUp` | master | MASTERの既存表記と一致 |
| coyote counter | `PlayerJudgeSpeedCheckFall::mFramesNoCollideGround` | master | — |
| slope slide | `PlayerStateSlope`（"坂すべり"、nerve `Slide`） | master | 開始判定 `PlayerJudgeSlopeSlide`、強制は `PlayerJudgeForceSlopeSlide` |
| 坂の上の移動処理（Roll・slope slide共通） | `PlayerActionSlopeSlideControl::update` | master | 引数 `isRolling` |
| 強制Roll開始（下り方向へ向きを合わせてRolling） | decomp未命名（label `''`、RE資料の `sub_4229d0`） | master file_list `PlayerActorHakoniwa.o` | name-map.md の `sub_4229d0` 行に用途を追記するとよい |
| Sideflipの受付猶予 | `PlayerCounterQuickTurnJump`（`EActionTrigger_QuickTurn` = 34、`QuickTurnJumpFrame`） | master | Sideflipのjump種別名は `JumpTurn`（PR #1327） |
| CRJの猶予 | `PlayerCounterAfterCapCatch::isCapCatch`（`EnableActionFrameCapCatch`） | master | catch trigger は `PlayerTrigger::EAttackSensorTrigger_val0`（decomp仮名） |
| Roll stand-up（§3.8の `RollingStandUp`） | `PlayerStateRolling` の nerve `StandUp` | master file_list | NotDecompiled |
| `PlayerStateAutoDash::exeDash/run`（§26.2） | `PlayerStateAutoDash`（"自動ダッシュ"）`exeDash` / `exeRun` | master（Matching） | Marioの `initPlayer` では作られない。Mario本体の挙動ではなく、§26.2 の「global hookの副作用」の例としてだけ意味がある |
