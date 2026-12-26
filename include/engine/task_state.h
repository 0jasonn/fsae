#ifndef ENGINE_TASK_STATE_H
#define ENGINE_TASK_STATE_H

#include "engine/entity.h"

// The main loop runs two handlers per frame: the task (taskTable[taskId], main screen) and the subtask
// (subTaskTable[subTaskId], sub screen). See engine/task_callbacks.h for the tables. Task_Chain changes the task,
// ChangeSubTask the subtask.
extern u8 taskId; // current task, set by Task_Chain
extern u8 previousTaskId; // task before the last Task_Chain
extern u8 taskStep;   // step of the running task, the index into its step table (Task_Chain clears it)

extern u8 subTaskId; // current subtask (0x7f: none)
extern u8 previousSubTaskId; // last subtask other than 0
extern u8 requestedSubTaskId; // subtask last asked for (ChangeSubTask runs 0 instead while an effect is active)

#endif
