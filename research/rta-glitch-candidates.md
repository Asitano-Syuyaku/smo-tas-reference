# RTA向けグリッチ・短縮候補

2026-12-13時点の調査メモ。特記のないコード根拠はSMO 1.0.0。各手順の実機・エミュでの再現、入力猶予、実時間、現行RTAで使うバージョンへの適用は未確認。Wikiとの照合範囲は各節のリンク先。

## MetroのRCレースで#32を残したまま#73を出す

All MoonsなどでMoon Rock解放後に両方を取る場合、1戦目の報酬を取りに行ってNPCへ戻る往復を省ける可能性がある。[SMO WikiのMetro一覧](https://smo.wiki/Metro_Kingdom)はRC Car Champ!（#73）の前提にRC Car Pro!（#32）を挙げ、[Primaの攻略](https://primagames.com/eguides/super-mario-odyssey-eguide/metro-kingdom/power-moon-locations)も#32を先に取る手順を示す。検証点は**#32を出現させただけで次のレースに進めるか**。

**[Game code 1.0.0]** Moon Rock解放後は両方の報酬がリンクされる。両方未取得なら、初回の成功時に `RadiConRaceWatcher::tryAppearShine` は#32の出現フラグを立ててから#32を出し、そこで報酬判定を終える。次の判定時にこのフラグが残っていれば#32の取得確認を飛ばし、タイムが第2基準未満かつ#73が非出現なら#73を出す。結果演出から待機へ戻る処理にはフラグの解除が見当たらない。NPCがこの状態で再Captureを受け付けるかは未確認。

**romfs 1.3.0** — `ObjectData/RadiConRaceWatcher.szs` の `ActorParam.byml` では基準が35秒と26秒。`StageData/RadioControlExStageMap.szs` のMap BYML全15要素中、両方のリンクがあるのは先頭を0とした要素7のみ。以下は配置値で、演出後の実測位置や1.3.0のコード分岐は未確認。

| 対象 | 配置ID | 座標 (X, Y, Z) |
|---|---|---|
| RadiconNpc | obj270 | (-800, 350, -3500) |
| obj279のShineActor（#32） | obj280 | (-1200, 400, -3500) |
| obj279のShineActorLv2（#73） | obj337 | (-1000, 500, -3500) |

1. 両方未取得の状態で、まず3周を26.00〜34.99秒で走り、#32だけが出たことを確認する。
2. #32に触れず、退室せず、Capture解除後すぐ同じNPCを再Captureする。次の3周を26秒未満で走る。
3. #32が未取得のまま#73が出るか、NPCに近い#73から取って#32も回収できるかを記録する。再挑戦できない、#32が消える、#73が出ない場合はどこで止まったかを分ける。
4. 成立したら、#32を先に回収してすぐ再挑戦する手順と比較する。2戦目の走行タイムを揃え、1戦目の結果表示から2枚回収後の退室までを測る。

[報酬リンク](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_mapobj.c#L126737-L126747)・[出現条件と待機処理](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_mapobj.c#L126924-L127011)・[結果演出](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_mapobj.c#L127173-L127247)・[Capture解除](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_capture.c#L152468-L152495)

## Moon Escapeの門を移動中に攻撃する

- **対象** — 1P Any%などのMoon Escape最終部屋。
- **確認した挙動** — 4本目の柱が崩れ始めると、門はパンチと炎の壁命中を受け付ける。1発目が柱の崩壊演出に割り込むと透明壁が残り、外から炎を当てて門を攻撃し続けられる。門への6発目が5発目の演出完了より早い場合、床を下げるスイッチが飛ぶ。脱出用pylonの起動スイッチは17発目の演出完了時に別途入る。1.3.0でも門の攻撃受付と床の切り替えの構造を照合済み。
- **試行** — 4本目の柱への最後の一撃を起点に、現行手順、門への早い初撃、6発目の早当てを比較する。pylonへのbindと発射を記録し、透明壁が残って中央へ入れない時間も含めて測る。
- [1.0.0の門の処理](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_mapobj.c#L102971-L103190)・[1.3.0との照合](https://github.com/Asitano-Syuyaku/smo-practice-3/blob/b8da10a/docs/re/moon_basement_invisible_wall_opus.md)・[透明壁の公開報告](https://www.reddit.com/r/SuperMarioOdyssey/comments/12h4hn5/)・[MASTERの見えない壁の記述](../SMO_TAS_Technical_Reference_MASTER_FINAL_AUDITED_2026-08-16.md#206-object由来の見えない壁moon-kingdom地下-100-code)

## MetroのRC籠で降車位置を使う

- **対象** — Remotely Captured Carを取るルート。既知のScooter Clipでは乗車したまま車体を傾けてMarioの頭の判定を籠に入れる。
- **確認した挙動** — 車体の接地衝突を集計した結果、前後両方の球に接触があると、降車時にMarioを車体のローカル座標 `(0, 50, -80)` に置いて衝突状態をリセットする。降車の受付はそのフレームの通常の車体姿勢更新より早い。
- **試行** — 籠の端に車体後方を向け、籠方向にスティックを入れながらZLで降車する。通常の傾け、降車のみ、傾け直後の降車を同じ開始位置から比較する。候補地点での前後両球の接触、次フレームの押し戻し、Moon取得と入力猶予を記録する。
- [Scooter Clip](https://smo.wiki/Scooter_Clip)・[降車処理](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_mapobj.c#L106701-L106776)・[衝突状態のリセット](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_bulk.c#L63031)

## MetroのHigh-Rise Buildingで回転バーから建物側へ離脱する

- **対象** — All MoonsのHanging from a High-Rise。WikiにはシークレットMoon側から屋上へ行くMetroidと2P Skewがある。
- **確認した挙動** — バーにぶら下がる `GrabCeil` 中は通常の移動衝突による押し出しが省かれる。バーの移動に追従し、離脱時は姿勢と衝突状態を更新する。
- **試行** — 1組目の回転架台で建物に近い赤いバーを掴み、建物への最接近を前後して建物側へ振ってA/Bで離脱する。壁の反対側に残れるか、バーを1本飛ばして次の足場へ届くかを確認する。同じバーを掴んでから同じ足場に着地するまでを比較する。
- [High-Rise Building](https://smo.wiki/High-Rise_Building)・[バーの場所と通常手順](https://primagames.com/eguides/super-mario-odyssey-eguide/metro-kingdom/power-moon-locations)・[衝突処理](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/618613e/research/re/ghidra100/re100_all.c#L3004-L3270)・[離脱処理](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_bulk.c#L69955-L70127)

## SandでBullet Billを手放して木箱を壊す

- **対象** — Reverse Jaxi後のInside a Block Is a Hard Place。
- **確認した挙動** — 手動解除後のBullet Billは機首方向に加速しながら飛行を続ける。壁へ十分に向かって衝突すると爆発の判定を送る。
- **試行** — 木箱への直線が通った時点でZL解除し、弾が向かう間にMarioをMoonの出現位置へ寄せる。現行の誘導手順と、同じ足場からMoon取得までを比較する。箱に届く高度、解除後の減速、誘導ルートに対するCaptureの所要時間も含める。
- [Reverse Jaxi Skip](https://smo.wiki/Reverse_Jaxi_Skip)・[解除後の飛行](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_capture.c#L62810-L62855)・[衝突時の爆発](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_capture.c#L62676-L62717)

## Ruined Dragonの弱点を2P Cappyで叩く

- **対象** — 2PのRuined Dragon戦。Marioを弱点の真上に運ぶ時間を省ける可能性がある。
- **確認した挙動** — 兜が外れ、頭の当たり判定が対象で、ダウン中の `Tired` か起き上がり予備動作の `UpSign` なら、竜はMarioのGround Poundに加えて `CapHipDrop` を受け付ける。CappyはGround Poundによる接地時、接触した地面のセンサーへその判定を送る。
- **試行** — 最初のダウンで最後の杭を抜き、Marioを弱点から離したまま、2P Cappyを弱点の真上から落とす。通常手順と杭が抜けてからダメージが入るまでを測る。
- [通常のRuined Dragon戦](https://www.mariowiki.com/Ruined_Dragon)・[竜のダメージ判定](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_boss.c#L35051-L35110)・[Cappyの接地判定](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_bulk.c#L26403-L26426)

## Pokioで回転輪からすぐ再突きする

- **対象** — Bowser’s KingdomのOuter Wall。All MoonsのSpinning Towerでも同じ組み合わせを試せる。
- **確認した挙動** — Pokioは刺した面の位置と法線を毎フレーム更新する。刺さりのstep 20以降に振り、曲げが0.7以上なら、逆曲げ方向の水平速度成分は37.5u/fr。振りで飛び出した直後からX/Yで再突きできる。振りジャンプ自体は公開済み。
- **試行** — Outer Wall上段の回転輪で次の固定壁が見え始める位相から振りと再突きを重ね、中継の刺しを1回省けるか確認する。Spinning Towerでは最初の回転ブロックの外角から次の固定ブロックが候補。
- [Pokio Skip](https://smo.wiki/Pokio_Skip)・[Spinning Tower](https://smo.wiki/Spinning_Tower)・[Pokioの振り操作](https://mario.mtwildwood.net/odyssey/captures/pokio/)・[刺さりと振りジャンプ](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_capture.c#L118711)・[再突き](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_capture.c#L118366)

## SeasideのTimer Challenge 1を2P Cappyで開始する

- **対象** — Seaside Kingdom Timer Challenge 1（#27）。Hot Spring Island南側の海底に赤いスイッチと8-bit土管がある。
- **確認した挙動** — `HipDropSwitchTimer` はCappyの `CapHipDrop` を受けて起動動作へ移る。スイッチへの判定が通ると、Marioの位置にかかわらず同じ起動処理に入る。この地点の配置と水中でのCappyの到達は未照合。
- **試行** — Cappyを赤いスイッチへ落としながら、Marioは土管入口へ先行する。通常のMarioによるGround Poundと、海底の割れ目に入ってからMoon取得までを比較する。Cappyが水中でスイッチの上面に届くかを最初に確認する。
- [通常のTimer Challenge 1](https://primagames.com/eguides/super-mario-odyssey-eguide/seaside-kingdom/power-moon-locations)・[2P Cappyの操作](https://smo.wiki/2P)・[スイッチの判定](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_mapobj.c#L84019-L84067)

## 夜MetroのMechawigglerで再出現先のレールを予測する

- **対象** — Any%で、Mechawigglerを2回目の壁フェーズで倒し切れず、地上突進を挟んでやり直す場面。
- **確認した挙動** — 1.0.0の `Mofumofu::exeWallSinkRise` は直前のレールを除外する。最初の有効候補で呼ぶ `getRandom(1)` は常に0を返し、以降の有効候補は抽選なしで上書きする。したがって、最後に並ぶ有効レールが選ばれる。どの点から出るかと進行方向には乱数が残る。
- **配置照合** — 手元の夜Metroの `CityWorldHomeStageMap` では、初期の `rail184`、通常の `rail183`、`rail182` の順に登録される。1.0.0の選択分岐を当てると、初期の次は `rail182`、そこから再出現するときは `rail183`。配置に対して高さ制限を適用した結果、両方の通常レールにそれぞれ11の出現候補がある。Wiki掲載の通常の第2フェーズの22パターンは、11地点と2方向の組み合わせに対応する。
- **試行** — わざと第2フェーズを1回失敗し、突進後の再出現を録画する。先に `rail183` 側へ砲口を向けた場合と、出現を見てから向けた場合で、最初の有効弾と撃破時刻を比較する。現行バージョンのレール選択は未照合。
- [Mechawigglerの既知パターン](https://smo.wiki/Mechawiggler#Patterns)・[レールの登録順](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_boss.c#L108864-L108923)・[再出現時の選択](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_boss.c#L115715-L115766)・[出現点の高さ制限](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_boss.c#L116293-L116433)

## Woodedの縦並びの音符を種で取る

- **対象** — All MoonsのTaking Notes: Stretching（#68）。Iron Cage下の北壁に音符が縦に並ぶ。
- **確認した挙動** — 3Dの `NoteObj` は `SeedItemGet` でもト音記号を起動し、出現した音符を回収する。花の種などは、速度や状態の条件が合うとこの判定を送る。
- **試行** — ト音記号に当てた種が同じ軌道で最初の音符にも届くかを確認する。種を使って片側の列を取りつつMarioは反対側へ移動し、UprootのCaptureと伸縮の回数を減らせるかを測る。種の調達にかかる時間と、ト音記号で送信が通った後も種が音符へ進むかを確認する。
- [Taking Notes](https://smo.wiki/Taking_Notes)・[Wooded #68の通常手順](https://supermarioguides.com/guides/super-mario-odyssey/wooded-kingdom-power-moons-55-76-moon-rock/)・[音符の取得判定](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_mapobj.c#L111600-L111671)・[種の送信処理](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_bulk.c#L7312-L7375)

## 照合で絞れた条件

- **Woodedのトンネルのナッツ** — 1.3.0の `ForestWorldHomeStageMap.szs` の先頭要素にはMoon入りの `TreasureBoxWood` が9個ある。1.0.0では[Ground Pound系の判定で直接開く](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_mapobj.c#L179727-L179773)。Marioの到着前に2P CappyでトンネルのナッツにGround Poundする案は[2025年のDiscord記録](../sources/discord/raw/strategy-routing_2024-05-20_to_2026-07-17.json#L32992-L33001)に既出。
- **MetroのShermで奥のMoon Shardを1発で2枚取る案** — 1.3.0の `ShootingCityExStageMap.szs` でobj63の配置点 `(-800,1700,-9500)` からobj61の `(-1000,2700,-11450)` へ線分を引くと、約10.3%の地点 `(-820.5,1802.7,-9700.3)` でobj1714の地形（`ShootingCityExStep000.kcl`）と交差する。両配置点を直線で通す射線は見送り。取得判定の端をかすめる射線や実際の弾の衝突は未検証。[1.0.0の弾側](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_capture.c#L100368-L100389)・[Shard側](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_mapobj.c#L9604-L9631)

- **Cookatiel** — 空中Ground Poundのオブジェクト向け攻撃判定は、ボスが直接ダメージに使うGround Poundの判定と異なる。Lava Bubbleで腹に当てて吐くまでの待ちを短縮する手順はWiki掲載済み。 [Cookatiel](https://smo.wiki/Cookatiel)・[ボス側の判定](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_boss.c#L26279-L26364)・[Mario側の送信処理](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_bulk.c#L37641-L37680)
- **Globe storage** — 1.0.0ではCappyを地球儀に載せた時点の未投入Moon数を保存し、クリア前の投入と解放判定に使う。最後の必要Moonを取る前に地球儀へ仕込む案は、追加分をそのまま投入できる前提が成立しない。 [Globe storage](https://smo.wiki/Globe_storage)・[Moon数を記録する処理](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_mapobj.c#L148956-L149024)・[投入を確定する処理](https://github.com/Asitano-Syuyaku/Lunakit-private/blob/01176cd/research/re/ghidra100/re100_mapobj.c#L150587-L150655)
