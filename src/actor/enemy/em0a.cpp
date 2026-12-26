#include "engine/functions.h"
#include "global.h"
#include "actor/enemy/em13.h"
#include "actor/enemy/em0a.h"
#include "types.h"
#include "actor/enemy/em00.h"

// Actor em0a: em0a_gatagata, em0a_jump, em0a_wait, em0a_move.

// em0a_gatagata: while the object has no child it searches for one in an area that grows by 0x10 every 4 frames.
// The timer bobs the y position through a 4-step table; when it runs out the action advances, the cell under the
// object is rewritten (by type) and a new set object is made at its position.
void em0a_gatagata(Entity *e) {
    if (e->child == NULL) {
        if ((e->timer & 3) == 0) {
            e->subtimer += 0x10;
        }
        Entity *found = FindTargetInRange(e, e->subtimer, e->subtimer);
        if (found != NULL) {
            e->child = found;
        }
    }
    e->timer--;
    e->y.HALF.HI += em0aBobOffsets[e->timer & 3];
    if (e->timer != 0) {
        return;
    }
    e->action += 1;
    e->zVelocity = 0x20000;
    u16 cell;
    switch (e->type) {
    case 0:
        if ((e->layer >> 14) != 2) {
            cell = (u16)(((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6));
            RewCell(0x2f, cell, e->layer);
        } else {
            cell = (u16)(((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6));
            RewCell(0x58, cell, e->layer);
        }
        break;
    case 1:
        cell = (u16)(((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6));
        RewCell(0x158, cell, e->layer);
        break;
    default:
        break;
    }
    {
        s32 slot = 0xf;
        Entity *obj = GetSetWork(slot, 4, 0x40);
        if (obj == NULL) {
            return;
        }
        ObjPosCopy(e, obj);
        SoundReqClipped(e, 0x230 - slot);
    }
}

// Jump: gravity, and when the actor is falling close to the floor it starts the next state with 30 frames.
void em0a_jump(Entity *e) {
    UpdateGravity(e, 0x2800);
    if (e->zVelocity >= 0) {
        return;
    }
    if (e->z.HALF.HI <= -8) {
        return;
    }
    e->action += 1;
    e->timer = 0x1e;
    e->statusFlags |= 0x80;
}

// Wait: counts the timer, then the subtimer with the frame bit; at the end the direction is set and the smoke starts.
void em0a_wait(Entity *e) {
    if (e->timer != 0) {
        e->timer -= 1;
        e->subtimer = 0xc;
        return;
    }
    UpdateAnimationSingleFrame(e);
    e->subtimer -= e->frame & 1;
    if (e->subtimer != 0) {
        return;
    }
    e->action += 1;
    if (e->child != 0) {
        e->direction = GetFacingDirection(e, e->child);
    } else {
        e->direction = Random() & 0x1f;
    }
    KemuriSet(e);
}

// Move: animation and the wall check; a hit on a wall copies the position and plays the sound, otherwise the map cell
// under the actor decides whether the actor keeps moving.
void em0a_move(Entity *e) {
    Entity *work;
    u16 cell;
    u16 kind;

    UpdateAnimationSingleFrame(e);
    ProcessMovement2(e);
    if (e->wallFlags != 0) {
        work = GetSetWork(0xf, 5, 0x40);
        if (work != 0) {
            ObjPosCopy(e, work);
            SoundReqClipped(e, 0x221);
        }
        PutObjWork(e);
        return;
    }
    if ((e->layer & 0x4000) == 0) {
        return;
    }
    s16 posY;
    s16 posX;

    posY = e->y.HALF.HI;
    posX = e->x.HALF.HI;
    cell = (u16)((posX >> 4) | ((posY >> 4) << 6));
    kind = (u16)(GetActTileForCellKind(GetCellKind(cell, e->layer)) + 0x3b8 + 0xfc00);
    if (kind > 1) {
        return;
    }
    work = GetSetWork(0xf, 5, 0x40);
    if (work != 0) {
        ObjPosCopy(e, work);
        SoundReqClipped(e, 0x221);
    }
    PutObjWork(e);
}
