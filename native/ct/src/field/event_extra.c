/*
 * event_extra.c: the commands that the DS version has more than the original, which its own places use. In the original their
 * numbers did nothing. game.extra is what those places remember.
 */
#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"
#include "system/game.h"

static u8 *extra_at(u16 at) { return &game.extra[EventByte(at) % EXTRA_BYTES]; }

/* $3A: a number into one of them. Number, which. */
EventNext EventSetExtra(u16 at)
{
    *extra_at((u16)(at + 2)) = EventByte((u16)(at + 1));
    return event_go_on((u16)(at + 3));
}

/* $3D: a variable into one of them. Variable, which. */
EventNext EventPutExtra(u16 at)
{
    *extra_at((u16)(at + 2)) = (u8)*EventVariableAt((u16)(at + 1));
    return event_go_on((u16)(at + 3));
}

/* $3E: and back. Which, variable. */
EventNext EventGetExtra(u16 at)
{
    event_low_byte(EventVariableAt((u16)(at + 2)), *extra_at((u16)(at + 1)));
    return event_go_on((u16)(at + 3));
}

/* $74, $78: the same with a word. */
EventNext EventGetExtraWord(u16 at)
{
    unsigned which = EventByte((u16)(at + 1));

    *EventVariableAt((u16)(at + 2)) = (u16)(game.extra[which] | game.extra[(which + 1) % EXTRA_BYTES] << 8);
    return event_go_on((u16)(at + 3));
}

EventNext EventPutExtraWord(u16 at)
{
    unsigned which = EventByte((u16)(at + 2));
    u16 value = *EventVariableAt((u16)(at + 1));

    game.extra[which] = (u8)value;
    game.extra[(which + 1) % EXTRA_BYTES] = (u8)(value >> 8);
    return event_go_on((u16)(at + 3));
}

/* $45, $46: a bit of one of them set, or cleared. Bit, which. Number 0 was for the lower screen's map. */
EventNext EventSetExtraBit(u16 at)
{
    *extra_at((u16)(at + 2)) |= (u8)(1u << (EventByte((u16)(at + 1)) & 7));
    return event_go_on((u16)(at + 3));
}

EventNext EventClearExtraBit(u16 at)
{
    *extra_at((u16)(at + 2)) &= (u8)~(1u << (EventByte((u16)(at + 1)) & 7));
    return event_go_on((u16)(at + 3));
}

/* $6E: goes on if one of them compares with a number in the way asked for; jumps if not. Which, number, way, distance. */
EventNext EventIfExtra(u16 at)
{
    u8 value = *extra_at((u16)(at + 1)), other = EventByte((u16)(at + 2));

    return event_if(EventCompareBytes(EventByte((u16)(at + 3)), value, other), (u16)(at + 4));
}

/* $70: which character is in a place of the party. Place, variable. */
EventNext EventGetMember(u16 at)
{
    event_low_byte(EventVariableAt((u16)(at + 2)), game.march[EventByte((u16)(at + 1)) % MARCHERS]);
    return event_go_on((u16)(at + 3));
}

/* $79: goes on if an object stands in a part of the map; jumps if not. Object, column, row, how many of both, distance. */
EventNext EventIfInside(u16 at)
{
    const FieldObject *object = &field_objects[EventObjectAt((u16)(at + 1))];
    int column = object_column(object) - EventByte((u16)(at + 2)), row = object_row(object) - EventByte((u16)(at + 3));

    return event_if(column >= 0 && column <= EventByte((u16)(at + 4)) && row >= 0 && row <= EventByte((u16)(at + 5)),
                    (u16)(at + 6));
}

/* $85: the layers named stand at once where the view begins at a tile. Column, row, layers; top bit: those are variables. */
EventNext EventPlaceView(u16 at)
{
    enum { IN_VARIABLES = 0x80 };
    u8 layers = EventByte((u16)(at + 3));
    int x = EventByte((u16)(at + 1)), y = EventByte((u16)(at + 2));

    if (layers & IN_VARIABLES) {
        x = (u8)event_variables[x];
        y = (u8)event_variables[y];
    }
    for (unsigned layer = 0; layer < FIELD_LAYERS; layer++) {
        MapLayer *of = &field_map.layers[layer];

        if (layers & 1u << layer) {
            of->x = x * 16 * (of->half_speed ? 2 : 1);
            of->y = y * 16 * (of->half_speed ? 2 : 1);
            field_screen.scroll_x[layer] = MapLayerX(of);
            field_screen.scroll_y[layer] = MapLayerY(of);
        }
    }
    MapDrawAll();
    return event_stop((u16)(at + 4));
}

/* $86: none of the places uses it. */
EventNext EventSetLayerColours(u16 at)
{
    return event_go_on((u16)(at + 4));
}

/* $9B: the view goes to the tile in two variables, as with $E7. */
EventNext EventScrollToVariables(u16 at)
{
    return EventScrollToTile(at, (u8)*EventVariableAt((u16)(at + 1)), (u8)*EventVariableAt((u16)(at + 2)));
}

/* ---- what had to do with the lower screen, the arena or the other handheld ---- */

EventNext EventSkip1(u16 at) { return event_go_on((u16)(at + 1)); }
EventNext EventSkip2(u16 at) { return event_go_on((u16)(at + 2)); }
EventNext EventSkip3(u16 at) { return event_go_on((u16)(at + 3)); }
EventNext EventSkip7(u16 at) { return event_go_on((u16)(at + 7)); }
EventNext EventSkip8(u16 at) { return event_go_on((u16)(at + 8)); }

/* $A4: goes on while a text is shown; jumps if not. */
EventNext EventIfTextOpen(u16 at)
{
    return event_if(dialogue.step != DIALOGUE_NONE, (u16)(at + 1));
}

/* $BF: another object is done with the function it is at, and goes on with what it did before. */
EventNext EventEndOther(u16 at)
{
    enum { LEVEL_IDLE = EVENT_LEVELS - 1 };
    FieldObject *object = &field_objects[EventObjectAt((u16)(at + 1))];

    object->steps_left = 0;
    object->command_under_way = false;
    if (object->level < LEVEL_IDLE) {
        object->saved_at[object->level] = 0;
        do {
            object->level++;
        } while (object->saved_at[object->level] == 0 && object->level < LEVEL_IDLE);
        if (object->saved_at[object->level] != 0) {
            object->script_at = object->saved_at[object->level];
        }
    }
    return event_go_on((u16)(at + 2));
}

/* $FC: the object's turn may last so many commands longer. */
EventNext EventMoreCommands(u16 at)
{
    event_commands_left += EventByte((u16)(at + 1)) + 1u;
    return event_go_on((u16)(at + 2));
}
