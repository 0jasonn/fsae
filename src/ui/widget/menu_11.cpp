#include "engine/functions.h"
#include "engine/sound/sndarchive_api.h"
#include "global.h"
#include "ui/widget/menu.h"
#include "engine/sound/sndsys_api.h"

// Clears two words.
void Menu_ClearPair(u32 *pair) {
    pair[0] = 0;
    pair[1] = 0;
}

// Empty hook (no work).
void Menu_NoOp2(void) {
}

// Functions in this file (provisional names, role not confirmed):
//   Menu_InitPool (Menu_InitPool)

extern "C" {
s32 NNS_SndArcGetSeqArcSeqCount(s32 value);
s32 NNS_SndArcGetSeqCount(void);
void NNS_SndInit(void *obj);
void NNS_SndHandleInit(void *obj);
void NNS_SndMain(void);
}

// Menu_InitPool (0x020bec80): sets up the pool object: the entries (id -1), the extra object at +0x234, the counts
// and the ready flag.
void Menu_InitPool(MenuPool *pool, s32 value) {
    u32 i;

    NNS_SndInit(pool);
    NNS_SndArcInitOnMemory((SndArchive *)&pool->archive, (void *)value);
    NNS_SndArcPlayerSetup(0);
    for (i = 0; i < 16; i++) {
        NNS_SndHandleInit(&pool->entries[i]);
        pool->entries[i].id = -1;
        pool->entries[i].unk_08 = 0;
        pool->entries[i].unk_0c = 0;
    }
    NNS_SndHandleInit(&pool->unk_234);
    *(s32 *)((u8 *)pool + 0x238) = -1;
    *(s32 *)((u8 *)pool + 0x23c) = 0;
    pool->current = 0;
    pool->count = NNS_SndArcGetSeqArcSeqCount(0);
    pool->unk_0c = NNS_SndArcGetSeqCount();
    pool->ready = 1;
}
