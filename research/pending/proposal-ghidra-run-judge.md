# 反映案: SMO 1.0.0 Ghidra decompile（グループ run / judge）

- 対象: LunaKit `research/re/ghidra100/re100_all.c`（commit `618613e`、SMO 1.0.0、Ghidra 12.1.2 headless）。
- 元ソースのリンクは `https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L<a>-L<b>`（行番号は実ファイルで確認済み）。以下では `[re100 L<a>–L<b>]` と略記し、追記本文では完全なリンクを書く。
- PlayerConst の getter 名は vtable 位置を `PlayerConst_table.tsv`（`vt_slot` 列）と照合して決めた（例: `updateNormalMove` が `calcRate01(speed, DashBorderSpeed − DashBlendRange, DashBorderSpeed + DashBlendRange)` → `lerp(RoundLimitDegreeMin, RoundLimitDegree, …)` と読めることで照合の向きを確認）。数値はすべて PlayerConst の**コード上の既定値**で、romfs BYML（`PlayerConst` / `PlayerConstMoon`）の実値とは別。
- MASTERは編集していない。この文書の「追記本文」はそのまま貼れる形で書いた。

## 全体の注意（追記本文の確度に効く点）

`PlayerActionGroundMoveControl` には、stateごとにconstructorで決まるbool設定が複数ある（decompヘッダーの `_b8`・`_bd`・`_d4`・`_78`・`_c4`）。constructor と `PlayerStateRunHakoniwa` のconstructorは今回のdecompile対象に入っておらず、**Runでどれが有効かはコードで直接は確認できていない**。次の根拠で推定した。

| 設定（decomp名） | 効果 | Runで有効とみなす根拠 | 確度 |
|---|---|---|---|
| `_b8` | 移動方向を「旋回後のFacing」にする。逆入力で Pivot 用のflagを立てる | `exeRun` が Pivot nerve へ移る唯一の経路（`updateNormalMove` の `_bc` flag）がこの設定を要求する。Pivotは実在するので有効 | [Game code推定]（強い） |
| `_d4` | 加速度を「平均加速」式にする | Wikiの歩き加速の式 `7/800 + 7/20·√(1/4 + v/7)` と、Runの設定値（14 / 40f / 0.5）を入れた式が**完全に一致** | [Game code推定]（強い） |
| `_bd` | velocityの向きをFacingに遅れて追従させる | Wikiの「Velocity AngleはFacingに少し遅れて追従」と整合 | [Game code推定] |
| `_78` | 坂で上限速度を変える（下り加算） | Wikiの「flat/upward slopeでは `11r+3`」（下りは別）と整合 | [Game code推定] |
| `_c4` | 接地していないframeに下100uへraycastして法線を補間する | Run では不明（`PlayerStateGroundSpin` は有効にする） | [未RE] |

---

## 案R1 §3.1 Running: 加減速・`11r+3`・7/60 の式

### 疑問
- §3.1「RE裏付け: 一致（定数のみ）… 14超での減速 7/60 も … `PlayerStateRunHakoniwa::exeRun` がこれらの定数を読む（§3.4）[Game code推定: 式の形]」
- §3.1 末尾「[未RE] 走行中の加減速・rotation・Velocity Angle追従の式は、RE資料では未解析」

### 挿入先
§3.1 の「RE裏付け: 一致（定数のみ）…」の段落の直後、「#### Running中のrotation」の前に新しい小節 **`#### 3.1.1 地上移動の毎frameの式（PlayerActionGroundMoveControl、1.0.0 code）`** を置く。

### 追記本文

```markdown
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
r      = |移動入力ベクトル|                          // stick長（カメラ基準で地面へ投影した入力）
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

元ソース: [re100 `PlayerStateRunHakoniwa::appear` L8157–L8170（setupに渡す定数）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L8157-L8170) / [re100 `updateNormalMove` L1402–L1493（目標速度・加速・brake frameの選択）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L1402-L1493) / [re100 `updateNormalMove` L1503–L1640（velocityの組み立て）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L1503-L1640) / [re100 `calcInitBrakeOnCounter` L669–L715](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L669-L715) / [master PlayerActionFunction.cpp L7–45（`accel` / `brake` / `isOppositeDir`）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerActionFunction.cpp#L7-L45)

RE裏付け: 一致（Wikiの `11r+3`、cap 14、14超で 7/60 減速、95°はFacing基準）。表の「velocityがFacingの前側」「brake可能」の細部はWiki記載なし。
```

### ラベル操作
- §3.1「RE裏付け: 一致（定数のみ）…[Game code推定: 式の形]」→ 「[Game code推定: 式の形]」を削除し、「式は §3.1.1 で [Game code 1.0.0]」を追記。
- §3.1 末尾の `[未RE] 走行中の加減速・rotation・Velocity Angle追従の式…` → 「加減速は §3.1.1、rotation は §3.1.2 で解決。Velocity Angle追従は §3.1.2 で [Game code推定]」へ書き換え。

---

## 案R2 §3.2 Walking accelerationの厳密式の出どころ

### 疑問
- §3.2「[User-supplied formula / 要code確認]」「[未RE] この式はRE資料では未確認」

### 挿入先
§3.2 末尾（`[未RE]` の行を置き換え）。

### 追記本文

```markdown
[Game code 1.0.0]（`PlayerActionGroundMoveControl::calcAccelRate`）この式はゲームの「平均加速」モードの加速度そのもの。速さ `v` が上限 `Max` 未満のとき:

```text
a0 = (Max / N) · RunAccelAverageScale          // 初速0での加速度
k  = 2 · (Max − a0 · N) / N²                   // 加速度の増え方
a(v) = k + sqrt(a0² + 2·k·v)
```

Runの値（`Max` = `NormalMaxSpeed` 14、`N` = `NormalAccelFrame` 40、`RunAccelAverageScale` 0.5）を入れると `a0 = 0.175 = 7/40`、`k = 7/800` で、

`a(v) = 7/800 + sqrt(0.030625 + 0.0175·v) = 7/800 + (7/20)·sqrt(1/4 + v/7)`

となり、§3.2の式と**完全に一致**する。時間に対して加速度が一定の割合で増える（速さが時間の2次式になる）設計で、静止から**ちょうど40frameで14**に達する（数値計算: 0.1837, 0.3765, 0.5781, … 13.7538, 14）。`v ≥ Max` では `Max / N` = 0.35 だが、そのときは加速しない（§3.1.1）。

- 加速度は**stickの倒し具合 `r` に依存しない**（`r` は目標速度 `11r+3` だけに効く）。半倒しでも同じ曲線で速くなり、目標で止まる。
- 「Brake後に逆方向へ入り始める場合を除き」の例外は RunAfterTurn（§3.11）で、そこでは `Max` = Brake開始時の速さを14〜17に収めた値、`N` = `RunAfterTurnFrame` 30 で同じ式を使う（30frameの間）。例: Turn後の速さ7から14まで **12frame**。

元ソース: [re100 `calcAccelRate` L1957–L2007](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L1957-L2007) / [re100 `exeRun` L8521–L8543（RunAfterTurn中の設定）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L8521-L8543)

RE裏付け: 一致（式・係数とも）。Runがこのモードを使う設定はconstructor側で未確認だが、式が係数まで一致するのでRunで使われているとみてよい [Game code推定: モードの有効化]。
```

