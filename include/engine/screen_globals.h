#ifndef ENGINE_SCREEN_GLOBALS_H
#define ENGINE_SCREEN_GLOBALS_H
// Screen work blocks shared by the lobby, the file and mode select views and the subtask screens. They are declared as
// structs because subTask_lobby only matches when mwcc knows that a store to one cannot change another. Code that reads
// fields without a name yet goes through (u8 *)&.

#include "types.h"

struct LobbyState;
struct SubtaskStatusWork;
struct NNSG2dCellAnimation;

typedef struct LobbyRoot {
    u32 unk_00;
    struct LobbyState *lobby; // 0x04: the lobby block
} LobbyRoot;

typedef struct ScreenResourcePos {
    s32 x;
    s32 y;
} ScreenResourcePos;

// One of the four player panels of the status screen (data_0217d0ec, 0x18 bytes each).
typedef struct SubtaskStatusSlot {
    s32 x;            // 0x00: 20.12 fixed point
    s32 y;            // 0x04: 20.12 fixed point
    s32 unk_08;
    s32 spriteIndex;  // 0x0c: index into data_0217a41c, the colour of the player (flag bits of the status block)
    u32 frameCount;   // 0x10: counts frames, wraps its effect every 30
    u32 blinkStep;    // 0x14: advances every 30 frames; the pointer arrow shows on even steps
} SubtaskStatusSlot;

// Sprite resources of one player colour (data_0217a41c, 0x10 bytes each).
typedef struct SubtaskStatusSprite {
    u16 baseChar;     // 0x00: first character number of the colour
    u16 unk_02;
    u32 unk_04;
    s32 animStep;     // 0x08: step passed to ResPlayer_AdvanceAndRefresh
    struct NNSG2dCellAnimation *anim; // 0x0c: cell animation of the link marker
} SubtaskStatusSprite;

// Background layer block (BGInfo): palette, character and screen buffers, each with its resource chunk
typedef struct BGInfo {
    void *palBuf;    // 0x00: palette data (initBgWithLoadVram)
    void *palChunk;  // 0x04: ResChunkTTLP
    void *charBuf;   // 0x08: character data (initBgCharWithLoadVram)
    void *charChunk; // 0x0c: ResChunkRACH
    void *scrBuf;    // 0x10: screen data (initScrWithLoad)
    void *scrChunk;  // 0x14: ResChunkTTLP
} BGInfo;

// One background of the subtask screens
typedef struct ScreenBgSlot {
    BGInfo info;
    u32 unk_18[2];
} ScreenBgSlot;

// One transfer that subtask_vblank still has to do: size, VRAM offset and source
typedef struct ScreenTransfer {
    u32 size;
    u32 offset;
    void *src;
} ScreenTransfer;

// The one work block of the subtask screens: subTaskInit clears 0x3110 bytes from here. The original code has a single
// struct, so data_0217d23c (ScreenFlags, at 0x3000) and data_0217d348 (work, at 0x310c) are parts of it with their own
// symbols. The OAM manager is at 0x00, palette sources are at 0xb0 and 0xd0 (the screen
// chunks of the second and third background)
typedef struct ScreenResources {
    u8 unk_0000[0x1c];
    u8 objInfo[0x7c - 0x1c];      // 0x001c: OBJInfo (also data_0217a258)
    ScreenBgSlot bg[4];           // 0x007c: the backgrounds, one BGInfo each (also data_0217a2b8, 2d8, 2f8, 318)
    u8 unk_00fc[0x1e0 - 0xfc];
    SubtaskStatusSprite sprites[4]; // 0x01e0: sprite resources of the player colours (also data_0217a41c)
    u8 unk_0220[0x2e30 - 0x220];
    u8 cellDrawn[0x80]; // 0x2e30: one flag per status cell already written
    SubtaskStatusSlot slots[4];   // 0x2eb0: the player panels (also data_0217d0ec)
    u8 unk_2f10[0x2f28 - 0x2f10];
    s32 linkShown[5];             // 0x2f28: per player, the link state the lobby text was drawn for
    s32 slideX[4];                // 0x2f3c: per player, the pixels the panel still has to slide in from the right
    s32 gameStartScrollY;         // 0x2f4c: y offset of the game start screen, copied to panelPos[3].y (also data_0217d188)
    u8 unk_2f50[0x2f64 - 0x2f50];
    s32 gameStartChoice;          // 0x2f64: selected line of the game start screen, 0 or 1 (also data_0217d1a0)
    s32 unk_2f68;                 // 0x2f68: set to -1 by subTask_wall_paper_init
    s32 unk_2f6c;                 // 0x2f6c: cleared by subTask_lobby_init
    s32 unk_2f70;                 // 0x2f70: cleared by subTask_lobby_init
    u8 unk_2f74[0x2f7c - 0x2f74];
    ScreenTransfer bgScreen[4];   // 0x2f7c: screen data of the four backgrounds, size 0 = nothing to do
    u32 bgPaletteCount;           // 0x2fac: subTaskSendBgPlt
    ScreenTransfer bgPalette[4];  // 0x2fb0
    u32 objPaletteCount;          // 0x2fe0: subTaskSendObjPlt
    ScreenTransfer objPalette[4]; // 0x2fe4
    u32 bgCharCount[4];           // 0x3014: subTaskSendBgChar
    ScreenTransfer bgChar[4][3];  // 0x3024
    u32 objCharCount;             // 0x30b4: subTaskSendObjChar
    ScreenTransfer objChar[2];    // 0x30b8
    u8 unk_30d0[8];
    ScreenResourcePos panelPos[4]; // 0x30d8: background offsets; the lobby keeps object positions here
    s32 brightness;               // 0x30f8: master brightness of the sub screen
    s32 blendPlane1;              // 0x30fc: the four arguments of G2x_SetBlendAlpha_
    s32 blendPlane2;              // 0x3100
    s32 blendEv1;                 // 0x3104
    s32 blendEv2;                 // 0x3108
    struct SubtaskStatusWork *work; // 0x310c: work block of the current subtask screen (also data_0217d348)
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
