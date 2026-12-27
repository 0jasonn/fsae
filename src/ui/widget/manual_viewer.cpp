#include "ui/widget/menu_update_backgrounds.h"
#include "ui/widget/menu.h"
#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/ctrl_leaf_api.h"
#include "engine/fs_dirfile_api.h"
#include "ui/widget/default_dma_api.h"
#include "engine/menu_init.h"
#include "ui/widget/ctrl_free_api.h"
#include "ui/widget/ctrl_free_virtual_api.h"
#include "engine/packed_set_api.h"
#include "ui/widget/menu_release.h"
#include "engine/heap_vcall.h"
#include "ui/widget/rect_links.h"
#include "knife/app/twl.h"
#include "sdk/fx/stub_empty.h"
#include "sdk/gx/gx.h"
#include "ui/widget/ctrl_init_api.h"
#include "ui/widget/ctrl_loadbg.h"
#include "ui/widget/ctrl_wrap_api.h"
#include "ui/widget/ntpg_layout.h"
#include "ui/widget/pane.h"
#include "engine/narc_mount.h"
#include "ui/widget/uiobj_create.h"
#include "ui/widget/rect_slot3_api.h"
#include "engine/rec_init_api.h"
#include "engine/gx_misc_api.h"
#include "ui/widget/res_player_pool.h"
#include "ui/widget/rect_create_2.h"
#include "ui/widget/menu_direction_input.h"
#include "ui/widget/menu_redraw.h"
#include "ui/widget/menu_teardown_hardware.h"
#include "ui/widget/ctrl_scroll.h"
#include "ui/widget/menu_scroll.h"
#include "sdk/fx/fx.h"
#include "sdk/gx/g2.h"
#include "ui/widget/ctrl_flags.h"
#include "ui/widget/ctrl_select.h"
#include "sdk/gx/vram_bank_bits_api.h"
#include "sdk/gx/vram_group.h"
#include "sdk/os/os_owner_info.h"
#include "engine/sound/sndsys_api.h"
#include "sdk/tp/tp.h"

// The manual viewer (MenuWork, ui/widget/menu.h; the module name Menu_ is provisional): sets up the hardware, creates
// the views, runs the input loop with stylus, keys and the two scroll paths, switches pages and shuts down again.

// Provisional ring-buffer view. Split each write at the 0x100-row boundary.
void MenuList_writeRows(void *owner, const s16 *pos, MenuSpanCallback writeSpan) {
    MenuList *self = (MenuList *)owner;
    s16 start = self->viewTop;
    s16 end = self->drawnTop;
    s16 limit = self->drawnBottom;
    s16 lo;
    s16 hi;
    s32 mask;
    s32 index;
    s32 width;
    s32 span;

    if (end <= start) {
        hi = start + pos[1];
        s16 clippedEnd = end + pos[1];
        if (limit <= clippedEnd) {
            clippedEnd = limit;
        }
        lo = start + pos[0];
        if (clippedEnd <= lo) {
            clippedEnd = lo;
        }
        lo = clippedEnd;
    } else {
        lo = start + pos[0];
        hi = end + pos[0];
    }

    width = (s16)(hi - lo);
    mask = self->bufferHeight - 1;
    index = lo & mask;
    if (width <= 0) {
        return;
    }
    do {
        span = 0x100 - (index & 0xff);
        if (width <= span) {
            span = width;
        }
        writeSpan((u8 *)self->buffer + ((index * self->bufferWidth) * 2),
                  (index & 0xff) << 9, span << 9);
        width -= span;
        index = (index + span) & mask;
    } while (width > 0);
}

// MenuFile_get(id) (0x020bc51c, provisional name): the entry of id from Fs_GetDirFileOffset
void *MenuFile_get(s32 id) {
    return Fs_GetDirFileOffset((const void *)id);
}

extern s32 GXi_DmaId;

// Ctrl_isDefaultDmaSet() (0x020bc528, provisional name): reads the word GXi_DmaId. Returns 1 when it is 0..3, or 4..7
// (after subtracting 4), otherwise 0. The goto labels keep the branch shape of the original.
s32 Ctrl_isDefaultDmaSet(void) {
    s32 v = GXi_DmaId;
    s32 t = -1;

    if ((u32)v <= 3) {
        t = v;
    }
    if ((u32)t <= 3) {
        return 1;
    }
    if ((u32)v <= 3) {
        goto set_neg;
    }
    if ((u32)v <= 7) {
        v = v - 4;
        goto done;
    }
set_neg:
    v = -1;
done:
    return ((u32)v <= 3) ? 1 : 0;
}

// ManualTocPanel_getPageHeight(self) (0x020bc574, provisional name): 0x94 while the flag byte at +0xad is zero, otherwise 0
s32 ManualTocPanel_getPageHeight(void *obj) {
    ManualTocPanel *self = (ManualTocPanel *)obj;

    s32 value = 0x94;
    if (self->isListOpen != 0) {
        value = 0;
    }
    return value;
}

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

