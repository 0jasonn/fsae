#ifndef UI_WIDGET_MENU_H
#define UI_WIDGET_MENU_H

#include "engine/functions.h"
#include "engine/heap_vcall.h"
#include "sdk/snd/snd_command.h"  // TwlSDK SND command API (and OS_InitMutex)
#include "sdk/tp/tp.h"
#include "global.h"
#include "engine/narc_mount.h"
#include "sdk/gx/gx_vramcnt.h"
#include "ui/widget/ui_element.h"
#include "ui/widget/menu_pool.h"
#include "ui/widget/ntpg_layout.h"
#include "engine/arc_resource_accessor.h"

// Provisional module name for the unnamed UI state code at 0x020bcd34 onward (a guess from the state table and the
// touch input handling; not confirmed against the debug names).

// Object with a virtual check in vtable slot 0. NNS_FndAllocFromAllocator(heap, size) calls it: it is the allocation of a heap.
struct MenuChecker {
    virtual s32 Check(s32 id);
};

// Input record passed to the menu update (bytes 5 and 6 are request flags).
typedef struct MenuInput {
    /* 00 */ s16 x;
    /* 02 */ s16 y;
    /* 04 */ u8 touching; // the pen is down
    /* 05 */ u8 pressed; // it was put down in this frame
    /* 06 */ u8 released; // it was lifted in this frame
} MenuInput;

// Event filled in by ManualTocPanel_handleInput: a kind and a value.
typedef struct MenuEvent {
    /* 00 */ u16 kind;
    /* 02 */ u16 value;
} MenuEvent;

// Event filled in by ScrollButton_handleInput: a kind and two bytes.
typedef struct MenuEventB {
    /* 00 */ u16 kind;
    /* 02 */ u8 a;
    /* 03 */ u8 b;
} MenuEventB;

// Keys of one frame: the keys just pressed, the keys just released and the keys held.
typedef struct MenuKeys {
    u16 pressed;
    u16 released;
    u16 held;
} MenuKeys;

// A list-like object (scroll state). Offsets are from the original code.
typedef struct MenuList {
    /* 00 */ u32 menu;
    /* 04 */ NTPGLayout *layout; // the page (Menu_SetActive), NULL when nothing is shown
    /* 08 */ void *textSources;
    /* 0c */ s16 viewWidth;
    /* 0e */ s16 viewHeight;
    /* 10 */ void *buffer;
    /* 14 */ s16 bufferWidth;
    /* 16 */ s16 bufferHeight;
    /* 18 */ u32 backgroundMap;
    /* 1c */ s16 viewTop;
    /* 1e */ s16 viewBottom;
    /* 20 */ s16 drawnTop;
    /* 22 */ s16 drawnBottom;
    /* 24 */ s16 targetTop;
    /* 26 */ s16 tickTop;
    /* 28 */ u8 scrollStarted;
} MenuList;

// Touch state filter of the menu: the auto-sampling ring buffer of nine samples, the debounce counters and the last valid
// point (Touch_UpdateFilter)
typedef struct TouchFilter {
    /* 00 */ TpSample samples[9];
    /* 48 */ u8 touchCount;   // consecutive samples with touch (saturates at 3)
    /* 49 */ u8 releaseCount; // consecutive samples without touch (saturates at 3)
    /* 4a */ u8 touching;     // debounced touch state
    /* 4b */ u8 unk_4b;
    /* 4c */ u16 lastX;
    /* 4e */ u16 lastY;
} TouchFilter;

// Sub-object at 0x40000 of the menu object. Each field is placed by its comment offset (checked with probes).
typedef struct MenuSub {
    /* 000 */ u8 unk_000[0x370];
    /* 370 */ MenuList list; // the scrolled page
    /* 39c */ NTPGLayout *pageLayout; // the shown page, released by Menu_Reset
    /* 3a0 */ MenuKeys keys;
    /* 3a6 */ TouchFilter touchFilter;
    /* 3f6 */ u8 unk_3f6[2];
    /* 3f8 */ ArcResourceAccessor commonResources; // files of the script archive below menuGpArcPath
    /* 500 */ ArcResourceAccessor manualResources; // files of the script archive below menuScriptArcPath
    /* 608 */ s32 pageId;
    /* 60c */ s16 dragStartY; // pen y that the drag is measured from
    /* 60e */ s16 dragLastY;
    /* 610 */ s16 dragDirection; // -1 or 1 once the pen has moved
    /* 612 */ s16 dragStartScroll;
    /* 614 */ s16 dragTurnY; // farthest pen y in the drag direction
    /* 616 */ s16 dragDeltas[3]; // last pen y deltas
    /* 61c */ s16 flingVelocity; // fling velocity (1/16 pixel)
    /* 61e */ s16 state; // 0 = idle, 1 = active, 2 = set by pressed, 4 = scrolling (provisional)
    /* 620 */ u8 isDragging;
    /* 621 */ u8 isFinished; // set by Menu_Finish
    /* 622 */ u8 isDmaSet; // hardware teardown flags
    /* 623 */ u8 wasVBlankIntrOn;
    /* 624 */ u8 flag624;
} MenuSub;


