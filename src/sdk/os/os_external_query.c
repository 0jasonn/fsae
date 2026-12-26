#include "sdk/os/os_boot.h"

// The return type is provisional. The entry forwards the platform result in r0.
s32 OSi_EnterNDmaCallback(void) {
    return OSi_EnterNDmaCallback_arm9i();
}
