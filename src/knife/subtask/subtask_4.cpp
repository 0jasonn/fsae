#include "engine/functions.h"
#include "global.h"
#include "knife/subtask/subtask.h"
#include "engine/screen_globals.h"

// Subtask send stop, 0x0209dbc8 to 0x0209dc24: clears the transfer queues and two status words.

extern u8 data_0217c23c[];

// subTaskSendStop (0x0209dbc8): clears the transfer queues and the two status words.
void subTaskSendStop(void) {
    u32 i;

    for (i = 0; i < 4; i++) {
        *(u32 *)(((u8 *)&screenResources) + i * 12 + 0x2f7c) = 0;
        *(u32 *)(((u8 *)&screenResources) + i * 4 + 0x3014) = 0;
    }
    *(u32 *)(data_0217c23c + 0xfac) = 0;
    *(u32 *)(data_0217c23c + 0xfe0) = 0;
    *(u32 *)(((u8 *)&screenFlags) + 0xb4) = 0;
}
