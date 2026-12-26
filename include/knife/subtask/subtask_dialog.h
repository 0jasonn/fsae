#ifndef KNIFE_SUBTASK_SUBTASK_DIALOG_H
#define KNIFE_SUBTASK_SUBTASK_DIALOG_H

// subtask_dialogWaitSend (0x020abf5c): waits until the dialog object is idle, sends the block of the table entry and
// returns 1; plays the error sound and returns 0 when the send fails. Defined in src/knife/subtask/subtask_dialog_wait.cpp.
// Knife_Comm_WirelessManager_getInstance and SoundReq are declared in engine/functions.h.

#include "engine/functions.h"

extern "C" {
BOOL subtask_dialogWaitSend(void *view);
// Shows dialog id; chars and screen are the buffers to draw into, NULL for the BG0 ones of the sub screen.
void subtask_dialogCreate(s32 id, u32 requestFlags, void *chars, void *screen);
}

#endif
