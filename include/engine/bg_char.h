#ifndef ENGINE_BG_CHAR_H
#define ENGINE_BG_CHAR_H

#include "global.h"

// Rectangle of tiles passed to BgChar_Load (provisional layout): the halfwords at +2 and +4 are the width and height in
// tiles; their product times the tile size is the offset of the data in the character base.
typedef struct BgCharRect {
    u16 unk00;
    u16 widthTiles;
    u16 heightTiles;
} BgCharRect;

extern "C" u16 *const bgCntRegs[]; // BGxCNT register of each screen (bg_dimensions.cpp)

#endif
