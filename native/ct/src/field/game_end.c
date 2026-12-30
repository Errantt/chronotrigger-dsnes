/*
 * game_end.c: what comes after an ending, as in the DS version. The original's endings stand for good, and only switching
 * off leads on. Here a button leads on from the last picture: the first time to the scene in which the vortexes appear on
 * the worlds, and then to the saving of the finished game. The one behind the Dream Devourer goes on by itself, to the
 * movie of the year 1005.
 */
#include "field/field.h"
#include "field/field_events.h"
#include "field/field_frame.h"
#include "input/pads.h"
#include "menu/menu.h"
#include "movie/movie.h"
#include "system/game.h"
#include "system/system.h"
#include "video/picture.h"

/* The byte of game.extra: which ending it is, as the DS version's scripts note it, and how far it is. */
enum { EXTRA_ENDING = 0x42, ENDING_NUMBER = 0x3F, ENDING_OVER = 0x40, ENDING_STANDS = 0x80, ENDING_DREAM = 13 };

/* The command in front of which the DS version's script says that the ending stands. */
static const struct {
    u16 place;
    u16 at;                             /* in script_data */
} stands[] = {
    { 0x056, 0x013A }, { 0x056, 0x0138 },       /* English, Japanese: the only one where they differ */
    { 0x057, 0x0270 }, { 0x058, 0x0066 }, { 0x05F, 0x035C }, { 0x0EF, 0x0415 }, { 0x0F0, 0x05F5 }, { 0x190, 0x023B },
    { 0x0A5, 0x047E }, { 0x025, 0x04A9 }, { 0x025, 0x04BF }
};

void EndingStandsBefore(u16 at)
{
    if (!extra_chosen()) {              /* it stands for good, as in the original */
        return;
    }
    for (size_t n = 0; n < COUNT(stands); n++) {
        if (stands[n].at == at && stands[n].place == game.arrival.place) {
            game.extra[EXTRA_ENDING] |= ENDING_STANDS;
        }
    }
}

bool EndingLeavesPlace(void)
{
    enum { ANY = BUTTON_A | BUTTON_B | BUTTON_X | BUTTON_Y | BUTTON_START };
    u8 *ending = &game.extra[EXTRA_ENDING];

    if ((*ending & ENDING_STANDS) != 0 && (pad_pressed & ANY) != 0) {
        *ending |= ENDING_OVER;
    }
    return EndingIsOver();
}

void EndingSceneOver(void)
{
    game.extra[EXTRA_ENDING] |= ENDING_OVER;
}

bool EndingIsOver(void)
{
    return (game.extra[EXTRA_ENDING] & ENDING_OVER) != 0;
}

/*
 * WHAT IT DOES: The way on from an ending. `world`: the scene of the vortexes is to run now, and this is called again
 *   when it is over. Without that the game has begun anew at the end.
 */
Flow EndingGoesOn(bool *world)
{
    enum { BEGIN, FILM, SAVES };
    enum { STORY_VORTEX_SCENES = 0x1FA, STORY_VORTEXES = 0x1FB, PRESENT = 0x01, WORLD_PRESENT = 496, X = 62, Y = 32 };
    struct { MenuAnswer answer; } *k;
    FlowStep *step = FLOW_ENTER(k);
    bool dream = (game.extra[EXTRA_ENDING] & ENDING_NUMBER) == ENDING_DREAM;

    *world = false;
    switch (step->at) {
    case BEGIN:
        if (!dream && ((game.story[STORY_VORTEX_SCENES] | game.story[STORY_VORTEXES]) & PRESENT) == 0) {
            game.story[STORY_VORTEX_SCENES] |= PRESENT;
            game.arrival.place = WORLD_PRESENT;
            game.arrival.x = X;
            game.arrival.y = Y;
            game.extra[EXTRA_ENDING] &= (u8)~ENDING_OVER;       /* until the scene is over, which goes over several worlds */
            *world = true;
            return flow_done();
        }
        step->at = FILM;
        // fall through
    case FILM:
        if (dream && MoviePlay(MOVIE_ENDING_LAST) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (!MenuCompletionBegin(dream)) {
            break;
        }
        step->at = SAVES;
        // fall through
    default:
        if (MenuOpen(MENU_SAVE, 0, &k->answer) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        MenuCompletionEnd();
    }
    game.extra[EXTRA_ENDING] = 0;
    system_restart();
    return flow_wait();
}
