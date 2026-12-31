#ifndef ACTOR_ENEMY_EM09_H
#define ACTOR_ENEMY_EM09_H

#include "engine/entity.h"
#include "engine/player.h"
#include "game/cockpitdata.h"

// Boss actor fields (overlay used by em09.cpp and em10.cpp).
typedef struct Vars_BossDying {
    /* 00 */ u8 unk_00[0x70];
    /* 70 */ u8 dying; // nonzero once the boss has started its death sequence
    /* 71 */ u8 unk_71[5];
    /* 76 */ u16 dyingTimer; // frames until explodeSet
} Vars_BossDying;
#define VBD(e) VARS(Vars_BossDying, e)

typedef struct Vars_BossLaunch {
    /* 00 */ u8 unk_00[0x74];
    /* 74 */ u16 launchTimer;
} Vars_BossLaunch;
#define VBL(e) VARS(Vars_BossLaunch, e)

typedef struct Vars_BossTarget {
    /* 00 */ u8 unk_00[0x78];
    /* 78 */ u8 savedChildFxOffsetY; // child's groundFxOffsetY, saved when it latches on
    /* 79 */ u8 unk_79[3];
    /* 7c */ u8 latchTimer; // set to 0x2d when the actor latches onto a player
    /* 7d */ u8 savedPalette; // spriteSettings.palette saved by em09_init
    /* 7e */ u16 savedAttr; // tileLo (low byte) and spriteSettings.tileHi (high byte)
} Vars_BossTarget;
#define VBT(e) VARS(Vars_BossTarget, e)

extern GameState gameState;


#include "engine/map_state.h"

typedef struct Vars_BossCell {
    /* 00 */ u8 unk_00[0x7a];
    /* 7a */ u8 savedCell; // grid cell value saved when the boss claims its cell
} Vars_BossCell;
#define VBCELL(e) VARS(Vars_BossCell, e)

typedef struct Vars_BossPtr {
    /* 00 */ u8 unk_00[0x64];
    /* 64 */ Entity *target; // player the boss aims at
} Vars_BossPtr;
#define VBP(e) VARS(Vars_BossPtr, e)

typedef struct Vars_BossHalf {
    /* 00 */ u8 unk_00[0x7c];
    /* 7c */ u16 moveTimer; // counts down in em10_move until the actor switches state
} Vars_BossHalf;
#define VBH(e) VARS(Vars_BossHalf, e)

typedef struct Vars_ParentWord {
    /* 00 */ u8 unk_00[4];
    /* 04 */ s32 childAlive; // 0 means the linked child is removed
} Vars_ParentWord;
#define VPW(e) VARS(Vars_ParentWord, e)



#endif
