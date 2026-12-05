#include "engine/functions.h"
#include "actor/object/rupeerush_api.h"
#include "engine/cockpit_state.h"
#include "engine/com_work.h"
#include "engine/data_0212c500.h"
#include "engine/data_0212c564.h"
#include "engine/display_state.h"
#include "engine/effect_state.h"
#include "engine/frame_counter.h"
#include "engine/key_ring.h"
#include "engine/local_player_index.h"
#include "engine/misc.h"
#include "engine/palette_buff.h"
#include "engine/player.h"
#include "engine/scr.h"
#include "game/bganm_api.h"
#include "game/bginit.h"
#include "game/check.h"
#include "game/cockpit.h"
#include "game/jyouchuu.h"
#include "game/multiplay.h"
#include "global.h"
#include "knife/comm/commframe_sync.h"
#include "knife/comm/singleplay_init.h"
#include "sdk/mi/mi_memory.h"
#include "ui/staffroll.h"

// sr_makemap, 0x020779b8: builds the scene: sets the game state bytes, loads the graphics, clears the key words and
// the cockpit BG buffer, starts the treasure box and rupee rush, and fades in.
void sr_makemap(void) {
    gameState.gameMode = 2;
    gameState.unk_01 = 2;
    gameState.periodicFlag = 1;
    data_0212c550 = data_0212c554;
    BgInit();
    StaffrollLoad();
    LoadJyouchuu();
    CockpitInit();
    CheckPlsSet();
    MIi_CpuClearFast(0, data_021361a0, 0x1000);
    CgLoad(2);
    CgLoad(8);
    DataLoad(9);
    func_020827a8(9);
    playerKeys[0] = playerKeys[1] = playerKeys[2] = playerKeys[3] = playerKeysPrev[0] = playerKeysPrev[1] =
        playerKeysPrev[2] = playerKeysPrev[3] = data_0212c514 = data_0212c510 = 0;
    frameCounter.timer = 0x1e;
    frameCounter.frame = 0;
    data_0212c4f8 = 0;
    data_0212c4b8 = 1;
    data_0212c520 = 1;
    effectState.selection = 0;
    SetCgColor(0, 0);
    displayState.displayFlags |= 0x1640;
    displayState.displayFlags &= ~0x200;
    displayState.bg[0].cnt = 0x1f04;
    displayState.blendAlpha = 0x10;
    data_0212c500++;
    data_0212c4dc = 0;
    setupTreasureBox();
    initRupeeRush();
    FadeSet(0, 8);
    Knife_Single_SinglePlay_GetInstance();
    Knife_Single_SinglePlay_Initialize();
}

// sr_start, 0x02077b54: counts down the start delay of the scene (frameCounter.timer) while the key words stay cleared;
// when it runs out it resets the counters and the message systems and, outside the wireless mode, creates the
// start objects. Then runs the common per-frame tasks.
void sr_start(void) {
    u8 i;
    int zero;

    if (CommFrameSync() == 0) {
        return;
    }
    for (zero = i = 0; i < 4; i++) {
        playerKeys[i] = zero;
        playerKeysPrev[i] = playerKeys[i];
    }
    frameCounter.frame++;
    frameCounter.timer--;
    data_0212c510 = zero;
    data_0212c514 = zero;
    (data_02134cb0 + localPlayerIndex * 0x10)[data_0212c538 & 0xf] = zero;
    if (frameCounter.timer == 0) {
        frameCounter.frame = zero;
        gameState.frameCount = zero;
        data_0212c4b8 = zero;
        data_0212c520 = zero;
        comWork.send.tag = zero;
        comWork.next.tag = zero;
        MessageInitialize();
        TelopInitialize();
        MemClearFast(&effectState, 0x28);
        data_0212c500++;
        data_0212c4dc = zero;
        if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
            gameState.unk_6d |= 2;
            GetSetWork(0x10, 0, 0);
            GetSetWorkSp(0x2e, 0, 0xf0);
        }
    }
    data_0212c564();
    ScrollMove();
    BgAnm();
    func_0208309c();
    func_020830ec();
    VGroupManager();
    CommFrameUpdate();
}
