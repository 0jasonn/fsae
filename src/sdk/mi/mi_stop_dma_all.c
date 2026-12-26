#include "sdk/mi/mi_dma.h"

// Stops all four DMA channels.
void MI_StopAllDma(void) {
    MI_StopDma(0);
    MI_StopDma(1);
    MI_StopDma(2);
    MI_StopDma(3);
}
