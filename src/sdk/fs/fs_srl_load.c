#pragma opt_propagation off
#pragma opt_common_subs off
#include "global.h"
#include "types.h"
#include "sdk/os/os_arena.h"
#include "sdk/os/os_terminate.h"
#include "sdk/fs/fs_rom.h"
#include "sdk/fs/ret_code_alt_api.h"

// func_02012264 (0x02012264): mounts the SRL image read through srlFile as the archive arc at base. Memory for its
// tables is taken from the main arena when the block borrowed earlier is too small. Returns 1 when it was mounted.
u32 func_02012264(FSArchive *arc, FSFile *srlFile, u32 base) {
    u32 needed;
    u32 memoryLo;
    u32 memoryHi;
    FSArchiveAccessFunc read;
    u32 result = 0;

    if (srlFile != NULL && FS_SeekFile(srlFile, 0, 0) != 0 && FS_ReadFile(srlFile, &data_02129440, 0x378) == 0x378 &&
        (data_02129440.flags & 1)) {
        read = (FSArchiveAccessFunc)FSi_ReadSRLCallback;
        FS_SetArchiveProc(arc, (void *)Obj_CodeForArgAlt, 2);
        if (FS_LoadArchive(arc, base, data_02129440.fatOffset, data_02129440.fatSize, data_02129440.fntOffset,
                           data_02129440.fntSize, read, NULL) != 0) {
            needed = func_0218ac04(&data_02129440);
            if (needed > data_021bfb08) {
                memoryLo = ((u32)OS_GetArenaLo(0) + 0x1f) & ~0x1f;
                memoryHi = (u32)OS_GetArenaHi(0) & ~0x1f;
                if (memoryLo + needed > memoryHi) {
                    OS_Terminate();
                } else {
                    OS_SetArenaLo(0, (void *)(memoryLo + needed));
                    data_021bfb08 = needed;
                    data_021bfb04 = memoryLo;
                }
            }
            func_0218b0e4(base, &data_02129440, data_021bfb04, data_021bfb08, (void *)FSi_SeekAndReadSRL, 0, srlFile);
            data_021bfb04 = 0;
            data_021bfb08 = 0;
            result = 1;
        }
    }
    return result;
}
#pragma opt_common_subs reset
#pragma opt_propagation reset