### ラベル操作
- §3.2 冒頭「[User-supplied formula / 要code確認]」→「[User-supplied formula] / RE裏付け: 一致 [Game code 1.0.0]」。
- `[未RE] この式はRE資料では未確認…` を削除（上の本文で置き換え）。

---

## 案R3 §3.4 Running Coyote: −7 定速・7/60・速さの保存

### 疑問
- §3.4 表「縦 −7 u/fr 一定 … 式は [Game code推定]（同系統の関数から）」「14超で 7/60 減速 … 式は [Game code推定]」
- 「式を確定させるには `PlayerActionGroundMoveControl::updateNormalMove` のRE（新規）が必要 [未RE]」

### 挿入先
§3.4 の照合表の行を更新し、表の直後に段落を追加。

### 追記本文

照合表の2行を次に置き換える:

```markdown
| 縦 **−7 u/fr 一定** | [Game code 1.0.0] `updateNormalMove` は毎frame `velocity = s · 移動方向 − GravityMove · 法線` を作り直す。法線は `rs::calcGroundNormalOrGravityDir`（接地中は地面法線、接地していなければ −gravity = 真上）なので、地面を離れたframe以降は縦成分がちょうど −7（`GravityMove`）。重力は積み重ならない | 確定（地面を離れたframeに下方向へraycastして法線を補間する設定がRunで無効であることは [Game code推定]） |
| 14超で **7/60** 減速 | [Game code 1.0.0] stickを前側に入れたまま速さが目標を超えると `s −= NormalMaxSpeed / StickOnBrakeFrame` = 14/120（§3.1.1） | 確定 |
```

表の直後に追加:

```markdown
[Game code 1.0.0] coyote中も `updateNormalMove` の加減速はそのまま働く（14未満なら§3.2の式で加速、14超なら7/60で減速、stickを離せばbrake）。また、前frameの法線から今frameの法線へvelocityを移すとき（`al::alongVectorNormalH`、§15.2）は**面に沿った速さの大きさを保ったまま向きだけ回す**ので、下り坂を走ったまま縁から出ても、水平の速さは坂に沿った速さ `s` のまま（`s·cosθ` に減らない）。

元ソース: [re100 `updateNormalAndSnap` L1647–L1729](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L1647-L1729) / [re100 `rs::calcGroundNormalOrGravityDir` L10571–L10602](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L10571-L10602) / [re100 `updateNormalMove` L1503–L1534](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L1503-L1534) / [re100 `al::alongVectorNormalH` L11588–L11677](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L11588-L11677)
```

### ラベル操作
- §3.4「式を確定させるには … [未RE]」→ 「−7 と 7/60 の式は [Game code 1.0.0] で確定。6f の数え方と `n−1` 回は Run の範囲外（`PlayerJudgeSpeedCheckFall` 側）で、従来どおり」。
- 6f の行と `n−1` の行は変更なし（今回の対象関数では決まらない）。

---

## 案R4 §3.1 Running中のrotation（6.5〜8.5°/fr、`22.5 − v`、1/20・1/5、0.5°）

### 疑問
- §3.1「angular speed capはforward velocity依存で概ね 6.5〜8.5°/fr」「14〜16 u/fr域ではWiki記載式が `22.5 − forwardVelocity`」「0.5〜45°差ではcapの1/20」「45〜95°差ではcapの1/5」「Wikiのangular-speed capの境界記述には値の並びが直感的でない箇所がある」
- §6.5「地上のRun（`PlayerActionGroundMoveControl`）の設定値 … は [未RE]」

### 挿入先
§3.1「#### Running中のrotation」の末尾（引用ブロックの後）に **`#### 3.1.2 Run中の旋回の設定値と式（1.0.0 code）`** を追加。

### 追記本文

```markdown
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
```

### ラベル操作
- §3.1「Running中のrotation」の引用ブロック「> Wikiのangular-speed capの境界記述には…」の後に「→ §3.1.2 で [Game code 1.0.0]」を追記。
- §6.5「地上のRun（`PlayerActionGroundMoveControl`）の設定値 … は [未RE]」→ 「地上のRunの設定値は §3.1.2 [Game code 1.0.0]」。

---

## 案R5 §3.1 RunAfterTurn の 17 u/fr

### 疑問
- §3.1「brakeして逆方向へRunへ入った直後は`RunAfterTurn`によりspeed capが一時 **17 u/fr**になる」— 常に17なのか、期間は。

### 挿入先
§3.1 の該当bulletの直後（§3.11 の Turn の本文と相互参照）。

### 追記本文

```markdown
  - [Game code 1.0.0]（`PlayerStateRunHakoniwa::exeBrake` / `exeTurn` / `exeRun`）RunAfterTurnの上限は**一律17ではない**。Brake stateの最初のframeに、そのframeの速さを `[NormalMaxSpeed 14, RunAfterTurnSpeedMax 17]` に収めた値 `V` を保存し、Turnの終わりに `velocity = V × RunAfterTurnScale 0.5`（新しいFacing方向）で走り出す。その後 **30frame**（`RunAfterTurnFrame`、step 0〜30）は上限 `V`・加速frame数30で加速し（§3.2）、それ以降は通常の14 / 40に戻る。したがって17になるのはBrake開始時に17以上で走っていた場合だけ。30frameを過ぎて14を超えていれば 7/60 ずつ減る。Speedwalking Glitchとの関係は [未RE]。
    元ソース: [re100 `exeBrake` L8719–L8728](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L8719-L8728) / [re100 `exeTurn` L8808–L8828](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L8808-L8828) / [re100 `exeRun` L8521–L8543](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L8521-L8543)
    RE裏付け: 差異（Wikiは一律17と読める。コードは Brake開始時の速さを14〜17に収めた値。保存する速さがBrakeの減速前か後かは `rs::moveBrakeRun`（未解析）の出力次第で [未RE]）。
```

### ラベル操作
- 新規の注記のみ。既存の文は消さない。

---

## 案R6 §3.1 Ice（skate code）の加速・減速・旋回

### 疑問
- §3.1「iceでは … acceleration 0.233 u/fr²。brakeはせずrunning decel 0.1167も同時にかかり得る」— 現状は定数一致のみ。

### 挿入先
§3.1.2 の後に **`#### 3.1.3 Ice（skate code）の地上移動`** として追加（短い）。

### 追記本文

```markdown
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
```

### ラベル操作
- §3.1 ice の bullet に「→ §3.1.3」を追記。

---

## 案R7 §3.1 坂での上限速度（下り加算）

### 疑問
- §3.1「flat/upward slopeのrunning speed capは … `11r + 3`」— 下り坂では何が起きるか記載なし。

### 挿入先
§3.1.1 の末尾（R6の前）。

### 追記本文

```markdown
**坂の加算**（`updateHillAffect`）[Game code推定: Runでこの設定が有効か（constructor）は未確認。計算自体は 1.0.0 code]: 目標速度の `Max` に「坂の係数 `h`（−1〜1）× 定数」を足す。

- `h > 0`（下りへ進んでいる）: `+ h × HillAddSpeed` **15**。`h` の目標値は `(進行方向と下り方向の内積) × easeOut(坂の角度 / StandAngleMin 60°)`。
- `h ≤ 0`（上り・入力なし）: `+ |h| × HillSubSpeed` **0** → **上りで上限は下がらない**（Wikiの「flat/upward slopeでは `11r+3`」と一致）。
- `h` は目標値へ1frameずつ近づく: 増えるときは `1/HillAccelAddFrame`（1/60）ずつ、減るときは目標値に応じて1〜`HillAccelSubFrame` 100 frameかけて。上りから下りへ変わった瞬間は0へ戻してから増える。

例: 30°の下り坂をまっすぐ下ると `h` の目標は `easeOut(0.5)`。60frameかけて上限が最大 `14 + 15 × easeOut(0.5)` まで上がる（`easeOut` の形は [未RE]）。

元ソース: [re100 `updateHillAffect` L1796–L1907](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L1796-L1907) / [re100 `updateNormalMove` L1415–L1441](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L1415-L1441)
```

