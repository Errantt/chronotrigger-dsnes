# The wide view

What each part of the game shows in a window that is wider or narrower than 4:3. The rules are in [PLAN.md](PLAN.md), section 3.

## On a real tube

A computer can send a television or a monitor with a tube the signal that the console sent, 240 lines or so. Such a mode's pixels are not square: the
tube is 4:3 whatever their number, so 256 by 224 and 2560 by 240 have the same shape on it. The rules for windows take pixels as square, so at 256 by
224 they would show 262 rows in 224 lines, and at 2560 by 240 a very wide view.

With **CRT Output** on, in the pause screen, the picture is the console's 256 by 224 and nothing beside, above or below it (`crt_view` in
`src/video/view.c`):

- each row takes one line of the signal, or as many whole lines as there is room for. What lines are left are black, above and below;
- the 256 columns take the whole width. In a mode whose width is a multiple of 256 (256, 512, 1280, 2560) each is as wide as the others. In one of
  320 or 640 pixels they cannot be: the shape is right, but some columns are wider than others;
- a movie has a line for each of its rows too, as wide as the signal, and is not drawn larger;
- the pause screen lies on the same lines.

It is meant for 256 by 224, where every dot of the picture is one of the signal. A window of fewer than 224 lines or more than 300 has the usual view, and
the pause screen does not offer the item there (`settings_has_crt_output` in `src/system/settings.c`), whatever was chosen before: a flat screen
that is not 4:3 would show the picture too wide. A tube at 480 lines has the usual view too.

## Worlds

A world is 1536 by 1024 dots and goes round at its edges, so a window of any shape is full of it: there is no edge to come to, and nothing had to be
drawn for the sides. The party stays in the middle.

| Where | What a wide or a tall window shows |
|---|---|
| The two layers of a world | More of the same map on all sides. In a window wider than the whole world (more than eight times as wide as it is high) it comes round again |
| The party, the craft, birds, smoke and all else on the map | Wherever they are on the map, out to the window's edge; a thing at the world's edge is seen on both sides of it. A picture is cut by the window's edge alone |
| Birds that come up from below | From 64 dots inside the picture's left edge to 64 inside its right one, as thickly as in the original. The original's own birds fly where they did, and the ones beside them don't use the game's chance numbers (`world/chance_places.c`) |
| Layer 3: clouds, mist, snow | Its pattern goes on over the whole window. The original's comes round after 512 dots; a window wider than that has one of 2048 dots, laid out anew from the same clouds, mist and flakes (`tools/convert/world_sky.py`), so that no group of them is seen twice |
| Things that scripts place on the screen | Where they were, by the original's screen in the middle; what comes in from its edge comes in from the window's |
| Fades, blocks, tints, circles and lines of light, waves | Over the whole window. A circle that opens the whole picture grows until the window is open |
| The name of a place | At its place in the middle |
| The tilted ground, seen from the air | The whole world as one plane, every dot of both layers, seen in depth for each line of the window. It lies there once, with the blue of the backdrop around it, as in the original |
| The Epoch's dial | The flowing pattern goes on to the window's edges. The dial, its needle and its signs stand in the middle |
| The map of the era | The world grows about the party's place in the middle, in full detail; the blue behind it, which grows brighter down the picture, goes on to the edges, and above and below its first and last shade stay |
| The clouds below the floating land | A sheet of them that does not come again, cut together from the original's square of 64 dots (`tools/convert/cloud_field.py`) |
| The world of 1999 | The original's map ends just outside its screen. In the west it goes on with the land of the year 1000, where the two meet without a seam; in the east it has a coast and islands of its own, of the same tiles (`tools/convert/world_1999.py`) |

## Places

A place has edges: the limits its record gives the view, which scripts can change. The game's own screen, 256 by 224, stays the measure of all rules: what is on the screen for a script, who can be talked to,
which enemies fight, where the view stops, where a battle stands. The picture round it shows more of the same map, and beside a narrow place what goes on there.

**Where the picture stands** (`field/field_view.c`). In the middle of a large place the screen is in the middle of the picture. Near an edge the picture stops at the edge, and the screen goes on inside it to where the
original stopped: `field_slide_x` and `field_slide_y` say how far it has slid from its place. The leader then walks toward the window's edge, as in the original toward the screen's. The slide is worked out anew in
each frame, across and down apart, and it stays during a battle: the battle adds it to its figures and effects.

