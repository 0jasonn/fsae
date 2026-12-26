#include "engine/functions.h"
#include "ui/widget/menu_redraw.h"
#include "ui/widget/ctrl_scroll.h"
#include "ui/widget/menu.h"

// Object with two virtual slots; slot 1 (offset 4) is called with two output pointers
class MenuVirtualObj {
public:
    virtual void slot0(void);
    virtual void slot1(void *a, void *b);
};

extern "C" void Menu_Redraw(MenuWork *menu) {
    u8 changed;
    s32 i;
    s32 value340;
    s32 value344;
    s16 outA[2];
    s16 outB[2];

    Menu_UpdatePool((u8 *)menu + 0xfc);
    changed = 0;
    if (MenuList_updateScroll(&menu->sub.list, &changed) != 0) {
        ScrollButton_setScroll(menu->scrollButtons, menu->sub.list.viewTop);
        for (i = 0; i < 2; i++) {
            ScrollIndicator_setScroll(menu->views[i], menu->sub.list.viewTop);
        }
    }
    if (changed != 0) {
        Menu_AcquirePoolEntry((u8 *)menu + 0xfc, 11, 128);
    }
    Menu_SyncScrollRect((u8 *)menu + 0x40370);
    DC_FlushRange((u8 *)menu + 0x370, 0x40000);
    value340 = (s32)menu->mainObjPool;
    value344 = (s32)menu->subObjPool;
    ScrollButton_countDown(menu->scrollButtons);
    ScrollIndicator_updateArrows(menu->views[0], menu->subObjPool);
    ScrollIndicator_updateArrows(menu->views[1], menu->mainObjPool);
    ManualTocPanel_animate(menu->listCtrl);
    outA[0] = 0;
    outA[1] = 0;
    ((MenuVirtualObj *)menu->subWidgets)->slot1(&value344, outA);
    outB[0] = 0;
    outB[1] = 0;
    ((MenuVirtualObj *)menu->mainWidgets)->slot1(&value340, outB);
}
