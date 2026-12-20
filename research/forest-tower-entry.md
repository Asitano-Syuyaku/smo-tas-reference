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

## F10641〜10642のヒットストップ仮説

[推定] 1.0.0の停止中もLunaKitのframeとheartbeatは1ずつ進む。F10640のゼロでない速度を保ったまま座標が2f変わらず、F10643に1.3.0のF10641と同じ位置・速度・Facingへ進む。表示データの重複だけでは、復帰後もJumpに入らない点を説明できない。

[実装確認] LunaKitの `RunTasHook` はsequence更新前に状態を公開し、`RunTasHookScene` はscene本体のmovementより先にTASを処理する。`STAS::exeUpdate` は毎回triggerを消し、新規の押下だけを `buttons & ~previous` で立ててframeを進める。STASのF10640に指定したAの押し始めは、通常の1倍速なら表示F10641に反映される更新に当たる。

[Game code 1.0.0 / 推定] MASTER §29.6のscene stop中はMarioの入力読み取りが止まる。この2fに該当すれば、更新再開時にはAがholdだけになってJumpが出ない。stop 2・delay 2の単独要求なら、表示F10639に反映された更新でのhitが候補。Cappyの帽子ヒット・反射ヒットにこの設定があるのは1.3.0のromfs資料で、今回の1.0.0の反応名・要求元は未確認。

判別にはF10638〜10644のscene更新前の `SceneStopCtrl` のstop・delay、Marioの更新有無、Aのtrigger・holdを同時に記録する。Aの押し始めだけをSTAS F10642へ遅らせてJumpが戻るかも比較できるが、入力変更だけでは停止原因を特定できない。

