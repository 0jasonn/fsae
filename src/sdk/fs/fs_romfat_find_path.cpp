#include "global.h"
#include "types.h"
#include "sdk/mi/mi_memory.h"
#include "sdk/fs/fs_rom.h"

s32 FSi_ROMFAT_FindPath(FSArchive *arc, u32 baseId, const char *path, u32 *resultId, s32 wantDirectory) {
    s32 result;
    FSFile file;
    FsPathResolved resolved;

    FS_InitFile(&file);
    file.command.b.half.lo = baseId;
    file.arc = arc;
    file.command.a.arc = arc;
    file.command.path = path;
    file.command.b.half.hi = 0;
    file.command.wantDirectory = wantDirectory;
    file.command.c.word = 0;
    file.command.result = (FSDirPos *)&resolved;
    result = FSi_TranslateCommand(&file, 4, 1);
    if (result != 0) {
        return result;
    }
    if (wantDirectory != 0) {
        *resultId = resolved.id.half.lo;
    } else {
        *resultId = resolved.id.word;
    }
    return result;
}
