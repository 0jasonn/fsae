#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "engine/effect_state.h"
#include "engine/em12_type_masks.h"
#include "engine/frame_counter.h"
#include "engine/map_state.h"

// Actor set6a: spawns debris (enemies 0x31) and runs spawn scripts. With objId 0x72 it first waits for switch bits and
// ends after a set time.

typedef struct Vars_Set6a {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ u32 typeBits; // bits from ParseTypeBits(type), tested against em12_typeMasks[areaIndex]
    /* 64 */ u8 unk_64[0xe];
    /* 72 */ u16 counter72; // frames until the next step (reloaded with 0x2d0 / 0xf0)
    /* 74 */ const u16 *statePtr; // points at a u16 that set6a_move2 waits on (0xffff)
    /* 78 */ u16 t78; // countdown in set6a_move, preset to timer * 0x3c by set6a_init
    /* 7c */ Entity *next; // link used to keep the set on a stack of set entities
} Vars_Set6a;

typedef struct Vars_Mgr {
    /* 00 */ u8 unk_00[0x70];
    /* 70 */ u16 waitTimer; // frames to wait before the next command of the script
    /* 72 */ u8 unk_72[2];
    /* 74 */ const u16 *statePtr; // position in the script; points at the next command
    /* 78 */ u8 unk_78[2];
    /* 7a */ u16 counter7a; // counts the scripts started for objId != 0x72
} Vars_Mgr;

extern u32 flagBits[]; // one mask per type2
extern const u16 *mgr_scripts[]; // script entry points, one of which getMgrInfo picks
extern const u16 *mgr_spawnLists[]; // per-command entry lists, 4 u16 each, terminated by 0xffff

void getDebu(Entity *e);
void getMgrInfo(Entity *e);
void mgrMove(Entity *e);
u8 getRandomType(void);

void set6a_init(Entity *e);
void set6a_move(Entity *e);
void set6a_move2(Entity *e);
void set6a_noop(Entity *e);

static const EntityFunc set6a_actions[] = {set6a_init, set6a_move, set6a_move2, set6a_noop}; // indexed by e->action
// Spawn offsets, pairs of (x, y)
static const u16 mgr_debuPositions[] = {
    376, 408, 413, 408, 450, 408, 487, 408, 521, 408, 558, 408, 595, 408, 632, 408, 376, 600, 413, 600, 450, 600, 487,
    600, 521, 600, 558, 600, 595, 600, 632, 600, 368, 416, 368, 441, 368, 466, 368, 491, 368, 517, 368, 542, 368, 567,
    368, 592, 640, 416, 640, 441, 640, 466, 640, 491, 640, 517, 640, 542, 640, 567, 640, 592,
};
static const u8 mgr_randomTypes[] = {3, 2, 1, 1, 2, 2, 3, 3, 1, 1, 1, 1, 2, 2, 2, 3}; // random enemy types

// Runs the handler of the current action; paused while effectState.subPhase is not 0 (not for objId 0x72).
void Set6a(Entity *e) {
    if (effectState.subPhase != 0 && e->objId != 0x72) {
        return;
    }
    set6a_actions[e->action](e);
}

// Sets the first interval. objId 0x72 reads its bits and time limit; any other starts at set6a_noop and takes the
// camera.
void set6a_init(Entity *e) {
    if (e->objId == 0x72) {
        e->action = 1;
        e->x.HALF.HI = 0x1f8;
        e->y.HALF.HI = 0x1f8;
        VARS(Vars_Set6a, e)->counter72 = 0xf0;
        VARS(Vars_Set6a, e)->typeBits = ParseTypeBits(e->type);
        VARS(Vars_Set6a, e)->t78 = e->timer * 0x3c;
    } else {
        e->action = 3;
        e->x.HALF.HI = 0x1f8;
        e->y.HALF.HI = 0x1f8;
        VARS(Vars_Set6a, e)->counter72 = 0xf0;
        mapState.target = e;
    }
}

// Spawns debris every 16 frames; after the interval picks a script and goes to set6a_move2. objId 0x72 waits for its
// bits first, holds the camera, and at the time limit sets the bit of type2 and ends.
void set6a_move(Entity *e) {
    u32 bits;

    if (e->objId == 0x72) {
        bits = VARS(Vars_Set6a, e)->typeBits;
        if (bits != (bits & em12_typeMasks[e->areaIndex])) {
            return;
        }
        if (VARS(Vars_Set6a, e)->t78 == 0) {
            SoundReq(0x10);
            mapState.target = VARS(Vars_Set6a, e)->next;
            em12_typeMasks[e->areaIndex] |= flagBits[e->type2];
            PutObjWork(e);
            return;
        }
        if (VARS(Vars_Set6a, e)->t78 == (u16)(e->timer * 0x3c)) {
            VARS(Vars_Set6a, e)->next = mapState.target;
            mapState.target = e;
            SoundReq(0x800d01a7);
        }
        VARS(Vars_Set6a, e)->t78--;
        if ((frameCounter.frame & 0xf) == 0) {
            getDebu(e);
        }
        VARS(Vars_Set6a, e)->counter72--;
        if (VARS(Vars_Set6a, e)->counter72 != 0) {
            return;
        }
        VARS(Vars_Set6a, e)->counter72 = 0x2d0;
        e->action = 2;
        getMgrInfo(e);
    } else {
        if ((frameCounter.frame & 0xf) == 0) {
            getDebu(e);
        }
        VARS(Vars_Set6a, e)->counter72--;
        if (VARS(Vars_Set6a, e)->counter72 != 0) {
            return;
        }
        VARS(Vars_Set6a, e)->counter72 = 0x2d0;
        e->action = 2;
        getMgrInfo(e);
    }
}

