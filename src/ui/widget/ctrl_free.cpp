#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/ctrl_free_api.h"
#include "engine/heap_vcall.h"

// ctrl_free: functions ResPlayerPool_delete (0x020bc78c) and Ctrl_freeVirtualBlock (0x020bc7b8), provisional names.

// ResPlayerPool_release is declared with no parameters in src/engine/ctrl_leaf.cpp; the call here passes (block, holder) and it ignores them
extern "C" void ResPlayerPool_release(void *block, void *holder);

// Holder of a block: the heap pointer is the first word
typedef void (*CtrlBlockFn)(void *block, void *holder);
#define CTRL_BLOCK_SLOT0(obj) (((CtrlBlockFn *)(*(void **)(obj)))[0])

// ResPlayerPool_delete(holder, block) (0x020bc78c, provisional name): does nothing for a NULL block; otherwise calls the
// hook ResPlayerPool_release with (block, holder) and frees the block from the heap at the first word of holder
void ResPlayerPool_delete(void *holder, void *block) {
    if (block == NULL) {
        return;
    }
    ResPlayerPool_release(block, holder);
    Heap_VirtualFree(*(void **)holder, block);
}