元ソース: [LunaKitの状態公開](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/274f72e/src/main.cpp#L588-L606) / [scene更新順](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/274f72e/src/main.cpp#L187-L230) / [trigger生成](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/274f72e/src/smo-tas/STAS.cpp#L526-L535) / [STASのframe進行](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/274f72e/src/smo-tas/STAS.cpp#L744-L778) / [1.0.0のscene stop解析](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/0d3eb30/research/re/re-batch2/scene-stop/hitstop.md)

## 1.0.0の停止カウンターとA入力の実測

[詳細ログ](forest-tower-hitstop-100.csv)はReload Scene後のF10403〜10738、F10413を除く335件。前の1.0.0再走と共通の309件はMarioのstate、座標、速度、Facingがすべて一致した。sceneとcontrollerの参照先を照合しながら記録した。

**同じ行に異なる時点の値がある。** この区間の `frame` とMarioの値はLunaKitがsequence更新前に公開したもの。`stas_frame` は入力処理後の次のコマンド番号で、進行中は `frame + 1`。stop、delay、Aのtrigger・holdはwatch時点の直接読み取りで、対応するMarioの結果を見るには次の行を使う。最終行はシーン停止中。Aの列はNpadの押し始めと押下状態、stas_aはSTASが保持するボタン値のAビット。

| 公開frame | stop / delay | A trigger / hold | 次の公開frameで確認した結果 |
|---|---|---|---|
| 10638 | 2 / 2 | 0 / 0 | F10639 移動 |
| 10639 | 2 / 1 | 0 / 0 | F10640 移動 |
| 10640 | 2 / 0 | 1 / 1 | F10641 停止 |
| 10641 | 1 / 0 | 0 / 1 | F10642 停止 |
| 10642 | 0 / 0 | 0 / 1 | F10643 移動再開、SpinCap継続 |

**2fのscene stopとAのtriggerの重なりを確認。** AはNpadに届いた。解除時にはholdだけが残っており、Marioが押し始めを取得できなかったという§29.6の説明と一致する。PlayerInputの内部や停止要求元は未計測。1.3.0で同じ要求が出たか、Cappyと対象actorの位置・接触に違いがあるかは未検証。

## 1.3.0の詳細記録と1.0.0との比較

[1.3.0の詳細ログ](forest-tower-hitstop-130.csv)はReload Scene後のF10403〜10765からF10413を除いた362件。過去の1.3.0の2走とは、それぞれ全362件でMarioのstate、座標、速度、Facingが一致した。以前の「2f停止を挟まず」はF10640からF10641のJump遷移についての記述。1.3.0でもJump中に2f停止があった。

| 観測点（公開frame） | [1.0.0](forest-tower-hitstop-100.csv) | [1.3.0](forest-tower-hitstop-130.csv) |
|---|---|---|
| stop / delay が 2 / 2 になった行 | F10638 | F10644 |
| A trigger = 1 | F10640（2 / 0） | F10640（−1 / 0） |
| stop > 0 かつ delay = 0 | F10640〜10641 | F10646〜10647 |
| Marioの公開座標が前frameと同じ | F10641〜10642（SpinCap） | F10647〜10648（Jump） |
| F10660のstate | SpinCap | Hack |

共通335件すべてでNpadのA trigger・holdとSTASのAビットが一致した。Marioの初差はF10641だが、停止カウンターにはすでにF10638で差が出ている。この2走でAの押し始めがずれた形跡はない。停止要求の時期が6f違う原因は未特定。

1.3.0の `direct_x/y/z` はMario、`cap_x/y/z` はHackCapの姿勢情報から同時に読んだ座標。Marioの直接値は連続する全区間で次の行の公開座標と一致した。Cappyの直接値はF10643〜10649に (−1363.665, 1028.527, −1306.054) u で固定された。固定開始はstop / delayが2 / 2になる1行前。Cappyの位置だけでは接触先も停止要求元も判定できない。1.0.0ではCappy未記録のため、同じactorへのhitが6f遅れたとは断定できない。

## 1.3.0でのCappyとセノビーの接触

[actor・入力・乱数](forest-tower-actors-130.csv)と[24個のHitSensor](forest-tower-sensors-130.csv)を同じ走行で記録した。F10403〜10807のうちF10413を除く404件。以下のF番号はLunaKitの公開frameで、表中のnerve・sensor・stopはその行の直接読み取り値。

| F | Cappy・セノビー | stop / delay |
|---|---|---|
| 10638 | ThrowSpiralのstep 6。CappyのAttackの接触リストにセノビーのBodyとSwoonBodyが初めて並ぶ | −1 / 0 |
| 10640 | AttackはBodyとSwoonBodyを含む5個に接触。A triggerが立ち、MarioのnerveがJumpに変わる | −1 / 0 |
| 10642 | Attackの相手はSwoonBodyのみ。SpiralTail1〜5が有効になる | −1 / 0 |
| 10643 | SpiralTail1〜5の全てとAttackにSwoonBodyが入る | −1 / 0 |
| 10644 | CappyがReboundへ。Attackの相手はBodyとSwoonBody。SpiralTail1〜5は無効。セノビーのvYが−10から+26.1へ変化 | 2 / 2 |
| 10646〜10647 | Reboundのstep 2で停止。MarioはすでにJump | 2 / 0 → 1 / 0 |
| 10649、10653、10659 | Return → LockOn（SwoonBody参照）→ Hack。F10659にセノビーとMarioもHackへ | 0 / 0 |

**Attackの初接触からReboundまで6fある**。接触リストは反応の成立を保証しない。実行中の反応設定で、Cappyの「帽子ヒット」「帽子反射ヒット」はともにstop 2、hit effect用の停止が有効。セノビー自身の18件に正の停止設定は見当たらなかった。どのreactionが呼ばれたかは直接記録していない。1.0.0と比較する際は初接触、SpiralTail有効化、Rebound、停止要求を分けて見る。

### 記録の読み方

- actor表の `published_*` と `mario_state` はLunaKitの公開値。各actorのnerve・step・座標と入力、stop・delay、GlobalRandomの4語はwatchから直接取得した。進行中のMarioの直接座標は通常、次の公開frameの座標と一致する。F10412〜10415付近には欠測と更新時点のずれがある。最終行は一時停止中。乱数は比較用に保存し、因果関係は未検証。
- sensor表の座標は各行の読み取り時点での中心。接触リストを作った時点とずれる場合がある。`count` は全センサーの接触数。`contacts` はCappyのAttack・SpiralTail1〜5とセノビーのBody・SwoonBodyの8個だけ取得し、順に「|」で区切った。他の16個の空欄は未取得。同名の別個体は区別できない。
- 前の1.3.0詳細走行と重なる362件はMarioの公開state・座標・速度・向き、Aのtrigger・hold、stop・delayが一致。Cappyの直接座標も、前走だけが一時停止したF10765を除く361件で一致した。

## 両版の比較 — F10638の接触と反射

[1.0.0のactor・入力・乱数](forest-tower-actors-100.csv)と[1.0.0のHitSensor](forest-tower-sensors-100.csv)を、上の1.3.0と同じ項目で記録。F10403〜10723のうち両版で欠測したF10413を除く320件、センサーは各24個。以前の1.0.0の詳細ログとも共通309件でMarioの公開state・座標・速度・向きとstop・delayが一致した。

**同じF10638でCappyのAttackに同じ順序でBody、SwoonBodyが並んだが、1.0.0だけがその行でReboundになった。** ここで判定できるのは接触リストに入った時期と反応の差まで。攻撃メッセージの受理条件や更新順がどこで違うかは未確認。

| 直接読み取りの行 | 1.0.0 | 1.3.0 |
|---|---|---|
| F10637 | ThrowSpiral、Attackの接触数0 | 同左 |
| F10638 | Rebound、セノビーのvY +26.1、stop / delay = 2 / 2 | ThrowSpiral継続、セノビーのvY −10、stop / delay = −1 / 0 |
| F10640 | A triggerあり、停止1f目、MarioはSpinCap | 同じA triggerでMarioがJumpへ |
| F10644 | CappyはReturn、停止解除済み | Rebound、セノビーのvY +26.1、stop / delay = 2 / 2 |
| F10659 | MarioはSpinCap | Mario・Cappy・セノビーがHack |

- F10637までの共通234件で24個のセンサーの記録項目が全て一致した。F10637でAttackとBodyの中心間距離は両版とも189.669u、半径の和は190u。座標と接触リストの更新時点が違うため、これだけで判定の実行時点は特定できない。F10638のセノビー側のBodyとSwoonBodyは1.0.0で接触数0、1.3.0で2と3。Cappy側とは記録が非対称になる。
- F10637までCappyとセノビーの位置・速度、Cappyの回転、GlobalRandomの4語も一致。F10638で初めてこれらが分かれる。同一frame内の乱数消費順は未計測。F10414は直接読み取りのMarioのX・ZとCappyのstepに一時差があり、翌行には解消している。
- 全320件でNpadのhold・trigger、STASのボタン、左stickが一致した。両版で帽子ヒット・帽子反射ヒットの設定はstop 2、hit effect用の停止が有効。入力のずれや停止時間の設定差は見つからなかった。ゲーム本体とLunaKitの版別処理は独立に変更していないので、どちらが反応差を生んだかは未確定。

## セノビーの出現と6f差

[Game code 1.0.0] [Game code 1.3.0] 両版ともセノビーが帽子攻撃を受け付け、敵の帽子を飛ばすと、攻撃側にヒット反応を要求して自身は DamageCap に入る。版差はその手前にある。1.0.0 でも AppearFromGeneratePoint の step < 60 を調べるが、BlowDown 等の処理を飛ばした先で CapAttack を判定できる。1.3.0 は出現予約中、またはこの出現状態で step < 60 の間、ロックオン・帽子攻撃・Hack 開始を拒否する。接触リストにはこの間も相手が載り得る。

[推定] 両版の親 HostTypeNrvEnemy は F10584 で step 1、F10637 で54。1.3.0 では F10643 で60。各行の値を次の接触判定時の内部 step と仮定すれば、F10638 から F10644 までの差は 60 − 54 = 6 更新で説明できる。1.3.0 の Cappy.Attack は F10638〜10641 に Body と SwoonBody を含む接触があり、F10642〜10643 に SwoonBody のみ、F10644 に再び Body と SwoonBody に接触した。どのセンサーが受理したか、内部 SenobiStateEnemy の Nerve・step と受信結果は未計測。初回の攻撃が6f後に自動実行される証拠はない。

元ソース: [1.0.0 の SenobiStateEnemy::receiveMsg](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_capture.c#L94420-L94480) / [1.3.0 の出現中の帽子攻撃受付](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/732b97d/docs/re/forest_tower_cap.md)
