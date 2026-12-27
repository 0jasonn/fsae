#include "engine/functions.h"
#include "global.h"
#include "sdk/gx/g2.h"
#include "ui/widget/menu.h"
#include "ui/widget/menu_scroll_delta.h"
#include "types.h"
#include "engine/work21_clear.h"
#include "ui/lobby.h"
#include "knife/message/tilebuf.h"

// The scrolled page of the manual viewer (MenuList, ui/widget/menu.h): scrolling, the view state passed to the layout
// library and the fill below the content. It starts with the screen effects used while pages are switched.

// Clears the three slot values and the extra value at 0x61c.
void Menu_ClearSlots(MenuWork *menu) {
    s32 i;

    for (i = 0; i < 3; i++) {
        menu->sub.dragDeltas[i] = 0;
    }
    menu->sub.flingVelocity = 0;
}

// Sets the blend brightness of the main screen (0x04000050) and the sub screen (0x04001050). The main screen is
// skipped when the object at 0x358 has its flag byte set.
void Menu_SetBrightness(MenuWork *menu, s32 value) {
    if (menu->listCtrl->isListOpen == 0) {
        G2x_SetBlendBrightness_(0x4000050, 0x28, value);
    }
    G2x_SetBlendBrightness_(0x4001050, 0x28, value);
}

// Sets the alpha blend of the two screens from a signed level: a positive level sets the fade, zero or negative
// levels set the target. The main screen registers are written only when the flag byte of the object at 0x358 is
// clear.
void Menu_SetBlendLevel(MenuWork *menu, s32 level) {
    s32 target;
    s32 fade;
    s32 value;
    u8 flag;

    target = 0;
    flag = menu->listCtrl->isListOpen;
    fade = 0x100;
    if (level > 0) {
        fade = 0x100 - level;
    } else {
        target = -level;
    }
    if (flag == 0) {
        value = ((target << 8) & 0xff00) | (fade & 0xff);
        *(u16 *)0x4000040 = value;
        *(u16 *)0x4000044 = 0x94;
    }
    value = ((target << 8) & 0xff00) | (fade & 0xff);
    *(u16 *)0x4001040 = value;
    *(u16 *)0x4001044 = 0x12c0;
}

// Moves the view: the position is derived from the value (0xae or 0x142 when the flag is clear).
void Menu_UpdateView(MenuWork *menu, s32 flag) {
    ScrollIndicator *view;
    s16 pos[2];
    s32 value;

    view = menu->subScrollArrows;
    value = flag ? 0xae : 0x142;
    pos[0] = view->offsetX;
    pos[1] = value / 2 + 0x12;
    view->setOffset((const CtrlPos16 *)pos);
    ScrollIndicator_setHeight(menu->subScrollArrows, value);
}

// Reads the rectangle (x, y, width, height) of the screen area into rect.
void Menu_GetRect(s16 *rect, const NTPGLayout *layout) {
    s16 tmp[4];

    Page_getBounds(tmp, layout);
    rect[0] = tmp[0];
    rect[1] = tmp[1];
    rect[2] = tmp[2];
    rect[3] = tmp[3];
}

// Clears the list state.
void Menu_ClearList(MenuList *list) {
    list->menu = 0;
    list->layout = 0;
    list->textSources = 0;
    list->viewWidth = 0;
    list->viewHeight = 0;
    list->buffer = 0;
    list->bufferWidth = 0;
    list->bufferHeight = 0;
    list->backgroundMap = 0;
    list->viewTop = 0;
    list->viewBottom = 0;
    list->drawnTop = 0;
    list->drawnBottom = 0;
    list->targetTop = 0;
    list->tickTop = 0;
    list->scrollStarted = 0;
}

// Empty hook (no work).
void Menu_NoOp(void) {
}

// Stores one word.
void Menu_SetWord(s32 *dst, s32 value) {
    *dst = value;
}

