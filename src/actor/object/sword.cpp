#include "engine/functions.h"
#include "ui/stagesel_common.h"
#include "game/zmem.h"
#include "engine/player.h"
#include "global.h"
#include "actor/object/sword_move.h"
#include "game/player.h"
#include "actor/object/kabuto.h"
#include "actor/object/sword_hiddenwall.h"

// Actor sword: a player's sword and its hit box, its swing and jump attack, and what the blade does to the cells.

// swordEvent: (dx, dy) of the sword tip per frame of the swing
static const s8 sword_eventOffsets[] = {0, 16, 16, 0, 0, -16, -16, 16, 16, 16, 16, -16, -16, -16, 0, 0, 16, 0, -16, 0};
// (dx, dy) pair per sword animation frame (Entity::frameIndex)
static const s8 swordSpawnOffsets[] = {
    0, 2, -8, 10, -8, 10, 0, 14, 6, 14, 10, 13, 10, 10, 12, 6, 0, 2, 2, 11, 2, 11, -2, 0, -14, -12, -18, -12, -22, 0,
    -20, 4, -18, 8, -14, 6, -10, 10, -2, 0, -16, 0, -16, 0, 0, -2, 16, -18, 16, -18, 0, -22, 0, -22, -12, -20, -12,
    -16, -12, -12, 0, -2, 0, 0,
};
// Hit box (offset x, offset y, half width, half height) of the blade per frame of the owner, from frame 0x25 on
static const s8 sword_hitboxRects[] = {
    0, 0, 0, 0, -8, 8, 8, 8, -8, 8, 8, 8, 0, 12, 11, 11,
    6, 12, 8, 8, 10, 11, 6, 6, 10, 8, 6, 6, 12, 4, 6, 6,
    0, 0, 0, 0, 2, 11, 4, 8, 2, 11, 4, 8, 0, 0, 0, 0,
    -12, -12, 8, 8, -16, -12, 8, 8, -20, 0, 10, 10, -18, 4, 8, 8,
    -16, 8, 6, 6, -12, 6, 6, 6, -8, 6, 6, 6, 0, 0, 0, 0,
    -16, 0, 8, 4, -16, 0, 8, 4, 0, 0, 0, 0, 16, -16, 8, 8,
    16, -16, 8, 8, 0, -20, 10, 10, 0, -20, 8, 8, -12, -18, 6, 6,
    -12, -14, 6, 6, -12, -10, 6, 6, 0, 0, 0, 0, 0, -18, 4, 8,
    0, -18, 4, 8, 2, 11, 4, 8, 2, 11, 4, 8, 2, 11, 4, 8,
    2, 11, 4, 8, 2, 11, 4, 8, -16, 0, 8, 4, -16, 0, 8, 4,
    -16, 0, 8, 4, -16, 0, 8, 4, -16, 0, 8, 4, 0, -18, 4, 8,
    0, -18, 4, 8, 0, -18, 4, 8, 0, -18, 4, 8, 0, -18, 4, 8,
    2, 11, 4, 8, 2, 11, 4, 8, 2, 11, 4, 8, -16, 0, 8, 4,
    -16, 0, 8, 4, -16, 0, 8, 4, 0, -18, 4, 8, 0, -18, 4, 8,
    0, -18, 4, 8, 14, 10, 12, 12, 4, 10, 12, 12, -4, 10, 12, 12,
    -14, 4, 12, 12, -14, -6, 12, 12, -4, -21, 12, 12, 6, -20, 12, 12,
    12, -8, 12, 12, 5, -18, 8, 8, -6, -18, 6, 8, -4, 8, 8, 8,
    8, 8, 8, 8, 8, 0, 8, 8, 10, -8, 8, 8, 12, -4, 12, 12,
    14, 4, 12, 12, 0, 8, 12, 12, -4, 8, 12, 12, -14, 2, 12, 12,
    -14, -8, 12, 12, -12, -8, 8, 8, -10, 6, 8, 8, -2, -18, 12, 12,
    4, -18, 12, 12, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 8, 24, 24, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 8, 24, 24, 0, 8, 24, 24,
    0, 8, 24, 24, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 8, 24, 24, 0, 0, 0, 0,
    0, 0, 0, 0,
};
// Sword action table, indexed by e->action
static const EntityFunc sword_actions[] = {sword_init, sword_move, kabutowari};
// swordEvent: (dx, dy) of the spark, indexed by the animation state of the sword
static const s8 sword_hitEffectOffsets[] = {-2, -12, 11, 0, 2, 11, -11, 0};
static const u8 sword_swingSoundIds[] = {0xbe, 0xc1, 0xc2};
static s8 sword_sweepStep = 4; // swordEvent: distance between the two cells compared along the swing
static const u8 sword_swingSoundWeights[] = {86, 85, 85};
static const s8 sword_clashOffsets[] = {-2, -20, 19, 0, 3, 19, -19, 0};

