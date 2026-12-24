#include "ui/lobby.h"
#include "ui/lobby_color_api.h"
#include "engine/screen_globals.h"
static inline s32 playerCount(const LobbyState *lobby) { return (s8)lobby->playerCount; }
BOOL isFinishedColorConfirmAllPlayers(void) {
    u32 i;
    LobbyState *lobby = data_02181860.lobby;
    if (playerCount(lobby) < 2) return FALSE;
    for (i = 0; i < (u32)playerCount(lobby); i++) {
        if (lobby->confirmed[i] == 0) return FALSE;
    }
    return TRUE;
}
