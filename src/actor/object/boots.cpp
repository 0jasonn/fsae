#include "engine/functions.h"
#include "global.h"
#include "engine/player.h"
#include "game/zmem.h"
#include "actor/object/boots_init.h"
#include "types.h"
#include "actor/object/boots_plsync.h"
#include "actor/object/boots.h"
#include "engine/obj_list.h"

// Boots actor (module boots): the object that carries the hitbox and hit checks of the boots a player wears.

void boots_move(Entity *e);

static const EntityFunc boots_actions[] = {boots_init, boots_move}; // state handlers, indexed by e->action
// Hitbox (x offset, y offset, half width, half height) of the boots, four bytes per direction (animationState >> 1)
static const s8 boots_hitboxRects[] = {0, -18, 6, 8, 16, 0, 8, 6, 2, 11, 6, 8, -16, 0, 8, 6};
// (x, y) offset of the map cell that is checked, per direction
static const s8 boots_cellCheckOffsets[] = {0, -12, 12, 0, 0, 12, -12, 0};

// Boots main: runs the state handler while the game is not frozen, then the common object update.
void Boots(Entity *e) {
    if (objActionsFrozen == 0) {
        boots_actions[e->action](e);
    }
    DrawEntity(e);
}

// boots_init (0x020244d4): takes the weapon slot of its owner, copies the start-up state from the owner's entity and
// allocates the hitbox buffer. Removed at once when the owner's boots flags are clear.
void boots_init(Entity *e) {
    Entity *owner;

    owner = playerWork[e->type].entity;
    if (playerWork[e->type].hitFlags != 0) {
        playerWork[e->type].weapon = e;
        e->action++;
        e->spriteIndex = 0x60;
        e->spriteSettings.palette = 3;
        e->tileLo = owner->tileLo;
        e->spriteSettings.tileHi = owner->spriteSettings.tileHi;
        e->attackDamage = (playerWork[e->type].nutBits.power << 1) + 3;
        e->attackKnockback = 6;
        e->collisionMask = 0x600;
        e->hurtType = 0x10;
        e->hitType = 3;
        e->hitbox = zMalloc(8);
        CopyPosition(e, owner);
        AddCheckSlot(e);
        boots_move(e);
        return;
    }
    PutObjWork(e);
}

// Per frame: removes the object when it is no longer the owner's weapon or the owner's hitFlags are clear. With flag
// 0x40 set and 0x80 clear the boots are drawn and follow the owner (boots_plsync), else they are hidden and cannot hit.
void boots_move(Entity *e) {
    Entity *tmpl;
    Entity *owner;
    u8 flags;

    tmpl = playerWork[e->type].entity;
    e->iframes = 0;
    owner = playerWork[e->type].weapon;
    if (owner != e) {
        zFree((void *)e->hitbox);
        RemoveCheckSlot(e);
        PutObjWork(e);
        return;
    }
    flags = playerWork[e->type].hitFlags;
    if (flags == 0) {
        zFree((void *)e->hitbox);
        RemoveCheckSlot(e);
        playerWork[e->type].weapon = NULL;
        PutObjWork(e);
        return;
    }
    if ((flags & 0x40) != 0 && (flags & 0x80) == 0) {
        e->spriteSettings.draw = 1;
        e->statusFlags = 0xad;
        boots_plsync(e, tmpl);
        return;
    }
    e->spriteSettings.draw = e->statusFlags = 0;
}

// Matches the boots to the owner: direction, flip, frame (only during owner animations 0x9c to 0x9f) and hitbox, and
// checks the map cell at the offset for that direction.
void boots_plsync(Entity *e, Entity *tmpl) {
    s8 *hitbox;
    u8 anim;
    int index;

    e->animationState = tmpl->animationState & 0xe;
    if (e->animationState & 2) e->spriteSettings.flipX = tmpl->spriteSettings.flipX ^ 1; else e->spriteSettings.flipX = tmpl->spriteSettings.flipX;
    if (tmpl->animIndex >= 0x9c && tmpl->animIndex < 0xa0) {
        e->frameIndex = tmpl->frameIndex - 8;
    } else {
        e->frameIndex = 0xff;
    }
    ((Hitbox *)e->hitbox)->offsetX = boots_hitboxRects[(e->animationState >> 1) * 4];
    ((Hitbox *)e->hitbox)->offsetY = boots_hitboxRects[(e->animationState >> 1) * 4 + 1];
    ((Hitbox *)e->hitbox)->halfWidth = boots_hitboxRects[(e->animationState >> 1) * 4 + 2];
    ((Hitbox *)e->hitbox)->halfHeight = boots_hitboxRects[(e->animationState >> 1) * 4 + 3];
    anim = e->animationState & 0xe;
    HitCellRelative(e, 0, boots_cellCheckOffsets[anim], boots_cellCheckOffsets[anim + 1]);
}

// Empty action of the boots object (entry of its action table at 0x021165b4), directly after boots_plsync.
void boots_nop(Entity *e) {
}
