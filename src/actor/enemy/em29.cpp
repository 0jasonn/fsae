#include "engine/functions.h"
#include "global.h"
#include "actor/enemy/em29.h"

// Actor em29: Em29, em29_init, em29_kakudai, em29_move, em29_vacuumInit, em29_vacuum, em29_vacuumEnd, em29_die,
// breakSekichu, movecheck, hikiyoseSet.

extern const EntityFunc em29_stateTable[];
extern const u16 em29_scrollLimitsIn[];
extern const s8 em29_restZ[];
extern const s8 em29_sinkZ[];
extern const u16 em29_scrollLimitsOut[];
extern u8 encntSharedState[];
extern const u8 em31_typeFx[];
extern const u8 em31_randomFx[];
extern const EntityFunc em31_stateTable[];
extern const EntityFunc em31_handlerTable[];
extern const u8 em30_type0Hitbox[];

// Em29 (0x020417e8): a follower whose parent raises trigger bit 0 restarts in action 6.
// Then runs the action handler and, for type 2, the two helpers below and a 0x1e-frame cycle that plays sound 0x59.
void Em29(Entity *e) {
    if (e->type2 != 0) {
        Vars_Parent *parent = VARS(Vars_Parent, e->parent);
        if (parent->triggerFlags & 1) {
            e->action = 6;
            e->timer = 0x1e;
            SPRITE_VIEW(e)->b8 |= 2;
            W(e)->subPosX = 0xf0;
            W(e)->subPosY = 0x120;
            parent->triggerFlags &= 0xfe;
        }
    }
    em29_stateTable[e->action](e);
    if (e->type != 2) {
        return;
    }
    plhikiyose(e);
    breakSekichu(e);
    W(e)->cycleTimer--;
    if (W(e)->cycleTimer != 0) {
        return;
    }
    W(e)->cycleTimer = 0x1e;
    SoundReqClipped(e, 0x59);
}

// em29_init (0x020418bc): sets the start action and offsets from the type, resets the cycle timer, then
// centres the scroll position at (0x800, 0x600) and refreshes the scroll arguments.

void em29_init(Entity *e) {
    e->action = 1;
    e->spriteSettings.draw = 1;
    e->y.HALF.LO = 2 - e->type;
    e->z.HALF.HI = em29_restZ[e->type];
    W(e)->cycleTimer = 0x1e;
    if (e->type != 0) {
        if (e->type == 1) {
            e->drawFlags.sortPriority = 3;
        }
    } else {
        e->spriteSettings.drawList = 1;
        e->spriteSettings.oamPriority = 1;
    }
    moveInit(e);
    InitAnimationForceUpdate(e, 0);
    AllocAffineSlot(e);
    W(e)->subPosX = 0x800;
    W(e)->subPosY = 0x600;
    scrollArgs[0] = W(e)->subPosX;
    scrollArgs[1] = W(e)->subPosY;
    scrollArgs[2] = 0;
    ObjAffineSet2((const KnifeObjAffineSrcData *)scrollArgs, e);
}

// em29_move (0x02041a3c): when the parent is in state 1 this switches to action 3. Otherwise a
// follower copies the parent's position, while the first type nudges itself by the packed offset for this frame.
// A child records the offset it has just moved by, in its own table.

// em29_kakudai (0x0204198c): steps the scroll position and clamps it to the type's limits.
void em29_kakudai(Entity *e) {
    W(e)->subPosX -= 0x18;
    W(e)->subPosY -= 0x10;
    u16 limitX = em29_scrollLimitsOut[e->type * 2];
    u8 clampedX = 0;
    if (W(e)->subPosX <= limitX) {
        W(e)->subPosX = limitX;
        clampedX = 1;
    }
    u16 limitY = em29_scrollLimitsOut[e->type * 2 + 1];
    if (W(e)->subPosY <= limitY) {
        W(e)->subPosY = limitY;
        if (clampedX) {
            e->action = 2;
        }
    }
    scrollArgs[0] = W(e)->subPosX;
    scrollArgs[1] = W(e)->subPosY;
    scrollArgs[2] = 0;
    ObjAffineSet2((const KnifeObjAffineSrcData *)scrollArgs, e);
    UpdateAnimationSingleFrame(e);
}

