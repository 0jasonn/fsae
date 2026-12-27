#include "engine/functions.h"
#include "ui/widget/ctrl_free_api.h"
#include "ui/widget/ctrl_free_virtual_api.h"
#include "engine/packed_set_api.h"
#include "ui/widget/menu.h"
#include "ui/widget/menu_release.h"
#include "engine/heap_vcall.h"

// Menu_releaseBlocks (0x020bc6c4): resets the menu, frees the blocks it holds (the two at +0x34c, then the ones at
// +0x348, +0x35c, +0x344 and +0x340, through a holder cell that starts with the menu pointer), frees the blocks at
// +0x14 and +0x10 on the menu heap, and runs the cleanup calls of the sub-objects. Returns the menu.
MenuWork *Menu_releaseBlocks(MenuWork *menu) {
    void *holder;
    s32 i;

    Menu_Reset(menu);
    holder = menu;
    for (i = 0; i < 2; i++) {
        ScrollIndicator_delete(&holder, menu->widgets[i]);
    }
    TocChapterList_delete(&holder, menu->itemList);
    Page_delete(&holder, menu->listLayout);
    ResPlayerPool_delete(&holder, menu->subObjPool);
    ResPlayerPool_delete(&holder, menu->mainObjPool);
    if (menu->imageArchiveFile != NULL) {
        NNS_FndFreeToAllocator(menu, menu->imageArchiveFile);
    }
    if (menu->scriptArchiveFile != NULL) {
        NNS_FndFreeToAllocator(menu, menu->scriptArchiveFile);
    }
    ResourceAccessor_baseDtor(&menu->sub.manualResources);
    ResourceAccessor_baseDtor(&menu->sub.commonResources);
    ((void (*)(void *))Menu_NoOp)(&menu->sub.list);
    ((void (*)(void *))Menu_NoOp2)(menu->soundPool);
    return menu;
}
