// ROUND 21 (T4): MATCHED, needs linker alias `FSi_ArchiveListHead = 0x02128924;` (declared in sdk/fs/fs_state.h by me, with fsArchiveNameTable as its own array: archiveNames left FsState).
// Two things the ROM does: the list head is reached through a second literal-pool word (alias symbol), and the name table is its own symbol fsArchiveNameTable (r9). Local `dst`
// makes the slot pointer share the register of the slot index. Declaration order link, current, dst, result, irqState, slot.
#include "global.h"
#include "types.h"
#include "sdk/fs/fs_archive.h"
#include "sdk/fs/fs_state.h"
#include "sdk/fs/fs_path.h"
#include "sdk/os/os_interrupts.h"
#include "sdk/os/os_terminate.h"
#include "sdk/std/std_string.h"


s32 FS_RegisterArchiveName(FSArchive *arc, const char *name, u32 length) {
    FSArchive **link;
    FSArchive *current;
    char *dst;
    s32 result;
    u32 irqState;
    s32 slot;

    result = 0;
    irqState = OS_DisableInterrupts();
    if (FS_FindArchive(name, length) == NULL) {
        link = &FSi_ArchiveListHead;
        current = fsArchiveState.archiveList;
        if (current != NULL) {
            do {
                link = &current->next;
                current = current->next;
            } while (current != NULL);
        }
        *link = arc;
        if (length <= 3) {
            arc->name.longName = NULL;
            STD_CopyLString((char *)arc, name, length + 1);
        } else if (length <= 0xf) {
            for (slot = 0;; slot++) {
                if (slot >= 0x10) {
                    OS_Terminate();
                } else if (fsArchiveNameTable[slot][0] == 0) {
                    dst = fsArchiveNameTable[slot];
                    STD_CopyLString(dst, name, length + 1);
                    arc->name.longName = dst;
                    break;
                }
            }
        } else {
            OS_Terminate();
        }
        arc->flag |= FS_ARCHIVE_FLAG_NAMED;
        result = 1;
    }
    OS_RestoreInterrupts(irqState);
    return result;
}
