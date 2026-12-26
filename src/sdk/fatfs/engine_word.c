#include "global.h"
#include "types.h"
#include "sdk/fatfs/engine_word_api.h"


u32 FATFS_IsInitialized(void) {
    return fatfsInitialized;
}