**A place that is smaller than the picture** stands in the middle of it, with what goes on beside it. Beyond that is black (`field_cut`, `picture.cut`), whatever lines and windows show.

**What the original's screen showed is always there**, also where a script has moved the view past the limits.

| Where | What a wide or a tall window shows |
|---|---|
| Layer 1 and the layers that go along with it | More of the map on all sides, up to the limits |
| A backdrop of half speed | It goes half as far as the slide, as it goes half as far as the view |
| Layers that drift or are on their own: clouds, water, mist, stars | Their pattern over the whole picture; they do not slide |
| People, enemies, things | Everywhere in the picture, up to its edge. They come and go there, not at the screen's (`in_picture`); scripts still go by the screen (`on_screen`). An animation that a script plays a number of times isn't done until its object is on the screen, and beside it goes on over and over until then. Fades and moving colours of the place take those at the sides along |
| Places narrower than the window | In the middle, with scenery or the dark of the room going on beside them: "Beside narrow places" below. Above and below a place that is lower than the picture is black |
| The dialogue's window | Its own size, in the middle, with the place going on beside it |
| Fades, tints, waves, light and dark | Over all of the place that is seen |
| Round light, the gate, the beam of four corners | About the same spot, sliding with it, and as large as before; one that uncovers the whole screen grows until the window is open |
| The flight through the tunnel | The ground and the walls go on to the window's edges, worked out for each of its rows |
| The staff's names over a place | Where they were, in the middle |

## Beside narrow places

A place that is narrower than a window of 32:9 (`field/map_sides.c`, `tools/convert/field_sides.py`) goes on to the window's edges, up to 52 map tiles in all; a window wider still has black beyond that. What
stands there is made of map tiles of the place's own sets, so water runs, colours change and fades go there as they do in the place. The converter works it out, and the game reads the finished tiles: `PlaceSide`
(`data/field_sides_tables.h`) is a layer, the columns that it has itself, and the tiles on the left and on the right of them.

| Kind | What stands there | Places |
|---|---|---|
| A rim of one colour | That colour. The dark round a room is seldom black, and with black beside it the place would stand in a box. Drifting layers go on over it | 196 |
| Rooms | The same dark; walls and outlines that ran into the rim are closed | 149 |
| Land: forest, cliffs, ruins, snow, islands, machines | Pieces of this map and of others with the same tiles, fitted so that beside each tile stands what stands beside it somewhere in the game | 84 |
| Horizons: sky, sea, fire, a hall seen from the front | Pieces too, but each stays in its own row, so that the horizon goes through | 21 |

A layer that goes its own way (a sky behind a bridge, pipes at half speed, a light over the middle) has a side of its own in 48 places, where it would be seen to repeat; one that is shown at two places of its own
has two of them. A layer that drifts across goes round as it did.

Where two pieces do not fit, they are cut into each other along the line of least difference; that makes new map tiles, whose art lies from FIELD_SIDE_TILES on. As a rule chests, exits and
single things such as the pyramid's pool, a camp fire or the organ are not taken as pieces.

- **Nobody walks there.** The limits of the view, the ground and the exits are as they were. People that a script parks beside the place are not drawn while they stand (`sprite_list.c`).
- **The original's screen shows what it showed.** When a script takes the view past an edge, that side goes away and the map is there as it was; it comes back with the view.
- **At 4:3 there are no sides**, and the maps are as they were to the last tile.

**Many rooms on one map** (`field/map_rooms.c`, `tools/convert/field_side_rooms.py`). Some maps have several rooms with dark between them that the original's screen was too narrow to see across. A wide picture
shows the room that the party is in, whole, and any other that the original's screen would show something of. The rest is as dark as what lies between them, and nobody is seen there. So it is in 00E, 015, 026,
044, 047, 048, 04F, 054, 06D, 06E, 078, 082, 0B4, 0EC, 0F9, 10C, 114, 12A, 12E, 12F, 185, 196, 197 and 1E2 to 1E5. Out of doors there is no dark: in 12A and 185 more of the lava or the grass of the same map lies
beside a room (`BESIDE`), and the picture stops at the map's edge. At 4:3 nothing is hidden.

