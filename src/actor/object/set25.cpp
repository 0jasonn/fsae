#include "engine/functions.h"
#include "global.h"
#include "actor/object/object_handlers.h"
#include "actor/object/setcommon.h"
#include "actor/object/set25.h"
#include "engine/player.h"
#include "actor/object/set25_3.h"
#include "actor/object/recell.h"

// Actor set25: a breakable object made of map cells, in four sizes (type). Contacts damage it, it is redrawn below half
// health and breaks apart with smoke at 0.

void set25_move(Entity *e);

static const u16 set25_damagedCells0[] = {454, 436, 451, 457, 455, 441, 452, 458, 456, 446, 453, 459};
static const u8 set25_hitbox3[] = {0, 0, 0, 0, 0, 0, 40, 22};
static const u16 set25_damagedCells3[] = {
    454, 436, 437, 438, 439, 440, 457, 455, 441, 442, 443, 444, 445, 458, 456, 446, 447, 448, 449, 450, 459,
};
static const u16 set25_brokenCells3[] = {
    478, 460, 461, 462, 463, 464, 481, 479, 465, 466, 467, 468, 469, 482, 480, 470, 471, 472, 473, 474, 483,
};
static const u8 set25_smokeXOffsets[] = {8, 24, 40, 56}; // x offset of the smoke, indexed by timer >> 1
// Damage, indexed by the hurtType of the other entity
static const u8 set25_damageByHurtType[] = {
    0, 1, 0, 0, 1, 1, 1, 1, 4, 4, 4, 4, 0, 0, 0, 0, 8, 8, 8, 8, 1, 1, 6, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};
static const s8 set25_kudakeXOffsets[] = {-8, -16, -24, -32}; // x offset of the debris per type
static const u16 set25_damagedCells2[] = {
    454, 436, 437, 438, 451, 457, 455, 441, 442, 443, 452, 458, 456, 446, 447, 448, 453, 459,
};
static const EntityFunc set25_stateTable[] = {set25_init, set25_move, set25_end}; // indexed by action
static const u16 set25_brokenCells0[] = {478, 460, 475, 481, 479, 465, 476, 482, 480, 470, 477, 483};
static const u16 set25_damagedCells1[] = {454, 436, 437, 440, 457, 455, 441, 442, 445, 458, 456, 446, 447, 450, 459};
static const u16 set25_brokenCells2[] = {
    478, 460, 461, 462, 475, 481, 479, 465, 466, 467, 476, 482, 480, 470, 471, 472, 477, 483,
};
static const u16 set25_brokenCells1[] = {478, 460, 461, 464, 481, 479, 465, 466, 469, 482, 480, 470, 471, 474, 483};
static const u8 set25_hitbox0[] = {0, 0, 0, 0, 0, 0, 16, 22};
static const u8 set25_hitbox1[] = {0, 0, 0, 0, 0, 0, 24, 22};
static const u8 set25_hitbox2[] = {0, 0, 0, 0, 0, 0, 32, 22};
// Hitbox per type
static const u8 *const set25_hitboxTable[] = {set25_hitbox0, set25_hitbox1, set25_hitbox2, set25_hitbox3};
// Replacement cell ids per type once broken
static const u16 *const recell1Cells[] = {
    set25_brokenCells0, set25_brokenCells1, set25_brokenCells2, set25_brokenCells3,
};
// Replacement cell ids per type, below half health
static const u16 *const recell0Cells[] = {
    set25_damagedCells0, set25_damagedCells1, set25_damagedCells2, set25_damagedCells3,
};

// Dispatcher: runs the handler for the current action.
void Set25(Entity *e) {
    set25_stateTable[e->action](e);
}

// Sets the health (0x64), the hitbox of the type and which contacts it reacts to.
void set25_init(Entity *e) {
    e->action++;
    e->health = 0x64;
    e->statusFlags = 0x89;
    e->hurtType = 0x38;
    e->hitType = 0x3e;
    e->hitbox = set25_hitboxTable[e->type];
    e->collisionMask = 0x21aa;
}

