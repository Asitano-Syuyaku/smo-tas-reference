# 反映案: Marioの衝突・押し出し（`PlayerCollider`、SMO 1.0.0 Ghidra decompile）

- 対象: MASTER §2.6、§2.7、§17〜§21、§20.7、§20.8、§24.9。MASTERはまだ編集していない。
- 根拠: LunaKit `hakkun` の `research/re/ghidra100/re100_all.c`（SMO 1.0.0、Ghidra 12.1.2 headless、commit `618613e`）。`PlayerCollider::*` 27関数。decomp master（`696db2f`）では全部NotDecompiled。
- 照合に使ったもの: decomp master の `PlayerCollider.h`・`CollisionShapeKeeper.cpp`・`CollisionShapeInfo.h`・`KCollisionServer.cpp`（`SpherePoseInterpolator`）・`CollisionPartsTriangle.cpp`（`SphereHitInfo::calcFixVector*`）・`KaronWingStateHack.cpp`（`PlayerCollider` を使う唯一のdecomp済みの例）、既存の逆アセンブル `re-batch2/player-physics/s/PlayerCollider_collide.s`（戻り値の確認）、`collision.md`。
- ラベル: decompileで分岐・式を確認したものは `[Game code 1.0.0]`。メンバーの意味づけや、decompileされていない補助関数（`CollisionMultiShape::check`、無名の補助関数2つ、`rs::calcExistCollisionBorder`）に依存する部分は `[Game code推定]` または `[未RE]`。Skew・RCC・Clip・Upwarpの観測との対応はすべて `[推定]`。
- Ghidraの疑似Cのメンバーoffsetは、decompのヘッダーに合わせて名前へ直した。decompのヘッダーは名前の数字がずれている所がある（`_7c` / `_8c` は実際は `+0x80` / `+0x90`、`mTimeInAir` は中身が連続接地frame数。`collision.md` の指摘どおり）。本文にはoffsetを書かない。
- 元ソースのリンクの基点: `https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c`。decompのリンクはMASTERの既存リンクと同じ `3e71f89`。

主な行範囲（`re100_all.c`）:

| 関数 | 行 |
|---|---|
| `onInvalidate` | L2772–L2826 |
| `onCutCollideAffectDir` / `offCutCollideAffectDir` | L2889–L2914 |
| `clear` | L2916–L2943 |
| `resetPose` | L2962–L3002 |
| `collide` | L3004–L3270（足場 L3072–L3082、前処理と本体の掃引 L3107–L3129、連続接地 L3150–L3157、押しつぶし L3158–L3219、方向制限・FixReaction L3221–L3243、Recovery L3244–L3268） |
| `calcMovePowerByContact` | L3272–L3302 |
| `moveCollide` | L3304–L3494（反復 L3374–L3491） |
| `findCollidePos` | L3496–L3561 |
| `calcResultVec` | L3563–L4140（分類の下調べ L3640–L3767、平均と集計 L3768–L3866、軸ごとの選択と持ち越し L3867–L3933、挟まれ量・縁からの押し出し L3934–L4140） |
| `calcGroundArrowAverage` | L4142–L4291 |
| `calcResultVecArrow` | L4293–L4557 |
| `calcResultVecSphere` | L4559–L5035 |
| `calcResultVecDisk` | L5037–L5484 |
| `collectHitInfoArray` | L5486–L5602 |
| `isNeedWallBorderCheck` / `setWallBorderCheckType*` | L5604–L5661 |
| `calcBoundingCenter` / `validateCorrectMovePartsCheck` | L5676–L5721 |

---

## 担当節の未解決の疑問（一覧）

| # | § | 疑問（既存文） |
|---|---|---|
| Q1 | §17冒頭 | 「刻み幅と、姿勢の補間が当たり判定の形の回転にどう効くかは [未RE]」 |
| Q2 | §17冒頭 | 同上（姿勢の補間の意味） |
| Q3 | §20.8 | 押し出しの合成がMarioでも「軸ごとの最大+最小」か（§20.8はal::Colliderだけ） |
| Q4 | §2.7 | 「地面法線: 複数接触点の平均法線」の平均の取り方 |
| Q5 | §2.7 | 「MarioのPlayerCollider自体が接地・壁・天井を同じ70°/110°で分けているかは…[未RE]」 |
| Q6 | §17冒頭 | `calcResultVec*`（球・矢印・円盤の形ごとの押し出し） |
| Q7 | §17冒頭 | 壁の縁の判定モード（`setWallBorderCheckTypeNone` / `NoFace` / `All`）「中身は [未RE]」 |
| Q8 | §17冒頭 | 押し出し方向の制限（`onCutCollideAffectDir`）「中身は [未RE]」 |
| Q9 | §17冒頭 | 動く部品の補正（`validateCorrectMovePartsCheck`）「中身は [未RE]」 |
| Q10 | §17冒頭 | 高速移動用の衝突エリア（`mIsInFastMoveCollisionArea`）「中身は [未RE]」 |
| Q11 | §2.6 | 「接地中の運搬は衝突計算側（`PlayerCollider::calcMovePowerByContact`、未実装）で行われると推定 [Game code推定]」 |
| Q12 | §2.6 | 「衝突処理はvelocityを書き換えない」の裏付け |
| Q13 | §17冒頭・§20.7 | 「[Game code推定] Marioの地形判定は Player専用の `checkStrikeSphereForPlayer` 系を使う（名前から）」 |
| Q14 | §20.8・§24.9 | 接触なしの距離 −100000（Mario）の1.0.0での確認 |
| Q15 | §24.9 | `onInvalidate` の中身は `[Game code 1.3.0]`。着地扱い（isJustLand）は `[Game code推定]` |
| Q16 | §17.1・§17.2 | Classic Skewの位置のずれ・減衰が衝突処理から来るか |
| Q17 | §17.4 | Roll SkewのCT方向 |
| Q18 | §18 | Slope Skew（pitch/roll）が当たり判定にどう効くか |
| Q19 | §19.1〜§19.3、§19.5 | RCC: 姿勢の急変で「effective geometry / sensorがwall内部へ移る」の仕組み |
| Q20 | §19.6 | 1.2+でRCCがpreciseになった変更点 |
| Q21 | §20.2 | Surface Clip（swimming stateへの遷移に起因するように見える） |
| Q22 | §20.3 | Seam / Ledge / Corner の仕組み |
| Q23 | §20.4 | Cap Throw Clip の1.2 patch |
| Q24 | §20.5 | DSWC（thin wall） |
| Q25 | §21 | Upwarpの量（Movement Data表）の仕組み |
| Q26 | §17冒頭 | Marioが衝突に渡す「姿勢の行列」がactorのものかmodelのものか（今回の調査で出た疑問） |
| Q27 | §17冒頭 | Marioの形（矢印・球・円盤）の寸法と、実際の刻み幅の数値（今回の調査で出た疑問） |