### ラベル操作
- 新規。`[Game code推定]` を付けたまま。

---

## 案R8 §3.11 Braking（95°・1.4・11f・13f）と Brake / Turn の流れ

### 疑問
- §3.11 [Wiki] Braking の各数値（95°、1.4 u/fr²、11f、13f）にコードの裏付けがない。
- re-todo「Brakingの観測値（95°、1.4 u/fr²、11f、13f）のみ」

### 挿入先
§3.11 の「[Wiki] Braking …」のbullet群の直後、「[Game code 1.0.0]（master `PlayerCounterQuickTurnJump`…）」の前。

### 追記本文

```markdown
[Game code 1.0.0]（`PlayerStateRunHakoniwa::exeRun` / `exeBrake` / `exeTurn`、`PlayerActionGroundMoveControl::updateNormalMove`、`PlayerActionTurnControl::update`）Run stateの中には Run・Brake・Turn・RunAfterTurn・Pivot・WallPush の nerve があり、brake関係は次の順に進む。

**Brakeに入る条件**（Run nerve、毎frame）:
1. stickを離した、または stickが**Facingから95°以上**（`isOppositeDir`: `dot ≤ −sin 5°`）。95°以上の判定は、直近5frameのstickの回転の平均が **1°/fr以下**（または前frameに入力が無い・前frameから70°以上跳んだ）のときだけ立つ。**stickを滑らかに回して（平均1°/frより速く）95°を越えた場合はBrakeにならず旋回する**（§3.1.2の45°以上の枝）。
2. brake-on counterが10（「速さ7超を10frame」経験済み、§3.1.1）。
3. そのframeの減速（1.4）後の速さが `RunBorderSpeed − RunBlendRange` = 8 − 2 = **6** を超えている [Game code推定: 1つ目のgetterの名前はdecompileで読めず、対になる `RunBlendRange` から推定]。

2を満たさなければ速さはそのframeに −14（実質停止）で、stickが95°以上なら Pivot（§6.1）、離していれば Run終了（Wait）。3を満たさなければ速さを 1.4 減らして Run終了。

**Brake nerve**（毎frame `rs::moveBrakeRun(…, NormalMaxSpeed 14, NormalBrakeFrame 10, GravityMove 7, …)`。減速 14/10 = **1.4**。Brake開始時のFacing方向へ滑る）:

| そのframeのstick | 遷移 |
|---|---|
| 深く倒している（`isMoveDeepDown`）かつ Brake開始時のFacingと**90°未満** | すぐ Run nerve へ戻る |
| 深く倒している かつ 90°以上 | step 5（`BrakeTurnStartFrame`）以上なら **Turn** へ。それまではBrake継続 |
| 深く倒していない（離した・浅い） | step 10（`NormalBrakeFrame`）で Run state終了（→ Wait）。それまでBrake継続 |

- Wikiの「序盤でstickを離した場合 **11f** brakeした後、残りの速度を一気に失う」: step 0〜10 の11回 `moveBrakeRun` を実行し、step 10 で state を終える → 11f。一致。
- **Turn nerve**: 最初のframeにFacingをBrake開始時の向きの**真逆**へ向け、animation（`Turn`）が終わるまで同じ減速で滑る。終わったframeに `velocity = V × 0.5`（`V` は §3.1 RunAfterTurn の注記）で新しい向きへ走り出し、RunAfterTurn nerve（30frameの間上限 `V`）へ。
- Wikiの「stickを95°以上に保つと **13f後**に逆方向へ走り出す」: Brakeが最短6frame（step 0〜5）＋ Turn animationの長さ。animationの長さはromfs側で [未RE]（7frameなら13fと一致）。
- 「深く倒している」（`PlayerInput::isMoveDeepDown`）の閾値は [未RE]（関数がdecomp NotDecompiled、今回の対象外）。

元ソース: [re100 `PlayerActionTurnControl::update` L2346–L2460（stick回転の平均と95°の判定）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L2346-L2460) / [re100 `updateNormalMove` L1450–L1493・L1626–L1635](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L1450-L1493) / [re100 `exeRun` L8604–L8676](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L8604-L8676) / [re100 `exeBrake` L8679–L8759](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L8679-L8759) / [re100 `exeTurn` L8762–L8831](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L8762-L8831)

RE裏付け: 一致（95°はFacing基準、1.4、11f、iceではbrakeしない）。部分一致（13f = Brake 6f ＋ Turn animation。animationの長さは未確認）。Wiki記載なし: stickを滑らかに回すとBrakeにならないこと、Brakeに入るには「7超を10frame」と「速さ6超」が要ること。
```

### ラベル操作
- re-todo の該当行を更新（下の re-todo 案）。
- 1.4 の値そのものは `moveBrakeRun` の中（未解析）なので、「1.4」には [Game code推定: `rs::moveBrakeRun` の中身] を残す。Run nerve側のbrake（`updateNormalMove`）の 1.4 は [Game code 1.0.0]。

---

## 案R9 §3.11 Sideflip の条件（QuickTurn trigger・最低速度・Turn中の受付）

### 疑問
- §3.11「Sideflipになる切り返し条件はRun側（`PlayerStateRunHakoniwa`、decomp未実装）にあり、依然 [未RE]」
- 「QuickTurn triggerを立てる処理（何度以上の切り返し・最低速度）と、Run側の `tryTurnJump` は decomp未実装で [未RE]」
- 「これがWikiの『brakeの途中で一度後ろを入れていればJump時点で後ろでなくてもSideflip』の正体と考えられる [Game code推定]」
- 「Sideflipになる最低速度、Turn中の受付frame範囲、"apparently"部分の条件は未RE」

### 挿入先
§3.11 の `PlayerCounterQuickTurnJump` の段落の後（「RE裏付け: 一致（Wikiの "apparently" = 20 frameの猶予）[Game code推定]」の行を置き換える）。

### 追記本文