// Sword, 0x0207af58. Sword actor: runs the action of the current state while objActionsFrozen is zero, then the
// common update.
void Sword(Entity *e) {
    if (objActionsFrozen == 0) {
        sword_actions[e->action](e);
    }
    DrawEntity(e);
}

// sword_init (0x0207af94): the chained store contactFlags = iframes = knockbackDuration = 0 gives the ROM store/load order.

// sword_init, 0x0207af94. Creates the sword of a player: removed at once unless the player uses an item (or does the
// jump attack); otherwise copies the look of the owner, allocates the hitbox and runs the first update.
void sword_init(Entity *e) {
    Entity *owner = playerWork[e->type].entity;

    if (playerWork[e->type].attackStatus != 0 || (playerWork[e->type].jumpStatus & 0x20)) {
        playerWork[e->type].weapon = e;
        playerWork[e->type].magnetFlags &= 2;
        e->spriteSettings.draw = 1;
        e->spriteIndex = 0x60;
        e->spriteSettings.palette = 3;
        e->attackKnockback = 0xc;
        e->statusFlags = (owner->statusFlags + 1) | 0x20;
        e->collisionMask = owner->collisionMask;
        e->hitbox = zMalloc(8);
        e->hurtType = 4;
        e->hitType = 3;
        e->contactFlags = e->iframes = e->knockbackDuration = 0;
        e->action++;
        e->tileLo = owner->tileLo;
        e->spriteSettings.tileHi = owner->spriteSettings.tileHi;
        e->animationState = owner->animationState & 0xe;
        CopyPosition(e, owner);
        if (playerWork[e->type].jumpStatus & 0x20) {
            e->statusFlags &= 0x7f;
            e->type2 = 2;
            e->attackDamage = playerWork[e->type].nutBits.power * 2 + 8;
            e->hurtType = 0x18;
            e->action++;
            kabutowari(e);
        } else {
            e->attackDamage = playerWork[e->type].nutBits.power * 2 + 4;
            sword_move(e);
            SoundReqClipped(playerWork[e->type].entity, sword_swingSoundIds[GetWeightedRandomIndex((u32)sword_swingSoundWeights)]);
        }
        AddCheckSlot(e);
    } else {
        PutObjWork(e);
    }
}

