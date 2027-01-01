#ifndef UI_STAGESEL_COMMON_H
#define UI_STAGESEL_COMMON_H

// Declarations the stage select files share.

#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "types.h"
#include "ui/stagesel.h"
#include "engine/misc.h"
#include "engine/multisio_save.h"
#include "game/fs_api.h"
#include "engine/task_state.h"
#include "game/marker.h"
#include "engine/bg_map_screen.h"
#include "game/cockpitdata.h"

extern "C" s32 WXC_GetStateCode(void);
extern "C" {
s32 Knife_Message_selectionDialog_getResult(void *a);
void tamaMove2(Entity *e);
int GetObjNextFunction(void);
void SoundInit(void);
}
int ZeldaFadeFlagGet(void); // 0x0205b6f0, C++ symbol _Z16ZeldaFadeFlagGetv
void ssel_char_scr(u8 index);

void tamaMove2Reflect(Entity *e);
void SKemuriSet(Entity *e);
extern u8 data_0212ceb4[];
void tama00_hajikiInit(Entity *e);
void tama04_hajikiInit(Entity *e);
extern "C" void kabutowari(Entity *e); // 0x0207b400, src/actor/object/sword.cpp (plain symbol)
u8 GetRandomTakara(u8 **list, u8 type);
void set_takara2(u8 kind, u16 value, Entity *e);
#include "engine/palette_buff.h"
#include "engine/effect_state.h"
#include "engine/com_work.h"
#include "knife/comm/comm.h"
#include "game/takara.h" // TakaraEntry
#include "game/common_tables.h"
extern u32 takara_openedBits;

extern u8 *sselCellBlock;              // loaded cell block of the stage select screen

#endif
