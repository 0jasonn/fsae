#include "sdk/mi/mi_dma.h"
#include "sdk/os/os_init.h"

// OSi_InitCommon calls this platform entry after CARD_Init.
void MI_InitWramManager(void) {
    MIi_InitWramManager_arm9i();
}
