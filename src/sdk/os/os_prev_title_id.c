// Matching note: The title id is an extern symbol (an absolute linker symbol, like data_021bfb04), not a cast address: with the literal address mwcc put the pool pointer in r1 and the pair in r0:r1.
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

    Pair_Setup(buffer, 0);
    if (Pair_Restore() == 0) {
        data_021bfae0 = Pair_GetIfEnabled();
    }
    if (data_021bfae0 != 0 && func_0218a620(data_021bfae0, (u64)-1) == 0) {
        goto clear;
    }
    titleId = data_021bfae0;
    gameCodeFirst = (s8)(titleId >> 24);
    if (gameCodeFirst == '0' || gameCodeFirst == '1' || gameCodeFirst == '2' || gameCodeFirst == '3' ||
        gameCodeFirst == '4') {
    clear:
        data_021bfae0 = 0;
        Pair_Setup(buffer, 0);
        Pair_Commit();
        return;
    }
    OS_DisableMainExArena();
}
