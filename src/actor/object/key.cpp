#include "engine/functions.h"
#include "global.h"
#include "actor/object/key.h"

extern EntityFunc plateTable[];        // plateTable
extern EntityFunc kumo0Table[];        // kumo0Table
extern EntityFunc keyKazanTable[];     // keyKazanTable
extern s16 data_02115c78[];           // shared with door_silver_init, [type][3] flat
extern s16 kumo0InitTable[];          // kumo0InitTable, [type][3] flat
extern const u8 key_frameIndexByType[];         // key_frameIndexByType, indexed by type2
extern u8 keyInitBankTable[];          // keyInitBankTable, indexed by type2
extern const s16 trigTable[];
#include "engine/effect_state.h"

void key_pos_set(Entity *e);

// key_silver, 0x020695c8
void key_silver(Entity *e) {
    u8 action = e->action;
    u8 nextAction;
    s16 *pos;
    if (action != 0) {
        return;
    }
    nextAction = action + 1;
    e->action = nextAction;
    e->spriteSettings.draw = 2;
    e->spriteSettings.oamPriority = 0;
    e->spriteSettings.drawList = 1;
    pos = data_02115c78 + e->type * 3;
    e->x.HALF.HI = pos[0];
    e->y.HALF.HI = pos[1];
    e->frameIndex = pos[2];
}

// key_plate, 0x02069630
void key_plate(Entity *e) {
    plateTable[e->action](e);
}

// key_plate_init, 0x0206964c
void key_plate_init(Entity *e) {
    u8 action = e->action;
    u8 nextAction;
    s16 *pos;
    nextAction = action + 1;
    e->action = nextAction;
    e->spriteSettings.oamPriority = 0;
    e->spriteSettings.drawList = 0;
    e->spriteSettings.draw = 2;
    pos = data_02115c78 + e->type * 3;
    e->x.HALF.HI = pos[0];
    e->y.HALF.HI = pos[1];
    e->frameIndex = pos[2];
}

// plate_appear, 0x020696a8
void plate_appear(Entity *e) {
    e->y.HALF.HI += 4;
    if (e->y.HALF.HI < 8) {
        return;
    }
    e->y.HALF.HI = 8;
    e->action++;
    e->timer = 0x5a;
}

// plate_wait, 0x020696e0
void plate_wait(Entity *e) {
    e->timer--;
    if (e->timer == 0) {
        e->action++;
    }
}

// plate_out, 0x02069700
void plate_out(Entity *e) {
    e->y.HALF.HI -= 4;
    if (e->y.HALF.HI >= -0x20) {
        return;
    }
    PutObjWork(e);
}

// kumo0, 0x02069724
void kumo0(Entity *e) {
    kumo0Table[e->action](e);
}

// kumo0_init, 0x02069740
void kumo0_init(Entity *e) {
    u8 nextAction = e->action + 1;
    e->action = nextAction;
    e->spriteSettings.draw = 2;
    e->spriteSettings.oamPriority = 3;
    e->spriteSettings.drawList = 3;
    e->direction = 8;
    e->speed = (Random() & 0x3f) + 0x40;
    e->frameIndex = kumo0InitTable[e->type * 3];
}

// kumo0_move, 0x020697ac
void kumo0_move(Entity *e) {
    MoveDir(e);
    if (e->x.HALF.HI > 0x140) {
        e->x.HALF.HI = -0x80;
    }
}

// key_kazan, 0x020697cc
void key_kazan(Entity *e) {
    keyKazanTable[e->action](e);
}

// key_pos_set, 0x020697e8
void key_pos_set(Entity *e) {
    u8 index = VARS(Vars_Key, e)->posIndex;
    u8 scale = effectState.stepTimer;
    e->x.HALF.HI = ((scale * trigTable[index + 0x40]) >> 8) + 0x80;
    e->y.HALF.HI = ((scale * trigTable[index]) >> 8) + 0x6c;
}

// key_init, 0x0206983c: key of the intro; its palette depends on the scene state (effectState.selection), its start delay
// and the position on the circle on type2.
void key_init(Entity *e) {
    Vars_Key *v = VARS(Vars_Key, e);
    e->action++;
    e->spriteIndex = 0x8d;
    e->frameIndex = key_frameIndexByType[e->type2];
    e->tileLo = 0x30;
    e->spriteSettings.draw = 2;
    e->spriteSettings.oamPriority = 0;
    e->spriteSettings.drawList = 0;
    e->spriteSettings.tileHi = 2;
    switch (effectState.selection) {
    case 0:
        e->spriteSettings.palette = 0xb;
        break;
    case 1:
        CgLoad(0x24);
        e->spriteSettings.palette = keyInitBankTable[e->type2] + 0xb;
        break;
    case 2:
        e->spriteSettings.palette = 0xc;
        break;
    }
    e->timer = e->type2 * 0x15 + 0x3c;
    v->posIndex = 0x6a - e->type2 * 0x2a;
    key_pos_set(e);
}

// key_move, 0x02069930
void key_move(Entity *e) {
    Vars_Key *v = VARS(Vars_Key, e);
    if (effectState.progress >= 2) {
        SoundReq(0x200);
        PutObjWork(e);
        return;
    }
    if (e->timer != 0) {
        e->timer--;
        if (e->type2 == 0) {
            SoundReq(0x7e);
        }
        return;
    }
    v->posIndex += effectState.stepIndex;
    key_pos_set(e);
}