// Per-frame update of the sword: removed when the item use ends, else follows the owner, checks the cells and, with a
// power-up, leaves an effect behind the blade.
void sword_move(Entity *e) {
    Entity *owner = playerWork[e->type].entity;

    if (playerWork[e->type].weapon != e) {
        RemoveCheckSlot(e);
        zFree((void *)e->hitbox);
        PutObjWork(e);
        return;
    }
    if (playerWork[e->type].attackStatus == 0) {
        playerWork[e->type].weapon = NULL;
        playerWork[e->type].actionFlags = 0;
        RemoveCheckSlot(e);
        zFree((void *)e->hitbox);
        PutObjWork(e);
        return;
    }
    if (playerWork[e->type].attackStatus & 0x80) {
        SoundReqClipped(owner, 0x14);
    }
    if (playerWork[e->type].actionFlags != 0) {
        e->hurtType = 0xc;
        if (playerWork[e->type].actionFlags & 0x20) {
            e->spriteSettings.palette ^= 3;
        }
        if (playerWork[e->type].actionFlags & 0x40) {
            e->attackDamage = playerWork[e->type].nutBits.power * 2 + 8;
            e->hurtType = 8;
        }
    }
    sword_plsync(e, owner);
    PlWeaponFireCheck(e);
    swordEvent(e);
    if (playerWork[e->type].actionFlags == 0) {
        Entity *effect;

        if (playerWork[e->type].nutBits.power == 0) {
            return;
        }
        if (!(owner->frame & 0x40)) {
            return;
        }
        effect = GetObjWork();
        if (effect == NULL) {
            return;
        }
        effect->objKind = 6;
        effect->objId = 0xf;
        if (playerWork[e->type].nutBits.power == 1) {
            effect->type = 0x14;
        } else {
            effect->type = 0x12;
        }
        if (((SwordFlipView *)&e->spriteSettings)->flipX) {
            effect->x.HALF.HI = e->x.HALF.HI - swordSpawnOffsets[e->frameIndex * 2];
        } else {
            effect->x.HALF.HI = e->x.HALF.HI + swordSpawnOffsets[e->frameIndex * 2];
        }
        effect->y.HALF.HI = e->y.HALF.HI + swordSpawnOffsets[e->frameIndex * 2 + 1];
        effect->z.WORD = e->z.WORD;
        effect->layer = e->layer;
        RegistObjWork(6, effect);
    } else if (owner->frame & 0x20) {
        SoundReqClipped(playerWork[e->type].entity, 0x1c);
    }
}

// Updates the sword during the jump attack (kabutowari: helmet splitter): removed when the attack ends; the blade acts
// on frames with bit 3 set.
void kabutowari(Entity *e) {
    Entity *other;

    other = playerWork[e->type].entity;
    if (playerWork[e->type].weapon != e) {
        RemoveCheckSlot(e);
        zFree((void *)e->hitbox);
        PutObjWork(e);
    }
    if (playerWork[e->type].attackStatus == 0) {
        goto clear_c3;
    }
    if (playerWork[e->type].jumpStatus != 0) {
        goto normal_n1;
    }
    playerWork[e->type].weapon = 0;
    RemoveCheckSlot(e);
    zFree((void *)e->hitbox);
    PutObjWork(e);
    return;
normal_n1:
    if ((other->frame & 0x80) == 0) {
        goto normal_n2;
    }
    playerWork[e->type].weapon = 0;
    RemoveCheckSlot(e);
    zFree((void *)e->hitbox);
    PutObjWork(e);
    return;
normal_n2:
    sword_plsync(e, other);
    if ((other->frame & 0x20) != 0) {
        SoundReqClipped(other, 0xc0);
    }
    if (e->frameIndex > 0x68) {
        e->frameIndex = 0xff;
    }
    if ((other->frame & 0x8) == 0) {
        e->statusFlags = 0;
        return;
    }
    e->statusFlags |= 0x80;
    kabutoEvent(e);
    return;
clear_c3:
    playerWork[e->type].weapon = 0;
    RemoveCheckSlot(e);
    zFree((void *)e->hitbox);
    PutObjWork(e);
}

