# 初期 Rolling の独立診断（走破モデルの合格判定ではない）

観測は `race0.json`、再生入力は `g15.tsv`。`race0` に含まれるのは位置・速度・向き（yaw）・状態IDで、カメラ、コライダーの連続接地数、平均法線、姿勢のクォータニオンは含まれない。以下の一段の診断では観測の前フレームを使うが、走破シミュレーターには与えない。

## 最初のずれ

旧トレースでは F300 の hop（水平20、鉛直10.5）のあと、F301 に水平20.07、鉛直8.869395へ動いた。実測は水平20.000084と azimuth 224.8252° を維持し、鉛直はちょうど9.0。次のフレームからも空中で水平方向は変わらない。F301 は最初の振り入力 F315 より前で、ゲームのもともとの空中 Rolling 更新は stick を読まない。旧モデルは前の床法線を次のフレームでも再利用した。ゲームは空中分岐で slope controller の `mGroundNormal` を重力の反対向きに更新する。法線管理を修正した後、独立トレースでも F301 の鉛直9.0、F300→301の水平一定を確認した。その時点の小さな初期角差（約0.171°）は残る。

[PlayerActionSlopeSlideControl::update](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerActionSlopeSlideControl.cpp#L122-L157) の `mGroundNormal` と `slerpUpFront`、[Roll Start の呼び出し順](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L7153-L7234)、[Squat Brake の `slerpUp`](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/3e71f89/research/OdysseyDecomp/src/Player/PlayerStateSquat.cpp#L139-L160) を参照。F298 の押し戻しは yaw-only の KCL 診断と比べ Z 方向が約0.03u違う。初期姿勢により接触面・法線が違う可能性があり、カメラ角を調整して最初の hop を合わせる根拠はない。

## Normal のカメラ

シナリオ5 `CameraParam.byml` の countdown ticket `obj2903` は固定、AngleH45、AngleV10、Distance1000。配置の Y 軸回転は −135°。固定カメラの実装では H は `eye − lookAt` の角度なので、ゾーン回転なしなら前方は225°。g15の生 stick `(-21255,24937)` は極角130.442545°、この基準でゲーム水平方位265.442545°になる。近傍の `obj2381` は制限付きフォローでピッチ0°を指定するが水平角を指定しない。既定チケットも制限付きフォロー。Assetだけではカウントダウン終了後の実行時チケット、補間、yaw、入力方向の補正を確定できない。

平地で候補の225°を使う一段診断では、KCLから得た法線 `n`、旧法線から n に回した面内速度 `t`、`side=normalize(n×t)` に対し `0.998*t + side*0.4*dot(side,stick) - 7*n`。F315の実測3D速度との差は約0.000006u/F、F332は約0.00155u/F。逆に観測から横加速の射影だけを解くと、F315のカメラ方位は224.999°または323.766°。固定チケットは前者を支持する。F332は225.287°または326.551°で、法線と入力補正の近似も含むため、0.287°の実際の変化は立証できない。

[固定カメラの AngleH 規約](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f170dc1a642e23fc5445960f7a8618743f6/research/OdysseyDecomp/lib/al/Library/Camera/CameraPoserFix.cpp#L27-L60)、[`calcMoveInputImpl` の変換と snap](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/d6214cb/research/re/ghidra100/re100_bulk.c#L52451-L52657) を参照。Normal から Absolute に変えるのは F412 であり、F411 までは固定yawの見積もりを使う場合でも Normal として扱う。

## Motion と着地直後 Boost

STASは加速度・角速度を書き、姿勢を単位行列にする。g15の振りは `a=(0,3,0)` を1F、間は0。LunaKitのREで `m=|(1.5ax,ay+1,1.5az)|` の6サンプル移動平均をとる。入力フレームは `m` が1→4、移動平均は1→1.5、倍差分は1.0（立ち上がり閾値0.2超）。次のフレームの平均は1.5のままなので差分0、ピーク閾値1.3を満たし、一度だけ認識する。この判定を対応TSV118本に計算した範囲では `prev.shake` との相違0。任意の連続パルス、加速度のみ・角速度のみの入力、ゲーム側の停止、センサー欠落までは保証しない。

g15 の認識フレームは F316/333/351/371/391/399/412/438（F522までを列挙）。F399は実測で空中なので振りの認識と roll boost の成立を分ける。この直前のロール接地・速度のずれが、旧モデルで別の boost を起こした。

`restartRolling` は着地直後だけ水平Facingに加速し、床値の計算は実際の床法線で行う。観測の前フレームを使い、水平Facingと接地面Facingを一段ずつ比較した差（実測速度との差、u/F）は以下。

| F | 接地面に沿って加速 | 水平に加速 | 選ぶべき処理 |
|---:|---:|---:|---|
| 316 | 0.000088 | 0.118910 | 接地継続なので接地面 |
| 351 | 0.842239 | 0.006102 | F350に初接地、水平 |
| 371 | 0.873190 | 0.011785 | F370に初接地、水平 |
| 391 | 1.302710 | 0.020351 | F390に初接地、水平 |

[STASのセンサー書き込み](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f170dc1a642e23fc5445960f7a8618743f6/src/smo-tas/STAS.cpp#L426-L465)、[JoyPadAccelPoseAnalyzerの命令対応RE](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/JoyPadAccelPoseAnalyzer.md#L69-L161)、[`restartRolling` の二つの法線](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L7464-L7507) を参照。`isCollidedGround`（振りからの再開判定）と `isOnGround`（坂処理分岐）も、前者に速度条件がない点で別物。

## 次に必要な実測

- F297–317、F330–352、F369–372、F389–413: `PlayerFunction::getPlayerViewMtx` の実値（view の全3×4）、`PlayerInput::calcMoveInput` の出力、入力に渡された up と area/wall snap 情報。特に床上の F315/316/332/333/351/371/391/412 を優先。
- 同じ更新内の `PlayerCollider` の `isCollidedGround` と `isJustLand`／連続接地数、平均床法線・採用面、sweep 前後の姿勢クォータニオンと `mGroundNormal`、`restartRolling` の直前・直後速度、`exeStart` の前後速度。描画後の位置だけでは「正しい視点＋誤った法線」と逆の組合せを一意に分解できない。
- 派生入力でセンサー動作が違う場合のみ、`JoyPadAccelPoseAnalyzer::isSwingLeftHand/RightHand` と controller の sensor count。現行 g15 の最初のずれについては、この追加採取の優先度は低い。
