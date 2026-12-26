// Matching note: The title id is an extern symbol (an absolute linker symbol, like fsSrlWorkMemory), not a cast address: with the literal address mwcc put the pool pointer in r1 and the pair in r0:r1.
#include "types.h"
#include "sdk/os/os_init.h"
#include "sdk/os/pair_block.h"
#include "sdk/os/pair_setup_api.h"
#include "sdk/os/pair_restore_api.h"
#include "sdk/os/pair_get_api.h"

void OSi_InitPrevTitleId(void) {
    u8 buffer[0x300];
    s32 gameCodeFirst;
    u64 titleId;

    OS_InitDeliverArgInfo(buffer, 0);
    if (OS_DecodeDeliverArg() == 0) {
        OSi_PrevTitleId = OS_GetTitleIdFromDeliverArg();
    }
    if (OSi_PrevTitleId != 0 && OSi_FindTitleIdInList(OSi_PrevTitleId, (u64)-1) == 0) {
        goto clear;
    }
    titleId = OSi_PrevTitleId;
    gameCodeFirst = (s8)(titleId >> 24);
    if (gameCodeFirst == '0' || gameCodeFirst == '1' || gameCodeFirst == '2' || gameCodeFirst == '3' ||
        gameCodeFirst == '4') {
    clear:
        OSi_PrevTitleId = 0;
        OS_InitDeliverArgInfo(buffer, 0);
        OS_EncodeDeliverArg();
        return;
    }
    OS_SetDeliverArgStateInvalid();
}
