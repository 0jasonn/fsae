#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "actor/enemy/em12.h"
#include "actor/enemy/em12_wait2.h"

// Actor em12: hidden in the floor of an area until its condition is met, then it wakes when a player is in its area
// box, hops after players, returns home and goes back to sleep.

extern const u8 em12_actions[]; // knockback table of em12 (dsd name)

// Damage: a contact from a partner player that faces the actor (contact flag 0x95) with the matching direction and
// distance costs one health and gives the actor 0xf frames of invincibility; then the generic knockback runs.
void em12_damage(Entity *e) {
    Entity *partner;
    s32 gap;

    if (e->contactFlags != 0x95) {
        goto knockback;
    }
    u8 anim = e->animationState;
    partner = e->contactedEntity;
    if (e->animationState != ((((partner->direction + 4) & 0x18) ^ 0x10) >> 3)) {
        goto knockback;
    }
    if ((anim & 1) != 0) {
        gap = partner->y.HALF.HI + partner->z.HALF.HI - e->y.HALF.HI - e->z.HALF.HI;
        if ((u32)(gap + 8) >= 0x11) {
            goto knockback;
        }
        goto hit;
    }
    gap = partner->x.HALF.HI - e->x.HALF.HI;
    if ((u32)(gap + 8) >= 0x11) {
        goto knockback;
    }
hit:
    e->health -= 1;
    e->iframes = 0xf;
    EnqueueSFX(4);
knockback:
    GenericKnockback(e, em12_actions);
}

// Computes the area box and the home cell from type2 and timer, and takes the palette for the stage.
void em12_init(Entity *e) {
    e->action = 1;
    e->groundFxOffsetY = 0xe;
    e->hitbox = em12_hitbox;
    V(e)->w70.typeBits = ParseTypeBits(e->type);
    V(e)->areaX = ((e->x.HALF.HI & 0xfc0) >> 2) + mapState.originX + areaOrigins[e->areaIndex * 2];
    V(e)->areaW = ((((u32)e->x.HALF.HI) << 26) >> 22) + 0x20;
    V(e)->areaY = ((e->y.HALF.HI & 0xfc0) >> 2) + mapState.originY + areaOriginsY[e->areaIndex * 2];
    V(e)->areaH = ((((u32)e->y.HALF.HI) << 26) >> 22) + 0x20;
    e->x.HALF.HI = (e->type2 << 4) + mapState.originX + areaOrigins[e->areaIndex * 2];
    V(e)->homeX = e->x.HALF.HI;
    e->y.HALF.HI = mapState.originY + (e->timer << 4) + areaOriginsY[e->areaIndex * 2];
    V(e)->homeY = e->y.HALF.HI;
    ResolveCollisionLayer(e);
    e->spriteSettings.basePalette = GetObjColor(em12_colorByPlayer[gameState.stageNo]);
    e->spriteSettings.palette = e->spriteSettings.basePalette;
}

// Waits until all bits of its type are set in em12_typeMasks for the area.
void em12_wait(Entity *e) {
    if ((V(e)->w70.typeBits & em12_typeMasks[e->areaIndex]) == V(e)->w70.typeBits) {
        e->action = 2;
    }
}

// When the target area holds the chosen player the actor turns to it and starts the approach animation.
// In wireless mode the player comes from the frame counter, otherwise the local player's index is used.
void em12_wait2(Entity *e) {
    Entity *target;

    target = playerWork[frameCounter.frame & 3].entity;
    if (!tgtareacheck(e, target)) {
        return;
    }
    e->action = 3;
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
        e->child = playerWork[frameCounter.frame & 3].entity;
    } else {
        e->child = playerWork[*Knife_Single_SinglePlay_GetInstance()].entity;
    }
    target = e->child;
    e->direction = (GetFacingDirection(e, target) + 4) & 0x18;
    e->spriteSettings.draw = 1;
    InitAnimationForceUpdate(e, 0xa);
}

// Waits for the waking animation to end, then switches hits on, rewrites the floor cell and starts to hop.
void em12_wakeup(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if ((e->frame & 0x80) == 0) {
        return;
    }
    e->action = 4;
    e->statusFlags |= 0x80;
    V(e)->w70.b.inArea = 0;
    V(e)->w70.b.flag = 0;
    V(e)->w70.b.walkState = 0;
    e->animationState = 2;
    InitAnimationForceUpdate(e, 2);
    yukaRewCell(e);
}