// Runs the script. Once it has ended, goes back to set6a_move after the interval, else picks another script.
void set6a_move2(Entity *e) {
    if (e->objId == 0x72) {
        if (VARS(Vars_Set6a, e)->t78 != 0) {
            VARS(Vars_Set6a, e)->t78--;
        }
        mgrMove(e);
        if (VARS(Vars_Set6a, e)->counter72 != 0) {
            VARS(Vars_Set6a, e)->counter72--;
        }
        if (*VARS(Vars_Set6a, e)->statePtr != 0xffff) {
            return;
        }
        if (VARS(Vars_Set6a, e)->counter72 == 0) {
            e->action = 1;
            VARS(Vars_Set6a, e)->counter72 = 0xf0;
            return;
        }
        getMgrInfo(e);
    } else {
        mgrMove(e);
        if (VARS(Vars_Set6a, e)->counter72 != 0) {
            VARS(Vars_Set6a, e)->counter72--;
        }
        if (*VARS(Vars_Set6a, e)->statePtr != 0xffff) {
            return;
        }
        if (VARS(Vars_Set6a, e)->counter72 == 0) {
            e->action = 1;
            VARS(Vars_Set6a, e)->counter72 = 0xf0;
            return;
        }
        getMgrInfo(e);
    }
}

// Empty: the actor waits here. (Provisional name.)
void set6a_noop(Entity *e) {
}

// Creates one enemy 0x31 of a random type at a random point of mgr_debuPositions.
void getDebu(Entity *e) {
    Entity *enemy;
    u8 index;

    enemy = GetEnemyWork(0x31);
    if (enemy == NULL) {
        return;
    }
    enemy->type = getRandomType();
    index = Random() & 0x3e;
    enemy->x.HALF.HI = mgr_debuPositions[index];
    enemy->y.HALF.HI = mgr_debuPositions[index + 1];
    enemy->direction = 0xff;
    enemy->layer = 0x4000;
}

// Picks a spawn script and runs its first command: one of seven at random; for objId other than 0x72, every fourth time
// script 7.
void getMgrInfo(Entity *e) {
    u32 index;

    if (e->objId == 0x72) {
        index = Random() % 7;
    } else {
        VARS(Vars_Mgr, e)->counter7a++;
        if (VARS(Vars_Mgr, e)->counter7a >= 4) {
            VARS(Vars_Mgr, e)->counter7a = 0;
            index = 7;
        } else {
            index = Random() % 7;
        }
    }
    VARS(Vars_Mgr, e)->statePtr = mgr_scripts[index];
    mgrMove(e);
}

// Runs one command of the spawn script after waitTimer: bit 15 means wait that many frames, else the number of a list
// of enemies to create; 0xffff ends the script.
void mgrMove(Entity *e) {
    const u16 *cmd;
    const u16 *list;
    Entity *enemy;

    if (VARS(Vars_Mgr, e)->waitTimer != 0) {
        VARS(Vars_Mgr, e)->waitTimer--;
        return;
    }
    cmd = VARS(Vars_Mgr, e)->statePtr;
    if (cmd[0] == 0xffff) {
        return;
    }
    if (cmd[0] & 0x8000) {
        VARS(Vars_Mgr, e)->waitTimer = cmd[0] & 0x7fff;
    } else {
        list = mgr_spawnLists[cmd[0]];
        if (list[0] != 0xffff) {
            do {
                enemy = GetEnemyWork(0x31);
                if (enemy != NULL) {
                    enemy->type = list[0] >> 8;
                    enemy->direction = list[0];
                    enemy->type2 = list[1];
                    enemy->x.HALF.HI = list[2];
                    enemy->y.HALF.HI = list[3];
                    if (enemy->type >= 4) {
                        enemy->type = getRandomType();
                    }
                }
                list += 4;
            } while (list[0] != 0xffff);
        }
    }
    VARS(Vars_Mgr, e)->statePtr = cmd + 1;
}

// Returns a random enemy type from the 16 entries of mgr_randomTypes.
u8 getRandomType(void) {
    return mgr_randomTypes[Random() & 0xf];
}
