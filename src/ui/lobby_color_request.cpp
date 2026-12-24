#include "ui/lobby.h"
#include "engine/functions.h"
#include "engine/screen_globals.h"

#define LOBBY (data_02181860.lobby)
extern "C" s32 update_colno_req_wait(void) {
    s32 received = getReciveParam(LOBBY->isParent) & 3;
    if (received == 1) {
        LOBBY->unk_39 = 0;
        LOBBY->phase = 4;
        LOBBY->playerFlags[LOBBY->isParent] = 1;
        SoundReq(0xc5);
        SoundReq(0x3e);
    } else if (received == 2) {
        LOBBY->phase = 1;
        SoundReq(0x40);
    }
    u8 *lobbyBase = ((u8 *)&data_02181860);
    u8 **oam = (u8 **)&data_0217d348;
    addOamUiObj((GXOamAttr *)(*oam + 0x3e0), 0x10, (UIObject *)((*(LobbyState **)(lobbyBase + 4))->objects + 0x58));
    addOamUiObj((GXOamAttr *)(*oam + 0x3e0), 0x10, (UIObject *)((*(LobbyState **)(lobbyBase + 4))->objects + 0x160));
    addOamUiObj((GXOamAttr *)(*oam + 0x3e0), 0x10, (UIObject *)((*(LobbyState **)(lobbyBase + 4))->objects + 0x108));
    return 0;
}
