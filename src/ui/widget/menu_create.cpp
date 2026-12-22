#include "engine/functions.h"
#include "global.h"
#include "ui/widget/menu.h"
#include "ui/widget/ctrl_init_api.h"
#include "ui/widget/ctrl_loadbg.h"
#include "ui/widget/ctrl_leaf_api.h"
#include "ui/widget/ctrl_wrap_api.h"
#include "ui/widget/ntpg_layout.h"
#include "ui/widget/pane.h"
#include "engine/narc_mount.h"
#include "ui/widget/uiobj_create.h"
#include "ui/widget/rect_links.h"
#include "ui/widget/rect_slot3_api.h"
#include "engine/rec_init_api.h"
#include "engine/gx_misc_api.h"

extern u8 data_02127110[];
extern u8 data_02127114[];
extern u8 data_02127120[];
extern u8 data_0212712c[];
extern u8 data_02127130[];
extern u8 data_02127150[];
extern u8 data_0212716c[];
extern const u16 data_020deff8[];
extern const u16 data_020deffc[];

// Menu_Create (0x020bc99c, provisional name): creates the menu: mounts the script and image archives, builds the two views and their item lists and loads the
// layout named by data_0212716c.
void Menu_Create(void *self, void *bufA, s32 bufB, s32 arg5, u16 arg6) {
    MenuWork *menu = (MenuWork *)self;
    void *pictures[3];
    MenuWrapper holder;
    void *items[2];
    MenuWrapper layoutHolder;
    MenuWrapper *layoutPtr;
    void *items2[2];
    s16 pos1[2];
    s16 pos2[2];
    s16 size1[2];
    s16 pos3[2];
    s16 pos4[2];
    s16 size2[2];

    func_020bdb34();
    menu->scriptMounted = NarcArchive_Mount(&menu->scriptArchive, data_02127110, (u8 *)bufA) != 0;
    Rec_setName((u8 *)menu + 0x40500, data_02127114);
    Rec_setName(menu->sub.unk_3f8, data_02127120);
    menu->imageMounted = NarcArchive_Mount(&menu->imageArchive, data_0212712c, (u8 *)bufB) != 0;
    Menu_SetTable(menu, (void *const *)arg5);
    Menu_InitPool((MenuPool *)menu->unk_0fc, (s32)Ctrl_lookupEntry((s32)data_02127130));

    holder.ptr = menu;
    Menu_SetWord((s32 *)menu->sub.unk_370, (s32)menu);
    Menu_SetWord18((MenuList *)menu->sub.unk_370, (s32)Ctrl_lookupEntry((s32)data_02127150));
    menu->sub.unk_380 = (u8 *)menu + 0x370;
    menu->sub.unk_384 = 0x100;
    menu->sub.unk_386 = 0x200;
    menu->sub.unk_37c = 0x100;
    menu->sub.unk_37e = 0x142;
    OamRing_ResetAll();

    menu->unk_340 = UiObj_bcde4_create(&holder);
    Ctrl_initA(menu->unk_340, menu);
    menu->unk_344 = UiObj_bcde4_create(&holder);
    Ctrl_initB(menu->unk_344, menu);
    Ctrl_loadBgResources();
    menu->unk_354 = RectSlot3_create(&holder);
    RectSlot3_setGeometry((RectSlot3 *)menu->unk_354, menu->unk_344, (s32)menu->unk_0f0);
    menu->views[0] = (MenuView *)RectObjLink3_create(&holder);
    pos1[0] = 0xf9;
    pos1[1] = 0x69;
    RectObjPair_initWithLinks((RectLinkPair *)menu->views[0], &holder, menu->unk_344, pos1, 0xae, 0xae, data_020deff8);
    items[0] = menu->unk_354;
    items[1] = menu->views[0];
    menu->unk_34c = RectObjLink2_create(&holder);
    size1[0] = 0x100;
    size1[1] = 0xc0;
    pos2[0] = 0;
    pos2[1] = 0;
    RectObjList_setItems(menu->unk_34c, &holder, items, 2, pos2, size1);
    Menu_LoadManual(menu, arg6);

    NTFileHeader *file = (NTFileHeader *)((NTPGSource *)menu->sub.unk_3f8)->load(0x6e747067, (const char *)data_0212716c);
    layoutHolder.ptr = menu;
    layoutPtr = &layoutHolder;
    menu->unk_35c = LobbyMsgObj_create(layoutPtr);
    Layout_build((NTPGLayout *)menu->unk_35c, layoutPtr, file, (NTPGSource *)menu->sub.unk_3f8);

    Pane **children = ((NTPGLayout *)menu->unk_35c)->root->children;
    s32 i;
    for (i = 0; i < 3; i++) {
        pictures[i] = children[i]->items;
    }
    menu->unk_358 = (MenuObj *)CtrlItem_create(layoutPtr);
    func_020ba0d0(menu->unk_358, layoutPtr, menu->unk_340, menu->unk_0f0, children[1]->sizeX, pictures,
                  menu->unk_0fc);
    menu->unk_360 = *(void **)((u8 *)menu->unk_358 + 0x94);
    menu->views[1] = (MenuView *)RectObjLink3_create(&holder);
    pos3[0] = 0xf9;
    pos3[1] = -13;
    RectObjPair_initWithLinks((RectLinkPair *)menu->views[1], &holder, menu->unk_340, pos3, 0x142, 0xae, data_020deffc);
    items2[0] = menu->unk_358;
    items2[1] = menu->views[1];
    menu->unk_350 = RectObjLink2_create(&holder);
    size2[0] = 0x100;
    size2[1] = 0xc0;
    pos4[0] = 0;
    pos4[1] = 0;
    RectObjList_setItems(menu->unk_350, &holder, items2, 2, pos4, size2);
    Gx_loadPalette(0x7fff);
    Menu_Init(menu);
    Ctrl_waitVBlank();
}
