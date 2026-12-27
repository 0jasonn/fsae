#include "global.h"
#include "types.h"
#include "sdk/fs/fs_api.h"
#include "sdk/fs/fs_path.h"
#include "sdk/os/os_boot.h"

// Sets up the overlay state: table offsets (-1 on boot type 2, else 0), digest key and the ROM archive.
void FSi_InitOverlay(void) {
    FsOverlayState *state;

    if (OS_GetBootType() == 2) {
        fsOverlayState.ovt9Offset = -1;
        fsOverlayState.ovt9Size = 0;
        fsOverlayState.ovt7Offset = -1;
        fsOverlayState.ovt7Size = 0;
    } else {
        fsOverlayState.ovt9Offset = 0;
        fsOverlayState.ovt9Size = 0;
        fsOverlayState.ovt7Offset = 0;
        fsOverlayState.ovt7Size = 0;
    }
    state = &fsOverlayState;
    state->digestKey = fsDefaultDigestKey;
    state->digestKeyLength = 0x40;
    state->romArchive = FS_FindArchive(fsStrOverlayRomName, 3);
}
