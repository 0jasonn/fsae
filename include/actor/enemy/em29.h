#ifndef ACTOR_ENEMY_EM29_H
#define ACTOR_ENEMY_EM29_H

#include "engine/player.h"

// Overlay for the enemy whose functions start at 0x020417e8 (same family as the 0x0204112c file).
typedef struct Vars_020417e8 {
    /* 00 */ u8 unk_00[0x64];
    /* 64 */ Entity *target;
    /* 68 */ u8 unk_68[6];
    /* 6e */ u16 cycleTimer;       // counts down from 0x1e
    /* 70 */ u16 subPosX;          // affine scale (ObjAffineSet2), changed step by step
    /* 72 */ u16 subPosY;          // affine scale (ObjAffineSet2), changed step by step
    /* 74 */ u8 bossDropCount[2];
    /* 76 */ u16 phaseTimer;       // counts down from 0x12c in the parts sequence
    /* 78 */ u8 orbitOffsets[8];   // packed offsets: low nibble x, high nibble y, 0x88 = no offset
} Vars_020417e8;
#define W(e) VARS(Vars_020417e8, e)

// Overlay for an entity that owns two parts at 0x78 and 0x7c.
typedef struct Vars_Parts {
    /* 00 */ u8 unk_00[0x78];
    /* 78 */ Entity *partA;
    /* 7c */ Entity *partB;
} Vars_Parts;
#define VPARTS(e) VARS(Vars_Parts, e)

// Overlay for an entity that runs a phase sequence with a hold timer and a turn counter.
typedef struct Vars_Hold {
    /* 00 */ u8 unk_00[0x74];
    /* 74 */ u8 phase;
    /* 75 */ s8 turnStep;
    /* 76 */ u8 turnCount;
    /* 77 */ u8 unk_77;
    /* 78 */ u16 holdTimer;
    /* 7a */ u16 holdReload;
} Vars_Hold;
#define VH(e) VARS(Vars_Hold, e)

// Overlay for an entity that reads a command script from 0x70.
typedef struct Vars_Script {
    /* 00 */ u8 unk_00[0x70];
    /* 70 */ const u16 *script;
} Vars_Script;
#define VS(e) VARS(Vars_Script, e)

// Fields of a parent entity that its followers read.
typedef struct Vars_Parent {
    /* 00 */ u8 unk_00[0x7d];
    /* 7d */ u8 state;             // 1 while the parent is in its moving state
    /* 7e */ u8 unk_7e;
    /* 7f */ u8 triggerFlags;      // bit 0: raised by the parent, cleared by the follower
} Vars_Parent;

// The sprite settings word as this file uses bits 8-9: a separate 2-bit field.
typedef struct SpriteSettingsView {
    u32 low : 8;
    u32 b8 : 2;
    u32 high : 22;
} SpriteSettingsView;
#define SPRITE_VIEW(e) ((SpriteSettingsView *)&(e)->spriteSettings)

// Bit 2 of the sprite settings word on its own.
typedef struct SpriteBit2View {
    u32 low : 2;
    u32 bit2 : 1;
    u32 high : 29;
} SpriteBit2View;
#define SPRITE_BIT2(e) ((SpriteBit2View *)&(e)->spriteSettings)

#include "engine/map_state.h"

#include "engine/obj_list.h"   // object list heads (objListHeads)

#include "engine/frame_counter.h"
extern u16 scrollArgs[3];        // scroll arguments for ObjAffineSet2

extern const u8 em30_type1Hitbox[];
extern const u8 em30_type2Hitbox[];
extern const u8 em30_type3Hitbox[];
extern const u8 em30_randRangeByPlayers[];
extern const u32 flagBits[];
extern const u8 em30_spriteTable[];
extern const u8 em31_typeFx[];
extern const u8 em31_randomFx[];
extern const EntityFunc em31_stateTable[];
extern const EntityFunc em31_handlerTable[];
extern const u16 em31_speeds[];
extern const u16 *encntScripts[];
extern u8 encntSharedState[];
extern const u8 encntRecordChoices[];
extern const void *em31_hitbox[];


#endif
