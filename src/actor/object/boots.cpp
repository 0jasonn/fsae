#include "engine/functions.h"
#include "global.h"
#include "engine/player.h"
#include "game/zmem.h"
#include "actor/object/boots_init.h"
#include "types.h"
#include "actor/object/boots_plsync.h"
#include "actor/object/boots.h"

// Boots actor (module boots). Address -> name:
//   0x02024498 Boots
//   0x020244d4 boots_init
//   0x020245d0 boots_move
//   0x020246b4 boots_plsync
//   0x020247b4 boots_nop

extern const EntityFunc data_020ce524[]; // state handlers, indexed by e->action
extern u8 data_0212c4b8; // non-zero while the object update is frozen

void boots_move(Entity *e);
void func_02084180(Entity *e);

// Boots main: runs the state handler while the game is not frozen, then the common object update.
void Boots(Entity *e) {
    if (data_0212c4b8 == 0) {
        data_020ce524[e->action](e);
    }
    func_020857c8(e);
}

// boots_init (0x020244d4): takes the weapon slot of its owner, copies the start-up state from the owner's entity and
// allocates the hitbox buffer. Removed at once when the owner's boots flags are clear.
void boots_init(Entity *e) {
    Entity *owner;

    owner = playerWork[e->type].entity;
    if (playerWork[e->type].hitFlags != 0) {
        playerWork[e->type].weapon = e;
        e->action++;
        e->unk_1b = 0x60;
        e->spriteSettings.b16 = 3;
        e->unk_20 = owner->unk_20;
        e->spriteSettings.b6 = owner->spriteSettings.b6;
        e->attackDamage = (playerWork[e->type].nutBits.b0 << 1) + 3;
        e->attackKnockback = 6;
        e->unk_5c = 0x600;
        e->unk_40 = 0x10;
        e->poseId = 3;
        e->hitbox = zMalloc(8);
        func_0208ab14(e, owner);
        func_02084180(e);
        boots_move(e);
        return;
    }
    PutObjWork(e);
}

// Per-frame update of the boots object: while its owner is the object itself and the flags say worn it takes the owner's
// state (plsync), otherwise the object frees its hitbox and is put away.
void boots_move(Entity *e) {
    Entity *tmpl;
    Entity *owner;
    u8 flags;

    tmpl = playerWork[e->type].entity;
    e->iframes = 0;
    owner = playerWork[e->type].weapon;
    if (owner != e) {
        zFree((void *)e->hitbox);
        func_020841b0(e);
        PutObjWork(e);
        return;
    }
    flags = playerWork[e->type].hitFlags;
    if (flags == 0) {
        zFree((void *)e->hitbox);
        func_020841b0(e);
        playerWork[e->type].weapon = NULL;
        PutObjWork(e);
        return;
    }
    if ((flags & 0x40) != 0 && (flags & 0x80) == 0) {
        e->spriteSettings.b0 = 1;
        e->statusFlags = 0xad;
        boots_plsync(e, tmpl);
        return;
    }
    e->spriteSettings.b0 = e->statusFlags = 0;
}

// boots_plsync (0x020246b4): copies the template's sprite flip to the boots, inverted when bit 1 of animationState is set.

extern const s8 data_020ce52c[];           // hitbox offsets, four bytes per pair of animation states
extern const s8 data_020ce51c[];           // (x, y) offsets per animation state, pairs of signed bytes

void boots_plsync(Entity *e, Entity *tmpl) {
    s8 *hitbox;
    u8 anim;
    int index;

    e->animationState = tmpl->animationState & 0xe;
    if (e->animationState & 2) e->spriteSettings.flipX = tmpl->spriteSettings.flipX ^ 1; else e->spriteSettings.flipX = tmpl->spriteSettings.flipX;
    if (tmpl->unk_23 >= 0x9c && tmpl->unk_23 < 0xa0) {
        e->unk_21 = tmpl->unk_21 - 8;
    } else {
        e->unk_21 = 0xff;
    }
    ((s8 *)e->hitbox)[0] = data_020ce52c[(e->animationState >> 1) * 4];
    ((s8 *)e->hitbox)[1] = data_020ce52c[(e->animationState >> 1) * 4 + 1];
    ((s8 *)e->hitbox)[6] = data_020ce52c[(e->animationState >> 1) * 4 + 2];
    ((s8 *)e->hitbox)[7] = data_020ce52c[(e->animationState >> 1) * 4 + 3];
    anim = e->animationState & 0xe;
    func_0208a224(e, 0, data_020ce51c[anim], data_020ce51c[anim + 1]);
}

// Empty action of the boots object (entry of its action table at 0x021165b4), directly after boots_plsync.
void boots_nop(Entity *e) {
}