---

## 案C-1: 新しい節 §20.9「Marioの衝突処理（PlayerCollider, 1.0.0 code）」

**疑問**: §17冒頭「[未RE] Marioの押し戻し本体 `PlayerCollider::collide` / `moveCollide` / `findCollidePos` / `calcResultVec*` は、1.0.0 decomp（master・未マージPRとも）で未実装。」、同「刻み幅と、姿勢の補間が当たり判定の形の回転にどう効くかは [未RE]」、§20.8「Mario本体は別クラス `PlayerCollider`（未実装、§17冒頭）を使う」（Q1〜Q3、Q6〜Q10、Q13）

**挿入先**: §20.8 の末尾（「補足: 刻みは「移動距離 + 半径の変化」を `step` で割った割合で進む…」の段落の後）、`## 21. Upwarp` の前。新しい見出し `### 20.9 Marioの衝突処理（PlayerCollider, 1.0.0 code）`。

**追記本文**:

````markdown
### 20.9 Marioの衝突処理（PlayerCollider, 1.0.0 code）

[Game code 1.0.0]（Ghidra decompile。`PlayerCollider::collide` / `moveCollide` / `findCollidePos` / `calcResultVec` / `calcResultVecArrow` / `calcResultVecSphere` / `calcResultVecDisk` / `calcGroundArrowAverage`。decomp masterでは未実装）

Marioの押し出しは、汎用actorの `al::Collider`（§20.8）とは別の `PlayerCollider` が行う。Marioの当たり判定は1つの球ではなく、**矢印・球・円盤をまとめた形の組**（`CollisionShapeKeeper`）で、組全体を**Marioの姿勢の行列で回して**置く。矢印は足元へ下向きに伸びる線（地面を探す）、球・円盤は体。Marioの形の寸法（何本・どこに・どの大きさ）は `PlayerColliderHakoniwa::init` 側で [未RE]。

参考（Marioではない）: decomp済みの capture `KaronWingStateHack` は同じ `PlayerCollider` を使い、足の矢印3本（`LegFront` / `LegLeft` / `LegRight`、中心から半径40の位置に120°おき、原点の40上から60下向き）、体の球（半径70、中心の高さ90）、頭の球（地面を無視）を作り、actorの base 行列を姿勢として渡し、床・壁・天井の分類角を60°にしている。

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
- `mIsDuringRecovery` が真の間は衝突計算を丸ごと飛ばし、位置の変化 = velocity（足場の移動も足さない）。このflagを立てる側は [未RE]。

**刻み幅と姿勢の補間**（`SpherePoseInterpolator`）

- 「形の刻み幅」は `CollisionShapeKeeper::updateShape` が決める: 形の組全体の境界球の半径と、各形の値（球は半径、矢印は自分の境界球の半径、円盤は専用の値）の**最小値**。`collide` がさらに35で頭打ちにする。したがって**1刻みは一番小さい形の大きさ以下、かつ35以下**。Marioの実際の値は形の寸法が未REのため未確定。
- 刻みの割合は `刻み幅 / (|中心の移動| + 終わりの大きさ − 始めの大きさ)`（分母が0以下なら1刻みで終点）。**刻みの数は中心の移動距離（と大きさの増分）だけで決まり、姿勢の回転は数に入らない。**
- 各刻みで、位置は線形、姿勢（quaternion）は **slerp** で補間し、その行列で形の組全体を置いて判定する。姿勢の始点は**前回の `collide` の終わりに保存したMarioの行列**、終点は今のMarioの行列。つまり**このframe中に変わった向き・傾きは、velocityの掃引と同時に少しずつ回しながら判定**される。
- **移動がほぼ0のframeは1刻みで、前の姿勢（始点）と今の姿勢（終点）の2つしか判定しない。** 回転の途中は調べない。
- 形の大きさは刻みごとに「補間中の大きさ / 終わりの大きさ」倍。形の組を差し替えた（`setCollisionShapeKeeper`）frameは、前の組の大きさから新しい組の大きさへ変えながら掃引する。
- `resetPose(quat)` は保存した「前回の姿勢」を指定の向きに置き換える（次の掃引の回転を消す）。`onInvalidate` は前回の位置・大きさ・姿勢を今の値にする（§24.9）。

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
- 最終の押し出しは両方をまとめた「負の最小 + 正の最大」。ただし静止した部品が押した軸・向き（6方向の印）では静止した部品の分だけを使う。印を立てる条件は補助関数が未REのため [Game code推定]。
- 同じ掃引の中の2回目以降の押し出しは、軸ごとに前回の値で上限がかかる（前回と同じ向きに押すとき、前回の静止部品の押し出しから掃引し直しの1刻み分を引いた値まで）[Game code推定]。高速移動用の衝突エリア（`mIsInFastMoveCollisionArea`）の中では、この持ち越し値の一部の軸を0にする（条件は上の印による。効果は [未RE]）。

**形ごとの押し出し**（`calcResultVecArrow` / `Sphere` / `Disk`）

