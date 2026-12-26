#define data_02171d58 ssel_header_view_of_data_02171d58 // the header declares the same symbol with its size
#include "engine/functions.h"
#include "engine/display_state.h"
#include "engine/effect_state.h"
#include "engine/map_state.h"
#include "ui/stagesel_common.h"
#undef data_02171d58

// Unsized on purpose: with the sized declaration mwcc moves the store of the shake counter behind the scroll stores.
extern SselObjTable data_02171d58[];

// Vertical offsets of the scroll shake, indexed by the frames left (data_020dc67c copied to the stack).
typedef struct SselShakeTable {
    u16 offsets[10];
} SselShakeTable;

// stagesel_scroll, 0x0207ad60. Moves the stage select camera towards the followed entity (one pixel per frame, limited
// to 8 pixels around its fixed offset), copies the scroll positions to the BG layers and plays the scroll shake.
void stagesel_scroll(void) {
    Entity *focus;
    s32 goal;
    s32 current;
    SselShakeTable shake;

    focus = mapState.target;
    if (focus == NULL) {
        return;
    }
    goal = (s16)(focus->x.HALF.HI - 0x78);
    if (goal < -8) {
        goal = -8;
    }
    if (goal > 8) {
        goal = 8;
    }
    current = mapState.scrollX;
    if (current != goal && current - 1 != goal && current + 1 != goal) {
        mapState.scrollX = (current < goal) ? current + 1 : current - 1;
    }
    if (mapState.scrollX == 6) {
        if (effectState.scrollWork != 0) {
            mapState.scrollX = 7;
        }
    }
    displayState.bg[3].scrollX = mapState.scrollX;
    displayState.bg[2].scrollX = displayState.bg[3].scrollX;
    displayState.bg[1].scrollX = displayState.bg[2].scrollX;
    displayState.bg[1].scrollX = displayState.bg[3].scrollX - (u16)effectState.tenkuScroll;
    goal = (s16)(focus->y.HALF.HI - 0x48);
    if (goal < -8) {
        goal = -8;
    }
    if (goal > -8) {
        goal = -8;
    }
    current = mapState.scrollY;
    if (current != goal) {
        if (current < goal) {
            current = current + 1;
        } else {
            current = current - 1;
        }
        mapState.scrollY = current;
    }
    displayState.bg[3].scrollY = mapState.scrollY;
    displayState.bg[2].scrollY = displayState.bg[3].scrollY;
    displayState.bg[1].scrollY = displayState.bg[2].scrollY;
    shake = *(const SselShakeTable *)data_020dc67c;
    if (data_02171d58->shakeTimer != 0) {
        displayState.bg[3].scrollY += shake.offsets[data_02171d58->shakeTimer];
        data_02171d58->shakeTimer--;
        displayState.bg[2].scrollY = displayState.bg[3].scrollY;
        displayState.bg[1].scrollY = displayState.bg[2].scrollY;
    }
}
