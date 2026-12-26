#include "global.h"
#include "types.h"
#include "sdk/fatfs/engine_romword_api.h"


u32 FATFS_GetArcnameList(void) {
    return fatfsArcnameListPtr;
}
