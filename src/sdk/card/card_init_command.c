#include "sdk/card/card.h"
#include "sdk/os/dc_cache.h"
#include "sdk/card/card_task.h"
#include "sdk/mi/mi_memory.h"

void CARDi_InitCommand(void) {
    u8 *commandArea = CARDi_CommandArea;
    CardTaskWork *resource = (CardTaskWork *)&cardi_common;
    u32 size = 0x60;

    resource->commandArea = commandArea;
    MIi_CpuClearFast(0, commandArea, size);
    DC_FlushRange(commandArea, size);
    PXI_SetFifoRecvCallback(0xb, CARDi_OnFifoRecv);
}
