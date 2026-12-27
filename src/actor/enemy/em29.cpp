#include "engine/functions.h"
#include "global.h"
#include "actor/enemy/em29.h"

// Actor em29, a whirlwind (tatsumaki) made of a chain of pieces, one following the path of the other. Type 2 pulls
// players and objects in. The helpers that do the pulling are at the end.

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

// Sets the start height and draw order by type, picks a first move and starts with a small picture (scale in
// subPosX/subPosY).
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

// Grows the picture (kakudai) to the type's size by stepping the scale down to em29_scrollLimitsOut.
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

// Moves: the first piece (type2 0) repeats the trail its predecessor records, the others stay on their parent, and the
// child gets this piece's trail. Switches to the sucking state when the parent's state is 1.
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

// Starts to suck: changes the scale towards em29_scrollLimitsIn and raises the piece to em29_sinkZ.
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

// Sucks while the parent's state lasts, adding 0x30 to the speed every 30 frames.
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

// Changes scale and height back, then moves again.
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

// Shrinks away while timer runs. Then the child piece takes its place under the parent and this one is removed.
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

// Breaks a stone pillar (sekichu): a cell of kind 0x138 under the piece is replaced, with an effect.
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

// Returns TRUE when the player can be pulled: func_020860dc allows it, no blocking flag or heavy item, not in action 6.
BOOL movecheck(Entity *e) {
    if (func_020860dc(e) != 0) {
        if (playerWork[e->type].statusFlags & 0x100) {
            return FALSE;
        }
        if (playerWork[e->type].heldObject == 1) {
            return FALSE;
        }
        return e->action != 6;
    }
    return FALSE;
}

// Pulls (hikiyose) the player (leader) towards segment. When they have come within 6 pixels and can be taken, creates a
// tama 2 that holds them and returns TRUE.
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

