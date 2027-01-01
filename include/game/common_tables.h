#ifndef GAME_COMMON_TABLES_H
#define GAME_COMMON_TABLES_H

// Small tables used all over the game (src/game/common_tables.cpp and cell_theme_tables.cpp; the two tables of themes
// 6 to 9 are still extracted from the ROM). cellDeltaTable is declared in actor/object/frontcheck.h.

#include "types.h"

extern const u32 flagBits[];                 // flagBits[i] == 1 << i
extern const u16 dataLoadThemeIdTable[];     // rows of 6: resource id, replacements in themes 1 to 5
extern const u16 dataLoadThemeIdTableHigh[]; // rows of 5: resource id, replacements in themes 6 to 9
extern const u16 cgThemeIdTable[];           // rows of 6: palette id, replacements in themes 1 to 5
extern const u16 cgThemeIdTableHigh[];       // rows of 5: palette id, replacements in themes 6 to 9

#endif
