#include "global.h"
#include "types.h"
#include "sdk/fs/fs_rom.h"
#include "sdk/card/card.h"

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
