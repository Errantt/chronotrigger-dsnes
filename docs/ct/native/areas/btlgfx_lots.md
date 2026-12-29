# The battle's display: six lots and the touch side

The rules are PLAN.md's; the record is `src/ct/btlgfx/<name>.c`, the native file has the same name in `native/ct/src/btlgfx/`. A lot writes its files and nothing else. All headers, the state files and all of
`data/btlgfx_*` are the lead's and stand: prototypes, state and numbers are there already. Whoever lacks a prototype that another file needs adds it to the header named as the lot's own; nothing that stands there is
changed. Routines without a native form go into `areas/btlgfx_<lot>.md`, one line each: `` - `C2:5893` Name: reason ``. Those that nothing reaches and all doors of `screen_entries.c` are in [btlgfx.md](btlgfx.md)
already. A fixed fault gets its row in ORIGINAL_BUGS.md.

Done by the lead: `battle_open_close.c`, `battle_services.c`, `battle_frame_work.c`, `battle_interrupts.c`, `battle_start_records.c`, `battle_start_sprites.c`, `battle_start_vram.c`, `battle_sprite_list.c`,
`battle_blank_transfers.c`, `screen_frame.c`, `battle_language.c`, the state files, all headers, all of `data/btlgfx_*`. `screen_entries.c` has no native file.

| Lot | Files (record names) | Own header | Works against |
|---|---|---|---|
| 1, scripts | script_parts, script_points, script_animations, script_marks, script_places, script_variables, script_headings, script_sounds, script_numbers, script_palettes, script_figure_looks, action_actors, action_show, action_start, effect_colours_and_parts | btlgfx_scripts.h | btlgfx_figures.h, btlgfx_ways.h, btlgfx_screen.h (StartScreenEffect, LoadFourSpriteSets, ScreenOrder), data/btlgfx_actions_tables.h, data/btlgfx_figures_tables.h |
| 2, ways | path_stepper, path_lines, path_circles, path_homing, path_sums, way_measures, walk_paths, script_straight_ways, script_curved_ways, script_arcs, script_leaps, script_circles, script_walks, battle_numbers | btlgfx_ways.h | btlgfx_scripts.h (script_movers, BattleGfxScriptPoint), btlgfx_figures.h (squares, boxes), data/btlgfx_figures_tables.h (hop_ways, path_turns, path_looks), data/btlgfx_effects_tables.h (battle_sines), data/field_numbers_tables.h |
| 3, fighters | fighter_animation, fighter_boxes, fighter_pictures, fighter_questions, fighter_records, fighter_states, enemy_wander, enemy_dissolve, party_poses, target_groups, target_shapes | btlgfx_figures.h | battle/fighters.h, btlgfx_ways.h, btlgfx_menus.h (BattleTargets), data/field_figures_tables.h, data/btlgfx_figures_tables.h |
| 4, menus | menu_turns, menu_input, menu_draw, menu_hands, command_window, item_list, tech_list, party_panel, battle_messages, battle_screen_start, battle_screen_end, battle_palettes, effect_waits | btlgfx_menus.h | battle/fighters.h (member_orders, command_queue, technique_menu, battle_items), data/btlgfx_windows_tables.h, world/text.h, btlgfx_screen.h |
| 5, shapes | window_effects, window_line, window_shapes, window_table_copies, window_triangles, screen_script_beams, screen_script_circle, screen_script_triangle, screen_script_services, screen_specials, effect_arithmetic | the shapes' part of btlgfx_screen.h | data/btlgfx_effects_tables.h, btlgfx_scripts.h (script.variables, action_show.points) |
| 6, layers | screen_effect_start, screen_script, screen_script_jumps, screen_script_layers, screen_script_scroll, scroll_tables, screen_line_waves, screen_shake_start, screen_tables, effect_tiles, effect_tile_maps, last_battle_scene | the rest of btlgfx_screen.h | field/field_video.h, field/field_colours.h, data/btlgfx_effects_tables.h, data/btlgfx_scene_tables.h |
| 7, touch | `battle_touch.c`, which has no record | btlgfx_menus.h | input/touch_game.h, input/touch.h, TOUCH.md |

In lines of the record: 4780, 4297, 4385, 4719, 4666, 3907.

## For all

**No limit of the console** (PLAN.md, section 3). It binds every line of the area:

- Sprites are never left out and never take turns; the list has 1024 (`picture.sprites`), and only `battle_sprite_list.c` writes it. A lot sets `figures[]`, `effect_sprites[]`, `menu_sprites[]` and the digits, never a
  sprite of the picture.
- Fighters, the parts of an effect, digits, marks and hands have tiles and palettes of their own (`btlgfx_art.h`). An effect that begins does not write over another's tiles and takes no fighter's colours. The palettes
  from 8 on are `battle_palette(PALETTE_...)`, which are `picture.more_colours`; there may be 256 (SPRITE_PALETTES), and tiles beyond the 1024 of a set with `picture.more_sprite_tiles` and `Sprite.set`.
- Whatever the original loaded piece by piece is there at once: no queue, no turn, no waiting for a copy, no picture put off because another was made in this frame. `figure_tiles_allowed`, `figure_tile_turn` as a brake,
  the parts of large transfers and the "asked" marks of maps are gone. A frame that is seen stays: how long a pose, a fade, a message or a step lasts is the game's.
- What the original printed letter by letter, or showed one a frame for want of time, comes at once: all targets' numbers, an explanation's letters. The hands at a group still take turns: the one aimed at has a steady hand, the others' flash.
- What is turned, tilted or scaled is drawn in the window's own dots. Windows' shapes do it by `window_row` (see lot 5). Art that is turned or scaled goes through `picture_figure` (video/picture.h); a battle has none of its
  own, so nothing is drawn into tiles to look turned either.
- What scripts can see keeps its answers: 8 sprites, 16 parts, 16 variables, 8 enemies, 11 fighters, the numbers of maps and colour sets. So do the rules, the pace and the art.

**Coordinates.** All places are the original's screen, 0 to 255 and 0 to 223, as `s16`, and never go round. Nobody adds field_slide but the sprite list, `scroll_tables.c` and `screen_frame.c`. What asks "is it out of the
picture" asks `battle_first_column()`, `battle_last_column()`, `battle_first_line()`, `battle_last_line()`. A place that a script gives as a byte is that byte. WIDE_VIEW.md, section "Battles", says what a wide picture shows.

