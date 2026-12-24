#include "engine/functions.h"
#include "ui/lobby.h"
#include "engine/screen_globals.h"
#define LOBBY (data_02181860.lobby)
s32 update_colcancel_req_wait(void) {
    if ((getReciveParam(LOBBY->isParent) & 3) == 1) {
        LOBBY->phase = 1;
        SoundReq(0x40);
    }
    u8 *lobby = ((u8 *)&data_02181860);
    u8 **oam = (u8 **)&data_0217d348;
    addOamUiObj((GXOamAttr *)(*oam + 0x3e0), 0x10, (UIObject *)((*(LobbyState **)(lobby + 4))->objects + 0x58));
    addOamUiObj((GXOamAttr *)(*oam + 0x3e0), 0x10, (UIObject *)((*(LobbyState **)(lobby + 4))->objects + 0x160));
    addOamUiObj((GXOamAttr *)(*oam + 0x3e0), 0x10, (UIObject *)((*(LobbyState **)(lobby + 4))->objects + 0x108));
    return 0;
}
