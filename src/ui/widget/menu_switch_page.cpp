#include "engine/functions.h"
#include "ui/widget/uiobj_create.h"
#include "engine/gx_misc_api.h"
#include "ui/widget/menu_redraw.h"
#include "ui/widget/menu_update_backgrounds.h"
#include "ui/widget/menu.h"
#include "ui/widget/menu_release.h"
#include "ui/widget/ntpg_layout.h"

// TODO(headers): this declaration of RectObjPair_updateFlags differs from the shared one;
// see the header restructure report.
extern "C" void RectObjPair_updateFlags(void *obj, s32 value);
// TODO(headers): this declaration of RectObjPair_setValue differs from the shared one;
// see the header restructure report.
extern "C" void RectObjPair_setValue(void *obj, s32 value);

void Menu_SetBrightness(MenuWork *menu, s32 level);

extern "C" void Menu_SwitchPage(MenuWork *menu, const void *key, void *source, s32 reverse) {
    s32 i;
    s32 level;
    s32 offset;
    s32 j;
    void *resource;
    MenuWork *holder;

    for (i = 0; i < 13; i++) {
        level = i * 16 / 12;
        Menu_Redraw(menu);
        OS_WaitVBlankIntr();
        Menu_SetBrightness(menu, level);
        offset = 0;
        if (level > 6) {
            offset = ((level - 6) << 6) / 10;
        }
        if (reverse != 0) {
            offset = -offset;
        }
        Menu_UpdateBackgrounds(menu, (s16)offset);
    }

    Menu_ClearSlots(menu);
    *(s16 *)((u8 *)menu->scrollButtons + 0x1c) = 0;
    RectObjPair_updateFlags(menu->scrollButtons, 0);
    for (j = 0; j < 2; j++) {
        *(s16 *)((u8 *)menu->views[j] + 0x1a) = 0;
        RectObjPair_setValue(menu->views[j], 0);
    }
    Menu_Reset(menu);
    resource = ((NTPGSource *)source)->load(0x6e747067, (const char *)key);
    if (resource != NULL) {
        holder = menu;
        menu->sub.pageLayout = (s32)LobbyMsgObj_create(&holder);
        Layout_build((NTPGLayout *)menu->sub.pageLayout, &holder, (NTFileHeader *)resource, (NTPGSource *)source);
        *(u16 *)((u8 *)menu->sub.pageLayout + 0x1c) = 0xae;
        Menu_SetActive((MenuList *)&menu->sub.list, menu->sub.pageLayout);
        *(s16 *)((u8 *)menu->scrollButtons + 0x1c) =
            (*(s16 **)&menu->sub.list[4])[5];
        RectObjPair_updateFlags(menu->scrollButtons, menu->sub.viewTop);
        for (j = 0; j < 2; j++) {
            *(s16 *)((u8 *)menu->views[j] + 0x1a) =
                (*(s16 **)&menu->sub.list[4])[5];
            RectObjPair_setValue(menu->views[j], menu->sub.viewTop);
        }
    }

    OS_WaitVBlankIntr();
    Gx_loadPalette(*(u16 *)((u8 *)menu->sub.pageLayout + 0xc));
    i = 13;
    while (i > 0) {
        i--;
        level = i * 16 / 12;
        Menu_Redraw(menu);
        OS_WaitVBlankIntr();
        Menu_SetBrightness(menu, level);
        offset = 0;
        if (level > 6) {
            offset = -((level - 6) << 6) / 10;
        }
        if (reverse != 0) {
            offset = -offset;
        }
        Menu_UpdateBackgrounds(menu, (s16)offset);
    }
    if (menu->listCtrl->isListOpen == 0) {
        Gx_setBlendAlpha();
    }
}
