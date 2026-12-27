#include "engine/functions.h"
#include "global.h"
#include "knife/subtask/subtask_work.h"
#include "ui/opening_api.h"
#include "game/keyread.h"
#include "engine/task_state.h"

// subTask_push_start() (0x0209c88c): the "push start" screen. A blink counter toggles the screen mode every 45 frames,
// then after the first 30 frames the press sets the phase and the phase steps through the fade-out sequence.

// Display control word (REG_DISPCNT). Bits 8 to 12 are the layer enables toggled by the blink.
#define SUBTASK_DISPCNT (*(volatile u32 *)0x04001000)

// Sub task of the push start screen: blinks the prompt; A, START or the end of the demo makes it flash, then changes to
// sub task 3 and skips the demo.
void subTask_push_start(void) {
    SubtaskPushStartWork **work;

    if (taskId == 0 || taskId == 0xb) {
        SUBTASK_DISPCNT = SUBTASK_DISPCNT & ~0x1f00;
        return;
    }
    work = (SubtaskPushStartWork **)&subTaskWork;
    if ((*work)->phase == 0) {
        if ((*work)->frameCount % 45 == 0) {
            (*work)->blinkCount++;
            if ((*work)->blinkCount & 1) {
                SUBTASK_DISPCNT = (SUBTASK_DISPCNT & ~0x1f00) | 0x400;
            } else {
                SUBTASK_DISPCNT = SUBTASK_DISPCNT & ~0x1f00;
            }
        }
        if ((*work)->frameCount > 30) {
            if ((keysPressed & 9) != 0 || is_op_demo_end()) {
                (*work)->phase = 1;
                if (keysPressed & 9) {
                    SoundReq(0x3e);
                }
            }
        }
    } else {
        (*work)->phase++;
        if ((*work)->phase < 5) {
            SUBTASK_DISPCNT = (SUBTASK_DISPCNT & ~0x1f00) | 0x400;
        } else if ((*work)->phase < 10) {
            SUBTASK_DISPCNT = SUBTASK_DISPCNT & ~0x1f00;
        } else if ((*work)->phase < 15) {
            SUBTASK_DISPCNT = (SUBTASK_DISPCNT & ~0x1f00) | 0x400;
        } else if ((*work)->phase < 20) {
            SUBTASK_DISPCNT = SUBTASK_DISPCNT & ~0x1f00;
        } else if ((*work)->phase < 40) {
            SUBTASK_DISPCNT = (SUBTASK_DISPCNT & ~0x1f00) | 0x400;
        } else {
            SUBTASK_DISPCNT = SUBTASK_DISPCNT & ~0x1f00;
            ChangeSubTask(3);
            op_demo_skip();
        }
    }
    (*work)->frameCount++;
}
