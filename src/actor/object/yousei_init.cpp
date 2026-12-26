// yousei_init (0x02081d3c): the chained scroll store (startX = scrollX = scroll = 0x20) and the display store order (scrollY, buffer, cnt, flags) give the ROM allocation.
#include "engine/functions.h"
#include "engine/bg_cnt_table.h"
#include "global.h"
#include "engine/blend_request.h"
#include "engine/cockpit_state.h"
#include "engine/disp_reset.h"
#include "engine/display_state.h"
#include "engine/effect_state.h"
#include "engine/map_state.h"
#include "engine/palette_buff.h"
#include "engine/vgroup.h"
#include "game/bginit.h"
#include "game/multiplay.h"
#include "game/yousei.h"
#include "knife/comm/singleplay_init.h"
#include "actor/enemy/em12.h"
#include "engine/task_state.h"
#include "engine/sound/sound_req.h"

extern const u8 yousei_dataIdByStage[]; // data id of the fairy demo by gameState.stageNo

// yousei_init (0x02081d3c): sets up the fairy demo scene: clears the object, background and message state, loads
// the demo data and resets the display shadow and the effect state.
void yousei_init(void) {
    u8 slot;
    s32 dataId;
    u8 *hud;
    s32 scroll;

    if (blendRequest.blendEnabled != 0) {
        return;
    }
    soundReqBlocked = 0;
    SoundReq(0x80010000);
    DispReset();
    *(u16 *)0x05000000 = 0;
    mainPaletteBuffer[0] = 0;
    ComRequest(5);
    ObjWorkPoolClear();
    ObjMoveInit();
    InitObjColor();
    VGroupInit();
    for (slot = 8; slot < 0x22; slot++) {
        vgroupSlots[slot].state = 0xff;
        vgroupSlots[slot].link = 0xff;
    }
    BgInit();
    TelopInitialize();
    MessageInitialize();
    CgLoad(2);
    DataLoad(0x10);
    if (allPlayersClearedDifficulty2() != 0) {
        dataId = 0x2a;
    } else {
        dataId = yousei_dataIdByStage[gameState.stageNo];
    }
    DataLoad((u16)dataId);
    DataLoad(1);
    hud = (u8 *)hudTileMap;
    MIi_CpuClear16(0, hud, 0x1000);
    MIi_CpuClearFast(0, (void *)0x06000000, 0x800);
    demolink_set();
    YouseiDemoLoad();
    mapState.startX = mapState.scrollX = scroll = 0x20;
    cockpitState.mode = 0;
    cockpitState.bufferIndex = 0;
    displayState.bg[0].scrollY = 0x10000 - scroll;
    displayState.bg[0].buffer = hud;
    displayState.bg[0].cnt = bgCntTable[0x12];
    displayState.displayFlags = 0x40;
    displayState.blendCnt = 0;
    affineSlotUsedMask = 0;
    SetCgColor(0, 0);
    taskStep++;
    taskSubStep = 0;
    em12_typeMasks[0] = 0;
    effectState.timer = 0x1e;
    SoundReq(0x800b0193);
    Knife_Single_SinglePlay_GetInstance();
    Knife_Single_SinglePlay_Initialize();
}