// Hops towards its goal (igoalGetDir), turning a quarter per hop and walking only while it faces the right way, with
// dust at each landing. Once back home it goes to action 5.
void em12_move(Entity *e) {
    u8 diff;

    UpdateAnimationSingleFrame(e);
    switch (e->frame & 7) {
    case 1:
        e->frame = 0;
        e->zVelocity = 0x11800;
        igoalGetDir(e);
        if ((((e->direction + 4) & 0x18) >> 3) == e->animationState) {
            V(e)->w70.b.flag = 1;
        } else {
            V(e)->w70.b.flag = 0;
            diff = (e->direction - (e->animationState << 3)) & 0x1f;
            if (diff == 0x10) {
                if (V(e)->w70.b.inArea != 0) {
                    diff = CalculateDirectionTo(e->x.HALF.HI, e->y.HALF.HI, V(e)->homeX, V(e)->homeY);
                } else {
                    diff = GetDirectionToEntity(e, V(e)->target);
                }
                diff = (e->direction - diff) & 0x1f;
            }
            if (diff > 0x10) {
                e->animationState = (e->animationState - 1) & 3;
            } else {
                e->animationState = (e->animationState + 1) & 3;
            }
        }
        e->direction = (e->direction + 4) & 0x18;
        e->x.HALF.LO = 0;
        e->y.HALF.LO = 0;
        EnqueueSFX(0x5d);
        break;
    case 2:
        if (e->frame & 0x80) {
            InitAnimationForceUpdate(e, (e->animationState + 4) & 0xff);
        }
        if (V(e)->w70.b.flag != 0) {
            igoalWalk(e);
        }
        if (UpdateGravity(e, 0x1c00) != 0) {
            return;
        }
        em12_kemuriSet(e);
        EnqueueSFX(0x5e);
        break;
    default:
        if ((e->frame & 0x80) == 0) {
            return;
        }
        InitAnimationForceUpdate(e, e->animationState);
        if ((V(e)->w70.b.inArea & 0x80) == 0) {
            return;
        }
        e->action = 5;
        e->direction = 0x10;
        V(e)->w70.b.flag = 0;
        break;
    }
}

// At home: hops on the spot until it faces down, then goes to sleep. A player entering the area sends it out again.
void em12_return(Entity *e) {
    u32 playerIndex;
    Entity *target;
    int diff;

    UpdateAnimationSingleFrame(e);
    playerIndex = (frameCounter.frame & 3) % gameState.playerCount;
    target = playerWork[playerIndex].entity;
    if ((u32)(target->x.HALF.HI - V(e)->areaX) <= V(e)->areaW &&
        (u32)(target->y.HALF.HI - V(e)->areaY) <= V(e)->areaH) {
        if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0) {
            V(e)->target = playerWork[playerIndex].entity;
        } else {
            V(e)->target = playerWork[*Knife_Single_SinglePlay_GetInstance()].entity;
        }
        V(e)->w70.b.inArea = 0xff;
    } else {
        V(e)->w70.b.inArea = 0;
    }

    switch (e->frame & 7) {
    case 1:
        e->frame = 0;
        e->zVelocity = 0x11800;
        if (((e->direction + 4) & 0x18) >> 3 != e->animationState) {
            diff = (e->direction - (e->animationState << 3)) & 0x1f;
            if (diff > 0x10) {
                e->animationState = (e->animationState - 1) & 3;
            } else {
                e->animationState = (e->animationState + 1) & 3;
            }
        }
        EnqueueSFX(0x5d);
        break;
    case 2:
        if (e->frame & 0x80) {
            InitAnimationForceUpdate(e, (e->animationState + 4) & 0xff);
        }
        if (UpdateGravity(e, 0x1c00) != 0) {
            return;
        }
        em12_kemuriSet(e);
        EnqueueSFX(0x5e);
        break;
    default:
        if ((e->frame & 0x80) == 0) {
            return;
        }
        InitAnimationForceUpdate(e, e->animationState);
        if (V(e)->w70.b.inArea == 0xff) {
            e->action = 4;
            V(e)->w70.b.inArea = 0;
            V(e)->w70.b.flag = 0;
            V(e)->w70.b.walkState = 0;
            return;
        }
        if ((((e->direction + 4) & 0x18) >> 3) != e->animationState) {
            return;
        }
        e->action = 6;
        e->statusFlags &= 0x7f;
        InitAnimationForceUpdate(e, 0xe);
        igoalRewCell(e);
        break;
    }
}

