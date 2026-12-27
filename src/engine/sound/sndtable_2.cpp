#include "engine/sound/sndarchive_api.h"
#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndrecord.h"

extern "C" {
void *NNS_FndCreateFrmHeapEx(void *base, u32 size, s32 flags);
void NNS_FndDestroyFrmHeap(void *heap);
}

// NNS_SndArcGetFileAddress: the address of file index of the archive (0 when it is not loaded or index is out of range).
extern "C" u32 NNS_SndArcGetFileAddress(s32 index);
u32 NNS_SndArcGetFileAddress(s32 index) {
    SndArchiveBlock *fat = sndArcState.current->block;

    if ((u32)index >= fat->count) {
        return 0;
    }
    return (u32)fat->entries[index].data;
}

// NNS_SndArcSetFileAddress: sets the address of file index of the archive (no range check).
extern "C" void NNS_SndArcSetFileAddress(s32 index, u32 value);
void NNS_SndArcSetFileAddress(s32 index, u32 value) {
    sndArcState.current->block->entries[index].data = (void *)value;
}
