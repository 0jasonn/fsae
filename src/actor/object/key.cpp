#include "engine/functions.h"
#include "global.h"
#include "actor/object/key.h"

extern EntityFunc plateTable[];        // plateTable
extern EntityFunc kumo0Table[];        // kumo0Table
extern EntityFunc keyKazanTable[];     // keyKazanTable
extern s16 kumo0InitTable[];          // kumo0InitTable, [type][3] flat
extern const u8 key_frameIndexByType[];         // key_frameIndexByType, indexed by type2
extern u8 keyInitBankTable[];          // keyInitBankTable, indexed by type2
extern const s16 trigTable[];
#include "engine/effect_state.h"

void key_pos_set(Entity *e);

// On its first frame places itself and takes its frame from the entry of its type (key_initTable).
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
    pos = key_initTable + e->type * 3;
    e->x.HALF.HI = pos[0];
    e->y.HALF.HI = pos[1];
    e->frameIndex = pos[2];
}

// Runs the handler of the current action.
void key_plate(Entity *e) {
    plateTable[e->action](e);
}

// Takes its position and frame from the entry of its type (key_initTable).
void key_plate_init(Entity *e) {
    u8 action = e->action;
    u8 nextAction;
    s16 *pos;
    nextAction = action + 1;
    e->action = nextAction;
    e->spriteSettings.oamPriority = 0;
    e->spriteSettings.drawList = 0;
    e->spriteSettings.draw = 2;
    pos = key_initTable + e->type * 3;
    e->x.HALF.HI = pos[0];
    e->y.HALF.HI = pos[1];
    e->frameIndex = pos[2];
}

// Moves down 4 pixels a frame to y = 8, then starts a wait of 0x5a frames.
void plate_appear(Entity *e) {
    e->y.HALF.HI += 4;
    if (e->y.HALF.HI < 8) {
        return;
    }
    e->y.HALF.HI = 8;
    e->action++;
    e->timer = 0x5a;
}

// Counts the timer down and then goes to the next action.
void plate_wait(Entity *e) {
    e->timer--;
    if (e->timer == 0) {
        e->action++;
    }
}

// Moves up 4 pixels a frame and is removed above y = -0x20.
void plate_out(Entity *e) {
    e->y.HALF.HI -= 4;
    if (e->y.HALF.HI >= -0x20) {
        return;
    }
    PutObjWork(e);
}

// Cloud: runs the handler of the current action.
void kumo0(Entity *e) {
    kumo0Table[e->action](e);
}

// Sets up the cloud: direction 8, a random speed from 0x40 to 0x7f and the frame of its type.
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

// Moves the cloud and wraps it from x above 0x140 to x = -0x80.
void kumo0_move(Entity *e) {
    MoveDir(e);
    if (e->x.HALF.HI > 0x140) {
        e->x.HALF.HI = -0x80;
    }
}

// Runs the handler of the current action.
void key_kazan(Entity *e) {
    keyKazanTable[e->action](e);
}

// Places e on the circle around (0x80, 0x6c): radius effectState.stepTimer, angle posIndex.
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

// After its delay, moves along the circle by effectState.stepIndex each frame; removed with a sound once
// effectState.progress reaches 2.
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