| 形 | 床に当たったとき | 壁に当たったとき | 天井に当たったとき |
|---|---|---|---|
| 矢印 | 押す。向きは**地面の平均法線**（下記）、量 =（当たりの深さ − 矢印ごとの余裕）×（矢印の向きと平均法線のなす角のcos）。地面として記録 | 無視 | 無視 |
| 球 | `mIsValidGroundSupport` が偽なら無視。「地面を無視」の球も無視。矢印を持つ組（Marioはこれ）では: 接地支持の球で、当たり点が球の中心から水平に支持半径以内（または矢印の地面より一定以上高くない）なら面法線方向に押して地面として記録。それ以外は、矢印の地面から2.5以内の高さなら無視、それより高ければ「当たり点 → 中心」の向きの**水平成分だけ**押す（地面にも壁にも記録しない） | 壁の縁チェック（下記）で無視されうる。どれかの球が壁の面に当たっていれば面法線方向、そうでなければ辺・角の当たりは「当たり点 → 中心」の向きの**水平成分**で押す | 「天井を無視」の球は無視。どれかの球が天井の面に当たっていれば面法線方向、そうでなければ辺・角の向き |
| 円盤 | 球と同じく `mIsValidGroundSupport` が偽なら無視、「地面を無視」も無視。矢印を持つ組では: 接地支持の円盤だけが、矢印が床を見つけていないときに限り、支持半径以内（または面の当たり）なら面法線方向に押す | 縁チェックで無視されうる。どの円盤も壁の面に当たっていないとき: 接地中（矢印が床）の接地支持の円盤なら、Marioの位置からある高さ（組ごとの値。KaronWingは35、Marioは [未RE]）より高くない辺・角の当たりは無視。それ以外は面法線の**水平成分**で押す | 常に面法線方向 |

- **上向きの押し出しを作るのは、足の矢印（平均法線の向き）と接地支持の球・円盤だけ。** 壁の辺・角の押し出しと、体の球が床の縁に当たったときの押し出しは水平成分だけ。
- 床・壁・天井の分類は、三角形の面法線 n と重力方向 g（下向き）の内積 `c = n·g` と、PlayerColliderの分類角 θ で決まる: **床 = `c < 0` かつ `|c| ≥ cos θ`、壁 = `|c| < cos θ`、天井 = それ以外**。θ=70°なら §2.7 の `al::calcPolygonType` と同じ境界。θはメンバー（decomp未命名）で、KaronWingのcaptureは60°に設定する。Marioの値は [未RE]（`PlayerCollider` のctor・`PlayerColliderHakoniwa::init`）。

**接触面の記録**

- 地面・壁・天井それぞれ、**当たりの深さが最大の1枚**を記録する（`isCollidedGround` 等はこれが0以上か）。種類ごとに、**同じ部品（CollisionParts）からは最も深い当たり1つ**を一覧に残す。
- 地面の位置と法線（`getCollidedGroundPos` / `getCollidedGroundNormal`）: 足の矢印などが入れる最大3つの枠の床の当たりから求める。法線は**向きが違う法線だけ**（ほぼ同じ向き = 0.01以内は1回だけ）を足して正規化した平均、位置は条件を満たす枠の当たり位置の平均。枠に何も無ければ、記録した地面（最も深い1枚）の面法線と当たり位置。
- **そのframeの掃引で何かに当たったのに地面が無ければ、地面の法線・位置は0ベクトルになる。** 何にも当たらなかったframeは前の値が残る。

**その他の設定**

- `onCutCollideAffectDir(dir)`: dirが0でない間、位置の変化からdir方向の成分を除き、代わりにvelocityのdir成分を入れる。**dir方向の移動は衝突・足場に関係なくvelocityどおり**になる（その向きの押し出しが効かない）。FixReactionは制限前の値。`offCutCollideAffectDir` で0に戻す。呼び出し側は [未RE]。
- `setWallBorderCheckType{None, NoFace, All}`: 球・円盤の**壁**の当たりについて、`All` なら全部、`NoFace` なら辺・角の当たりだけ `rs::calcExistCollisionBorder(当たり位置, 面法線)` を調べ、真なら**その壁の当たりを無視する（押し出さず、記録もしない）**。`None` は調べない。床・天井・矢印には効かない。`calcExistCollisionBorder` の中身とどのstateが設定するかは [未RE]。
- `validateCorrectMovePartsCheck`: 判定本体（`CollisionMultiShape`）の印を1つ下ろすだけ。印の意味は `CollisionMultiShape::check`（decomp未実装）側で [未RE]。
- 判定本体は `CollisionMultiShape::check`（decomp未実装。部品ごと・KCL prismごとのcallbackを持つ）。`CollisionParts::checkStrikeSphereForPlayer` を使うかは [未RE]。
- 押しつぶし: 反対向きの押し出しが打ち消し合った量（挟まれ量）を重力方向と水平に分け、collision code が Press の面に挟まれているかを記録する（`rs::getPressCollisionNormal` 等が読む）。最終的に押しつぶしとするのは、その面の押し返しがMarioの方を向いているときだけ。Pressの面に挟まれたとき、形の組の中心から35上の点と押す面の当たり位置との（面に沿った）距離 d が50未満なら、その向きへ `(50 − d)` ずらした所から面の法線の逆向きに長さ200の矢印を調べ、何にも当たらなければ押し出しに `(50 − d) × 0.05` 分だけ横向きの移動を足し、押しつぶし扱いを取り消す [Game code 1.0.0]。押す面の端から外へ逃がす処理と読める [Game code推定]。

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
| 分類角 | 70°固定 | メンバー（Marioの値は [未RE]） |
| 接触なし | −99999 | −100000 |

