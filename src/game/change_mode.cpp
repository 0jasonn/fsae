#include "engine/functions.h"
#include "engine/task_state.h"
#include "engine/task_callbacks.h"
#include "game/eff.h"
#include "ui/stagesel_common.h"

// ChangeSubTask (0x020827a8): runs the end handler of the current subtask (subTaskId,
// 0x7f means none), switches to the requested one and runs its start handler.
void ChangeSubTask(s32 mode) {
    u8 previous;

    if (subTaskId != 0x7f) {
        subTaskEndTable[subTaskId]();
    }
    previous = subTaskId;
    if (previous != 0) {
        previousSubTaskId = previous;
    }
    requestedSubTaskId = subTaskId = mode;
    if (eff_get_state() != 0) {
        subTaskId = 0;
    }
    if (subTaskId != 0x7f) {
        subTaskInitTable[subTaskId]();
    }
}
