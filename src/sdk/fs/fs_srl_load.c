#pragma opt_propagation off
#pragma opt_common_subs off
#include "global.h"
#include "types.h"
#include "sdk/os/os_arena.h"
#include "sdk/os/os_terminate.h"
#include "sdk/fs/fs_rom.h"
#include "sdk/fs/ret_code_alt_api.h"

// FSi_MountSRLArchive (0x02012264): mounts the SRL image read through srlFile as the archive arc at base. Memory for its
// tables is taken from the main arena when the block borrowed earlier is too small. Returns 1 when it was mounted.
u32 FSi_MountSRLArchive(FSArchive *arc, FSFile *srlFile, u32 base) {
    u32 needed;
    u32 memoryLo;
    u32 memoryHi;
    FSArchiveAccessFunc read;
    u32 result = 0;

    if (srlFile != NULL && FS_SeekFile(srlFile, 0, 0) != 0 && FS_ReadFile(srlFile, &fsSrlHeader, 0x378) == 0x378 &&
        (fsSrlHeader.flags & 1)) {
        read = (FSArchiveAccessFunc)FSi_ReadSRLCallback;
        FS_SetArchiveProc(arc, (void *)FSi_SRLArchiveProc, 2);
        if (FS_LoadArchive(arc, base, fsSrlHeader.fatOffset, fsSrlHeader.fatSize, fsSrlHeader.fntOffset,
                           fsSrlHeader.fntSize, read, NULL) != 0) {
            needed = CARD_CalcRomHashBufferLength(&fsSrlHeader);
            if (needed > fsSrlWorkMemorySize) {
                memoryLo = ((u32)OS_GetArenaLo(0) + 0x1f) & ~0x1f;
                memoryHi = (u32)OS_GetArenaHi(0) & ~0x1f;
                if (memoryLo + needed > memoryHi) {
                    OS_Terminate();
                } else {
                    OS_SetArenaLo(0, (void *)(memoryLo + needed));
                    fsSrlWorkMemorySize = needed;
                    fsSrlWorkMemory = memoryLo;
                }
            }
            CARD_InitRomHashContext(base, &fsSrlHeader, fsSrlWorkMemory, fsSrlWorkMemorySize, (void *)FSi_SeekAndReadSRL, 0, srlFile);
            fsSrlWorkMemory = 0;
            fsSrlWorkMemorySize = 0;
            result = 1;
        }
    }
    return result;
}
#pragma opt_common_subs reset
#pragma opt_propagation reset
