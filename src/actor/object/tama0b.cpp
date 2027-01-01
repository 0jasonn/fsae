#include "engine/functions.h"
#include "ui/stagesel_common.h"
#include "global.h"
#include "actor/object/object_handlers.h"

// Actor tama0b: the shots of tama0a. Type 0 flies in an arc and bursts on landing, type 1 flies until it hits a wall.

void tama0a_type1_move(Entity *e);
void tama0a_type0_init(Entity *e);
void tama0a_type0_move(Entity *e);

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 tama0b_anim0[] = {0, 3, 0, 0, 1, 3, 0, 0, 2, 3, 0, 0, 3, 3, 0, 0, 4, 3, 0, 0x80, 0x14, 0};
static const u8 tama0b_anim1[] = {0, 3, 0, 0, 5, 3, 0, 0, 6, 3, 0, 0, 7, 3, 0, 0, 8, 3, 0, 0x80, 0x14, 0};

static const u8 tama0a_type1Hitbox[] = {0, 0, 2, 1, 1, 2, 3, 3}; // hitbox of the tama0a type 1 ball
extern const u8 *const tama0b_anims[] = {tama0b_anim0, tama0b_anim1};

static const EntityFunc tama0a_type1Actions[] = {tama0a_type1_init, tama0a_type1_move};
static const EntityFunc tama0a_type0Actions[] = {tama0a_type0_init, tama0a_type0_move};
static const u8 tama0a_type0Hitbox[] = {0, 0, 4, 2, 2, 4, 6, 6};

// Tama0b, 0x0207cb1c. Runs the action of the table for its type.
void Tama0b(Entity *e) {
    if (e->type != 0) {
        tama0a_type1Actions[e->action](e);
    } else {
        tama0a_type0Actions[e->action](e);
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
    e->hitbox = tama0a_type0Hitbox;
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

// The shot flies and falls 2 pixels per frame. On landing it makes the ground effect and, for type2 0, four new shots
// at right angles from a random odd direction, then removes itself.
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

// Starts the type 1 shot, with a timer of 5 when none was given.
void tama0a_type1_init(Entity *e) {
    e->action = 1;
    if (e->timer == 0) {
        e->timer = 5;
    }
    e->spriteSettings.draw = 1;
    e->hitbox = tama0a_type1Hitbox;
    InitAnimationForceUpdate(e, 1);
}

// tama0a_type1_move, 0x0207cd40. Once the shot hits a wall (wall flags nonzero) it counts the timer down; when the
// timer ends or the wall is the 0xffff kind, it leaves a smoke puff and removes itself.
void tama0a_type1_move(Entity *e) {
    s32 timer;
    UpdateAnimationSingleFrame(e);
    tamaMove2Reflect(e);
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
