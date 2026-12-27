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
    archive->info = (SndArchiveInfo *)SndArchive_Resolve(image, archive->infoOffset);
    archive->block = (SndArchiveBlock *)SndArchive_Resolve(image, archive->fatOffset);
    archive->symbol = SndArchive_Resolve(image, archive->symbolOffset);
    archive->loadBlockSize = 0;
    for (i = 0; i < archive->block->count; i++) {
        SndArchiveEntry *entry = &archive->block->entries[i];
        void **data = &entry->data;
        // the offset is read back from the data word (2 words behind the start of the entry)
        *data = SndArchive_Resolve(image, ((SndArchiveEntry *)(data - 2))->offset);
    }
    archive->fileOpen = 0;
    sndArcState.current = archive;
}

extern "C" SndArchive *NNS_SndArcSetCurrent(SndArchive *archive) {
    SndArchive *previous = sndArcState.current;
    sndArcState.current = archive;
    return previous;
}
