#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/ctrl_free_api.h"
#include "engine/heap_vcall.h"

// ctrl_free_2: function TocChapterList_delete (0x020bc7ec), provisional name.

extern "C" void TocChapterList_release(void *self, void *holder);

// TocChapterList_delete(holder, block) (0x020bc7ec, provisional name): does nothing for a NULL block; otherwise frees the
// items of block with TocChapterList_release(block, holder) and frees the block from the heap at the first word of holder
void TocChapterList_delete(void *holder, void *block) {
    if (block == NULL) {
        return;
    }
    TocChapterList_release(block, holder);
    NNS_FndFreeToAllocator(*(void **)holder, block);
}