```markdown
[Game code 1.0.0]（`PlayerStateRunHakoniwa::tryTurnJump`、`PlayerStateRunHakoniwa2D3D::tryTurnJump`、`exeRun` / `exeBrake`）Run stateでJumpしたとき、Sideflip（turn jump）になるかはそのframeのnerveで決まる。

| nerve | Sideflipになる条件 | 向き |
|---|---|---|
| **Brake**（Turnの最初のframeも同じ） | そのframeにstickを**深く倒し**（`isMoveDeepDown`）、かつ **Brake開始時のFacingから90°以上**（`dot ≤ 0`） | 今のFacingの逆 |
| **Turn**（2frame目以降） | **無条件**（stickは関係ない） | 今のFacing（反転済み） |
| **Pivot** | QuickTurn counterが有効（下）かつ Pivotの目標方向が Pivot開始時のFacingから90°以上 | Pivotの目標方向（stick方向） |
| Run / RunAfterTurn / WallPush | ならない（通常Jump） | — |

外側の `PlayerStateRunHakoniwa2D3D::tryTurnJump` は「2D3DのRun nerve かつ 渡された判定（Jump入力の判定と推定）が真」のときだけこれを呼ぶ [Game code推定: 引数の判定の正体]。

**QuickTurn trigger を立てる所**（`exeRun`）: Run nerveにいる間、stickを深く倒しているframeは counter を+1（上限 `RunDeepDownFrame + RunDeepDownMargine` = 20）、そうでなければ −1。Run nerveの最初のframeに0へ戻す。この counter が **`RunDeepDownFrame` 10 以上**のときに、
- Pivotへ移るframe、
- 止まってRunを終えるframe（stickを離して速さ0）、
- stickを離した／逆へ入れたが速さが6以下でBrakeに入れず、Runを終えるframe

に QuickTurn trigger を立てる。triggerから20frame（`QuickTurnJumpFrame`）は counter が有効（`PlayerCounterQuickTurnJump`、上記）。**Run stateの中でこのcounterを読むのはPivotだけ**で、Brake / Turn のSideflipはcounterを使わない。

TAS向けの帰結:
- **最低速度**: Brake / Turn経由のSideflipは、Brakeに入れる速さ（brake-on counter 10 かつ 速さ6超、§3.11のBrake条件）が必要。それ未満で切り返すとPivotになり、PivotからのSideflipは「Run nerveでstickを深く倒したまま10frame以上」の後に限られる。静止から逆へ倒してすぐのPivotではcounterが足りずSideflipにならない。
- Wikiの「brakeの途中で一度後ろを入れていれば、Jump時点で後ろを入れていなくてもSideflipになる（apparently）」は、**後ろを6frame以上（Brakeのstep 5まで）深く入れてTurnに入った後なら、stickに関係なくSideflip**、という形で説明できる。Brake中（Turn前）にstickを戻すと、そのframeのJumpは通常Jump。

元ソース: [re100 `PlayerStateRunHakoniwa::tryTurnJump` L8318–L8376](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L8318-L8376) / [re100 `PlayerStateRunHakoniwa2D3D::tryTurnJump` L8908–L8926](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L8908-L8926) / [re100 `exeRun` L8604–L8676](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L8604-L8676) / [re100 `exeBrake` L8731–L8757](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L8731-L8757)

RE裏付け: 一致（「brake中にstickを後ろへ入れたままJump → Sideflip」、「brake中ずっとneutralなら通常Jump」）。差異: 既存の推定「"apparently" = QuickTurnJumpの20frame猶予」は、Brake / Turn では成り立たない（20frame猶予はPivotでだけ使う）。"apparently" はTurn nerveの無条件Sideflipで説明できる。`isMoveDeepDown` の閾値は [未RE]。
```

### ラベル操作
- §3.11「RE裏付け: 一致（Wikiの "apparently" = 20 frameの猶予）[Game code推定]」→ 削除せず「RE裏付け: 差異（下の [Game code 1.0.0] を参照。20frame猶予はPivotのみ）」を後ろに追記。
- 「QuickTurn triggerを立てる処理 … と、Run側の `tryTurnJump` は decomp未実装で [未RE]」→ 解決済みへ書き換え。
- 「Sideflipになる最低速度、Turn中の受付frame範囲、"apparently"部分の条件は未RE・Wiki記載なし」→ 「`isMoveDeepDown` の閾値と Turn animationの長さだけ [未RE]」。
- 表の「入力: Run中の切り返し（turn）中にJump」は変更不要。

---

## 案R10 §6.1 Pivot

### 疑問
- §6「Pivot（`PlayerActionPivotTurnControl`）… は [未RE]」
- §6.1 の式 `angular velocity = 0.1 * pivotFrame * (stickDirection − MarioRotation)`、最大10f、5°でsnap、neutralで最後の方向。

### 挿入先
§6.1 末尾。

### 追記本文

```markdown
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

元ソース: [re100 `PlayerActionPivotTurnControl::update` L2068–L2215](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L2068-L2215) / [re100 `PlayerActionPivotTurnControl::reset` L2052–L2065](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L2052-L2065) / [re100 `exePivot` L8444–L8474](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L8444-L8474) / [re100 `updateNormalMove` L1503–L1506・L1619–L1625](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L1503-L1625)

RE裏付け: 一致（`0.1 × pivotFrame × 残り角`、最大10f、≤5°でsnap、neutralで最後のtarget）。Wikiの「2f待ってからPivot」のうち、Run nerveでPivotを決める1frameはコードで確認できる。残り1frame（Wait → Run の遷移）は Wait側で [未RE]。Pivotの開始速度条件（3以下／velocityが後ろ向き）はWiki記載なし。
```

### ラベル操作
- §6 冒頭の `[未RE] 本章（Pivot・Moving Pivot・Quickturn・Angular Velocity Storage）のrotation処理はRE資料では未解析…` → 「Pivot・Moving Pivot（§6.1・§6.2）、Run中の旋回（§3.1.2）、`PlayerActionTurnControl` の式（§6.5）は [Game code 1.0.0] で解決」へ書き換え。

---

## 案R11 §6.2 Moving Pivot

### 疑問
- §6.2 の条件（FacingがVelocityから ≥95°、Facingがstickから ≥95°）、最初のframe「velocity direction不変で −1.4」、Pivot中speed/direction保持、到達でvelocityがshift — コードの裏付けがない。

### 挿入先
§6.2 末尾。

### 追記本文

```markdown
[Game code 1.0.0]（`PlayerActionGroundMoveControl::appear` / `calcInitBrakeOnCounter` / `updateNormalMove`、`PlayerActionPivotTurnControl::update`）着地してRun stateが始まると、brake-on counterは「速さ7以上 かつ velocityがFacingから95°未満」なら10、そうでなければ0で始まる（§3.1.1）。FacingがVelocityから95°以上で着地すると counter 0 なので、最初のRun frameで:

1. stickがFacingから95°以上 → 旋回しない。velocityがFacingの後ろ側なので加速の枝に入らず、`NormalBrakeFrame` で減速: 速さ **−1.4**。
2. counterが10未満なので Brake ではなく Pivot の枝へ。このframeのvelocityは**前のvelocityの向きのまま**（大きさだけ −1.4）。
3. 次frameから Pivot（§6.1）: 速さと向きを保ったまま Facingだけ回り、到達したframeに水平の速さ全部がstick方向へ向く。

Wikiの3点（最初のframeは向き不変で −1.4、Pivot中は保持、到達でshift）はすべてこの流れと一致する。FacingとVelocityの差の境界は、速さ7以上なら **95°**（counterの初期化）、7未満なら **90°**（velocityがFacingの後ろ側かの判定）[Game code 1.0.0、ただし境界付近は実機未確認]。

元ソース: [re100 `PlayerActionGroundMoveControl::appear` L584–L638](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L584-L638) / [re100 `calcInitBrakeOnCounter` L669–L715](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L669-L715) / [re100 `updateNormalMove` L1468–L1493・L1619–L1625](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L1468-L1625) / [re100 `PlayerActionPivotTurnControl::update` L2117–L2210](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L2117-L2210)

RE裏付け: 一致（3点とも）。差異: 速さ7未満ではVelocityとの差の境界が90°。
```

### ラベル操作
- 新規追記のみ。

---

## 案R12 §6.5 の `≥` / `>`、§6.3・§6.4・§6.5 の式のラベル