// Counts the four contact timers and the subtimer down. When the contacted entity touches this one, the timer of its type
// is checked and vitaldec is called when it has run out.
void set25_move(Entity *e) {
    if (VARS(Vars_Set25, e)->timers[0] != 0) {
        VARS(Vars_Set25, e)->timers[0]--;
    }
    if (VARS(Vars_Set25, e)->timers[1] != 0) {
        VARS(Vars_Set25, e)->timers[1]--;
    }
    if (VARS(Vars_Set25, e)->timers[2] != 0) {
        VARS(Vars_Set25, e)->timers[2]--;
    }
    if (VARS(Vars_Set25, e)->timers[3] != 0) {
        VARS(Vars_Set25, e)->timers[3]--;
    }
    if (e->subtimer != 0) {
        e->subtimer--;
    }
    if ((e->contactFlags & 0x80) == 0) {
        return;
    }
    switch (e->contactedEntity->type) {
    case 0:
        if (VARS(Vars_Set25, e)->timers[0] != 0) {
            return;
        }
        vitaldec(e, &VARS(Vars_Set25, e)->timers[0]);
        return;
    case 1:
        if (VARS(Vars_Set25, e)->timers[1] != 0) {
            return;
        }
        vitaldec(e, &VARS(Vars_Set25, e)->timers[1]);
        return;
    case 2:
        if (VARS(Vars_Set25, e)->timers[2] != 0) {
            return;
        }
        vitaldec(e, &VARS(Vars_Set25, e)->timers[2]);
        return;
    case 3:
        if (VARS(Vars_Set25, e)->timers[3] != 0) {
            return;
        }
        vitaldec(e, &VARS(Vars_Set25, e)->timers[3]);
        return;
    default:
        if (e->subtimer != 0) {
            return;
        }
        vitaldec(e, &e->subtimer);
        return;
    }
}

// Makes smoke on odd frames until the count in subtimer is reached, then redraws the cells, shakes the screen and
// removes the actor.
void set25_end(Entity *e) {
    u8 timer = ++e->timer;
    if (timer < e->subtimer) {
        if (timer & 1) {
            breakSmokeSet(e);
        }
    } else {
        recell1(e);
        YureSet(8, 0);
        PutObjWork(e);
    }
}

// Spawns a debris piece (set work 15) at a random offset around e; the spread grows with e->type
void kudakeSet(Entity *e) {
    Entity *set;
    u32 roll;
    u32 roll2;
    u16 offset;
    u8 type;
    int base;

    set = GetSetWork(15, 15, 0);
    if (set == NULL) {
        return;
    }
    type = e->type;
    roll = Random();
    roll2 = Random();
    base = set25_kudakeXOffsets[type] + (roll % (type + 2)) * 16;
    offset = base + (roll2 & 7) - 4;
    roll = Random();
    ObjPosCopyOfs32(e, set, (s16)offset << 16, (s16)((roll & 0x1f) - 0x10) << 16);
}

typedef struct Vars_Vitaldec {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ u32 recellDone; // set once recell0 has run for this actor (low health)
} Vars_Vitaldec;

// Applies the contact damage of the other entity to this one and reacts to it
void vitaldec(Entity *e, u8 *timer) {
    Entity *other;
    u8 damage;
    u8 health;

    other = e->contactedEntity;
    if (other->hurtType >= 0x24) {
        return;
    }
    damage = set25_damageByHurtType[other->hurtType];
    if (damage == 0) {
        return;
    }
    *timer = 8;
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        if (Knife_Single_SinglePlay_GetInstance()[1] != 0) {
            if (playerWork[0].entity->frameIndex == playerWork[1].entity->frameIndex) {
                damage = damage << 1;
            }
        }
    }
    if (damage > e->health) {
        e->health = 0;
    } else {
        e->health = e->health - damage;
    }
    health = e->health;
    if (health != 0) {
        if (VARS(Vars_Vitaldec, e)->recellDone == 0 && health < 0x32) {
            recell0(e);
            VARS(Vars_Vitaldec, e)->recellDone = 1;
        }
        kudakeSet(e);
    } else {
        e->action = e->action + 1;
        e->timer = 0;
        e->subtimer = (e->type + 1) * 2;
        e->statusFlags = e->statusFlags & 0x7f;
    }
}

