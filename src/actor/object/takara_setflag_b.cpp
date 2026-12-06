#include "engine/functions.h"
#include "engine/player.h"
#include "ui/stagesel_common.h"

// Treasure chest module, flagged spawn (second random table). Address -> name (dsd name without an original name):
//   0x0207c0f8 takara_setWithFlagB
// A chest whose flag bit (table entry byte 2, bits 5-7, minus one) is set in gameState.unk_49[3] (chest flags, +0x4c)
// becomes kind 0x10 and the bit is cleared; otherwise a random kind is picked from the table.
// Needs #pragma opt_propagation off (found by bf.py): without it the shift operands of 1 << bit come out swapped.
#pragma opt_propagation off
void takara_setWithFlagB(TakaraEntry *entry, Entity *e, u16 value) {
    u8 bit = (entry->handlerIndex >> 5 & 7) - 1;
    u8 mask = 1 << bit;

    if (gameState.unk_49[3] & mask) {
        set_takara2(0x10, value, e);
        gameState.unk_49[3] &= ~mask;
    } else {
        u8 kind = GetRandomTakara(data_02117a28, e->type);
        set_takara2(kind, value, e);
    }
}
