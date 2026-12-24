#ifndef ENGINE_SCREEN_GLOBALS_H
#define ENGINE_SCREEN_GLOBALS_H
// Screen work blocks shared by the lobby, the file and mode select views and the subtask screens. They are declared as
// structs because subTask_lobby only matches when mwcc knows that a store to one cannot change another. Code that reads
// fields without a name yet goes through (u8 *)&.

#include "types.h"

struct LobbyState;

typedef struct LobbyRoot {
    u32 unk_00;
    struct LobbyState *lobby; // 0x04: the lobby block
} LobbyRoot;

typedef struct ScreenResourcePos {
    s32 x;
    s32 y;
} ScreenResourcePos;

// Also: palette sources at 0xb0 and 0xd0
typedef struct ScreenResources {
    u8 unk_0000[0x2e30];
    u8 cellDrawn[0x2f28 - 0x2e30]; // 0x2e30: one flag per status cell already written
    s32 linkShown[8];             // 0x2f28: per player, the link state the lobby text was drawn for
    u8 unk_2f48[0x30d8 - 0x2f48];
    ScreenResourcePos panelPos[3]; // 0x30d8: pixel positions of the first three lobby objects
} ScreenResources;

// Also: lobby flags at 0xd0 to 0xd2, the scroll offset at 0xf8 and the wireless block pointer at 0x10c
typedef struct ScreenFlags {
    u8 unk_00[0xe0];
    s32 xBase; // 0xe0: horizontal offset of the status screen
    s32 unk_e4; // 0xe4: set by subtask_resourceCtrlCallback
    u8 unk_e8[0xf0 - 0xe8];
    s32 unk_f0; // 0xf0: cleared by update_change_stage
    s32 unk_f4; // 0xf4: set to the lobby timer by update_change_stage
} ScreenFlags;

extern LobbyRoot data_02181860;
extern ScreenResources data_0217a23c;
extern ScreenFlags data_0217d23c;

#endif
