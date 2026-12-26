#ifndef KNIFE_SUBTASK_GAME_START_H
#define KNIFE_SUBTASK_GAME_START_H

// Game start subtask (subTask_game_start_*, 0x020c70ac to 0x020c75a4). Provisional names for the work block
// that gameStartWorkPtr points at (its storage is gameStartWork, 0x6c bytes).

#include "engine/task_state.h"
#include "engine/display_state.h"
#include "knife/subtask/subtask_bg_offset.h"
#include "engine/entity.h"
#include "engine/functions.h"
#include "knife/subtask/subtask.h"
#include "knife/subtask/subtask_work.h"
#include "ui/widget/uiobject.h"
#include "engine/gz_memory.h"
#include "sdk/gx/vram_bank_bits_api.h"

// Work block of the game start subtask. The first 0x24 bytes are an OBJInfo (freed by subTask_free_objinfo).
typedef struct GameStartWork {
    /* 00 */ OBJInfo info;
    /* 24 */ u8 unk_24[0x3c];
    /* 60 */ UIObject *cells; // cellCount objects
    /* 64 */ s8 cellCount;
    /* 65 */ s8 state; // 0 = running, 1 = manual selected, 2 = leaving to the opening
    /* 66 */ u16 idleTimer; // frames without input, compared with gameStartIdleLimit
    /* 68 */ u8 *buffer600; // 0x600 bytes, sent to VRAM by subTaskSendScr
} GameStartWork;

// Work block at gameStartWork, reached through the pointer gameStartWorkPtr.
extern GameStartWork gameStartWork;
extern GameStartWork *gameStartWorkPtr;

// Positions of the game start screen (pixels) and its idle time
extern const UIPos2 gameStartCursorPos; // cursor frame (object 3)
extern const UIPos2 gameStartLine1Pos; // first line (object 0)
extern const UIPos2 gameStartLine2Pos; // second line (object 1)
extern const UIPos2 gameStartSlideEndPos; // end of the slide that takes the two lines off the screen
extern const u32 gameStartIdleLimit;    // frames without input before the opening starts again

// Object at the pointer subTaskWork (the OAM work block of the game over screen): the frame counter at +0x52c
// and a second counter at +0x530 are cleared on entry to the start subtask.

// BG offset resets (C++ signatures in original_names.tsv)

// Calls the start subtask makes into other units (C linkage: no signature in original_names.tsv)
extern "C" {
}

// Calls made by the ending and error subtasks (original signatures in original_names.tsv)

// Function tables of the boot and terminate error screens (indexed by the byte at taskStep)
extern VoidFunc bootErrorInfoFuncs[];
extern u8 saveErrorMsgScreen[]; // message screen block of the save data error screen (its first word is the screen buffer)
extern VoidFunc terminateInfoFuncs[];
extern u8 terminateMsgScreen[]; // the same block of the terminate information screen
extern u32 aButtonBlinkCount;   // blink counter of disp_A_button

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
