#ifndef ENGINE_SUBTASK_STATUS_H
#define ENGINE_SUBTASK_STATUS_H

#include "engine/functions.h"
#include "engine/fp_pack_api.h"

// Per-player status block filled by GetSubtaskPlayerStatus (0x14 bytes). Same struct as SUBTASK_PLAYER_WORK in
// knife/subtask/subtask.h; this one names the bitfields of the first word (itemFlags there).
typedef struct SUBTASK_PLAYER_WORK {
    u32 linkOk : 1;
    u32 isLocal : 1;
    u32 playerColor : 2;
    u32 daikaitengiri : 1;
    u32 mastersword : 1;
    u32 kazenosinden : 1;
    u32 tokinoshinden : 1;
    u32 shuurenjo : 1;
    u32 moriKey : 2;
    u32 iceKey : 2;
    u32 fireKey : 2;
    u32 unk_04;
    u32 medalValue;
    u32 ruppyValue;
    u32 floatValue;
} SUBTASK_PLAYER_WORK;

// Configuration passed to the status screen renderer.
typedef struct SubtaskStatusDrawArgs {
    s32 mode;
    s8 panelMode[4];
    s8 playerColor[4];
    s8 playerFlag[4];
    s8 palette[4];
    s16 xOffset;
} SubtaskStatusDrawArgs;

extern s32 subtaskPanelRowSpacing; // vertical spacing of player panels in cells

// Wireless member records: comWork.recv[] (ComPacket, engine/com_work.h).
#include "engine/com_work.h"


#include "engine/multisio_save.h"   // multiSioSelect
#include "knife/comm/wirelessmanager.h"
#include "sdk/runtime/runtime_math.h"


extern "C" {
void GetSubtaskPlayerStatus(int playerIndex, SUBTASK_PLAYER_WORK *status);
void subtask_draw_status(const SubtaskStatusDrawArgs *args);
void subtask_draw_status_clear(void);
}
s8 subtask_getFlag(u32 index);
void subtask_setFlag(u32 index, s8 value);

#endif
