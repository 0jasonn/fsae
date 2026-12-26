#include "engine/functions.h"
#include "global.h"
#include "engine/bg_buff.h"
#include "engine/map_state.h"
#include "actor/object/pot.h"
#include "actor/object/set34.h"
#include "actor/object/set34_2.h"
#include "actor/object/set34_api.h"

// set34.cpp: 0x0206ab6c .. 0x0206b000, 3 functions. Address -> name:
//   0x0206ab6c Set34, 0x0206ab88 set34_init, 0x0206ae0c set34_move

extern EntityFunc set34Table[];        // set34Table, indexed by action

// Set34, 0x0206ab6c: runs the state function for the current action.
void Set34(Entity *e) {
    set34Table[e->action](e);
}

// set34_init, 0x0206ab88: takes the hitbox of its size (type 0-3), finds the cell of its top left corner, remembers the
// attribute byte of that cell and clears the cells it covers; it removes itself when heart_areaCheck says so.
void set34_init(Entity *e) {
    Vars_Set34 *v = VARS(Vars_Set34, e);
    BG_BUFF_ *bg;

    e->statusFlags |= 0x10;
    e->hitbox = set34_hitboxes[e->type];
    v->cellIndex = MAP_CELL_INDEX(e->x.HALF.HI - e->type * 8, e->y.HALF.HI - e->type * 8);
    bg = (BG_BUFF_ *)GetBgBuffAdrs(e->layer);
    v->cellMode = bg->attr[v->cellIndex];
    if (heart_areaCheck(e) != 0) {
        switch (e->type) {
        case 3:
            SetCollisionData(0, (u16)(v->cellIndex + 3), e->layer);
            SetCollisionData(0, (u16)(v->cellIndex + 0x43), e->layer);
            SetCollisionData(0, (u16)(v->cellIndex + 0x83), e->layer);
            SetCollisionData(0, (u16)(v->cellIndex + 0xc0), e->layer);
            SetCollisionData(0, (u16)(v->cellIndex + 0xc1), e->layer);
            SetCollisionData(0, (u16)(v->cellIndex + 0xc2), e->layer);
            SetCollisionData(0, (u16)(v->cellIndex + 0xc3), e->layer);
            /* fall through */
        case 2:
            SetCollisionData(0, (u16)(v->cellIndex + 2), e->layer);
            SetCollisionData(0, (u16)(v->cellIndex + 0x42), e->layer);
            SetCollisionData(0, (u16)(v->cellIndex + 0x80), e->layer);
            SetCollisionData(0, (u16)(v->cellIndex + 0x81), e->layer);
            SetCollisionData(0, (u16)(v->cellIndex + 0x82), e->layer);
            /* fall through */
        case 1:
            SetCollisionData(0, (u16)(v->cellIndex + 1), e->layer);
            SetCollisionData(0, (u16)(v->cellIndex + 0x40), e->layer);
            SetCollisionData(0, (u16)(v->cellIndex + 0x41), e->layer);
            /* fall through */
        case 0:
            SetCollisionData(0, v->cellIndex, e->layer);
            break;
        }
        e->action = 1;
    } else {
        PutObjWork(e);
    }
}

// set34_move, 0x0206ae0c: unless heart_areaCheck reports the actor, marks the cells around it with cellMode

void set34_move(Entity *e) {
    if (heart_areaCheck(e) != 0) {
        return;
    }
    switch (e->type) {
    case 3:
        SetCollisionData(VARS(Vars_Set34, e)->cellMode, (u16)(VARS(Vars_Set34, e)->cellIndex + 3), e->layer);
        SetCollisionData(VARS(Vars_Set34, e)->cellMode, (u16)(VARS(Vars_Set34, e)->cellIndex + 0x43), e->layer);
        SetCollisionData(VARS(Vars_Set34, e)->cellMode, (u16)(VARS(Vars_Set34, e)->cellIndex + 0x83), e->layer);
        SetCollisionData(VARS(Vars_Set34, e)->cellMode, (u16)(VARS(Vars_Set34, e)->cellIndex + 0xc0), e->layer);
        SetCollisionData(VARS(Vars_Set34, e)->cellMode, (u16)(VARS(Vars_Set34, e)->cellIndex + 0xc1), e->layer);
        SetCollisionData(VARS(Vars_Set34, e)->cellMode, (u16)(VARS(Vars_Set34, e)->cellIndex + 0xc2), e->layer);
        SetCollisionData(VARS(Vars_Set34, e)->cellMode, (u16)(VARS(Vars_Set34, e)->cellIndex + 0xc3), e->layer);
        /* fall through */
    case 2:
        SetCollisionData(VARS(Vars_Set34, e)->cellMode, (u16)(VARS(Vars_Set34, e)->cellIndex + 2), e->layer);
        SetCollisionData(VARS(Vars_Set34, e)->cellMode, (u16)(VARS(Vars_Set34, e)->cellIndex + 0x42), e->layer);
        SetCollisionData(VARS(Vars_Set34, e)->cellMode, (u16)(VARS(Vars_Set34, e)->cellIndex + 0x80), e->layer);
        SetCollisionData(VARS(Vars_Set34, e)->cellMode, (u16)(VARS(Vars_Set34, e)->cellIndex + 0x81), e->layer);
        SetCollisionData(VARS(Vars_Set34, e)->cellMode, (u16)(VARS(Vars_Set34, e)->cellIndex + 0x82), e->layer);
        /* fall through */
    case 1:
        SetCollisionData(VARS(Vars_Set34, e)->cellMode, (u16)(VARS(Vars_Set34, e)->cellIndex + 1), e->layer);
        SetCollisionData(VARS(Vars_Set34, e)->cellMode, (u16)(VARS(Vars_Set34, e)->cellIndex + 0x40), e->layer);
        SetCollisionData(VARS(Vars_Set34, e)->cellMode, (u16)(VARS(Vars_Set34, e)->cellIndex + 0x41), e->layer);
        /* fall through */
    case 0:
        SetCollisionData(VARS(Vars_Set34, e)->cellMode, VARS(Vars_Set34, e)->cellIndex, e->layer);
        break;
    }
    PutObjWork(e);
}
