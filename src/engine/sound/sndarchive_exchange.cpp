#include "engine/sound/sndarchive_api.h"
#include "global.h"
#include "sdk/mi/mi_memory.h"

// Address of a block of the archive in memory (NULL for offset 0)
static inline void *SndArchive_Resolve(void *base, u32 offset) {
    if (offset == 0) {
        return NULL;
    }
    return (u8 *)base + offset;
}

// NNS_SndArcInitOnMemory (0x020c050c, NNS_SndArcInitOnMemory of the NITRO-System library): sets up archive for a complete sound
// archive that is already in memory and makes it the current one
void NNS_SndArcInitOnMemory(SndArchive *archive, void *image) {
    u32 i;

    MIi_CpuCopy32(image, archive, 0x30);
    archive->data18 = SndArchive_Resolve(image, archive->offset18);
    archive->block = (SndArchiveBlock *)SndArchive_Resolve(image, archive->offset20);
    archive->data10 = SndArchive_Resolve(image, archive->offset10);
    archive->loadBlockList = 0;
    for (i = 0; i < archive->block->count; i++) {
        SndArchiveEntry *entry = &archive->block->entries[i];
        void **data = &entry->data;
        // the offset is read back from the data word (2 words behind the start of the entry)
        *data = SndArchive_Resolve(image, ((SndArchiveEntry *)(data - 2))->offset);
    }
    archive->fileOpen = 0;
    sndArcState.current = (u8 *)archive;
}

extern "C" u8 *NNS_SndArcSetCurrent(u8 *archive) {
    u8 *previous = sndArcState.current;
    sndArcState.current = archive;
    return previous;
}
