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

extern u8 menuScriptArchiveName[];
extern u8 menuScriptArcPath[];
extern u8 menuGpArcPath[];
extern u8 menuImageArchiveName[];
extern u8 menuSoundDataPath[];
extern u8 menuWallpaperPath[];
extern u8 menuUiTextLayoutName[];
extern const u16 menuSubScrollArrowCells[];
extern const u16 menuMainScrollArrowCells[];

// Menu_Create (0x020bc99c, provisional name): creates the menu: mounts the script and image archives, builds the two views and their item lists and loads the
// layout named by menuUiTextLayoutName.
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

    Menu_SetupDisplay();
    menu->scriptMounted = NarcArchive_Mount(&menu->scriptArchive, menuScriptArchiveName, (u8 *)bufA) != 0;
    ArcResourceAccessor_attach(&menu->sub.manualResources, menuScriptArcPath);
    ArcResourceAccessor_attach(&menu->sub.commonResources, menuGpArcPath);
    menu->imageMounted = NarcArchive_Mount(&menu->imageArchive, menuImageArchiveName, (u8 *)bufB) != 0;
    Menu_SetTable(menu, (void *const *)arg5);
    Menu_InitPool((MenuPool *)menu->soundPool, (s32)MenuFile_get((s32)menuSoundDataPath));

    holder.ptr = menu;
    Menu_SetWord((s32 *)&menu->sub.list, (s32)menu);
    Menu_SetWord18(&menu->sub.list, (s32)MenuFile_get((s32)menuWallpaperPath));
    menu->sub.list.buffer = (u8 *)menu + 0x370;
    menu->sub.list.bufferWidth = 0x100;
    menu->sub.list.bufferHeight = 0x200;
    menu->sub.list.viewWidth = 0x100;
    menu->sub.list.viewHeight = 0x142;
    OamRing_ResetAll();

    menu->mainObjPool = ResPlayerPool_create(&holder);
    ResPlayerPool_setupMain(menu->mainObjPool, menu);
    menu->subObjPool = ResPlayerPool_create(&holder);
    ResPlayerPool_setupSub(menu->subObjPool, menu);
    Ctrl_loadBgResources();
    menu->titleBar = PageHeaderPanel_create(&holder);
    PageHeaderPanel_setup((PageHeaderPanel *)menu->titleBar, menu->subObjPool, (s32)menu->textSources);
    menu->views[0] = (ScrollIndicator *)ScrollIndicator_create(&holder);
    pos1[0] = 0xf9;
    pos1[1] = 0x69;
    ScrollIndicator_setup(menu->views[0], &holder, menu->subObjPool, pos1, 0xae, 0xae, menuSubScrollArrowCells);
    items[0] = menu->titleBar;
    items[1] = menu->views[0];
    menu->subWidgets = UIPanel_create(&holder);
    size1[0] = 0x100;
    size1[1] = 0xc0;
    pos2[0] = 0;
    pos2[1] = 0;
    UIPanel_setChildren(menu->subWidgets, &holder, items, 2, pos2, size1);
    Menu_LoadManual(menu, arg6);

    NTFileHeader *file = (NTFileHeader *)((ResourceAccessor *)&menu->sub.commonResources)->find(0x6e747067, (const char *)menuUiTextLayoutName);
    layoutHolder.ptr = menu;
    layoutPtr = &layoutHolder;
    menu->listLayout = (NTPGLayout *)Page_create(layoutPtr);
    Layout_build(menu->listLayout, layoutPtr, file, (ResourceAccessor *)&menu->sub.commonResources);

    Pane **children = menu->listLayout->root->children;
    s32 i;
    for (i = 0; i < 3; i++) {
        pictures[i] = children[i]->items;
    }
    menu->listCtrl = (ManualTocPanel *)ManualTocPanel_create(layoutPtr);
    ManualTocPanel_setup(menu->listCtrl, layoutPtr, menu->mainObjPool, menu->textSources, children[1]->sizeX, pictures,
                  menu->soundPool);
    menu->scrollButtons = menu->listCtrl->scrollButtons;
    menu->views[1] = (ScrollIndicator *)ScrollIndicator_create(&holder);
    pos3[0] = 0xf9;
    pos3[1] = -13;
    ScrollIndicator_setup(menu->views[1], &holder, menu->mainObjPool, pos3, 0x142, 0xae, menuMainScrollArrowCells);
    items2[0] = menu->listCtrl;
    items2[1] = menu->views[1];
    menu->mainWidgets = UIPanel_create(&holder);
    size2[0] = 0x100;
    size2[1] = 0xc0;
    pos4[0] = 0;
    pos4[1] = 0;
    UIPanel_setChildren(menu->mainWidgets, &holder, items2, 2, pos4, size2);
    Gx_loadPalette(0x7fff);
    Menu_Init(menu);
    Ctrl_waitVBlank();
}
