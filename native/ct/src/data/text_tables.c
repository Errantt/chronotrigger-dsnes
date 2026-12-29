/* text_tables.c: the text program's data and the names, bound to their sections. */
#include "data/text_tables.h"

const Glyph *text_glyphs;
u32 text_glyph_count;
const u8 *text_glyph_widths;
BlockSet text_common_words;
const u8 (*item_names)[NAME_ROW];
BlockSet item_full_names, technique_full_names, enemy_full_names;
const Glyph8 *narrow_letters;
const u8 *narrow_letter_widths;
const u8 (*technique_names)[NAME_ROW];
const u8 (*enemy_names)[NAME_ROW];
const u8 *text_second_nickname;

static BlockSet blocks_if_there(const char *name, u32 count)
{
    return data_there(name) ? data_blocks(name, count) : (BlockSet){ 0 };
}

void data_bind_text(void)
{
    text_glyphs = data_section("text_glyphs", sizeof(Glyph), 0, &text_glyph_count);
    DATA_BIND(text_glyph_widths, "text_glyph_widths", text_glyph_count);
    text_common_words = data_blocks("text_common_words", 0);
    DATA_BIND(item_names, "item_names", ITEM_NAMES);
    item_full_names = blocks_if_there("item_full_names", ITEM_NAMES);
    technique_full_names = blocks_if_there("technique_full_names", TECHNIQUE_NAMES);
    enemy_full_names = blocks_if_there("enemy_full_names", ENEMY_NAMES);
    narrow_letters = NULL;
    narrow_letter_widths = NULL;
    if (data_there("narrow_letters") && data_there("narrow_letter_widths")) {
        DATA_BIND(narrow_letters, "narrow_letters", NARROW_LETTERS);
        DATA_BIND(narrow_letter_widths, "narrow_letter_widths", NARROW_LETTERS);
    }
    DATA_BIND(technique_names, "technique_names", TECHNIQUE_NAMES);
    DATA_BIND(enemy_names, "enemy_names", ENEMY_NAMES);
    DATA_BIND(text_second_nickname, "text_second_nickname", SECOND_NICKNAME_LETTERS);
}
