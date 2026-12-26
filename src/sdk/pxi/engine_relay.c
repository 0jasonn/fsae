#include "global.h"
#include "types.h"
#include "sdk/pxi/pxi_fifo.h"

// Tail call to PXI_InitFifo (src/sdk/pxi/pxi_init.c). Every caller passes no arguments.
void PXI_Init(void) {
    PXI_InitFifo();
}
