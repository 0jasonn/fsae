#include "engine/functions.h"
#include "engine/misc.h"
#include "global.h"
#include "types.h"

// ClearNPC (0x0204f978): clears the 0xa0 bytes of the scene slot table (data_02134d30)
void ClearNPC(void) {
    MIi_CpuClear16(0, data_02134d30, sizeof(data_02134d30));
}
