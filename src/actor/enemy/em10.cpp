#include "engine/functions.h"
#include "actor/enemy/em09.h"
#include "global.h"
#include "engine/player.h"
#include "types.h"

// Actor em10: sleeps as an obstacle, wakes when hit, moves about after the
// attacker for a while, then lines up with the cell grid and goes back to sleep.

static const u16 em10_blockMasks[] = {0xe, 0xe000, 0xe0, 0xe00};
static const u8 em10_hitbox[] = {0, 0, 6, 4, 4, 6, 9, 9};
static const u8 em10_awakeHitbox[] = {0, 0, 6, 4, 4, 6, 6, 6};
static const EntityFunc em10_normalActions[] = {
    em10_init, em10_nop, em10_awake, em10_move, em10_endmove0, em10_endmove1, em10_sleep,
};

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 em10_anim0[] = {
    23, 10, 0, 0x40, 24, 10, 0, 0x40, 19, 10, 0, 0x40, 20, 10, 0, 0x40, 21, 10, 0, 0x40, 22, 10, 0, 0xc0,
    0x18, 0,
};
static const u8 em10_anim1[] = {
    17, 10, 0, 0x40, 18, 10, 0, 0x40, 13, 10, 0, 0x40, 14, 10, 0, 0x40, 15, 10, 0, 0x40, 16, 10, 0, 0xc0,
    0x18, 0,
};
static const u8 em10_anim2[] = {
    5, 10, 0, 0x40, 6, 10, 0, 0x40, 1, 10, 0, 0x40, 2, 10, 0, 0x40, 3, 10, 0, 0x40, 4, 10, 0, 0xc0,
    0x18, 0,
};
static const u8 em10_anim3[] = {
    11, 10, 0, 0x40, 12, 10, 0, 0x40, 7, 10, 0, 0x40, 8, 10, 0, 0x40, 9, 10, 0, 0x40, 10, 10, 0, 0xc0,
    0x18, 0,
};
static const u8 em10_anim4[] = {
    25, 15, 0, 1, 26, 2, 0, 0, 27, 2, 0, 0, 28, 2, 0, 0, 25, 3, 0, 0, 26, 2, 0, 0,
    27, 2, 0, 0, 25, 3, 0, 0, 29, 3, 0, 2, 30, 4, 0, 0, 31, 4, 0, 0, 31, 255, 0, 0x80,
    4, 0,
};
static const u8 em10_anim5[] = {
    32, 4, 0, 0, 33, 4, 0, 0, 34, 4, 0, 0, 35, 4, 0, 0, 36, 4, 0, 0, 0, 4, 0, 0,
    32, 4, 0, 0, 33, 4, 0, 0, 34, 4, 0, 0, 35, 4, 0, 0, 36, 4, 0, 0, 0, 13, 0, 0,
    31, 13, 0, 1, 30, 3, 0, 0, 29, 11, 0, 0, 25, 255, 0, 0x80, 4, 0,
};

static const s8 em10_awakeSway[] = {-1, 1, 1, -1};
static const EntityFunc em10_actions[] = {em10_normal, em10_damage, KnockbackMove, EmDie, GenericConfused, EnemyVanish};
extern const u8 *const em10_anims[] = {em10_anim0, em10_anim1, em10_anim2, em10_anim3, em10_anim4, em10_anim5};

// Per-frame update of em10: runs the handler for the enemy's condition (em10_actions).
void Em10(Entity *e) {
    EnemyFunctionHandler(e, em10_actions);
}

// Normal condition of em10: runs the handler of the current action.
void em10_normal(Entity *e) {
    em10_normalActions[e->action](e);
}

