#include "game/main.h"
#include "engine/functions.h"
#include "engine/backup_media.h"
#include "engine/zelda_ram.h"
#include "engine/data_load.h"
#include "engine/color_adjust.h"
#include "engine/os_owner_api.h"
#include "engine/allocator_hooks.h"
#include "engine/task_callbacks.h"
#include "engine/display_state.h"
#include "engine/disp_reset.h"
#include "engine/message_request.h"
#include "actor/object/option.h"
#include "engine/obj_move_func.h"
#include "engine/local_player_index.h"
#include "engine/objwork.h"
#include "engine/irq.h"
#include "engine/com_work.h"
#include "engine/blend_request.h"
#include "engine/frame_counter.h"
#include "engine/sound/m4a.h"
#include "engine/bg_buff.h"
#include "game/cockpit.h"
#include "game/comerror.h"
#include "game/multiplay.h"
#include "game/pending_ptr_api.h"
#include "game/keyread.h"
#include "game/scene.h"
#include "ui/stagesel_common.h"
#include "ui/message.h"
#include "knife/app/twl.h"
#include "knife/app/knife_app.h"
#include "knife/app/knife_power.h"
#include "knife/app/knife_hud.h"
#include "knife/app/knife_manual.h"
#include "knife/comm/comm.h"
#include "knife/comm/wireless_manager.h"
#include "knife/comm/wirelessmanager.h"
#include "knife/comm/knife_comm_icon.h"
#include "knife/comm/multisio.h"
#include "knife/subtask/subtask_init.h"
#include "sdk/os/os_interrupts.h"
#include "sdk/os/os_thread.h"
#include "sdk/pm/pm.h"

// Entry point: sets up the hardware and the game modules, then once per frame handles power and link, reads the keys
// and runs the current task and subtask.
int main(void) {
    wirelessShutdownPending[0] = 0;
    mainMasterBrightness = 0;
    twlInit();
    KnifeApp_getInstance()->init();
    ((Knife::PowerManager *)Knife_GetPowerManager())->initialize();
    WirelessManagerWork *manager = (WirelessManagerWork *)Knife_Comm_WirelessManager_getInstance();
    WirelessAllocatorHooks *hooks = &wirelessAllocatorHooks;
    Knife_Comm_WirelessManager_init(manager, &hooks, 2);
    commClosing = 0;
    s32 backup = BackupMediaInitialize();
    if (backup == 1) ZeldaRamInitialize();
    languageIndex = GetOwnerLanguageCode();
    subTaskInit();
    KnifeApp_loadAllResource(KnifeApp_getInstance());
    Knife_objvram_init();
    Knife_DataLoad_Tbl_Init();
    displayStatePtr = &displayState;
    DispReset();
    SetColorAdjust(1);
    MessageInitialize();
    TelopInitialize();
    ComInitState();
    FadeInit();
    PlWorkColorReset();
    randomSeed = 0x01234567;
    objMoveFunc = ObjMove;
    (&KnifeApp_getInstance()->hud)->initialize();
    if (backup == 1) {
        Task_Chain(0);
        ChangeSubTask(2);
    } else {
        Task_Chain(11);
    }
    s32 state;
    s32 accumulated = 0;
    s32 rate = 0;
    s32 deferredOam = 0;
    for (;;) {
        if (GetTwlState().shutdownState == 1) {
            if (++GetTwlState().shutdownCounter >= 2) GetTwlState().shutdownState = 4;
        }
        if (GetTwlState().shutdownState == 4) PM_ReadyToExit();
        OS_WaitVBlankIntr();
        ((Knife::PowerManager *)Knife_GetPowerManager())->update();
        Knife_Comm_WirelessManager_update(manager);
        state = ((Knife::Comm::WirelessManager *)manager)->getState();
        if (GetTwlState().shutdownState == 0) {
            localPlayerIndex = GetMyPlayerNo();
            if (localPlayerIndex >= 4) {
                localPlayerIndex = 0;
            } else {
                savedLocalPlayerIndex = localPlayerIndex;
                savedLocalPlayerColor = comWork.recv[localPlayerIndex].bits.playerColor;
            }
        }
        Knife_Comm_WirelessIcon_updateObj(&KnifeApp_getInstance()->wirelessIcon,
                                          (GXOamAttr *)0x07000400, (u16 *)0x050007f4,
                                          (s32)Knife_Message_getPendingPtr());
        if (state > 0 && GetTwlState().shutdownState == 1) {
            GetTwlState().shutdownState = 2;
            wirelessShutdownPending[0] = 1;
        }
        if (GetTwlState().shutdownState == 2) {
            if (Knife_Comm_WirelessManager_isCallPending(manager)) continue;
            if (state == 0) {
                GetTwlState().shutdownState = 1;
                continue;
            }
            Knife_Comm_WirelessManager_turnOff(manager);
            continue;
        }
        if (!deferredOam) subtask_dma_oam();
        if (!KnifeApp_isWirelessMode(KnifeApp_getInstance())) MultiSioIntr();
        KeyRead();
        opTitleState = MultiSioMain(&comWork.recv[0], comWork.holdFlag != 0);
        if (!KnifeApp_isWirelessMode(KnifeApp_getInstance())) opTitleState |= 0x8383;
        if (manager->allocator != 0 && (state == 8 || state == 11)) {
            deferredOam = Knife_Comm_WirelessManager_getFrameFlag(manager);
            if (deferredOam) {
                rate += 0x52;
                if (rate > 0x1000) rate = 0x1000;
                continue;
            }
            rate -= 0x29;
            accumulated += rate;
            if (accumulated < 0) {
                rate = 0;
                accumulated = 0;
            }
        } else {
            accumulated = 0;
            rate = 0;
            deferredOam = 0;
        }
        if (accumulated > 0x64000) Knife_Comm_WirelessManager_reset(manager);
        ++frameState.frameCount;
        ComMain();
        BeforeTask();
        taskTable[taskId]();
        subTaskEffect();
        subTaskTable[subTaskId]();
        ComUpdate();
        Message();
        FadeMain();
        m4aSoundMain();
        OS_YieldThread();
        CockpitScreenSwap();
        Change_Buffer();
    }
}
