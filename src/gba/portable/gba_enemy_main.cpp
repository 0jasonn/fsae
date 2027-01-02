#include "actor/enemy/encnt.h"
#include "actor/enemy/enemy_main.h"
#include "engine/data_0212c540.h"
#include "engine/frame_counter.h"
#include "engine/functions.h"
#include "engine/objwork.h"
#include "engine/player.h"
#include "engine/random.h"
#include "game/multiplay.h"

// C++ version of the frame code of the enemies in src/gba/gba_enemy.s for the portable build: main function, condition and hazard
// handlers, flashing after a hit, random picks. The other parts are in gba_enemy_move.cpp, gba_enemy_line.cpp and
// gba_enemy_spawn.cpp. Same behaviour as the assembly, not the same bytes.

#define CONTACT_TOUCHED 0x80 // Entity.contactFlags: touched this frame

// Results of GetObjNextFunction and GetNextFunction, indexes into the handler tables of the enemies
enum {
    CONDITION_NORMAL,
    CONDITION_CONTACT,
    CONDITION_KNOCKBACK,
    CONDITION_DEAD,
    CONDITION_CONFUSED,
    CONDITION_VANISH
};

// Results of GetTileHazardType
enum { HAZARD_NONE, HAZARD_PIT, HAZARD_WATER, HAZARD_LAVA };

// Moves an enemy for one frame, from objKindMoveFuncs. At action 0 it is set up first, and removed when EnemyInit says so. While
// data_0212c520 is set the enemies that are set up already are only drawn.
void EnemyMain(Entity *e) {
    if (e->action == 0) {
        if (EnemyInit(e)) {
            PutObjWork(e);
            return;
        }
    } else {
        if (data_0212c520 != 0) {
            DrawEntity(e);
            return;
        }
        UpdateIframes(e);
    }
    enemyMainTable[e->objId](e);
    e->contactFlags &= ~CONTACT_TOUCHED;
    DrawEntity(e);
}

// Events for all enemies, from data_0212c540.unk_2: bit 0 kills them, bit 1 ends their life time, bit 2 counts them in
// encntSpawnCount.
void ApplyEnemyEventFlags(Entity *e) {
    u16 events = data_0212c540.unk_2;

    if (events & 1) {
        e->health = 0;
    }
    if (events & 2) {
        // Only the low byte of the time is tested and set. A time of 0x100 stays as it is, 0x180 becomes 0x101. Looks like a
        // mistake of the original.
        u16 time = SPAWNV(e)->lifeTime;

        if ((time & 0xff) != 0) {
            SPAWNV(e)->lifeTime = (time & 0xff00) | 1;
            e->unk_6b = 0;
        }
    }
    if (events & 4) {
        encntSpawnCount++;
    }
}

// Over a pit: the enemy struggles for a moment with a fast animation, then it falls. Animations with bit 6 in the frame last longer.
static void fallIntoPit(Entity *e) {
    if (e->statusFlags != 0) {
        e->statusFlags = 0;
        e->timer = e->frame & 0x40 ? 32 : 1;
    }
    if (e->timer == 1) {
        gba_L_02085bcc(e);
    } else {
        e->timer--;
        UpdateAnimationFourFrames(e);
    }
}

static const EntityFunc hazardHandlers[] = {NULL, fallIntoPit, func_02085bc4, gba_L_02085bc8}; // by HAZARD_*

// The hazard under an enemy, one of HAZARD_*. On water and lava it stops taking part in hits; back on the ground it takes part again.
int EnemyCheckHazard(Entity *e) {
    int hazard = GetTileHazardType(e);

    if (hazard == HAZARD_NONE) {
        if (e->statusFlags == 0) {
            e->statusFlags = 0x89;
        }
    } else if (hazard != HAZARD_PIT) {
        e->timer = 1;
        e->statusFlags = 0;
    }
    return hazard;
}

// The frame of an enemy over a hazard (EnemyCheckHazard, not HAZARD_NONE).
void RunEnemyHazard(Entity *e, int hazard) {
    hazardHandlers[hazard](e);
}

// The contact handler of most enemies: keeps the type of what touched it and runs the handler for the condition it is in now.
// handlers: the table of the enemy, by CONDITION_*.
void GenericKnockback(Entity *e, const void *handlers) {
    int condition = CONDITION_NORMAL;

    e->unk_16 = e->contactedEntity->type;
    if (e->knockbackDuration != 0) {
        condition = CONDITION_KNOCKBACK;
    } else if (e->health == 0) {
        condition = CONDITION_DEAD;
    } else if (e->confusedTime != 0) {
        condition = CONDITION_CONFUSED;
    }
    ((const EntityFunc *)handlers)[condition](e);
}

