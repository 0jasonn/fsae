#include "global.h"
#include "types.h"
#include "sdk/os/device_flags_api.h"
#include "sdk/os/dc_cache.h"
#include "sdk/os/os_interrupts.h"
#include "sdk/pxi/pxi_fifo.h"
#include "sdk/snd/snd_command.h"
#include "sdk/snd/snd_work.h"

// Command ids and flags of the SND command queue.
enum {
    SND_COMMAND_SHARED_WORK = 0x1d,
    SND_COMMAND_BLOCK = 1,
    SND_COMMAND_IMMEDIATE = 2
};

// SND_CommandInit() (0x0201b020): sets up the PXI callback, chains the 256 command records into the free list, resets
// the queue and hands the ARM7 the shared work area with the first command.
// Compiled with the SDK's lower optimisation level and without common subexpression elimination: the ROM keeps the
// loop unreduced (mul/mla, 0x18 in two registers) and loads the last record address twice.
#pragma optimization_level 2
#pragma opt_common_subs off
void SND_CommandInit(void) {
    s32 i;
    SndQueuedCommand *command;

    InitPXI();
    sndCommandQueue.freeList = sCommandArray;
    for (i = 0; i < 255; i++) {
        sCommandArray[i].next = &sCommandArray[i + 1];
    }
    sCommandArray[255].next = NULL;
    sndCommandQueue.freeTail = &sCommandArray[255];
    sndCommandQueue.reserveHead = NULL;
    sndCommandQueue.reserveTail = NULL;
    sndCommandQueue.sentCount = 0;
    sndCommandQueue.recvIndex = 0;
    sndCommandQueue.sendIndex = 0;
    sndCommandQueue.sentTag = 1;
    sndCommandQueue.finishedCount = 0;
    SNDi_SharedWork = &sndSharedWorkBuffer;
    SNDi_InitSharedWork(&sndSharedWorkBuffer);
    command = (SndQueuedCommand *)SND_AllocCommand(SND_COMMAND_BLOCK);
    if (command == NULL) {
        return;
    }
    command->command = SND_COMMAND_SHARED_WORK;
    command->arg[0] = (u32)SNDi_SharedWork;
    SND_PushCommand(command);
    SND_FlushCommand(SND_COMMAND_BLOCK);
}
#pragma opt_common_subs reset
#pragma optimization_level reset
