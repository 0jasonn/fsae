#include "sdk/card/card.h"

void CARDi_WaitAsync(void) {
    CARDi_WaitForTask(&cardi_common, 0, 0, 0);
}
