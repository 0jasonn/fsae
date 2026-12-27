#include "engine/functions.h"
#include "global.h"
#include "engine/task_state.h"

// Task chaining, 0x02082ee0: Task_Chain remembers the previous task, sets the new one and clears the demo step.

// Switches to task a: finalizes the opening task first (ids 7 and 9), keeps the old id in previousTaskId and resets the
// step counters.
void Task_Chain(u8 a) {
    if (taskId == 7 || taskId == 9) {
        OpeningTaskFinalzie();
    }
    previousTaskId = taskId;
    taskId = a;
    taskSubStep = 0;
    taskStep = 0;
}
