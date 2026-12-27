#include "global.h"
#include "types.h"
#include "sdk/fs/fs_rom.h"
#include "sdk/card/card.h"

// Command hook of the card ROM archive: 9 and 10 lock and unlock the card, 1 returns 4, 7 returns 9 for an unreadable
// offset and else 0x101 (use the default). Other commands return 0x102, which removes them from the hook.
s32 FsRom_Command(FSFile *file, s32 cmd) {
    switch (cmd) {
    case 9:
        CARD_LockRom((u16)fsRomState.lockId);
        return 0;
    case 10:
        CARD_UnlockRom((u16)fsRomState.lockId);
        return 0;
    case 7:
        if (FSi_IsUnreadableRomOffset(file->arc, file->command.a.value) != 0) {
            return 9;
        }
        return 0x101;
    case 1:
        return 4;
    default:
        return 0x102;
    }
}
