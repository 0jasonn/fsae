#include "engine/functions.h"
#include "global.h"

#include "engine/effect_state.h"

// Three u16 triples in rodata, one per type2 (ROM names lrCursorAnimTable / b8 / c0).
typedef struct LrCursorList {
    u16 v[3];
} LrCursorList;
extern const LrCursorList lrCursorAnimTable; // lrCursorAnimTable: animation per type2
extern const LrCursorList lrCursorYTable;    // lrCursorYTable: y offset per type2
extern const LrCursorList lrCursorXTable;    // lrCursorXTable: x offset per type2

// Cursor of choice type2: placed and animated from the three tables, drawn while effectState.selection equals type2,
// removed once effectState.progress reaches 1.
void lr_cursor(Entity *e) {
    LrCursorList xTable = lrCursorXTable;
    LrCursorList yTable = lrCursorYTable;
    LrCursorList animTable = lrCursorAnimTable;
    u8 nextAction;
    if (e->action == 0) {
        nextAction = e->action + 1;
        e->action = nextAction;
        e->spriteSettings.oamPriority = 0;
        e->spriteSettings.drawList = 0;
        e->spriteSettings.draw = 2;
        e->x.HALF.HI = xTable.v[e->type2] + 8;
        e->y.HALF.HI = yTable.v[e->type2] + 0x10;
        InitAnimationForceUpdate(e, animTable.v[e->type2]);
    }
    e->spriteIndex = 0xb3;
    e->spriteSettings.palette = 6;
    e->spriteSettings.draw = (effectState.selection == e->type2) ? 2 : 0;
    UpdateAnimationSingleFrame(e);
    if (effectState.progress >= 1) {
        PutObjWork(e);
    }
}
