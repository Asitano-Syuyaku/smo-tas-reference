# KFR の SJ で接地が続く条件

[初期の Python モデル](../../tools/romfs/kfr.py) の `jump` は最初の面で法線速度の符号が変わる候補を残す。成功と失敗を分けるには、**次のフレームにも床の当たりが登録されたか**を追う必要がある。以下は保存済み Ghidra 出力から確認した条件と、[実測](trials.json.gz) での検算。

[C++ の接地処理と追加計測](simulator/src/jumpfire-notes.md) では掃引、支持、接地の継続を扱う。以下の 1.0.0 の条件と、[1.3.0 の Collider 観測](simulator/trace130/README.md) は版と根拠を分けて参照する。

## 支持だけでは接地が続かない

[Game code 1.0.0] 静止した岩と通常の足の矢印について、深さは「交点から矢印の下端までの長さ」。矢印が鉛直なら深さは `交点Y − 足元Y + 20`。次の区別が必要になる。

| 矢印の深さ | 登録先 | この1本だけ当たった刻みで起きること |
|---|---|---|
| 20u 未満 | 支持用 | 掃引は次の刻みに進む。床接触として記録されない |
| 20u ちょうど | 通常用 | 床なら押し出し量が0でも床接触を記録できる |
| 20u 超 | 通常用 | 床なら押し出しを計算し、床接触を記録する |

`CollisionMultiShape::check` は毎回両方の件数をクリアし、**通常用の件数だけ**が正なら真を返す。支持用の当たりは、同じ刻みに別の通常用の当たりがあるときに地面法線の平均に参加できる。支持用だけの刻みを次の刻みに持ち越さない。現行の `floor_hits` は深さの超過分が正のときだけ面を記録するため、境界の接触を落とす。押し出し量と接触の有無は別に保持する。

根拠は [結果の区分](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f170dc1a642e23fc5445960f7a8618743f6/research/re/ghidra100/re100_bulk.c#L14499-L14519)、[結果件数の初期化と登録](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f170dc1a642e23fc5445960f7a8618743f6/research/OdysseyDecomp/src/Player/CollisionShapeKeeper.cpp#L113-L143)、[刻みごとの判定](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f170dc1a642e23fc5445960f7a8618743f6/research/re/ghidra100/re100_bulk.c#L13890-L13952)、[通常用の走査と平均法線](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f170dc1a642e23fc5445960f7a8618743f6/research/re/ghidra100/re100_all.c#L4178-L4202)、[矢印の押し出しと床登録](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f170dc1a642e23fc5445960f7a8618743f6/research/re/ghidra100/re100_all.c#L4332-L4556)。

## 床接触のカウントと Jump の終了

[Game code 1.0.0] 前処理の掃引が省略された通常のフレームは、移動する前の開始点から調べる。刻みの最後に床がなくても、途中で床を登録していればそのフレームの床接触は残る。連続接触カウンタは `collide` ごとに床の記録があれば1増え、なければ0に戻る。面IDの一致も、速度が面に向かっていることも加算条件にはない。

Jump の着地判定は空中移動更新の前に行う。通常の `isOnGround` は床の記録があり、`dot(normalizeOrZero(v), n) < 0.001` なら真。速さ30u/Fなら、面から離れる向きに約0.03u/F未満でも成立しうる。ForceRun 中は追加で `dot(gravity, v) > 0` が必要になる。Run が旧法線を選ぶ際、連続接触1回なら重力の逆、2回以上で接触中なら記録した床法線を使う。したがって2回目を確認する前に最初の面で速度を変換すると早過ぎる。

根拠は [掃引と接触カウンタ](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f170dc1a642e23fc5445960f7a8618743f6/research/re/ghidra100/re100_all.c#L3086-L3157)、[開始点を調べる分岐と移動補正](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f170dc1a642e23fc5445960f7a8618743f6/research/re/ghidra100/re100_all.c#L3360-L3450)、[着地判定と空中更新の順](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f170dc1a642e23fc5445960f7a8618743f6/research/re/ghidra100/re100_bulk.c#L71902-L71981)、[ForceRun 分岐の名前の照合](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f170dc1a642e23fc5445960f7a8618743f6/research/OdysseyDecomp-prs/pr-1327/files/src/Player/PlayerStateJump.cpp#L633-L637)、[2種類の着地判定](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f170dc1a642e23fc5445960f7a8618743f6/research/re/ghidra100/re100_bulk.c#L109970-L110040)、[許容値の厳密な比較](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f170dc1a642e23fc5445960f7a8618743f6/research/OdysseyDecomp/lib/al/Library/Math/MathUtil.cpp#L202-L204)、[初回接触](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f170dc1a642e23fc5445960f7a8618743f6/research/re/ghidra100/re100_all.c#L11348-L11368)、[旧法線の選択](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/a3c56f170dc1a642e23fc5445960f7a8618743f6/research/re/ghidra100/re100_bulk.c#L102850-L102883)。

## 476F に差が出る6本

[実行log 1.3.0] [展開方法](README.md#最初に実行するもの) に従い、面42553の KCL 法線を n とする。watch の位置 p と速度 v から `補正 = p[476] − p[475] − v[476]` を計算した。補正の単位は u、速度は u/F。全例で法線方向の速度が正から負になる。

| ログ | 475F v·n | 476F v·n | 476F 補正·n | Jumpfire |
|---|---:|---:|---:|---|
| base8 | +0.57108 | −0.64842 | +0.64867 | 成功 |
| sj1 | +0.58282 | −0.63581 | +0.63622 | 成功 |
| rc232 | +0.37331 | −0.84089 | +0.84123 | 成功 |
| sj5 | +0.54365 | −0.67514 | −0.00011 | 失敗 |
| rc138 | +0.57458 | −0.64500 | −0.00035 | 失敗 |
| rcL | +0.37960 | −0.83477 | −0.00022 | 失敗 |

成功3本では `補正 ≈ −(v[476]·n) n` となり、ベクトル誤差の長さは0.0005u未満。失敗3本では補正自体が0.0005u未満。初回の位置だけを合わせたモデルの検証には、**476F の補正を実測から渡さずに、この差を再現する**という目標が使える。

[Game code推定] 成功時の値は、掃引の開始に近い位置での非ゼロの押し出しが、残り移動の面に入る成分を除いた場合と合う。面42553の採用、接触した刻み、実際の足の姿勢と余裕境界での丸めは watch にない。成否差が浮動小数点の丸めだけによるとは判断できない。
