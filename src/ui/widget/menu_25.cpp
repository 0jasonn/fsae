#include "engine/functions.h"
#include "global.h"
#include "ui/widget/menu.h"
#include "engine/work21_clear.h"
#include "ui/lobby.h"

// Functions in this file (provisional names, role not confirmed):
//   Menu_CopyViewState (0x020be70c), Menu_SyncListRect (0x020be750), Menu_SyncScrollRect (0x020be798)

// Menu_CopyViewState (0x020be70c): fills the view state of dst from the list (the rectangle through Menu_GetRect).
void Menu_CopyViewState(MenuList *list, MenuViewState *dst) {
    Menu_GetRect((s16 *)dst, list->active);
    dst->buffer = list->buffer;
    dst->bufferWidth = list->bufferWidth;
    dst->bufferHeight = list->bufferHeight;
    dst->textSources = list->textSources;
    dst->layout = list->active;
}

// Menu_SyncListRect (0x020be750): when the list is active, reads its rectangle (Work21_clear), copies the view state
// and passes both to lobby_callWithZeroPos.
void Menu_SyncListRect(MenuList *list) {
    MenuViewState state;

    if (list->active == 0) {
        return;
    }
    Work21_clear(&state);
    Menu_CopyViewState(list, &state);
    lobby_callWithZeroPos((void *)list->active, &state);
}

// Stack block of the function: the frame holds 0x18 more bytes below the view state and nothing reads them (a plain
// unused local is removed by the compiler). The real layout is not known.
typedef struct ListScrollScratch {
    u8 unk_00[0x18];
    MenuViewState state;
} ListScrollScratch;

// Menu_SyncScrollRect (0x020be798, provisional name): when the list is active, takes its view state, then fills the
// second rectangle at +8 (x = 0, then top, width and height) from the two scroll ranges of the list
// (viewTop..drawnTop and viewBottom..drawnBottom). The result is passed to lobby_stepAndCall, then MenuList_fillBelowContent runs.
#pragma opt_propagation off
void Menu_SyncScrollRect(void *obj) {
    MenuList *list = (MenuList *)obj;
    ListScrollScratch scratch;
    s16 left;
    s16 top;
    s16 width;
    s16 height;

    if (list->active == 0) {
        return;
    }
    Work21_clear(&scratch.state);
    Menu_CopyViewState(list, &scratch.state);
    left = 0;
    top = 0;
    width = 0;
    height = 0;
    if (list->drawnTop == list->viewTop) {
        if (list->drawnBottom < list->viewBottom) {
            top = list->drawnBottom;
            height = list->viewBottom;
            width = list->viewWidth;
        }
    } else if (list->drawnTop < list->viewTop) {
        height = list->viewBottom;
        width = list->viewWidth;
        top = list->drawnBottom;
    } else {
        width = list->viewWidth;
        height = list->drawnTop;
        top = list->viewTop;
    }
    scratch.state.fill[0] = left;
    scratch.state.fill[1] = top;
    scratch.state.fill[2] = width;
    scratch.state.fill[3] = height;
    lobby_stepAndCall((void *)list->active, &scratch.state);
    MenuList_fillBelowContent(list, &scratch.state);
}
#pragma opt_propagation reset
