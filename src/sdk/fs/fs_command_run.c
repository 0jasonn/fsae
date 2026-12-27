#include "global.h"
#include "types.h"
#include "sdk/fs/fs_archive.h"
#include "sdk/fs/fs_file.h"
#include "sdk/fs/fs_command.h"
#include "sdk/os/os_interrupts.h"
#include "sdk/os/os_thread.h"
#include "sdk/card/card.h"

static inline BOOL FSi_IsCanceling(volatile const FSFile *file) {
    return (file->stat & FS_FILE_STAT_CANCELED) ? TRUE : FALSE;
}

// FSi_NextCommand (0x0200f3e8): drops the cancelled commands of the archive when asked to, then starts its first command
// and returns it when the caller has to run it (NULL when a blocked thread was woken instead). With no command left it
// reports the idle state and completes a pending suspend.
FSFile *FSi_NextCommand(FSArchive *arc, s32 wait) {
    FSFile *next;
    FSFile *file;
    FSFile *following;
    FSFile idleCommand;
    u32 irqState;
    u32 irqState2;
    s32 activate;

    next = NULL;
    irqState = OS_DisableInterrupts();
    if ((arc->flag & FS_ARCHIVE_FLAG_YIELD) != 0) {
        arc->flag &= ~FS_ARCHIVE_FLAG_YIELD;
        for (file = arc->list; file != NULL; file = following) {
            following = file->next;
            if (FSi_IsCanceling(file) && (((volatile FSFile *)file)->stat & FS_FILE_STAT_READY) == 0) {
                FSi_EndCommand(file, 3);
                if (following == NULL) {
                    following = arc->list;
                }
            }
        }
    }
    OS_RestoreInterrupts(irqState);
    irqState2 = OS_DisableInterrupts();
    if ((arc->flag & FS_ARCHIVE_FLAG_SUSPENDING) == 0 && (arc->flag & FS_ARCHIVE_FLAG_SUSPENDED) == 0 &&
        arc->list != NULL) {
        if (wait != 0 && (arc->flag & FS_ARCHIVE_FLAG_RUNNING) == 0) {
            activate = 1;
        } else {
            activate = 0;
        }
        if (activate != 0) {
            arc->flag |= FS_ARCHIVE_FLAG_RUNNING;
        }
        OS_RestoreInterrupts(irqState2);
        if (activate != 0) {
            FSi_InvokeArchiveCommand(arc->list, 9);
        }
        irqState2 = OS_DisableInterrupts();
        if (wait != 0 || activate != 0) {
            next = arc->list;
            next->stat |= FS_FILE_STAT_READY;
        }
        if (wait != 0) {
            if ((next->stat & FS_FILE_STAT_BLOCKING) != 0) {
                OS_WakeupThread(&next->queue);
                next = NULL;
            }
        }
        OS_RestoreInterrupts(irqState2);
    } else {
        if (wait != 0) {
            if ((arc->flag & FS_ARCHIVE_FLAG_RUNNING) != 0) {
                FS_InitFile(&idleCommand);
                idleCommand.arc = arc;
                arc->flag &= ~FS_ARCHIVE_FLAG_RUNNING;
                FSi_InvokeArchiveCommand(&idleCommand, 10);
            }
            if ((arc->flag & FS_ARCHIVE_FLAG_SUSPENDING) != 0) {
                arc->flag = (arc->flag & ~FS_ARCHIVE_FLAG_SUSPENDING) | FS_ARCHIVE_FLAG_SUSPENDED;
                OS_WakeupThread(&arc->queue);
            }
        }
        OS_RestoreInterrupts(irqState2);
    }
    return next;
}

// Runs the file's command and the queued ones after it until one stays in progress or the queue stops. A file with a
// blocked caller is woken to run its command itself.
void FSi_ExecuteAsyncCommand(FSFile *file) {
    FSArchive *arc;
    u32 irqState;

    arc = file->arc;
    if (file == NULL) {
        return;
    }
    do {
        irqState = OS_DisableInterrupts();
        file->stat |= FS_FILE_STAT_READY;
        if ((file->stat & FS_FILE_STAT_BLOCKING) != 0) {
            OS_WakeupThread(&file->queue);
            file = NULL;
        }
        OS_RestoreInterrupts(irqState);
        if (file == NULL) {
            return;
        }
        if (FSi_InvokeArchiveCommand(file, (file->stat >> FS_FILE_STAT_COMMAND_SHIFT) & 0xff) == 0x100) {
            return;
        }
        file = FSi_NextCommand(arc, 1);
    } while (file != NULL);
}

// Waits until the file's command is selected, runs it on the calling thread and then starts the next one.
void FSi_ExecuteSyncCommand(FSFile *file) {
    FSArchive *arc;
    FSFile *next;
    u32 irqState;
    u32 command;

    irqState = OS_DisableInterrupts();
    while ((file->stat & FS_FILE_STAT_READY) == 0 && (file->stat & FS_FILE_STAT_BUSY) != 0) {
        OS_SleepThread(&file->queue);
    }
    OS_RestoreInterrupts(irqState);
    if ((((volatile FSFile *)file)->stat & FS_FILE_STAT_READY) != 0) {
        command = (file->stat >> FS_FILE_STAT_COMMAND_SHIFT) & 0xff;
        arc = file->arc;
        FSi_EndCommand(file, FSi_InvokeArchiveCommand(file, command));
        next = FSi_NextCommand(arc, 1);
        if (next != NULL) {
            FSi_ExecuteAsyncCommand(next);
        }
    }
}
