#include "engine/functions.h"
#include "engine/player.h"
#include "actor/object/set29.h"
#include "global.h"
#include "actor/enemy/rewcell_one.h"

// Actor set29: an animated object on one map cell that goes away when the cell changes. While the map is set up, it can
// be replaced by enemy 9.

void set29_init(Entity *e);
void set29_move(Entity *e);

static const EntityFunc set29StateTable[] = {set29_init, set29_move}; // indexed by action
static const u8 set29_paletteByType[] = {2, 1}; // palette index per type

// Set29 (0x02068bd8): runs the state function for the current action.
void Set29(Entity *e) {
    set29StateTable[e->action](e);
}

// set29_init (0x02068bf4): finds the BG cell under the object. While the game phase is not running yet
// (gameState.active 0) and the stage is not 5 or 6, the object is removed at once when test succeeds. Otherwise it
// remembers the cell and its value, picks its palette from set29_paletteByType and becomes visible.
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
    e->spriteSettings.palette = set29_paletteByType[e->type];
    e->action++;
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 0;
    e->drawFlags.sortPriority = 0;
    InitAnimationForceUpdate(e, 0);
}

// Restarts the animation with a random delay when it ends, and removes the object once its map cell changes.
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

// With 2 chances in 64, puts enemy 9 of the same type in place of the object, rewrites the cell at index a (which cell
// depends on b) and returns TRUE.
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