// Damage handler: a hit while asleep wakes it and makes the attacking player its target; then the shared knockback
// runs.
void em10_damage(Entity *e) {
    if (e->action == 1) {
        e->action = 2;
        if (e->contactedEntity->objKind == 1) {
            VBP(e)->target = e->contactedEntity;
        } else if (e->contactedEntity->type < gameState.playerCount) {
            VBP(e)->target = playerWork[e->contactedEntity->type].entity;
        } else {
            VBP(e)->target = EmGetAimPl();
        }
        e->direction = GetFacingDirection(e, e->contactedEntity);
        EnqueueSFX(0x30);
    }
    GenericKnockback(e, em10_actions);
}

// Sets up the sleeping picture and sets the collision under it (attset).
void em10_init(Entity *e) {
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 2;
    e->hitbox = em10_hitbox;
    InitAnimationForceUpdate(e, 4);
    e->action = 1;
    e->animationState = 0xff;
    attset(e);
}

// Empty: the sleeping action, only a hit ends it.
void em10_nop(Entity *e) {
}

// Waking animation: shakes, then turns harmful and clears the collision under it, then starts to move towards the
// target for 600 frames.
void em10_awake(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame == 1) {
        u8 wobbleTimer = ++e->timer;
        if ((wobbleTimer & 1) != 0) {
            e->x.HALF.HI += em10_awakeSway[(wobbleTimer & 6) >> 1];
        }
        return;
    }
    if (e->frame == 2) {
        e->frame = 0;
        e->collisionMask = 0x21ff;
        e->hitType = 0x1c;
        e->hitbox = em10_awakeHitbox;
        attreset(e);
        return;
    }
    if ((e->frame & 0x80) != 0) {
        e->action = 3;
        e->subtimer = 0x10;
        VBH(e)->moveTimer = 0x258;
        {
            int targetDir = GetDirectionToEntity(e, VBP(e)->target);
            int facing = (targetDir + 4) & 0x18;
            e->direction = facing;
            e->animationState = facing >> 3;
            InitAnimationForceUpdate(e, e->animationState);
        }
    }
}

// Moves, correcting its direction towards the target every 16 frames, until moveTimer runs out.
void em10_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    ProcessMovement0(e);
    if (--e->subtimer == 0) {
        e->subtimer = 0x10;
        dirSet(e);
        {
            u8 anim = e->direction >> 3;
            if (anim != e->animationState) {
                e->animationState = anim;
                InitAnimationForceUpdate(e, anim);
            }
        }
    }
    if (--VBH(e)->moveTimer == 0) {
        e->action = 4;
    }
}

// Keeps moving until it is in the middle of a cell, then turns to line up the other axis (nextendmoveset). Turns around
// at walls and dies on collision value 0xf.
void em10_endmove0(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (poscheck(e) != 0) {
        nextendmoveset(e);
        return;
    }
    if (ProcessMovement0(e) != 0) {
        return;
    }
    if (GetCollisionDataAtEntity(e) == 0xf) {
        e->health = 0;
        return;
    }
    {
        int reversedDir = e->direction ^ 0x10;
        e->direction = reversedDir;
        InitAnimationForceUpdate(e, (reversedDir & 0xff) >> 3);
    }
}

// Like em10_endmove0, but goes to sleep once it is in the middle of a cell.
void em10_endmove1(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (poscheck(e) != 0) {
        sleepSet(e);
        return;
    }
    if (ProcessMovement0(e) != 0) {
        return;
    }
    if (GetCollisionDataAtEntity(e) == 0xf) {
        e->health = 0;
        return;
    }
    {
        int reversedDir = e->direction ^ 0x10;
        e->direction = reversedDir;
        InitAnimationForceUpdate(e, (reversedDir & 0xff) >> 3);
    }
}

// Plays the falling asleep animation and sets the collision under it again; dies instead on collision value 0xf.
void em10_sleep(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame == 1) {
        if (GetCollisionDataAtEntity(e) == 0xf) {
            e->health = 0;
            return;
        }
        e->frame = 0;
        e->collisionMask = 0x2055;
        e->hitType = 1;
        e->hitbox = em10_hitbox;
        attset(e);
        return;
    }
    if ((e->frame & 0x80) != 0) {
        e->action = 1;
        InitAnimationForceUpdate(e, 4);
    }
}

