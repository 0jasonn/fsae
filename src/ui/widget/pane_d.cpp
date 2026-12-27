#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/pane.h"
#include "ui/widget/pane_d_api.h"

// Release callback of a window part.

// Pane_releaseItemNoop(item, heap) (0x020b5ba4, provisional name): release callback of an item, does nothing
void Pane_releaseItemNoop(void *item, void *heap) {
}
