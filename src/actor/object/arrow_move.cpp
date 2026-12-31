#include "engine/functions.h"
#include "global.h"
#include "engine/bg_buff.h"
#include "actor/object/arrow_move.h"
#include "actor/object/arrow.h"
#include "engine/map_state.h"
#include "actor/object/setdisp.h"
#include "game/player.h"

// Arrow actor (module arrow): the arrow held on the bow and the arrow in flight.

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
