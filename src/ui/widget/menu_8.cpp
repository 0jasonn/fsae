#include "engine/functions.h"
#include "global.h"
#include "sdk/gx/g2.h"
#include "ui/widget/menu.h"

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

    lobby_copyBounds(tmp, layout);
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

