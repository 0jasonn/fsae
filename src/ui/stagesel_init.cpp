#include "engine/functions.h"
#include "global.h"
#include "ui/stagesel_common.h"
#include "engine/data_0212c500.h"
#include "engine/data_0212c564.h"
#include "engine/map_state.h"
#include "engine/display_state.h"
#include "engine/blend_request.h"
#include "engine/irq.h"
#include "engine/disp_reset.h"
#include "engine/misc.h"
#include "knife/comm/singleplay_init.h"
#include "actor/object/zeldafade.h"

void stagesel_init(void) {
    u16 *palette;
    if (blendRequest.blendEnabled != 0) {
        return;
    }
    DispReset();
    SetCgColor(0, 0x6739);
    displayState.displayFlags = 0x1d40;
    displayState.bg[0].cnt = 0x10;
    displayState.bg[1].cnt = 0x209;
    displayState.bg[2].cnt = 0x40a;
    displayState.bg[3].cnt = 0x60b;
    effectState.tenkuScroll = 0x60;
    displayState.bg[1].scrollX = -effectState.tenkuScroll;
    displayState.bg[0].scrollX = 0;
    displayState.bg[3].scrollX = 0xfff8;
    displayState.bg[2].scrollX = displayState.bg[3].scrollX;
    displayState.bg[0].scrollY = 0;
    displayState.bg[3].scrollY = 0xfff8;
    displayState.bg[2].scrollY = displayState.bg[3].scrollY;
    displayState.bg[1].scrollY = displayState.bg[3].scrollY;
    mapState.scrollY = -8;
    mapState.scrollX = mapState.scrollY;
    data_02171d58.unk_0c = 0;
    data_02171d58.unk_1c = 0;
    data_02171d58.unk_08 = 0;
    displayState.blendCnt = 0x3fbf;
    displayState.blendAlpha = 0x70c;
    ZeldaFadeSet(0, 1);
    GetSetWork(0x46, 0, 0);
    GetSetWork(0x46, 1, 0);
    data_0212c564();
    func_020830ec();
    data_0212c500++;
    effectState.timer = 0x6a;
    effectState.scrollWork = 8;
    frameState.unk_05 = 1;
    data_02171d58.unk_00 = 0;
    effectState.stepIndex = ClearKeyCheck();
    effectState.fadeActive = effectState.stepIndex != 0 ? 6 : 5;
    gameState.difficulty = 0;
    data_0212c4f8 = 0;
    SoundInit();
    SoundReq(0x80010000);
    SoundReq(0x58);
    Knife_Single_SinglePlay_GetInstance();
    Knife_Single_SinglePlay_Initialize();
    palette = (u16 *)0x05000000;
    palette[0x11] = 0x4863;
    palette[0x12] = 0x6524;
    palette[0x13] = 0x7e44;
    palette[0x14] = 0x7f25;
    palette[0x15] = 0x7fb5;
    palette[0x1e] = 0x7fff;
    palette[0x1f] = 0xc63;
}
