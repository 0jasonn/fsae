#include "engine/functions.h"
#include "game/bganm_api.h"
#include "engine/scr.h"
#include "global.h"
#include "actor/object/tama11.h"
#include "engine/display_state.h"
#include "knife/comm/commframe_sync.h"
#include "knife/comm/commupdatejoy.h"
#include "ui/doorsel.h"
#include "engine/task_state.h"
#include "game/yousei.h"
#include "engine/obj_move_func.h"

// yousei module (fairy demo), 0x02081b64 onward.
//   YouseiDemoTask (0x02081ba4): runs the current demo step (table yousei_demoTable), then the frame's shared update.

extern void (*const yousei_demoTable[])(void);
extern s16 demolinkPosTable[];
#include "engine/map_state.h"


// allPlayersClearedDifficulty2 (0x02081b64): true when every player in the game state has bit 9 set in its status word.
// Unmangled: implementer D's set58 calls it through extern "C".
// The name allPlayersClearedDifficulty2 is provisional.
int allPlayersClearedDifficulty2(void) {
    s32 i;
    s32 count;

    count = gameState.playerCount;
    for (i = 0; i < count; i++) {
        if ((gameState.slots[i].flags & 0x200) == 0) {
            return 0;
        }
    }
    return 1;
}

// YouseiDemoTask (0x02081ba4)
void YouseiDemoTask(void) {
    switch (taskStep) {
    case 0:
    case 4:
        yousei_demoTable[taskStep]();
        break;
    case 1:
    case 2:
    case 3:
        if (CommFrameSync() != 0) {
            CommUpdateJoy();
            yousei_demoTable[taskStep]();
            objMoveFunc();
            ScrollMove();
            BgAnm();
            func_0208309c();
            VGroupManager();
            DrawEntities();
            CommFrameUpdate();
        }
        break;
    }
    displayState.displayFlags &= 0xf7ff;
}

// demolink_set (0x02081c50): places each player's demo object at its table position and sets the player's demo state.
void demolink_set(void) {
    u8 i;
    s16 *pos;
    Entity *e;

    pos = GetTablePlNum(demolinkPosTable, 0);
    i = 0;
    while (i < gameState.playerCount) {
        e = Set55_Create(i);
        e->x.HALF.HI = pos[0];
        e->y.HALF.HI = 0x178;
        e->spriteSettings.draw = 1;
        e->spriteSettings.oamPriority = 1;
        e->animationState = 0;
        e->spriteSettings.drawList = 2;
        e->groundFxOffsetY = 3;
        e->drawFlags.shadowMode = 1;
        playerWork[i].state = 2;
        playerWork[i].stateTimer = pos[1];
        playerWork[i].stateParam = pos[1] >> 8;
        i++;
        pos += 2;
    }
    mapState.target = GetSetWork(0xd, 0xb, 0);
}
