#include "types.h"
#include "knife/message/text_tokenizer.h"
#include "ui/widget/res_player_pool.h"

// ResPlayerPool_init (0x020bbf54, provisional name): clears the pool and returns it
#pragma opt_propagation off
void *ResPlayerPool_init(void *self) {
    ResPlayerPool *pool = (ResPlayerPool *)self;
    u8 zero = 0;
    pool->menu = zero;
    pool->cellFile = zero;
    pool->animFile = zero;
    pool->cellBank = (NNSG2dCellDataBank *)zero;
    pool->animBank = (KnbaBankHeader *)zero;
    pool->count = zero;
    Mem_Set(pool->slots, zero, sizeof(pool->slots));
    u32 n = 7;
    u8 *p = &pool->oamRing[0][0];
    do {
        p[0] = zero;
        p[1] = zero;
        p[2] = zero;
        p[3] = zero;
        p += 4;
    } while (--n != 0);
    Mem_Set(pool->oam, 0, sizeof(pool->oam));
    return pool;
}
#pragma opt_propagation reset
