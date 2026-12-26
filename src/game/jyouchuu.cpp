#include "engine/functions.h"
#include "game/jyouchuu.h"
#include "global.h"
#include "types.h"
#include "engine/player.h"
#include "game/frame_load.h"

// Functions in this file (original names from the debug build):
//   LoadJyouchuu

// Per-room table (indexed by the current frame's roomNo) and per-state table
extern const u16 jyouchuuLoadByRoom[];
extern const u16 jyouchuuLoadByStage[];

// Loads the data of the current stage (state 5 and up use the room of the current frame)
void LoadJyouchuu(void) {
    u8 state;
    FRAME_INFO_ *frame;

    state = gameState.stageNo;
    if (state >= 5) {
        frame = bgmIndexTable[state][gameState.floorNo].frame;
        DataLoad(jyouchuuLoadByRoom[frame->roomNo]);
    } else {
        DataLoad(jyouchuuLoadByStage[state]);
    }
}
