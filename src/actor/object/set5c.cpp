#include "engine/functions.h"
#include "engine/floor_parts_state.h"
#include "global.h"
#include "types.h"
#include "game/cellcommon.h"
#include "actor/enemy/rewcell_one.h"

// Functions in this file (original names from the debug build, or renames for the func_ names):
//   set5c_changeiroankyo, set5c_returnZero -> set5c_returnZero

// Four cell tables: set5c_iroankyoKeys holds the key, floorPartCells the cell that is rewritten for that key
extern const u16 set5c_iroankyoKeys[];

// Rewrites the cell of every table entry whose key matches b
void set5c_changeiroankyo(u16 cell, u16 key) {
    s32 i;

    for (i = 0; i < 4; i++) {
        if (key == set5c_iroankyoKeys[i]) {
            RewCellOne(floorPartCells[i], cell, 0x4000);
        }
    }
}

// Placeholder that always reports 0
int set5c_returnZero(void) {
    return 0;
}
