#include "global.h"
#include "types.h"
#include "sdk/fs/fs_api.h"
#include "sdk/fs/fs_open.h"
#include "sdk/fs/fs_archive.h"
#include "sdk/mi/mi_memory.h"
#include "sdk/std/std_string.h"

// Writes path in full ("archive:/...") into buffer; returns FALSE if it names no archive.
s32 FSi_GetFullPath(char *buffer, const char *path) {
    FSArchive *arc;
    const char *archiveName;
    int nameLength;

    arc = FSi_ResolvePath(path, NULL, (u8 *)buffer);
    if (arc != NULL) {
        archiveName = FS_GetArchiveName(arc);
        nameLength = STD_GetStringLength(archiveName);
        MI_CpuMove(buffer, &buffer[nameLength + 2], STD_GetStringLength(buffer) + 1);
        MI_CpuMove(archiveName, buffer, nameLength);
        buffer[nameLength] = ':';
        buffer[nameLength + 1] = '/';
    }
    return arc != NULL;
}
