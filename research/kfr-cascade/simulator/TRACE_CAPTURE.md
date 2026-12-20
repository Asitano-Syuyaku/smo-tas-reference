# 次に必要な LunaKit 計測

目的は、ログの軌道をモデルへ渡すことではなく、最初に分岐した演算を特定して
同じ入力から予測すること。1.0.0 の関数名は目印のみ。1.3.0 で同じアドレスと仮定しない。

## A. まず g15 一本

通常の watch 座標・速度・Facing に加え、初めは F331–335、F349–353、F369–373、F389–393。
記録箇所は `PlayerActionSlopeSlideControl::update` と `PlayerStateRolling::restartRolling`
の入口と出口。フレーム番号は既存 watch と同じ `qtf` を使う。

| 区分 | 最小の項目 |
|---|---|
| 速度 | update 前、update 後、restart 前後、次Fでの hop 処理後の XYZ |
| 地面 | 前回フレームの床法線、SlopeSlideControl が保持した法線、Collision の現在法線、相対速度での接地判定、just-land、面ID |
| 動作 | 状態と step、shake accepted、boost accepted、tier、押し出し手前の姿勢 quaternion |
| 入力 | 量子化入力と `calcMoveInput(..., up)` のワールドXYZ、画面基準が必要なときだけ `PlayerFunction::getPlayerViewMtx` |

F298–333 の一部ではこれまでの実測と一致しているので、最初から113F全部に詳細フックを付ける必要はない。
F331–335 で「衝突から返る法線・slide controller の旧法線・hop 後速度」のどれが先に違うかを比較する。
ここで差がカメラ側と確定した場合だけ F298–411 の view matrix 時系列を追加する。

## B. 成功/失敗3本で岩を切り分ける

まず `base8`（成功）、`rc232`（成功）、`sj5`（失敗）の F474–477。
これで原因を同定した後に残り3本も取り、6本はもれなく検証する。
全フレームの全メモリは不要。

- `PlayerColliderHakoniwa::updateCollider` へ入った **要求移動XYZ**。watch の速度と同じと決め打ちしない。
- `PlayerCollider::collide` の開始/終了位置と前回/今回の collider quaternion、形状セットとスケール。
  事前掃引・先頭ステップの省略有無。形状が差し替わった場合は前のセットも。
- 各 `findCollidePos` サブステップの率と再掃引番号、`LegFront/Left/Right` の始点/終点、
  KCL instance/face ID、交点、法線、深さ、通常と支持の区分。足3本以外に regular 接触があるなら種類とIDも。
- `calcResultVecArrow` の採用床法線、実際の押し出しベクトル、補正後移動、floor 登録、連続接触数。
- F477 Run に入る手前の `rs::isOnGround` の法線・速度内積と、旧法線を選んだ側の値。

出力は JSONL/CSV どちらでも可。浮動小数点は **少なくとも float32 を往復できる9桁の有効数字**、
または生の float32 ビット列。フェーズ前後を同じ watch フレームに紐づける。
実測の F476 補正や成否はモデル入力にはしない。

### 既存 watch の比較 CSV がある場合

座標・速度・Facing の比較 CSV は基準との差を出す用途に使う。それだけでは
「姿勢が違って足レイを外した」のか「同じ当たりでも通常/支持の区分が変わった」のかを区別できない。
まず base8 と rc138 の473〜477Fだけ。描画やフレーム進行への影響を抑えるため、計測区間中は
メモリに貯め、区間終了後にまとめて出力する。各行に `watch_frame`、`phase`、掃引の
`retry_index` と `substep_index`、`leg_id` を付ければ既存CSVと突き合わせられる。
フックを入れた状態でも、元の watch の位置・速度・状態が非計測版と一致することを先に確認する。

## 取得済み

B は6本すべて取得済み（[1.3.0 Collider 計測](trace130/README.md)、[6本の計測](trace130/routes/README.md)）。
476F の最初の掃引で LegFront が通常当たり（深さ20以上）になるかどうかで、Run に移るかが分かれた。
g15 の A（F331–335 などの SlopeSlideControl 内部の値）は未取得。296〜480F の入力とカメラは取得済み。
