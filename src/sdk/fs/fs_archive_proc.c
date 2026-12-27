#include "global.h"
#include "types.h"
#include "sdk/fs/fs_archive.h"

// Sets the archive's command hook and the mask of commands it handles; a NULL hook or an empty mask clears both.
void FS_SetArchiveProc(FSArchive *arc, void *proc, u32 flags) {
    if (flags == 0) {
        proc = NULL;
    } else if (proc == NULL) {
        flags = 0;
    }
    arc->ownContext.proc = (s32 (*)(struct FSFile *, u32))proc;
    arc->ownContext.procFlags = flags;
}
