#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "actor/object/tama11.h"
#include "actor/object/tama11_2.h"
#include "engine/frame_counter.h"

// Actor tama11: a flying shot with several types that can be thrown back at its parent.

// Entity sprite settings word (0x1c)
#define SPRITE_WORD(e) (*(u32 *)&(e)->spriteSettings)

// Runs the state table entry of the actor; once the parent is gone (health 0) the actor is removed
void Tama11(Entity *e) {
    Entity *parent;

    tama11_actions[e->action](e);
    parent = e->parent;
    if (parent == NULL || e->health == 0) {
        return;
    }
    if (parent->health != 0) {
        return;
    }
    HajikeSet(e);
    PutObjWork(e);
}

// tama11_init (0x0207fe64): sets up the actor. Type 0 starts at action 1; other types start at action 2 with the sprite pieces and the timers
void tama11_init(Entity *e) {
    if (e->type == 0) {
        e->action = 1;
    } else {
        e->action = 2;
        e->spriteSettings.palette = e->timer + 7;
        e->spriteSettings.basePalette = e->spriteSettings.palette;
        VARS(Tama11Vars, e)->expireTimer = 0x14;
        e->statusFlags &= 0x7f;
        e->speed = 0x100;
        VARS(Tama11Vars, e)->phaseLength = gameState.level + 1;
    }
    e->timer = Random();
    e->spriteSettings.draw = 1;
    VARS(Tama11Vars, e)->fiveMoveTimer = 5;
    e->groundFxOffsetY = 8;
    e->hitbox = tama11_hitbox;
    InitAnimationForceUpdate(e, 0);
    e->spriteSettings.oamPriority = 1;
    e->spriteSettings.drawList = e->spriteSettings.oamPriority;
}

// tama11_move0: changes direction on contact, then updates the sprite and shared movement timer.
void tama11_move0(Entity *e) {
    u8 direction;
    u8 frameCount;

    if ((e->contactFlags & 0x80) != 0) {
        if ((u8)(e->contactFlags - 0x84) <= 0x87) {
            if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0 || e->type == 0) {
                direction = e->knockbackDirection;
            } else {
                direction = CalculateDirectionToEntity(e, e->parent);
            }
            // Preserve the original direction store before the frame-counter read.
            *(volatile u8 *)&e->direction = direction;
            frameCount = *(volatile u8 *)&VARS(Tama11Vars, e)->frameCounter;
            if (frameCount < 0xa) {
                frameCount++;
                VARS(Tama11Vars, e)->frameCounter = frameCount;
            }
            EnqueueSFX(0xb4);
        }
    }
    e->timer = e->timer + 1;
    e->spriteSettings.palette = ((e->timer & 0x3) + 7) & 0xf;
    e->spriteSettings.basePalette = e->spriteSettings.palette;
    fiveMove(e);
}

// tama11_move1: the flying object. Counts down expireTimer, then on contact steps its subtimer and either re-rolls
// the sprite (phase 1) or switches to action 1 (phase 2), then plays SFX 0xb4 and runs fiveMove.
void tama11_move1(Entity *e) {
    if (VARS(Tama11Vars, e)->expireTimer != 0) {
        VARS(Tama11Vars, e)->expireTimer--;
        if (VARS(Tama11Vars, e)->expireTimer == 0) {
            e->statusFlags |= 0x80;
        }
    }
    if (e->contactFlags & 0x80) {
        if (e->spriteSettings.palette - 7 == e->contactedEntity->type && (u8)(e->contactFlags - 0x84) <= 0x87) {
            e->subtimer++;
            VARS(Tama11Vars, e)->frameCounter++;
            if (VARS(Tama11Vars, e)->phaseLength > e->subtimer) {
                e->iframes = 0xf0;
                u32 roll = Random() % (gameState.playerCount - 1);
                e->spriteSettings.palette = tama11_spriteTable[e->spriteSettings.palette][roll];
                e->spriteSettings.basePalette = e->spriteSettings.palette;
                if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) || Knife_Single_SinglePlay_GetInstance()[1] != 0) {
                    e->direction = e->knockbackDirection;
                } else {
                    e->direction = CalculateDirectionToEntity(e, playerWork[e->spriteSettings.basePalette - 7].entity);
                }
            } else {
                e->action = 1;
                e->type2 |= 2;
                if (KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
                    e->direction = e->knockbackDirection;
                } else {
                    e->direction = CalculateDirectionToEntity(e, e->parent);
                }
            }
            EnqueueSFX(0xb4);
        }
    }
    fiveMove(e);
}

// prtDamage: hits the parent with damage 0x14 (or 5 for type 0) and drops a rupee.
void prtDamage(Entity *e) {
    u8 damage;

    e->parent->contactFlags = 0xff;
    e->parent->iframes = 0x3c;
    damage = e->type != 0 ? 0x14 : 5;
    if (e->parent->health > damage) {
        e->parent->health -= damage;
    } else {
        e->parent->health = 0;
    }
    if (e->type == 0) {
        Entity *parent = e->parent;
        u8 dropKind = parent->type2;

        parent->type2 = dropKind + 1;
        EmBossDropRupee(e, dropKind, 0, 0);
    } else {
        EmBossDropRupee(e, VARS(Tama11Vars, e)->frameCounter, 0, 0);
    }
    SoundReqClipped(e, 0x2d);
}

// fiveMove: shared per-frame update for the throw family, with the five-frame timer.
void fiveMove(Entity *e) {
    VARS(Tama11Vars, e)->fiveMoveTimer--;
    if (e->type2 & 1) {
        if (VARS(Tama11Vars, e)->fiveMoveTimer == 0) {
            Entity *disp;

            VARS(Tama11Vars, e)->fiveMoveTimer = 5;
            disp = ((Entity * (*)(Entity *, u8, u8, u8)) SetDisp)(e, 0, 1, 0);
            if (disp != NULL) {
                disp->animIndex = 1;
            }
        }
    }
    UpdateAnimationSingleFrame(e);
    tamaMoveFree(e);
    if (e->type2 & 2) {
        if (CheckEntityTouch(e, e->parent)) {
            prtDamage(e);
            PutObjWork(e);
            return;
        }
    }
    if (e->wallFlags != 0) {
        PutObjWork(e);
    }
}

// Throw: dispatches on subAction through Throw_stateTable unless the game is paused, then runs DrawEntity.
void Throw(Entity *e) {
    if (objActionsFrozen == 0) {
        Throw_stateTable[e->subAction](e);
    }
    DrawEntity(e);
}