**Who is who.** 0 to 2 the party, 3 to 10 the enemies, FIGHTER_NONE nobody; `figures[n]` for the look, `figure_mover(n)` for the place, `fighters[n]` for the rules' record (BattleGfxFindFighter, and the offsets in X and Y, are
this number), `enemy_figures[n - FIRST_ENEMY]`, `member_figures[n]`. Effect sprites are 0 to 7, their movers `sprite_mover(n)`. The original's pairs of arrays, one for fighters and one for sprites, are one array of movers: write
a motion once for both where it is the same.

**Time.** `flow_wait()` for a frame, `BattleGfxWaitFrameWithMenus` where the menus go on, `BattleGfxWaitFrames(n)` for several. The steps are written as PLAN.md says (`FLOW_ENTER`). No `Flow` routine keeps a pointer over a
wait. Holding the battle while Start is down is the pause screen's, so BattleGfxHoldWhilePaused is nobody's.

**Sound.** `BattleGfxPlaySound(sound, place)`; the menus' `BattleGfxHandSound`. An order that asks for another command goes through `SoundRequest`. The place of a sound is the original's, 0 to 255, held at the ends for what stands
beside the screen.

**State** is in the headers; a file's own is `static` and only what outlives a call. BattleRun clears the headers' state at a battle's start. A lot that has `static` state empties it in the routine that begins its work.

**Arithmetic** is C's. A routine that only multiplied, divided or shifted (Multiply, Divide, Times16, Over8, HighByte, DivideWords ...) has no native form. Where the original cut to a byte and the cut can be seen, keep the cut; where
it only went wrong on the screen's edge, it is a fault.

**Chance** in the display is `random_numbers[]` by a counter of the state, as the original has it. It never touches the rules' draws.

**Languages.** `VER(english, japanese)` for values and `if (JP)` at run time. Lists have one entry a line in English and two in Japanese (`list_columns()`), 3 and 6 in view.

## Lot 1, scripts

- **The engine** (`script_parts.c`). `ScriptPart.place` is an offset in `action_scripts`; a command is a routine `u8 Name(unsigned part, const u8 *command)`: `command[0]` its number, the operands behind it, the answer how many bytes it
  is long. 0 means that the part has set its place itself or stays at the command. A command that lets the next one follow in the same frame sets `script.run_on`. BattleGfxRunScriptPart: count the wait down; then commands as long as
  run_on; a number of 0xDB or more ends the part's frame. BattleGfxRunScriptParts: parts 0 to 3 always, 4 only when there are targets, 8 to 15 not while `numbers_shown`. The table of commands stands below; numbers that the
  table gives to ScriptEndAction in the middle are in no script.
  Call has a number of `script_common_pieces` and one place to return to. EndAction stays at its place until the numbers are gone.
- **Whom a command is for**: `script_figures` and `script_movers`. Part 0 the actor, 1 and 2 the helpers, 3 the first target (`targets[0]`), 4 all others at once (`targets[1]` on), 8 to 15 a sprite each. Where a note here says "all targets", these are meant.
- **Points** (`script_points.c`): numbers 0 to 71, table below. `script_variable_point(n)` takes two variables. The mark is `mark_x`, `mark_y`.
- **Animations**. A figure plays the action's pose list of his look (`FigureAnimations`), a sprite the list `action_frame_sets[action_look.frames]` with `ActionFrame`s. `single` (bit 7 of a frame's time) means one of the 16 single
  pieces: EffectSprite.picture = 32 + n. A list's end begins again with PLAYS_ON and stops with PLAYS_ONCE. After the last PlayOnce a sprite is no longer shown; ScriptCountSpriteShown only sets `shown`.
- **ShowAction** (BattleGfxAct). In this order: enemies' walks held, ClearAction, a frame, `playing`, SetActors, StartAction; then until `ended` each frame: wait, PlayFighters, MenuAndEffectStep, StepParts, StepColourLoops, FollowPlaces, MarkTakenSquares, FindAllBoxes, RunScriptParts. Behind it: sound SOUND_NO_EFFECT, the screen's effect to its end, colour_round off, sprites off, each enemy's walk_from is where he stands, a wait, ClearAction, CheckStates for all in one
  round, the picture of a fallen member (`fallen_pictures`) when a target is one, two frames. The three bytes for testing that the original looks at first are zero in the cartridge: left out.
- **StartAction**. The kind of blow: critical, from afar when `attack_reach` is 0, near when it is 1; `BattleGfxAimAttacker` and MarkTakenSquares before. A script has two sets of parts; `action_script_heads` of the data has them apart, and `battle_action.second_look` says which. The effect on the
  layers belongs to the first set and to action 0x37 in both. Sprite sets: pictures to pictures + 3 (LoadFourSpriteSets), pictures_2 and + 1 (LoadTwoSpriteSets), all there before the first frame; layouts are read from the data where
  a sprite is drawn, so nothing is unpacked. NO_LAYER_EFFECT: none.
- **Numbers** (`script_numbers.c`). `shown_points` by page: `number_page`. Three steps: the digits (BattleGfxNumberTiles), all shown at once, and the wait until they have bounced. A loss in PALETTE_LOSS, a gain in PALETTE_GAIN. Marks of the
  command: bit 0 in front of the rest, bit 7 the other use, as in the record.
- **Colours** (`script_palettes.c`). They change PALETTE_ACTION, the places' lines 1 to 7 and the round; loops run on while numbers are shown. RemoveFallen and the round take a figure's own line by `figure_palette`.
- `effect_colours_and_parts.c`: the parts wait on; a colour loop takes `action_colours` from `first` to `last` each `period`.
- Faults to mend: PlayOnce, ShowStep and ShowFirst for all targets leave the first target's mark standing; ShowStep of a sprite goes two bytes on where the command has three; Head for all targets begins at the first helper;
  PointBetweenThree puts its way across into the way down; HeadingTo's stray write into numbers_bounce; FlickerTarget counts only for the first; ScriptFigureMarkAdd and -Clear act on what nobody reads (`has_shadow`): it stays
  without effect. A mark that is never read is not written.

## Lot 2, ways