// Attset: saves the attribute byte of the cell under the entity in the layer and marks it with 0x0f.
void attset(Entity *e) {
    int bg = GetBgBuffAdrs(e->layer);
    u16 cell = (u16)(((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6));
    u8 *map = (u8 *)(bg + 4 + 0x2000);
    VBCELL(e)->savedCell = map[cell];
    map[cell] = 0xf;
}

// Attreset: writes the saved attribute byte back into the cell under the entity.
void attreset(Entity *e) {
    int bg = GetBgBuffAdrs(e->layer);
    u16 cell = (u16)(((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6));
    u8 *map = (u8 *)(bg + cell + 0x2000);
    map[4] = VBCELL(e)->savedCell;
}

// poscheck (0x0203afd0): true when the coordinate that matters for the facing direction (x for directions with bit 3, y
// otherwise) is centred on its tile (low nibble 8). While moving faster than 0x100 a nibble of 7..9 is enough and the
// coordinate is snapped to the tile centre.
int poscheck(Entity *e) {
    s16 *pos;
    s16 value;
    u8 nibble;

    if (e->direction & 8) {
        pos = &e->x.HALF.HI;
    } else {
        pos = &e->y.HALF.HI;
    }
    value = *pos;
    nibble = value & 0xf;
    if (e->speed <= 0x100) {
        if (nibble == 8) {
            return 1;
        }
    } else if (nibble >= 7 && nibble <= 9) {
        *pos = (value & 0x3f0) + 8;
        return 1;
    }
    return 0;
}

// Goes to sleep when the other axis is in the middle of a cell too, else turns towards that middle and keeps moving.
void nextendmoveset(Entity *e) {
    if ((e->direction & 8) != 0) {
        if ((e->y.HALF.HI & 0xf) == 8) {
            sleepSet(e);
            return;
        }
        if ((u32)(e->y.HALF.HI & 0xf) < 8) {
            e->direction = 0x10;
        } else {
            e->direction = 0;
        }
    } else {
        if ((e->x.HALF.HI & 0xf) == 8) {
            sleepSet(e);
            return;
        }
        if ((u32)(e->x.HALF.HI & 0xf) < 8) {
            e->direction = 8;
        } else {
            e->direction = 0x18;
        }
    }
    e->action = 4;
    InitAnimationForceUpdate(e, (e->direction & 0xff) >> 3);
}

// Starts the falling asleep action.
void sleepSet(Entity *e) {
    e->action = 6;
    InitAnimationForceUpdate(e, 5);
    EnqueueSFX(0x30);
}

// Turns in the one of the four directions nearest to the target; if the way is blocked there, along the other axis.
void dirSet(Entity *e) {
    int desiredDir = GetDirectionToEntity(e, VBP(e)->target);
    u8 currentDir = e->direction;
    if ((e->wallFlags & em10_blockMasks[currentDir >> 3]) != 0) {
        if (((desiredDir + 4) & 0x18) == currentDir) {
            if ((currentDir & 8) != 0) {
                if (VBP(e)->target->y.HALF.HI > e->y.HALF.HI) {
                    desiredDir = 0x10;
                } else if (VBP(e)->target->y.HALF.HI < e->y.HALF.HI) {
                    desiredDir = 0;
                } else {
                    desiredDir = Random() & 0x10;
                }
            } else {
                if (VBP(e)->target->x.HALF.HI > e->x.HALF.HI) {
                    desiredDir = 8;
                } else if (VBP(e)->target->x.HALF.HI < e->x.HALF.HI) {
                    desiredDir = 0x18;
                } else {
                    desiredDir = (u8)((Random() & 0x10) + 8);
                }
            }
        }
    }
    e->direction = (desiredDir + 4) & 0x18;
}
