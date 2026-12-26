#ifndef ENGINE_TASK_CALLBACKS_H
#define ENGINE_TASK_CALLBACKS_H

typedef void (*TaskCallback)(void);
extern TaskCallback taskTable[]; // main handler of each task, by taskId (DemoTask ... TerminateInfoInfoTask)

// Handlers of each subtask, by subTaskId (0 none, title, push start, game start, lobby, wall paper, radar, file select,
// game over, staff roll, ending).
extern TaskCallback subTaskTable[]; // every frame
extern TaskCallback subTaskEndTable[]; // when it is left
extern TaskCallback subTaskInitTable[]; // when it starts

#endif