// Waits for the sleeping animation to end, then hides and waits for a player again.
void em12_sleep(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame & 0x80) {
        e->action = 2;
        e->spriteSettings.draw = 0;
    }
}

// Spawns two puffs of dust (kemuri = smoke) at its sides.
void em12_kemuriSet(Entity *e) {
    Entity *fx;

    fx = GetSetWork(0xf, 2, 0);
    if (fx != NULL) {
        ObjPosCopy(e, fx);
        fx->x.HALF.HI += em12_kemuriOffsets[e->animationState * 4];
        fx->y.HALF.HI += em12_kemuriOffsets[e->animationState * 4 + 1];
    }
    fx = GetSetWork(0xf, 2, 0);
    if (fx != NULL) {
        ObjPosCopy(e, fx);
        fx->x.HALF.HI += em12_kemuriOffsets[e->animationState * 4 + 2];
        fx->y.HALF.HI += em12_kemuriOffsets[e->animationState * 4 + 3];
    }
}

// One frame of walking: calls func_02089e34 for two points ahead, then moves. On the way home it snaps to the home
// position when close, and notes in walkState when it is blocked.
void igoalWalk(Entity *e) {
    func_02089e34(e, 9, (u16)(e->x.HALF.HI + em12_walkOffsets[e->animationState * 4]),
                  (u16)(e->y.HALF.HI + em12_walkOffsets[e->animationState * 4 + 1]));
    func_02089e34(e, 9, (u16)(e->x.HALF.HI + em12_walkOffsets[e->animationState * 4 + 2]),
                  (u16)(e->y.HALF.HI + em12_walkOffsets[e->animationState * 4 + 3]));
    if (V(e)->w70.b.inArea != 0) {
        u8 snapped = 0;
        if ((u32)(e->x.HALF.HI - (u16)V(e)->homeX + 2) <= 4) {
            e->x.HALF.HI = (u16)V(e)->homeX;
            snapped = 0x80;
        }
        if ((u32)(e->y.HALF.HI - (u16)V(e)->homeY + 2) <= 4) {
            e->y.HALF.HI = (u16)V(e)->homeY;
            V(e)->w70.b.inArea |= (snapped & 0x80);
        }
        if ((V(e)->w70.b.inArea & 0x80) != 0) {
            return;
        }
        if (ProcessMovement0(e) != 0) {
            return;
        }
        if ((V(e)->w70.b.walkState & 0x80) != 0) {
            V(e)->w70.b.walkState |= 2;
        }
        V(e)->w70.b.walkState |= 1;
    } else {
        ProcessMovement0(e);
    }
}

// Returns TRUE when the player exists, has not the pause key pressed, is alive and is inside the area box.
BOOL tgtareacheck(Entity *e, Entity *target) {
    if (target == NULL) {
        return FALSE;
    }
    if (playerKeysPrev[target->type] & 0x1000) {
        return FALSE;
    }
    if (target->health == 0) {
        return FALSE;
    }
    if ((u32)(target->x.HALF.HI - V(e)->areaX) > V(e)->areaW) {
        return FALSE;
    }
    return (u32)(target->y.HALF.HI - V(e)->areaY) <= V(e)->areaH;
}