**What a script puts at the edge** goes on beside it (`MapSidesFollow`). The bars of the Blackbird's grille (16F to 171, 174, 176, 177, 1BC, 1BD) run to the window's edges when they come down. Flea's stars (0AD), and the water, the
arms and the spikes of Lavos (1A7, 1D3, 1DB), are there or gone at the sides as they are in the place: `goes` in `PlaceSide`, `GOES` in `field_sides.py`.

To change a place, change its line in `tools/convert/field_side_patches.py`; 063 to 065, 09F, 16A, 16D, 16F, 19B and 1A0 to 1A2 are in
`tools/convert/field_side_more.py`, and the huts under the thatch (156, 17C to 180, 184), whose rims are laid dot by dot, in
`tools/convert/field_side_huts.py`, and 086, 0EC, 0ED, 10C, 133, 134, 13F, 142 (its upper corners), 143, 194, 19A and 1C9 in `tools/convert/field_side_rooms.py`.

Some sides are not laid of map tiles but drawn for the place, dot by dot, from its own art:

| File in `tools/convert` | What it draws |
|---|---|
| `field_side_halls.py` | The court (01B, 1B6), the hall of the machine (14B to 14E) and 1DB |
| `field_side_bridge.py` | The bridges (020, 059, 087, 15D, and 085, the broken one) |
| `field_side_growth.py` | What a map's edge cuts off comes to its own end: crowns, cliffs, holes, rubble (0DF), and the leaves of 090, and the trees' shade on layer 3 (093, 125, 126). The grass on a stream's bank (070, 092, 0A3, 150, 160, 161, 1B3) has no black corners |
| `field_side_leaves.py` | The lit bushes round the camp fire (1B4), and the round end of the hedge at the fair (008, 055), and the meadows beside the way up the mountain (125, 126): whole cliffs and groves, no scraps. Whole crowns over the cut ones in the forest of Guardia (02A, 02B, 08C) |
| `field_side_moonlight.py` | The haze round the moon over Magus' castle (0A5), which goes on up past the original's last row |
| `field_side_gate.py` | The dead trees before the gate of Magus' castle (0A5), each of a size and a lean of its own |
| `field_side_earth.py` | The Earth under the Black Omen (06B) |
| `field_side_valley.py` | The valley of the North Cape (18D, 1CB) |

The places, by number:

- One colour: 001 to 003, 009 to 00B, 00E, 010 to 012, 01C, 01E, 022 to 024, 027 to 029, 030 031, 033, 035 036, 038 039, 03B to 03D, 04A, 04C to 04E, 057, 05A, 062, 066 to 06A, 06F, 072, 075 076, 07E to 084, 086, 088, 08A 08B, 099, 09C to 09E, 0A0, 0A2, 0A4, 0A9 to 0AB, 0AD, 0B1 0B2, 0B9 to 0BE, 0C0 to 0C2, 0C7 to 0CB, 0CF, 0D1 to 0D3, 0D6 to 0DA, 0DC 0DD, 0E2, 0E4 to 0E6, 0E9 0EA, 0F1 0F2, 0F8 to 0FA, 0FE, 100 to 102, 108, 10A 10B, 10D, 114, 11E 11F, 12D, 130, 134, 136, 139, 13B, 144, 146, 148 to 14A, 14F, 151 152, 158, 15B, 15F, 162 to 164, 16E, 172 to 177, 179 17A, 181, 183, 18C, 18F, 192 193, 196, 1A3 to 1A5, 1AF 1B0, 1B2, 1B5, 1B8, 1BA to 1BD, 1C0, 1C4 to 1C7, 1CD to 1CF, 1D6, 1D8 1D9, 1DC to 1DE, 1E1, 1EB 1EC, 1F0 to 1FF.
- Rooms: 004, 00C 00D, 00F, 016 to 01A, 01D, 021, 02C, 02E, 032, 034, 037, 03A, 03E, 040, 049, 054, 060 061, 073 074, 079 to 07D, 089, 097 098, 09A 09B, 0A1, 0A5 to 0A8, 0AC, 0AE to 0B0, 0B3 to 0B5, 0B7 0B8, 0BF, 0C4 to 0C6, 0CE, 0D0, 0DB, 0DE, 0E3, 0E8, 0EB to 0EE, 0F3, 0FB, 0FD, 0FF, 103, 10C, 113, 11B to 11D, 120 to 122, 128 129, 12B 12C, 133, 135, 137 138, 13A, 13C to 143, 145, 147, 154 to 157, 159 15A, 15C, 15E, 165 to 169, 16C, 170 171, 17B to 180, 182, 187, 191, 194 195, 197 to 19A, 19C to 19F, 1AE, 1B9, 1BE, 1C1 to 1C3, 1C8 to 1CA, 1D0 1D1, 1D4 1D5, 1D7, 1E0, 1E6 to 1E9.
- Land: 005 to 008, 013 014, 01F, 02A 02B, 04B, 050 051, 053, 055 056, 063 to 065, 070 071, 077, 08C to 093, 095, 09F, 0A3, 0B6, 0CC 0CD, 0D4 0D5, 0DF, 0E1, 0F4 to 0F7, 0FC, 104, 106 107, 109, 10E, 110 to 112, 117 to 119, 124 to 126, 131, 150, 153, 160 161, 16A, 16D, 16F, 184, 189 to 18B, 18E, 19B, 1A0 to 1A2, 1A8, 1AD, 1B3 1B4, 1B7, 1D2, 1DA, 1EA, 1EF.
- Horizons: 01B, 02D, 03F, 06B, 085, 094, 096, 105, 127, 14B to 14E, 18D, 1AC, 1B6, 1CB, 1DB, 1ED 1EE.
- A layer on its own besides: 01C, 04B, 056, 05A, 064 065, 07E, 0A5, 0B0, 0B6, 0DD, 106 107, 109, 12D, 134 135, 137 138, 144, 146, 15A to 15C, 15E, 16F to 177, 189 18A, 1A0, 1AD, 1B0, 1BA to 1BE, 1C8 to 1CB.
- Lavos' water, drawn: 1D3, and 1A6 1A7, whose layer 1 gets nothing beside it, as the scenes read that map.
- Nothing, as they are black themselves or wide enough: 041 to 046, 115 116, 186, 1A9 to 1AB.

## Menus

A menu is the original's screen, 256 by 224, in the middle of the picture. Its windows keep their size and their places, so that a hand, a list or a price is where it always was.

| Where | What a wide or a tall window shows |
|---|---|
| All menu screens, the shops, the names, the choice of a saved game | The menus' own background pattern goes on over the whole window, on all four sides, without a seam (`picture.side_ground`) |
| Its shading | Once over the whole height of the picture, from light at its top to dark at its bottom. A window on the screen has its own shading, from its first line to its last |
| Opening and leaving | Light and dark over the whole picture |
| The exchange of members outside the menus | Its pattern drifts and waves over the whole window, worked out for every line that is seen (`menu/pictures_made.c`) |
| The bar of light behind the letters of a name | From one edge of the window to the other |
| Touch | The buttons that no place on the picture stands for (Back, Done, less and more, pages) are beside the screen, and in a narrow window below it (`menu/menu_touch.c`) |

Lists are not made longer in a tall window: how many rows are in sight belongs to the windows' own picture.

## Battles

A battle is fought on the place's own picture, so that the place is seen as before it began: as wide, as high, and slid as far. All of the battle's coordinates stay the original's screen, 0 to 255 and 0 to 223; what is
drawn on the ground gets `field_slide_x` and `field_slide_y`, once, where it is given to the picture (`btlgfx/battle_sprite_list.c`, `btlgfx/scroll_tables.c`, `btlgfx/screen_frame.c`). Windows, hands in them and messages do not slide.

