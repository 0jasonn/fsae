#ifndef ACTOR_ENEMY_EM28_H
#define ACTOR_ENEMY_EM28_H

#include "engine/player.h"

// Overlay for the enemy whose functions start at 0x0204112c (the actor is not identified).
typedef struct Vars_0204112c {
    /* 00 */ u8 unk_00[0x64];
    /* 64 */ Entity *target;      // player the enemy tracks
    /* 68 */ u8 unk_68[0x8];
    /* 70 */ u16 subPosX;         // affine scale (ObjAffineSet2), stepped by 0x18 per frame
    /* 72 */ u16 subPosY;         // affine scale (ObjAffineSet2), stepped by 0x10 per frame
    /* 74 */ u8 restTimer;        // rest time saved when a pause ends
    /* 75 */ u8 turnActive;       // 1 while a turn towards the target is running
    /* 76 */ u8 turnStartDir;     // direction when the turn started
    /* 77 */ u8 retargetDelay;    // frames until the target is checked again
    /* 78 */ u16 turnTimeout;     // 0x12c frames
    /* 7a */ u16 idleTimer;       // countdown for em28_attackwait
} Vars_0204112c;
#define V(e) VARS(Vars_0204112c, e)

// Overlay for the parts of the enemy at 0x02042424: two child entities.
typedef struct Vars_Parts {
    /* 00 */ u8 unk_00[0x78];
    /* 78 */ Entity *partA;
    /* 7c */ Entity *partB;
} Vars_Parts;
#define VP(e) VARS(Vars_Parts, e)

// Overlay for the timer state of the enemy at 0x02042798.
typedef struct Vars_Timer {
    /* 00 */ u8 unk_00[0x74];
    /* 74 */ u8 stateCounter;
    /* 75 */ u8 unk_75;
    /* 76 */ u16 delay;           // 0x12c frames
} Vars_Timer;
#define VT(e) VARS(Vars_Timer, e)

#include "engine/map_state.h"

typedef struct UnkStruct_021348cc {
    s32 claimed;
    s32 lastControlledPlayer;
} UnkStruct_021348cc;
extern UnkStruct_021348cc em28_claim;
extern const u8 em28_hitbox[];
extern const u16 em29_scrollLimitsOut[];
extern u16 scrollArgs[3];
Entity *plCheck(Entity *e);
void dushInit(Entity *e, Entity *target);
void swordMgr(Entity *e);

#endif
