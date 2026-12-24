#include "engine/subtask_status.h"
#include "ui/lobby.h"
#include "knife/message/addoam.h"
#include "knife/subtask/subtask.h"
#include "game/setbg.h"
#include "sdk/mi/mi_memory.h"
#include "sdk/os/dc_cache.h"
#include "engine/screen_globals.h"

static inline LobbyState *currentLobby(void) {
    return data_02181860.lobby;
}

void subtask_draw_status_clear(void) {
    if (!KnifeApp_isWirelessMode(KnifeApp_getInstance())) return;
    LobbyState *lobby = currentLobby();
    MIi_CpuCopyFast(*(u8 **)(((u8 *)&data_0217a23c) + 0xb0) + 12, lobby->unk_b0, 0x600);
    lobby = currentLobby();
    MIi_CpuCopyFast(*(u8 **)(((u8 *)&data_0217a23c) + 0xd0) + 12, lobby->unk_b4, 0x600);
    lobby = currentLobby();
    u8 *bufferA = (u8 *)lobby->unk_b0;
    u8 *bufferB = (u8 *)lobby->unk_b4;
    for (u32 row = 0; row < 4; ++row) {
        u32 y = row * data_02126a34;
        set_bg_NULL_xywh(bufferA, 2, y + 4, 28, 4);
        set_bg_NULL_xywh(bufferB, 2, y + 4, 28, 4);
    }
    DC_FlushRange(bufferA, 0x600);
    subTaskSendScr(1, bufferA, 0, 0x600);
    DC_FlushRange(bufferB, 0x600);
    subTaskSendScr(2, bufferB, 0, 0x600);
}
