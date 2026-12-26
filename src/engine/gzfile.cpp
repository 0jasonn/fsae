#include "types.h"
#include "engine/sound/m4a.h"
#include "sdk/fs/fs_file.h"
#include "sdk/fs/fs_api.h"
#include "engine/functions.h"
#include "global.h"
#include "engine/gz_memory.h"

// Module gzfile: GzFile_open, GzFile_close, GzFile_getLength, GzFile_read.

extern "C" {
extern u32 gzFileSystemReady; // set once the file system is initialised
}

// GzFile_open (0x0208dfc8): initialises the file system once, then opens the file at path; 1 when found.
s32 GzFile_open(void *file, const char *path) {
    s32 packetSize;

    if (gzFileSystemReady == 0) {
        gzFileSystemReady = 1;
        FS_Init(0xffffffff);
        packetSize = WBT_SetPacketSize(0, 0);
        WBT_SetPacketSize(GlobalAlloc(packetSize), packetSize);
    }
    FS_InitFile((FSFile *)file);
    return FS_FindDir((FSFile *)file, path) != FALSE;
}

// GzFile_close (0x0208e038)
void GzFile_close(void *file) {
    FS_CloseFile((FSFile *)file);
}

// GzFile_getLength (0x0208e044)
u32 GzFile_getLength(void *file) {
    return FS_GetFileLength((FSFile *)file);
}

// GzFile_read (0x0208e050)
u32 GzFile_read(void *file, void *dst, u32 size) {
    return FS_ReadFile((FSFile *)file, dst, size);
}
