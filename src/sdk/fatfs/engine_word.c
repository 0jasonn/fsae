#include "global.h"
#include "types.h"
#include "sdk/fatfs/engine_word_api.h"

// Returns the flag that FATFS initialization sets when it is done.
u32 FATFS_IsInitialized(void) {
    return fatfsInitialized;
}