### 疑問
- §6.5「[Decomp branch PlayerActionTurnControl / Wip] [要再検証]（毎frameの式）」「ブランチの読みのまま（比較が `≥`）だと … 実際は `>` の可能性がある。実機・VCの観測との照合が必要 [未RE]」
- §6.3・§6.4「RE裏付け: 一致（[Decomp branch PlayerActionTurnControl / Wip] [要再検証]）」

### 挿入先
§6.5 の「注意: ブランチの読みのまま（比較が `≥`）…」bullet を置き換え、§6.5 冒頭の確度表記を変更。

### 追記本文

§6.5 冒頭を次に置き換える:

```markdown
[Game code 1.0.0]（設定値・毎frameの式とも。1.0.0のGhidra decompileで作業ブランチの読みと照合）
```

「毎frameの式（作業ブランチのソースは … ここから下はすべて [要再検証]）」→「毎frameの式（1.0.0 decompileで確認）」。

「注意: …」bullet を置き換え:

```markdown
- **上限付近の比較は `≥`**（[Game code 1.0.0]）: 通常範囲で `ω ≥ k·Limit` なら `FastLimit / BrakeFrame` で減る。`ω` が上限にちょうど達した次のframeに減速の枝へ入るので、上限付近では鋸歯状に振れる。空中（Jump系、k=1）は `6 → 3.5 → 3.8 → … → 5.9 → 6 → 3.5`（10frame周期）、Run は `8.5 ↔ 8.075`（§3.1.2）。θ ≥ `Fast` の枝は `min(ω + …, FastLimit)` なので振れない。VC（`ω ≥ 上限 − 0.001` で減衰）と一致。
- 直近5frameの `δ` の平均 `δ̄` は「最大5個の和 ÷ 5」（履歴が5frame未満でも5で割る）。
```

元ソース行に追加:

```markdown
/ [re100 `PlayerActionTurnControl::update` L2276–L2692（1.0.0 decompile。上限の比較は L2590–L2612）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L2276-L2692) / [re100 `calcTurnPowerRate` L2748–L2772](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L2748-L2772)
```

### 照合結果（§6.5 の各規則 vs decompile）
| §6.5の記述 | decompile | 結果 |
|---|---|---|
| 入力なし: Facing維持、`ω -= Limit/BrakeFrame`、履歴を消す | L2464–L2484 | 一致 |
| `θ < Start` → `Limit/BrakeFrame` で減速 | L2591・L2607–L2610 | 一致 |
| `θ ≥ Fast` → `min(ω + FastLimit/AccelFrameFast, FastLimit)` | L2593–L2595・L2605 | 一致 |
| `ω ≥ k·Limit` → `FastLimit/BrakeFrame` で減速 | L2598–L2601・L2610 | 一致（**`≥` 確定**） |
| それ以外 `min(ω + k·Limit/AccelFrame, k·Limit)` | L2603–L2605 | 一致 |
| `k = clamp(|入力|/0.8, 0.25, 1)` | L2585–L2589 | 一致 |
| 逆回し: `δ < max(Start, ω)` なら `ω -= δ`、でなければ0 | L2546–L2561 | 一致（境界は `δ ≥ max` で0） |
| 回し続け: `δ̄ > 10` か `δ > 3` | L2569–L2576 | 一致 |
| 前frameとの差70°以上で履歴を消す | L2368–L2369（`cos 70° = 0.342`） | 一致 |
| 傾き85°超で即一致・`ω = FastLimit` | L2360–L2362・L2506–L2511 | 一致（作業ブランチ側の「空中のみ」は設定 `_89` が空中で立つためと推定） |
| Crouch Walkの95° + `δ̄ ≤ 1` | L2439–L2459 | 一致（Runでも同じ判定でBrake / Pivotの入口になる。§3.11） |

### ラベル操作
- §6.5: `[Decomp branch PlayerActionTurnControl / Wip] [要再検証]` → `[Game code 1.0.0]`。`[未RE]`（`≥`/`>`）を削除。
- §6.3「RE裏付け: 一致（定数は [Game code 1.0.0]、式は [Decomp branch PlayerActionTurnControl / Wip] [要再検証]）」→「RE裏付け: 一致 [Game code 1.0.0]（式も1.0.0 decompileで確認）」。
- §6.4「RE裏付け: 一致（[Decomp branch PlayerActionTurnControl / Wip] [要再検証]）」→「RE裏付け: 一致 [Game code 1.0.0]」。§6.4 の「Runなど他の地上stateは [未RE]」→「Runは §3.1.2（Limit 6.5〜8.5、AccelFrame 20 → +0.425、BrakeFrame 20 → −0.425）」。

---

## 案R13 §6.3 地上（Run中）のQuickturn相当

### 疑問
- §6.3「地上（Run中）のQuickturn相当が同じ値かは [未RE]」

### 挿入先
§6.3 の RE裏付け段落の末尾。

### 追記本文

```markdown
[Game code 1.0.0] Run中は `Fast` = 45°、`FastLimit` = 通常の上限と同じ `L(s)`（6.5〜8.5°/fr）、`AccelFrameFast` = 5（§3.1.2）。**地上には空中のような25°/frへ跳ね上がるQuickturnは無く**、45°以上の差では `L/5` ずつ加速して `L` で一定になるだけ。95°以上の差はstickを回していない限り Brake / Pivot になる（§3.11、§6.1）。
```

### ラベル操作
- §6.3「地上（Run中）のQuickturn相当が同じ値かは [未RE]」→ 削除（上の本文で置き換え）。

---

## 案R14 §15.2 Jumpfire（着地時の速度変換）

### 疑問
- §15.2「[未RE] Jumpfireの変換は、着地したframeのRun / Wait（…`updateNormalAndSnap`）と、面の間でvelocityを組み替える `al::alongVectorNormalH` の中にあると考えられるが、どれも NotDecompiled」

### 挿入先
§15.2 の `[未RE]` 段落を置き換え。

### 追記本文

```markdown
[Game code 1.0.0]（`al::alongVectorNormalH`、`PlayerActionGroundMoveControl::appear` / `updateNormalAndSnap`）Run側でのvelocityの組み替えは次のとおり。

```text
alongVectorNormalH(v, n_old, n_new):
    v_t   = v − (v·n_old) · n_old          // 古い法線方向の成分を捨てる
    return n_old を n_new へ重ねる最小回転で v_t を回したもの   // 大きさ |v_t| を保つ
```

- 着地してRunが始まるframe（`appear`）は `n_old` = 「着地直後なら真上（−gravity）」、`n_new` = 地面法線 [Game code推定: `rs::calcGroundNormalExceptJustLandOrGravityDir` は未解析、名前から]。つまり**縦の速さ（vY）は捨てられ、水平の速さの大きさを保ったまま坂の面へ向きだけ回す**。Runの速さ `s` = 着地直前の水平の速さ。
- 以後毎frame（`updateNormalAndSnap`）も、前frameの法線から今の法線へ同じ組み替えをするので、坂の継ぎ目や縁で速さは変わらない。
- したがって **vYを水平の速さへ足す変換はRun側には無い**。Jumpfireの増分（Discordの「slopeへのorthogonal projection」）は、Runに入る前の衝突処理（`PlayerCollider` がvelocityを面に沿わせる部分）で起きていると推定する [Game code推定]。positive vYでも着地扱いになるのは、面へ射影した後のvelocityが法線と直交し、`isOnGround`（velocity·法線 ≤ 0、許容0.001）を満たすためと考えられる [Game code推定]。
- 着地後、Jumpfireで得た14超の速さはstickを前側に入れている限り **7/60 ずつ**減る（§3.1.1）。逆へ95°以上入れるとBrake（1.4ずつ）。

元ソース: [re100 `al::alongVectorNormalH` L11588–L11677](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L11588-L11677) / [re100 `PlayerActionGroundMoveControl::appear` L584–L638](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L584-L638) / [re100 `updateNormalAndSnap` L1647–L1729](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L1647-L1729)

[未RE] 衝突処理側の射影（`PlayerCollider::calcResultVec` 等、collider グループ）と、`calcGroundNormalExceptJustLandOrGravityDir` の中身。
```

