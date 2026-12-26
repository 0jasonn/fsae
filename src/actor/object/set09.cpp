#include "engine/functions.h"
#include "global.h"
#include "actor/object/setcommon.h"
#include "actor/object/set09.h"
#include "actor/object/object_handlers.h"
#include "game/cockpit.h"
#include "engine/em12_type_masks.h"

// Set09 actor (module set09). Address -> name:
//   0x02062bb8 Set09
//   0x02062bd4 set09_init
//   0x02062ce4 set09_wait
//   0x02062d90 set09_initset
//   0x02062dc4 set09_move
//   0x02062e14 set09_wait2 (original name)
//   0x02062e30 set09_swon

extern const EntityFunc set09_actions[]; // indexed by e->action
void BgmSet(void);
void set6b_setenemy(Entity *e, u8 index);

void Set09(Entity *e) {
    set09_actions[e->action](e);
}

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

void set09_initset(Entity *e) {
    if (CountBits(VARS(Vars_Set09, e)->usedSlotBits) >= e->timer) {
        e->action = 3;
        return;
    }
    set6b_setenemy(e, 0);
}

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
