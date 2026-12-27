#include "engine/functions.h"
#include "global.h"
#include "game/keyclear_api.h"
#include "game/circlewindow.h"

extern EntityFunc cursorTable[];       // cursorTable
extern u8 cursorInitTable[][3];        // cursorInitTable: start x, start y, animation per type2
#include "engine/effect_state.h"

// Actor fields of the cursor, file-local.
typedef struct Vars_Cursor {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ u16 circleRadius; // grows by 4 per frame while the circle window opens
} Vars_Cursor;

// Cursor of the door select screen: runs the handler of the current action.
void door_cursor(Entity *e) {
    cursorTable[e->action](e);
}

// Places the cursor and starts its animation from cursorInitTable[type2].
void cursor_init(Entity *e) {
    u8 nextAction = e->action + 1;
    u8 *init;
    e->action = nextAction;
    e->spriteSettings.oamPriority = 0;
    e->spriteSettings.drawList = 0;
    init = cursorInitTable[e->type2];
    e->x.HALF.HI = init[0];
    e->y.HALF.HI = init[1];
    InitAnimationForceUpdate(e, init[2]);
}

// Shown only while effectState.selection equals its type2; removed when effectState.progress is 1.
void cursor_move(Entity *e) {
    u32 flag;
    if (effectState.selection == e->type2) {
        flag = 2;
    } else {
        flag = 0;
    }
    *(u32 *)&e->spriteSettings = (*(u32 *)&e->spriteSettings & ~3) | (flag & 3);
    UpdateAnimationSingleFrame(e);
    if (effectState.progress == 1) {
        PutObjWork(e);
    }
}

// Opens a circle window around the cursor, the radius growing 4 pixels a frame up to 0x12c, together with a fade; then
// goes to the next action.
void cursor_effect(Entity *e) {
    Vars_Cursor *v = VARS(Vars_Cursor, e);
    UpdateAnimationSingleFrame(e);
    switch (e->subAction) {
    case 0:
        InitCircleWindow(0x1f, 0x3f);
        MakeCircleWindow(e->x.HALF.HI, e->y.HALF.HI, 0);
        v->circleRadius = 0;
        FadeSet(2, 8);
        e->subAction++;
        break;
    case 1:
        if (v->circleRadius < 0x12c) {
            v->circleRadius += 4;
            MakeCircleWindow(e->x.HALF.HI, e->y.HALF.HI, v->circleRadius);
        } else {
            u8 nextAction = e->action + 1;
            e->subAction = 0;
            e->action = nextAction;
            StopEffectWindow();
        }
        break;
    }
}

// Animates until effectState.progress reaches 2, then removes itself.
void cursor_wait(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (effectState.progress < 2) {
        return;
    }
    PutObjWork(e);
}
