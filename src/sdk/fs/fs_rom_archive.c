#include "sdk/std/std_string.h"
#include "sdk/fs/fs_rom.h"
#include "sdk/card/card.h"
#include "sdk/os/os_boot.h"
#include "sdk/os/os_lock.h"
#include "sdk/fs/fs_path.h"
#include "sdk/fs/fs_archive.h"
#include "sdk/init/init_halt.h"

// The "rom" archive: the callbacks that read the card ROM, and its set-up.

// The comparison result is not used: no offset is ever reported as unreadable.
s32 FSi_IsUnreadableRomOffset(FSArchive *arc, u32 offset) {
    STD_CompareString(FS_GetArchiveName(arc), "rom");
    return 0;
}

// Archive callback for the card ROM: starts the read and reports completion through FSi_OnRomReadDone.

// Card read completion: ends the archive's asynchronous command, with result 5 if the card was pulled out.
void FSi_OnRomReadDone(FSArchive *arc) {
    FS_NotifyArchiveAsyncEnd(arc, CARD_GetPulledOutFlag() ? 5 : 0);
}

// Read function of the card ROM archive: starts an asynchronous card read and returns 0x100 (in progress).
s32 FSi_ReadRomCallback(FSArchive *arc, void *dst, u32 src, u32 length) {
    CARDi_ReadRom(fsRomState.dmaNo, src, dst, length, FSi_OnRomReadDone, arc, 1);
    return 0x100;
}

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

// Returns 4 when arg is 1, otherwise 0x102 (the second argument is in r1).
u32 FSi_EmptyArchiveProc(u32 unused, u32 arg) {
    if (arg == 1) {
        return 4;
    }
    return 0x102;
}

// Returns 4.
u32 FSi_EmptyReadCallback(void) {
    return 4;
}

// Returns 4.
u32 FSi_EmptyWriteCallback(void) {
    return 4;
}

// Registers the "rom" archive and mounts the card ROM file system on boot type 1, otherwise lets FSi_OverrideRomArchive
// do it. Mounts an empty archive if neither did, and makes "rom:" the current directory.
void FSi_InitRomArchive(u32 dmaNo) {
    FsCardHeaderTables *headerFat;
    FsCardHeaderTables *headerFnt;
    s32 mounted;

    CARD_Init();
    fsRomState.dmaNo = dmaNo;
    fsRomState.lockId = OS_GetLockID();
    FS_InitArchive(&fsRomArchive);
    FS_RegisterArchiveName(&fsRomArchive, "rom", 3);
    if (OS_GetBootType() == 1) {
        headerFnt = (FsCardHeaderTables *)CARD_GetOwnRomHeader();
        headerFat = (FsCardHeaderTables *)CARD_GetOwnRomHeader();
        FS_SetArchiveProc(&fsRomArchive, (void *)FsRom_Command, 0x682);
        if (headerFnt->fntOffset != 0xffffffff && headerFnt->fntOffset != 0 && headerFat->fatOffset != 0xffffffff &&
            headerFat->fatOffset != 0) {
            FS_LoadArchive(&fsRomArchive, 0, headerFat->fatOffset, headerFat->fatSize, headerFnt->fntOffset,
                           headerFnt->fntSize, FSi_ReadRomCallback, NULL);
        }
    } else {
        FSi_OverrideRomArchive(&fsRomArchive);
    }
    mounted = (fsRomArchive.flag & 2) != 0;
    if (!mounted) {
        FS_SetArchiveProc(&fsRomArchive, (void *)FSi_EmptyArchiveProc, 0xffffffff);
        FS_LoadArchive(&fsRomArchive, 0, 0, 0, 0, 0, (FSArchiveAccessFunc)FSi_EmptyReadCallback, (FSArchiveAccessFunc)FSi_EmptyWriteCallback);
    }
    FS_SetCurrentDirectory("rom:");
}
