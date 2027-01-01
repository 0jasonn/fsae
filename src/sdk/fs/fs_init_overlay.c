#include "global.h"
#include "types.h"
#include "sdk/fs/fs_api.h"
#include "sdk/fs/fs_path.h"
#include "sdk/os/os_boot.h"

// Key that the digests of the overlays are checked with
static const u8 sDefaultDigestKey[0x40] = {
    0x21, 0x06, 0xc0, 0xde, 0xba, 0x98, 0xce, 0x3f, 0xa6, 0x92, 0xe3, 0x9d, 0x46, 0xf2, 0xed, 0x01,
    0x76, 0xe3, 0xcc, 0x08, 0x56, 0x23, 0x63, 0xfa, 0xca, 0xd4, 0xec, 0xdf, 0x9a, 0x62, 0x78, 0x34,
    0x8f, 0x6d, 0x63, 0x3c, 0xfe, 0x22, 0xca, 0x92, 0x20, 0x88, 0x97, 0x23, 0xd2, 0xcf, 0xae, 0xc2,
    0x32, 0x67, 0x8d, 0xfe, 0xca, 0x83, 0x64, 0x98, 0xac, 0xfd, 0x3e, 0x37, 0x87, 0x46, 0x58, 0x24,
};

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
    state->digestKey = sDefaultDigestKey;
    state->digestKeyLength = sizeof(sDefaultDigestKey);
    state->romArchive = FS_FindArchive("rom", 3);
}