// ResPlayerPool_release is defined with no parameters (an empty function); the call here passes (block, holder), which it ignores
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
    NNS_FndFreeToAllocator(*(void **)holder, block);
}

// Block with one virtual slot: slot 0 is called with (block, holder). Declared only, never constructed, so no vtable
// is emitted here.
class CtrlVirtualBlock {
public:
    virtual void destroy(void *holder);
};

// Page_delete(holder, block) (0x020bc7b8, provisional name): does nothing for a NULL block; otherwise calls
// the first virtual of block with holder and frees the block from the heap at the first word of holder
void Page_delete(void *holder, void *block) {
    if (block == NULL) {
        return;
    }
    ((CtrlVirtualBlock *)block)->destroy(holder);
    NNS_FndFreeToAllocator(*(void **)holder, block);
}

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

// Block with one virtual slot: slot 0 is called with (block, holder). Declared only, never constructed, so no vtable
// is emitted here.
class CtrlVirtualBlockB {
public:
    virtual void destroy(void *holder);
};

// ScrollIndicator_delete(holder, block) (0x020bc818, provisional name): the same code as Page_delete, does nothing for a NULL block; otherwise calls
// the first virtual of block with holder and frees the block from the heap at the first word of holder
void ScrollIndicator_delete(void *holder, void *block) {
    if (block == NULL) {
        return;
    }
    ((CtrlVirtualBlockB *)block)->destroy(holder);
    NNS_FndFreeToAllocator(*(void **)holder, block);
}

// RectBufSet_init(self, arg1, sourceA, sourceB, arg5, arg6) (0x020bc84c, provisional name): initialises the set with
// Menu_setupHardware, makes scriptArchiveFile from sourceA (size 4) and imageArchiveFile from sourceB (size 0x20), then calls Menu_Create with
// scriptArchiveFile, imageArchiveFile rounded up to 0x20 and the two other arguments
void RectBufSet_init(MenuWork *self, void *arg1, void *sourceA, void *sourceB, s32 arg5, u16 arg6) {
    Menu_setupHardware(self, arg1);
    self->scriptArchiveFile = LoadBlzFile((const char *)sourceA, self, 4, NULL);
    self->imageArchiveFile = LoadBlzFile((const char *)sourceB, self, 0x20, NULL);
    Menu_Create(self, self->scriptArchiveFile, ((s32)self->imageArchiveFile + 0x1f) & ~0x1f, arg5, arg6);
}

extern "C" s32 func_0218a870(void);

// Copies the caller's 16-byte setup record, initializes the menu hardware state,
// and starts touch handling after preparing the menu's work subobject.
extern "C" void Menu_setupHardware(void *self, const void *param) {
    u8 *obj = (u8 *)self;
    u32 *dst = (u32 *)self;
    const u32 *src = (const u32 *)param;
    MenuWork *menu = (MenuWork *)self;
    s32 flag;
    s32 vblank;

    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    dst[3] = src[3];
    OS_Init();
    Stub_EmptyB();
    flag = (func_0218a870() != 0) ? 1 : 0;
    menu->sub.flag624 = (u8)flag;
    if ((flag & 0xff) == 0) {
        func_0218a860(1);
    }
    vblank = GX_VBlankIntr(1);
    menu->sub.wasVBlankIntrOn = (vblank != 0) ? 1 : 0;
    GX_Init();
    if (Ctrl_isDefaultDmaSet() == 0) {
        GX_SetDefaultDMA(3);
        menu->sub.isDmaSet = 1;
    }
    GX_DispOff();
    *(volatile u32 *)0x04001000 &= ~0x10000;
    Menu_ReadKeys(obj + 0x403a0);
    Menu_StartTouch(((MenuWork *)obj)->sub.touchFilter.samples);
    GX_VBlankIntr(1);
    Menu_ClearVram(menu);
}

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

// The create helpers allocate the record from the heap in the first word of holder, return NULL when the allocation
// fails and otherwise return the object initialised in place.

// Creates a ManualTocPanel.
void *ManualTocPanel_create(void *holder) {
    void *obj = NNS_FndAllocFromAllocator(*(void **)holder, 0xb0);
    if (obj == NULL) {
        goto null;
    }
    if (obj == NULL) {
        return obj;
    }
    return ManualTocPanel_init(obj);
null:
    return NULL;
}

// Creates a Page.
void *Page_create(void *holder) {
    void *obj = NNS_FndAllocFromAllocator(*(void **)holder, 0x20);
    if (obj == NULL) {
        goto null;
    }
    if (obj == NULL) {
        return obj;
    }
    return Page_init(obj);
null:
    return NULL;
}

// Creates a ScrollIndicator.
void *ScrollIndicator_create(void *holder) {
    void *obj = NNS_FndAllocFromAllocator(*(void **)holder, 0x24);
    if (obj == NULL) {
        goto null;
    }
    if (obj == NULL) {
        return obj;
    }
    return ScrollIndicator_init((ScrollIndicator *)obj);
null:
    return NULL;
}

