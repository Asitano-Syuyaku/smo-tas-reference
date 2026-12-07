# OdysseyDecomp未マージPR（collision系）→ MASTER反映案

対象: PR #1404（Implement Library/Collision）、PR #1201（DynamicCollisionKeeper）、作業ブランチ `Collider`。比較先は decomp master `696db2f`。MASTERは編集していない（この文書は案だけ）。

リンクの基点: `https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/`（以下 `PRS/`）、master decompは `https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/`（以下 `ODM/`）。本文に貼るときは完全なURLに展開する。

---

## 0. PR・ブランチの状態

| 対象 | CI（`pr.json` の `statusCheckRollup`） | 関数の状態（`pr.diff` の `data/file_list.yml`） | 本文での表記 |
|---|---|---|---|
| PR #1404 Library/Collision（psyGamer, head `a3dcb4a6b2`） | **compile_verify・nixos_verify・test_compile・custom-lint が FAILURE**（clang-format 等は SUCCESS） | NotDecompiled → Matching 287、**NonMatchingMinor 12、NonMatchingMajor 7** | Matchingの関数は `[Decomp PR #1404 / Matching・CI失敗]`、それ以外は `[Decomp PR #1404 / NonMatching]` + [要再検証] |
| PR #1201 DynamicCollisionKeeper（guymakinggames, head `0fab050ed5`） | すべて SUCCESS | 13関数すべて Matching | `[Decomp PR #1201 / Matching]` |
| ブランチ `Collider`（MonsterDruide1, `c4e882f9c7`, 2025-12-12 "work on collider"） | CIなし・file_list差分なし | 不明（`// TODO: cleanup` が残る作業途中） | 本文の根拠には使わず、PR #1404 の独立した裏付けとしてだけ使う |

PR #1404 で NonMatching のまま残っている関数（数値・条件には [要再検証]）:

- NonMatchingMinor: `al::Collider::collide`、`Collider::obtainMomentFixReaction`、`alCollisionUtil::checkStrikeSphereMove`、`alKCollisionFunc::calcSphereHitPos` / `calcDiskHitPos`、`KCollisionServer::calcPosLocal` / `checkSphere` / `KCHitSphere` / `checkSphereForPlayer` / `KCHitSphereForPlayer` / `searchPrismMinMax` / `isParallelNormal`
- NonMatchingMajor: `CollisionPartsKeeperOctree` のコンストラクタ、`KCollisionServer::isNanPrism` / `checkArrow` / `checkDisk` / `KCHitDisk` / `searchPrismDisk` / `KCHitDisc`

Matching の主なもの: `isWallPolygon` / `isFloorPolygon` / `isFloorPolygonCos` / `isCeilingPolygon` / `calcPolygonType`、`Collider` の `preCollide` / `findCollidePos` / `storeContactPlane` / `calcMovePowerByContact` / `getRecentOnGroundNormal` / コンストラクタ、`CollisionParts` の `updateMtx` / `makeEqualScale` / `checkStrikeSphere(ForPlayer)` / `calcForceMovePower`、`CollisionPartsKeeperOctree::movement` ほか、`CollisionDirector` のコンストラクタ・`execute`、`al::calcForceMovePower(ExceptNormal)`、`KCollisionServer::checkPoint`。

`src/Player/` 配下の変更（`PlayerJudgeWallKeep`・`PlayerCeilingCheck`・`PlayerRecoverySafetyPoint`・`PlayerExternalVelocity`・`CollidedShapeResult` など）は include とヘッダー型の付け替えだけで、挙動の変更はない（masterとの差分 2〜26行）。**MarioのPlayerCollider本体（`collide` / `moveCollide` / `findCollidePos` / `calcResultVec*`）はPR・ブランチのどちらにも実装が無い。**

---

## 1. 床・壁・天井の分類（PR #1404, Angle）

### 案1-1 (b)+(a) 面の分類は「上方向から70°」と「110°」で切る（§2.7）

- **挿入先:** §2.7 の表の最終行「| 地面法線 | 複数接触点の**平均法線**。壁・天井は接触面そのものの面法線 |」の直後に段落を追加。同節の「**走れる/立てる坂の角度は速度依存**」の段落の末尾にも1文追加。
- **追記本文（表の後）:**