### ラベル操作
- §15.2 `[未RE] Jumpfireの変換は…NotDecompiled。` → 上の本文で置き換え（「Divefireは Dive 担当」「buffer jump は別経路」の2文は残す）。

---

## 案R15 §2.7 接地・着地・法線の判定関数

### 疑問
- §2.7「着地した瞬間（`isJustLand`）」等は LunaKit RE（逆アセンブル）由来。§4.3付近「`rs::calcGroundNormalOrGravityDir` はmasterに未実装で、『接地なら地面法線、そうでなければ −gravity』は … と推定 [Game code推定]」（MASTER L986）。

### 挿入先
§2.7 の最初の表の直後、および L986 の bullet。

### 追記本文

§2.7 表の直後:

```markdown
[Game code 1.0.0]（Ghidra decompile）`rs::isJustLand` = 「接地 かつ 連続接地frame数 == 1」、`rs::calcGroundNormalOrGravityDir` = 「`isCollidedGround` なら地面法線、そうでなければ −gravity（真上）」。坂の角度を見る判定（`isOnGroundLessAngle` / `isLandGroundRunAngle` / `isOnGroundSlopeSlideStart` / `End`）はすべて同じ形で、**接地 かつ velocity（正規化）·地面法線 ≤ 0（または0.001以内）**のときだけ角度を調べ、そうでなければ偽。

| 関数 | 角度の条件（θ = 地面法線と真上のなす角） | 既定値 |
|---|---|---|
| `isOnGroundLessAngle(a)` | `isFloorPolygonCos(cos a)` = θ ≤ a かつ床の分類（70°以下） | 呼び出し側の a（CB refreshは `StandAngleMin` 60°、§10.3.1） |
| `isLandGroundRunAngle` | 速度依存の走れる角度（上の坂角度判定、60〜70°） | — |
| `isOnGroundSlopeSlideStart` | **床と判定されない**（θ > `SlopeSlideAngleStart`、または床でない） | **26°** |
| `isOnGroundSlopeSlideEnd` | θ ≤ `SlopeSlideAngleEnd` | **10°** |

元ソース: [re100 `rs::isJustLand` L11348–L11367](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L11348-L11367) / [re100 `rs::isOnGroundLessAngle` L11370–L11406](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L11370-L11406) / [re100 `rs::isLandGroundRunAngle` L11409–L11441](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L11409-L11441) / [re100 `rs::isOnGroundSlopeSlideStart` / `End` L11444–L11526](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L11444-L11526) / [re100 `rs::calcGroundNormalOrGravityDir` L10571–L10602](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L10571-L10602)

RE裏付け: 一致（LunaKit RE `collision.md` の `isJustLand` と同じ）。
```

L986 の bullet:
- 「`rs::calcGroundNormalOrGravityDir` はmasterに未実装で … と推定 [Game code推定]」→「… は [Game code 1.0.0] で確認（`isCollidedGround` なら地面法線、そうでなければ −gravity）」。

### ラベル操作
- L986 の `[Game code推定]` → `[Game code 1.0.0]`。
- §2.7「MarioのPlayerCollider自体が接地・壁・天井を同じ70°/110°で分けているかは … [未RE]」は**そのまま**（collider 本体は対象外）。

---

## 案R16 §15.0 slope slide の開始・終了角度

### 疑問
- §15.0「`rs::isOnGroundSlopeSlideStart`。`SlopeSlideAngleStart` 26° と推定 [Game code推定]」「『slide終了』扱いの面（`SlopeSlideAngleEnd` 10° 未満と推定）」
- §11.x（MASTER L2826）「`rs::isOnGroundSlopeSlideEnd`。`SlopeSlideAngleEnd` 10°と推定 … [Game code推定: 角度の閾値は関数名と定数名から]」

### 挿入先
§15.0 の該当2箇所、L2826 の bullet。

### 追記本文

- §15.0 開始: 「`SlopeSlideAngleStart` **26°** と推定 [Game code推定]」→「`SlopeSlideAngleStart` **26°** を**超える**面（または床でない面）。velocityが面から離れる向きなら偽 [Game code 1.0.0]」。
- §15.0 終了: 「`SlopeSlideAngleEnd` **10°** 未満と推定」→「`SlopeSlideAngleEnd` **10°以下**の床（接地 かつ velocityが面へ向いているとき）[Game code 1.0.0]」。
- L2826: 「`SlopeSlideAngleEnd` 10°と推定 … [Game code推定: 角度の閾値は関数名と定数名から]」→「10°以下 [Game code 1.0.0]（§2.7の表）」。

元ソースはR15と同じ（L11444–L11526）。

### ラベル操作
- 3箇所の `[Game code推定]` → `[Game code 1.0.0]`。「どのstateがこれを使うかは [未RE]」は残す。

---

## 案R17 §10.3.1 CB refresh の60°判定と Cap Catch Pop の1回制限

### 疑問
- §10.3.1 表「**60°未満の床に接地していない**とき [Game code推定: `rs::isOnGroundLessAngle(StandAngleMin 60)` の意味は名前から]」
- 「60〜70°の急坂をRunしてもCB flagは戻らない可能性がある [要再検証]」
- 「補足 [Game code推定]: … 空中のCap Catch Popは着地・wall slide等までに1回だけ、という制限の可能性がある（判定側 `PlayerJudgeCapCatchPop` は NotDecompiled）。 [未RE]」

### 挿入先
§10.3.1 の該当箇所。

### 追記本文

```markdown
[Game code 1.0.0] `rs::isOnGroundLessAngle(a)` は「接地 かつ velocityが面へ向いている（·法線 ≤ 0） かつ 床の傾きが a 以下」（§2.7の表）。CB refresh（`clearLandLimitStandAngle`）は a = `StandAngleMin` **60°**。したがって:
- 「60°**未満**」は正確には **60°以下**。
- Run可能な角度は速さ21〜26以上で70°まで広がる（§2.7）が、60°を超える床ではRun / Wait の最初のframeに入ってもCB flagは戻らない（コード上確定。実機での確認は未）。
- 接地していても、そのframeのvelocityが面から離れる向き（上昇中など）なら refresh されない。

[Game code 1.0.0]（`PlayerJudgeCapCatchPop::judge`）Cap Catch Popの判定は「catch直後（`PlayerCounterAfterCapCatch::isCapCatch`、catchから10frame以内） かつ Cappyを装備 かつ **衝突上の接地なし** かつ **Jumpのtrigger** かつ 回数制限フラグ（下）が立っている かつ ある条件（判定が持つ別オブジェクトの問い合わせ）が偽」。回数制限フラグは `PlayerCapActionHistory` の `_39` と同じ位置のbool [Game code推定: オブジェクトの同定はoffsetの一致から] で、Cap Catch Popの最初のframeに偽にされ、`clearLandLimit` / `clearLandLimitStandAngle` / `clearWallAirLimit` で真へ戻る。よって**空中のCap Catch Popは、着地（60°以下の床でRun等）・wall slide・ledge grab等までに1回だけ**。もう1つの否定条件の正体は [未RE]。

元ソース: [re100 `rs::isOnGroundLessAngle` L11370–L11406](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L11370-L11406) / [re100 `PlayerJudgeCapCatchPop::judge` L5835–L5856](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L5835-L5856)
```

