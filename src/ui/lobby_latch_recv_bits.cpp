#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/lobby.h"
#include "engine/screen_globals.h"

// Latch received lobby bits before clearing both words for the next update.
void func_020b2614(s32 playerIndex, u8 *out) {
    LobbyState *lobby;
    s8 phaseIndex;
    u32 latched;

    lobby = data_02181860.lobby;
    phaseIndex = lobby->phase - 1;
    if ((u8)phaseIndex <= 1) {
        (data_02181860.lobby)->recvBits2 |= 0x800;
    }
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0) {
        lobby = data_02181860.lobby;
        latched = lobby->recvBits | ((u32)lobby->recvBits2 << 16);
        *(u32 *)(out + 0x2c) = latched;
    } else {
        u8 **outputSlots = (u8 **)&data_0217d348;
        lobby = data_02181860.lobby;
        *(u32 *)(*outputSlots + 0x474) = lobby->recvBits | ((u32)lobby->recvBits2 << 16);
        lobby = data_02181860.lobby;
        *(u32 *)(*outputSlots + 0x488) = lobby->recvBits | ((u32)lobby->recvBits2 << 16);
    }
    (data_02181860.lobby)->recvBits = 0;
    (data_02181860.lobby)->recvBits2 = 0;
}