// The menu object.
typedef struct MenuWork {
    /* 000 */ MenuChecker *checker;
    /* 004 */ u8 unk_004[0x10 - 0x004];
    /* 010 */ void *scriptArchiveFile; // mounted as scriptArchive
    /* 014 */ void *imageArchiveFile;  // mounted as imageArchive, not aligned
    /* 018 */ NarcArchive scriptArchive;
    /* 080 */ u8 scriptMounted;
    /* 084 */ NarcArchive imageArchive;
    /* 0ec */ u8 imageMounted;
    /* 0f0 */ void *textSources[3];
    /* 0fc */ u8 soundPool[0x340 - 0x0fc];
    /* 340 */ void *mainObjPool;
    /* 344 */ void *subObjPool;
    /* 348 */ TocChapterList *itemList;
    /* 34c */ union {
        void *widgets[2];
        struct {
            void *subWidgets;
            void *mainWidgets;
        };
    };
    /* 354 */ void *titleBar;
    /* 358 */ ManualTocPanel *listCtrl;
    /* 35c */ NTPGLayout *listLayout;
    /* 360 */ ScrollButton *scrollButtons;
    /* 364 */ union {
        ScrollIndicator *views[2];
        struct {
            ScrollIndicator *subScrollArrows;
            ScrollIndicator *mainScrollArrows;
        };
    };
    /* 36c */ u8 unk_36c[0x40000 - 0x36c];
    /* 40000 */ MenuSub sub;
} MenuWork;

extern u8 menuGuidePageName[];

// Wrapper object whose first word is a menu pointer (used by Menu_RunFromWrapper).
typedef struct MenuWrapper {
    MenuWork *ptr;
} MenuWrapper;

// One entry of the 16-entry pool at +0xb4 of the pool object (entries are 0x18 bytes apart). The id is -1 when free.
typedef struct MenuPoolEntry {
    /* 00 */ u32 handle; // object cleared by NNS_SndHandleInit (its nonzero value marks the entry as in use)
    /* 04 */ s32 id;
    /* 08 */ u32 unk_08;
    /* 0c */ u32 unk_0c;
    /* 10 */ u8 unk_10[8];
} MenuPoolEntry;

// The pool object: a count at +8, the entries at +0xb4, and a current index at +0x240.
typedef struct MenuPool {
    /* 00 */ s32 ready; // set to 1 by Menu_InitPool, tested by Menu_UpdatePool
    /* 04 */ u8 unk_04[0x8 - 0x4];
    /* 08 */ s32 count;
    /* 0c */ s32 unk_0c;
    /* 10 */ u8 archive[0xb4 - 0x10];
    /* 0b4 */ MenuPoolEntry entries[16];
    /* 234 */ u8 unk_234[0x240 - 0x234];
    /* 240 */ s32 current;
} MenuPool;

// State copied from a list by Menu_CopyViewState: a rectangle (filled by Menu_GetRect), then fields at +0x10..+0x1c.
typedef struct MenuViewState {
    /* 00 */ s16 rect[4];
    /* 08 */ s16 fill[4]; // second rectangle, set by Menu_SyncScrollRect
    /* 10 */ void *buffer;
    /* 14 */ s16 bufferWidth;
    /* 16 */ s16 bufferHeight;
    /* 18 */ void *textSources;
    /* 1c */ NTPGLayout *layout;
    /* 20 */ u32 unk_20;
} MenuViewState;

