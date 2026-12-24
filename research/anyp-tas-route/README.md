# 砂・森の TAS のムーン取得順（1P any%、1.3.0）

2026-12-24。`sand_fixed.stas` と `start-end.stas` を yuzu で再生し、毎フレームの座標から起こした。取得は約 207F の停止で数え、ムーン名は romfs の配置と照合した（取得フラグは見ていない）。どちらも必要数と同じ 16 個。F は LunaKit の frame。

| # | 砂 F | 砂 | 森 F | 森 |
|---:|---:|---|---:|---|
| 1 | 2813 | Employees Only | 2270 | Rolling Rock in the Woods |
| 2 | 3306 | Desert Gardening: Plaza Seed | 2531 | Caught Hopping in the Forest! |
| 3 | 3776 | A Rumble from the Sandy Floor | 3160 | Shopping in Steam Gardens |
| 4 | 4138 | Overlooking the Desert Town | 4354 | Atop the Tall Tree |
| 5 | 4717 | Bird Traveling the Desert | 5084 | Tucked Away Inside the Tunnel |
| 6 | 5255 | Top of a Dune | 5523 | Behind the Rock Wall |
| 7 | 6031 | On Top of the Stone Archway | 6268 | The Nut that Grew on the Tall Fence |
| 8 | 7168 | Alcove in the Ruins | 6716 | Climb the Cliff to Get the Nut |
| 9 | 7794 | On the Lone Pillar | 7434〜7860 | Fire in the Cave |
| 10 | 8535 | The Treasure of Jaxi Ruins | 8372 | The Nut in the Red Maze |
| 11 | 9021 | On the Leaning Pillar | 8842 | The Nut at the Dead End |
| 12 | 9583 | Inside a Block Is a Hard Place | 9865 | Cracked Nut on a Crumbling Tower |
| 13 | 10109 | From a Crate in the Ruins | 10998 | Nut Planted in the Tower |
| 14 | 10625 | Hidden Room in the Flowing Sands | 11326 | Stretching Your Legs |
| 15 | 11003 | Sphynx's Treasure Vault | 12513 | Flooding Pipeway Ceiling Secret |
| 16 | 11801 | Lost in the Luggage | 12818 | Flooding Pipeway |

- 森の3番は購入（100 コイン）の時点。ほかは停止の開始。
- 砂の F6738〜7024 の停止は、13番の箱を壊したときの出現演出と長さが一致する（計算 287F）。
- 照合の根拠・座標・確度: [moons.tsv](moons.tsv)
