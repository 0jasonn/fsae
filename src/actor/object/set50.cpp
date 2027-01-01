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

void set50_init(Entity *e);
void set50_move(Entity *e);
void moji_fall(Entity *e);
void set50_nop(Entity *e);

static const EntityFunc set50_actionsType0[] = {set50_init, set50_move}; // indexed by e->action, used when e->type == 0
static const u16 set50_spawnTotalTable[] = {8, 5, 12}; // indexed by spawnBase
static const u8 moji_xPositions1[] = {0x3a, 0x58, 0x78, 0x98, 0xba};
static const u8 set50_spawnBaseTable[] = {0, 0, 0, 1, 0, 2, 0}; // indexed by languageIndex
static const u8 moji_xPositions0[] = {0x1a, 0x33, 0x50, 0x68, 0x8d, 0xa5, 0xbd, 0xd4};
// Indexed by e->action, used for other types
static const EntityFunc set50_actionsType1[] = {moji_init, moji_fall, set50_nop};
static const u8 moji_xPositions2[] = {0x10, 0x1d, 0x2c, 0x45, 0x58, 0x70, 0x82, 0x98, 0xac, 0xba, 0xc8, 0xdc};
// x positions of the letters of every message, indexed by e->type - 1 and e->type2
static const u8 *const moji_posTables[] = {moji_xPositions0, moji_xPositions1, moji_xPositions2};

// Animations: frame index, duration, flip and frame bits of every step.
static const u8 set50_anim0[] = {0, 255, 0, 0x80};
static const u8 set50_anim1[] = {1, 255, 0, 0x80};
static const u8 set50_anim2[] = {2, 255, 0, 0x80};
static const u8 set50_anim3[] = {3, 255, 0, 0x80};
static const u8 set50_anim4[] = {4, 255, 0, 0x80};
static const u8 set50_anim5[] = {5, 255, 0, 0x80};
static const u8 set50_anim6[] = {6, 255, 0, 0x80};
static const u8 set50_anim7[] = {0, 255, 0, 0x80};
static const u8 set50_anim8[] = {1, 255, 0, 0x80};
static const u8 set50_anim9[] = {2, 255, 0, 0x80};
static const u8 set50_anim10[] = {3, 255, 0, 0x80};
static const u8 set50_anim11[] = {4, 255, 0, 0x80};
static const u8 set50_anim12[] = {0, 255, 0, 0x80};
static const u8 set50_anim13[] = {1, 255, 0, 0x80};
static const u8 set50_anim14[] = {2, 255, 0, 0x80};
static const u8 set50_anim15[] = {3, 255, 0, 0x80};
static const u8 set50_anim16[] = {4, 255, 0, 0x80};
static const u8 set50_anim17[] = {5, 255, 0, 0x80};
static const u8 set50_anim18[] = {6, 255, 0, 0x80};
static const u8 set50_anim19[] = {7, 255, 0, 0x80};
static const u8 set50_anim20[] = {8, 255, 0, 0x80};
extern const u8 *const set50_anims2[] = {
    set50_anim12, set50_anim13, set50_anim14, set50_anim15, set50_anim16, set50_anim17, set50_anim18, set50_anim19,
    set50_anim20, set50_anim13, set50_anim15, set50_anim18,
};

extern const u8 *const set50_anims0[] = {set50_anim7, set50_anim8, set50_anim9, set50_anim10, set50_anim11};

extern const u8 *const set50_anims1[] = {
    set50_anim0, set50_anim1, set50_anim2, set50_anim3, set50_anim4, set50_anim5, set50_anim3, set50_anim6,
};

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

// Places a letter at the x position of its message and index.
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
