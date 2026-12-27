#include "engine/functions.h"
#include "global.h"
#include "actor/object/moji.h"
#include "engine/language.h"

// Actor set50: spawns letters (moji) one after another; how many and which depends on the language. The letters are
// actors of the same kind with type not 0.

typedef struct Vars_Set50 {
    /* 00 */ u8 unk_00[0x7c];
    /* 7c */ u8 spawnTotal; // spawns before the actor removes itself, set from set50_spawnTotalTable
    /* 7d */ u8 spawnBase; // spawn index base, set from set50_spawnBaseTable
} Vars_Set50;

extern const EntityFunc set50_actionsType0[]; // indexed by e->action, used when e->type == 0
extern const EntityFunc set50_actionsType1[]; // indexed by e->action, used for other types
extern const u8 set50_spawnBaseTable[]; // indexed by languageIndex
extern const u16 set50_spawnTotalTable[]; // indexed by spawnBase

// Runs the handler of the current action; type 0 is the spawner, other types are letters.
void Set50(Entity *e) {
    if (e->type == 0) {
        set50_actionsType0[e->action](e);
    } else {
        set50_actionsType1[e->action](e);
    }
}

// Picks the letter set and count for the language and waits 60 frames.
void set50_init(Entity *e) {
    e->action = 1;
    e->timer = 0x3c;
    VARS(Vars_Set50, e)->spawnBase = set50_spawnBaseTable[languageIndex];
    VARS(Vars_Set50, e)->spawnTotal = set50_spawnTotalTable[VARS(Vars_Set50, e)->spawnBase];
}

// Every 16 frames spawns the next letter; removes itself after the last one.
void set50_move(Entity *e) {
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    e->timer = 0x10;
    GetSetWork(0x50, (u8)(VARS(Vars_Set50, e)->spawnBase + 1), e->subtimer);
    e->subtimer++;
    if (VARS(Vars_Set50, e)->spawnTotal > e->subtimer) {
        return;
    }
    PutObjWork(e);
}

// 0x02070140 (original name). Places the moji actor using the per-type position table.
void moji_init(Entity *e) {
    const u8 *posTable;

    e->action = 1;
    e->spriteSettings.draw = 2;
    posTable = moji_posTables[e->type - 1];
    e->x.HALF.HI = posTable[e->type2];
    e->y.HALF.HI = 0x28;
    e->z.HALF.HI = 0x28 - 0x68;
    InitAnimationForceUpdate(e, e->type2);
}

// Falls until the letter comes to rest.
void moji_fall(Entity *e) {
    if (GravityUpdate(e, 0x1600) == 0) {
        e->action = 2;
    }
}

// Empty: the last action of a letter, which just stays. (Provisional name.)
void set50_nop(Entity *e) {
}
