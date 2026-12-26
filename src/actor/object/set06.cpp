#include "engine/functions.h"
#include "global.h"
#include "actor/object/set06.h"
#include "actor/enemy/rewcell_back.h"
#include "engine/em12_type_masks.h"

// Set06 actor (module set06). Address -> name:
//   0x02060a9c Set06 (original name)
//   0x02060ab8 set06_init
//   0x02060bb0 set06_move
//   0x02060ccc set06_die (original name)
//   0x02060dbc posAdd (original name)

extern const EntityFunc set06_actions[]; // indexed by e->action

void posAdd(Entity *e, WWORK *offset);

// Cell index of the entity relative to the scroll position: row in bits 6+, column in the low bits
#define SET06_CELL(e)                                                                                   \
    ((u16)((((e)->x.HALF.HI - mapState.originX) >> 4) | ((((e)->y.HALF.HI - mapState.originY) >> 4) << 6)))

void Set06(Entity *e) {
    set06_actions[e->action](e);
}

extern s16 set06_forwardSteps[]; // forward offsets, (x, y) per i
extern s16 set06_backwardSteps[]; // backward offsets, (x, y) per i

// set06_init, 0x02060ab8: builds the type bit mask, picks the cell id, the move offsets for the i held in
// the low bits of type2 and the number of steps from the next four bits.
void set06_init(Entity *e) {
    Vars_Set06 *v = VARS(Vars_Set06, e);
    u8 i;
    u8 count;
    u8 base;
    u32 bits;
    bits = i = 0;
    base = e->type & 0x1f;
    count = ((e->type >> 5) & 7) + 1;
    for (; i < count; i++) {
        bits |= 1 << (base + i);
    }
    v->bits = bits;
    i = (e->type2 & 3) * 2;
    if (e->timer == 1) {
        v->cellId = 0x159;
    } else {
        v->cellId = (i & 2) ? 0x111 : 0x110;
    }
    v->posStep.x = set06_forwardSteps[i];
    v->posStep.y = set06_forwardSteps[i + 1];
    v->posBack.x = set06_backwardSteps[i];
    v->posBack.y = set06_backwardSteps[i + 1];
    e->unk_16 = ((e->type2 >> 2) & 0xf) + 1;
    e->timer = 8;
    e->subtimer = 0;
    e->action = (e->type2 & 0x80) ? 2 : 1;
}

void set06_move(Entity *e) {
    u32 bits;

    if (--e->timer != 0) {
        return;
    }
    e->timer = 8;
    bits = VARS(Vars_Set06, e)->bits;
    if (bits == (bits & em12_typeMasks[e->areaIndex])) {
        if (e->unk_16 == e->subtimer) {
            return;
        }
        posAdd(e, &VARS(Vars_Set06, e)->posStep);
        RewCell(VARS(Vars_Set06, e)->cellId, SET06_CELL(e), e->layer);
        e->subtimer++;
        SoundReq(7);
        return;
    }
    if (e->subtimer == 0) {
        return;
    }
    RewCellBack(SET06_CELL(e), e->layer);
    posAdd(e, &VARS(Vars_Set06, e)->posBack);
    e->subtimer--;
    SoundReq(7);
}

void set06_die(Entity *e) {
    if (e->subAction == 0) {
        if (VARS(Vars_Set06, e)->bits == (VARS(Vars_Set06, e)->bits & em12_typeMasks[e->areaIndex])) {
            e->subAction++;
        }
        return;
    }
    if (--e->timer != 0) {
        return;
    }
    e->timer = 8;
    if (e->unk_16 != e->subtimer) {
        posAdd(e, &VARS(Vars_Set06, e)->posStep);
        RewCell(VARS(Vars_Set06, e)->cellId, SET06_CELL(e), e->layer);
        e->subtimer++;
        SoundReq(7);
        return;
    }
    if (VARS(Vars_Set06, e)->cellId != 0x159) {
        SoundReq(0x10);
    }
    PutObjWork(e);
}

void posAdd(Entity *e, WWORK *offset) {
    e->x.HALF.HI += offset->x;
    e->y.HALF.HI += offset->y;
}
