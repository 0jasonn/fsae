#include "engine/functions.h"
#include "engine/disp_reset.h"
#include "game/comerror_wait.h"
#include "engine/task_state.h"
#include "knife/app/knife_app.h"

// comerror_wait (0x02028b58): phase 0 resets the screen and the object work and starts a 0x3c frame wait
// (effectState.timer); phase 1 counts the wait down and when it runs out starts over and advances taskStep.
void comerror_wait(void) {
    KnifeApp *knife;
    u8 state;
    u8 next;

    knife = KnifeApp_getInstance();
    CgLoad(2);
    CgLoad(0x15);
    *(u16 *)0x05000000 = 0;
    mainPaletteBuffer[0] = 0;
    state = taskSubStep;
    switch (state) {
    case 0:
        DispReset();
        *(u16 *)0x05000000 = 0;
        mainPaletteBuffer[0] = 0;
        ZeldaFadeFinish();
        subtask_dispReset(1);
        knife->wirelessIcon.visible = 0;
        ObjWorkPoolClear();
        ObjMoveInit();
        ComInitState();
        soundReqBlocked = 0;
        SoundInit();
        SoundReq(0x80010000);
        next = taskSubStep + 1;
        effectState.timer = 0x3c;
        taskSubStep = next;
        break;
    case 1:
        effectState.timer -= 1;
        if (effectState.timer == 0) {
            taskSubStep = 0;
            taskStep += 1;
        }
        break;
    default:
        break;
    }
}
