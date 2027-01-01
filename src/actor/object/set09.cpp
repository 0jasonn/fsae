#include "engine/functions.h"
#include "global.h"
#include "actor/object/setcommon.h"
#include "actor/object/set09.h"
#include "actor/object/object_handlers.h"
#include "game/cockpit.h"
#include "engine/em12_type_masks.h"

// Enemy wave (module set09), set object 9: once its switch flags are set, spawns the enemies of a list and reports when
// they are gone.

void BgmSet(void);
void set6b_setenemy(Entity *e, u8 index);

void set09_init(Entity *e);
void set09_wait(Entity *e);
void set09_initset(Entity *e);
void set09_move(Entity *e);
void set09_wait2(Entity *e);

// Indexed by e->action
static const EntityFunc set09_actions[] = {set09_init, set09_wait, set09_initset, set09_move, set09_wait2, set09_swon};

// Runs the handler of the current action.
void Set09(Entity *e) {
    set09_actions[e->action](e);
}

// Reads the enemy list (area info y), prepares its random cell sets, limits timer (enemies out at once) to the list
// length and turns the time x from seconds into frames.
void set09_init(Entity *e) {
    const u16 *info;
    u16 count;
    u16 word;
    u16 kind;
    s16 x = e->x.HALF.HI;
    e->action = 1;
    e->unk_16 = x;
    e->x.HALF.HI = x * 0x3c;
    info = (const u16 *)GetInfoAdrs(e->areaIndex, e->y.HALF.HI);
    VARS(Vars_Set09, e)->info = info;
    count = 0;
    for (word = info[0]; word != 0xffff; word = (info += 4)[0]) {
        kind = (word & 0xe000) >> 13;
        if ((u16)(kind + 0xfffe) <= 1) {
            GetCellsInRandomSet(((info[2] & 0xfc0) >> 6) + (info[3] & 0xfc0), (info[2] & 0x3f) + 1, (info[3] & 0x3f) + 1);
        }
        count++;
    }
    if (e->timer == 0 || count < e->timer) {
        e->timer = count;
    }
    if (e->type == 0xff) {
        e->action++;
        return;
    }
    VARS(Vars_Set09, e)->typeBits = ParseTypeBits(e->type);
}

// Waits for all type bits; then plays sounds and, when a time was set, starts the battle music.
void set09_wait(Entity *e) {
    if (VARS(Vars_Set09, e)->typeBits != (VARS(Vars_Set09, e)->typeBits & em12_typeMasks[e->areaIndex])) {
        return;
    }
    if (e->objId != 0x70 && e->objId != 0x71) {
        SoundReq(0x80020000);
        SoundReq(0x800d01a7);
    }
    if (e->unk_16 != 0) {
        if (e->objId != 0x70 && e->objId != 0x71) {
            SoundReq(0x1a1);
            gameState.currentBgmId = 0x1a1;
        }
        if (e->objId == 9) {
            u8 count52 = gameState.battleBgmCount;
            gameState.battleBgmCount = count52 + 1;
        }
    }
    e->action = 2;
}

// Spawns one enemy of the list per frame until timer of them are out.
void set09_initset(Entity *e) {
    if (CountBits(VARS(Vars_Set09, e)->usedSlotBits) >= e->timer) {
        e->action = 3;
        return;
    }
    set6b_setenemy(e, 0);
}

// Spawns again (with a delay of 0x5a) while fewer than timer list entries are marked used, and counts the time down; at
// 0 goes on.
void set09_move(Entity *e) {
    if (CountBits(VARS(Vars_Set09, e)->usedSlotBits) < e->timer) {
        set6b_setenemy(e, 0x5a);
    }
    if (e->x.HALF.HI == 0) {
        return;
    }
    e->x.HALF.HI = e->x.HALF.HI - 1;
    if (e->x.HALF.HI == 0) {
        e->action = 4;
    }
}

// Waits until no spawned enemy is left, then starts the 0x3c frame end delay.
void set09_wait2(Entity *e) {
    if (VARS(Vars_Set09, e)->spawnCount == 0) {
        e->action = 5;
        e->timer = 0x3c;
    }
}

// set09_swon, 0x02062e30: after its timer runs out marks its type2 bit in the area mask, plays the switch sound,
// updates the enemy counter and the music, and removes itself.
void set09_swon(Entity *e) {
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    if (e->type2 != 0xff) {
        em12_typeMasks[e->areaIndex] |= flagBits[e->type2 & 0x1f];
    }
    if (!(e->type2 & 0x80)) {
        if (e->objId != 0x6f && e->objId != 0x70) {
            SoundReq(0x10);
        }
    }
    if (e->unk_16 != 0) {
        if (gameState.battleBgmCount != 0) {
            if (e->objId == 9) {
                gameState.battleBgmCount--;
            }
        }
        if ((e->objId == 9 && gameState.battleBgmCount == 0) || (e->objId == 0x71 && gameState.currentBgmId == 0x1a1)) {
            gameState.currentBgmId = 0;
            BgmSet();
        }
    }
    PutObjWork(e);
}
