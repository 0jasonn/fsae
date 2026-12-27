#include "global.h"
#include "types.h"
#include "sdk/fatfs/engine_romword_api.h"

// Returns the address of the archive name list that FATFS initialization passes to the driver.
u32 FATFS_GetArcnameList(void) {
    return fatfsArcnameListPtr;
}
