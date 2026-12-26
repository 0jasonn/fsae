// tama11_throw_init (0x02080320): the sprite-settings store order (palette after the tileLo/animation setup) matches the ROM.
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
        e->carryFlags = linked->carryFlags;
        linked->spriteSettings.drawList = owner->spriteSettings.drawList;
    } else {
        index = e->subtimer;
        params = tama11_throwParams[0];
        linked = e;
        e->child = e;
        e->action = 2;
        e->tileLo = params[index * 4 + 1];
        e->spriteSettings.palette = params[index * 4 + 2];
        e->spriteIndex = 0xb;
        e->spriteSettings.draw = 1;
        e->spriteSettings.tileHi = 3;
        InitAnimationForceUpdate(e, params[index * 4]);
        if (gameState.themeNo == 3 && e->subtimer == 0) {
            e->spriteSettings.basePalette = 5;
            e->spriteSettings.palette = e->spriteSettings.basePalette;
        }
        e->carryFlags = 0;
        e->spriteSettings.drawList = owner->spriteSettings.drawList;
        PlLiftSync(owner);
    }
    VARS(Tama11Vars, e)->copiedKind = linked->objKind;
    VARS(Tama11Vars, e)->copiedId = linked->objId;
}
