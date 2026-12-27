#include "engine/sound/sndarchive_api.h"
#include "global.h"
#include "sdk/mi/mi_memory.h"
#include "engine/functions.h"
#include "engine/sound/sndstate_lookup_api.h"
#include "sdk/fs/fs_file.h"
#include "engine/sound/sndrecord.h"

// The sound archive of the sound library (NNS_SndArc): setting up an archive that is in memory, the current archive, the
// lookups of its records and the size, address and reading of its files.

// Address of a block of the archive in memory (NULL for offset 0)
static inline void *SndArchive_Resolve(void *base, u32 offset) {
    if (offset == 0) {
        return NULL;
    }
    return (u8 *)base + offset;
}

// NNS_SndArcInitOnMemory (0x020c050c, the NITRO-System library function): sets up archive for a complete sound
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

// Makes archive the current sound archive and returns the previous one.
extern "C" SndArchive *NNS_SndArcSetCurrent(SndArchive *archive) {
    SndArchive *previous = sndArcState.current;
    sndArcState.current = archive;
    return previous;
}

// NNS_SndArcGetCurrent: returns the current sound archive.
SndArchive *NNS_SndArcGetCurrent(void) {
    return sndArcState.current;
}

// NNS_SndArcGet<Kind>Info: the info record of entry index of one kind. The info block of the archive has one table for
// each kind (0 means no table): a count, then the offset of each record from the start of the block. The result is 0
// when the index is out of range or the offset is zero.

// NNS_SndArcGetSeqInfo (0x020c05ec): the record of a sequence (table at +0x08).
u8 *NNS_SndArcGetSeqInfo(s32 index) {
    SndArchive *archive;
    u8 *block;
    u8 *table;
    u32 offset;

    archive = sndArcState.current;
    block = (u8 *)archive->info;
    offset = ((SndArchiveInfo *)block)->seqOffset;
    if (offset == 0) {
        table = NULL;
    } else {
        table = block + offset;
    }
    if (table == NULL) {
        return NULL;
    }
    if (index < 0) {
        return NULL;
    }
    if ((u32)index >= ((SndArchiveOffsetTable *)table)->count) {
        return NULL;
    }
    offset = ((SndArchiveOffsetTable *)table)->offsets[index];
    block = (u8 *)archive->info;
    if (offset == 0) {
        block = NULL;
    } else {
        block = block + offset;
    }
    return block;
}

// NNS_SndArcGetSeqArcInfo (0x020c0650): the record of a sequence archive (table at +0x0c).
u8 *NNS_SndArcGetSeqArcInfo(s32 index) {
    SndArchive *archive;
    u8 *table;
    u8 *block;
    u32 offset;

    archive = sndArcState.current;
    table = (u8 *)archive->info;
    offset = ((SndArchiveInfo *)table)->seqArcOffset;
    if (offset == 0) {
        table = 0;
    } else {
        table = table + offset;
    }
    if (table == 0) {
        return 0;
    }
    if (index < 0) {
        return 0;
    }
    if ((u32)index >= ((SndArchiveOffsetTable *)table)->count) {
        return 0;
    }
    offset = ((SndArchiveOffsetTable *)table)->offsets[index];
    block = (u8 *)archive->info;
    if (offset == 0) {
        block = 0;
    } else {
        block = block + offset;
    }
    return block;
}

// NNS_SndArcGetBankInfo (0x020c06b4): the record of a bank (table at +0x10).
u8 *NNS_SndArcGetBankInfo(s32 index) {
    SndArchive *archive;
    u8 *table;
    u8 *block;
    u32 offset;

    archive = sndArcState.current;
    table = (u8 *)archive->info;
    offset = ((SndArchiveInfo *)table)->bankOffset;
    if (offset == 0) {
        table = 0;
    } else {
        table = table + offset;
    }
    if (table == 0) {
        return 0;
    }
    if (index < 0) {
        return 0;
    }
    if ((u32)index >= ((SndArchiveOffsetTable *)table)->count) {
        return 0;
    }
    offset = ((SndArchiveOffsetTable *)table)->offsets[index];
    block = (u8 *)archive->info;
    if (offset == 0) {
        block = 0;
    } else {
        block = block + offset;
    }
    return block;
}

// NNS_SndArcGetWaveArcInfo (0x020c0718): the record of a wave archive (table at +0x14).
u8 *NNS_SndArcGetWaveArcInfo(s32 index) {
    SndArchive *archive;
    u8 *table;
    u8 *block;
    u32 offset;

    archive = sndArcState.current;
    table = (u8 *)archive->info;
    offset = ((SndArchiveInfo *)table)->waveArcOffset;
    if (offset == 0) {
        table = 0;
    } else {
        table = table + offset;
    }
    if (table == 0) {
        return 0;
    }
    if (index < 0) {
        return 0;
    }
    if ((u32)index >= ((SndArchiveOffsetTable *)table)->count) {
        return 0;
    }
    offset = ((SndArchiveOffsetTable *)table)->offsets[index];
    block = (u8 *)archive->info;
    if (offset == 0) {
        block = 0;
    } else {
        block = block + offset;
    }
    return block;
}

