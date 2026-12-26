#include "engine/functions.h"
#include "ui/widget/menu.h"

static inline s32 MinS32(s32 a, s32 b) { return a <= b ? a : b; }
static inline s32 MaxS32(s32 a, s32 b) { return a > b ? a : b; }

// Menu_HandleDrag(menu, input) (0x020bd474): drags the item list with the stylus, throws it when the stylus is lifted and lets
// the throw run out. Returns 0 when there is nothing to scroll.
s32 Menu_HandleDrag(MenuWork *menu, const MenuInput *input) {
    s32 delta;
    s32 change;
    s16 direction;
    s32 velocity;

    if (((MenuList *)menu->sub.list)->active == 0 ||
        Menu_IsOverflow((MenuList *)menu->sub.list, (s32)input) == 0) {
        return 0;
    }

    if (input->pressed != 0) {
        menu->sub.isDragging = input->y < Ctrl_getFlagAdValue(menu->listCtrl);
        if (menu->sub.isDragging != 0) {
            menu->sub.dragStartY = input->y;
            menu->sub.dragStartScroll = menu->sub.viewTop;
            menu->sub.dragLastY = menu->sub.dragStartY;
            menu->sub.dragDirection = 0;
            menu->sub.dragTurnY = menu->sub.dragStartY;
            Menu_ClearSlots(menu);
            menu->sub.state = 3;
            menu->sub.scrollStarted = 1;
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
                        menu->sub.dragStartScroll = menu->sub.viewTop;
                        menu->sub.dragTurnY = (s16)delta;
                        menu->sub.scrollStarted = 1;
                    }
                } else {
                    menu->sub.dragTurnY = (s16)delta;
                }
            }

            next = menu->sub.dragStartScroll +
                menu->sub.dragStartY - delta;
            limit = Menu_CountItems((MenuList *)menu->sub.list) - 0x142;
            if (next < 0) {
                next = 0;
            }
            if (next <= limit) {
                limit = next;
            }
            ((MenuList *)menu->sub.list)->targetTop = (s16)limit;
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

        limit = Menu_CountItems((MenuList *)menu->sub.list) - 0x142;
        velocity = menu->sub.flingVelocity;
        next = menu->sub.viewTop - velocity / 16;
        if (next < 0) {
            next = 0;
        }
        if (next <= limit) {
            limit = next;
        }
        ((MenuList *)menu->sub.list)->targetTop = (s16)limit;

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
        if (menu->sub.viewTop == ((MenuList *)menu->sub.list)->targetTop) {
            menu->sub.flingVelocity = 0;
        }
    }

    if (menu->sub.flingVelocity == 0) {
        menu->sub.state = 0;
    }
    return 1;
}