// Rewrites the map cells around a block (recell0/recell1, 0x02066910 and 0x02067040): the cell list for the block type
// is applied around the cell under the block position; cases 0 and 2 start 8 pixels to the left.
void recell0(Entity *e) {
    const u16 *cells;
    int cell;

    cells = recell0Cells[e->type];
    switch (e->type) {
    case 0:
        cell = (u16)(((e->x.HALF.HI - 8 - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6));
        RewCell(cells[0], cell - 65, e->layer);
        RewCell(cells[1], cell - 64, e->layer);
        RewCell(cells[2], cell - 63, e->layer);
        RewCell(cells[3], cell - 62, e->layer);
        RewCell(cells[4], cell - 1, e->layer);
        RewCell(cells[5], cell, e->layer);
        RewCell(cells[6], cell + 1, e->layer);
        RewCell(cells[7], cell + 2, e->layer);
        RewCell(cells[8], cell + 63, e->layer);
        RewCell(cells[9], cell + 64, e->layer);
        RewCell(cells[10], cell + 65, e->layer);
        RewCell(cells[11], cell + 66, e->layer);
        break;
    case 1:
        cell = (u16)(((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6));
        RewCell(cells[0], cell - 66, e->layer);
        RewCell(cells[1], cell - 65, e->layer);
        RewCell(cells[2], cell - 64, e->layer);
        RewCell(cells[3], cell - 63, e->layer);
        RewCell(cells[4], cell - 62, e->layer);
        RewCell(cells[5], cell - 2, e->layer);
        RewCell(cells[6], cell - 1, e->layer);
        RewCell(cells[7], cell, e->layer);
        RewCell(cells[8], cell + 1, e->layer);
        RewCell(cells[9], cell + 2, e->layer);
        RewCell(cells[10], cell + 62, e->layer);
        RewCell(cells[11], cell + 63, e->layer);
        RewCell(cells[12], cell + 64, e->layer);
        RewCell(cells[13], cell + 65, e->layer);
        RewCell(cells[14], cell + 66, e->layer);
        break;
    case 2:
        cell = (u16)(((e->x.HALF.HI - 8 - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6));
        RewCell(cells[0], cell - 66, e->layer);
        RewCell(cells[1], cell - 65, e->layer);
        RewCell(cells[2], cell - 64, e->layer);
        RewCell(cells[3], cell - 63, e->layer);
        RewCell(cells[4], cell - 62, e->layer);
        RewCell(cells[5], cell - 61, e->layer);
        RewCell(cells[6], cell - 2, e->layer);
        RewCell(cells[7], cell - 1, e->layer);
        RewCell(cells[8], cell, e->layer);
        RewCell(cells[9], cell + 1, e->layer);
        RewCell(cells[10], cell + 2, e->layer);
        RewCell(cells[11], cell + 3, e->layer);
        RewCell(cells[12], cell + 62, e->layer);
        RewCell(cells[13], cell + 63, e->layer);
        RewCell(cells[14], cell + 64, e->layer);
        RewCell(cells[15], cell + 65, e->layer);
        RewCell(cells[16], cell + 66, e->layer);
        RewCell(cells[17], cell + 67, e->layer);
        break;
    case 3:
        cell = (u16)(((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6));
        RewCell(cells[0], cell - 67, e->layer);
        RewCell(cells[1], cell - 66, e->layer);
        RewCell(cells[2], cell - 65, e->layer);
        RewCell(cells[3], cell - 64, e->layer);
        RewCell(cells[4], cell - 63, e->layer);
        RewCell(cells[5], cell - 62, e->layer);
        RewCell(cells[6], cell - 61, e->layer);
        RewCell(cells[7], cell - 3, e->layer);
        RewCell(cells[8], cell - 2, e->layer);
        RewCell(cells[9], cell - 1, e->layer);
        RewCell(cells[10], cell, e->layer);
        RewCell(cells[11], cell + 1, e->layer);
        RewCell(cells[12], cell + 2, e->layer);
        RewCell(cells[13], cell + 3, e->layer);
        RewCell(cells[14], cell + 61, e->layer);
        RewCell(cells[15], cell + 62, e->layer);
        RewCell(cells[16], cell + 63, e->layer);
        RewCell(cells[17], cell + 64, e->layer);
        RewCell(cells[18], cell + 65, e->layer);
        RewCell(cells[19], cell + 66, e->layer);
        RewCell(cells[20], cell + 67, e->layer);
        break;
    }
}

// Like recell0, but writes the cells of the destroyed object (recell1Cells).
void recell1(Entity *e) {
    const u16 *cells;
    int cell;

    cells = recell1Cells[e->type];
    switch (e->type) {
    case 0:
        cell = (u16)(((e->x.HALF.HI - 8 - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6));
        RewCell(cells[0], cell - 65, e->layer);
        RewCell(cells[1], cell - 64, e->layer);
        RewCell(cells[2], cell - 63, e->layer);
        RewCell(cells[3], cell - 62, e->layer);
        RewCell(cells[4], cell - 1, e->layer);
        RewCell(cells[5], cell, e->layer);
        RewCell(cells[6], cell + 1, e->layer);
        RewCell(cells[7], cell + 2, e->layer);
        RewCell(cells[8], cell + 63, e->layer);
        RewCell(cells[9], cell + 64, e->layer);
        RewCell(cells[10], cell + 65, e->layer);
        RewCell(cells[11], cell + 66, e->layer);
        break;
    case 1:
        cell = (u16)(((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6));
        RewCell(cells[0], cell - 66, e->layer);
        RewCell(cells[1], cell - 65, e->layer);
        RewCell(cells[2], cell - 64, e->layer);
        RewCell(cells[3], cell - 63, e->layer);
        RewCell(cells[4], cell - 62, e->layer);
        RewCell(cells[5], cell - 2, e->layer);
        RewCell(cells[6], cell - 1, e->layer);
        RewCell(cells[7], cell, e->layer);
        RewCell(cells[8], cell + 1, e->layer);
        RewCell(cells[9], cell + 2, e->layer);
        RewCell(cells[10], cell + 62, e->layer);
        RewCell(cells[11], cell + 63, e->layer);
        RewCell(cells[12], cell + 64, e->layer);
        RewCell(cells[13], cell + 65, e->layer);
        RewCell(cells[14], cell + 66, e->layer);
        break;
    case 2:
        cell = (u16)(((e->x.HALF.HI - 8 - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6));
        RewCell(cells[0], cell - 66, e->layer);
        RewCell(cells[1], cell - 65, e->layer);
        RewCell(cells[2], cell - 64, e->layer);
        RewCell(cells[3], cell - 63, e->layer);
        RewCell(cells[4], cell - 62, e->layer);
        RewCell(cells[5], cell - 61, e->layer);
        RewCell(cells[6], cell - 2, e->layer);
        RewCell(cells[7], cell - 1, e->layer);
        RewCell(cells[8], cell, e->layer);
        RewCell(cells[9], cell + 1, e->layer);
        RewCell(cells[10], cell + 2, e->layer);
        RewCell(cells[11], cell + 3, e->layer);
        RewCell(cells[12], cell + 62, e->layer);
        RewCell(cells[13], cell + 63, e->layer);
        RewCell(cells[14], cell + 64, e->layer);
        RewCell(cells[15], cell + 65, e->layer);
        RewCell(cells[16], cell + 66, e->layer);
        RewCell(cells[17], cell + 67, e->layer);
        break;
    case 3:
        cell = (u16)(((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6));
        RewCell(cells[0], cell - 67, e->layer);
        RewCell(cells[1], cell - 66, e->layer);
        RewCell(cells[2], cell - 65, e->layer);
        RewCell(cells[3], cell - 64, e->layer);
        RewCell(cells[4], cell - 63, e->layer);
        RewCell(cells[5], cell - 62, e->layer);
        RewCell(cells[6], cell - 61, e->layer);
        RewCell(cells[7], cell - 3, e->layer);
        RewCell(cells[8], cell - 2, e->layer);
        RewCell(cells[9], cell - 1, e->layer);
        RewCell(cells[10], cell, e->layer);
        RewCell(cells[11], cell + 1, e->layer);
        RewCell(cells[12], cell + 2, e->layer);
        RewCell(cells[13], cell + 3, e->layer);
        RewCell(cells[14], cell + 61, e->layer);
        RewCell(cells[15], cell + 62, e->layer);
        RewCell(cells[16], cell + 63, e->layer);
        RewCell(cells[17], cell + 64, e->layer);
        RewCell(cells[18], cell + 65, e->layer);
        RewCell(cells[19], cell + 66, e->layer);
        RewCell(cells[20], cell + 67, e->layer);
        break;
    }
}

// Spawns four smoke pieces (set type 2) around the actor, offset by the table value on x and by 0x14 on y
void breakSmokeSet(Entity *e) {
    Entity *piece;

    piece = GetSetWork(15, 2, 0);
    if (piece != NULL) {
        piece->x.HALF.HI = e->x.HALF.HI - set25_smokeXOffsets[e->timer >> 1];
        piece->y.HALF.HI = e->y.HALF.HI - 0x14;
        piece->layer = e->layer;
    }
    piece = GetSetWork(15, 2, 0);
    if (piece != NULL) {
        piece->x.HALF.HI = e->x.HALF.HI + set25_smokeXOffsets[e->timer >> 1];
        piece->y.HALF.HI = e->y.HALF.HI - 0x14;
        piece->layer = e->layer;
    }
    piece = GetSetWork(15, 2, 0);
    if (piece != NULL) {
        piece->x.HALF.HI = e->x.HALF.HI - set25_smokeXOffsets[e->timer >> 1];
        piece->y.HALF.HI = e->y.HALF.HI + 0x14;
        piece->layer = e->layer;
    }
    piece = GetSetWork(15, 2, 0);
    if (piece != NULL) {
        piece->x.HALF.HI = e->x.HALF.HI + set25_smokeXOffsets[e->timer >> 1];
        piece->y.HALF.HI = e->y.HALF.HI + 0x14;
        piece->layer = e->layer;
    }
}
