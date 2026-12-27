#include "engine/functions.h"
#include "global.h"
#include "knife/subtask/game_start.h"

// BootErrorInfoTask() (0x020c83b8): calls the boot error handler for the state byte at taskStep
void BootErrorInfoTask(void) {
    bootErrorInfoFuncs[taskStep]();
}