// NNS_SndArcGetPlayerInfo (0x020c077c): the record of a player (table at +0x18).
u8 *NNS_SndArcGetPlayerInfo(s32 index) {
    SndArchive *archive;
    u8 *table;
    u8 *block;
    u32 offset;

    archive = sndArcState.current;
    table = (u8 *)archive->info;
    offset = ((SndArchiveInfo *)table)->playerOffset;
    if (offset == 0) {
        table = 0;
    } else {
        table = table + offset;
    }
    if (table == 0) {
        return 0;
    }
    if (index < 0) {
        return 0;
    }
    if ((u32)index >= ((SndArchiveOffsetTable *)table)->count) {
        return 0;
    }
    offset = ((SndArchiveOffsetTable *)table)->offsets[index];
    block = (u8 *)archive->info;
    if (offset == 0) {
        block = 0;
    } else {
        block = block + offset;
    }
    return block;
}

// NNS_SndArcGetGroupInfo (0x020c07e0): the record of a group (table at +0x1c).
extern "C" u8 *NNS_SndArcGetGroupInfo(s32 index);
u8 *NNS_SndArcGetGroupInfo(s32 index) {
    SndArchive *archive;
    u8 *table;
    u8 *block;
    u32 offset;

    archive = sndArcState.current;
    table = (u8 *)archive->info;
    offset = ((SndArchiveInfo *)table)->groupOffset;
    if (offset == 0) {
        table = 0;
    } else {
        table = table + offset;
    }
    if (table == 0) {
        return 0;
    }
    if (index < 0) {
        return 0;
    }
    if ((u32)index >= ((SndArchiveOffsetTable *)table)->count) {
        return 0;
    }
    offset = ((SndArchiveOffsetTable *)table)->offsets[index];
    block = (u8 *)archive->info;
    if (offset == 0) {
        block = 0;
    } else {
        block = block + offset;
    }
    return block;
}

extern "C" u32 NNS_SndArcGetFileAddress(s32 index);
extern "C" s32 NNSi_SndSeqArcGetSeqCount(void *list);

// NNS_SndArcGetSeqCount (0x020c0844): the number of sequences of the archive.
extern "C" u32 NNS_SndArcGetSeqCount(void);
u32 NNS_SndArcGetSeqCount(void) {
    u8 *block;
    u8 *word;
    u32 offset;

    block = (u8 *)sndArcState.current->info;
    offset = ((SndArchiveInfo *)block)->seqOffset;
    if (offset == 0) {
        word = 0;
    } else {
        word = block + offset;
    }
    if (word == 0) {
        return 0;
    }
    return *(u32 *)word;
}

// NNS_SndArcGetSeqArcSeqCount (0x020c0874): the number of sequences in sequence archive index, or 0 when there is no
// such archive or it is not loaded.
extern "C" s32 NNS_SndArcGetSeqArcSeqCount(s32 index);
s32 NNS_SndArcGetSeqArcSeqCount(s32 index) {
    void *obj;
    u32 value;

    obj = NNS_SndArcGetSeqArcInfo(index);
    if (obj == 0) {
        return 0;
    }
    value = NNS_SndArcGetFileAddress(*(s32 *)obj);
    if (value == 0) {
        return 0;
    }
    return NNSi_SndSeqArcGetSeqCount((void *)value);
}

// NNS_SndArcGetFileSize: the size of file index of the archive (0 when index is out of range).
extern "C" u32 NNS_SndArcGetFileSize(u32 index);
u32 NNS_SndArcGetFileSize(u32 index) {
    SndArchiveBlock *fat = sndArcState.current->block;

    if (index >= fat->count) {
        return 0;
    }
    return fat->entries[index].size;
}

// NNS_SndArcReadFile (0x020c08cc): reads up to size bytes of file index of the archive into payload, starting offset
// bytes into the file. Each read is at most the load block size of the archive (size when that is zero). Returns the
// bytes read, or -1 when the index is out of range or a seek fails.
extern "C" s32 NNS_SndArcReadFile(s32 index, void *payload, s32 size, s32 offset);
s32 NNS_SndArcReadFile(s32 index, void *payload, s32 size, s32 offset) {
    SndArchive *archive;
    SndArchiveBlock *fat;
    SndArchiveEntry *entry;
    s32 total;
    s32 limit;
    s32 chunk;
    s32 read;
    u8 *dst;

    archive = sndArcState.current;
    fat = archive->block;
    if ((u32)index >= fat->count) {
        return -1;
    }
    entry = &fat->entries[index];
    limit = archive->loadBlockSize;
    if (limit == 0) {
        limit = size;
    }
    dst = (u8 *)payload;
    total = 0;
    while (total < size) {
        chunk = size - total;
        if (chunk > limit) {
            chunk = limit;
        }
        if ((u32)chunk > (u32)(entry->size - offset)) {
            chunk = entry->size - offset;
        }
        if (chunk == 0) {
            break;
        }
        if (FS_SeekFile(&archive->file, entry->offset + offset, 0) == 0) {
            return -1;
        }
        read = FS_ReadFile(&archive->file, dst, chunk);
        if (read < 0) {
            return read;
        }
        total += read;
        offset += read;
        dst += read;
    }
    return total;
}

extern "C" {
void *NNS_FndCreateFrmHeapEx(void *base, u32 size, s32 flags);
void NNS_FndDestroyFrmHeap(void *heap);
}

// NNS_SndArcGetFileAddress: the address of file index of the archive (0 when it is not loaded or index is out of range).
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
