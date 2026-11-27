#ifndef GAME_BG_TEXT_CELL_H
#define GAME_BG_TEXT_CELL_H

#include "types.h"

// Text background screen entry: character index, flip flags, and palette bank.
struct BgTextCell {
    u16 character : 10;
    u16 horizontalFlip : 1;
    u16 verticalFlip : 1;
    u16 palette : 4;
};

#endif