// Creates a PageHeaderPanel.
void *PageHeaderPanel_create(void *holder) {
    void *obj = NNS_FndAllocFromAllocator(*(void **)holder, 0x24);
    if (obj == NULL) {
        goto null;
    }
    if (obj == NULL) {
        return obj;
    }
    return PageHeaderPanel_init(obj);
null:
    return NULL;
}

// Creates a ResPlayerPool.
void *ResPlayerPool_create(void *holder) {
    void *obj = NNS_FndAllocFromAllocator(*(void **)holder, 0x3034);
    if (obj == NULL) {
        goto null;
    }
    if (obj == NULL) {
        return obj;
    }
    return ResPlayerPool_init(obj);
null:
    return NULL;
}

// Menu_Run(MenuWork *) (0x020bce14): opening sequence (counter 16 down to 0), then the input loop that runs the
// state table of the menu (sub.state) until sub.isFinished is set, then the closing sequence
void Menu_Run(MenuWork *menu) {
    MenuInput input;
    s32 counter;
    s32 i;
    volatile u16 *lidReg;
    lidReg = (volatile u16 *)0x02ffffa8;

    OS_WaitVBlankIntr();
    GX_DispOn();
    *(u32 *)0x04001000 = *(u32 *)0x04001000 | 0x10000;
    counter = 0x11;
    do {
        counter--;
        Menu_Redraw(menu);
        OS_WaitVBlankIntr();
        Gx_setBrightnessPair((counter * 16) / 16);
        Menu_UpdateBackgrounds(menu, 0);
    } while (counter > 0);
    if (menu->sub.isFinished == 0) {
        do {
            Menu_ReadKeys(&menu->sub.keys);
            if ((((s32)(*lidReg & 0x8000)) >> 15) != 0) {
                PM_GoSleepMode(4, 0, 0);
            }
            ((MenuEvent *)&input)->kind = 0;
            ((MenuEvent *)&input)->value = 0;
            Touch_UpdateFilter(&menu->sub.touchFilter, &input);
            switch (menu->sub.state) {
            case 0:
                if (Menu_HandleInputB(menu, &input) != 0) {
                    break;
                }
                if (Menu_HandleInput(menu, &input) != 0) {
                    break;
                }
                if (Menu_HandleDrag(menu, &input) != 0) {
                    break;
                }
                if (Menu_HandleScrollKeys(menu) != 0) {
                    break;
                }
                Menu_DispatchKeys(menu);
                break;
            case 1:
                Menu_HandleInputB(menu, &input);
                break;
            case 2:
                Menu_HandleInput(menu, &input);
                break;
            case 3:
                Menu_HandleDrag(menu, &input);
                break;
            case 4:
                Menu_HandleScrollKeys(menu);
                break;
            }
            Menu_Redraw(menu);
            OS_WaitVBlankIntr();
            Menu_UpdateBackgrounds(menu, 0);
        } while (menu->sub.isFinished == 0);
    }
    for (i = 0; i < 0x11; i++) {
        Menu_Redraw(menu);
        OS_WaitVBlankIntr();
        Gx_setBrightnessPair((i * 16) / 16);
        Menu_UpdateBackgrounds(menu, 0);
    }
    Menu_teardownHardware(menu);
}

// Object with two virtual slots; slot 1 (offset 4) is called with two output pointers
class MenuVirtualObj {
public:
    virtual void slot0(void);
    virtual void slot1(void *a, void *b);
};

