#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/lobby.h"
#include "engine/heap_vcall.h"
#include "ui/widget/ntpg_layout.h"

// Functions in this file (no original names, provisional names from what they do):
//   Page_init (Page_init), Page_release (Page_release), Page_freeBlock (Page_freeBlock)

// Page_init(self) (0x020b4e60, provisional name): sets the vtable of the page and clears its fields
extern "C" void Page_init(void *self);
void Page_init(void *self) {
    NTPGLayout *page;

    page = (NTPGLayout *)self;
    page->vtable = pageVtable;
    page->root = NULL;
    page->width = 0;
    page->height = 0;
    page->resourceCount = 0;
    page->resources = NULL;
    page->minHeight = 0;
}

// Page_release(obj, heap) (0x020b4e8c, provisional name): releases the pane tree and the resources of a page
void Page_release(void *obj, void *heap) {
    NTPGLayout *page = (NTPGLayout *)obj;
    Page_releasePane(heap, page->root);
    Page_freeBlock(heap, page->resources);
}

// Page_freeBlock(heap, block) (0x020b4eb4, provisional name): frees the block when it is not NULL
void Page_freeBlock(void *heap, void *block) {
    if (block == NULL) {
        return;
    }
    NNS_FndFreeToAllocator(*(void **)heap, block);
}

namespace {
class LobbyReleasable {
public:
    virtual void slot0(void) = 0;
    virtual void release(void *holder) = 0;
};
}

// Release the object through its second vtable slot, then free its storage.
void Page_releasePane(void *holder, void *obj) {
    if (obj == NULL) {
        return;
    }
    ((LobbyReleasable *)obj)->release(holder);
    NNS_FndFreeToAllocator(*(void **)holder, obj);
}
