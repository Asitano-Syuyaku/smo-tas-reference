# Discord原資料のチャンネル一覧

`raw/` の各JSONがどのチャンネルのものかの対応表。`raw/` のファイルは原資料なので変更しない（追加だけ）。

## チャンネル

すべて同じサーバー（guild ID `829256569354321951`）。サーバー名は抽出元のデータに無く未確認。

| channel ID | 名前 | 名前の根拠 | トピック | `raw/` のファイル |
|---|---|---|---|---|
| `838448652531138560` | wip-showcase | HARのchannel情報 | A place to show off your WIP TASes! (or to clip dump if you need to analyze your TAS lol)（親カテゴリーID `829264243059720242`） | `wip-showcase_2026-06-16_to_2026-08-15.json`、`wip-showcase_2026-08-15_to_2026-11-28.json` |
| `1261383466910748783` | smo-research | 既存exportのファイル名 | — | `smo-research_2024-07-12_to_2026-08-15.json`、`smo-research_2026-08-16_to_2026-11-30.json` |
| `829267357776085012` | tas-tool-development | 既存exportのファイル名 | — | `tas-tool-development_2024-04-16_to_2026-08-11.json`、`tas-tool-development_2026-08-24_to_2026-12-01.json` |
| `838451180890751006` | strategy-routing | 既存exportのファイル名 | — | `strategy-routing_2024-05-20_to_2026-07-17.json`、`strategy-routing_2026-08-17_to_2026-10-26.json` |
| `829263827727286292` | smo-related-help | 既存exportのファイル名 | — | `smo-related-help_2024-07-14_to_2026-07-12.json`、`smo-related-help_2026-08-18_to_2026-11-29.json` |
| `829262320114466816` | **名前不明** | — | — | `channel-829262320114466816_2026-09-03_to_2026-11-22.json`（MASTER冒頭の監査メモにある「追加upload `discord_messages.json`」と同じchannel。その旧ファイルはこのrepoに無い） |
| `899099741076475964` | **名前不明** | — | — | `channel-899099741076475964_2024-09-02_to_2026-10-13.json`（CRCなどTASの会話） |
| `838449515639865354` | any-percent | ユーザーの確認（2026-12-07、Discord画面の会話と一致） | — | `any-percent_2026-02-20_to_2026-10-17.json`（any% TASの話題・雑談） |

名前が分かったら、この表の「名前」を埋め、今回追加したファイル（`channel-<id>_…`）は名前に合わせて改名し、中の `channel_name` も埋める（2026-08-16以前からある既存ファイルは変更しない）。

## 2026-12-07 の追加（HARからの抽出）

- 抽出元: ユーザー提供の `discord.har`（ブラウザのHAR。リクエストのヘッダー・Cookie・トークンは読まず、保存もしていない）。
- 取り出したもの: `GET https://discord.com/api/v9/channels/<id>/messages` の応答本文（メッセージの一覧）だけ。HARに含まれていた他サーバーの情報など、無関係なものは保存していない。
- 既存の `raw/` に同じメッセージIDがあるものは除き、**新しいメッセージだけ**をチャンネルごとの新しいファイルにした（計2,870件）。HARはチャンネルを開いたときに読み込まれた範囲だけなので、期間内でも抜けがあり得る。
- 各メッセージの項目: 既存の形式（`id`・`channel_id`・`timestamp`・`edited_timestamp`・`author`・`content`・`reply_to`・`reply_content`・`attachments`）に加えて、`channel_name`・`guild_id`・`type`（0 = 通常、19 = 返信）・`pinned`・`reply_author`・`message_reference`・`mentions`・`embeds`（type・title・url・description・provider・author）・`reactions`（絵文字と数）・`stickers`・`thread`・`poll`。`attachments` には `size`・`description` も入れた。
- 添付・埋め込みのURLはDiscordの署名付きURLで、期限が切れると開けない（既存ファイルも同じ）。