### ラベル操作
- 表の `[Game code推定: rs::isOnGroundLessAngle … 名前から]` → `[Game code 1.0.0]`、「60°未満」→「60°以下」。
- 「60〜70°の急坂 … [要再検証]」→ `[Game code 1.0.0]`（実機確認は未と書く）。
- 補足段落の `[未RE]` → 「回数制限は [Game code 1.0.0]（フラグの同定のみ [Game code推定]）」。

---

## 案R18 §8.9 CRJ の判定（`PlayerJudgeCapCatch`）

### 疑問
- MASTER L2351「…CRJになる [Game code推定: CRJ判定（`PlayerJudgeCapCatch`、decomp未実装）がこの関数を呼ぶことは LunaKit RE の関数表による]」、L2359「RE資料内で確度の表記が分かれている」

### 挿入先
L2351 の段落末尾。

### 追記本文

```markdown
[Game code 1.0.0]（Ghidra decompile）`PlayerJudgeCapCatch::judge` = `PlayerCounterAfterCapCatch::isCapCatch()` かつ `rs::isEquipCapCatched`。`reset` / `update` は空。上の「catchしたframeとその後10frame」の間にJumpを始めればCRJ、が確定する。

元ソース: [re100 `PlayerJudgeCapCatch::judge` L5794–L5832](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L5794-L5832)
```

### ラベル操作
- L2351 の `[Game code推定: CRJ判定 …]` → `[Game code 1.0.0]`。L2359 の「確度の表記が分かれている」→「1.0.0 decompileで一致を確認」。

---

## 案R19 §8.11.1 / §25.1.1 stickの再clamp（STASの√2入力）

### 疑問
- §8.11.1「STASの√2入力がcapture中の加速にどこまで効くかは、`PlayerInputFunction::getMoveInputStick` で再clampされるか次第で [未RE]」
- §25.1.1「斜め最大入力（√2）は実機で到達できない。PlayerInput側で再clampされるかは未確認」

### 挿入先
§25.1.1 の最後のbulletの直後。§8.11.1 の該当bulletは「→ §25.1.1」に書き換え。

### 追記本文

```markdown
- [Game code 1.0.0]（`PlayerInputFunction::getMoveInputStick`）この関数は**再clampしない**。`al::getLeftStick(port)` をそのまま返す（例外: 2人プレイで1本持ちJoy-Conのとき、特定の引数でXをholdしている間は0）。したがってSTASの√2はここを素通りする。
- その先の `PlayerInput::calcMoveInput`（カメラ基準の3D入力へ変換、`calcMoveInputImpl` は未解析）で長さが1に収められるかは [未RE]。収められない場合、Runの目標速度 `11r+3`（§3.1.1、`r` = 移動入力の長さをclampせずに使う）は `r = √2` で **約18.6** になり得る。Runの旋回の `k`（§3.1.2）は1で頭打ちなので影響しない。TASのlegality（§25.3）の観点で要確認。

元ソース: [re100 `PlayerInputFunction::getMoveInputStick` L5756–L5791](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L5756-L5791) / [re100 `updateNormalMove` L1408–L1441（`r` をclampせずに使う）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L1408-L1441)
```

### ラベル操作
- §8.11.1 の `[未RE]` → 「`getMoveInputStick` は再clampしない [Game code 1.0.0]。`calcMoveInput` 側は [未RE]（§25.1.1）」。

---

## 案R20 §7.1 `isSpinInput` の入力元

### 疑問
- §7.1「class自体に『消費』する処理が無いので、Spinを開始してもbufferは減らない … [Game code推定: `PlayerInput` 側の読み出しは NotDecompiled]」
- 「Wikiの『Run / Brake / Turn / Pivotへ入る最初のframeに開始』は … Run state（`PlayerStateRunHakoniwa2D3D`）側の条件で、 [未RE]」

### 挿入先
§7.1 の該当 bullet。

### 追記本文

```markdown
[Game code 1.0.0] `PlayerInput::isSpinInput()` は `SpinInputAnalyzer` の方向（CCW / CW、成立後30frame保持）が0でないかを読むだけで、読んでも消費しない。上の「Spinを開始してもbufferは減らない」は確定。

元ソース: [re100 `PlayerInput::isSpinInput` L5745–L5753](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L5745-L5753) / [master SpinInputAnalyzer.h（`mSpinDirection` の位置）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Controller/SpinInputAnalyzer.h)
```

### ラベル操作
- 「[Game code推定: `PlayerInput` 側の読み出しは NotDecompiled]」→ `[Game code 1.0.0]`。
- 「Run / Brake / Turn / Pivotへ入る最初のframeに開始」の `[未RE]` は残す（`PlayerStateRunHakoniwa2D3D` の他の関数が対象外）。

---

## 案R21 §4.9 落下距離（`getFallDistance`）

### 疑問
- §4.9「落下距離はcollider側（`PlayerColliderHakoniwa::getFallDistance`、ND）が数えるので、どこから測るか … は [未RE]」

### 結果
`getFallDistance` は collider のメンバーを1つ返すだけの getter で、値を数える処理（collider の更新）は今回の対象外。**未解決**。

### ラベル操作
- 「（`PlayerColliderHakoniwa::getFallDistance`、ND）」→「（`getFallDistance` はメンバーを返すだけ [Game code 1.0.0]。数える処理は collider 側で [未RE]）」。

---

## 案R22 §3.1 Velocity AngleのFacingへの追従

### 疑問
- §3.1「Velocity AngleはFacingに少し遅れて追従する。両者の完全な関係式はWikiでもunknown」

### 挿入先
§3.1.2 の末尾。

### 追記本文

```markdown
**Velocity AngleのFacingへの追従** [Game code推定: Runでこの経路が有効かはconstructorの設定で未確認。式自体は 1.0.0 code]: 旋回後のFacingを `F`、前frameのvelocityの向きを `u`、速さを `s` とすると、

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
```

### ラベル操作
- §3.1「両者の完全な関係式はWikiでもunknown」の後に「→ §3.1.2 [Game code推定]」を追記。

---

## 一覧表

