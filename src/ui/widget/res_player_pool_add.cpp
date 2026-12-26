#include "types.h"
#include "engine/res_chunk_b_api.h"
#include "engine/res_player_api.h"
#include "ui/widget/res_player_pool.h"

// ResPlayerPool_add(owner, w) (0x020bc200, provisional name): starts entry w of the pool in the next free player slot and
// returns the slot index, or -1 when the pool is full or the entry does not exist
s32 ResPlayerPool_add(void *owner, u16 w) {
    ResPlayerPool *pool = (ResPlayerPool *)owner;
    s32 result = -1;
    if (pool->count + 1 < 0x80) {
        ResPlayerSlot *slot = &pool->slots[pool->count];
        u8 *entry = NNS_G2dGetAnimSequenceByIdx(pool->entryTable, w);
        if (entry != NULL) {
            ResPlayer_Start((u8 *)slot, entry, pool->cursorTable);
            result = pool->count;
            pool->count = result + 1;
        }
    }
    return result;
}