// Handler CONDITION_VANISH: the enemy disappears in smoke.
void EnemyVanish(Entity *e) {
    KemuriSet(e);
    PutObjWork(e);
}

// TRUE when the life time of an enemy from an encounter is over. An enemy that cannot go now gets 64 more frames.
static BOOL isLifeTimeOver(Entity *e) {
    u16 time = SPAWNV(e)->lifeTime;

    if (time == 0) {
        return FALSE; // no limit
    }
    time--;
    if (time == 0) {
        if (e->unk_6b == 0 && e->statusFlags >= 0x80 && (e->collisionMask & 0x55) == 0x55) { // 0x55: can touch all four players
            return TRUE;
        }
        time = 0x40;
    }
    SPAWNV(e)->lifeTime = time;
    return FALSE;
}

// Condition of an object, CONDITION_NORMAL to CONDITION_CONFUSED. Used for em0f and the tama objects, which have no life time.
int GetObjNextFunction(Entity *e) {
    if (e->contactFlags & CONTACT_TOUCHED) {
        return CONDITION_CONTACT;
    }
    if (e->knockbackDuration != 0) {
        return CONDITION_KNOCKBACK;
    }
    if (e->health == 0) {
        return e->action != 0 || e->subAction != 0 ? CONDITION_DEAD : CONDITION_NORMAL; // not before it is set up
    }
    return e->confusedTime != 0 ? CONDITION_CONFUSED : CONDITION_NORMAL;
}

// Condition of an enemy, CONDITION_*. Also counts down its life time while the condition is normal.
u8 GetNextFunction(Entity *e) {
    int condition = GetObjNextFunction(e);

    if (condition == CONDITION_NORMAL && isLifeTimeOver(e)) {
        condition = CONDITION_VANISH;
    }
    return condition;
}

// The frame of most enemies: events, then the handler of the hazard below, or the one from handlers for the condition.
void EnemyFunctionHandler(Entity *e, const void *handlers) {
    int hazard;

    ApplyEnemyEventFlags(e);
    hazard = EnemyCheckHazard(e);
    if (hazard != HAZARD_NONE) {
        RunEnemyHazard(e, hazard);
    } else {
        ((const EntityFunc *)handlers)[GetNextFunction(e)](e);
    }
}

static const s8 confusedShakeX[] = {-1, 1, 1, -1}; // by confusedTime & 3

// Handler CONDITION_CONFUSED: stands still, falls down, and shakes in the last second.
void GenericConfused(Entity *e) {
    u8 time = --e->confusedTime;

    if (time < 60) {
        e->x.HALF.HI += confusedShakeX[time & 3];
    }
    UpdateGravity(e, 0x1800);
}

// Counts iframes to 0 from both sides. While it is above 0 the object flashes with palette 15. Used for enemies, tama objects and
// players.
void UpdateIframes(Entity *e) {
    s8 frames = e->iframes;
    BOOL flash = FALSE;

    if (frames > 0) {
        frames--;
        flash = frames != 0 && !(frameCounter.frame & 4);
    } else if (frames < 0) {
        frames++;
    }
    e->iframes = frames;
    e->spriteSettings.palette = flash ? 15 : e->spriteSettings.basePalette;
}

// Place inside the draw list, before y is compared: 0 to 3. Used by the assembly of the players.
void SetSortPriority(Entity *e, u32 priority) {
    e->drawFlags.sortPriority = priority;
}

// Weights for GetRandomPlayerIndex, by number of players
static const u8 playerWeights2[] = {0x80, 0x80};
static const u8 playerWeights3[] = {0x56, 0x55, 0x55};
static const u8 playerWeights4[] = {0x40, 0x40, 0x40, 0x40};

// A random number with the given probabilities: weights[i] of 256 for the result i. The weights have to add up to 256 or more.
// weights: address of a byte list.
u8 GetWeightedRandomIndex(u32 weights) {
    const u8 *weight = (const u8 *)weights;
    u32 value = Random() & 0xff;
    u32 sum = *weight;
    u8 index = 0;

    while (value >= sum) {
        sum += *++weight;
        index++;
    }
    return index;
}

// Number of a random player that takes part. Used by em2a, em2e and tama0f.
int GetRandomPlayerIndex(void) {
    const u8 *weights;

    switch (gameState.playerCount) {
        case 2:
            weights = playerWeights2;
            break;
        case 3:
            weights = playerWeights3;
            break;
        case 4:
            weights = playerWeights4;
            break;
        default:
            return 0;
    }
    return GetWeightedRandomIndex((u32)weights);
}
