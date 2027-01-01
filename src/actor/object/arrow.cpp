#include "engine/functions.h"
#include "global.h"
#include "actor/object/arrow.h"
#include "engine/obj_list.h"
#include "engine/player.h"
#include "engine/bg_buff.h"
#include "engine/frame_counter.h"
#include "engine/map_state.h"
#include "actor/object/setdisp.h"
#include "game/player.h"

// Arrow actor (module arrow): the main update, setup, the arrow held on the bow and in flight, and the states after the
// flight (stuck, knocked back).

void arrow_move(Entity *e);
void arrow_wait(Entity *e);
void arrow_kokin(Entity *e);

static const u8 arrow_hitboxSideways[8] = {0, 0, 4, 0, 0, 0, 8, 4}; // hitbox of an arrow flying left or right
// X offset of a new arrow from its owner at [animationState], y offset at [animationState + 1]
static const s8 arrow_spawnOffsets[8] = {-2, -1, 0, 0, 0, 0, 0, 0};
static const u8 arrow_hitboxUpDown[8] = {0, 0, 0, 0, 0, 4, 4, 8}; // hitbox of an arrow flying up or down
// State handlers, by e->action
static const EntityFunc arrow_stateTable[] = {arrow_init, arrow_move, arrow_wait, arrow_kokin};

// Arrow main: runs the state handler for e->action unless the global freeze flag is set, then the common object update.
void Arrow(Entity *e) {
    if (objActionsFrozen == 0) {
        arrow_stateTable[e->action](e);
    }
    DrawEntity(e);
}

// Arrow init. The owner is the entity of the player that shot it (playerWork[type]). With subtimer 0 this is the arrow
// held on the bow: it becomes the owner's weapon and spawns the bow effect. Otherwise it is a flying arrow that takes
// its direction, position, layer and hitbox from the owner.
void arrow_init(Entity *e) {
    Entity *effect;
    Entity *owner;
    u16 layer;

    owner = playerWork[e->type].entity;
    e->spriteSettings.palette = 0;
    e->action++;
    e->spriteSettings.draw = 1;
    e->spriteSettings.drawList = owner->spriteSettings.drawList;
    e->drawFlags.sortPriority = owner->drawFlags.sortPriority;
    e->animationState = owner->animationState;

    if (e->subtimer != 0) {
        e->attackKnockback = 0xf;
        e->hurtType = 0x15;
        e->hitType = 4;
        VARS(ArrowVars, e)->lifetime = 0x6a;
        e->spriteIndex = 9;
        if (e->attackDamage > 3) {
            e->speed = 0x400;
        } else {
            e->speed = 0x300;
        }
        e->direction = (owner->animationState & 0xe) << 2;
        e->tileLo = 0xc0;
        e->spriteSettings.tileHi = 3;
        e->x.HALF.HI = owner->x.HALF.HI + arrow_spawnOffsets[e->animationState];
        e->y.HALF.HI = owner->y.HALF.HI + arrow_spawnOffsets[1 + e->animationState];
        layer = owner->layer;
        if ((layer & 0xc000) == 0x8000) {
            e->type2 = 1;
        }
        e->layer = layer;
        e->spriteSettings.oamPriority = owner->spriteSettings.oamPriority;
        if (e->animationState == 2) {
            VARS(ArrowVars, e)->hitOffsetX = 5;
            e->spriteSettings.flipX = 1;
        } else if (e->animationState == 0) {
            VARS(ArrowVars, e)->hitOffsetY = -5;
        } else if (e->animationState == 4) {
            e->spriteSettings.flipY = 1;
            VARS(ArrowVars, e)->hitOffsetY = 5;
        } else {
            VARS(ArrowVars, e)->hitOffsetX = -5;
        }
        if (e->animationState == 2 || 6 == e->animationState) {
            e->hitbox = arrow_hitboxSideways;
            e->animIndex = 1;
        } else {
            e->hitbox = arrow_hitboxUpDown;
            e->animIndex = 2;
        }
        AddCheckSlot(e);
        if (e->attackDamage > 3) {
            e->animIndex += 0xd;
        }
        InitAnimationForceUpdate(e, e->animIndex);
        SoundReqClipped(playerWork[e->type].entity, 2);
        e->statusFlags = owner->statusFlags + 1;
        e->collisionMask = owner->collisionMask;
    } else {
        playerWork[e->type].weapon = e;
        CopyPosition(e, owner);
        e->attackDamage = 3;
        e->spriteIndex = 0x62;
        e->tileLo = owner->tileLo;
        e->spriteSettings.tileHi = owner->spriteSettings.tileHi;
        if ((owner->animationState >> 1) == 1) {
            e->spriteSettings.flipX = 1;
        }
        effect = GetSetWork(0x52, e->type, 1);
        if (effect != NULL) {
            effect->x.WORD = e->x.WORD;
            effect->y.WORD = e->y.WORD;
        }
    }
}

