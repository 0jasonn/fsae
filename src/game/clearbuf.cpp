#include "engine/functions.h"
#include "game/clearbuf.h"
#include "global.h"
#include "types.h"
#include "game/zmem.h"

// Functions in this file (provisional names, original functions are ClearWorkBuffer):
//   ClearWorkBuffer -> ClearWorkBuffer


// Clears the 0x2800 bytes of the work buffer (tail call of the clear helper).
void ClearWorkBuffer(void) {
    MemClearFast(zmemHeap, 0x2800);
}
