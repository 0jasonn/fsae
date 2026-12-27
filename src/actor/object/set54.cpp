#include "engine/functions.h"
#include "global.h"
#include "actor/object/pot.h"
#include "actor/object/door.h"
#include "engine/player.h"
#include "actor/object/rewdoor_knife.h"
#include "actor/object/set54_actions.h"

// Actor set54: a door that opens and closes by rewriting map cells. The file also holds set53_scrcheck and set53_nop of
// the rowing boat.

extern const s8 set53_scrcheckOffsets[]; // (dx, dy) pairs, indexed by direction index
extern const EntityFunc set54_actions[]; // indexed by e->action

// Looks for a side of other without collision, starting beside the boat (flag 0: the other side), and returns it as a
// direction.
u8 set53_scrcheck(Entity *e, Entity *other, u8 flag) {
    u8 idx;
    u8 dir;

    dir = e->animationState;
    if (flag == 0) {
        dir ^= 4;
    }
    idx = (dir + 2) & 6;
    if (GetCollisionDataRelativeToEntity(other, set53_scrcheckOffsets[idx], set53_scrcheckOffsets[idx + 1])) {
        do {
            idx = (idx + 2) & 6;
        } while (GetCollisionDataRelativeToEntity(other, set53_scrcheckOffsets[idx], set53_scrcheckOffsets[idx + 1]));
    }
    return idx << 2;
}

// Empty: called at the end of set53_move3. (Provisional name.)
void set53_nop(Entity *e) {
}

// Runs the handler of the current action.
void Set54(Entity *e) {
    set54_actions[e->action](e);
}

// set54_init, 0x02071b00. Starts the action, picks the door sprite row from the door type, and asks the map cell
// under the object to be rewritten.
void set54_init(Entity *e) {
    e->action = 1;
    e->timer = 4;
    e->type2 = DoorTypeCheck(e) * 0x18;
    SetTileIndex(0, MAP_CELL_INDEX(e->x.HALF.HI, e->y.HALF.HI), e->layer);
}

// Waits out the timer, then rewrites the door cells to the open state and plays the sound.
void set54_open(Entity *e) {
    const u16 *table;

    e->timer--;
    if (e->timer != 0) {
        return;
    }
    e->timer = 4;
    e->action = 2;
    if (gameState.stageNo == 1) {
        table = set54_openTableG1 + ((e->type & 3) * 6 + e->type2);
    } else {
        table = set54_openTableG0 + ((e->type & 3) * 6 + e->type2);
    }
    knife_rewDoor(e, table);
    SoundReqClipped(e, 0x11);
}

// Waits out the timer, then rewrites the door cells to the closed state and releases the object.
void set54_move(Entity *e) {
    const u16 *table;

    e->timer--;
    if (e->timer != 0) {
        return;
    }
    if (gameState.stageNo == 1) {
        if (e->type & 4) {
            table = set54_moveTableG1B + ((e->type & 3) * 6 + e->type2);
        } else {
            table = set54_moveTableG1A + ((e->type & 3) * 6 + e->type2);
        }
    } else {
        if (e->type & 4) {
            table = set54_moveTableG0B + ((e->type & 3) * 6 + e->type2);
        } else {
            table = set54_moveTableG0A + ((e->type & 3) * 6 + e->type2);
        }
    }
    knife_rewDoor(e, table);
    PutObjWork(e);
}