元ソース: [PlayerCollider::collide（1.0.0 decompile）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L3004-L3270) / [moveCollide・findCollidePos](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L3304-L3561) / [calcResultVec（分類・合成・挟まれ量）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L3563-L4140) / [calcGroundArrowAverage（地面の平均）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L4142-L4291) / [calcResultVecArrow](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L4293-L4557) / [calcResultVecSphere](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L4559-L5035) / [calcResultVecDisk](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L5037-L5484) / [collectHitInfoArray・壁の縁モード・validateCorrectMovePartsCheck](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L5486-L5721) / [onCutCollideAffectDir・clear・resetPose](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L2889-L3002) / [master CollisionShapeKeeper.cpp L74–L111（形の刻み幅）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/CollisionShapeKeeper.cpp#L74-L111) / [master KCollisionServer.cpp L66–L128（SpherePoseInterpolator）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/lib/al/Library/Collision/KCollisionServer.cpp#L66-L128) / [master KaronWingStateHack.cpp L44–L111（PlayerColliderの使用例）](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Enemy/KaronWingStateHack.cpp#L44-L111)
````

**ラベル操作**: 新しい節なので付け替えは無し。節内のラベルは本文のとおり（`[Game code 1.0.0]` を基本に、補助関数依存は `[Game code推定]`、呼び出し側・寸法は `[未RE]`）。索引（`index/` のcollision系カテゴリーREADMEとルートREADMEのキーワード）に「PlayerCollider、刻み幅、姿勢の補間、足の矢印、壁の縁チェック、onCutCollideAffectDir」を追加する（AGENTS.mdのFile rules）。

---

## 案C-2: §17冒頭の注記（と§18・§19・§20・§21冒頭の共通注記）

**疑問**: §17冒頭「[未RE] Marioの押し戻し本体 … は、1.0.0 decomp（master・未マージPRとも）で未実装。」と箇条3つ（Q1、Q2、Q7〜Q10、Q13）。§18・§19・§20・§21の冒頭にも同じ「[未RE] … 未実装」の1段落がある。

**挿入先**: §17冒頭の段落と箇条の直後（「— 元ソース: [master PlayerCollider.h …]」の行の前）に追記。§18・§19・§20・§21冒頭の段落は、末尾に1文を追記。

**追記本文（§17冒頭）**:

```markdown
- **RE裏付け（1.0.0 Ghidra decompile、§20.9）**: 押し戻し本体はdecompでは未実装のままだが、Ghidraで読めた。
  - 刻み幅は `min(一番小さい形の刻み幅, 35)`。刻みの数は中心の移動距離だけで決まり、**姿勢の回転は数に入らない**。各刻みで姿勢を前回→今へslerpし、その行列で形の組（矢印・球・円盤）全体を回して置く。移動がほぼ0のframeは、前の姿勢と今の姿勢の2点しか判定しない [Game code 1.0.0]。
  - 地形の判定は `CollisionMultiShape::check`（decomp未実装）を通る。`checkStrikeSphereForPlayer` を使うかは [未RE]（下の推定は名前からのまま）。
  - 壁の縁の判定モードは「`rs::calcExistCollisionBorder` が真の壁の当たりを無視する」設定、`onCutCollideAffectDir` は「その向きの移動をvelocityどおりにする」設定 [Game code 1.0.0]。`mIsInFastMoveCollisionArea` は押し出しの持ち越し値の一部の軸を0にするだけ [Game code推定]。`validateCorrectMovePartsCheck` は判定本体の印を下ろすだけで、意味は [未RE]。どれもどのstateが設定するかは [未RE]（`PlayerActorHakoniwa` 側）。
```

**追記本文（§18・§19・§20・§21冒頭の段落の末尾）**:

```markdown
押し戻し本体はGhidra decompile（1.0.0）で読めた: §20.9。
```

**ラベル操作**:
- §17冒頭の「刻み幅と、姿勢の補間が当たり判定の形の回転にどう効くかは [未RE]」→ `[Game code 1.0.0]`（§20.9）。「Skew・RCCで「姿勢の急変」が効くという §19.3 の観測と関係する可能性がある [推定]」は `[推定]` のまま残す（§19への案C-7で中身を足す）。
- 「[Game code推定] Marioの地形判定は Player専用の `checkStrikeSphereForPlayer` 系を使う」→ `[Game code推定]` のまま、上の追記で「`CollisionMultiShape::check` を通ることは [Game code 1.0.0]、その中身は [未RE]」と補う。
- 「どれもseam・ledge・clipに効きそうだが中身は [未RE]」→ `WallBorderCheckType`・`onCutCollideAffectDir` は `[Game code 1.0.0]`、`mIsInFastMoveCollisionArea` は `[Game code推定]`、`validateCorrectMovePartsCheck` は `[未RE]` のまま。

---

## 案C-3: §2.6 足場の運搬・velocityを書き換えない

**疑問**: §2.6「接地中の運搬は衝突計算側（`PlayerCollider::calcMovePowerByContact`、未実装）で行われると推定 [Game code推定]」、「衝突処理は**velocityを書き換えない**（移動量だけを返す）」（Q11、Q12）

**挿入先**: §2.6「注: 接地中に足場に運ばれる移動は…」の段落の直後。

**追記本文**:

```markdown
RE裏付け: 一致（[Game code 1.0.0]、`PlayerCollider::collide`、§20.9）。`collide` は最初に、前回の衝突で接地していてその地面が動く部品なら、今の位置での足場の1 frameの移動量を `calcForceMovePower` で求め（地面から離れる向きなら法線成分を除く）、判定位置に足して掃引する。この移動量は `collide` の戻り値（位置の変化）に入り、`getCollidedFixReaction`（押し出し量）には入らない。`calcMovePowerByContact` は同じ計算を外から呼ぶための関数。
RE裏付け: 一致（velocity）。`collide` はvelocityを読むだけで書き換えない。戻り値 = 衝突後の位置 − 判定位置。
補足 [Game code 1.0.0]: Marioの当たり判定の形は姿勢の行列で回して置かれ、**このframe中に変わった向き・傾きは、表の5の掃引の中で前の姿勢から今の姿勢へ補間しながら判定**される（§20.9）。
```

**ラベル操作**: 「接地中の運搬は衝突計算側（…、未実装）で行われると推定 [Game code推定]」→ `[Game code 1.0.0]`（「未実装」は「decomp未実装・Ghidraで確認」に直す）。「壁・天井・地面に当たった後の速度の切り捨ては、次frame以降に各stateが行う [Game code推定]」は呼び出し側が要るので `[Game code推定]` のまま。

---

## 案C-4: §2.7 地面法線・連続接地frame数・床/壁/天井の分類

**疑問**: §2.7表「地面法線: 複数接触点の**平均法線**。壁・天井は接触面そのものの面法線」、「MarioのPlayerCollider自体が接地・壁・天井を同じ70°/110°で分けているかは、PlayerCollider本体が未実装のため [未RE]」（Q4、Q5）

**挿入先**: §2.7の判定表の直後（「**面の種類（床・壁・天井）の分け方**」の段落の前）と、「MarioのPlayerCollider自体が…[未RE]」の文の直後。

**追記本文（判定表の直後）**:

```markdown
RE裏付け: 一致（地面法線、[Game code 1.0.0]、`PlayerCollider::calcGroundArrowAverage` / `calcResultVec`）。詳しくは:
- 地面法線は、足の矢印などが入れる最大3つの枠の床の当たりのうち、**向きが違う法線だけ**（ほぼ同じ向き = 0.01以内は1回だけ数える）を足して正規化した平均。同じ平面に2本、別の平面に1本当たれば、2つの平面の法線の半々の平均になる（本数では重みを付けない）。地面の位置は条件を満たす枠の当たり位置の平均。枠に何も無いときは、記録した地面（当たりの深さが最大の1枚）の面法線と当たり位置。
- **そのframeの掃引で何かに当たったのに地面が無ければ、地面法線・位置は0ベクトルに上書きされる**（壁だけに当たったframeなど）。何にも当たらなかったframeは前の値が残る。`rs::getCollidedGroundNormal` 側で置き換えるかは未確認。
- 壁・天井は、それぞれ当たりの深さが最大の1枚の面。
- 連続接地frame数は上限100000。`onInvalidate`（TP・puppet解除のreset）は2にする（§24.9）。
```

**追記本文（「MarioのPlayerCollider自体が…[未RE]」の直後）**:

```markdown
→ 部分解消 [Game code 1.0.0]（§20.9）: PlayerColliderも同じ形の判定（`c = n·g`、床 = `c < 0` かつ `|c| ≥ cos θ`、壁 = `|c| < cos θ`、天井 = それ以外）を自前で行う。ただし θ は固定の70°ではなく **PlayerColliderのメンバー**（decomp未命名）。KaronWingのcaptureは60°を設定する。Marioの既定値は ctor・`PlayerColliderHakoniwa::init` が未REのため [未RE]。なお足の矢印は床の当たりしか使わず、壁・天井の当たりは無視する。
```

**ラベル操作**: 「MarioのPlayerCollider自体が…70°/110°で分けているかは [未RE]」→ 構造は `[Game code 1.0.0]`、角度の値は `[未RE]` のまま。地面法線の行は既存文を残し `RE裏付け: 一致` を付ける。元ソースに [calcGroundArrowAverage](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L4142-L4291) / [calcResultVec の分類と地面の記録](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L3640-L3866) / [collide の連続接地](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L3150-L3157) を足す。

---

## 案C-5: §17.1・§17.2 Classic Skew（衝突側から言えること）

**疑問**: §17.1「gameが追跡するMario positionがmodelに対してずれ、hit sensor群がその新しいpoint周囲へrotationする」、§17.2「position skew boostは**original amountの約1/10ずつlinearに減る**」「visual/rotation errorは…exponential-like」（Q16）

**挿入先**: §17.2の末尾（「[棄却] 120° skewの一例から…」の後）。

**追記本文**:

```markdown
**衝突処理から言えること** [Game code 1.0.0]（§20.9）:
- Marioの当たり判定の形（足の矢印・体の球など）は**Marioの位置を中心に、姿勢の行列で回して**置かれる。姿勢が大きく傾く・逆さになると、ふだん位置より上にある体の形が横や下へ回る。
- `PlayerCollider` が持ち越す状態は、前回の位置・大きさ・姿勢・接触結果だけで、**複数frameにわたって量を減らしていく値は無い**。したがって§17.2の「1/10ずつlinearに減る」位置補正と「残り差の約10%/frを戻す」回転の戻りは、衝突処理ではなく姿勢・model側の処理による [Game code推定]（その処理は [未RE]）。
- Marioが姿勢として渡す行列がactorのものかmodelのものかは [未RE]（KaronWingのcaptureはactorのbase行列を渡す）。Hit sensor（攻撃・体の判定）は衝突とは別の仕組みで、今回の範囲外。
```

**ラベル操作**: §17.1・§17.2の既存ラベル（`[Wiki]`、`[Discord観測]`）はそのまま。追記部分だけ上記ラベル。

---

## 案C-6: §18 Slope Skew（傾きと当たり判定）

**疑問**: §18「Slope Skew / tilt state: slopeによって持つpitch/rollと、そのinterpolation/snap」が当たり判定にどう効くか（Q18）

**挿入先**: §18の後期観測の箇条の後、「[未RE] Marioの押し戻し本体…」の段落の前。

**追記本文**:

```markdown
**傾きが当たり判定に効く仕組み** [Game code 1.0.0]（§20.9）:
- 当たり判定の形は姿勢で回るので、pitch/rollを持つと足の矢印も体の球も傾く。
- 床からの押し上げ（足の矢印）は、向きが地面の平均法線、量が「当たりの深さ × 矢印と平均法線のなす角のcos」。傾くほど同じ深さでも押し上げが小さく、矢印が地面に当たる位置もずれる。
- 傾きの変化（snap・補間）は、そのframeの掃引の中で前の姿勢から今の姿勢へslerpしながら判定される。刻みの数は移動距離だけで決まるので、**移動が小さいframeの大きなsnapは、ほぼ1刻みで一気に回る**。
観測（airborneでupright、GPで取り込み、Spinで速く戻る など）を作る姿勢の更新そのものは衝突処理の外で [未RE]。
```

**ラベル操作**: §18の既存ラベル（`[Discord研究 2026-07]`）はそのまま。

---

## 案C-7: §19 RCC（コードからの説明）

**疑問**: §19.1「Grounded CT / RCでMario tiltがBへ**即snap** → sudden skew / sensor geometry changeが発生 → wallを通過」、§19.3「wall近くでpitch/rollが急変し、effective geometry / sensorがwall内部へ移る」、§19.5「required skewはwall distance / velocity direction / yaw / collision shapeに依存」、§20.1「RCC / Rocket Flower clip: speedが高いほど必要skewが少なくて済む」（Q19）

**挿入先**: §19.3の末尾（「Intral: RCCは…」の後）に小見出しなしの段落で追記。

**追記本文**:

```markdown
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
- どの形がどれだけ動くかはMarioの形の寸法（[未RE]）が要るので、§19.5の数値（16° snap、40.08uなど）はまだ計算で再現できない。1.2+での変化（§19.6）も1.0.0だけでは比べられない。
```

**ラベル操作**: §19.1〜§19.3の既存ラベルは残す。追記部分は「コードから言えること」が `[Game code 1.0.0]`、「観測との対応」が `[推定]`。

---

## 案C-8: §20.1〜§20.5 Surface Clip・Seam / Ledge / Corner・Cap Throw Clip・DSWC

**疑問**: §20.2「current Wikiではunderlying mechanismを別物として扱い、**swimming stateへのtransitionに起因するように見える**」、§20.3「collision geometry固有のmechanismがある」、§20.4「完全同一mechanismは未確定」、§20.5「wallがthinだからDSWC」（Q21〜Q24）

**挿入先**: §20.5の末尾（「正式名称が分かるまで`DSWC`のまま保持する。」の後）。

**追記本文**:

```markdown
**衝突処理から言えること（§20.2〜§20.5共通）** [Game code 1.0.0]（§20.9）:
- 形の組（`CollisionShapeKeeper`）を差し替えたframeは、前の組の大きさから新しい組の大きさへ変えながら掃引する。stateによって組を差し替えるなら、組の形が急に変わるframeがある。Marioがstate（Swim等）で組を差し替えるかは [未RE]（`PlayerColliderHakoniwa`）。Surface Clipの「swimming stateへの遷移」と関係するかは [推定]。
- 押し出しは軸ごとに「正の最大 + 負の最小」で合成する。seamで同じ平面の2枚に当たっても押し出しは2倍にならない。凸の角で2面に当たると、2つの押し出しの軸ごとの最大を合わせた向き・量になる。
- 壁の辺・角の押し出しは水平成分だけ。床の縁に体の球が当たった押し出しも水平成分だけで、矢印の地面から2.5以内の高さの床の縁は無視する。
- 最後の刻みで当たったときは押し出した後に判定し直さないので、角・seamで別の面へ押し込まれた位置がそのframeの結果になりうる。
- `setWallBorderCheckType` が `All` / `NoFace` の間は、`rs::calcExistCollisionBorder` が真になる壁の当たり（`NoFace` は辺・角だけ）が無視される。どのstateで設定されるか、`calcExistCollisionBorder` が何を「縁」とするかは [未RE]。ledge・corner・Cap Throw Clipとの関係は [推定]。
- thin wall（DSWC）: KCLの面は片側だけ当たる（§20.7）。形の一部が1刻みで壁の厚さを越えると、裏側の面に当たってそちらへ押し出される、という形は案C-7と同じ [推定]。
Cap Throw Clipの1.2 patch（§20.4）とRCCの1.2での変化（§19.6）は、1.0.0のコードだけでは比べられない [未RE]。
```

**ラベル操作**: §20.2〜§20.5の既存ラベルは残す。追記はコードの事実が `[Game code 1.0.0]`、観測との関係が `[推定]`、呼び出し側が `[未RE]`。

---

## 案C-9: §20.7「Player版を使うことは名前からの推定」

**疑問**: §20.7「Marioがこの Player版を使うことは名前からの推定 [Game code推定]（PlayerCollider本体は未実装）。」（Q13）

**挿入先**: その箇条の直後。

**追記本文**:

```markdown
  - 1.0.0 Ghidra decompile（§20.9）: Marioの掃引の各刻みは `CollisionMultiShape::check`（形の組・姿勢の行列・大きさ・残りの移動・部品フィルタを渡す）を呼ぶ。`CollisionMultiShape` は部品ごと・KCL prismごとのcallback（`callbackFromParts` / `callbackFromServer`）を持ち、decompでは未実装。中で `checkStrikeSphereForPlayer` を使うかは [未RE]。動く部品の当たりには `movingReaction` が付き、PlayerColliderはそれを押し出しの合成に使う [Game code 1.0.0]。
```

**ラベル操作**: 既存の `[Game code推定]` は残す（中身が未REのため）。「PlayerCollider本体は未実装」は「PlayerCollider本体はdecomp未実装、Ghidraで確認（§20.9）」に直す。

---

## 案C-10: §20.8 冒頭と「接触なしの距離」

**疑問**: §20.8「Mario本体は別クラス `PlayerCollider`（未実装、§17冒頭）を使う。」、「接触なしの距離は **−99999**（MarioのPlayerColliderは −100000、§24.9。別クラス）。」（Q14）

**挿入先**: §20.8の1文目の後と、「接触なしの距離」の箇条の末尾。

**追記本文**:

```markdown
（1文目の後）Marioの衝突処理の中身と、この `al::Collider` との違いは §20.9。
（接触なしの箇条の末尾）RE裏付け: 一致（Marioの −100000、[Game code 1.0.0]: `PlayerCollider::clear` / `onInvalidate` / `collide` の先頭が地面・壁・天井と足の矢印の3つの枠を −100000 にする）。
```

**ラベル操作**: 「（未実装、§17冒頭）」→「（decomp未実装、Ghidraで確認、§20.9）」。

---

## 案C-11: §21 Upwarp

**疑問**: §21の基準表（Dive / horizontal 20 u/fr、0°で40、角度とともに減る）と§21.2の特殊test の仕組み（Q25）

**挿入先**: §21冒頭の「[未RE] Marioの押し戻し本体…」の段落の直後（§21.1の前）。

**追記本文**:

```markdown
**上向きの押し出しの出どころ** [Game code 1.0.0]（§20.9）:
- 上向き（床の向き）の押し出しを作るのは、**足の矢印**と接地支持の球・円盤だけ。壁の辺・角の押し出しは水平成分だけなので、ledgeの角に当たっても壁としては上へ押されない。体の球が床の縁に当たったときも水平成分だけ（矢印の地面から2.5以内の高さの縁は無視）。
- 足の矢印の押し上げ = 向きは地面の平均法線、量 =（当たりの深さ − 矢印ごとの余裕）×（矢印の向きと平均法線のなす角のcos）。矢印は始点がMarioの位置より上にあり下へ伸びるので、ledgeの上面が矢印の範囲に入ると、その深さだけ持ち上げる。
観測との対応 [推定]: Upwarpの上限（0°で40）は矢印の始点の高さで、角度による減少は矢印がMarioの中心からずれた位置にある（向きでledgeにかかる矢印が変わる）ことで、形の上は説明できる。ただしMarioの矢印の本数・位置・長さは [未RE]（KaronWingのcaptureは中心から半径40に3本、原点の40上から60下向き）なので、表の数値はまだ計算で再現できない。§21.2の大きな下向き速度での特殊な値も同様に [未RE]。
```

**ラベル操作**: §21冒頭の `[未RE]` 段落は残し、追記部分は上記ラベル。§21.1・§21.2の既存ラベルはそのまま。

---

## 案C-12: §24.9 TP後の衝突状態

**疑問**: §24.9「上の表の「衝突結果2回reset・掃引なし」の正体は `rs::resetCollision` → `PlayerCollider::onInvalidate` である。…」が `[Game code 1.3.0]`。表の「着地扱い」の行が `[Game code推定]`（Q14、Q15）

**挿入先**: 「**puppetを使わない位置の書き換え** [Game code 1.3.0]…」の最初の箇条（`rs::resetCollision` → `onInvalidate` の箇条）の直後。

**追記本文**:

```markdown
- RE裏付け: 一致（1.0.0、[Game code 1.0.0]、`PlayerCollider::onInvalidate`）。地面・壁・天井と足の矢印の3つの枠を −100000、押し出し量を0にし、**前回の位置 = 今の位置、前回の大きさ = 今の大きさ、前回の姿勢 = 今の姿勢の行列**にする。したがって次の衝突計算は位置の掃引も**姿勢の回転の掃引もしない**。連続接地frame数は **2** にする。
- `al::setTrans` だけで位置を書き換えたときの「旧位置から新位置への掃引」は、1.0.0では `PlayerCollider::collide` の前処理の掃引（前回の衝突後の位置 → 今の位置、刻み幅 `min(0.99 × 形の刻み幅, 35)`）にあたる。RE裏付け: 一致（[実行log 1.3.0] の観測と同じ動き）。
- 着地扱い [Game code 1.0.0]（collider側）: `endDemoPuppetable` は最後にもう一度resetするので、puppet解除の直後は連続接地frame数が2。次の衝突計算で接地すれば3になり `isJustLand`（== 1）にならない。接地しなければ0になり、その後の着地で1になる。したがって **Fallで開始しても、puppet解除の次の衝突計算でそのまま接地したときは着地扱いにならない**。
```

**ラベル操作**: 「接地・壁・天井までの距離を未接触（−100000）に戻し、現在の位置と姿勢を「前の位置」にコピーし、接触cacheを消す」に `RE裏付け: 一致（1.0.0）` を付ける。表の「着地扱い」の行の `[Game code推定]` → collider側は `[Game code 1.0.0]`（stateの反応は `[Game code推定]` のまま）。

---

## 案C-13: 解けなかったもの（`[未RE]` のまま）

| 疑問 | § | 残す理由（1行） |
|---|---|---|
| Q17 Roll SkewのCT方向 | §17.4 | 衝突処理ではなく帽子投げの向きの決定（`PlayerActorHakoniwa` / HackCap）の問題 |
| Q20 1.2+でのRCCの変化 | §19.6 | 1.0.0のdecompileしか無く、1.2の `PlayerCollider` と比べられない |
| Q23 Cap Throw Clipの1.2 patch | §20.4 | 同上 |
| Q21 Surface Clipの仕組み | §20.2 | 形の組の差し替えはコード上ありうるが、Marioがswim時に差し替えるか（`PlayerColliderHakoniwa`）が未RE |
| Q24 DSWC | §20.5 | thin wallの通り抜けの形は説明できるが、略号の展開形も具体的な形の寸法も未確定 |
| Q26 姿勢として渡す行列 | §17 | `PlayerColliderHakoniwa::init`（PlayerColliderのctor呼び出し）が未RE |
| Q27 Marioの形の寸法・刻み幅の数値・分類角の値 | §17、§2.7、§21 | `PlayerColliderHakoniwa::init` と `PlayerCollider` のctorが未RE |
| Q9 `validateCorrectMovePartsCheck` の意味 | §17 | `CollisionMultiShape::check`（decomp未実装）の中で使う印のため |
| 壁の縁の「縁」の定義 | §17、§20.3 | `rs::calcExistCollisionBorder` が未RE |
| 各設定を呼ぶstate | §17 | `onCutCollideAffectDir`・`setWallBorderCheckType*`・`mIsValidGroundSupport`・`mIsDuringRecovery`・`resetPose`・`setCollisionShapeKeeper` の呼び出し側（`PlayerActorHakoniwa`・各state）が未RE |

---

## 一覧表

| 案 | § | 疑問 | 結果 | 主なラベル |
|---|---|---|---|---|
| C-1 | §20.9（新） | Q1（刻み幅の決め方）、Q2、Q3、Q6、Q8、Q10、Q13 | 解決（Q10・Q13は部分） | `[Game code 1.0.0]` / `[Game code推定]` / `[未RE]` |
| C-2 | §17冒頭、§18〜§21冒頭 | Q1、Q2、Q7〜Q10、Q13 | 解決・部分解決 | `[未RE]` → `[Game code 1.0.0]` |
| C-3 | §2.6 | Q11、Q12 | 解決 | `[Game code推定]` → `[Game code 1.0.0]`、RE裏付け: 一致 |
| C-4 | §2.7 | Q4、Q5 | Q4解決、Q5部分解決 | RE裏付け: 一致、`[未RE]`（角度の値） |
| C-5 | §17.1・§17.2 | Q16 | 部分解決 | `[Game code 1.0.0]` / `[Game code推定]` |
| C-6 | §18 | Q18 | 部分解決 | `[Game code 1.0.0]` |
| C-7 | §19 | Q19 | 部分解決（観測との対応は推定） | `[Game code 1.0.0]` / `[推定]` |
| C-8 | §20.2〜§20.5 | Q7、Q21〜Q24 | Q22部分解決、Q21・Q23・Q24未解決 | `[Game code 1.0.0]` / `[推定]` / `[未RE]` |
| C-9 | §20.7 | Q13 | 部分解決 | `[Game code推定]` のまま + 1.0.0の事実 |
| C-10 | §20.8 | Q14 | 解決 | RE裏付け: 一致 |
| C-11 | §21 | Q25 | 部分解決 | `[Game code 1.0.0]` / `[推定]` |
| C-12 | §24.9 | Q14、Q15 | 解決 | `[Game code 1.3.0]` に1.0.0のRE裏付け、着地扱い `[Game code推定]` → `[Game code 1.0.0]` |
| C-13 | 各§ | Q9、Q17、Q20、Q21、Q23、Q24、Q26、Q27 | 未解決 | `[未RE]` のまま |

### 集計（Q1〜Q27）

| 結果 | 件数 | 疑問 |
|---|---:|---|
| 解決 | 10 | Q1（刻み幅の決め方）、Q2、Q3、Q4、Q6、Q8、Q11、Q12、Q14、Q15 |
| 部分解決 | 9 | Q5、Q7、Q10、Q13、Q16、Q18、Q19、Q22、Q25 |
| 未解決 | 8 | Q9、Q17、Q20、Q21、Q23、Q24、Q26、Q27 |

---

## `research/re-todo.md` の更新案

### 1. 「Ghidraでまとめて解析する関数」の表の `collider` 行

「関数数・合計サイズ」の後に注記を足す:

```markdown
| `collider` | Marioの衝突・押し出し（Skew・clip・Upwarp） | §17〜§21 | 27 | 15,888 B |
```
→ 表の下に1行追記:
```markdown
- `collider` は `re100_all.c`（LunaKit `618613e`）で読み終わり、MASTER §20.9 の案にした（`research/pending/proposal-ghidra-collider.md`）。残りは下の「collision・skew・clip」の行。
```

### 2. 未RE表の「collision・skew・clip」の行を置き換え

```markdown
| collision・skew・clip | §2.7, §15, §17〜§21 | Marioの形の寸法と分類角の既定値（`PlayerColliderHakoniwa::init` 0x435e04, 1912 B / `PlayerCollider` ctor 0x42f784）、判定本体 `CollisionMultiShape::check` (0x3f67d4) / `callbackFromParts` (0x3f692c) / `callbackFromServer` (0x3f6ef8)、形のworld変換 `CollisionShapeInfoArrow/Sphere/Disk::calcWorldShapeInfo` (0x3f7dac / 0x3f8168 / 0x3f8468)、無名の補助関数 0x4338f0（押し出しの向き別の印）・0x433d98（足の矢印の枠への振り分け）、`rs::calcExistCollisionBorder` (0x55e820, 176 B)、`onCutCollideAffectDir`・`setWallBorderCheckType*`・`mIsValidGroundSupport`・`mIsDuringRecovery`・`resetPose`・`setCollisionShapeKeeper` の呼び出し側（`PlayerActorHakoniwa`・各state） | `PlayerCollider` 本体（collide・moveCollide・findCollidePos・calcResultVec*・calcGroundArrowAverage）は1.0.0 Ghidra decompileで解決（MASTER §20.9案）。CollisionParts / Octree / KCL / `al::Collider` は Decomp PR #1404（§2.7、§20.7、§20.8）。KCLの面の当たりと `thickness` の関係、行列同期・部品更新・衝突計算の順序は未 | — |
```

### 3. 「Ghidraでまとめて解析する関数」に次のグループ案を追加（任意）

```markdown
### `collider2` — Marioの形の定義と判定本体（§17〜§21の残り）

`PlayerColliderHakoniwa::init` (0x435e04, 1912), `CollisionMultiShape::check` (0x3f67d4), `CollisionMultiShape::callbackFromParts` (0x3f692c), `CollisionMultiShape::callbackFromServer` (0x3f6ef8), `CollisionShapeInfoArrow::calcWorldShapeInfo` (0x3f7dac, 436), `CollisionShapeInfoSphere::calcWorldShapeInfo` (0x3f8168, 252), `CollisionShapeInfoDisk::calcWorldShapeInfo` (0x3f8468, 444), `rs::calcExistCollisionBorder` (0x55e820, 176), 無名 (0x4338f0), 無名 (0x433d98), `PlayerCollider::PlayerCollider` (0x42f784)
```
（サイズ未記入のものは decomp `data/file_list.yml` で確認してから記入する。`collision.md` にあるctorのアドレス 0x42f784 も file_list で照合する。）