// Arrow move. A held arrow (subtimer 0) follows its owner, charges with the tame counter and fires a copy once the
// owner's animation frame flag is set; a flying one (subtimer set) moves until its lifetime ends, sticks into walls and
// bounces back off some attacks.
void arrow_move(Entity *e) {
    Entity *owner = playerWork[e->type].entity;
    u8 tame;

    if (e->subtimer != 0) {
        UpdateAnimationSingleFrame(e);
        if (VARS(ArrowVars, e)->lifetime < 0x18) {
            e->spriteSettings.draw ^= 1;
        }
        if (--VARS(ArrowVars, e)->lifetime == 0) {
            RemoveCheckSlot(e);
            PutObjWork(e);
            return;
        }
        if (CheckHitCell(e, 4, e->x.HALF.HI + (s16)VARS(ArrowVars, e)->hitOffsetX,
                          e->y.HALF.HI + (s16)VARS(ArrowVars, e)->hitOffsetY) != 0) {
            if (e->attackDamage > 3) {
                return;
            }
            RemoveCheckSlot(e);
            PutObjWork(e);
            return;
        }
        MoveDir(e);
        e->timer++;
        if (e->attackDamage > 3 && (e->timer & 7) == 0) {
            EffectSet(e, 0x14, 0);
        }
        if (e->type2 == 0) {
            UpdateProjectileLayer(e);
        }
        PlWeaponFireCheck(e);
        {
            BG_BUFF_ *bg = (BG_BUFF_ *)GetBgBuffAdrs(e->layer);
            s32 cell = ((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6);
            u16 index = (u16)(bg->screen[cell] & 0x7ff);
            u16 value = bg->cellMap[index];
            if (LookupPairValue(value, projectilePassCells) == 0 && GetActTileAtEntity(e) != 0x47 &&
                CheckPointBlocked(e, projectileMoveCheckTable, e->x.HALF.HI, e->y.HALF.HI) != 0) {
                e->action++;
                if (e->attackDamage > 3) {
                    e->animIndex -= 0xd;
                }
                e->timer = 0x1e;
                InitAnimationForceUpdate(e, e->animIndex + 2);
                RemoveCheckSlot(e);
                e->speed = e->statusFlags = 0;
                e->x.WORD = e->x.WORD > 0 ? e->x.WORD : 0;
                e->y.WORD = e->y.WORD > 0 ? e->y.WORD : 0;
                EnqueueSFX(0x90);
            }
        }
        if (e->contactFlags == 0) {
            return;
        }
        RemoveCheckSlot(e);
        if ((e->contactFlags & 0x3f) != 0 && (e->contactFlags & 0x3f) <= 0x15) {
            e->spriteSettings.draw = 1;
            e->action = 3;
            e->direction ^= 0x10;
            e->speed = 0x100;
            e->zVelocity = 0x8000;
            InitAnimationForceUpdate(e, 8);
            e->statusFlags = 0;
            return;
        }
        e->action++;
        e->timer = 1;
        e->spriteSettings.draw = 0;
    } else {
        tame = playerWork[e->type].tameState;
        if (tame != 0) {
            if (tame < 0x5a) {
                playerWork[e->type].tameState = tame + 1;
            } else {
                e->attackDamage = 6;
            }
        }
        if (e->attackDamage > 3) {
            if ((frameCounter.frame & 7) < 4) {
                e->spriteSettings.palette = 0;
            } else {
                e->spriteSettings.palette = 3;
            }
        }
        e->frameIndex = owner->frameIndex;
        if (owner->frame & 1) {
            u8 attackStatus = playerWork[e->type].attackStatus;
            if (attackStatus != 0 && !(attackStatus & 8)) {
                Entity *shot = GetObjWork();
                if (shot != NULL) {
                    shot->objId = 3;
                    shot->objKind = 8;
                    shot->type = e->type;
                    shot->subtimer = 1;
                    shot->attackDamage = e->attackDamage;
                    RegistObjWork(2, shot);
                }
            }
        }
        if (playerWork[e->type].attackStatus == 0 || (playerWork[e->type].attackStatus & 8)) {
            playerWork[e->type].weapon = NULL;
            playerWork[e->type].tameState = 0;
            RemoveCheckSlot(e);
            PutObjWork(e);
        }
    }
}

// Arrow waiting for its timer: animates, and removes the object when the timer runs out.
void arrow_wait(Entity *e) {
    if (e->timer < 0xf) {
        InitAnimationForceUpdate(e, e->animIndex);
    } else {
        UpdateAnimationSingleFrame(e);
    }
    if (e->timer-- == 0) {
        PutObjWork(e);
    }
}

// Arrow knocked back by what it hit (kokin = clink): flies backwards and falls (gravity 0x2000); removed once it comes
// to rest.
void arrow_kokin(Entity *e) {
    UpdateAnimationSingleFrame(e);
    MoveDir(e);
    if (UpdateGravity(e, 0x2000) != 0) {
        return;
    }
    PutObjWork(e);
}