| Where | What a wide or a tall window shows |
|---|---|
| The place, its people and its moving colours | All that is seen of it outside a battle |
| Fighters, their shadows, marks, trails, numbers, and the hands that point at them | Where they stand on the ground. One who runs in or off, or is thrown away, goes on to the picture's edge, and is seen all the way |
| The parts of an attack | The same; what flies out of the picture is gone at its edge, not at the screen's. No coordinate goes round |
| The panel, the lists, the commands | Their own size, 256 columns in the middle. At the foot they are as far from the picture's lower edge as from the screen's, at the head from its upper one (`battle_window_places`). The place and the fighters go on beside them |
| The band of a message | In the same way at the other edge |
| The windows' opening and closing | From their own middle, in their own columns |
| An effect's picture on layer 3 | One that is drawn at a spot (its first quarter alone has something) is there once. One that fills more goes on over the whole picture, and moves along. Discs, lumps, bubbles and lightning have other pictures beside the middle, put together from the same art (`tools/convert/effect_sides.py`), so none is seen twice; at 4:3 nothing changes |
| Circles, triangles, squares, rings, cones | About the same spot and as large as before, drawn in the window's own dots, without steps. One that uncovers the whole screen grows until the whole picture is uncovered |
| Beams and lines | A beam from above begins at the picture's upper edge. One that goes to the screen's side goes to the picture's, and who runs along it crosses the whole picture in the same time. An edge that lay on the screen's border goes on to the picture's border |
| A shape's opposite: the dark or the light round a circle | To the picture's edges |
| Tints, flashes, fades, the band of colours, mosaic | Over the whole picture |
| Waves, ripples, shakes | On every line that is seen, those above and below the screen too; their pattern goes on |
| The living scenery of the last battle | The rays go on to the picture's edge as wedges from the middle, with new ones between them, worked out from the rays at the original's edge (last_battle_sides.py). Each of the five pictures of other times that fade in over them has more things of its time beside it, out of the places where they stand, each only once (last_battle_eras.py) |
| An enemy that dissolves | Its own tiles, wherever it stands |
| The end: the place fades, is lit, or comes back | The whole picture, from edge to edge |

Whom an action reaches, where an enemy walks to and where the ground ends for him are the rules', and go by the screen as they always did.

## Scenes

Every scene fills the window, whatever its shape. The scripts and the rules go by the original's screen, 256 by 224, which is in the middle; what they place there stays there, and what comes in from the screen's
edge comes in from the window's. Grounds and turned pictures are worked out for each row of the window in fractions.

| Where | What a wide or a tall window shows |
|---|---|
| The title | The pendulum where it was, with its thread going on up to the hook, and the letter and the word. The letter and the word come from beyond the window's edge, by a longer way in the same time |
| Stars that fly by | More of them, spread as thinly as before |
| The turning picture before a planet | More of the planet: its edge was drawn for one corner, and pieces of the drawn arc go on along the same circle beside and below it |
| The future that was refused | The picture in the middle, with the dark round it |
| The whirl | The room's floor, turned as a whole, up to the window's edges. The two round windows are in the middle |
| The way through time | A place that is nothing but a pattern goes on to the window's edges. One that is a picture (06B) bends with the scenery that stands beside it in the place |
| The craft under the ground, seen from its cabin | The rock over the whole window. The cabin is at the picture's foot, its ledge and the dark of its corners go on beside it |
| The craft under the ground, seen from beside | The curved wall over the whole window; the craft goes from one edge to the other |
| The race | The land up to the window's edges and the horizon, 4096 dots each way, with one road in it, laid out from the single things of the art, so that no two large heaps are alike (`tools/convert/scene_race_land.py`). City, mountains and sky are 2048 dots long, cut together from many places of the art (`tools/convert/scene_quilt.py`). In a tall window the gauges at the foot go to the picture's foot, and there is more land below |
| The ending flight | The island and the land up to the edges, the clouds and the moon over them. The land by day is four times as long and wide as it was. In a tall window there is more ground below. The flyer and the balloons go from edge to edge. The star's light goes across all of it |
| The names over the ending flight | At their places on the screen |
| The staff roll | In the middle. It comes out of the dark at the picture's foot and goes into it at the head. In a tall window it has further to go and is as much faster, so that it ends when it did |
| The short pages of the staff | In the middle, on black |
| Fades, tints, the round window, the wipe | Over the whole window |
| Touch | The race has its stick and the buttons for what can be done at the moment; a touch goes on where the scene waits for a button (`scene/scene_touch.c`) |

**Larger grounds** (`tools/convert/scene_planes.py`). A ground of the original is a small square that comes round again and again. The converter lays it out larger and changes all of it but the first square: patches of
the same art from other places are put over it, and only tiles that lie side by side in the art itself come to lie side by side. The horizon's strips are made in the same way, column by column.