// Matches the sword to the owner's frame and facing: passes damage on to the player, handles what the blade hit and
// moves the hit box.
void sword_plsync(Entity *e, Entity *other) {
    u16 idx;
    e->frameIndex = other->frameIndex - 0x25;
    if (playerWork[e->type].actionFlags & 0x40) {
        e->spriteSettings.flipX = 0;
    } else if (other->animationState & 2) {
        e->spriteSettings.flipX = other->spriteSettings.flipX ^ 1;
    } else {
        e->spriteSettings.flipX = other->spriteSettings.flipX;
    }
    if (e->contactFlags & 0x80) {
        if (other->iframes == 0 || other->iframes == 0x81) {
            if (e->knockbackDuration == 0 && e->contactedEntity != NULL && e->contactedEntity->objKind == 3 &&
                e->contactedEntity->objId == 0x2d) {
            } else {
                other->iframes = e->iframes;
                other->knockbackDirection = e->knockbackDirection;
                other->knockbackDuration = e->knockbackDuration;
            }
            e->knockbackDuration = 0;
            e->knockbackDirection = 0;
            e->iframes = 0;
        }
        if (playerWork[e->type].actionFlags != 0) {
            switch (e->contactFlags & 0x7f) {
            case 0x26:
            case 0xc: {
                Entity *w;
                playerWork[e->type].actionFlags |= 8;
                other->knockbackDuration = 2;
                w = GetObjWork();
                if (w != NULL) {
                    w->objKind = 6;
                    w->objId = 0xf;
                    w->type = 0x10;
                    w->x.HALF.HI = e->x.HALF.HI + sword_clashOffsets[e->animationState];
                    w->y.HALF.HI = e->y.HALF.HI + sword_clashOffsets[e->animationState + 1];
                    w->z.WORD = e->z.WORD;
                    RegistObjWork(6, w);
                }
                if (!(playerWork[e->type].actionFlags & 0x20)) {
                    playerWork[e->type].actionFlags &= 0xfe;
                }
                break;
            }
            case 0x34:
            case 0x3f:
                break;
            default:
                if ((e->contactFlags & 0x7f) == 4) {
                    if (!KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
                        if (Knife_Single_SinglePlay_GetInstance()[1] != 0) {
                            break;
                        }
                    }
                }
                if (!(playerWork[e->type].actionFlags & 0xc0)) {
                    playerWork[e->type].actionFlags = 0;
                    playerWork[e->type].attackStatus = 0;
                    playerWork[e->type].weapon = NULL;
                    RemoveCheckSlot(e);
                    zFree((void *)e->hitbox);
                    PutObjWork(e);
                }
                break;
            }
        }
    }
    if (e->iframes != 0) {
        if ((s8)e->iframes > 0) {
            e->iframes--;
        } else {
            e->iframes++;
        }
    }
    idx = (other->frameIndex - 0x25) << 2;
    ((Hitbox *)e->hitbox)->offsetX = sword_hitboxRects[idx];
    ((Hitbox *)e->hitbox)->offsetY = sword_hitboxRects[idx + 1];
    ((Hitbox *)e->hitbox)->halfWidth = sword_hitboxRects[idx + 2];
    ((Hitbox *)e->hitbox)->halfHeight = sword_hitboxRects[idx + 3];
    if (e->spriteSettings.flipX) {
        ((Hitbox *)e->hitbox)->offsetX = -((Hitbox *)e->hitbox)->offsetX;
    }
}

// isHiddenBombWall, 0x0207b868. Tells whether the bomb wall cell kind is a hidden one (two bit tables: a 64-bit mask
// starting at cell kind 0x43e and a 12-bit mask starting at 0x485).
int isHiddenBombWall(u16 cell) {
    BOOL result = TRUE;
    BOOL first = FALSE;
    u16 index = cell + 0xfbc2;
    if (index <= 0x39) {
        if ((1ULL << index) & 0x0201000400800201ULL) {
            first = TRUE;
        }
    }
    if (!first) {
        BOOL second = FALSE;
        u16 index2 = cell + 0xfb7b;
        if (index2 <= 0xb) {
            if ((1 << index2) & 0x801) {
                second = TRUE;
            }
        }
        if (!second) {
            result = FALSE;
        }
    }
    return result;
}

// Variables of the actor that swordEvent creates for a hidden bomb wall
typedef struct SwordHitVars {
    u8 pad[0x7c];
    u32 hiddenWallOwner;
} SwordHitVars;