// Sets the active flag and, when it is set, resets the scroll state of the list.
void Menu_SetActive(MenuList *list, NTPGLayout *layout) {
    list->layout = layout;
    if (layout != NULL) {
        Menu_ResetScroll(list);
        Menu_SyncListRect(list);
    }
}

// Resets the scroll position of the list.
void Menu_ResetScroll(MenuList *list) {
    list->drawnTop = 0;
    Menu_SyncScroll(list);
    list->viewTop = list->drawnTop;
    list->viewBottom = list->drawnTop + list->viewHeight;
    list->targetTop = list->drawnTop;
}

// Provisional scroll-state fields: viewport height at 0x0e, current offset at 0x1c,
// lower edge at 0x1e, range bounds at 0x20/0x22, and target offset at 0x24.
s32 MenuList_scrollByKeys(void *object, u8 up, u8 down) {
    MenuList *state = (MenuList *)object;
    s32 extent;

    if (state->layout != 0 && state->drawnTop < state->drawnBottom) {
        extent = Menu_CountItems(state);
        if (extent > state->viewHeight) {
            if (up != 0) {
                s32 target = state->viewTop - 4;
                if (target <= 0) {
                    target = 0;
                }
                state->targetTop = target;
            } else if (down != 0) {
                s32 max = state->viewBottom + 4;
                if (extent <= max) {
                    max = extent;
                }
                state->targetTop = max - state->viewHeight;
            }
        }
    }
    return state->viewTop != state->targetTop;
}

// Provisional scroll-state fields follow MenuList; each requested step is clamped to 64 pixels.
extern "C" s32 MenuList_scrollBy(MenuList *list, s32 delta) {
    s32 changed = 0;

    if (list->layout != 0 && list->drawnTop < list->drawnBottom) {
        s32 count = Menu_CountItems(list);
        if (count > list->viewHeight) {
            if (delta < 0) {
                s32 step = delta < -0x40 ? -0x40 : delta;
                s32 start = list->drawnTop + step;
                if (start <= 0)
                    start = 0;
                list->viewTop = start;
                if (list->viewTop != list->drawnTop) {
                    list->viewBottom = list->viewTop + list->viewHeight;
                    changed = 1;
                }
            }

            if (delta > 0) {
                s32 step = delta > 0x40 ? 0x40 : delta;
                s32 end = list->drawnBottom + step;
                if (count <= end)
                    end = count;
                list->viewBottom = end;
                if (list->viewBottom != list->drawnBottom) {
                    list->viewTop = list->viewBottom - list->viewHeight;
                    changed = 1;
                }
            }
        }
    }

    return changed;
}

// Moves the list towards its target (targetTop) and, once the scroll position has moved 0x20 pixels past the drawn
// position (tickTop), advances the drawn position and reports that it changed
s32 MenuList_updateScroll(void *obj, u8 *changed) {
    MenuList *list = (MenuList *)obj;
    s32 result = 0;

    if (list->targetTop != list->viewTop) {
        result = MenuList_scrollBy(list, (s16)(list->targetTop - list->viewTop));
        if (result != 0) {
            if (list->scrollStarted != 0) {
                list->scrollStarted = 0;
                list->tickTop = list->viewTop;
                *changed = 1;
            } else {
                s32 difference = list->viewTop - list->tickTop;
                s32 distance = difference < 0 ? -difference : difference;
                if (distance >= 0x20) {
                    list->tickTop += (s16)(difference > 0 ? 0x20 : -0x20);
                    *changed = 1;
                }
            }
        }
    }
    return result;
}

// Menu_CopyViewState (0x020be70c): fills the view state of dst from the list (the rectangle through Menu_GetRect).
void Menu_CopyViewState(MenuList *list, MenuViewState *dst) {
    Menu_GetRect((s16 *)dst, list->layout);
    dst->buffer = list->buffer;
    dst->bufferWidth = list->bufferWidth;
    dst->bufferHeight = list->bufferHeight;
    dst->textSources = list->textSources;
    dst->layout = list->layout;
}

