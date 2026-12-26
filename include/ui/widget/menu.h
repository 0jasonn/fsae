#ifndef UI_WIDGET_MENU_H
#define UI_WIDGET_MENU_H

#include "engine/functions.h"
#include "engine/heap_vcall.h"
#include "sdk/snd/snd_command.h"  // TwlSDK SND command API (and OS_InitMutex)
#include "sdk/tp/tp.h"
#include "global.h"
#include "engine/narc_mount.h"

// Provisional module name for the unnamed UI state code at 0x020bcd34 onward (a guess from the state table and the
// touch input handling; not confirmed against the debug names).

// Object with a virtual check in vtable slot 0. Heap_VirtualAlloc(heap, size) calls it: it is the allocation of a heap.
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

// Event filled in by Ctrl_handleInput: a kind and a value.
typedef struct MenuEvent {
    /* 00 */ u16 kind;
    /* 02 */ u16 value;
} MenuEvent;

// Event filled in by RectObjList_handleInput: a kind and two bytes.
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

// Sub-object at 0x40000 of the menu object. Each field is placed by its comment offset (checked with probes).
typedef struct MenuSub {
    /* 000 */ u8 unk_000[0x370];
    /* 370 */ u8 list[8]; // object passed to MenuList_scrollByKeys and Menu_SetActive
    /* 378 */ void *textSources; // points at the table at 0xf0
    /* 37c */ s16 viewWidth;
    /* 37e */ s16 viewHeight;
    /* 380 */ void *buffer;
    /* 384 */ s16 bufferWidth;
    /* 386 */ s16 bufferHeight;
    /* 388 */ u8 backgroundMap[0x38c - 0x388];
    /* 38c */ s16 viewTop;
    /* 38e */ u8 unk_38e[0x398 - 0x38e];
    /* 398 */ u8 scrollStarted;
    /* 399 */ u8 unk_399[0x39c - 0x399];
    /* 39c */ s32 pageLayout; // message object address, released by Menu_Reset
    /* 3a0 */ MenuKeys keys;
    /* 3a6 */ u8 touchFilter[0x3f8 - 0x3a6]; // touch samples, see Menu_StartTouch
    /* 3f8 */ u8 resources[0x608 - 0x3f8]; // object passed to Menu_SwitchPage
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

// Object at 0x358 of the menu. Only the byte at 0xad is used here (it disables the blend setup when set).
typedef struct MenuObj {
    /* 00 */ u8 unk_00[0xad];
    /* ad */ u8 isListOpen;
} MenuObj;

// Object at 0x364 of the menu: a view with a vtable. Slot 2 takes a position (x at +0, y at +2).
struct MenuView {
    virtual void Slot0(void);
    virtual void Slot1(void);
    virtual void SetPos(s16 *pos);
    s16 posX; // at +4, not a member of the vtable
};

// A list-like object (scroll state). Offsets are from the original code.
typedef struct MenuList {
    /* 00 */ u32 menu;
    /* 04 */ u32 active; // nonzero when the list is active
    /* 08 */ u32 textSources;
    /* 0c */ s16 viewWidth;
    /* 0e */ s16 viewHeight;
    /* 10 */ u32 buffer;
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

// Nine four-halfword cells followed by a few flags (cleared by Menu_ClearCells).
typedef struct MenuCell {
    /* 0 */ u16 x;
    /* 2 */ u16 y;
    /* 4 */ u16 touch;
    /* 6 */ u16 validity;
} MenuCell;

typedef struct MenuCellWork {
    /* 00 */ MenuCell samples[9];
    /* 48 */ u8 touchedCount;
    /* 49 */ u8 untouchedCount;
    /* 4a */ u8 touching;
    /* 4b */ u8 unk_4b;
    /* 4c */ u16 lastX;
    /* 4e */ u16 lastY;
} MenuCellWork;

// The menu object.
typedef struct MenuWork {
    /* 000 */ MenuChecker *checker;
    /* 004 */ u8 unk_004[0x18 - 0x004];
    /* 018 */ NarcArchive scriptArchive;
    /* 080 */ u8 scriptMounted;
    /* 084 */ NarcArchive imageArchive;
    /* 0ec */ u8 imageMounted;
    /* 0f0 */ void *textSources[3];
    /* 0fc */ u8 soundPool[0x340 - 0x0fc];
    /* 340 */ void *mainObjPool;
    /* 344 */ void *subObjPool;
    /* 348 */ u8 itemList[0x34c - 0x348];
    /* 34c */ void *subWidgets;
    /* 350 */ void *mainWidgets;
    /* 354 */ void *titleBar;
    /* 358 */ MenuObj *listCtrl; // object with a flag byte at 0xad
    /* 35c */ void *listLayout;
    /* 360 */ void *scrollButtons;
    /* 364 */ union {
        MenuView *views[2];
        struct {
            MenuView *subScrollArrows;
            MenuView *mainScrollArrows;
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
    /* 00 */ u32 handle; // object cleared by Menu_ClearRef (its nonzero value marks the entry as in use)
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
    /* 10 */ u32 buffer;
    /* 14 */ s16 bufferWidth;
    /* 16 */ s16 bufferHeight;
    /* 18 */ u32 textSources;
    /* 1c */ u32 layout;
    /* 20 */ u32 unk_20;
} MenuViewState;

extern "C" {
s32 Ctrl_handleInput(void *obj, MenuEvent *event, MenuInput *input);
extern u8 menuManualListName[]; // the resource path "manual"
void Menu_LoadManual(void *menu, s32 lang);
void Menu_InitPool(MenuPool *pool, s32 value);
void Menu_Init(MenuWork *menu);
void Ctrl_setup(void *item, void *holder, void *view, void *table, s16 count, void **pictures, void *pool);
s32 RectObjList_handleInput(void *obj, MenuEventB *event, const MenuInput *input);
s32 Ctrl_getSliderIndexA(void *obj);
s32 Ctrl_getSliderIndexB(void *obj);
void Ctrl_setCounterA(void *obj);
void Ctrl_freeVirtualBlock(void *self, s32 value);
void Gx_setBrightnessPair(s32 value);
void Ctrl_setRowLabel(void *obj, s32 a, s32 b);
void Menu_SwitchPage(MenuWork *menu, const void *data, void *obj, s32 flag);
s32 Menu_GetPosition(void *obj);
void *Menu_AcquirePoolEntry(void *pool, s32 id, s32 value); // src/game/menu_29.cpp (pool is a MenuPool, see game/menu_wip.h)
s32 MenuList_scrollByKeys(void *obj, u8 a, u8 b);
void Menu_Finish(MenuWork *menu);
void Menu_UpdateView(MenuWork *menu, s32 flag);
void Menu_Step(MenuWork *menu, s32 flag);
void Menu_SetCursorPos(MenuWork *menu);
void Vram_SetLcdcBits(s32 a);
void Vram_DisableBankTail(void);
void MIi_CpuClearFast(u32 value, void *dst, u32 size);
void Menu_Run(MenuWork *menu);
void Menu_CopyViewState(MenuList *list, MenuViewState *dst);
void MenuList_fillBelowContent(MenuList *list, const MenuViewState *view); // menu_tilefill.cpp
void SndSys_StartActiveTimer(s32 a, s32 b, s32 c, s32 d);
void SndVoice_Release(s32 a, s32 b, s32 c, s32 d);
void SndRangeTree_Remove(s32 a, s32 b, s32 c, s32 d);
void ResChunk_OpenKNBA(s32 a, s32 b, s32 c, s32 d);

void RectObjPair_setOffsets(void *self, s32 value);
void Menu_SyncScroll(MenuList *list);
void Menu_SyncListRect(MenuList *list);
s32 Menu_CountItems(MenuList *list);
s32 Ctrl_getFlagAdValue(void *self);
void lobby_copyBounds(s16 *dst, const s16 *src); // src/ui/lobby_11.cpp
// Knife manual helper (0x020befd0, unnamed wrapper of the menu object creation; five arguments)
void Menu_CreateEntryDefault(void *a, void *b, void *c, void *d, void *e);
s32 Menu_HandleDrag(MenuWork *menu, const MenuInput *input); // menu_drag.cpp
s32 Menu_DispatchKeys(MenuWork *menu);
void Menu_SetupDisplay(void); // display set-up of the menu
u8 Touch_UpdateFilter(void *obj, MenuEvent *event); // touch_filter.cpp, returns whether the touch started now
MenuPoolEntry *Menu_AllocPoolEntry(MenuPool *pool, s32 flag);
void MenuSound_SetFade(void * volatile *ref, u16 value);
void MenuSound_SetFadeTimes(void * volatile *ref, u16 value, u16 value2);
void Menu_CreateEntryEx(void *out, void *checker, void *a, void *b, void *c, u16 d);
void Menu_SetRefByte40(void * volatile *ref, u8 value);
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
void Menu_SetActive(MenuList *list, s32 value);
void Menu_StartTouch(TpSample *samples);
void Menu_Step(MenuWork *menu, s32 flag);
s32 Menu_HandleInputB(MenuWork *menu, MenuInput *input);
s32 Menu_HandleInput(MenuWork *menu, MenuInput *input);
void Menu_GetRect(s16 *rect, s32 src); // C++, src/game/menu_8.cpp

#endif