#pragma opt_lifetimes off
// swordEvent, 0x0207b908. Looks at the cell in front of the sword tip on the frames of a swing: a wall gives a spark and
// the sound of the hit, the cell of a hidden bomb wall (0x3c) also starts its event. idx is first the frame of the swing
// and later the kind of the cell: mwcc only gives both the ROM's register when the source shares the variable.
void swordEvent(Entity *e) {
    s8 dx;
    Entity *owner;
    u8 idx;
    u32 afterTile;
    BOOL blocked;
    u32 beforeTile;
    int frame;
    s8 dy;

    owner = playerWork[e->type].entity;
    dx = 0;
    dy = 0;
    frame = owner->frame & 0xf;
    if (frame == 0) {
        return;
    }
    idx = frame - 1;
    beforeTile = afterTile = 0;
    if (idx >= 0xb) {
        u8 k = (idx - 0xb) & 1;
        dx = sword_eventOffsets[k * 4];
        idx = 1;
        dy = sword_eventOffsets[k * 4 + 1];
    }
    dx = dx + sword_eventOffsets[idx * 2];
    dy = dy + sword_eventOffsets[idx * 2 + 1];
    if (3 > idx) {
        if (((SwordFlipView *)&owner->spriteSettings)->flipX) {
            dx = -dx;
        }
    }
    if (playerWork[e->type].actionFlags == 0) {
        if (idx >= 3) {
            beforeTile = ((u32)(e->y.HALF.HI + dy) << 12) >> 16;
            if (idx < 5) {
                dy = dy - sword_sweepStep;
            } else {
                dy = dy + sword_sweepStep;
            }
            afterTile = ((u32)(e->y.HALF.HI + dy) << 12) >> 16;
        } else if (frame >= 0xc) {
            beforeTile = (u16)((e->x.HALF.HI + dx) >> 4);
            if (((SwordFlipView *)&owner->spriteSettings)->flipX) {
                dx += sword_sweepStep;
            } else {
                dx -= sword_sweepStep;
            }
            afterTile = (u16)((e->x.HALF.HI + dx) >> 4);
        }
    }
    if (e->z.WORD != 0 || afterTile != beforeTile) {
        return;
    }
    if (playerWork[e->type].floorType == 0xac) {
        return;
    }
    blocked = FALSE;
    if (CheckHitCell(e, 0, e->x.HALF.HI + dx, e->y.HALF.HI + dy)) {
        blocked = TRUE;
    }
    if (blocked) {
        return;
    }
    if (playerWork[e->type].actionFlags == 0) {
        return;
    }
    if (playerWork[e->type].actionFlags & 0xc0) {
        return;
    }
    idx = GetActTileRelativeToEntity(e, dx, dy);
    if (idx == 0x3c || idx == 0x52) {
        Entity *player;
        Entity *work;
        SoundReqClipped(playerWork[e->type].entity, 0x1f);
        player = playerWork[e->type].entity;
        if (isHiddenBombWall(GetCellKind(((e->x.HALF.HI + dx) >> 4) | (((e->y.HALF.HI + dy) >> 4) << 6), 0x4000)) &&
            idx == 0x3c && player != NULL) {
            work = GetSetWork(0xf, 0x18, 0x60);
            if (work != NULL) {
                ObjPosCopyOfs32(player, work, 0, -0xc0000);
                VARS(SwordHitVars, work)->hiddenWallOwner = player->type | 0x80;
            }
        }
    } else {
        SoundReqClipped(playerWork[e->type].entity, 0x1d);
    }
    Entity *effect = GetObjWork();
    if (effect == NULL) {
        return;
    }
    effect->objKind = 6;
    effect->objId = 0xf;
    effect->type = 0x1a;
    effect->x.HALF.HI = e->x.HALF.HI + sword_hitEffectOffsets[e->animationState];
    effect->y.HALF.HI = e->y.HALF.HI + sword_hitEffectOffsets[e->animationState + 1];
    effect->z.WORD = e->z.WORD;
    RegistObjWork(6, effect);
}
#pragma opt_lifetimes reset
