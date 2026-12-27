#include "global.h"
#include "types.h"
#include "sdk/fs/fs_archive.h"

// Returns the base address of the archive image.
u32 FS_GetArchiveBase(FSArchive *arc) {
    return arc->context->base;
}

// Returns base address plus offset.
u32 FS_GetArchiveOffset(FSArchive *arc, u32 offset) {
    return arc->context->base + offset;
}

// Returns 1 if the file tables of the archive have been loaded into memory.
s32 FS_IsArchiveTableLoaded(FSArchive *arc) {
    return (arc->flag & 4) != 0;
}