// Picks the walking direction. While chasing it aims at a player inside the area box (first the current target); once
// there is none it heads home, probing the cells ahead and going round blocked ones.
void igoalGetDir(Entity *e) {
    u32 cellB;
    u16 idx;
    const u16 *list;
    u32 cellA;
    u16 work;     // reused: player being tried (no home yet), tries left (home path), blocked flag (probe)
    u16 listLeft;
    int player;   // start player (no home yet), then the player being tried (home path)

    if (V(e)->w70.b.inArea == 0) {
        if (tgtareacheck(e, V(e)->target)) {
            e->direction = GetFacingDirection(e, V(e)->target);
            return;
        }
        player = frameCounter.frame & 3;
        work = player;
        do {
            if (gameState.playerCount > work) {
                if (tgtareacheck(e, playerWork[work].entity)) {
                    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0) {
                        V(e)->target = playerWork[work].entity;
                    } else {
                        V(e)->target = playerWork[*Knife_Single_SinglePlay_GetInstance()].entity;
                    }
                    e->direction = GetFacingDirection(e, V(e)->target);
                    return;
                }
            }
            work = (work + 1) & 3;
        } while (player != work);
        V(e)->w70.b.inArea = 1;
        V(e)->w70.b.walkState = 0;
        e->direction = CalculateDirectionTo(e->x.HALF.HI, e->y.HALF.HI, V(e)->homeX, V(e)->homeY);
        return;
    }

    work = 4;
    player = frameCounter.frame & 3;
    do {
        if (tgtareacheck(e, playerWork[player].entity)) {
            V(e)->w70.b.inArea = 0;
            if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0) {
                V(e)->target = playerWork[player].entity;
            } else {
                V(e)->target = playerWork[*Knife_Single_SinglePlay_GetInstance()].entity;
            }
            e->direction = GetFacingDirection(e, V(e)->target);
            break;
        }
        player = (player + 1) & 3;
        work--;
    } while (work != 0);
    if (work != 0) {
        return;
    }

    if (V(e)->w70.b.walkState != 0) {
    if (V(e)->w70.b.walkState == 1) {
        e->direction = CalculateDirectionTo(e->x.HALF.HI, e->y.HALF.HI, V(e)->homeX, V(e)->homeY);
        V(e)->w70.b.resumeDirection = (e->direction + 4) & 0x18;
        if (V(e)->w70.b.resumeDirection < e->direction) {
            e->direction = (V(e)->w70.b.resumeDirection + 8) & 0x18;
        } else {
            e->direction = (V(e)->w70.b.resumeDirection - 8) & 0x18;
        }
        V(e)->w70.b.walkState |= 0x80;
    } else {
        if ((V(e)->w70.b.walkState & 2) != 0) {
            e->direction ^= 0x10;
        }
    }

    {
        int flags = V(e)->w70.b.walkState;
        int bits = flags & 0x70;
        if (bits != 0) {
            V(e)->w70.b.walkState = (flags & 0x87) | (bits >> 1);
            if (V(e)->w70.b.walkState & 0x10) {
                e->direction = V(e)->w70.b.resumeDirection;
                return;
            }
            if (V(e)->w70.b.walkState & 8) {
                V(e)->w70.b.walkState = 0;
            }
            return;
        }
    }

    {
        idx = V(e)->w70.b.resumeDirection >> 1;
        work = 1;
        list = em12_avoidCellKinds;
        cellA = GetCellKindAtWorldCoords((s16)(e->x.HALF.HI + em12_walkOffsets[idx]), (s16)(e->y.HALF.HI + em12_walkOffsets[idx + 1]), e->layer);
        cellB = GetCellKindAtWorldCoords((s16)(e->x.HALF.HI + em12_walkOffsets[idx + 2]), (s16)(e->y.HALF.HI + em12_walkOffsets[idx + 3]), e->layer);
    }
    if (cellAttrTable[cellA] == 0 && cellAttrTable[cellB] == 0) {
        work = 0;
    }
    listLeft = 11;
    {
        do {
            if (*list == cellA || *list == cellB) {
                work = 1;
                break;
            }
            listLeft--;
            list++;
        } while (listLeft != 0);
    }
    if (work != 0) {
        if ((e->direction >> 3) == e->animationState) {
            V(e)->w70.b.walkState |= 0x20;
            return;
        }
        V(e)->w70.b.walkState |= 0x40;
        return;
    }
    e->direction = CalculateDirectionTo(e->x.HALF.HI, e->y.HALF.HI, V(e)->homeX, V(e)->homeY);
    } else {
        e->direction = CalculateDirectionTo(e->x.HALF.HI, e->y.HALF.HI, V(e)->homeX, V(e)->homeY);
    }
}
