// tama11_throw_init (0x02080320): the sprite-settings store order (b16 after the unk_20/animation setup) matches the ROM.
#include "engine/functions.h"
#include "global.h"
#include "engine/player.h"
#include "actor/object/tama11.h"

// tama11_throw_init (0x02080320): sets up a thrown object. With a linked entity it copies that entity's position,
// otherwise it initialises itself and links to itself, then mirrors the throw's size bits and lifts the player.
void tama11_throw_init(Entity *e) {
    Entity *owner;
    Entity *linked;
    const u8 *params;
    u8 index;

    owner = playerWork[e->type].entity;
    linked = e->child;
    e->subAction++;
    e->hitbox = tama11_throwHitbox;
    if (linked != NULL) {
        e->x.WORD = linked->x.WORD;
        e->y.WORD = linked->y.WORD;
        e->z.WORD = linked->z.WORD;
        e->unk_1a = linked->unk_1a;
        linked->spriteSettings.b14 = owner->spriteSettings.b14;
    } else {
        index = e->subtimer;
        params = tama11_throwParams[0];
        linked = e;
        e->child = e;
        e->action = 2;
        e->unk_20 = params[index * 4 + 1];
        e->spriteSettings.b16 = params[index * 4 + 2];
        e->unk_1b = 0xb;
        e->spriteSettings.b0 = 1;
        e->spriteSettings.b6 = 3;
        InitAnimationForceUpdate(e, params[index * 4]);
        if (gameState.unk_8e == 3 && e->subtimer == 0) {
            e->spriteSettings.b20 = 5;
            e->spriteSettings.b16 = e->spriteSettings.b20;
        }
        e->unk_1a = 0;
        e->spriteSettings.b14 = owner->spriteSettings.b14;
        PlLiftSync(owner);
    }
    VARS(Tama11Vars, e)->copiedKind = linked->objKind;
    VARS(Tama11Vars, e)->copiedId = linked->objId;
}
