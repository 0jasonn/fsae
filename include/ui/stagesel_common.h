#ifndef UI_STAGESEL_COMMON_H
#define UI_STAGESEL_COMMON_H

// Declarations shared by the implementer C files (src/wip/C/*.cpp) that are not in engine/functions.h yet.

#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "types.h"
#include "ui/stagesel.h"
#include "engine/misc.h"
#include "engine/multisio_save.h"
#include "game/fs_api.h"
#include "game/player_flags.h"

extern "C" s32 WXC_GetStateCode(void);
extern "C" {
s32 Knife_Message_selectionDialog_getResult(void *a);
void func_0208b644(Entity *e);
int func_02085294(void);
void SoundInit(void);
}
int ZeldaFadeFlagGet(void); // 0x0205b6f0, C++ symbol _Z16ZeldaFadeFlagGetv
void ssel_char_scr(u8 index);

// Stage select object table (data_02171d58). Fields used so far are named.
typedef struct SselObjTable {
    /* 00 */ u8 unk_00;
    /* 01 */ u8 tutorialActive; // nonzero while the tutorial save dialog runs
    /* 02 */ u8 tutorialTimer; // frames left before the tutorial save dialog closes
    /* 03 */ u8 unk_03[5];
    /* 08 */ Entity *unk_08;
    /* 0c */ Entity *unk_0c;
    /* 10 */ s32 unk_10;
    /* 14 */ Entity *pleaseWait;
    /* 18 */ u32 unk_18;
    /* 1c */ Entity *unk_1c;
    /* 20 */ u32 loadFlags; // bit 0: the character graphics pointers are set up
} SselObjTable;
extern SselObjTable data_02171d58;

// Per-player flags, 8 bytes each, starting right after GameState (enemyTypeFlags)
typedef PlayerFlags SselPlayerFlags;

extern u8 data_02171d7c[];
// Scroll table entries (data_020dc67c): two u16 per step, copied to the stack by stagesel_scroll
typedef struct SselScrollPair {
    u16 first;
    u16 second;
} SselScrollPair;
extern const SselScrollPair data_020dc67c[5];

extern u8 data_0212c4d0;
extern u8 data_0212c4b8;
extern const u8 data_020dc704[];
extern const EntityFunc data_020dca78[];
extern const EntityFunc data_020dca60[];
extern const u8 data_020dca68[];
extern const u8 data_020dca70[];
extern const u8 data_020dcad9[];
extern const u8 data_020dcad0[];
extern const u16 data_020dcac8[];
extern const u8 data_020dcb08[];
extern const u8 data_020dcb00[];
extern const u8 data_020dcab4[];
extern const EntityFunc data_020dcaec[];
void func_0208b628(Entity *e);
void SKemuriSet(Entity *e);
extern u8 data_0212ceb4[];
extern u8 data_0212cebf[];
extern const u8 data_020dc707[];
void tama00_hajikiInit(Entity *e);
void tama04_hajikiInit(Entity *e);
extern "C" void kabutowari(Entity *e); // 0x0207b400, src/actor/object/kabuto_2.cpp (plain symbol)
u8 GetRandomTakara(u8 **list, u8 type);
void set_takara2(u8 kind, u16 value, Entity *e);
extern const EntityFunc data_020dc71c[]; // sword action table, indexed by e->action
extern u8 data_0212c4e4;
#include "engine/palette_buff.h"
#include "engine/effect_state.h"
#include "engine/com_work.h"
#include "knife/comm/comm.h"
// Frame counts of the stage select messages (11 words, copied to the stack by stagesel_message)
typedef struct SselMessageTimes {
    u32 frames[11];
} SselMessageTimes;
extern const SselMessageTimes data_020dc690;
// Frame counts of the training messages (4 words, copied to the stack by stagesel_syuren)
typedef struct SselSyurenTimes {
    u32 frames[4];
} SselSyurenTimes;
extern const SselSyurenTimes data_020dc66c;
extern u8 data_02116720[]; // stage select message parameter block
extern u8 data_02148fa0[];
extern u8 data_02140fa0[];
extern u8 data_02150fa0[];
extern const u32 data_021167c4[]; // pairs of (source, size) for the character graphics

#include "game/takara.h" // TakaraEntry
typedef void (*TakaraHandler)(TakaraEntry *entry, Entity *e, u16 id);
extern TakaraEntry data_02134c30[32];
extern const TakaraHandler data_02116800[];
extern const u32 flagBits[];
extern u32 data_0213491c;
extern u8 *data_02117a68[];
extern u8 *data_02117a48[];
extern u8 *data_02117a28[];
extern u32 data_0212c54c;
extern s32 data_0212c7d4[];
extern u8 data_02117b20[];
extern u8 data_02117a0c[];

extern const VoidFunc data_02116728[]; // stage select handlers, indexed by the scene state
extern u8 *data_02171e1c;              // loaded cell block of the stage select screen

typedef struct SselColorTable {
    u8 c[4];
} SselColorTable;

extern const SselColorTable data_020dc668;

#endif