- A `Mover` has all that a motion needs; `motion` says which. BattleGfxStepPaths: while an action plays, figures 10 to 0 and then sprites 7 to 0; else BattleGfxWalkEnemies, unless the walks are held (where the
  enemies go to is lot 3's, BattleGfxEnemiesWander). When a shake is over for the first of two joined enemies, the seventh takes its shift.
- **Lines** (`way_measures.c`, `path_lines.c`): a dot a step on the longer side. The path is worked out from `from`, `step_x`, `moved_x`: a place is where it should be at that step, never a sum of cut parts where the original did not cut.
- **Leaps**: heights are 1/65536 dot; `WayPeak` 64 steps, 64 dots above the middle and not above the field, `leap_wait` 36.
- **Circles, ovals**: 256 parts of a turn, `battle_sines`. The two sizes of the path's circle, {0x2020, 0x204B} and {0x0808, 0x0810}, are the program's.
- **Curves** (`path_homing.c`): the angle changes until it points at the goal, then a line. The square of 16 dots that the original asks ScreenTile for is `>> 4`.
- **FlyOut** ends at the picture's edges, not at 0 and 255.
- **Walks**: hops of eight steps by `hop_ways`; the flood over `taken_squares` has 30 steps at most; squares outside 16 by 16 are walls. `attack_reach` is 1 when there is a path to the target; the two who shoot look for one only within 40 dots.
- `battle_numbers.c`: SplitMarks, ThreeDigits, TwoDigits, BlankZeros, SineTimes, AngleBetween. The angle's table is 32 by 32 a quarter; a longer way is halved until it fits.
- Commands of this lot return their length; a command that waits returns 0 and leaves run_on alone.
- Faults to mend: an ellipse or circle for all targets counts its targets the wrong way; a curve for all targets begins again for those who have arrived; ShiftTo goes on when the first of all is there; DashToPeak reads the
  speed at twice the sprite's number; a leap for all targets does nothing; FigureLeapTo writes over its height; AskWayTo (lot 3) keeps length and factor at one place; WalkFreeCount is never reached.

## Lot 3, fighters

- **Pictures**: `BattleGfxBuildPicture` writes a figure's tiles into its own room (`figure_tile`) and its sprites, for every size, at once. Poses `figure_pose(look, pose)`. BuildPictureNow is the same.
- **Animation between actions** (`fighter_animation.c`): one group a round (`figure_show.turn`), so that the pace is the original's; that is the pace of poses, not a load. Members: `frame_wait` 1, 2, 3 at the start, a pose has 8 steps,
  a time / 5 and at least 1. Enemies: move kind 0 the list's step 0x0C, 1 0x04, else 0x18; 8 pictures and times are taken, 4 used at most; time / 5; time 0 ends it.
- **States** (`fighter_states.c`): what is shown is `figure->mark` with `state_marks[kind][picture]`, a large sprite of its own, or colours that glow (`glows`, `state_colours`). Beyond that nothing takes a palette. CheckStates in a round looks
  at one enemy (`state_turn`), as does the original; at an action's end all.
- **Boxes**: a box ends 8 below the place unless SETUP_PARTY_SQUARES_FREE. IsWithin4 ... IsWithin64 are `BattleGfxIsWithin(one, other, dots)`; Measure too.
- **Questions** (`fighter_questions.c`, `BattleGfxAskPlaces`): `place_asked` has question, fighter, measure and answer: a `PLACE_` code or a fighter is dropped in at once. No data asks question 13. Distances are the original's sums: the balance hangs
  on them.
- **Enemies' walks** (`enemy_wander.c`): `fighter_wanted_moves` and `enemy_aims` from the rules, `stands_watching` back to them. `walk_pauses`, `speed_steps`, `enemy_moves`. The random part goes by `random_numbers`. An enemy with ENEMY_FLOATS stops nobody, but is stopped as all are; only MOVE_WITHIN_4, MOVE_PACE_FLYING and MOVE_ORBIT_FLYING pass holes and others.
  All squares count from 0 to 15: at the screen's edge enemies turn as they always did. Faults: EnemyCharge's finish has the wrong number; choose_spot never takes the last quarter; MarkTakenSquares (lot 1) reads three past the last
  enemy when it begins behind the party.
- **The fallen** (`fighter_records.c`, BattleGfxRemoveFallen): `is_out`, walk stopped; when its usual priority is not 0 and it has no way of its own to end, its colours go into PALETTE_ROUND, in `screen_colours` and `shown_colours` both (taken from
  `battle_palette(figure_palette(n))` when it has a line of its own), `palette` = PALETTE_ROUND, BattleGfxDissolveBattler; then `present` = false. One that is hidden is only taken out.
- **Items won meanwhile** (`fighter_records.c`, BattleGfxHandItemBack): for each member with `item_won_waits`: `BattleListWonItem(member)` (battle/battle_party.h), which does all of it, and `item_window_redraw` when the item list is open.
- **Dissolving** (`enemy_dissolve.c`): wait until layers are back. With a special enemy of a kind other than 0 and 2: only dissolve under SCENE_SPECIAL_END; else a part of it dissolves without sound, then comes effect 0x40, and the story keeps layer 1 off. An enemy whose
  kind has KIND_LOOK_1: effect 0x38 alone. All others: sound 0x95 at its place, 10 frames, and 32 steps of two points by `dissolve_steps`. It takes dots from its own tiles (`figure_tile`), which no other enemy shares, so that more than one may dissolve.
- **The party's poses**: victory and escape, 64 frames, a step every second frame; the four lists begin at 0x00 idle, 0x20 escape, 0x28 victory, 0x30 ready. BattleGfxWon: ScreenWork, battle_over, the enemies stop, the marks of the members' states away, the three members out of
  the menu with a frame behind each, no one active, DrawMenu, the pose unless SETUP_NO_VICTORY_POSE. BattleGfxLost: ScreenWork, battle_over, a frame, the pose of everybody.
- **Targets** (`target_groups.c`, `target_shapes.c`): the reach is `BattleItem.reach`; bit 7 puts the menu aside (`shows_panel`, `put_aside`). FindGroup is the rules' question over `search_area`, and answers in `area_found`; both use FindIn...(list).
  What stands in an area is worked out with the original's sums. A list ends with FIGHTER_NONE; the active member first where the record says so.

## Lot 4, menus

- **A turn of the menu** is one in four frames (`battle_menu.turn_waits`, set by the frame work). BattleGfxFrame (service 3): while no escape is asked: `walks_held` off; who holds L and R against SETUP_NO_ESCAPE is told so once (TechHelp(HELP_NONE), TechHelp(0x75)). Then a wait,
  ScreenWork, Animate, EnemiesWander, FindAllBoxes; a second wait, ScreenWork; the menu's turn if it waits (OpenNextWindow, DrawMenu, MenuButtons, MenuHands), then `battle_buttons.presses` = 0; EnemiesWander, FindAllBoxes.
- **Buttons**: `battle_buttons.presses`, BUTTON_ names. L and R at once is running (screen_frame.c keeps it), so a list does not turn its page while both are held in `battle_buttons.held`.
- **Windows**: BattleMenu. A command window has 6 rows and 7 cells at column 6 * member; where the neighbour's is open its first column is left out (`command_window_frame`). Text goes into `window_text[page]`, frames into `window_frame`;
  `BattleGfxShowWindowText(page)` and `BattleGfxShowWindowFrame()` bring them onto the picture, both maps and at once.
- **DrawMenu**: at LEVEL_COMMANDS, `drawn` != `active` calls for ClearWindowLayer and DrawPanel, else RefreshPanel, then text and frame. The panel writes a member's line in each turn (`panel_turn`): so its figures count as they did.
- **The panel** (`party_panel.c`): name cells 0x29, 0xA9, 0x129 where a gauge stands, else 0x1B, 0x9B, 0x11B; hit points at 0x68, 0xE8, 0x168, with a gauge 0x5A, 0xDA, 0x15A, with the frame 0x66, 0xE6, 0x166 (two bytes a cell, 64 a row, from the page's first).
  A gauge is 32 steps in cells 0x67 to 0x6F with ends 0x5D and 0x5E. Low hit points blink with `low_life_blink`.
- **Hands**: a hand is LETTER_HAND, four letters, in a window, and tile 0 in PALETTE_HANDS on the field, 16 left of the middle of the body: one for every target shown. The marker is four sprites of tile 6 at (-12, -36), (-4, -36) mirrored, (-12, -12) upside
  down, (-4, -12) both. Cells of the hand: commands 0, 0x80, 0x100; techniques 2, 0x82, 0x102, in Japanese 2, 0x16, 0x82, 0x96, 0x102, 0x116; items 2, 0x82, 0x102, in Japanese 2, 0x1E, 0x82, 0x9E, 0x102, 0x11E.
- **Techniques**: `technique_list`; the hand can stop at LINE_TECHNIQUE, in Japanese also at LINE_NOT_LEARNED. The side with "MP" is 9 cells from column 21. From number 0x39 on they are combined: hands at the partners. 0x74 wants the Masamune (0x42) in Frog's hand.
- **Items**: an item that is taken lowers `count` by one here, and the rules give it back with `BattleGiveBackChosenItem` when the order is taken back. LAST_SCROLL 0xFA; arrows LETTER_ARROW at the window's edge. BattleGfxHandItemBack (lot 3) comes first in every turn of the menu.
- **Orders**: BattleGfxGiveOrder writes `member_orders[member]` and `command_queue`.
- **Aiming**: with `one_only` and `changed`, a target above line 0x2D or below 0x9C sends the windows to the other edge (`battle_screen.windows_low_wanted`), and the band names him: HelpMessage11 with his life where somebody can see it (`enemy_life_shown`, `enemy_life_known`), else 12; an enemy in `enemy_names_hidden` as HELP_NONE.
- **Messages** (`battle_messages.c`): the letters are drawn with the text program (world/text.h) into two canvases, `field_over_tiles` and `effect_layer_tiles`, from MESSAGE_UPPER on, 0x30 between the rows; the cells are in the band's rows of both maps. All letters
  of a text at once. Message: its sound (`message_sounds`), text, 2 frames, band, 16 frames, `message_times[speed]` or a button, message 8 always 60, band away, 16 frames. EnemySpeech: 8 frames, the same line again only renews the time. TechHelp, HelpMessage11, -12: not while an
  enemy speaks, nor again for the same subject; HELP_NONE only forgets. MessageTimeStep: at the end of the time the speech's line, `speech_shown`, `band_shown`, `timed` go.
- **Start** (`battle_screen_start.c`): the picture and its defaults, stage SETTING_UP, layout LEAVING, windows_low as the setup wants, rest edges whole and shapes empty, `living_scene` by the scene marks (bit 0 the layers allowed 0xFD and its map; bit 1 clear: moving colours of the sprites off),
  FindSceneStep, effect colours kept, ClearMessage, FieldBattleMusic, NotePaletteStates. Windows open in 23 steps, two a frame, from 2 to 48 rows, with sound 8; OpenWindows and CloseWindows only give the order, WindowsStandStill tells.
- **End** (`battle_screen_end.c`): SCENE_SONG_ENDS clears the option that the song goes on; layers back; the song down (SOUND_SONG_VOLUME, 15 frames) unless it goes on; windows closed; LAYOUT_NO_WINDOWS; a frame. By scene marks: SCENE_LIVING with story ending 0: silence, pace 3, order 0x80, 128 frames, effect
  0x84, else 0x87; SCENE_SPECIAL_END alone: 0x87 when the story's ending is not 0. LAYOUT_LEAVING; STAGE_LEAVING until the sound is still; scene marks 0; FieldMusicBack; one more frame.
- `battle_palettes.c`: exchanges of lines 1 to 3 with 5 to 7 in both sets; white; the scene's lines 2 to 4 to 5 to 7 with their moving colours. `effect_waits.c`: only the waits with menus and PlaySound are left; transfers and raster lines are gone.
- Faults to mend: OpenNextWindow fills the line's last place the wrong way about, so of three who wait the third stays there twice.

## Lot 5, shapes

- A shape is `window_row(window, line)`, an upper and a lower edge for every row of the picture (battle_first_line() to battle_last_line()). They are `float` columns, and are drawn as slanting sides without steps. Work them out from the geometry: for each row n where the
  shape is at height n and at height n + 1. Not from the original's whole numbers a line, and never with one edge for a row that has two. Nobody but `screen_frame.c` calls picture_window_rows. The sides that lay on 0 or 255 are PICTURE_LEFT and PICTURE_RIGHT.
- A shape stays until it is drawn again. A frame's scripts find `window_row_before`: the shape of the frame before, for BattleGfxRepeatWindow and KeepWindow. FillWindows: 0 closes both, 1 the first, 2 the second, 3 opens the first.
- When a window only lights or blackens (the tint added or taken, inside or outside, on a region), it is smooth; the picture does that by itself, row by row. It falls back to whole columns only on rows where the sub screen is mixed inside of it.
- **Circles** (`screen_script_circle.c`): radius 0 to 255 and a style, table below. Sides from the root, in float. "Flat", "tall" and "wide" halve or double one way. A circle whose radius uncovers the whole screen goes on with the same growth until battle_first_column() and
  the rest are uncovered; its radius for the scripts stays the byte.
- **Triangles** (`screen_script_triangle.c`): ScreenTriangle; corners are FinePoints from distance and angle, squeeze and `scale`; solids by TurnPoint about three axes (`triangle_models`). TurnPoint's cut to a byte in its sums is the original's rounding: use the fine sines and
  keep fractions, the angles stay the script's.
- **Beams** (`screen_script_beams.c`, `window_shapes.c`, `window_triangles.c`): `beam_corners[window]`; "falling" ones begin at battle_first_line(). SortCorners, SideSlope and FourSlopes need no divisions by zero but `BattleGfxSlope`. A turning line keeps its end points on
  the screen's border (`line_ends`), and the line goes on beyond them.
- **Services** (`screen_script_services.c`): opcodes as in the table (those that no script has are in btlgfx.md); the operands are behind the opcode, `script->place` is past them. Opcode 41, 62: nothing to do. SwapSpritePalettes ends `figure_show.palettes_swapped`.
- **Specials** (`screen_specials.c`): 29, table below. The colour band is `colour_band[96]`, repeated by line & 95 down the whole picture; heights 0 to 30 in steps of 2 and back, less `colour_band_dimming`; black when all three parts are 0.
- `effect_arithmetic.c`: EffectSineTimes and -CosineTimes, HalfSine, SqueezedSine, TurnPoint. StartSine and StartCosine are the first half of the sums.
- Faults to mend: BendWindows' (lot 6) carry; the edges that jump by a column where the sums took a carry along. An edge is where its geometry puts it.

## Lot 6, layers

- **A script** (`screen_script.c`): the first byte's lower four bits are the frames of a step. Below 0x7F a byte shows map (byte + frame_offset), 0x7F ends the step, 0xFF the script, 0x80 and more is opcode byte - 0x80. When both scripts have ended, `running` is false and `layers_to_restore` true.
  `scroll_way` is SCROLL_EFFECT before the scripts when the effect has the layers, else SCROLL_PLACE.
- **Jumps** (`screen_script_jumps.c`): opcodes 29, 3F, 55, 56, 71 and 76 go back by `screen_go_back(script, operand, distance)`; 29, 55 and 56 with their second operand. The words of 4A, 4B, 11 and of the lists behind 50 and 51 are offsets in `screen_script_code`. 50 and 51 have the variable first.
- **Layers** (`screen_script_layers.c`): BattleLook with the `look_take_...` routines. Only the planes that the tint's byte names change. A change of a fixed colour is held to 0 to 31. WindowsBg12: bit 3 set, the rest's edges are empty, else whole. WindowLogic: bit 7 a second window that is empty but for one dot at the
  right and a whole first one; bits 4 and 5 both, without 7, an empty first; else the whole. Layers that may be shown are cut with `look_layers_allowed`.
- **Loading** (`screen_effect_start.c`, `effect_tiles.c`, `effect_tile_maps.c`): the place's layers fade by `scene_fades` as it always did (31 frames, 15 when only layer 3 was there); then tiles, maps, colours all at once: record `first_set` to + 7 into tiles 0 to 255 of `effect_layer_tiles`, 0xEE and 0xFE emptied, colours to 25 to
  27 and 29 to 31. Effects 0x86 and 0x7B to 0x7F do not take the layers. 0x88 has three forms: 0x88 when fighter 7 is the second target (`targets[1]`), 0x89 when he is the first, else 0x8A. ShowEffectMap writes a map into its quarter of `effect_layer_map`; the whole of it stands twice beside itself, unless only the first quarter
  has something: then it is there once, with empty cells round it.
  RestoreLayers: unless the special end or `keeps_picture`: fade back, SetLayerDefaults, 15 frames, number 0, the borrowed colours 24 to 31 again. ScreenWork does that when no action plays, the asked sound, and a picture that the living scene has asked for.
- **Scrolls** (`scroll_tables.c`): BattleGfxBuildScrollTables gives all three layers for each row of the picture, with `picture_lines_tall`. field_slide is in them. A wave goes by line & 31, or & 63 for the tall ones; lines above 0 and below 223 go on with the pattern. A place's own rows of scroll (FieldRowScroll) stay.
- **Shakes**: distance * strength >> 8; a new distance each `period` from `BattleGfxScatteredByte`; strength steps to `goal`, and at 0 it is off. Then the orders are handed on: `ordered_fade` to slot 2 of the moving colours, `ordered_flash` to 0 and 1 (FieldColourMoveStart). `screen_shake_start.c` has the five bytes of an order: kinds 0 to 3 a flash (`flash_kinds`,
  `flash_times`, `flash_steps`), 4 a shake (byte 1: layers, frames of the way, frames of the strength; byte 2: goal and start), 3 and 4 the same for down; 5 stops.
- **Waves over lines** (`screen_line_waves.c`): `line_waves`, `edge_waves`, wave_count, wave_clock. BendWindows moves both edges of each row by the wave, upper edge by this line's and lower edge by the next one's. Its sum took over a carry that was never cleared: a fault.
- **The living scene** (`last_battle_scene.c`, `screen_tables.c` with BattleGfxSceneWaves alone): LoadScene writes the map and its colours into 32 to 79; a step of its colours moves each part by one, 32 steps; life by eighths of the first enemy. It stands still while an effect runs or slots 0 to 3 are busy.
- A drift in the lines (SplitLines, SpecialLinesDrift, LoosenLine) is by line & 255 in `line_drifts`.

## Lot 7, touch

`battle_touch.c` has two routines for others: `TouchGame BattleTouchGame(void)` (btlgfx.h) and `void BattleTouchStep(void)` (btlgfx_menus.h), which `screen_frame.c` calls once a frame behind the pad. The model is `ff6/native/ff6/src/btlgfx/battle_touch.c`; TOUCH.md, "In a battle", says what a touch does.

- **It leads the menu's own cursors** and adds a button to `battle_buttons.presses`; the menu's next turn does the rest, with its sound and its rules. It never writes an order. Where a turn of the menu redraws what the finger moved, set `command_hand_redraw`, `item_hand_drawn` = WINDOW_NONE or `battle_targets.changed`, as `menu_input.c` does for the pad.
- **What is there**: a finger by `touch_point()`: a new `number` is a new finger; it chooses when `held` ends without `given_up`, with nothing moved and still on the same thing. While it lies there the hand goes along. Keep the last number and what was under the finger in `static` state, emptied when a battle's display begins (`battle_screen.stage` is STAGE_SETTING_UP).
- **Where things are**: windows do not slide: `battle_window_places()` has the lines of the windows and the band; columns are 0 to 255. A row of text is 8 lines, a line of a list two rows from MAP_ROW_TEXT on; a command window is 7 columns from column 6 * member. Fighters slide: the finger's column less field_slide_x, its line less field_slide_y, against `boxes` and the place
  of `figure_mover(n)`; a body is `half_width` to both sides and `box_height` high, taken a few dots larger. The nearest of several counts.
- **Commands** (LEVEL_COMMANDS): a touch on another window that is open makes it `active`; on a command: `command_hand[active]` and BUTTON_A. A member on the field, or his line in the panel, who has an open window: his window. A gauge that is not full does nothing.
- **Lists**: the row under the finger: `technique_hand[active].row` or `item_hand.row` (Japanese: two in a line, counted across) and BUTTON_A; a line that `technique_line_stops_hand` refuses is passed over. `moved` over 8 lines makes it a drag: `top` by whole lines, held to the list's length (LAST_SCROLL for items), and then the lift chooses nothing.
- **Targets**: `battle_targets.found` has who can be aimed at. A touch on one of those makes `hand` his place and `changed`; on the one who is aimed at already it is BUTTON_A. With `whole_group` a touch on any of `shown` is a yes. A hand's target is a touch on its body, not on the hand.
- **Spots**: SPOT_BACK outside LEVEL_COMMANDS or while picking; SPOT_PAGE_UP and -DOWN in a list of items that is longer than its window; SPOT_MOVE while the windows stand still; SPOT_NEXT while a message or a speech is in the band and waits (`message_band`, `battle_screen.band_shown`); SPOT_RUN whenever somebody could run: not in a demo, not `no_escape`, no action, with `leader` = game.march[0]'s
  member as in the field's. `free_from` and `free_to` are the lines between the windows and the band, by battle_window_places. `layout` TOUCH_BATTLE; TOUCH_WATCH in the demo and while the display goes up or comes down. SPOT_RUN is held L and R by itself (input/touch.c), SPOT_BACK is ACTION_CANCEL, so this file has to read neither.
- **State** needed: the finger's number and what it lies on; everything else is the menus'.

## The tables of numbers

Each name is that of the routine without its prefix BattleGfx. In brackets the file, where the numbers go on in another.

**BattleGfxAreaShape** (7)

(target_shapes.c) 00 FindInLine, 01-02 FindInCircle, 03 FindInTriangle, 04 FindInLine, 05 FindInTriangle, 06 FindInRow.

**BattleGfxTargetKind** (33)

(target_groups.c) 00 TargetOneMember, 01 TargetParty, 02 TargetSelf, 03 TargetFallen, 04 TargetParty, 05 TargetAyla, 06 TargetFrog, 07 TargetOneEnemy, 08
TargetEnemies, 09 TargetEveryone, 0A TargetEnemies, 0B TargetLine, 0C TargetBand, 0D TargetLineFromRobo, 0E TargetOneMember, 0F TargetRow, 10 TargetOneMember,
11 TargetAroundSelf, 12 TargetAroundEnemy, 13-14 TargetAroundRobo, 15-17 TargetOneMember, 18 TargetTriangle, 19 TargetOneMember, 1A TargetAroundEnemy, 1B
TargetAroundMagus, 1C-20 TargetOneMember.

**BattleGfxPlaceQuestion** (15)

(fighter_questions.c) 00 NearestMember, 01 FurthestMember, 02 NearestEnemy, 03 FurthestEnemy, 04 AskWithin32, 05 AskOtherHeight, 06 AskBelow, 07
AskToTheRight, 08 AskWayTo, 09 AskUpperHalf, 0A AskLowerHalf, 0B AskLeftPart, 0C AskRightPart, 0D AskDifference, 0E AskWithin48.

**BattleGfxStateLook** (15)

(fighter_states.c) 00 StateShowsNot, 01-02 StateMark1, 03 StateMark2, 04 StateMark3, 05 StateMark4, 06-07 StateColours, 08 StateMark5, 09 StateMark6, 0A
StateMark1, 0B-0D StateColours, 0E StateMark7.

**BattleGfxEnemyMove** (9)

(enemy_wander.c) 00 EnemyStand, 01 EnemyComeCloser, 02 EnemyCharge, 03 EnemyComeAbreast, 04 EnemyKeepDistance, 05 EnemyOrbit, 06 EnemyPaceRound, 07
EnemyGoStraight, 08 EnemyGoToMiddle.

**BattleGfxFacingKind** (25)

(script_points.c) 00-09 FacingLikeFighter, 0A-13 FacingTowardsFighter, 14-17 FacingFixed, 18 FacingTowardsMiddle.

**BattleGfxPointKind** (72)

(script_points.c) 00-08 PointFighter, 09-11 PointFighterBody, 12 PointUnchanged, 13 PointHalfWayTarget, 14 PointHalfWayHelper1, 15 PointHalfWayHelper2, 16
PointBetweenThree, 17 PointInFront, 18 PointMiddle, 19-1B PointStartPlace, 1C-23 PointSprite, 24-29 PointBetween, 2A-31 PointStored, 32-3F PointBetween, 40
PointHalfWayHelpers, 41-47 PointBetweenSprite.

**BattleGfxScriptCommand** (224)

00 ScriptEndPart (script_parts), 01 ScriptEndAction, 02 ScriptPlay (script_animations), 03 ScriptPlayOnce, 04-06 ScriptShowFirst, 07 ScriptOwnSpeed, 08-0F
ScriptSpeed, 10 ScriptGoTo (script_straight_ways), 11 ScriptGoToMark, 12 ScriptGoToPoint, 13 ScriptCurveTo (script_curved_ways), 14 ScriptCurveToMark, 15
ScriptCurveToPoint, 16 ScriptWalkRoundTo (walk_paths), 17 ScriptWalkRoundToMark, 18 ScriptWalkRoundToPoint, 19 ScriptPutAt (script_places), 1A
ScriptPutAtMark, 1B ScriptPutAtPoint, 1C ScriptFollow, 1D ScriptFollowNobody, 1E ScriptCall (script_parts), 1F ScriptReturn, 20 ScriptWait, 21
ScriptReturnIfZero, 22 ScriptWaitVariable, 23 ScriptWaitFirst, 24 ScriptWaitSecond, 25 ScriptEndIfNoTarget, 26 ScriptShowStep (script_animations), 27
ScriptInFront (script_marks), 28 ScriptInRow, 29 ScriptHide, 2A ScriptUnhide, 2B ScriptClearShift, 2C ScriptAppear, 2D ScriptStopSceneryColours, 2E
ScriptStartSceneryColours, 2F ScriptEndAction (script_parts), 30 ScriptSetVariable (script_variables), 31 ScriptSetFirst, 32 ScriptSetSecond, 33
ScriptMarkPoint (script_places), 34 ScriptCountUpVariable (script_variables), 35 ScriptCountUpFirst, 36 ScriptCountUpSecond, 37 ScriptCountDownVariable, 38
ScriptCountDownFirst, 39 ScriptCountDownSecond, 3A ScriptAddToVariable, 3B ScriptAddToFirst, 3C ScriptAddVariableToFirst, 3D-40 ScriptEffectPoint
(script_places), 41 ScriptCopyVariable (script_variables), 42 ScriptKeepFirst, 43 ScriptMarkBeside (script_places), 44 ScriptMarkHere, 45-46
ScriptEffectPoint, 47-48 ScriptTieEffectPoint, 49 ScriptAddWithin (script_variables), 4A ScriptSwapSecond, 4B-4C ScriptEndAction (script_parts), 4D
ScriptSwapSecond (script_variables), 4E ScriptSwapThird, 4F ScriptSwapFourth, 50-55 ScriptNumbers (script_numbers), 56-5C ScriptEndAction (script_parts), 5D
ScriptComeBack (script_marks), 5E ScriptGoAway, 5F ScriptSkipByte (script_parts), 60 ScriptColours (script_palettes), 61-64 ScriptStartColourLoop, 65-68
ScriptStopColourLoop, 69 ScriptColourFighters, 6A ScriptOwnColours, 6B ScriptStartColourRound, 6C ScriptFlicker, 6D ScriptStopColourRound, 6E
ScriptShowAllSprites (script_marks), 6F ScriptHideAllSprites, 70 ScriptShowSprite, 71 ScriptHideSprite, 72 ScriptTurn (script_headings), 73 ScriptSpriteBefore
(script_marks), 74 ScriptSpriteBehind, 75 ScriptHeadAs (script_headings), 76 ScriptHeadAlong, 77 ScriptHeadAside, 78-79 ScriptSound (script_sounds), 7A-7B
ScriptSoundAtPoint, 7C ScriptWeaponSound, 7D ScriptWeaponSecondSound, 7E-7F ScriptEndAction (script_parts), 80 ScriptShakeScreen (script_sounds), 81-84
ScriptTieEffectPoint (script_places), 85 ScriptHead (script_headings), 86-97 ScriptEndAction (script_parts), 98 ScriptLeapPoint (script_arcs), 99
ScriptLeapMemory (script_leaps), 9A ScriptDipPoint, 9B ScriptDipMemory, 9C ScriptLeapPoint (script_arcs), 9D ScriptLeapMemory (script_leaps), 9E-A1
ScriptEndAction (script_parts), A2 ScriptWalkOn (script_walks), A3 ScriptEndAction (script_parts), A4 ScriptAfterImages (script_figure_looks), A5
ScriptAfterImagesEnd, A6-A7 ScriptEndAction (script_parts), A8 ScriptWalkSteps (script_walks), A9 ScriptWalkStepsFree, AA-BF ScriptEndAction (script_parts),
C0 ScriptCirclePoint (script_circles), C1 ScriptCircleMemory, C2 ScriptEllipsePoint, C3 ScriptEllipseMemory, C4 ScriptShiftDown (script_figure_looks), C5
ScriptShiftBack, C6-CF ScriptEndAction (script_parts), D0 ScriptFigureMarkAdd (script_figure_looks), D1 ScriptFigureMarkClear, D2 ScriptHighLeap
(script_leaps), D3 ScriptDashToPeak, D4 ScriptLeapWait, D5 ScriptDashWait, D6 ScriptMoveUntilDone, D7 ScriptRememberWayPoint, D8 ScriptShake
(script_figure_looks), D9 ScriptSetPriority, DA ScriptResetPriority, DB-DF ScriptEndAction (script_parts).

**BattleGfxScreenOpcode** (122)

00 ScreenSpecial (screen_specials), 01 ScreenSetSpeed (screen_script), 02 ScreenMoveLayer (screen_script_scroll), 03 ScreenLoopStart (screen_script_jumps), 04
ScreenLoopEnd, 05 ScreenFrameLoopStart, 06 ScreenFrameLoopEnd, 07 ScreenLayout (screen_script_services), 08 ScreenClearWindow, 09 ScreenCircleMove
(screen_script_circle), 0A ScreenCircleSet, 0B ScreenDrawCircle, 0C ScreenSavePositions (screen_script_services), 0D ScreenLoadPositions, 0E
ScreenColorChange, 0F ScreenWave (screen_script_scroll), 10 ScreenMosaicStep (screen_script_layers), 11 ScreenCall (screen_script_jumps), 12 ScreenReturn, 13
ScreenLayersAndMath (screen_script_layers), 14 ScreenWindowsBg12, 15 ScreenWindowsBg34, 16 ScreenWindowsSprites, 17 ScreenTurningLine (screen_script_beams),
18 ScreenWindowLogic (screen_script_layers), 19 ScreenWindowLogicSprites, 1A ScreenMathControl, 1B ScreenMathLayers, 1C ScreenFixedColor, 1D ScreenMainLayers,
1E ScreenSubLayers, 1F ScreenMainWindowLayers, 20 ScreenSubWindowLayers, 21 ScreenDrawTriangle (screen_script_triangle), 22 ScreenTriangleSet, 23
ScreenTriangleMove, 24 ScreenTriangleCorners, 25 ScreenSaveTriangles, 26 ScreenLoadTriangles, 27 ScreenSolidSet, 28 ScreenTriangleMoveSolid, 29
ScreenBackUntilVariable (screen_script_jumps), 2A ScreenPinToTarget (screen_script_scroll), 2B ScreenCircleOnTarget (screen_script_circle), 2C
ScreenBeamAlongSecondPair (screen_script_beams), 2D ScreenTriangleMiddle (screen_script_triangle), 2E ScreenDrawScaledTriangle, 2F ScreenTriangleOnParty, 30
ScreenMode (screen_script_layers), 31 ScreenTriangleScale (screen_script_triangle), 32 ScreenKeepWindow (screen_script_services), 33 ScreenRipple
(screen_script_scroll), 34 ScreenPinToTriangle, 35-36 ScreenDrawSquare (screen_script_circle), 37 ScreenMapPlace (screen_script), 38 ScreenDrawBeamTriangle
(screen_script_triangle), 39 ScreenColors (screen_script_services), 3A ScreenSolidSpin (screen_script_triangle), 3B ScreenSolidModel, 3C ScreenSolidTurn, 3D
ScreenCircleStyle (screen_script_circle), 3E ScreenSolidThirdModel (screen_script_triangle), 3F ScreenBackWhileColors (screen_script_jumps), 40 ScreenShake
(screen_script_scroll), 41 ScreenWaitLine (screen_script_services), 42 ScreenTriangleGrow (screen_script_triangle), 43 ScreenCountLast (screen_script), 44
ScreenSpiral (screen_script_scroll), 45 ScreenCircleTarget, 46 ScreenTriangleRock (screen_script_triangle), 47 ScreenTriangleToEnemyHeight, 48
ScreenToEnemyHeight (screen_script_scroll), 49 ScreenFightersOtherPalettes (screen_script_services), 4A ScreenJump (screen_script_jumps), 4B
ScreenJumpIfSpecialEnemy, 4C PointDirection (screen_script_beams), 4D ScreenStartSwing (screen_script_scroll), 4E ScreenSwingStep (screen_script_services), 4F
ScreenEchoWindowOpposite, 50 ScreenJumpByLowNibble (screen_script_jumps), 51 ScreenJumpByHighNibble, 52 ScreenColorsFromVariable (screen_script_services), 53
ScreenCircleGrow (screen_script_circle), 54 ScreenCircleShrink, 55 ScreenBackUntilGone (screen_script_jumps), 56 ScreenBackUntilWide, 57 ScreenScatter
(screen_script_scroll), 58 ScreenAddToVariable (screen_script), 59 ScreenBeamBetweenPoints (screen_script_beams), 5A ScreenConeToTarget, 5B ScreenEchoWindow
(screen_script_services), 5C ScreenSound, 5D ScreenTriangleOnTargetsFar, 5E ScreenHoldFighters, 5F ScreenPinAtRandom, 60 ScreenKeepSprites, 61
ScreenSwapSpritePalettes, 62 ScreenNoLineWait, 63 ScreenTriangleOnTargets (screen_script_triangle), 64 ScreenSoundAtPoint (screen_script_services), 65
ScreenCountUp (screen_script), 66 ScreenHoldColorCycles (screen_script_services), 67 ScreenSplitLines (screen_script_scroll), 68 ScreenBandHeight
(screen_script_services), 69 ScreenBandWidth, 6A ScreenBackdropColor (screen_script_layers), 6B ScreenSwirl (screen_script_services), 6C ScreenStretch, 6D
ScreenDriftWave, 6E ScreenCurtain, 6F ScreenColorsCount, 70 ScreenRadiusFromVariable (screen_script_circle), 71 ScreenBackWhileLoading (screen_script_jumps),
72 ScreenLoadGraphics (screen_script_services), 73 ScreenSwirlRunning, 74 ScreenSwayingBeam, 75 ScreenLayerMask (screen_script_layers), 76
ScreenBackUntilSignal (screen_script_jumps), 77 ScreenColorStage (screen_script_services), 78 ScreenCopyColor (screen_script_layers), 79 ScreenSetByte
(screen_script).

**BattleGfxScreenSpecialKind** (29)

(screen_specials.c) 00 SpecialBandFull, 01 SpecialBandScroll, 02 SpecialClosedCone, 03 SpecialOpenCone, 04 SpecialClearRipple, 05 SpecialRotateCorners, 06
SpecialTriangleFromLeft, 07 SpecialCloseInTwo, 08 SpecialClearAngles, 09 SpecialSpritesInFront, 0A SpecialLayerCurveUp, 0B SpecialLayerCurveDown, 0C
SpecialWaveTable, 0D SpecialWindowWaves, 0E SpecialBandGrow, 0F SpecialNoDissolve, 10 SpecialBandBlack, 11 SpecialFreeColors, 12 SpecialKeepPointDown, 13
SpecialBandOnSprites, 14 SpecialPresetCounters, 15 SpecialLinesReset, 16 SpecialLinesDrift, 17 SpecialOtherColors, 18 SpecialColorsAway, 19 SpecialSignal, 1A
SpecialAllWhite, 1B SpecialCountEnemies, 1C SpecialSpritesWhite.

**BattleGfxMoveLayerWay** (8)

(screen_script_scroll.c) 00 LayerDownLeft, 01 LayerDown, 02 LayerDownRight, 03 LayerLeft, 04 LayerRight, 05 LayerUpLeft, 06 LayerUp, 07 LayerUpRight.

**BattleGfxDrawCircleStyle** (6)

(screen_script_circle.c) 00 CircleStyleRound, 01 CircleStyleFlat, 02 CircleStyleColumn, 03 CircleStyleTall, 04 CircleStyleWide, 05 CircleStyleLarge.

**BattleGfxScreenOrderKind** (6)

(screen_shake_start.c) 00-03 StartFlash, 04 StartShake, 05 StopShake.

**BattleGfxWindowFillWay** (4)

(window_effects.c) 00 CloseBothWindows, 01 CloseFirstWindow, 02 CloseSecondWindow, 03 OpenFirstWindow.
