#include "engine/functions.h"
#include "global.h"
#include "actor/object/bomb.h"
#include "actor/object/bomb_flash.h"
#include "engine/player.h"
#include "actor/object/bomb_init.h"
#include "engine/obj_list.h"

// Bomb actor (module bomb). Address -> name:
//   0x02023d78 Bomb (main, runs the state handler and the fuse and flash timers)
//   0x02023f58 bomb_init (sets up the fuse, the hitbox and the helper object that carries the fuse timer)
//   0x0202406c bomb_move, bomb_lift, bomb_throw_init, bomb_clearThrowFlag, bomb_setThrowFlag4, bomb_throw_end,
//   bomb_delete, bomb_end (original names from the debug build)

typedef struct Vars_Bomb {
    u8 unk_00[0x60];
    s32 flashPhase; // 0x60: phase of the flash (bombFlash), moved by 0x10 per frame and toggled at the end of a cycle
    u16 fireTimer; // 0x64: non-zero while the bomb is being set off (bombFire runs instead of the state handler)
} Vars_Bomb;

extern const EntityFunc bomb_actions[]; // state handlers, indexed by e->action
extern const u8 bomb_explodeHitbox[]; // hitbox of the bomb after it was set off
extern KnifeObjAffineSrcData scrollArgs;
extern const u8 bomb_hitbox[]; // hitbox of a bomb (bomb_hitbox) // affine source for the flash: scale 0x100, 0x100, angle 0

// Bomb main: runs the state handler while the game is not frozen (or the bomb is idle), and the flash and fuse
// timers, then the common object update.
void Bomb(Entity *e) {
    Entity *child;

    if (objActionsFrozen == 0 || e->action == 0) {
        if (VARS(Vars_Bomb, e)->fireTimer != 0) {
            bombFire(e);
        } else {
            bomb_actions[e->action](e);
            UpdateAnimationSingleFrame(e);
            if (e->action != 3) {
                if (e->timer != 0) {
                    e->timer--;
                    if (e->timer == 0) {
                        e->subtimer = 0x50;
                        e->linkedEntity = NULL;
                        *(u32 *)&e->spriteSettings = (*(u32 *)&e->spriteSettings & ~0x300) | 0x200;
                        AllocAffineSlot(e);
                        scrollArgs.data[0] = 0x100;
                        scrollArgs.data[1] = 0x100;
                        scrollArgs.data[2] = 0;
                        ObjAffineSet2(&scrollArgs, e);
                    }
                } else {
                    if (e->subtimer != 0) {
                        e->subtimer--;
                        if (e->subtimer == 0) {
                            if (e->action == 2 && e->subAction == 1) {
                                playerWork[e->type2].heldObject = 0;
                            }
                            FreeAffineSlot(e);
                            e->action = 3;
                            e->hitbox = bomb_explodeHitbox;
                            e->groundFxOffsetY = 0;
                            e->timer = 0xf;
                            e->spriteSettings.draw = 0;
                            child = GetObjWork();
                            if (child != NULL) {
                                child->objId = 0x20;
                                child->objKind = 6;
                                child->type = e->type;
                                child->x.WORD = e->x.WORD;
                                child->y.WORD = e->y.WORD;
                                child->z.WORD = e->z.WORD;
                                child->layer = e->layer;
                                child->spriteSettings.oamPriority = e->spriteSettings.oamPriority;
                                RegistObjWork(6, child);
                            }
                            TaimatuIgnition(e, 3);
                            BombWallCk(e);
                        } else {
                            bombFlash(e);
                        }
                    }
                }
            }
        }
    }
    DrawEntity(e);
}

// Bomb actor setup: starts the fuse (timer 0xf0, or 0xf for the immediate types), sets the hitbox, and spawns the
// helper object that carries the fuse timer.

void bomb_init(Entity *e) {
    Entity *child;

    e->spriteSettings.draw = 1;
    e->action++;
    e->groundFxOffsetY = 4;
    if (e->type == 0xff) {
        e->timer = 0xf;
    } else if (e->type == 0xfe) {
        e->timer = 0xf;
        e->type = 0xff;
    } else {
        e->timer = 0xf0;
    }
    e->hurtType = 0x16;
    e->attackDamage = 8;
    e->attackKnockback = 0xc;
    e->statusFlags = 8;
    e->hitbox = bomb_hitbox;
    e->hitType = 0xb;
    e->tileLo = 0xce;
    e->spriteSettings.tileHi = 3;
    e->spriteSettings.basePalette = 1;
    e->spriteSettings.palette = e->spriteSettings.basePalette;
    e->spriteIndex = 9;
    e->carryFlags = 0;
    InitAnimationForceUpdate(e, 5);
    child = GetObjWork();
    if (child != NULL) {
        child->parent = e;
        child->objId = 4;
        child->objKind = 8;
        VARS(Vars_Bomb, child)->fireTimer = 1;
        child->type = 0xff;
        RegistObjWork(2, child);
    }
}

// Clears the timer and sets subtimer 1 once the bomb is no longer carried, then runs the shared object update.
void bomb_move(Entity *e) {
    if (VARS(BombVars, e)->carrierLink != 0) {
        e->timer = 0;
        e->subtimer = 1;
    }
    HandleTileHazard(e);
}

// Lifted: forgets the carrier and runs the handler for the current subaction.
void bomb_lift(Entity *e) {
    VARS(BombVars, e)->carrierLink = 0;
    bomb_liftTable[e->subAction](e);
}

// Throw start: advances the subaction; on the first frame (timer and subtimer both 0) sets the bomb's flying state and
// spawns its child object, then runs the shared update with the template of type2.
void bomb_throw_init(Entity *e) {
    Entity *tmpl;
    Entity *child;

    tmpl = playerWork[e->type2].entity;
    e->subAction++;
    if (e->timer == 0 && e->subtimer == 0) {
        e->timer = 0xf0;
        e->hurtType = 0x16;
        e->attackDamage = 0xa;
        e->attackKnockback = 0xc;
        e->statusFlags = 8;
        e->hitbox = bomb_hitbox;
        e->hitType = 0xb;
        e->tileLo = 0xce;
        e->spriteSettings.draw = 1;
        e->spriteSettings.tileHi = 3;
        e->spriteSettings.basePalette = 1;
        e->spriteSettings.palette = e->spriteSettings.basePalette;
        e->spriteIndex = 9;
        e->carryFlags = 0;
        InitAnimationForceUpdate(e, 5);
        child = GetObjWork();
        if (child != NULL) {
            child->parent = e;
            child->objId = 4;
            child->objKind = 8;
            *(u16 *)child->unk_64 = 1;
            child->type = 0xff;
            RegistObjWork(2, child);
        }
    }
    CopyPosition(e, tmpl);
}

// Clears groundFxOffsetY (no shadow or ripple), used when the bomb is not thrown.
void bomb_clearThrowFlag(Entity *e) {
    e->groundFxOffsetY = 0;
}

// Sets groundFxOffsetY to 4 when the throw starts, which also turns the shadow on.
void bomb_setThrowFlag4(Entity *e) {
    e->groundFxOffsetY = 4;
}

// End of a throw: steps the action back, resets the subaction and caps the timer at 0x3c.
void bomb_throw_end(Entity *e) {
    e->action--;
    e->subAction = 0;
    if (e->timer > 0x3c) {
        e->timer = 0x3c;
    }
}

// Removes the bomb from the object list.
void bomb_delete(Entity *e) {
    PutObjWork(e);
}

// Counts the timer down; the bomb is removed when it runs out.
void bomb_end(Entity *e) {
    if (e->timer-- == 0) {
        PutObjWork(e);
    }
}
