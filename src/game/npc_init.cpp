#include "engine/functions.h"
#include "engine/misc.h"
#include "global.h"
#include "types.h"

// ClearNPC (0x0204f978): clears the 0xa0 bytes of the scene slot table (npcWorks)
void ClearNPC(void) {
    MIi_CpuClear16(0, npcWorks, sizeof(npcWorks));
}
