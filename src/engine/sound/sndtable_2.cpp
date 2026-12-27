#include "engine/sound/sndarchive_api.h"
#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndrecord.h"

extern "C" {
void *SndHeap_InitLinear(void *base, u32 size, s32 flags);
void Menu_ForwardC28b0(void *heap);
}

// SndTable_GetWord14: the address of file index of the archive (0 when it is not loaded or index is out of range).
extern "C" u32 SndTable_GetWord14(s32 index);
u32 SndTable_GetWord14(s32 index) {
    SndArchiveBlock *fat = sndArcState.current->block;

    if ((u32)index >= fat->count) {
        return 0;
    }
    return (u32)fat->entries[index].data;
}

// SndTable_SetWord14: sets the address of file index of the archive (no range check).
extern "C" void SndTable_SetWord14(s32 index, u32 value);
void SndTable_SetWord14(s32 index, u32 value) {
    sndArcState.current->block->entries[index].data = (void *)value;
}