| 案 | 節 | 内容 | 結果 | 主なラベル操作 |
|---|---|---|---|---|
| R1 | §3.1 | 加減速の式、`11r+3`、7/60、brake frameの選択、brake-on counter | 解決 | `[Game code推定: 式の形]` 削除、新§3.1.1 |
| R2 | §3.2 | 歩き加速の式 = `calcAccelRate` の平均加速モード（40fで14） | 解決 | `[要code確認]`/`[未RE]` → 一致 |
| R3 | §3.4 | coyote中の −7 定速・7/60（式確定）、縁で速さ保存 | 部分解決（6f・n−1は対象外） | 表2行を `[Game code 1.0.0]` |
| R4 | §3.1 / §6.5 | Run中の旋回: 6.5〜8.5、`22.5−v`、1/20・1/5、0.5°、`k`、振動 | 解決 | 新§3.1.2、§6.5のRun `[未RE]` 解消 |
| R5 | §3.1 | RunAfterTurn上限 = clamp(Brake開始時の速さ,14,17)、30f | 解決（差異） | 差異を追記 |
| R6 | §3.1 | Ice: 0.233・0.1167・brakeなし・旋回定数 | 部分解決（横成分の細部） | 新§3.1.3 |
| R7 | §3.1 | 下り坂で上限 +15×h、上りで減らない | 部分解決（Runでの有効化は推定） | `[Game code推定]` のまま |
| R8 | §3.11 | Braking: 95°（stick回転≤1°/fr時のみ）、1.4、11f、Turn、13f | 部分解決（Turn anim長・deep閾値） | 新本文、re-todo更新 |
| R9 | §3.11 | Sideflip: nerve別条件、QuickTurn trigger、最低速度、"apparently" | 部分解決（deep閾値・Jump判定の同定） | 既存推定に「差異」 |
| R10 | §6.1 | Pivot: n/10回転、5° snap、最大10f、速さ保持、終了時に向け直し | 解決 | §6冒頭 `[未RE]` 解消 |
| R11 | §6.2 | Moving Pivot: −1.4・向き不変・保持・shift | 解決 | 新本文 |
| R12 | §6.3〜6.5 | TurnControlの式を1.0.0で照合、`≥` 確定 | 解決 | Wip/要再検証 → `[Game code 1.0.0]` |
| R13 | §6.3 | 地上にQuickturn（25°/fr）は無い | 解決 | `[未RE]` 削除 |
| R14 | §15.2 | Run側はvYを捨て水平の大きさを保存。増分はcollider側 | 部分解決 | `[未RE]` を縮小 |
| R15 | §2.7 / L986 | `isJustLand`・`calcGroundNormalOrGravityDir`・角度判定の共通形 | 解決（collider 70°は残る） | `[Game code推定]` → 1.0.0 |
| R16 | §15.0 / L2826 | slide開始 >26°、終了 ≤10° | 解決 | `[Game code推定]` → 1.0.0 |
| R17 | §10.3.1 | CB refreshは60°以下・velocity条件、Cap Catch Popは1回/空中 | 部分解決（否定条件1つ） | `[Game code推定]`/`[未RE]` を更新 |
| R18 | §8.9 | `PlayerJudgeCapCatch` = isCapCatch ∧ isEquipCapCatched | 解決 | `[Game code推定]` → 1.0.0 |
| R19 | §8.11.1 / §25.1.1 | `getMoveInputStick` は再clampしない。√2で `11r+3` ≈ 18.6 の可能性 | 部分解決（`calcMoveInput` 未） | `[未RE]` を縮小 |
| R20 | §7.1 | `isSpinInput` = 方向≠0（消費しない） | 部分解決（開始frameの条件は未） | `[Game code推定]` → 1.0.0 |
| R21 | §4.9 | `getFallDistance` はgetterのみ | 未解決 | 注記のみ |
| R22 | §3.1 | Velocity AngleのFacing追従式（横成分30〜90%保持） | 部分解決（Runでの有効化は推定） | `[Game code推定]` |

**集計: 解決 11 / 部分解決 10 / 未解決 1**（計22件）

---

## `research/re-todo.md` の更新案

### 「Ghidraでまとめて解析する関数」表（L24・L29）
- `run` 行・`judge` 行に「1.0.0 decompile済み（`re100_all.c`、618613e）。反映案 `research/pending/proposal-ghidra-run-judge.md`」を追記。

### 優先度表の行の更新
| 行（現L番号） | 更新案 |
|---|---|
| L102 地上の加減速・旋回 | 状態を「**解決**（§3.1.1・§3.1.2・§3.2、§6.5の `≥` 確定）。残り: Runでの `PlayerActionGroundMoveControl` の設定bool（constructor、`PlayerStateRunHakoniwa` ctor）」へ。Wiki列「95°、1.4、11f、13f」→「一致（13fのTurn animation長のみ未）」 |
| L112 Sideflipの条件 | 「**ほぼ解決**（§3.11: nerve別の条件、QuickTurn triggerの立て方、最低速度）。残り: `PlayerInput::isMoveDeepDown`（`0x44c3dc`）の閾値、`PlayerStateRunHakoniwa2D3D::tryTurnJump` に渡る判定の正体」 |
| L113 fall stun・LJ前coyote | `getFallDistance` はgetterのみと追記。落下距離を数える処理は collider 側（`collider` グループ）へ |
| L115 CB flagの残り | 「Cap Catch Pop の1回制限は解決（§10.3.1）。`PlayerJudgeCapCatchPop` のもう1つの否定条件（判定が持つ別オブジェクトの問い合わせ）は未」 |
| L118 Spinの開始タイミング | 「`isSpinInput` は解決（方向≠0、消費しない）。開始frameの条件は `PlayerStateRunHakoniwa2D3D` の他の関数（update / exe）が必要」 |
| L131 `exeFall` の trigger 1/2 | `isLandGroundRunAngle` は「接地 ∧ velocity·法線 ≤ 0 ∧ 速度依存の走れる角度」と確定、と追記 |
| L139 Jumpfire / Vaultfire | 「Run側（`alongVectorNormalH`・`appear`・`updateNormalAndSnap`）は解決: vYを捨て水平の大きさを保存。増分は衝突処理側 → `collider` グループ（`PlayerCollider::calcResultVec` 等）と `rs::calcGroundNormalExceptJustLandOrGravityDir`」 |
| L141 坂・姿勢の判定関数の閾値 | 「`isOnGroundSlopeSlideStart`（>26°）/ `End`（≤10°）/ `isOnGroundLessAngle` は解決。`rs::slerpUpFront`・`al::addVectorLimit` は `roll` グループ側で」 |

### 新しく追加する行
| 項目 | 節 | 対象 | 状態 |
|---|---|---|---|
| Run用 `PlayerActionGroundMoveControl` の設定bool（移動方向をFacingにする / 平均加速 / velocity追従 / 坂の加算 / 接地しないframeの下方raycast） | §3.1.1、§3.1.2、§3.4 | `PlayerActionGroundMoveControl` ctor、`PlayerStateRunHakoniwa` ctor | 効果は解決、Runで有効かは推定 |
| `PlayerInput::isMoveDeepDown` の閾値（Brake→Turn、Sideflip、QuickTurn trigger） | §3.11 | `PlayerInput::isMoveDeepDown`（`0x44c3dc`、160B） | 未 |
| `PlayerInput::calcMoveInput` / `calcMoveInputImpl` が長さを1に収めるか（STAS √2 で Run目標 ≈18.6） | §25.1.1、§3.1.1 | `PlayerInput::calcMoveInput` | 未（`getMoveInputStick` は再clampしないと確認済み） |
| `rs::moveBrakeRun`（Brake / Turn中の減速 1.4 と、RunAfterTurn上限に保存する速さが減速前か後か） | §3.1、§3.11 | `rs::moveBrakeRun` | 未 |
| Turn animation（`Turn`）の長さ（13f = Brake 6f + anim） | §3.11 | romfs のanimation data | 未 |
| `exeRun` で Brake に入る速さの getter（`RunBorderSpeed` と推定） | §3.11 | `exeRun` の該当命令（Ghidraが定数をシンボル名に置換して読めない） | 推定 |
```
