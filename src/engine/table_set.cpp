#include "engine/functions.h"
#include "engine/res_player_api.h"
#include "global.h"
#include "types.h"
#include "engine/table_entry.h"
#include "engine/table_set_api.h"

// table_set: functions ResPlayerPool_advance (0x020bc280) and ResPlayerPool_seek (0x020bc2a8), provisional names. Each looks the
// index up with ResPlayerPool_getPlayer and passes value to its own setter (NNS_G2dTickCellAnimation and NNS_G2dSetCellAnimationCurrentFrame).

// ResPlayerPool_advance(self, index, value) (0x020bc280, provisional name): 0 when there is no entry, otherwise sets the
// entry through NNS_G2dTickCellAnimation and returns 1
s32 ResPlayerPool_advance(u8 *self, s32 index, s32 value) {
    NNSG2dCellAnimation *entry;

    entry = ResPlayerPool_getPlayer(self, index);
    if (entry == NULL) {
        return 0;
    }
    NNS_G2dTickCellAnimation(entry, value);
    return 1;
}

// ResPlayerPool_seek(self, index, value) (0x020bc2a8, provisional name): the same with NNS_G2dSetCellAnimationCurrentFrame
s32 ResPlayerPool_seek(u8 *self, s32 index, s32 value) {
    NNSG2dCellAnimation *entry;

    entry = ResPlayerPool_getPlayer(self, index);
    if (entry == NULL) {
        return 0;
    }
    NNS_G2dSetCellAnimationCurrentFrame(entry, value);
    return 1;
}
