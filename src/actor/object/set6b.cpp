#include "engine/functions.h"
#include "global.h"

// Set6b actor (module set6b). Address -> name:
//   0x0206127c Set6b (provisional: dispatches e->action through data_02115a4c)
//   0x02061298 set6b_init
//   0x02061330 set6b_wait
//   0x020613b4 set6b_move
//   0x0206140c set6b_tidimu (original name)

extern const EntityFunc data_02115a4c[]; // indexed by e->action
extern s16 scrollArgs[3];

void Set6b(Entity *e) {
    data_02115a4c[e->action](e);
}

void set6b_init(Entity *e) {
    u8 action;

    action = e->action;
    e->spriteSettings.draw = 1;
    e->spriteSettings.drawList = 0;
    e->action = action + 1;
    e->spriteSettings.oamPriority = 0;
    e->timer = 0xfc;
    AllocAffineSlot(e);
    scrollArgs[1] = 0x200;
    scrollArgs[0] = scrollArgs[1];
    scrollArgs[2] = 0;
    ObjAffineSet2((const KnifeObjAffineSrcData *)scrollArgs, e);
    e->z.HALF.HI = 0x10;
    if (e->type == 0) {
        func_020859a0(e, 0, 3);
        SoundReq(0x19);
    } else {
        InitAnimationForceUpdate(e, 0);
    }
}

// set6b_wait, 0x02061330. Animates; when the timer runs out reloads it with 0xb4 and moves on, otherwise scales the
// sprite by 0x100 + timer, lifts it by timer / 16 and counts the timer down by 4.
void set6b_wait(Entity *e) {
    if (e->type == 0) {
        func_02085934(e, 3);
    } else {
        UpdateAnimationSingleFrame(e);
    }
    if (e->timer != 0) {
        scrollArgs[1] = e->timer + 0x100;
        scrollArgs[0] = scrollArgs[1];
        scrollArgs[2] = 0;
        ObjAffineSet2((KnifeObjAffineSrcData *)scrollArgs, e);
        e->z.HALF.HI = e->timer >> 4;
        e->timer -= 4;
    } else {
        e->action++;
        e->timer = 0xb4;
    }
}

void set6b_move(Entity *e) {
    if (e->timer != 0) {
        e->timer--;
    } else {
        e->action++;
        CockpitOff();
        SoundReq(0xad);
    }
    if (e->type == 0) {
        func_02085934(e, 3);
    } else {
        UpdateAnimationSingleFrame(e);
    }
}

void set6b_tidimu(Entity *e) {
    int next;

    if (e->type == 0) {
        func_02085934(e, 3);
    } else {
        UpdateAnimationSingleFrame(e);
    }
    if (e->timer < 0xfc) {
        next = e->timer + 4;
        e->timer = (u8)next;
        scrollArgs[1] = (next & 0xff) + 0x100;
        scrollArgs[0] = scrollArgs[1];
        scrollArgs[2] = 0;
        ObjAffineSet2((const KnifeObjAffineSrcData *)scrollArgs, e);
        e->z.HALF.HI = e->timer >> 4;
    } else {
        FreeAffineSlot(e);
        PutObjWork(e);
    }
}
