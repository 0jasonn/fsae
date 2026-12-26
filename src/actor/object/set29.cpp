#include "engine/functions.h"
#include "engine/player.h"
#include "actor/object/set29.h"
#include "global.h"
#include "actor/enemy/rewcell_one.h"

// set29.cpp: 0x02068bd8 .. 0x02068dd0, 4 functions. Address -> name:
//   0x02068bd8 Set29, 0x02068bf4 set29_init, 0x02068d04 set29_move, 0x02068d58 test

extern EntityFunc set29StateTable[];
extern const u8 set29TypeTable[];

// Set29 (0x02068bd8): runs the state function for the current action.
void Set29(Entity *e) {
    set29StateTable[e->action](e);
}

extern const u8 set29TypeTable[]; // palette index per type

// set29_init (0x02068bf4): finds the BG cell under the object. In a running game that is not mode 5 or 6, an object
// whose cell test (test) succeeds is removed at once; otherwise the object remembers the cell and its value, picks
// its palette from set29TypeTable and becomes visible.
void set29_init(Entity *e) {
    u16 *cells = (u16 *)GetBgBuffAdrs(e->layer);
    u16 *p;
    u16 index = ((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6);
    if (gameState.active == 0 && gameState.stageNo != 5 && gameState.stageNo != 6) {
        if (test(e, index, *(cells + *(cells + index + 2) + 0x2802)) != 0) {
            PutObjWork(e);
            return;
        }
    }
    p = cells + 2;
    VARS(Vars_Set29, e)->cellPtr = p + index;
    VARS(Vars_Set29, e)->cellValue = p[index];
    e->spriteSettings.palette = set29TypeTable[e->type];
    e->action++;
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 0;
    e->drawFlags.sortPriority = 0;
    InitAnimationForceUpdate(e, 0);
}

void set29_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame & 0x80) {
        InitAnimationForceUpdate(e, 0);
        e->frameDuration = (Random() & 0xf0) + 1;
    }
    if (*VARS(Vars_Set29, e)->cellPtr == VARS(Vars_Set29, e)->cellValue) {
        return;
    }
    PutObjWork(e);
}

BOOL test(Entity *e, u16 a, u16 b) {
    Entity *enemy;
    if ((Random() & 0x3f) < 2) {
        enemy = GetEnemyWork(9);
        if (enemy != NULL) {
            ObjPosCopy(e, enemy);
            enemy->type = e->type;
            if (b <= 0x24) {
                RewCellOne(0x4f, a, 0x4000);
            } else {
                RewCellOne(0x78, a, 0x8000);
            }
        }
        return TRUE;
    }
    return FALSE;
}
