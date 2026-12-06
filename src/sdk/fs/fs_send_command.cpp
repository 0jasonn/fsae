// FSi_SendCommand (renamed from FSi_SendCommand in the ROM's symbol list): queues a command on the file's archive and runs
// it (synchronously when blocking). Returns 1 when the command was accepted (blocking: when it succeeded).
#include "global.h"
#include "types.h"
#include "sdk/fs/fs_archive.h"
#include "sdk/fs/fs_file.h"
#include "sdk/fs/fs_command.h"
#include "sdk/os/os_interrupts.h"
#include "sdk/os/os_terminate.h"

s32 FSi_SendCommand(FSFile *file, u32 command, s32 blocking) {
    FSArchive *arc;
    FSFile *started;
    u32 irqState;
    s32 execute = 0;
    s32 result = 0;
    BOOL busy = (file->stat & FS_FILE_STAT_BUSY) != 0;

    arc = file->arc;
    if (busy) {
        OS_Terminate();
    }
    if (arc == NULL) {
        file->error = 6;
        return 0;
    }
    file->error = 2;
    file->stat = (file->stat & ~0xff00) | (command << FS_FILE_STAT_COMMAND_SHIFT) | FS_FILE_STAT_BUSY;
    file->next = NULL;
    if (blocking != 0) {
        file->stat |= FS_FILE_STAT_BLOCKING;
    }
    irqState = OS_DisableInterrupts();
    if ((arc->flag & FS_ARCHIVE_FLAG_UNMOUNTING) != 0) {
        FSi_EndCommand(file, 3);
    } else {
        FSFile *prev = (FSFile *)&arc->list;
        FSFile *cur = arc->list;
        while (cur != NULL) {
            prev = cur;
            cur = cur->next;
        }
        prev->next = file;
    }
    execute = 0;
    if (arc->list == file && (arc->flag & FS_ARCHIVE_FLAG_RUNNING) == 0) {
        execute = 1;
    }
    OS_RestoreInterrupts(irqState);
    if (file->error != 3) {
        started = FSi_NextCommand(arc, execute);
        if (blocking != 0) {
            FSi_ExecuteSyncCommand(file);
            result = file->error == 0 ? 1 : 0;
        } else {
            if (started != NULL) {
                FSi_ExecuteAsyncCommand(started);
            }
            result = 1;
        }
    }
    return result;
}