// Menu_SyncListRect (0x020be750): when the list is active, reads its rectangle (Work21_clear), copies the view state
// and passes both to Page_setPaneOffsets.
void Menu_SyncListRect(MenuList *list) {
    MenuViewState state;

    if (list->layout == 0) {
        return;
    }
    Work21_clear(&state);
    Menu_CopyViewState(list, &state);
    Page_setPaneOffsets(list->layout, &state);
}

// Stack block of the function: the frame holds 0x18 more bytes below the view state and nothing reads them (a plain
// unused local is removed by the compiler). The real layout is not known.
typedef struct ListScrollScratch {
    u8 unk_00[0x18];
    MenuViewState state;
} ListScrollScratch;

// Menu_SyncScrollRect (0x020be798, provisional name): when the list is active, takes its view state, then fills the
// second rectangle at +8 (x = 0, then top, width and height) from the two scroll ranges of the list
// (viewTop..drawnTop and viewBottom..drawnBottom). The result is passed to Page_draw, then MenuList_fillBelowContent runs.
#pragma opt_propagation off
void Menu_SyncScrollRect(void *obj) {
    MenuList *list = (MenuList *)obj;
    ListScrollScratch scratch;
    s16 left;
    s16 top;
    s16 width;
    s16 height;

    if (list->layout == 0) {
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
    Page_draw(list->layout, &scratch.state);
    MenuList_fillBelowContent(list, &scratch.state);
}
#pragma opt_propagation reset

// Copies the scroll position (0x20) to the second scroll value (0x22).
void Menu_SyncScroll(MenuList *list) {
    list->drawnBottom = list->drawnTop;
}

// Number of list items: the height of the screen area (from the rectangle) is at least 0xae, plus the list length.
s32 Menu_CountItems(MenuList *list) {
    s16 rect[4];
    s32 span;
    s32 count;

    count = 0;
    if (list->layout != 0) {
        Page_getBounds(rect, list->layout);
        span = (s16)(rect[3] - rect[1]);
        if (span < 0xae) {
            span = 0xae;
        }
        count = (s16)(list->viewHeight + span - 0xae);
    }
    return count;
}

// Nonzero when the item count is larger than the list length (viewHeight).
s32 Menu_IsOverflow(MenuList *list, s32 value) {
    return Menu_CountItems(list) > list->viewHeight;
}

// Stores the value at 0x18.
void Menu_SetWord18(MenuList *list, s32 value) {
    list->backgroundMap = value;
}

// Width and height at the start of a tile map (read signed here)
typedef struct TileMapSize {
    s16 width;
    s16 height;
} TileMapSize;

// MenuList_fillBelowContent(list, view) (0x020be8e8): below the list's last item (at least 0xae lines down) fills the view with copies
// of the list's background tile map, starting at the first row that is still inside the view.
void MenuList_fillBelowContent(MenuList *list, const MenuViewState *view) {
    void *map;
    s16 x;
    s16 bounds[4];
    s16 tileWidth;
    s16 tileHeight;
    s16 pos[2];
    s16 y;

    Page_getBounds(bounds, list->layout);
    y = bounds[3] - bounds[1];
    if (y < 0xae) {
        y = 0xae;
    }
    if (view->fill[3] < y) {
        return;
    }
    map = &list->backgroundMap;
    tileHeight = ((TileMapSize *)list->backgroundMap)->height;
    tileWidth = ((TileMapSize *)list->backgroundMap)->width;
    if (view->fill[1] > y) {
        s16 delta = view->fill[1] - y;
        y = (delta & ~0xf) + y;
    }
    for (; y < view->fill[3]; y += tileHeight) {
        for (x = 0; x < list->viewWidth; x += tileWidth) {
            pos[0] = x;
            pos[1] = y;
            TileBuffer_blitMap((void *)view, pos, (void **)&map);
        }
    }
}

// MenuList_getPageName (0x020be9e4): the name of the page that the list shows
s32 MenuList_getPageName(MenuList *list) {
    return (s32)list->layout->name;
}
