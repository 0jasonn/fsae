#include "engine/functions.h"
#include "global.h"
#include "engine/task_state.h"

// Task chaining, 0x02082ee0: Task_Chain remembers the previous task, sets the new one and clears the demo step.


// Task_Chain (0x02082ee0)
void Task_Chain(u8 a) {
    if (taskId == 7 || taskId == 9) {
        OpeningTaskFinalzie();
    }
    previousTaskId = taskId;
    taskId = a;
    taskSubStep = 0;
    taskStep = 0;
}
