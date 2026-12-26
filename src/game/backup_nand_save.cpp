#include "engine/functions.h"
#include "game/rankingsave.h"
#include "engine/backup_media.h"
#include "global.h"
#include "sdk/fs/fs_file.h"
#include "sdk/fs/fs_open.h"
#include "sdk/fs/fs_path.h"

// NAND_SaveFile (0x02056b74): creates the file, writes the buffer to it asynchronously and waits for the write when
// the async state asks for it.
s32 NAND_SaveFile(const char *path, void *buffer, u32 size) {
    FSFile file;

    FS_InitFile(&file);
    FS_CreateFile(path, 3);
    if (FsFile_OpenPath(&file, path, 2) == 0) {
        return FS_GetArchiveResultCode(path);
    }
    FS_SetFileLength(&file, 0);
    FS_WriteFileAsync(&file, buffer, size);
    if (FS_IsBusy(&file)) {
        do {
            if (backupAsyncState == 1) {
                backupAsyncState = 3;
                FS_WaitAsync(&file);
                break;
            }
        } while (FS_IsBusy(&file));
    }
    if (backupAsyncState == 3) {
        backupAsyncState = 4;
    }
    FS_CloseFile(&file);
    SAVE_LOAD_STATE.loaded = 0;
    return 0;
}
