#include "global.h"
#include "types.h"
#include "sdk/fs/fs_archive.h"
#include "sdk/fs/fs_state.h"
#include "sdk/fs/fs_path.h"
#include "sdk/os/os_interrupts.h"
#include "sdk/os/os_terminate.h"
#include "sdk/std/std_string.h"

// The ROM has a second literal pool word for the list head, so it is reached through the linker alias
// FSi_ArchiveListHead.

// Takes the archive out of the name list, frees its name slot and drops it as the current archive. Terminates the
// system for the first archive of the list.
void FS_ReleaseArchiveName(FSArchive *arc) {
    FSArchive **link;
    FSArchive *current;
    u32 irqState;

    if (arc == fsArchiveState.archiveList) {
        OS_Terminate();
    }
    if (arc->name.longName == NULL) {
        return;
    }
    irqState = OS_DisableInterrupts();
    current = fsArchiveState.archiveList;
    link = &FSi_ArchiveListHead;
    if (current != NULL) {
        do {
            if (current == arc) {
                *link = current->next;
                break;
            }
            link = &current->next;
            current = current->next;
        } while (current != NULL);
    }
    if (arc->name.ptr[3] != 0) {
        *(char *)arc->name.longName = 0;
    }
    arc->name.longName = NULL;
    arc->next = NULL;
    arc->flag &= ~1;
    if (fsArchiveState.currentArchive == arc) {
        fsArchiveState.currentArchive = NULL;
    }
    OS_RestoreInterrupts(irqState);
}
