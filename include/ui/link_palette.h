#ifndef UI_LINK_PALETTE_H
#define UI_LINK_PALETTE_H

#include "types.h"

// Palette link table (5 entries, rodata)
typedef struct LinkPalTable {
    s8 entry[5];
} LinkPalTable;
extern const LinkPalTable data_020ded44;
extern "C" {
s8 linkPalToPanePal(s8 index);
}

#endif