// Em29 (0x020417e8): a follower whose parent raises trigger bit 0 restarts in action 6.
// Then runs the action handler and, for type 2, the two helpers below and a 0x1e-frame cycle that plays sound 0x59.
void em29_move(Entity *e) {
    Entity *parent = e->parent;
    if (VARS(Vars_Parent, parent)->state == 1) {
        e->action = 3;
        return;
    }
    u16 oldX = e->x.HALF.HI;
    u16 oldY = e->y.HALF.HI;
    if (e->type2 != 0) {
        e->x.HALF.HI = parent->x.HALF.HI;
        e->y.HALF.HI = parent->y.HALF.HI;
    } else {
        u8 *offsets = W(e)->orbitOffsets;
        u8 index = (frameCounter.frame + 1) & 7;
        e->x.HALF.HI += (offsets[index] & 0xf) - 8;
        e->y.HALF.HI += ((offsets[index] & 0xf0) >> 4) - 8;
    }
    if (e->child != NULL) {
        int dx = e->x.HALF.HI - oldX;
        int dy = e->y.HALF.HI - oldY;
        W(e->child)->orbitOffsets[frameCounter.frame & 7] = ((dx + 8) & 0xf) | (((dy + 8) & 0xf) << 4);
    }
    UpdateAnimationSingleFrame(e);
}

// em29_vacuumInit (0x02041b18): steps the scroll position by +8 in x and -8 in y, clamps each to its limit,
// and sinks z. When both limits are reached and z has reached its limit, goes to action 4 after one frame.

void em29_vacuumInit(Entity *e) {
    W(e)->subPosX += 8;
    W(e)->subPosY -= 8;
    u16 limitX = em29_scrollLimitsIn[e->type * 2];
    u8 reached = 0;
    if (W(e)->subPosX >= limitX) {
        W(e)->subPosX = limitX;
        reached++;
    }
    u16 limitY = em29_scrollLimitsIn[e->type * 2 + 1];
    if (W(e)->subPosY <= limitY) {
        W(e)->subPosY = limitY;
        reached++;
    }
    e->z.WORD -= 0x8000;
    s16 limitZ = em29_sinkZ[e->type];
    if (limitZ >= e->z.HALF.HI) {
        e->z.HALF.HI = limitZ;
        if (reached == 2) {
            e->action = 4;
            e->timer = 1;
        }
    }
    scrollArgs[0] = W(e)->subPosX;
    scrollArgs[1] = W(e)->subPosY;
    scrollArgs[2] = 0;
    ObjAffineSet2((const KnifeObjAffineSrcData *)scrollArgs, e);
    UpdateAnimationSingleFrame(e);
}

// em29_vacuum (0x02041c00): with the parent's state at 0 this sets action 5 and stops. Otherwise it
// counts the timer down and, when it reaches 0, resets it and adds 0x30 to the speed.

void em29_vacuum(Entity *e) {
    if (VARS(Vars_Parent, e->parent)->state == 0) {
        e->action = 5;
        e->speed = 0;
    } else {
        e->timer--;
        if (e->timer == 0) {
            e->timer = 0x1e;
            e->speed += 0x30;
        }
    }
    UpdateAnimationSingleFrame(e);
}

// em29_vacuumEnd (0x02041c50): the mirror of em29_vacuumInit: steps -8 in x and +8 in y, sinks z the
// other way, and goes to action 2 when both limits are reached and z has reached its limit.

void em29_vacuumEnd(Entity *e) {
    W(e)->subPosX -= 8;
    W(e)->subPosY += 8;
    u16 limitX = em29_scrollLimitsOut[e->type * 2];
    u8 reached = 0;
    if (W(e)->subPosX <= limitX) {
        W(e)->subPosX = limitX;
        reached++;
    }
    u16 limitY = em29_scrollLimitsOut[e->type * 2 + 1];
    if (W(e)->subPosY >= limitY) {
        W(e)->subPosY = limitY;
        reached++;
    }
    e->z.WORD += 0x8000;
    s8 limitZ = em29_restZ[e->type];
    if (limitZ <= e->z.HALF.HI) {
        e->z.HALF.HI = limitZ;
        if (reached == 2) {
            e->action = 2;
        }
    }
    scrollArgs[0] = W(e)->subPosX;
    scrollArgs[1] = W(e)->subPosY;
    scrollArgs[2] = 0;
    ObjAffineSet2((const KnifeObjAffineSrcData *)scrollArgs, e);
    UpdateAnimationSingleFrame(e);
}
// em29_die (0x02041d30): clears the child's offset slot for this frame. While the timer runs, the
// entity moves up and right on the scroll position. When it ends, the child takes this entity's place under the
// parent, copies the parent's position, and the entity is removed.

