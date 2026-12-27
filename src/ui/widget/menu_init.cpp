#include "engine/functions.h"
#include "engine/menu_init.h"
#include "ui/widget/menu.h"

// Menu_InitState (0x020bc588): clears the state of a menu object (counters, lists, cells, the two embedded objects
// and the tables of pointers) and returns it
u8 *Menu_InitState(u8 *self) {
    MenuWork *menu = (MenuWork *)self;
    s32 i;
    s32 j;
    s32 k;

    menu->scriptArchiveFile = NULL;
    menu->imageArchiveFile = NULL;
    menu->scriptMounted = 0;
    menu->imageMounted = 0;
    Menu_ClearPair((u32 *)menu->soundPool);
    menu->mainObjPool = NULL;
    menu->subObjPool = NULL;
    menu->itemList = NULL;
    menu->titleBar = NULL;
    menu->listCtrl = NULL;
    menu->listLayout = NULL;
    menu->scrollButtons = NULL;
    Menu_ClearList(&menu->sub.list);
    menu->sub.pageLayout = NULL;
    menu->sub.keys.pressed = 0;
    menu->sub.keys.released = 0;
    menu->sub.keys.held = 0;
    Menu_ClearCells(&menu->sub.touchFilter);
    ArcResourceAccessor_ctor(&menu->sub.commonResources);
    ArcResourceAccessor_ctor(&menu->sub.manualResources);
    menu->sub.pageId = 0;
    menu->sub.dragStartY = 0;
    menu->sub.dragLastY = 0;
    menu->sub.dragDirection = 0;
    menu->sub.dragStartScroll = 0;
    menu->sub.dragTurnY = 0;
    menu->sub.flingVelocity = 0;
    menu->sub.state = 0;
    menu->sub.isDragging = 0;
    menu->sub.isFinished = 0;
    menu->sub.isDmaSet = 0;
    menu->sub.wasVBlankIntrOn = 0;
    menu->sub.flag624 = 0;
    for (i = 0; i < 3; i++) {
        menu->textSources[i] = NULL;
    }
    for (j = 0; j < 2; j++) {
        menu->widgets[j] = NULL;
    }
    for (k = 0; k < 2; k++) {
        menu->views[k] = NULL;
    }
    return self;
}
