#include "global.h"
#include "types.h"
#include "sdk/fs/fs_api.h"
#include "sdk/fs/fs_path.h"
#include "sdk/os/os_boot.h"

void FSi_InitOverlay(void) {
    FsOverlayState *state;

    if (OS_GetBootType() == 2) {
        data_0212941c.unk_08 = -1;
        data_0212941c.unk_0c = 0;
        data_0212941c.unk_10 = -1;
        data_0212941c.unk_14 = 0;
    } else {
        data_0212941c.unk_08 = 0;
        data_0212941c.unk_0c = 0;
        data_0212941c.unk_10 = 0;
        data_0212941c.unk_14 = 0;
    }
    state = &data_0212941c;
    state->table = data_020c8f7c;
    state->tableSize = 0x40;
    state->romArchive = FS_FindArchive(data_020dfb54, 3);
}
