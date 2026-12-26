// ROUND 21 (T4): MATCHES (0 differ, size ok) but needs a linker alias: the ROM has two literal-pool words for 0x02128924 (the first is the
// FsState base, used for the head load, the unlink test and currentArchive; the second is the address of the list head, used for `link`). mwcc only keeps
// them apart when the head is reached through a second symbol. Reviewer: add `FSi_ArchiveListHead = 0x02128924;` to config/eur/arm9/linker_symbols.lcf
// (the declaration of FSi_ArchiveListHead is already in sdk/fs/fs_state.h, which I edited).
// Also: FS_ReleaseArchiveName is declared as void(void *) in engine/functions.h (used by narc_mount.cpp / fs_dirfile.cpp); move/retype to FSArchive * in sdk/fs/fs_archive.h
// (probable original name FS_ReleaseArchiveName).
#include "global.h"
#include "types.h"
#include "sdk/fs/fs_archive.h"
#include "sdk/fs/fs_state.h"
#include "sdk/fs/fs_path.h"
#include "sdk/os/os_interrupts.h"
#include "sdk/os/os_terminate.h"
#include "sdk/std/std_string.h"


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
