#ifndef GAME_SCENE_H
#define GAME_SCENE_H

#include "engine/misc.h"
#include "game/pause_req.h"
#include "game/area_origin.h"
#include "knife/message/selectiondialog.h"
#include "knife/comm/msgscrn.h"

// Pairs of u16 (x and y bounds) indexed by player or effect number
extern const u16 opdemoPlayerTargets[][2];
extern const u16 fairyMoveTable[][2];

extern u32 opTitleState;
extern const VoidFunc opTitleTable[];

extern const u8 spawnList_053428_high[];
extern const u8 spawnList_053428_set[];
extern const u8 spawnList_053428_mid[];
extern const u8 spawnList_053484_high[];
extern const u8 spawnList_053484_set[];
extern const u8 spawnList_053484_mid[];
extern const u8 spawnList_0534e0_set[];
extern const u8 spawnList_0534e0_mid[];
extern const u8 spawnList_0534e0_high[];
extern const u8 spawnList_kazan2a1_set[];
extern const u8 spawnList_kazan2a1_clear[];
extern const u16 data_02109484[];
extern const u16 data_0210948c[];
extern const u16 data_02109494[];
extern const u16 data_0210949c[];
extern const u16 data_021094a4[];
extern const u16 data_021094ac[];
extern const u16 data_021094b4[];
extern const u16 data_021094bc[];
extern const u16 data_021094c4[];
extern const u16 data_021094cc[];
extern const u16 data_021094d4[];
extern const u16 data_021094dc[];
void OpeningTaskFinalzie(void);
void ObjMoveInit(void);

extern u8 titleSetTable[];
#include "engine/cockpit_state.h"
#include "engine/vblank_request.h"
#include "engine/com_work.h"
#include "engine/palette_buff.h"
#include "game/keyread.h"
extern u8 titleDialogBuffer[];
// Data of the title screen: the display mode it saves and the message screen of its dialog
typedef struct TitleDialogBlock {
    u32 savedDispMode;    // 0x00: object mapping bits of DISPCNT
    u8 unk_04[0xb0];
    KnifeMsgScrn msgScrn; // 0xb4: titleDialogData
} TitleDialogBlock;
extern TitleDialogBlock titleDialogBlock;
extern const u8 titleDialogData[];

extern const u8 spawnList_0537bc_set[];
extern const u8 spawnList_0537bc_clear[];
extern const u8 spawnList_0537f8_set[];
extern const u8 spawnList_0537f8_clear[];
extern const u8 spawnList_053834_set[];
extern const u8 spawnList_053834_clear[];
extern const u8 spawnList_053870_set[];
extern const u8 spawnList_053870_clear[];
extern const u8 spawnList_0538ac_set[];
extern const u8 spawnList_0538ac_clear[];
extern const u8 spawnList_0538e8_set[];
extern const u8 spawnList_0538e8_clear[];
extern const VoidFunc pauseHandlerTable[];
extern u8 pauseDialogBuffer[];
extern const u8 pauseDialogRect[];

// The menu entry of each dialog choice, per mode (the ROM copies the two initialisers from rodata)
typedef struct PauseOptionList4 { u8 ids[4]; } PauseOptionList4;
typedef struct PauseOptionList3 { u8 ids[3]; } PauseOptionList3;
extern const PauseOptionList4 pauseOptionsSingle; // single player
extern const PauseOptionList3 pauseOptionsWireless; // wireless

#endif
