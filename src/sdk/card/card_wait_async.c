#include "sdk/card/card.h"

// Waits until no card task is running.
void CARDi_WaitAsync(void) {
    CARDi_WaitForTask(&cardi_common, 0, 0, 0);
}
