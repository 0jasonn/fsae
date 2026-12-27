#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/ctrl_free_virtual_api.h"
#include "engine/heap_vcall.h"

// ctrl_free_virtual_2: function ScrollIndicator_delete (0x020bc818), provisional name, the same code as Page_delete.


// Block with one virtual slot: slot 0 is called with (block, holder). Declared only, never constructed, so no vtable
// is emitted here.
class CtrlVirtualBlockB {
public:
    virtual void destroy(void *holder);
};

// ScrollIndicator_delete(holder, block) (0x020bc818, provisional name): does nothing for a NULL block; otherwise calls
// the first virtual of block with holder and frees the block from the heap at the first word of holder
void ScrollIndicator_delete(void *holder, void *block) {
    if (block == NULL) {
        return;
    }
    ((CtrlVirtualBlockB *)block)->destroy(holder);
    NNS_FndFreeToAllocator(*(void **)holder, block);
}
