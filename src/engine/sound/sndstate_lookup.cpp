#include "engine/sound/sndarchive_api.h"
#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndstate_lookup_api.h"


// Each SndState_LookupAt<N> takes the entry index and reads the block at state+0x98. Its table is the block word at
// +N (zero means no table), entries are word offsets from +4, and the result is the block plus the entry offset
// or 0 when the index is out of range or the offset is zero.

// Provisional name. Look up an entry through the table at block offset 0x08.
u8 *SndState_LookupAt08(s32 index) {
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

// SndState_LookupAt0c: lookup through the block table at +0xc.
u8 *SndState_LookupAt0c(s32 index) {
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

// SndState_LookupAt10: lookup through the block table at +0x10.
u8 *SndState_LookupAt10(s32 index) {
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

// SndState_LookupAt14: lookup through the block table at +0x14.
u8 *SndState_LookupAt14(s32 index) {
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

// SndState_LookupAt18: lookup through the block table at +0x18.
u8 *SndState_LookupAt18(s32 index) {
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

// SndState_LookupAt1c: lookup through the block table at +0x1c.
extern "C" u8 *SndState_LookupAt1c(s32 index);
u8 *SndState_LookupAt1c(s32 index) {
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
