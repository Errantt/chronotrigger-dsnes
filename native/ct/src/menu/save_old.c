/* save_old.c: saved games of FILE_VERSION 1 (save_files.c), from before the DS version's own places and items were there:
   an item's number was a byte then, and `extra` was missing. */
#include <string.h>

#include "menu/menu_saves.h"

typedef struct OldCharacter {
    u8 number, marks;
    u16 hp, hp_most, mp, mp_most;
    Abilities abilities;
    u8 level;
    u32 experience, technique_points;
    u8 kind_bits, enemy_kind, own_attack;
    u8 states[5], guards[3], gear_states[2];
    u8 helmet, armour, weapon, accessory;
    u16 experience_wanted, points_wanted;
    Abilities raised, with_gear;
    u8 attack, defence;
    u16 hp_most_with_gear;
} OldCharacter;

typedef struct OldGame {
    u8 bag_items[BAG_PLACES], bag_counts[BAG_PLACES];
    OldCharacter characters[CHARACTERS];
    u8 techniques_counted[CHARACTERS], techniques[TECH_GROUPS], accessories_worn[5], march[MARCHERS];
    Settings settings;
    u16 times_saved;
    u8 rounds_finished;
    bool begun;
    u8 number_begun, song, joined;
    u8 names[NAMES][NAME_LETTERS];
    u32 money;
    KeptCursors kept_cursors;
    PlayTime time;
    Arrival arrival, left, entered;
    WorldTravel travel;
    u8 story[STORY_BYTES];
    _Alignas(u32) bool names_japanese;
    u8 other_names[NAMES][NAME_LETTERS];
} OldGame;
_Static_assert(sizeof(OldGame) == OLD_GAME_BYTES, "as version 1 wrote it");

#define SAME(field) memcpy(&to->field, &from->field, sizeof from->field); \
    _Static_assert(sizeof to->field == sizeof from->field, "the same in both")

static void character_to_old(OldCharacter *to, const Character *from)
{
    SAME(number); SAME(marks); SAME(hp); SAME(hp_most); SAME(mp); SAME(mp_most); SAME(abilities); SAME(level);
    SAME(experience); SAME(technique_points); SAME(kind_bits); SAME(enemy_kind); SAME(own_attack);
    SAME(states); SAME(guards); SAME(gear_states);
    SAME(experience_wanted); SAME(points_wanted); SAME(raised); SAME(with_gear); SAME(attack); SAME(defence);
    SAME(hp_most_with_gear);
    to->helmet = (u8)from->helmet;
    to->armour = (u8)from->armour;
    to->weapon = (u8)from->weapon;
    to->accessory = (u8)from->accessory;
}

/* And back, for a game without the DS version's own places: it has none of the items that a byte is too small for. */
void saved_game_to_old(void *bytes, const Game *from)
{
    static OldGame old;
    OldGame *to = &old;

    memset(to, 0, sizeof *to);
    for (unsigned place = 0; place < BAG_PLACES; place++) {
        to->bag_items[place] = (u8)from->bag_items[place];
    }
    for (unsigned n = 0; n < CHARACTERS; n++) {
        character_to_old(&to->characters[n], &from->characters[n]);
    }
    SAME(bag_counts); SAME(techniques_counted); SAME(techniques); SAME(accessories_worn); SAME(march); SAME(settings);
    SAME(times_saved); SAME(rounds_finished); SAME(begun); SAME(number_begun); SAME(song); SAME(joined); SAME(names);
    SAME(money); SAME(kept_cursors); SAME(time); SAME(arrival); SAME(left); SAME(entered); SAME(travel); SAME(story);
    SAME(names_japanese); SAME(other_names);
    memcpy(bytes, &old, sizeof old);
}

static void character_from_old(Character *to, const OldCharacter *from)
{
    SAME(number); SAME(marks); SAME(hp); SAME(hp_most); SAME(mp); SAME(mp_most); SAME(abilities); SAME(level);
    SAME(experience); SAME(technique_points); SAME(kind_bits); SAME(enemy_kind); SAME(own_attack);
    SAME(states); SAME(guards); SAME(gear_states);
    SAME(experience_wanted); SAME(points_wanted); SAME(raised); SAME(with_gear); SAME(attack); SAME(defence);
    SAME(hp_most_with_gear);
    to->helmet = from->helmet;
    to->armour = from->armour;
    to->weapon = from->weapon;
    to->accessory = from->accessory;
}

void saved_game_from_old(Game *to, const void *bytes)
{
    static OldGame old;
    const OldGame *from = &old;

    memcpy(&old, bytes, sizeof old);
    memset(to, 0, sizeof *to);
    for (unsigned place = 0; place < BAG_PLACES; place++) {
        to->bag_items[place] = from->bag_items[place];
    }
    for (unsigned n = 0; n < CHARACTERS; n++) {
        character_from_old(&to->characters[n], &from->characters[n]);
    }
    SAME(bag_counts); SAME(techniques_counted); SAME(techniques); SAME(accessories_worn); SAME(march); SAME(settings);
    SAME(times_saved); SAME(rounds_finished); SAME(begun); SAME(number_begun); SAME(song); SAME(joined); SAME(names);
    SAME(money); SAME(kept_cursors); SAME(time); SAME(arrival); SAME(left); SAME(entered); SAME(travel); SAME(story);
    SAME(names_japanese); SAME(other_names);
}
