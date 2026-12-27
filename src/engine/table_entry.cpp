#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/table_entry.h"
#include "ui/widget/res_player_pool.h"

// table_entry: function ResPlayerPool_getPlayer (0x020bc260), provisional name.

// ResPlayerPool_getPlayer(self, index) (0x020bc260, provisional name): the entry at index of the table at +0x14 (0x58 bytes each)
// while index is below the count at +0x2c14, otherwise NULL
NNSG2dCellAnimation *ResPlayerPool_getPlayer(u8 *self, s32 index) {
    s32 count;

    count = ((ResPlayerPool *)self)->count;
    if (index < count) {
        return &((ResPlayerPool *)self)->slots[index];
    }
    return NULL;
}
