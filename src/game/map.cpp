#include "engine/functions.h"
#include "global.h"
#include "game/map.h"
#include "actor/enemy/rewcell_one.h"

// Map / collision-cell helpers (module map). Original names from the debug build.
//   isAnkyo, PuyoAnkyo

extern const u16 puyoAnkyoCellTable[];

// Non-zero when the cell at (x, y) is not the 0x43 cell that PuyoAnkyo treats as a blocker.
BOOL isAnkyo(u16 x, u16 y) {
    return GetActTile(x, y) != 0x43;
}

// Works out which of the four neighbours (left, right, up, down) are blockers and calls RewCellOne with the
// matching entry of puyoAnkyoCellTable. Returns early when the cell itself is a blocker.
void PuyoAnkyo(u16 x, u16 y) {
    int bits;

    if (isAnkyo(x, y)) {
        return;
    }
    bits = isAnkyo((u16)(x - 0x40), y);
    bits |= isAnkyo((u16)(x + 1), y) << 1;
    bits |= isAnkyo((u16)(x + 0x40), y) << 2;
    bits |= isAnkyo((u16)(x - 1), y) << 3;
    RewCellOne(puyoAnkyoCellTable[bits], x, y);
}
