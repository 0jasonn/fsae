#include "engine/functions.h"
#include "global.h"
#include "actor/object/set11.h"

// set11_init, 0x020635d8: shows the actor, sets its hitbox and status, starts the first action, resets the
// affine scale to 1.0 and updates the cell below it.
void set11_init(Entity *e) {
    e->spriteSettings.b0 = 1;
    e->unk_2e = 0;
    e->statusFlags = 0xd8;
    *(u8 *)&e->attackKnockback = 0xf4;
    e->unk_40 = 0x35;
    e->poseId = 0xd;
    e->hitbox = data_020d9f66;
    e->unk_5c = 0x7ff;
    e->action++;
    func_02085cf8(e);
    InitAnimationForceUpdate(e, 0);
    scrollArgs[0] = 0x100;
    scrollArgs[1] = 0x100;
    scrollArgs[2] = 0;
    ObjAffineSet2((const KnifeObjAffineSrcData *)scrollArgs, e);
    func_02084180(e);
}
