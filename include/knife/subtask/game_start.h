#ifndef KNIFE_SUBTASK_GAME_START_H
#define KNIFE_SUBTASK_GAME_START_H

// Game start subtask (subTask_game_start_*, 0x020c70ac to 0x020c75a4). Provisional names for the work block
// that data_02186fdc points at (its storage is data_02186fe0, 0x6c bytes).

#include "engine/data_0212c500.h"
#include "engine/display_state.h"
#include "knife/subtask/subtask_bg_offset.h"
#include "engine/entity.h"
#include "engine/functions.h"
#include "knife/subtask/subtask.h"
#include "knife/subtask/subtask_work.h"
#include "ui/widget/uiobject.h"

// Work block of the game start subtask. The first 0x24 bytes are an OBJInfo (freed by subTask_free_objinfo).
typedef struct GameStartWork {
    /* 00 */ OBJInfo info;
    /* 24 */ u8 unk_24[0x3c];
    /* 60 */ UIObject *cells; // cellCount objects
    /* 64 */ s8 cellCount;
    /* 65 */ s8 state; // 0 = running, 1 = manual selected, 2 = leaving to the opening
    /* 66 */ u16 idleTimer; // frames without input, compared with data_021271a8
    /* 68 */ u8 *buffer600; // 0x600 bytes, sent to VRAM by subTaskSendScr
} GameStartWork;

// Work block at data_02186fe0, reached through the pointer data_02186fdc.
extern GameStartWork data_02186fe0;
extern GameStartWork *data_02186fdc;

// Positions of the game start screen (pixels) and its idle time
extern const UIPos2 data_020df1c8; // cursor frame (object 3)
extern const UIPos2 data_020df1d0; // first line (object 0)
extern const UIPos2 data_020df1d8; // second line (object 1)
extern const UIPos2 data_020df1e0; // end of the slide that takes the two lines off the screen
extern const u32 data_021271a8;    // frames without input before the opening starts again

// Object at the pointer data_0217d348 (the OAM work block of the game over screen): the frame counter at +0x52c
// and a second counter at +0x530 are cleared on entry to the start subtask.

// BG offset resets (C++ signatures in original_names.tsv)

// Calls the start subtask makes into other units (C linkage: no signature in original_names.tsv)
extern "C" {
void Vram_SetBankGroupB(u32 a);
void *func_0208e148(u32 size);
}

// Calls made by the ending and error subtasks (original signatures in original_names.tsv)

// Function tables of the boot and terminate error screens (indexed by the byte at data_0212c500)
extern u8 data_0217a258[];
extern VoidFunc data_021271cc[];
extern u8 data_021271d4[]; // message screen block of the save data error screen (its first word is the screen buffer)
extern VoidFunc data_0212720c[];
extern u8 data_02127214[]; // the same block of the terminate information screen
extern u32 data_021870b0;   // blink counter of disp_A_button

extern "C" {
void Knife_Message_setPendingPtr(u32 a);
void func_021870e0(s32 a); // thumb function outside the ARM9 image (needs a linker symbol)
}

// Draws the A button prompt at (x, y) (C++ signature in original_names.tsv)
void disp_A_button(s32 x, s32 y);

// Save data error screen handler (C++ signature in original_names.tsv)
void savefile_error_move(void);

// Setup of the two error screens (C++ signatures in original_names.tsv)
void savefile_error_init(void);
void terminateInfo_init(void);

// Sets the control value of a BG and scrolls it to the origin
static inline void DispBg_set(DispBg *bg, u16 cnt) {
    bg->cnt = cnt;
    bg->scrollX = bg->scrollY = 0;
}

#endif