extern "C" {
s32 ManualTocPanel_handleInput(void *obj, MenuEvent *event, MenuInput *input);
extern u8 menuManualListName[]; // the resource path "manual"
void Menu_LoadManual(MenuWork *menu, s32 lang);
void Menu_InitPool(MenuPool *pool, s32 value);
void Menu_Init(MenuWork *menu);
void ManualTocPanel_setup(void *item, void *holder, void *view, void *table, s16 count, void **pictures, void *pool);
s32 ScrollButton_handleInput(void *obj, MenuEventB *event, const MenuInput *input);
s32 ManualTocPanel_getSelectedChapter(void *obj);
s32 ManualTocPanel_getSelectedSubPage(void *obj);
void ManualTocPanel_pressCloseButton(void *obj);
void Gx_setBrightnessPair(s32 value);
void PageHeaderPanel_setText(void *obj, s32 a, s32 b);
void Menu_SwitchPage(MenuWork *menu, const void *data, void *obj, s32 flag);
s32 MenuList_getPageName(MenuList *list);
s32 MenuList_scrollByKeys(void *obj, u8 a, u8 b);
void Menu_Finish(MenuWork *menu);
void Menu_UpdateView(MenuWork *menu, s32 flag);
void Menu_Step(MenuWork *menu, s32 flag);
void Menu_SetCursorPos(MenuWork *menu);
void MIi_CpuClearFast(u32 value, void *dst, u32 size);
void Menu_Run(MenuWork *menu);
void Menu_CopyViewState(MenuList *list, MenuViewState *dst);
void MenuList_fillBelowContent(MenuList *list, const MenuViewState *view); // menu_list.cpp
void SndCapture_EndSleep(s32 a, s32 b, s32 c, s32 d);
void SndVoice_Release(s32 a, s32 b, s32 c, s32 d);
void NNSi_FndFinalizeHeap(s32 a, s32 b, s32 c, s32 d);
s32 ResChunk_OpenKNBA(void *file, struct KnbaBankHeader **out);

void ScrollIndicator_setHeight(void *self, s32 value);
void Menu_SyncScroll(MenuList *list);
void Menu_SyncListRect(MenuList *list);
s32 Menu_CountItems(MenuList *list);
s32 ManualTocPanel_getPageHeight(void *self);
void Page_getBounds(s16 *dst, const NTPGLayout *src); // src/ui/widget/ntpg_layout.cpp
// Knife manual helper (0x020befd0, unnamed wrapper of the menu object creation; five arguments)
void Menu_CreateEntryDefault(void *a, void *b, void *c, void *d, void *e);
s32 Menu_HandleDrag(MenuWork *menu, const MenuInput *input); // manual_viewer.cpp
s32 Menu_DispatchKeys(MenuWork *menu);
void Menu_SetupDisplay(void); // display set-up of the menu
u8 Touch_UpdateFilter(TouchFilter *filter, MenuInput *result); // menu_input.cpp, returns whether the touch started now
MenuPoolEntry *Menu_AllocPoolEntry(MenuPool *pool, s32 flag);
void NNS_SndPlayerSetSeqNo(void * volatile *ref, u16 value);
void NNS_SndPlayerSetSeqArcNo(void * volatile *ref, u16 value, u16 value2);
void Menu_CreateEntryEx(void *out, void *checker, void *a, void *b, void *c, u16 d);
void RectBufSet_init(MenuWork *self, void *checker, void *sourceA, void *sourceB, s32 arg5, u16 arg6); // manual_viewer.cpp
}

void Menu_ClearSlots(MenuWork *menu);
s32 Menu_IsOverflow(MenuList *list, s32 value);

// Menu functions in this module. The unit that defines each one is named by the file in src/wip/G.
void Menu_Begin(MenuWork *menu);
void Menu_SetTable(MenuWork *menu, void *const *table);
void Menu_SetWord(s32 *dst, s32 value);
void Menu_SetWord18(MenuList *list, s32 value);
void Menu_ClearVram(MenuWork *menu);
void Menu_Bg3WriteA(void *source, s32 offset, s32 size);
void Menu_Bg3WriteB(void *source, s32 offset, s32 size);
void Menu_ResetScroll(MenuList *list);
void Menu_SetActive(MenuList *list, NTPGLayout *layout);
void Menu_StartTouch(TpSample *samples);
void Menu_Step(MenuWork *menu, s32 flag);
s32 Menu_HandleInputB(MenuWork *menu, MenuInput *input);
s32 Menu_HandleInput(MenuWork *menu, MenuInput *input);
void Menu_GetRect(s16 *rect, const NTPGLayout *layout); // C++, src/ui/widget/menu_list.cpp

#endif