> **面の種類（床・壁・天井）の分け方** [Decomp PR #1404 / Matching・CI失敗]（`al::calcPolygonType` / `isFloorPolygon` / `isWallPolygon` / `isCeilingPolygon`）: 三角形の面法線 n と重力方向 g（下向き単位ベクトル）の内積 `c = n·g` で決まる。
>
> | 種類 | 条件 | 上方向との角度で言うと |
> |---|---|---|
> | 壁 | `|c| < 0.34202015`（= cos 70°） | 70°より急で110°より緩い面 |
> | 床 | 上でなく `c < 0` | 70°以下（ちょうど70°は床） |
> | 天井 | 上でなく `c ≥ 0` | 110°以上（下向きの面） |
> | なし | 法線がほぼ0 | — |
>
> `TriangleFilterGroundOnly` / `IgnoreGround` / `WallOnly`（床だけ・床以外・壁だけを当てる三角形フィルタ）も同じ判定を使う。しゃがみからの立ち上がり判定 `PlayerCeilingCheck::update`（master、Matching）は `isCeilingPolygon` を通った面だけを天井として数えるので、**70°〜110°の壁はしゃがみ解除を妨げない** [Game code 1.0.0]。
> MarioのPlayerCollider自体が接地・壁・天井を同じ70°/110°で分けているかは、PlayerCollider本体が未実装のため [未RE]（汎用actorの `al::Collider` はこの関数で分ける、案4-1）。
>
> 元ソース: [Angle.cpp L7–L55](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/Angle.cpp#L7-L55) / [TriangleFilter.cpp L8–L18](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/TriangleFilter.cpp#L8-L18) / [master PlayerCeilingCheck.cpp L18–L72](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerCeilingCheck.cpp#L18-L72)

- **追記本文（坂角度の段落末尾）:**

> [Decomp PR #1404 / Matching・CI失敗] 最後の `isFloorPolygonCos(n, g, cos(deg))` は「`-n·g ≥ cos(deg)`」に加えて「床の分類（上記、70°以下）」も要求する。したがって **`StandAngleMax` を70°より大きくしても、70°を超える面は床として扱われない**（70°がこの判定の上限）。

- **ラベル操作:** §2.7 冒頭の `[Game code 1.0.0]` はそのまま。坂角度コードブロックの `al::isFloorPolygonCos` に `RE裏付け: 一致（Decomp PR #1404。床の分類も同時に要求）` を付ける。
- 参考（本文には入れない）: `al::calcTriangleColorByAngle`（Matching）はデバッグ表示用の色分けで、上方向との角度 60°未満 緑 / 60〜79.5° シアン / 79.5〜110° 青 / 110°超 マゼンタ。Collision View の配色を合わせるときに使える（[Angle.cpp L57–L72](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/Angle.cpp#L57-L72)）。

---

## 2. 動く当たり判定（CollisionParts）と足場の移動量

### 案2-1 (b) 「動いている部品」の定義と足場の移動量（§20.7）

- **挿入先:** §20.7 の箇条書き「**可動部品はoctreeから一時的に外れて再挿入される**…」の直前に新しい箇条を追加。
- **追記本文:**

> - **「動いている」の判定と1 frameの移動量** [Decomp PR #1404 / Matching・CI失敗]（`CollisionParts::updateMtx` / `isMoving` / `calcForceMovePower`）: 部品は毎frame、同期先の行列と現在の行列を全12要素で比べる。違えば「前frameの行列」を保存して新しい行列に替え、静止カウンタを0にする。同じならカウンタを+1する。**`isMoving()` は静止カウンタが0のframe（行列が変わったframe）か、常時動く印（`mIsMoving`）があるときだけ真**。
>   足場の移動量は「その点を前frameの足場ローカル座標に置き、今frameの行列で戻した位置 − 元の位置」:
>   ```cpp
>   movePower = BaseMtx * (PrevBaseInvMtx * pos) - pos;   // 平行移動と回転の両方を含む
>   ```
>   `forceResetAllMtxAndSetUpdateMtxOneTime`（行列の強制書き換え）は前frameの行列も同じ値に揃えるので、**その書き換えでは「動いた」扱いにならず、移動量も0**（瞬間移動する部品は乗っている物を運ばない・押し出しの掃引もしない）。
> - **動いている部品との判定** [Decomp PR #1404 / Matching・CI失敗]（`CollisionParts::checkStrikeSphere` / `checkStrikeSphereForPlayer`）: 動いている部品に対しては、球を部品のローカル座標で「前frameの位置 → 今frameの位置」へ刻み幅 `min(0.9 × 半径, 35)`（ローカル座標の長さ）で動かしながら調べ、最初に当たった刻みで止める。そのとき「部品がまだ動く残り」を面法線方向へ射影したもの（`movingReaction`）が当たり情報に付く。汎用版は「動く向きと面法線の内積 > 0 の面（背面）」を最後の刻み以外で除外するが、**Player版（`ForPlayer`）はこの除外をせず、呼び出し側の移動方向も足さない**。
>
> 元ソース: [CollisionParts.cpp L256–L284（updateMtx）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/CollisionParts.cpp#L256-L284) / [L235–L245（強制書き換え）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/CollisionParts.cpp#L235-L245) / [L345–L392（checkStrikeSphere）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/CollisionParts.cpp#L345-L392) / [L482–L529（ForPlayer）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/CollisionParts.cpp#L482-L529) / [L633–L641（calcForceMovePower）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/CollisionParts.cpp#L633-L641) / [L657–L665（背面除外フィルタ）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/CollisionParts.cpp#L657-L665) / [CollisionParts.h L122–L126](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/CollisionParts.h#L122-L126)

- **ラベル操作:** 新規。MarioがPlayer版を使うことは名前からの [Game code推定]（PlayerCollider本体は未実装）と1文添える。

### 案2-2 (a)+(b) Octreeの再挿入は同じ呼び出しの中で終わる（§20.7 の [未RE] を部分解消）

- **挿入先:** §20.7「**可動部品はoctreeから一時的に外れて再挿入される**: … 再挿入待ちの間に検索から漏れるかは未計測。 [未RE]」を次で置き換え。
- **追記本文:**

> - **可動部品の付け替え** [Decomp PR #1404 / Matching・CI失敗]（`CollisionPartsKeeperOctree::movement`）: `movement` は (1) 全節をたどって各部品の行列を更新し（`updateCollisionParts`、案2-1）、**動いていて今の節の箱に境界球が収まらなくなった部品**を退避listへ移し、(2) **同じ `movement` の中で**退避listの部品をrootから入れ直す（無効な部品は外す）。したがって `movement` の後に検索から漏れている部品は無い。`movement` は `CollisionDirector::execute` から毎回呼ばれる。行列の同期（`syncMtx`）・この更新・各actorの衝突計算の順序（同じframeで足場の新しい位置を見るか）は [未RE]。
> - Octreeの設定は `CollisionPartsKeeperOctree(節の上限 256, 深さ 8, 最小の箱 1000)`。子の箱は親と同じ大きさで中心を1/4ずらした「loose octree」で、`節の深さ+1 < 8` かつ `箱の辺 ≥ 2×1000` のときだけ子へ下りる。部品は「中心の座標で選んだ子の箱に境界球が丸ごと収まる」限り深く入る。
> - 当たり情報の上限: 球・矢印・円盤の検索結果は各 **512件**、`al::Collider` 用の作業配列は **64件**。満杯になると残りの部品は調べない。
>
> RE裏付け: 一致（深さ上限8、子の箱と検索球が重なる節だけをたどる、special purpose付き・無効な部品の除外）。補足: special purpose付きの部品が除外されるのは**検索に部品フィルタが付いていないときだけ**。「境界球が遠い部品を飛ばす」判定（`isFarAway`）は球ではなく**軸ごとの距離**（|dx|, |dy|, |dz| のどれかが `境界球半径 + 検索半径` を超えたら除外）。球の判定でも `L ≤ 0` のprismは使わず、同じprismを2回数えない。
>
> 元ソース: [CollisionPartsKeeperOctree.cpp L111–L162](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/CollisionPartsKeeperOctree.cpp#L111-L162) / [L282–L329](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/CollisionPartsKeeperOctree.cpp#L282-L329) / [CollisionDirector.cpp L13–L33, L168–L171](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/CollisionDirector.cpp#L13-L33) / [CollisionPartsCheck.cpp L61–L81, L158–L179](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/CollisionPartsCheck.cpp#L61-L81) / [CollisionUtil.cpp L510–L540](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/CollisionUtil.cpp#L510-L540) / [KCollisionServer.cpp L304–L408](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/KCollisionServer.cpp#L304-L408)

- **ラベル操作:** §20.7 の `[未RE]`（再挿入待ちの漏れ）を外し、「同期・更新・衝突計算の順序」を新しい `[未RE]` として残す。§20.7 冒頭の `[Game code 1.3.0]` に「1.0.0は Decomp PR #1404 で同じ構造を確認」と併記。Octreeのコンストラクタ自体は NonMatchingMajor だが、引数 (256, 8, 1000) は Matching の `CollisionDirector` コンストラクタ側の値。

### 案2-3 (b)+(c) Marioの足場慣性（§5.5.2、§2.6）

- **挿入先:** §5.5.2 の「[Game code推定] 観測された約0.7×は…未確定。 [未RE]」の直前に段落を追加。§2.6 の表「| 2 | 外力・割り込み | 外力（moving platformの慣性等）の更新…」に注を1つ。
- **追記本文（§5.5.2）:**

> [Game code 1.0.0]（master `PlayerExternalVelocity`、Matching）+ [Decomp PR #1404 / Matching・CI失敗]（`al::calcForceMovePowerExceptNormal`）: Marioの外力のうち「足場の慣性」は次のように動く。
> - **接地中**（`rs::isOnGround`）は毎frame、接地している部品の接地点での1 frameの移動量（案2-1の式）を記録するだけで、外力には足さない。足場が動いていなければ0。移動量が地面から離れる向き（地面法線との内積 > 0、例: 上昇する足場）なら**法線方向の成分を除く**。
> - **空中に出た最初のframe**、事前に `requestApplyLastGroundInertia` が呼ばれていれば（猶予1）、記録した移動量をそのまま外力として1 frameだけ足す。猶予は空中frameごとに1減り、0なら記録を捨てる。つまり**足場の移動量が外力として残るのは離陸後1 frameだけ**。
> - `cancelAndFeedbackLastGroundInertia(actor, strength, isFrontOnly)` はこの1 frame分の外力を取り消し、重力に垂直な成分 × `strength` をvelocityに足す。`isFrontOnly` なら更に `max(0, dot(水平Facing, 慣性の水平向き))` を掛ける（Facingと逆向きの慣性は入らない）。
>
> ```cpp
> // PlayerExternalVelocity::cancelAndFeedbackLastGroundInertia（要約）
> inertia = verticalize(lastGroundInertia, gravity);
> if (isFrontOnly) strength *= max(dot(frontH, normalize(inertia)), 0);
> velocity += strength * inertia;
> ```
>
> どのstateがこの2関数を `JumpInertiaRate`（0.7）で呼ぶかは、呼び出し側（`PlayerActionFunction` 等）が未実装で [未RE]。観測の約0.7×が `strength = JumpInertiaRate` の結果なら、同方向（Facing側）だけに効く `isFrontOnly` の有無で逆方向・横方向の結果が変わる [Game code推定]。
>
> 元ソース: [master PlayerExternalVelocity.cpp L38–L63](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerExternalVelocity.cpp#L38-L63) / [L65–L105（update）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerExternalVelocity.cpp#L65-L105) / [L135–L153（updateLastGroundForce）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerExternalVelocity.cpp#L135-L153) / [PR #1404 CollisionUtil.cpp L175–L188](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/CollisionUtil.cpp#L175-L188)

- **追記本文（§2.6 表の注）:**

> 注: 接地中に足場に運ばれる移動は `PlayerExternalVelocity` の外力には入らない（接地中は記録だけ、上記§5.5.2）。接地中の運搬は衝突計算側（`PlayerCollider::calcMovePowerByContact`、未実装）で行われると推定 [Game code推定]（汎用actorの `al::Collider` では衝突計算の最初に足場の移動量を足す、案4-1）。

- **ラベル操作:** §5.5.2 の `[未RE]` は「呼び出し側とstrength」に絞って残す。§2.6 の「外力（moving platformの慣性等）」は、空中1 frameの慣性・ExternalForce・Area速度のことと読めるよう注で限定（既存文は消さない）。

### 案2-4 (b) 非一様scaleのobjectの当たり判定は均一scaleに直される（§20.6）

- **挿入先:** §20.6 冒頭「地形（KCL）ではなく、objectの当たり判定が見た目と別に残る例。」の直後。
- **追記本文:**

> **scaleによる見た目と当たり判定のずれ（一般則）** [Decomp PR #1404 / Matching・CI失敗]（`CollisionParts::makeEqualScale`）+ [Game code 1.0.0]（master `initActorCollisionWithFilePtr`、Matching）: 当たり判定の行列は常に**3軸同じscale**に直される。3軸のscaleがほぼ同じならそのまま。違う場合、通常のactor初期化（`initActorCollisionWithFilePtr`）が設定する `Average` では **3軸の平均scale** に揃える（`setForceCollisionScaleOne` を呼ぶactorは scale 1 に揃える）。したがって**配置で縦横比を変えたobjectは、見た目と当たり判定の大きさが一致しない**（伸ばした軸では判定が見た目より小さく、縮めた軸では大きい）。境界球の半径も揃えたscaleで計算される。どのobjectが非一様scaleで配置されているかは [未RE]（romfsの配置データ依存）。
>
> 元ソース: [CollisionParts.cpp L170–L205](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/CollisionParts.cpp#L170-L205) / [master ActorInitFunction.cpp L587–L592](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/LiveActor/ActorInitFunction.cpp#L587-L592)

- **ラベル操作:** 新規。PRコードの `None` 分岐は scale 用の係数を初期化しないまま使っており未完成に見える（`Average` / `One` の分岐は問題ない）ので、`None` の挙動は書かない。

---

## 3. KCL三角形と球の当たり方（PR #1404, KCollisionServer、NonMatching）

### 案3-1 (b) 面・辺・角の当たり判定と押し出し量（§20.7 に追記）

- **挿入先:** §20.7 の「**prismから三角形を戻す式**（`calcPosLocal`）…」の箇条の後（`元ソース:` 行の前）。
- **追記本文:**

> - **球とprismの当たり方** [Decomp PR #1404 / NonMatching]（`KCollisionServer::KCHitSphere`、NonMatchingMinor）[要再検証]: 球の中心をprismの頂点Aからの相対位置 p として、3本の辺法線への距離 `e1 = p·N1`、`e2 = p·N2`、`e3 = p·N3 − L` と、面からの高さ `h = p·F` を求める。どれかの `e ≥ 半径 r` なら外れ。めり込み量の初期値は `r − h`（負なら外れ）。
>   - 中心が三角形の内側（3つの e がすべて0以下）なら**面**に当たる。
>   - 一番外に出ている辺 `e` について、隣の辺との角度から**辺**か**角**かを決める。辺は **`e ≤ h` のとき（中心が辺の外側へ出ている量より面からの高さの方が大きい = 辺から面側へ45°以内）だけ**当たり、めり込み量は `sqrt(r² − e²) − h`。角は角までの水平距離 `d` が `d < r` かつ `d × √2/2 ≤ h` のときだけ当たり、めり込み量は `sqrt(r² − d²) − h`。
>   - つまり、**中心が面の高さより低い位置から辺・角に横から近づいた球は、その三角形に当たらない**（その場合は隣の壁など別の三角形が受け持つ）。
>   - 押し出しベクトルは2種類ある（master `SphereHitInfo::calcFixVectorNormal` / `calcFixVector`、Matching）: 面法線方向へめり込み量だけ押すもの、または辺・角の当たりでは「当たった点 → 球の中心」の向きへ `(F × めり込み量)·向き` だけ押すもの。汎用actorがどちらを使うかは案4-1（床は常に前者）。
> - **面に当たる条件と `thickness`**: 面の当たりは、めり込み量をKCL headerの `thickness × 部品のscale` と比べて決まるが、PRのコードは「めり込み量 > thickness」で当たりとしており、点の判定 `checkPoint`（Matching、「0 ≤ 面の下への深さ ≤ thickness」で当たり）と比較の向きが逆に見える。PR自身も「この比較の命令の順序が違う」とコメントしている。**面の当たりの深さ上限は未確定** [要再検証]。
> - `KCHitSphereForPlayer` / `checkSphereForPlayer` のPRコードは、汎用版と**一字一句同じ処理**（関数サイズも 1252 B で同じ、`checkSphere` 1204 B に対し `checkSphereForPlayer` 1196 B）。Player専用の違いがあるかは、NonMatchingのため未確定 [要再検証]。
>
> 元ソース: [KCollisionServer.cpp L11–L18（checkHitFace）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/KCollisionServer.cpp#L11-L18) / [L214–L277（checkPoint、Matching）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/KCollisionServer.cpp#L214-L277) / [L441–L607（KCHitSphere）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/KCollisionServer.cpp#L441-L607) / [L927–L1202（ForPlayer版）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/KCollisionServer.cpp#L927-L1202) / [master CollisionPartsTriangle.cpp L240–L270（押し出しベクトル）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Collision/CollisionPartsTriangle.cpp#L240-L270)

- **ラベル操作:** 新規、全体に [要再検証]。
- **研究メモ（本文には入れない）:** 辺の当たりのめり込み量 `sqrt(r² − e²) − h` は、ledgeの角で球が上へ押し出される量の形をしており、§21 Upwarp の「角度・距離で最大upwarpが変わる」表と関係する可能性がある。ただしMarioの押し出し合成（`PlayerCollider::calcResultVec*`）が未実装で、Marioの球の半径・配置も未確認なので、§21には書かない [推定]。

---

## 4. 汎用actorの衝突処理（al::Collider）

### 案4-1 (b) 新節 §20.8「汎用actorの衝突処理（al::Collider, 1.0.0 code）」

- **挿入先:** §20.7 の後、§21 の前に新節（既存番号の枝番を避けるなら「§20.7.1」でもよい）。
- **追記本文:**

> ### 20.8 汎用actorの衝突処理（al::Collider, 1.0.0 code）
>
> Mario本体は別クラス `PlayerCollider`（未実装、§17冒頭）を使う。ここは敵・objectなど**LiveActor共通のcollider**（`al::isOnGround(actor)`・`al::isCollidedWall(actor)` 等が結果を読む）。capture中の各actorがどちらを使うかはactorごとで [未RE]。Cappyは `PlayerColliderHackCap` で、これとも別。
>
> [Decomp PR #1404] 分岐・ループは `preCollide` / `findCollidePos` / `storeContactPlane` / `calcMovePowerByContact` が Matching・CI失敗、全体をまとめる `collide` と押し出しを合成する `obtainMomentFixReaction` は NonMatchingMinor（命令順・レジスタの違いとPRは説明）[要再検証]。作業ブランチ `Collider`（別の作者の独立した実装）も同じ刻み幅・同じループになっている。
>
> 1回の `collide(velocity)` の流れ:
>
> | 順 | 処理 | 内容 |
> |---|---|---|
> | 1 | 足場の移動量 | 前回の接地面が動く部品なら、その1 frameの移動量（§20.7、案2-1の式）を求める。地面から離れる向きなら法線成分を除く |
> | 2 | 前処理の掃引（`preCollide`） | **前回の衝突後の位置 → 今の判定位置（actorの現在位置 + 足場の移動量）** を刻みながら当て、めり込みを押し出す。setTrans等で位置を書き換えた分もここで掃引される |
> | 3 | 本体の掃引（`findCollidePos`） | velocity分を刻み幅 **`min(0.9 × 半径, 35)`** で進め、**最初に何かに当たった刻みで止まる** |
> | 4 | 押し出しと滑り | 当たった面すべての押し出しを合成して位置に足す。残りの移動から押し出し方向へ食い込む成分を除き、**残りの移動がもとのvelocityと逆向き（内積 < 0）なら終了**、そうでなければ残りを再び掃引（3へ） |
> | 5 | 接触面の記録 | 床・壁・天井（§2.7の70°/110°分類）ごとに、**めり込み量が最大の1枚**をその種類の接触面にする |
>
> - 戻り値は「位置の変化量」だけで、**velocityは書き換えない**（§2.6のMarioと同じ形）。何にも当たらなければ `位置の変化 = (preCollide後の位置 − 判定位置) + velocity`。
> - **押し出しの合成**: 面ごとの押し出しベクトルを、**軸ごとに「正の最大値 + 負の最小値」** で合成する（和ではない）。同じ向きに押す面が何枚あっても、その軸の押し出しは一番大きい1枚分。**床の分類の面は、辺・角の当たりでも常に面法線方向へ押す**（例外flag `mIsDisableGroundNormalCheck` はPRで「常にfalseに見える」とされる）。壁・天井の分類の面は、同じ分類の面に1枚でも「面」で当たっていれば面法線方向、そうでなければ辺・角の当たりは「当たった点 → 中心」の向きへ押す。動く部品の押し返し（`movingReaction`）は、押し出しと同じ向き（内積 ≥ 0）のときだけ同じ合成に加わる。
> - 接触なしの距離は **−99999**（MarioのPlayerColliderは −100000、§24.9。別クラス）。
> - 接地の法線の猶予: `getRecentOnGroundNormal(coyoteTime)` は接地中は接地面の法線、離れてから `coyoteTime` frame以内は最後の接地面の法線、それ以降は (0, 1, 0) を返す。
> - 1回に覚えられる当たり面は64枚（`CollisionDirector` の共有配列）。超えた分は押し出しに入らない。
>
> ```cpp
> // al::Collider::collide（要約）
> step = min(0.9 * radius, 35);
> preCollide(prevPos -> checkPos + platformMove);            // 前回位置からの掃引
> if (!findCollidePos(pos -> pos + velocity, step)) return pos - checkPos + velocity;
> do {
>     fix  = combine(axis-wise max + min of each plane's push);
>     pos += fix;
>     remain -= min(dot(remain, dir(fix)), 0) * dir(fix);   // 押し出し方向へ食い込む成分を除く
>     if (dot(velocity, remain) < 0) break;
> } while (findCollidePos(pos -> pos + remain, step) && !done);
> ```
>
> 元ソース: [Collider.cpp L115–L143](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/Collider.cpp#L115-L143) / [L183–L274（合成・接触面）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/Collider.cpp#L183-L274) / [L277–L376（collide）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/Collider.cpp#L277-L376) / [L378–L462（preCollide・findCollidePos）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/Collider.cpp#L378-L462) / [SphereInterpolator.cpp L5–L37（刻み）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1404/files/lib/al/Library/Collision/SphereInterpolator.cpp#L5-L37) / [ブランチ Collider.cpp L304–L395（独立実装）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/branch-Collider/files/lib/al/Library/Collision/Collider.cpp#L304-L395)

- **刻みの意味（本文に入れてよい補足）:** 刻みは「移動距離 + 半径の変化」を `step` で割った割合で進む（`SphereInterpolator`、master でも Matching）。1刻みが半径の0.9倍以下なので、**汎用actorは1刻みで自分の半径より薄い壁を飛び越えない**。ただし刻みの上限35は半径に関係なく効く。
- **ラベル操作:** 新節。§2.7 の「地面法線 = 平均法線」はMario（PlayerCollider）の記述なので変えない。汎用actorは「最大めり込みの1枚」で、Marioと違う点を新節側に明記済み。

### 案4-2 (b) Marioの衝突について分かったこと・残ること（§17・§18・§19・§20・§21 冒頭の [未RE] 注記）

- **挿入先:** §17 冒頭（と同文の §18 末尾、§19・§20・§21 冒頭）の「[未RE] 本章の現象（collisionの押し戻し・skew・clip）に関わる `PlayerCollider::collide` / `calcResultVec*`、地形collision（`CollisionParts` / Octree）はRE資料では未解析（データ構造だけは1.3.0 codeで判明、§20.7）。」を次で置き換え（5か所とも同じ文）。
- **追記本文:**

> [未RE] Marioの押し戻し本体 `PlayerCollider::collide` / `moveCollide` / `findCollidePos` / `calcResultVec*` は、1.0.0 decomp（master・未マージPRとも）で未実装。地形側（`CollisionParts` / Octree / KCLの三角形判定）と汎用actorのcollider（`al::Collider`）は Decomp PR #1404 で読めるようになった（§2.7、§20.7、§20.8）。Marioについて今分かっているのは次のとおり:
> - [Game code 1.0.0]（master、Matching）Marioの掃引は `SpherePoseInterpolator` を使う: 位置・半径に加えて**姿勢（quaternion）も刻みごとに slerp で補間**する（汎用actorの `SphereInterpolator` は位置と半径だけ）。PlayerColliderは複数の形（`CollisionShapeKeeper`、球・矢印・円盤）を持つ。刻み幅と、姿勢の補間が当たり判定の形の回転にどう効くかは [未RE]。Skew・RCCで「姿勢の急変」が効くという §19.3 の観測と関係する可能性がある [推定]。
> - [Game code推定] Marioの地形判定は Player専用の `checkStrikeSphereForPlayer` 系を使う（名前から。PlayerCollider本体が未実装のため未確認）。Player版は動く部品の背面除外をしない（§20.7）。
> - PlayerColliderには壁の縁の判定モード（`setWallBorderCheckTypeNone` / `NoFace` / `All`）、高速移動用の衝突エリア（`mIsInFastMoveCollisionArea`）、押し出し方向の制限（`onCutCollideAffectDir`）、動く部品の補正（`validateCorrectMovePartsCheck`）がある。どれもseam・ledge・clipに効きそうだが中身は [未RE]。
>
> — 元ソース: [master PlayerCollider.h L19–L54, L81–L91](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerCollider.h#L19-L54) / [master KCollisionServer.cpp L66–L116（SpherePoseInterpolator）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Collision/KCollisionServer.cpp#L66-L116) / [LunaKit RE `re-batch2/player-physics/README.md`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/player-physics/README.md) 「未解決」

- **ラベル操作:** `[未RE]` は残す（対象をPlayerCollider本体に絞る）。`research/re-todo.md` の「collision・skew・clip | … | `PlayerCollider::collide`、`calcResultVec*`、CollisionParts / Octree | 未解析」は、「CollisionParts / Octree / KCL / al::Collider は Decomp PR #1404（CI失敗、KCL判定はNonMatching）。PlayerCollider本体は未実装」に更新する案。

---

## 5. PR #1201 とブランチ `Collider`

### 案5-1 (a)（本文変更なし）PR #1201 の `DynamicCollisionKeeper` は中身が空

- [Decomp PR #1201 / Matching] `DynamicCollisionKeeper` は collision部品の管理（`ICollisionPartsKeeper`）の形をしているが、**点・球・矢印・円盤・Player用球のすべての判定が常に0件を返し**、`movement` / 部品の追加・接続・切断 / 球での検索も何もしない（各関数 4〜8 B）。同じファイルの `rs::createDynamicCollisionActor` は頂点数と `DynamicCollisionAttribute` の属性表から `al::DynamicCollisionActor` を作るだけ。
- MASTERへ入れる挙動は無い。LunaKit `research/OdysseyDecomp-prs/README.md` の表で #1201 の関係項目が「動く足場のcollision」になっているのは誤解を招く（実体は空のkeeper）。このkeeperがどこで使われ、空であることが何を意味するか（判定を切りたい場面で差し替える用途か）は [未RE]。
- 元ソース: [DynamicCollisionKeeper.cpp L16–L52](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp-prs/pr-1201/files/src/Util/DynamicCollisionKeeper.cpp#L16-L52)

### 案5-2 (a) ブランチ `Collider` は PR #1404 の裏付けだけ

- `al::Collider::collide` の刻み幅（`min(0.9 × 半径, 35)`）、前処理の掃引、押し出し後の残り移動の扱い、接触なし −99999 は PR #1404 と同じ（案4-1の元ソースに併記済み）。
- ブランチの `src/Player/PlayerCollider.h` は master より古い（master の方がメンバー名が多い）。`CollisionShapeInfo` などもmasterより古く、新しい挙動の情報は無い。本文への追加なし。

---

## 6. 一覧

| 案 | 分類 | MASTER § | ラベル | 確度 |
|---|---|---|---|---|
| 1-1 | b+a | §2.7 | 新規 + 坂角度コードに「RE裏付け: 一致」 | 高（Matching・CI失敗、PlayerCeilingCheckはmaster Matching）。PlayerColliderでの分類は未RE |
| 2-1 | b | §20.7 | 新規 | 高（Matching・CI失敗） |
| 2-2 | a+b | §20.7 | `[未RE]`（再挿入の漏れ）を外し、順序の `[未RE]` を新設 | 高（ctorの引数は CollisionDirector ctor 側で Matching） |
| 2-3 | b+c | §5.5.2, §2.6 | `[未RE]` を呼び出し側に絞る | 中〜高（PlayerExternalVelocity master Matching。strengthと呼び出し元は未RE） |
| 2-4 | b | §20.6 | 新規 | 高（Average/One分岐。None分岐はPR未完成） |
| 3-1 | b | §20.7 | 新規、全体に [要再検証] | 低〜中（NonMatchingMinor。面の深さ条件はPRコードが未完成の疑い） |
| 4-1 | b | §20.8（新節） | 新規 | 中（主要ループはNonMatchingMinor、周辺はMatching、ブランチと一致） |
| 4-2 | b | §17〜§21 冒頭の注記、re-todo | `[未RE]` を絞る | 中（headerとinterpolatorはmaster Matching、ForPlayer使用は推定） |
| 5-1 | a（変更なし） | — | — | 高（中身が空であることは確実） |
| 5-2 | a（変更なし） | — | — | — |

件数: 全10件。(a) 2件（5-1, 5-2）、(b) 5件（2-1, 2-4, 3-1, 4-1, 4-2）、(a+b) 2件（1-1, 2-2）、(b+c) 1件（2-3）。

### MASTERの `[未RE]` 等で消せる / 残る

消せる・部分解消:
- §20.7「再挿入待ちの間に検索から漏れるかは未計測 [未RE]」→ 消せる（同じ `movement` の中で再挿入、案2-2）。代わりに「行列同期・部品更新・actorの衝突計算の順序」を `[未RE]` として残す。
- §17〜§21 冒頭の `[未RE]`（`CollisionParts` / Octree 未解析）→ 地形側は解消、PlayerCollider本体だけに絞る（案4-2）。
- §2.7 の床・壁・天井の境界（文中に無かった70°/110°）→ 追加（案1-1）。
- §5.5.2「外力は別に毎frame更新」→ 足場慣性の仕組みは部分解消（案2-3）。

残る:
- `PlayerCollider::collide` / `moveCollide` / `findCollidePos` / `calcResultVec*`（Marioの押し出し合成、刻み幅、姿勢補間の効き方、`WallBorderCheckType`、FastMoveCollisionArea）→ §17〜§21 の Skew / RCC / Surface Clip / Seam / Upwarp の仕組みは引き続き [未RE]。
- KCLの面の当たりと `thickness` の関係（案3-1、NonMatching）。
- `requestApplyLastGroundInertia` / `cancelAndFeedbackLastGroundInertia` の呼び出し元と strength（§5.5.2）。
- `DynamicCollisionKeeper` の使われ方。
- 非一様scaleで配置されたobjectの実例（romfs依存）。

---

## 7. 名前の対応（decompの名前に合わせる方針）

| MASTER・RE資料の呼び方 | decomp（PR #1404 / master）の名前 | 場所 | 置換の安全性 | 備考 |
|---|---|---|---|---|
| §20.7「節は `octants[8]`」 | `CollisionPartsKeeperOctree::OctNode::children`（`sead::UnsafeArray<OctNode*, 8>`） | PR #1404 `CollisionPartsKeeperOctree.h` | 手 | 節の型名は `OctNode` |
| §20.7「退避list」 | `CollisionPartsKeeperOctree::mPartsList` | 同上 | 手 | 地の文。初期化前の全部品の置き場も兼ねる |
| §20.7「有効flag 2つ（user側 / system側）」 | `mIsValidatedByUser` / `mIsValidatedBySystem`（両方真で `isValid()`） | PR #1404 `CollisionParts.h` | 手 | |
| §20.7「動く部品の印」 | `mIsMoving`（ほかに静止カウンタ `mNoMoveTime`、`isMoving()` は両方を見る） | 同上 | 手 | 案2-1 |
| §20.7「境界球半径」 | `mBoundingSphereRange`（`getBoundingSphereRange`） | 同上 | — | 地の文のままでよい |
| §20.7「special purpose」 | `mSpecialPurposeName` | 同上 | — | 一致 |
| §20.7 prismの「長さ L」「頂点index」「面法線index」「辺法線index N1〜N3」 | `KCPrismData::length` / `vertexIndex` / `faceNormalIndex` / `edgeNormalIndex[3]`（ほかに `collisionType`） | PR #1404 `KCollisionServer.h` | — | 地の文のままでよい |
| §20.7「headerの先頭4つのu32」 | `KCPrismHeader::verticesOffset` / `normalsOffset` / `prismsOffset` / `octreeOffset`（続いて `thickness`、`octreeOrigin`、`widthMask`、各shift、`hitboxRadiusCap`） | 同上 | — | `thickness` は案3-1 |
| §24.9「接地・壁・天井までの距離を未接触（−100000）」 | PlayerCollider（未実装、メンバー名なし） | — | しない | `al::Collider` の同等値は `mGroundDistance` / `mWallDistance` / `mCeilingDistance` = −99999（別クラス） |
| ブランチ `Collider` の `mFloor_70` / `mWall_70` / `mCeiling_70` / `mFloorHit` / `flags2 & 1` | PR #1404 の `mGroundDistance` / `mWallDistance` / `mCeilingDistance` / `mGroundHit` / `mIsReactMovePower` | ブランチ・PR #1404 `Collider.h` | — | MASTERでは未使用。参照するならPR名 |
| master の `getSyncCollisonMtx` / `isValidCollision` / `setSpecialPurpose` / `getCollisionParts`（Triangle） | PR #1404 では `hasSyncCollisionMtx` / `isValid` / `setSpecialPurposeName` / `getParts` | `ActorCollisionFunction.cpp` の差分 | — | MASTERでは未使用。PRがマージされたら変わる名前 |
| master `PlayerCollider` の `get_70` / `_1a0` などのoffset名 | master の新しいメンバー名（`mCollidedFixReaction`、`mTimeInAir`、`mWallBorderCheckType` 等） | master `src/Player/PlayerCollider.h` | — | ブランチ版はmasterより古い |
