#include "engine/functions.h"
#include "global.h"
#include "actor/enemy/em29.h"
#include "actor/enemy/em30.h"
#include "actor/enemy/delprt.h"

// Actor em29, a whirlwind (tatsumaki) made of a chain of pieces, one following the path of the other. Type 2 pulls
// players and objects in. The helpers that do the pulling are at the end.

extern u8 encntSharedState[];

void em29_init(Entity *e);
void em29_move(Entity *e);
void em29_vacuumInit(Entity *e);
void em29_vacuum(Entity *e);
void em29_vacuumEnd(Entity *e);
void em29_die(Entity *e);

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 em29_anim0[] = {0, 5, 0, 0, 1, 5, 0, 0, 2, 5, 0, 0, 3, 5, 0, 0x80, 0x10, 0};

static const EntityFunc em29_stateTable[] = {
    em29_init, em29_kakudai, em29_move, em29_vacuumInit, em29_vacuum, em29_vacuumEnd, em29_die,
};
extern const u8 *const em29_anims[] = {em29_anim0};

static const u16 em29_scrollLimitsOut[] = {256, 256, 352, 288, 544, 352};
static const s8 em29_restZ[] = {-32, -16, 0};
static const u16 em29_scrollLimitsIn[] = {320, 216, 416, 248, 608, 304};
static const s8 em29_sinkZ[] = {-50, -22, 0, 0, 0, 6, 3, 3, 6, 6, 6};

// Em29 (0x020417e8): a follower whose parent raises trigger bit 0 restarts in action 6.
// Then runs the action handler and, for type 2, the two helpers below and a 0x1e-frame cycle that plays sound 0x59.
void Em29(Entity *e) {
    if (e->type2 != 0) {
        Vars_Parent *parent = VARS(Vars_Parent, e->parent);
        if (parent->triggerFlags & 1) {
            e->action = 6;
            e->timer = 0x1e;
            SPRITE_VIEW(e)->b8 |= 2;
            W(e)->scaleX = 0xf0;
            W(e)->scaleY = 0x120;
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
// scaleX/scaleY).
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
    W(e)->scaleX = 0x800;
    W(e)->scaleY = 0x600;
    scrollArgs[0] = W(e)->scaleX;
    scrollArgs[1] = W(e)->scaleY;
    scrollArgs[2] = 0;
    ObjAffineSet2((const KnifeObjAffineSrcData *)scrollArgs, e);
}

// Grows the picture (kakudai) to the type's size by stepping the scale down to em29_scrollLimitsOut.
void em29_kakudai(Entity *e) {
    W(e)->scaleX -= 0x18;
    W(e)->scaleY -= 0x10;
    u16 limitX = em29_scrollLimitsOut[e->type * 2];
    u8 clampedX = 0;
    if (W(e)->scaleX <= limitX) {
        W(e)->scaleX = limitX;
        clampedX = 1;
    }
    u16 limitY = em29_scrollLimitsOut[e->type * 2 + 1];
    if (W(e)->scaleY <= limitY) {
        W(e)->scaleY = limitY;
        if (clampedX) {
            e->action = 2;
        }
    }
    scrollArgs[0] = W(e)->scaleX;
    scrollArgs[1] = W(e)->scaleY;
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
    W(e)->scaleX += 8;
    W(e)->scaleY -= 8;
    u16 limitX = em29_scrollLimitsIn[e->type * 2];
    u8 reached = 0;
    if (W(e)->scaleX >= limitX) {
        W(e)->scaleX = limitX;
        reached++;
    }
    u16 limitY = em29_scrollLimitsIn[e->type * 2 + 1];
    if (W(e)->scaleY <= limitY) {
        W(e)->scaleY = limitY;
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
    scrollArgs[0] = W(e)->scaleX;
    scrollArgs[1] = W(e)->scaleY;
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
    W(e)->scaleX -= 8;
    W(e)->scaleY += 8;
    u16 limitX = em29_scrollLimitsOut[e->type * 2];
    u8 reached = 0;
    if (W(e)->scaleX <= limitX) {
        W(e)->scaleX = limitX;
        reached++;
    }
    u16 limitY = em29_scrollLimitsOut[e->type * 2 + 1];
    if (W(e)->scaleY >= limitY) {
        W(e)->scaleY = limitY;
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
    scrollArgs[0] = W(e)->scaleX;
    scrollArgs[1] = W(e)->scaleY;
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
        W(e)->scaleX -= 4;
        W(e)->scaleY += 8;
        scrollArgs[0] = W(e)->scaleX;
        scrollArgs[1] = W(e)->scaleY;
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

// Returns TRUE when the player can be pulled: PlCanBeMoved allows it, no blocking flag or heavy item, not in action 6.
BOOL movecheck(Entity *e) {
    if (PlCanBeMoved(e) != 0) {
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
                if (PlCanBeMoved(leader) != 0) {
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

// plhikiyose (0x02042044): pulls every player that is allowed to be dragged towards the enemy, then walks the entity
// list: entries of kind 2, 3 (moving) or 5 are nudged towards the enemy, kind 4 entries try to start a segment.
void plhikiyose(Entity *e) {
    Entity *end;
    Entity *node;
    u8 grabbed = 3;

    switch (gameState.playerCount) {
    case 4:
        if (movecheck(playerWork[3].entity)) {
            hikiyoseSet(e, playerWork[3].entity, e->speed);
        }
    case 3:
        if (movecheck(playerWork[2].entity)) {
            hikiyoseSet(e, playerWork[2].entity, e->speed);
        }
    case 2:
        if (movecheck(playerWork[1].entity)) {
            hikiyoseSet(e, playerWork[1].entity, e->speed);
        }
    default:
        if (movecheck(playerWork[0].entity)) {
            hikiyoseSet(e, playerWork[0].entity, e->speed);
        }
    }
    end = (Entity *)&objListHeads[2];
    node = (Entity *)objListHeads[2].next;
    if (node == NULL || end == node) {
        return;
    }
    do {
        switch (node->objId) {
        case 3:
        case 5:
            if (node->speed == 0) {
                break;
            }
        case 2:
            LinearMoveDirection(node, e->speed + 0x80, GetFacingDirection(node, e));
            break;
        case 4:
            if (*(u16 *)&node->unk_64[0] != 0) {
                break;
            }
            if (node->action == 2 && node->subAction < 2) {
                break;
            }
            if (hikiyoseSet(e, node, e->speed + 0x80)) {
                node->subAction = grabbed;
            }
            break;
        }
        node = (Entity *)((EntityNode *)node)->next;
    } while (end != node);
}

// moveInit (0x020421f8): fills the eight bytes at 0x78 with 0x88.
void moveInit(Entity *e) {
    W(e)->orbitOffsets[0] = 0x88;
    W(e)->orbitOffsets[1] = 0x88;
    W(e)->orbitOffsets[2] = 0x88;
    W(e)->orbitOffsets[3] = 0x88;
    W(e)->orbitOffsets[4] = 0x88;
    W(e)->orbitOffsets[5] = 0x88;
    W(e)->orbitOffsets[6] = 0x88;
    W(e)->orbitOffsets[7] = 0x88;
}
