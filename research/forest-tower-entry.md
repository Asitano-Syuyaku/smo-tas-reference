# 森の塔の入場付近からの記録（2026-12-20）

[ForestWorldTowerStage の278件](forest-tower-entry.csv)。scenario 1、ゲームのversionは未確認。yuzu MCP のwatchを開始した時点で、すでに塔内のF10412、PlayerStateBind、座標は約 (0, 0, 2340) だった。ロード開始や入場直後の最初のframeは特定できない。F10689のシーン停止までLunaKitのframeは連続。F10412の停止中は重複をまとめた。F10413以降はheartbeat、seq、表示フレーム番号も1ずつ進んだ。stateは先頭32バイトを記録した。

| F | 観測 |
|---|---|
| 10412〜10450 | Bind。Zが2340から2150へ移動 |
| 10451〜10461 | Jump → SpinCap → HipDrop → HeadSliding |
| 10491〜10493 | Rolling → Jump |
| 10524〜10533 | SpinCap → HipDrop → HeadSliding |
| 10561〜10590 | Jump → HipDrop → HeadSliding → Rolling |
| 10625〜10671 | SpinCapのまま。途中にJumpは観測されない |
| 10672〜10689 | RunHakoniwa2D3D。F10678で水平速度がゼロになり、F10680でFacingが約163°から343°に変化 |

## 再走時の比較点

ロード名と同名の `start-end.stas` ではF10638に左stick (−28377, 16383)、F10640〜10647にA、F10648にA解除を指定する。実際の入力受理は未計測。

- F10640〜10642は座標 (−1860.515, 899.993, −824.320)、速度 (+4.871, −7, −26.605)、Facing 91.11° が3標本とも同値。水平速度を持ったまま座標・速度・Facingが連続で同値になるのは今回の区間ではここだけ。
- F10643は速度 (+26.907, −7, −1.132)。水平速度方向は169.63°から92.41°へ約77.22°変わり、Facing 92.41°と揃う。方向は atan2(vX, vZ) で算出した。

前回の[Moonwalk記録](moonwalk/forest.csv)はForestWorldHomeStageでF9521まで。塔の同一区間を比較できる過去の座標ログは見つかっていない。この2fの停止が前回との相違点か、何が停止を起こしたかは未確定。

## Reload Scene 後の比較（SMO 1.3.0、Bike EX MOD オフ）

[再走の記録](forest-tower-reload-130.csv)はF10403〜10775の372件。versionとMOD設定はユーザー申告。両走ともForestWorldTowerStage、scenario 1、ロード名は `start-end.stas`。前回のversionは未確認。versionとMOD設定の両方が変わっているため、どちらが差を生んだかは切り分けられない。

前回と同じF10412〜10689をLunaKitのframe番号で照合した。F10412のBind位置とF10451のJump遷移が揃うため、時間の補正は行っていない。再走のF10412→10414でwatchのseqは530→531、heartbeatは13178→13180と進み、F10413は欠測。補間せず比較対象から除いた。

**最初に観測した差はF10641**。F10640までの比較可能な228件はstate、XYZ座標、速度3成分、Facingがすべて一致。F10641〜10689の49件はすべてstateが違う。

| frame | 前回 | 再走 |
|---|---|---|
| 10640 | SpinCap、Y = 899.993 | 同じ。STAS上のA開始 |
| 10641 | SpinCap、前frameと同値 | Jump、Y = 900.027、vY = −7 |
| 10642 | SpinCap、前frameと同値 | Jump、Y = 919.527、vY = +19.5 |
| 10643 | SpinCap、Y = 900.027 | Jump、Y = 939.027 |
| 10660 | SpinCap | Hack |
| 10689 | RunHakoniwa2D3D | Hack |

前回のF10643と再走のF10641は、座標・速度・Facingの全7成分が記録精度で一致する。前回見えた約77°の方向転換は再走でも起きた。違いは、再走では直前の2fの停止がなく、方向転換したframeにJumpへ遷移したこと。前回の停止の原因とA入力の処理順は未観測。

## 同じ条件での再現確認（SMO 1.3.0、Bike EX MOD オフ）

[2回目](forest-tower-reload-130-repeat.csv)と[1回目](forest-tower-reload-130.csv)をReload Scene後のLunaKitのframe番号で照合した。F10403〜10774で両方にある371件すべてで、state、XYZ座標、速度3成分、Facingが丸めずに一致した。最初の走行と比較する区間（F10412〜10689）では277件。F10413は両方で欠測した。2回目はF10774で停止したため、このframeだけflagsのシーン停止ビットが異なり、F10775は比較対象外。

両回ともF10640のSpinCapから2f停止を挟まずF10641でJump、F10642でvY = +19.5、F10660でHackに入った。今回の条件で同じ動きを2回観測できた。最初の走行との違いがversionとMODのどちらに由来するかは未確定。

## 1.0.0に戻した再走（Bike EX MOD は設定上オフ）

[今回の記録](forest-tower-reload-100.csv)はReload Scene後のF10403〜10712の309件。F10413は欠測。versionはユーザー申告。記録後に確認したyuzuの保存設定ではSMOの無効化一覧に `fs-BikeSteelEx` が入っていた。実行中のファイルの読み込み状況までは未確認。

- [最初の走行](forest-tower-entry.csv)と重なる277件はstate、座標・速度各3成分、Facingがすべて一致した。
- 1.3.0の2走とはそれぞれ309件を比較。F10640までの237件は一致し、F10641からF10712までの72件で差が出た。今回もF10640の値がF10641〜10642で繰り返され、F10643で移動を再開した。SpinCapのままF10660を通過し、F10672にRunHakoniwa2D3Dに入った。

Bike EX MODが設定上オフでも2f停止とJump不成立が再現した。今回の比較ではversionごとに結果が分かれたが、停止を起こしたイベントや過去の1.0.0成功時との条件差は未特定。
