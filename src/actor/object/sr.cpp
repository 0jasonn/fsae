#include "engine/functions.h"
#include "knife/comm/comm.h"
#include "game/ending.h"
#include "game/shikake.h"
#include "game/randomset.h"
#include "game/player.h"
#include "game/multiplay.h"
#include "game/clearbuf.h"
#include "game/check.h"
#include "engine/data_0212c540.h"
#include "engine/disp_reset.h"
#include "engine/frame_counter.h"
#include "engine/palette_buff.h"
#include "engine/blend_request.h"
#include "engine/player.h"
#include "engine/misc.h"
#include "engine/data_0212c500.h"
#include "global.h"
#include "actor/object/sr_api.h"
#include "engine/display_state.h"

// Rupee rush (module sr): setupRupeeRush places the rupee rush object (kind 3, id 9) on a free cell of the
// board. Dice index and cell tables are read by getRupeeRushDiceIndex (0x02077650, parked).
extern "C" u32 getNumberOfObj(u8 kind, u8 id);
u8 getRupeeRushDiceIndex(void); // 0x02077650, rupeerush_dice.cpp
extern u8 rupeeRushState[];        // rupeeRushState: [0] rush step counter, [1] index into rupeeRushSetId
extern const u8 rupeeRushSetId[];  // rupeeRushSetId: set id per index
extern const u8 rupeeRushCell[];   // rupeeRushCell: (x, y) cell pairs

// setupRupeeRush (0x02077684)
void setupRupeeRush(int reuseEnemy) {
    Entity *obj;
    Entity *cur;
    u8 cell;
    u8 found;

    if (reuseEnemy != 0 && getNumberOfObj(3, 9) <= gameState.playerCount * 2 + 1) {
        obj = GetEnemyWork(9);
        if (obj != 0) {
            obj->type = rupeeRushState[1];
        }
    } else {
        obj = GetSetWork(0, rupeeRushSetId[rupeeRushState[1]], 0);
    }
    if (obj == 0) {
        return;
    }
    if (obj->objKind == 3 && obj->objId == 9) {
        do {
            found = 0;
            cell = getRupeeRushDiceIndex();
            obj->x.HALF.HI = (rupeeRushCell[cell * 2] << 4) + 7;
            obj->y.HALF.HI = (rupeeRushCell[cell * 2 + 1] << 4) + 7;
            cur = (Entity *)data_0212c6b0[4].next;
            while (cur != (Entity *)&data_0212c6b0[4]) {
                if (cur != obj && cur->objKind == 3 && cur->objId == 9 && cur->x.HALF.HI == obj->x.HALF.HI &&
                    cur->y.HALF.HI == obj->y.HALF.HI) {
                    found = 1;
                    break;
                }
                cur = (Entity *)((EntityNode *)cur)->next;
            }
        } while (found != 0);
    } else {
        cell = getRupeeRushDiceIndex();
        obj->x.HALF.HI = (rupeeRushCell[cell * 2] << 4) + 8;
        obj->y.HALF.HI = (rupeeRushCell[cell * 2 + 1] << 4) + 8;
    }
    obj->direction = 0xff;
    obj->layer = 0x4000;
    KemuriSet(obj);
}

// Staffroll step machine (module sr): StaffrollTask runs the step at data_0212c500 of srStepTable, sr_wait waits for the
// communication to report that the step is complete. data_0212c4dc is the phase inside the wait.
//   StaffrollTask (0x02077810), sr_wait (0x0207790c).

extern void (*srStepTable[])(void); // srStepTable: sr_init, sr_wait, sr_makemap, sr_start, sr_main, ...
extern u32 data_0212c550;
extern u32 data_0212c554;

extern "C" s32 WXC_GetStateCode(void);
void ComRequest(u8 request); // C++ name _Z10ComRequesth

// StaffrollTask (0x02077810)
void StaffrollTask(void) {
    srStepTable[data_0212c500]();
}

// sr_init, 0x02077834: first step of the sr scene (state data_0212c500): once no blend is running, resets the display,
// the object system and the players, then moves on to the next step.
void sr_init(void) {
    if (blendRequest.blendEnabled != 0) {
        return;
    }
    DispReset();
    *(u16 *)0x05000000 = 0;
    data_021355a0[0] = 0;
    ObjMoveInit();
    ObjWorkPoolClear();
    CheckInit();
    ShikakeInit();
    VGroupInit();
    InitObjColor();
    RandomSetInit();
    ClearWorkBuffer();
    MessageInitialize();
    TelopInitialize();
    MemClearFast(data_0212caf0, 0x1c0);
    PlWorkReset();
    playerWork[0].heldItem = playerWork[1].heldItem = playerWork[2].heldItem = playerWork[3].heldItem = 0;
    data_0212c540.flags = data_0212c558 = 0;
    frameCounter.stopRequest = 0;
    displayState.displayFlags |= 0x1000;
    data_0212c500++;
}

// sr_wait, 0x0207790c: asks the communication layer to sync (request 4) and, once it reports state 1, advances the
// scene step and restarts the object system.
void sr_wait(void) {
    switch (data_0212c4dc) {
    case 0:
        ComRequest(4);
        data_0212c4dc++;
        break;
    case 1:
        if (WXC_GetStateCode() != 1) {
            return;
        }
        data_0212c554 = data_0212c550;
        data_0212c500++;
        data_0212c4dc = 0;
        ObjWorkPoolClear();
        ObjMoveInit();
        displayState.displayFlags &= 0xefff;
        ComRequest(5);
        return;
    }
}
