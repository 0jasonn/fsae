#include "engine/functions.h"
#include "global.h"
#include "actor/object/ss.h"
#include "actor/object/effect_init.h"
#include "actor/object/set46.h"

// effect_tokishin.cpp: 0x0206e2c8 .. 0x0206e3d0, 3 functions. Address -> name:
//   0x0206e2c8 effect_tokishin, 0x0206e2e4 effect_tokishin_init, 0x0206e34c effect_tokishin_move

// effect_tokishin family (module effect_tokishin), 0x0206e2c8 .. 0x0206e2e4 (dispatcher only).
// Address -> name: 0x0206e2c8 effect_tokishin, 0x0206e2e4 effect_tokishin_init, 0x0206e34c effect_tokishin_move

// Action table of effect_tokishin, effectTokishinTable
extern const EntityFunc effectTokishinTable[];

void effect_tokishin(Entity *e) {
    effectTokishinTable[e->action](e);
}

// 0x0206e2e4 (original name). Initialises the tokishin (sword beam) effect.
void effect_tokishin_init(Entity *e) {
    u8 action = e->action;

    e->action = action + 1;
    e->spriteSettings.b14 = 3;
    e->spriteSettings.b30 = 1;
    e->timer = 0x78;
    e->subtimer = 8;
    if (e->type == 0xa) {
        e->spriteSettings.b30 = 2;
    }
    set_pos(e);
    InitAnimationForceUpdate(e, e->type);
}

// effect_tokishin_move of the effect_tokishin module, 0x0206e34c .. 0x0206e3d0.
// Address -> name: 0x0206e34c effect_tokishin_move

void effect_tokishin_move(Entity *e) {
    e->unk_1b = 0xb0;
    e->spriteSettings.b20 = 6;
    e->spriteSettings.b16 = e->spriteSettings.b20;
    if (e->subtimer == 0) {
        e->spriteSettings.b0 = 1;
    } else {
        e->subtimer--;
        return;
    }
    UpdateAnimationSingleFrame(e);
    if (e->type2 == KNIFE_CURSOR_INDEX()) {
        return;
    }
    PutObjWork(e);
    e->unk_1b = 0x6a;
}
