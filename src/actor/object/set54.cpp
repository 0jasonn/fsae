#include "engine/functions.h"
#include "global.h"
#include "actor/object/pot.h"
#include "actor/object/door.h"
#include "engine/player.h"
#include "actor/object/rewdoor_knife.h"
#include "actor/object/set54_actions.h"

// set54.cpp: 0x02071a70 .. 0x02071c8c, 6 functions. Address -> name:
//   0x02071a70 set53_scrcheck, 0x02071ae0 set53_nop, 0x02071ae4 Set54, 0x02071b00 set54_init, 0x02071b6c set54_open,
//   0x02071bec set54_move

// Set53 and Set54 actors (module set54). Address -> name:
//   0x02071a70 set53_scrcheck (original name; returns the offset index of the first free check point)
//   0x02071ae0 set53_nop (no-op action, provisional name)
//   0x02071ae4 Set54 (original name)
//   0x02071b00 set54_init, 0x02071b6c set54_open, 0x02071bec set54_move

extern const s8 set53_scrcheckOffsets[]; // (dx, dy) pairs, indexed by direction index
extern const EntityFunc set54_actions[]; // indexed by e->action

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

void set53_nop(Entity *e) {
}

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

// Set54 door actor (module set54). Address -> name:
//   0x02071b6c set54_open (original name)
//   0x02071bec set54_move (original name)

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