void em29_die(Entity *e) {
    if (e->child != NULL) {
        W(e->child)->orbitOffsets[frameCounter.frame & 7] = 0x88;
    }
    e->timer--;
    if (e->timer != 0) {
        W(e)->subPosX -= 4;
        W(e)->subPosY += 8;
        scrollArgs[0] = W(e)->subPosX;
        scrollArgs[1] = W(e)->subPosY;
        scrollArgs[2] = 0;
        ObjAffineSet2((const KnifeObjAffineSrcData *)scrollArgs, e);
        UpdateAnimationSingleFrame(e);
        return;
    }
    if (e->child != NULL) {
        e->parent->parent = e->child;
        e->child->type2 = 1;
        e->child->x.HALF.HI = e->parent->x.HALF.HI;
        e->child->y.HALF.HI = e->parent->y.HALF.HI;
        moveInit(e->child);
        if (e->child->child != NULL) {
            e->child->child->x.HALF.HI = e->parent->x.HALF.HI;
            e->child->child->y.HALF.HI = e->parent->y.HALF.HI;
            moveInit(e->child->child);
        }
    }
    FreeAffineSlot(e);
    PutObjWork(e);
}

// breakSekichu (0x02041e58): converts the position into a 64-column cell index relative to
// mapState. When the cell check returns 0x138, spawns effect 0xf on this entity and reports the cell.

void breakSekichu(Entity *e) {
    u16 cell = ((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6);
    if (GetCellKind(cell, e->layer) != 0x138) {
        return;
    }
    Entity *fx = GetSetWork(0xf, 0xf, 0);
    if (fx == NULL) {
        return;
    }
    ObjPosCopy(e, fx);
    RewCell(0x2f, cell, e->layer);
}

// movecheck (0x02041edc): true when the entity is active, its player slot has no blocking flags, and the
// entity is not in action 6.

BOOL movecheck(Entity *e) {
    if (func_020860dc(e) != 0) {
        if (playerWork[e->type].statusFlags & 0x100) {
            return FALSE;
        }
        if (playerWork[e->type].specialState == 1) {
            return FALSE;
        }
        return e->action != 6;
    }
    return FALSE;
}

// hikiyoseSet (0x02041f48): when the leader is close enough and free, creates a new segment between the
// leader and this segment and returns TRUE. Otherwise nudges the leader with LinearMoveDirection and returns FALSE.

BOOL hikiyoseSet(Entity *segment, Entity *leader, u16 speed) {
    if (leader->child != NULL) {
        if (leader->child->objKind == 4 && leader->child->objId == 2) {
            return FALSE;
        }
    }
    if ((s32)(u16)(leader->x.HALF.HI - segment->x.HALF.HI + 6) <= 12) {
        if ((s32)(u16)(leader->y.HALF.HI - segment->y.HALF.HI + 6) <= 12) {
            if (leader->action != 2 || leader->subAction > 1) {
                if (func_020860dc(leader) != 0) {
                    Entity *inserted = EmGetTama(segment, 2, 0);
                    if (inserted != NULL) {
                        inserted->z.HALF.HI = leader->z.HALF.HI;
                        inserted->parent = segment->parent;
                        inserted->child = segment;
                        W(inserted)->target = leader;
                        leader->child = inserted;
                        return TRUE;
                    }
                }
            }
        }
    }
    LinearMoveDirection(leader, speed, GetFacingDirection(leader, segment));
    return FALSE;
}

// em30_type0_init (0x02042318): sets up a follower entity when setUde accepts it.
