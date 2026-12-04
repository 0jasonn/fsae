#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "sdk/os/device_flags_api.h"
#include "sdk/os/dc_cache.h"
#include "sdk/os/os_interrupts.h"
#include "sdk/pxi/pxi_fifo.h"
#include "sdk/snd/snd_command.h"
#include "engine/sound/snd_seq.h"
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
    data_02129dac.freeList = data_0212a080;
    for (i = 0; i < 255; i++) {
        data_0212a080[i].next = &data_0212a080[i + 1];
    }
    data_0212a080[255].next = NULL;
    data_02129dac.freeTail = &data_0212a080[255];
    data_02129dac.reserveHead = NULL;
    data_02129dac.reserveTail = NULL;
    data_02129dac.sentCount = 0;
    data_02129dac.recvIndex = 0;
    data_02129dac.sendIndex = 0;
    data_02129dac.sentTag = 1;
    data_02129dac.finishedCount = 0;
    data_0212b8e0 = &data_02129e00;
    SNDi_InitSharedWork(&data_02129e00);
    command = (SndQueuedCommand *)SND_AllocCommand(SND_COMMAND_BLOCK);
    if (command == NULL) {
        return;
    }
    command->command = SND_COMMAND_SHARED_WORK;
    command->arg[0] = (u32)data_0212b8e0;
    SND_PushCommand(command);
    SND_FlushCommand(SND_COMMAND_BLOCK);
}
#pragma opt_common_subs reset
#pragma optimization_level reset
