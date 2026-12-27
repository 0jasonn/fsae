#include "global.h"
#include "types.h"
#include "sdk/fs/fs_archive.h"
#include "sdk/mi/mi_memory.h"

// Clears an archive structure before it is registered.
void FS_InitArchive(FSArchive *arc) {
    MI_CpuFill8(arc, 0, 0x5c);
    arc->queue.tail = 0;
    arc->queue.head = 0;
}
