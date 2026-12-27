#include "global.h"
#include "types.h"
#include "sdk/fs/fs_archive.h"
#include "sdk/fs/fs_state.h"
#include "sdk/fs/fs_path.h"
#include "sdk/os/os_interrupts.h"
#include "sdk/os/os_terminate.h"
#include "sdk/std/std_string.h"

// The ROM reaches the list head through a second literal pool word (linker alias FSi_ArchiveListHead) and the name
// table as its own symbol. The local dst and the declaration order link, current, dst, result, irqState, slot are
// needed for the match.

// Appends the archive to the list under name (length characters): up to 3 are kept in place, up to 15 in a name slot.
// Returns 1, or 0 if a mounted archive already has the name.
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
