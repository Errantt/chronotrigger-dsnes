/* narrow_text.h: the menus' words and numbers in the narrow letters. Not in the original. */
#ifndef CT_NARROW_TEXT_H
#define CT_NARROW_TEXT_H

#include "menu/menu_core.h"

/* For a row of a page on its way to the picture (picture_transfers.c): the letters are taken out of it, which leaves
   blanks, and put back as they are to be seen, when the row's other cells are where they belong. */
bool MenuNarrowText(int layer);         /* whether a layer's letters are narrow now */
void MenuNarrowTake(Cell *row);
void MenuNarrowPut(int layer, unsigned seen_row, unsigned page_row, Cell *row);

#endif
