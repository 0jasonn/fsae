#include "engine/functions.h"
#include "global.h"
#include "ui/stagesel_common.h"
#include "engine/task_state.h"

// StageSelTask (0x0207852c): runs the state handler, then sets the colour byte of the cell entries of each player
// from the flag bit that player sends
#pragma opt_propagation off
void StageSelTask(void) {
    u8 *obj;
    int n;
    u8 *app;

    sselStateHandlers[taskStep]();
    if (taskStep >= 6 && taskStep <= 8) {
        comWork.send.stageFlag = 1;
    }
    app = sselCellBlock;
    n = gameState.playerCount - 2;
    if (n < 0) {
        n = 0;
    }
    u8 *block = app + *(u32 *)(app + 0x1a8);
    obj = app + *(u32 *)(block + (n + 0x34) * 4);
    SselColorTable colors = sselPlayerColors;
    obj[0x14] = colors.c[comWork.recv[1].bits.playerColor] | 0x80;
    if (n == 1) {
        obj[0x2d] = colors.c[comWork.recv[2].bits.playerColor] | 0x80;
    }
    if (n == 2) {
        obj[0x2d] = colors.c[comWork.recv[2].bits.playerColor] | 0x80;
        obj[0x32] = colors.c[comWork.recv[3].bits.playerColor] | 0x80;
    }
}
#pragma opt_propagation reset
