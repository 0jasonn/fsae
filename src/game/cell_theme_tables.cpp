#include "actor/object/frontcheck.h"
#include "game/common_tables.h"

// The cell step table of the terrain checks and the resource replacements of the themes.

// Cell index step per direction: up, right, down, left
extern const s16 cellDeltaTable[] = {-64, 1, 64, -1};
// DataLoad: resource id (first column) and its replacements in themes 1 to 5
extern const u16 dataLoadThemeIdTable[] = {
    0xb4, 0x283, 0x28b, 0x28e, 0x283, 0x28e,
    0xb8, 0x284, 0x28c, 0x28f, 0x284, 0x28f,
    0x285, 0x284, 0x28d, 0x290, 0x284, 0x290,
};
