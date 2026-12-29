# Room for the full official names

Read from the code on 2026-12-27, before the change; the table shows the original layout. What was done is at the end. Letters on the menus are cells of 8 dots, 32 to a row.

The longest official name has 17 letters. In cells that is 17, plus one for an item's picture. In the dialogue's variable-width font it is 108
dots, or 14 cells. Today's names have 10 cells for items (after the picture) and 11 for techniques and enemies.

| Font | Items that do not fit | Techniques | Enemies |
|---|---|---|---|
| Cells, as now | 115 of 212 | 32 | 34 |
| Dialogue font, same space | 46 (over 80 dots) | 6 (over 88) | 11 (over 88) |

The second row counts the names in the DS version's lists, so a few enemies are counted that the SNES game leaves blank.

| Where | Code (native/ct/src) | Columns of the name now | What is beside it | Room |
|---|---|---|---|---|
| Item screen, bag | `menu/item_list.c` | 5-15 | count 16-18, kind of thing 20-28 | done: `menu/full_names.c`, the kind in the same letters |
| Equip screen, what is worn | `menu/equip_drawing.c`, `equip_choice.c` | 17-27 | window's edge | about 2 cells |
| Equip screen, list | `menu/equip_choice.c` | 3-12 | window of 12 columns | none: wider window |
| Shop, lists to buy and sell | `menu/shop_lists.c` | 11 cells | price, 5 cells | tight: price moves |
| Shop, how many | `menu/shop_count.c` | 15-25 | window to 29 | about 3 cells |
| Shop, what a member wears | `menu/shop_members.c` | 11 cells | figures | to be measured |
| Technique screen | `menu/tech_known.c` | 18-28 | window's edge | about 1 cell |
| Battle, items | `btlgfx/item_list.c` | 3-12 | count 14-16, the word "Item" 22-25 | enough once the word moves or goes |
| Battle, techniques | `btlgfx/tech_list.c` | 6-16 | nothing in the row | enough |
| Battle, enemies | `btlgfx/party_panel.c` | 1-11 | members or their points from 13 | none |
| Dialogue and battle messages | `world/text_inserts.c` | variable-width | wraps are fixed in advance | enough; only the limits change |

Storage: `NAME_ROW` (11 bytes) in `data/text_tables.h`, `NAME_LETTERS_MOST` (16) in `btlgfx/btlgfx_menus.h`, the names' sections of `game.dat`.
Japanese uses the same code and must stay as it is.

## Done (2026-12-27)

Names stand in the dialogue font on all these screens, at the SNES line spacing. A name that is a little too wide loses up to 2 dots in each gap
between words; one that is still too wide shows its SNES short name in the same letters.

| Where | Room (dots) | Different from the SNES layout |
|---|---|---|
| Equip screen and shop, what is worn | 14 cells | names and hand 2 cells to the left (within the wider equip screen 1) |
| Equip screen, list | 103 | the screen is 2 columns wider and one frame divides its halves (`menu_wide`); every name in full |
| Shop, lists | 103 | the windows reach the screen's edges, one frame divides the halves, the list begins 2 cells further left (`menu_wide`); every name in full |
| Shop, how many | 14 cells | name and hand 2 cells left, numbers 1 cell right |
| Technique screen | 14 cells | list and hand 1 cell left; "Antipode Bomb III" 2 dots more |
| Battle, items and techniques | 14 cells | nothing |
| Battle, enemies | 104 | the frame before the party stands 2 cells further right; every name in full |
| Battle, party (`btlgfx/battle_party.c`) | 36 to 39 | names in the same letters, points closed up (900:99). A name the player made of wide letters is in the battle's own, 7 dots apart. With the gauge setting that has the points before the names these stand close together |
| Dialogue and battle messages | variable | nothing; always in full |

SNES and official names are not to be mixed, so no name is short on any of these screens now.
