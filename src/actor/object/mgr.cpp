#include "engine/functions.h"
#include "global.h"
#include "actor/object/object_handlers.h"

// Enemy spawn scripts of the manager objects (module mgr). All spawn enemy 0x31.

typedef struct Vars_Mgr {
    /* 00 */ u8 unk_00[0x70];
    /* 70 */ u16 waitTimer; // frames to wait before the next command of the script
    /* 72 */ u8 unk_72[2];
    /* 74 */ const u16 *statePtr; // position in the script; points at the next command
    /* 78 */ u8 unk_78[2];
    /* 7a */ u16 counter7a; // counts the scripts started for objId != 0x72
} Vars_Mgr;

extern const u16 mgr_debuPositions[]; // spawn offsets, pairs of (x, y)
extern const u8 mgr_randomTypes[]; // random type table, 16 entries
extern const u16 *mgr_scripts[]; // script entry points, indexed by the function's index
extern const u16 *mgr_spawnLists[]; // per-command entry lists, 4 u16 each, terminated by 0xffff

void mgrMove(Entity *e);
u8 getRandomType(void);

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