// Per frame redraw of the viewer: sounds, page scrolling and its arrows, button timers, table of contents and the
// widgets of both screens.
extern "C" void Menu_Redraw(MenuWork *menu) {
    u8 changed;
    s32 i;
    s32 value340;
    s32 value344;
    s16 outA[2];
    s16 outB[2];

    Menu_UpdatePool(menu->soundPool);
    changed = 0;
    if (MenuList_updateScroll(&menu->sub.list, &changed) != 0) {
        ScrollButton_setScroll(menu->scrollButtons, menu->sub.list.viewTop);
        for (i = 0; i < 2; i++) {
            ScrollIndicator_setScroll(menu->views[i], menu->sub.list.viewTop);
        }
    }
    if (changed != 0) {
        Menu_AcquirePoolEntry(menu->soundPool, 11, 128);
    }
    Menu_SyncScrollRect(&menu->sub.list);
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

void Menu_SetBlendLevel(MenuWork *menu, s32 level);

// Copies the changes to the screens: objects, table of contents scroll, the page on BG 3 of both screens at its scroll
// position; a nonzero offset shifts it sideways, with window 0 and blending on for the page switch.
extern "C" void Menu_UpdateBackgrounds(MenuWork *menu, s32 offset) {
    s32 zero;
    s32 y;
    s32 secondY;
    s16 scroll;
    MtxFx22 matrix;
    s16 first[2];
    s16 second[2];

    ResPlayerPool_flush(menu->mainObjPool);
    ResPlayerPool_flush(menu->subObjPool);
    ManualTocPanel_applyBgOffsets(menu->listCtrl);
    MTX_Identity22_(&matrix);
    scroll = menu->sub.list.viewTop;
    zero = 0;
    y = scroll - 0x12;
    G2x_SetBGyAffine_(0x04001030, &matrix, zero, zero, offset, y);
    secondY = y + 0xc0;
    G2x_SetBGyAffine_(0x04000030, &matrix, zero, zero, offset, secondY);
    if (offset == 0) {
        if (((*(volatile u32 *)0x04001000 & 0xe000) >> 13) != 0) {
            if (menu->listCtrl->isListOpen == 0) {
                *(volatile u32 *)0x04000000 &= ~0xe000;
            }
            *(volatile u32 *)0x04001000 &= ~0xe000;
        }
    } else {
        if (((*(volatile u32 *)0x04001000 & 0xe000) >> 13) == 0) {
            if (menu->listCtrl->isListOpen == 0) {
                *(volatile u32 *)0x04000000 = (*(volatile u32 *)0x04000000 & ~0xe000) | 0x2000;
            }
            *(volatile u32 *)0x04001000 = (*(volatile u32 *)0x04001000 & ~0xe000) | 0x2000;
        }
        Menu_SetBlendLevel(menu, offset);
    }
    first[0] = 0;
    first[1] = 0xae;
    MenuList_writeRows(&menu->sub.list, first, Menu_Bg3WriteA);
    second[0] = 0xae;
    second[1] = 0x142;
    MenuList_writeRows(&menu->sub.list, second, Menu_Bg3WriteB);
    menu->sub.list.drawnTop = menu->sub.list.viewTop;
    menu->sub.list.drawnBottom = menu->sub.list.viewBottom;
}

// Forward to the sub-screen and main-screen BG3 writers.

// Writes screen data to BG 3 of the sub screen.
void Menu_Bg3WriteA(void *source, s32 offset, s32 size) {
    GXS_LoadBG3Scr(source, offset, size);
}

// Writes screen data to BG 3 of the main screen.
void Menu_Bg3WriteB(void *source, s32 offset, s32 size) {
    GX_LoadBG3Scr(source, offset, size);
}

// Handles one input request: the event kind picks an action, then pressed sets the state and released clears it.
s32 Menu_HandleInput(MenuWork *menu, MenuInput *input) {
    MenuEvent event;
    s32 handled;

    handled = ManualTocPanel_handleInput(menu->listCtrl, &event, input);
    if (handled != 0) {
        switch (event.kind) {
        case 1:
            Menu_Finish(menu);
            break;
        case 2:
            Menu_UpdateView(menu, event.value == 1);
            break;
        case 3:
            Menu_Step(menu, event.value == 1);
            break;
        case 4:
        case 5:
            Menu_SetCursorPos(menu);
            break;
        }
        if (input->pressed != 0) {
            menu->sub.state = 2;
        }
    }
    if (input->released != 0) {
        menu->sub.state = 0;
        handled = 1;
    }
    return handled;
}

// Second input handler: kind 0 with pressed starts the timer block at 0xfc, kind 1 sets the active state, and released clears it.
s32 Menu_HandleInputB(MenuWork *menu, MenuInput *input) {
    MenuEventB event;
    s32 handled;

    if (menu->scrollButtons == NULL) {
        return 0;
    }
    handled = 0;
    if (ScrollButton_handleInput(menu->scrollButtons, &event, input) != 0) {
        handled = 1;
        switch (event.kind) {
        case 1:
            if (menu->sub.state != 1) {
                menu->sub.list.scrollStarted = 1;
                menu->sub.state = 1;
            }
            MenuList_scrollByKeys(&menu->sub.list, event.a, event.b);
            break;
        case 0:
            if (input->pressed != 0) {
                Menu_AcquirePoolEntry(menu->soundPool, 5, 0x80);
            }
            break;
        }
        if (input->released != 0) {
            menu->sub.state = 0;
        }
    }
    return handled;
}

static inline s32 MinS32(s32 a, s32 b) { return a <= b ? a : b; }
static inline s32 MaxS32(s32 a, s32 b) { return a > b ? a : b; }

// Menu_HandleDrag(menu, input) (0x020bd474): drags the item list with the stylus, throws it when the stylus is lifted and lets
// the throw run out. Returns 0 when there is nothing to scroll.
s32 Menu_HandleDrag(MenuWork *menu, const MenuInput *input) {
    s32 delta;
    s32 change;
    s16 direction;
    s32 velocity;

    if (menu->sub.list.layout == 0 ||
        Menu_IsOverflow(&menu->sub.list, (s32)input) == 0) {
        return 0;
    }

    if (input->pressed != 0) {
        menu->sub.isDragging = input->y < ManualTocPanel_getPageHeight(menu->listCtrl);
        if (menu->sub.isDragging != 0) {
            menu->sub.dragStartY = input->y;
            menu->sub.dragStartScroll = menu->sub.list.viewTop;
            menu->sub.dragLastY = menu->sub.dragStartY;
            menu->sub.dragDirection = 0;
            menu->sub.dragTurnY = menu->sub.dragStartY;
            Menu_ClearSlots(menu);
            menu->sub.state = 3;
            menu->sub.list.scrollStarted = 1;
            return 1;
        }
    }

    if (menu->sub.state != 3) {
        return 0;
    }

    if (menu->sub.isDragging != 0) {
        if (input->touching != 0) {
            s32 limit;
            s32 next;

            *(s16 *)&menu->sub.dragDeltas[2] = *(s16 *)&menu->sub.dragDeltas[1];
            *(s16 *)&menu->sub.dragDeltas[1] = *(s16 *)&menu->sub.dragDeltas[0];
            delta = input->y;
            menu->sub.dragDeltas[0] = delta - menu->sub.dragLastY;

            if (menu->sub.dragDeltas[0] != 0) {
                direction = menu->sub.dragDeltas[0] < 0 ? -1 : 1;
                if (menu->sub.dragDirection == 0) {
                    menu->sub.dragDirection = (s16)direction;
                    menu->sub.dragTurnY = (s16)delta;
                } else if (menu->sub.dragDirection != direction) {
                    change = delta - menu->sub.dragTurnY;
                    if (change < 0) {
                        change = -change;
                    }
                    if (change <= 3) {
                        delta = menu->sub.dragLastY;
                    } else {
                        menu->sub.dragDirection = (s16)direction;
                        menu->sub.dragStartY = menu->sub.dragTurnY +
                            (menu->sub.dragDeltas[0] < 0 ? -3 : 3);
                        menu->sub.dragStartScroll = menu->sub.list.viewTop;
                        menu->sub.dragTurnY = (s16)delta;
                        menu->sub.list.scrollStarted = 1;
                    }
                } else {
                    menu->sub.dragTurnY = (s16)delta;
                }
            }

            next = menu->sub.dragStartScroll +
                menu->sub.dragStartY - delta;
            limit = Menu_CountItems(&menu->sub.list) - 0x142;
            if (next < 0) {
                next = 0;
            }
            if (next <= limit) {
                limit = next;
            }
            menu->sub.list.targetTop = (s16)limit;
            menu->sub.dragLastY = input->y;
            return 1;
        }

        if (input->released != 0) {
            if (menu->sub.dragDeltas[0] != 0) {
                s32 i;
                s32 negative;
                s32 sum;
                s32 average;

                sum = 0;
                for (i = 0; i < 3; i++) {
                    sum += menu->sub.dragDeltas[i];
                }
                negative = sum < 0;
                if (sum < 0) {
                    sum = -sum;
                }
                average = MinS32(sum / 3, 10);
                if (negative != 0) {
                    average = -average;
                }
                menu->sub.flingVelocity = (s16)(average * 16);
            } else {
                menu->sub.flingVelocity = 0;
            }
        }
    }

    if (menu->sub.flingVelocity != 0) {
        s32 limit;
        s32 next;

        limit = Menu_CountItems(&menu->sub.list) - 0x142;
        velocity = menu->sub.flingVelocity;
        next = menu->sub.list.viewTop - velocity / 16;
        if (next < 0) {
            next = 0;
        }
        if (next <= limit) {
            limit = next;
        }
        menu->sub.list.targetTop = (s16)limit;

        s32 value = menu->sub.flingVelocity;
        s32 negative = value < 0;
        if (value < 0) {
            value = (s16)-value;
        }
        s32 magnitude = MaxS32(value - 7, 0);
        if (negative != 0) {
            magnitude = -magnitude;
        }
        menu->sub.flingVelocity = (s16)magnitude;
        if (menu->sub.list.viewTop == menu->sub.list.targetTop) {
            menu->sub.flingVelocity = 0;
        }
    }

    if (menu->sub.flingVelocity == 0) {
        menu->sub.state = 0;
    }
    return 1;
}

extern "C" {
void ScrollButton_setPressed(void *obj, u8 first, u8 second);
}

// Handle pressed or held vertical-scroll input; state names follow the provisional menu model.
extern "C" s32 Menu_HandleScrollKeys(MenuWork *menu) {
    u8 up;
    u8 down;
    s32 handled;
    s32 state;
    u16 keys;

    if (ManualTocPanel_isMoving(menu->listCtrl) != 0) {
        return 0;
    }

    state = menu->sub.state;
    up = 0;
    down = up;
    handled = up;
    if (state == 0) {
        keys = menu->sub.keys.pressed;
        if (keys & 0x40) {
            up = 1;
        } else if (keys & 0x80) {
            down = 1;
        }
        if (up != 0 || down != 0) {
            if (MenuList_scrollByKeys(&menu->sub.list, up, down) != 0) {
                menu->sub.state = 4;
                handled = 1;
                ScrollButton_setPressed(menu->scrollButtons, up, down);
                menu->sub.list.scrollStarted = 1;
            } else {
                Menu_AcquirePoolEntry(menu->soundPool, 5, 0x80);
            }
        }
    } else if (state == 4) {
        keys = menu->sub.keys.held;
        if (keys & 0x40) {
            up = 1;
        } else if (keys & 0x80) {
            down = 1;
        }
        if (up != 0 || down != 0) {
            handled = 1;
            MenuList_scrollByKeys(&menu->sub.list, up, down);
        } else {
            menu->sub.state = 0;
            ScrollButton_setPressed(menu->scrollButtons, 0, 0);
        }
    }
    return handled;
}

// Menu_DispatchKeys (0x020bd968): dispatches the key bits of the input word at sub+0x3a0 (0x20, 0x10, 0x04, 0x01,
// 0x08) to the menu actions. Returns 1 when an action ran, 0 when nothing was done.
s32 Menu_DispatchKeys(MenuWork *menu) {
    u8 step;
    s32 result;
    u16 keys;

    if (ManualTocPanel_isMoving(menu->listCtrl) != 0) {
        return 0;
    }
    result = 0;
    keys = menu->sub.keys.pressed;
    if (keys & 0x20) {
        if (ManualTocPanel_selectPrev(menu->listCtrl) != 0) {
            Menu_SetCursorPos(menu);
            result = 1;
        }
    } else if (keys & 0x10) {
        if (ManualTocPanel_selectNext(menu->listCtrl) != 0) {
            Menu_SetCursorPos(menu);
            result = 1;
        }
    } else if (keys & 0x4) {
        result = ManualTocPanel_tryToggleGuide(menu->listCtrl, &step);
        if (result != 0) {
            Menu_Step(menu, step);
        }
    } else if (keys & 0x1) {
        Menu_UpdateView(menu, ManualTocPanel_toggleList(menu->listCtrl));
        result = 1;
    } else if (keys & 0x8) {
        Menu_Finish(menu);
        result = 1;
    }
    return result;
}

// Steps the menu: a nonzero flag starts the menu sequence, otherwise the object at 0x358 is asked and an error
// result (-1) is returned as is. (The original returns the register left by Menu_Begin, so this is void.)
void Menu_Step(MenuWork *menu, s32 flag) {
    s32 result;

    if (flag != 0) {
        Menu_Begin(menu);
        return;
    }
    result = ManualTocPanel_getSelectedChapter(menu->listCtrl);
    if (result == -1) {
        return;
    }
    Menu_SetCursorPos(menu);
}

// Marks the menu as finished (the flag at sub+0x621) and tells the object at 0x358.
void Menu_Finish(MenuWork *menu) {
    ManualTocPanel_pressCloseButton(menu->listCtrl);
    menu->sub.isFinished = 1;
}

// Copies the three table pointers into the menu and points the sub-object at them.
void Menu_SetTable(MenuWork *menu, void *const *table) {
    s32 i;

    for (i = 0; i < 3; i++) {
        menu->textSources[i] = table[i];
    }
    menu->sub.list.textSources = menu->textSources;
}

// Clears video memory before the menu starts. The caller's menu argument is unused here.
void Menu_ClearVram(MenuWork *menu) {
    GX_SetBankForLCDC(0x1ff);
    MIi_CpuClearFast(0, (void *)0x6800000, 0xa4000);
    GX_DisableBankForLCDC();
    MIi_CpuClearFast(0xc0, (void *)0x7000000, 0x400);
    MIi_CpuClearFast(0, (void *)0x5000000, 0x400);
    MIi_CpuClearFast(0xc0, (void *)0x7000400, 0x400);
    MIi_CpuClearFast(0, (void *)0x5000400, 0x400);
}

#define REG16(addr) (*(volatile u16 *)(addr))
#define REG32(addr) (*(volatile u32 *)(addr))

extern "C" {
void GX_SetBankForOBJExtPltt(s32 banks);
void Menu_SetupDisplay(void);
}

// Sets up both screens for the viewer: graphics modes, VRAM banks, the four main BGs and the sub BG 3, OBJ, windows and
// master brightness 16.
extern "C" void Menu_SetupDisplay(void) {
    REG16(0x04000304) = REG16(0x04000304) & ~0x8000;
    GX_SetGraphicsMode(1, 3, 0);
    GXS_SetGraphicsMode(3);
    GX_SetBankForBG(3);
    REG32(0x04000000) = (REG32(0x04000000) & ~0x38000000) | 0x10000000;
    REG32(0x04000000) = (REG32(0x04000000) & ~0x07000000) | 0x03000000;
    REG16(0x04000008) = (u16)(REG16(0x04000008) & ~3);
    REG16(0x04000008) = (u16)(REG16(0x04000008) & (u16)~0x40);
    REG16(0x04000008) = (u16)((REG16(0x04000008) & 0x43) | 0xc000);
    REG16(0x0400000a) = (u16)((REG16(0x0400000a) & ~3) | 1);
    REG16(0x0400000a) = (u16)(REG16(0x0400000a) & (u16)~0x40);
    REG16(0x0400000a) = (u16)((REG16(0x0400000a) & 0x43) | 0xc400);
    REG16(0x0400000c) = (u16)((REG16(0x0400000c) & ~3) | 2);
    REG16(0x0400000c) = (u16)(REG16(0x0400000c) & (u16)~0x40);
    REG16(0x0400000c) = (u16)((REG16(0x0400000c) & 0x43) | 0x8800);
    REG16(0x0400000e) = (u16)((REG16(0x0400000e) & ~3) | 3);
    REG16(0x0400000e) = (u16)(REG16(0x0400000e) & (u16)~0x40);
    REG16(0x0400000e) = (u16)((REG16(0x0400000e) & 0x43) | 0x6000 | 0x84);
    GX_SetBankForSubBG(4);

    REG16(0x0400100e) = (u16)((REG16(0x0400100e) & ~3) | 0);
    REG16(0x0400100e) = (u16)(REG16(0x0400100e) & (u16)~0x40);
    REG16(0x0400100e) = (u16)((REG16(0x0400100e) & 0x43) | 0x6000 | 0x84);
    GX_SetBankForOBJ(0x10);
    REG32(0x04000000) = (REG32(0x04000000) & 0xffcfffef) | Ctrl_getConst();
    GX_SetBankForOBJExtPltt(0x20);
    GX_SetBankForSubOBJ(8);
    REG32(0x04001000) = (REG32(0x04001000) & 0xffcfffef) | Ctrl_getConst();
    GX_SetBankForSubOBJExtPltt(0x100);
    REG32(0x04000000) = (REG32(0x04000000) & ~0x1f00) | 0x1800;
    REG32(0x04001000) = (REG32(0x04001000) & ~0x1f00) | 0x1800;
    GXx_SetMasterBrightness_((void *)0x0400006c, 0x10);
    GXx_SetMasterBrightness_((void *)0x0400106c, 0x10);
    Gx_setBlendAlpha();
    REG16(0x04000048) = (u16)((REG16(0x04000048) & ~0x3f) | 0x28);
    REG16(0x0400004a) = (u16)((REG16(0x0400004a) & ~0x3f) | 0x37);
    REG16(0x04001048) = (u16)((REG16(0x04001048) & ~0x3f) | 0x28);
    REG16(0x0400104a) = (u16)((REG16(0x0400104a) & ~0x3f) | 0x37);
}

void Menu_SetBrightness(MenuWork *menu, s32 level);

// Changes the page: slides and fades the old one out, builds the 'ntpg' layout named key from source and slides and
// fades it in; reverse flips the direction.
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
    menu->scrollButtons->contentHeight = 0;
    ScrollButton_setScroll(menu->scrollButtons, 0);
    for (j = 0; j < 2; j++) {
        menu->views[j]->contentHeight = 0;
        ScrollIndicator_setScroll(menu->views[j], 0);
    }
    Menu_Reset(menu);
    resource = ((ResourceAccessor *)source)->find(0x6e747067, (const char *)key);
    if (resource != NULL) {
        holder = menu;
        menu->sub.pageLayout = (NTPGLayout *)Page_create(&holder);
        Layout_build(menu->sub.pageLayout, &holder, (NTFileHeader *)resource, (ResourceAccessor *)source);
        menu->sub.pageLayout->minHeight = 0xae;
        Menu_SetActive(&menu->sub.list, menu->sub.pageLayout);
        menu->scrollButtons->contentHeight =
            menu->sub.list.layout->height;
        ScrollButton_setScroll(menu->scrollButtons, menu->sub.list.viewTop);
        for (j = 0; j < 2; j++) {
            menu->views[j]->contentHeight =
                menu->sub.list.layout->height;
            ScrollIndicator_setScroll(menu->views[j], menu->sub.list.viewTop);
        }
    }

    OS_WaitVBlankIntr();
    Gx_loadPalette(menu->sub.pageLayout->backgroundColor);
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

// Ends the pending reset: when sub+0x39c is set, the object at 0x370 is reset and the flag is cleared.
void Menu_Reset(MenuWork *menu) {
    void *self;
    NTPGLayout *pending;

    pending = menu->sub.pageLayout;
    if (pending == NULL) {
        return;
    }
    self = menu;
    Page_delete(&self, pending);
    menu->sub.pageLayout = NULL;
    Menu_SetActive(&menu->sub.list, 0);
}

// Two-letter language codes ("ja", "en", ...) indexed by OsOwnerInfo.language
extern const u16 menuLangCodes[];
// The resource path "langs"
extern const char menuLangListName[];

// The archive resource objects embedded in the menu (vtable of arcResourceAccessorVtable). Only declared
// (never defined) so no vtable is emitted.
class ArcResource {
public:
    virtual void slot0() = 0;
    virtual void slot1() = 0;
    virtual void slot2() = 0;
    virtual void slot3() = 0;
    virtual void setLanguage(s32 lang) = 0;
    virtual void *mount(u32 tag, s32 lang, const char *path) = 0;
};

// The table Menu_FindLangTable finds in the "langs" resource
typedef struct LangEntry {
    u32 unk_00;
    const u16 *codes;
} LangEntry;

#pragma opt_common_subs off
// Picks the manual language (the console's one when lang is 0) and mounts the manual archive for it, falling back to
// the first language the archive lists
void Menu_LoadManual(MenuWork *menu, s32 lang) {
    OsOwnerInfo ownerInfo;
    LangEntry entry;

    if (lang == 0) {
        OS_GetOwnerInfoEx(&ownerInfo);
        lang = menuLangCodes[ownerInfo.language];
    }
    if (((ArcResource *)&menu->sub.manualResources)->mount(0x6e746d63, lang, (const char *)menuManualListName) == NULL) {
        Menu_FindLangTable(&entry, (void *)menuLangListName, &menu->sub.manualResources);
        lang = entry.codes[0];
    }
    ((ArcResource *)&menu->sub.manualResources)->setLanguage(lang);
    ((ArcResource *)&menu->sub.commonResources)->setLanguage(lang);
}

// Menu_Init (0x020be0c4): stores the result of TocChapterList_create in the menu and runs the setup calls; begins the menu
// when ManualTocPanel_getSelectedChapter reports -1, otherwise runs Menu_SetCursorPos.
void Menu_Init(MenuWork *menu) {
    MenuWork *ref;
    TocChapterList *list;

    ref = menu;
    list = (TocChapterList *)TocChapterList_create(&ref);
    menu->itemList = list;
    TocChapterList_load(list, menuManualListName, &menu->sub.manualResources, &ref);
    ManualTocPanel_setChapters(menu->listCtrl, menu->itemList);
    if (ManualTocPanel_getSelectedChapter(menu->listCtrl) != -1) {
        Menu_SetCursorPos(menu);
    } else {
        Menu_Begin(menu);
    }
}

// Creates an empty TocChapterList.
void *TocChapterList_create(void *holder) {
    void *obj = NNS_FndAllocFromAllocator(*(void **)holder, 0x8);
    if (obj == NULL) {
        goto null;
    }
    if (obj == NULL) {
        return obj;
    }
    return TocChapterList_clear(obj);
null:
    return NULL;
}

// Shows the page selected in the table of contents: the sub page, or the page of the chapter itself when no sub page is
// selected. Its id is (chapter + 1) << 16 | (sub page + 1).
void Menu_SetCursorPos(MenuWork *menu) {
    s32 row;
    s32 column;
    u32 packed;
    TocChapter *entry;
    void **table;
    const void *data;
    s32 moved;

    row = ManualTocPanel_getSelectedChapter(menu->listCtrl);
    column = ManualTocPanel_getSelectedSubPage(menu->listCtrl);
    entry = &menu->itemList->items[(s16)row];
    if (column == -1) {
        data = entry->pageName;
    } else {
        table = entry->subPageNames;
        data = table[ManualTocPanel_getSelectedSubPage(menu->listCtrl)];
    }
    packed = (u32)(row + 1) << 16 | (u32)(column + 1);
    moved = (s32)menu->sub.pageId > (s32)packed;
    Menu_SwitchPage(menu, data, &menu->sub.manualResources, moved);
    PageHeaderPanel_setText(menu->titleBar, (s32)entry->heading, (u16)row);
    menu->sub.pageId = packed;
}

// Shows the guide page, sets its title and marks that no chapter page is shown.
void Menu_Begin(MenuWork *menu) {
    s32 position;

    Menu_SwitchPage(menu, menuGuidePageName, &menu->sub.commonResources, 1);
    position = MenuList_getPageName(&menu->sub.list);
    PageHeaderPanel_setText(menu->titleBar, position, 0xffff);
    menu->sub.pageId = 0;
}

// Stops touch sampling and audio, turns the display off, then releases any menu-owned
// resources. The flags are confirmed at menu offsets 0x40622..0x40624.
extern "C" void Menu_teardownHardware(MenuWork *menu) {
    s32 dma = 4;

    TP_RequestAutoSamplingStopAsync();
    TP_WaitBusy(dma);
    TP_CheckError(dma);
    NNS_SndStopSoundAll();
    GX_DispOff();
    *(volatile u32 *)0x04001000 &= ~0x00010000;
    if (menu->sub.isDmaSet != 0) {
        GX_SetDefaultDMA(-1);
    }
    GX_Init();
    if (menu->sub.wasVBlankIntrOn != 0) {
        GX_VBlankIntr(1);
    }
    if (menu->sub.flag624 == 0) {
        func_0218a860(0);
    }
    if (menu->scriptMounted != 0) {
        Fs_ReleaseArchive(&menu->scriptArchive);
    }
    if (menu->imageMounted != 0) {
        Fs_ReleaseArchive(&menu->imageArchive);
    }
}
