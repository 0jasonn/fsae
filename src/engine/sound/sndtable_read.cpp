#include "engine/sound/sndarchive_api.h"
#include "engine/functions.h"
#include "global.h"
#include "sdk/fs/fs_file.h"

// SndTable_ReadBlock: reads up to size bytes of the file block of table entry index into payload, starting offset bytes
// into the block. Each read is capped by the state's limit word (size when that is zero) and by what is left of the
// block. Returns the bytes read, or -1 when the index is out of range or a seek fails.
extern "C" s32 SndTable_ReadBlock(s32 index, void *payload, s32 size, s32 offset);
s32 SndTable_ReadBlock(s32 index, void *payload, s32 size, s32 offset) {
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
