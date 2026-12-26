#include "engine/functions.h"
#include "ui/stagesel_common.h"
#include "global.h"
#include "actor/object/object_handlers.h"

// tama0a.cpp: 0x0207c974 .. 0x0207cdb4, 9 functions. Address -> name:
//   0x0207c974 Tama0a, 0x0207c9a8 tama0a_init, 0x0207ca34 tama0a_move, 0x0207cb1c Tama0b,
//   0x0207cb58 tama0a_type0_init, 0x0207cc1c tama0a_type0_move, 0x0207ccfc tama0a_type1_init,
//   0x0207cd40 tama0a_type1_move, 0x0207cd98 Tama0c

// Tama0a actor family. Address -> name (original names from symbols.txt):
//   0x0207c974 Tama0a, 0x0207c9a8 tama0a_init, 0x0207ca34 tama0a_move, 0x0207cb1c Tama0b

extern const EntityFunc data_020dc9ec[]; // Tama0a action table, indexed by e->action
extern const EntityFunc data_020dca78[]; // Tama0b action table for type != 0
extern const EntityFunc data_020dca60[]; // Tama0b action table for type 0

// Tama0a, 0x0207c974. Runs the action while the parent is alive (its health byte is nonzero), otherwise removes it.
void Tama0a(Entity *e) {
    if (e->parent->health != 0) {
        data_020dc9ec[e->action](e);
    } else {
        PutObjWork(e);
    }
}

// tama0a_init, 0x0207c9a8. Copies the parent's sprite settings and position, then starts the first action.
void tama0a_init(Entity *e) {
    Entity *parent = e->parent;
    e->action = 1;
    e->spriteSettings.draw = 1;
    e->drawFlags.sortPriority = 3;
    e->spriteSettings.oamPriority = parent->spriteSettings.oamPriority;
    e->spriteSettings.drawList = parent->spriteSettings.drawList;
    ObjPosCopyOfs32(parent, e, 0, 1);
    InitAnimationForceUpdate(e, 0);
    EnqueueSFX(0x9c);
}

// tama0a_move, 0x0207ca34. Follows the parent, runs the animation and, when the frame bit 0 is set on a type 0
// actor, spawns or moves the matching child. Removes the actor when frame bit 7 is set.
void tama0a_move(Entity *e) {
    Entity *other;
    ObjPosCopyOfs32(e->parent, e, 0, 1);
    UpdateAnimationSingleFrame(e);
    if ((e->frame & 1) != 0 && e->type == 0) {
        u8 kind = e->type2;
        e->frame = 0;
        if (kind == 0) {
            other = GetTamaWork(0xb);
            if (other != 0) {
                ObjPosCopy(e, other);
            }
        } else {
            other = GetTamaWork(0x11);
            if (other != 0) {
                Entity *aim;
                ObjPosCopy(e, other);
                other->parent = e->parent;
                other->y.HALF.HI -= 0x1a;
                other->type = 1;
                other->type2 = 1;
                aim = EmGetAimPl();
                other->direction = GetFacingDirection(e, aim);
                other->timer = aim->type;
                EnqueueSFX(0xb5);
            }
        }
    }
    if ((e->frame & 0x80) != 0) {
        PutObjWork(e);
    }
}

// Tama0b, 0x0207cb1c. Runs the action of the table for its type.
void Tama0b(Entity *e) {
    if (e->type != 0) {
        data_020dca78[e->action](e);
    } else {
        data_020dca60[e->action](e);
    }
}

// tama0a_type0_init (0x0207cb58): starts the type 0 shot. With type2 set it flies at a fixed speed; otherwise it aims
// at a random player.
void tama0a_type0_init(Entity *e) {
    e->action = 1;
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 2;
    e->y.WORD += 1;
    e->z.HALF.HI -= 0x1a;
    e->hitbox = data_020dca68;
    e->drawFlags.sortPriority = 3;
    if (e->type2 != 0) {
        e->speed = 0x1c0;
    } else {
        u32 index = Random() % gameState.playerCount;
        e->direction = GetFacingDirection(e, playerWork[index].entity);
        e->speed = 0x180;
    }
    InitAnimationForceUpdate(e, 0);
    EnqueueSFX(0x9d);
}

// tama0a_type0_move (0x0207cc1c): the shot flies, its height rises by 2 per frame. On landing (height >= 0) it spawns
// the ground effect and, for type2 0, four shots in the odd directions of a random quadrant, then removes itself.
void tama0a_type0_move(Entity *e) {
    MoveDir(e);
    UpdateAnimationSingleFrame(e);
    e->z.HALF.HI += 2;
    if (e->z.HALF.HI < 0) {
        return;
    }
    e->z.HALF.HI = 0;
    Entity *effect = GetSetWork(0xf, 6, 0);
    if (effect != NULL) {
        ObjPosCopy(e, effect);
        if (e->type2 != 0) {
            effect->type2 = 0x40;
            SoundReq(0xc4);
        }
    }
    if (e->type2 == 0) {
        u8 base = ((Random() & 3) << 1) + 1;
        u16 i;
        for (i = 0; i < 4; i++) {
            Entity *shot = GetTamaWork(0xb);
            if (shot != NULL) {
                shot->type = 1;
                shot->direction = base + i * 8;
                ObjPosCopy(e, shot);
            }
        }
    }
    PutObjWork(e);
}

// 0x0207ccfc tama0a_type1_init (original type1_init): starts the type 1 ball in action 1 with a default timer of 5.

void tama0a_type1_init(Entity *e) {
    e->action = 1;
    if (e->timer == 0) {
        e->timer = 5;
    }
    e->spriteSettings.draw = 1;
    e->hitbox = data_020dca70;
    InitAnimationForceUpdate(e, 1);
}

// Tama0a actor family. Address -> name (original names from symbols.txt):
//   0x0207cd40 tama0a_type1_move, 0x0207cd98 Tama0c

// tama0a_type1_move, 0x0207cd40. Once the shot hits a wall (wall flags nonzero) it counts the timer down; when the
// timer ends or the wall is the 0xffff kind, it leaves a smoke puff and removes itself.
void tama0a_type1_move(Entity *e) {
    s32 timer;
    UpdateAnimationSingleFrame(e);
    func_0208b628(e);
    if (e->wallFlags == 0) {
        return;
    }
    timer = e->timer - 1;
    e->timer = timer;
    if (e->wallFlags != 0xffff) {
        if ((timer & 0xff) != 0) {
            return;
        }
    }
    SKemuriSet(e);
    PutObjWork(e);
}

extern const EntityFunc data_020dcabc[]; // Tama0c action table, indexed by e->action

// Tama0c, 0x0207cd98. Runs the action of the current state.
void Tama0c(Entity *e) {
    data_020dcabc[e->action](e);
}
