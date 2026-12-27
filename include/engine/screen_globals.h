#ifndef ENGINE_SCREEN_GLOBALS_H
#define ENGINE_SCREEN_GLOBALS_H
// Screen work blocks shared by the lobby, the file and mode select views and the subtask screens. They are declared as
// structs because subTask_lobby only matches when mwcc knows that a store to one cannot change another. Code that reads
// fields without a name yet goes through (u8 *)&.

#include "types.h"
#include "engine/nns_g2d.h"

struct LobbyState;
struct SubtaskStatusWork;
struct NNSG2dCellAnimation;

typedef struct ScreenResourcePos {
    s32 x;
    s32 y;
} ScreenResourcePos;

// One of the four player panels of the status screen (0x18 bytes each).
typedef struct SubtaskStatusSlot {
    s32 x;            // 0x00: 20.12 fixed point
    s32 y;            // 0x04: 20.12 fixed point
    s32 unk_08;
    s32 spriteIndex;  // 0x0c: index into sprites, the colour of the player (flag bits of the status block)
    u32 frameCount;   // 0x10: counts frames, wraps its effect every 30
    u32 blinkStep;    // 0x14: advances every 30 frames; the pointer arrow shows on even steps
} SubtaskStatusSlot;

// Sprite resources of one player colour (0x10 bytes each).
typedef struct SubtaskStatusSprite {
    u16 baseChar;     // 0x00: first character number of the colour
    u16 unk_02;
    u32 cellAnimIndex;
    s32 animStep;     // 0x08: step passed to NNS_G2dTickCellAnimation
    struct NNSG2dCellAnimation *anim; // 0x0c: cell animation of the link marker
} SubtaskStatusSprite;

// Background layer block (BGInfo): palette, character and screen buffers, each with its resource chunk
typedef struct BGInfo {
    void *palBuf;                   // 0x00: palette file (initBgWithLoadVram)
    NNSG2dPaletteData *palChunk;    // 0x04
    void *charBuf;                  // 0x08: character file (initBgCharWithLoadVram)
    NNSG2dCharacterData *charChunk; // 0x0c
    void *scrBuf;                   // 0x10: screen file (initScrWithLoad)
    NNSG2dScreenData *scrChunk;     // 0x14
} BGInfo;

// Object resources of a screen (OBJInfo): the files with their data blocks, and where they lie in VRAM
typedef struct OBJInfo {
    void *palBuf;                       // 0x00: palette file (initObjWithLoadVram, subTask_init_obj)
    NNSG2dPaletteData *palChunk;        // 0x04
    void *charBuf;                      // 0x08: character file
    NNSG2dCharacterData *charChunk;     // 0x0c
    void *langCharBuf;                  // 0x10: character file of the language (subTask_init_obj_lang)
    NNSG2dCharacterData *langCharChunk; // 0x14
    void *cellBuf;                      // 0x18: cell file (initCellAnimation)
    NNSG2dCellDataBank *cellBank;                // 0x1c: cell bank, passed to NNS_G2dInitCellAnimation
    void *animBuf;                      // 0x20: animation file
    KnbaBankHeader *animBank;                // 0x24: animation bank, the sequences are looked up in it
    NNSG2dImageProxy image;             // 0x28
    NNSG2dImagePaletteProxy imagePalette; // 0x4c
} OBJInfo;

// One background of the subtask screens
typedef struct ScreenBgSlot {
    BGInfo info;
    void *langCharBuf;                  // 0x18: character file of the language (subTask_init_bg2_lang)
    NNSG2dCharacterData *langCharChunk; // 0x1c
} ScreenBgSlot;

// One transfer that subtask_vblank still has to do: size, VRAM offset and source
typedef struct ScreenTransfer {
    u32 size;
    u32 offset;
    void *src;
} ScreenTransfer;

// The one work block of the subtask screens: subTaskInit clears 0x3110 bytes from here. The original code has a single
// struct, so screenFlags (ScreenFlags, at 0x3000) and subTaskWork (work, at 0x310c) are parts of it with their own
// symbols. The OAM manager is at 0x00, palette sources are at 0xb0 and 0xd0 (the screen
// chunks of the second and third background)
typedef struct ScreenResources {
    u8 oamRing[0x1c];
    OBJInfo objInfo;              // 0x001c: also screenObjInfo
    ScreenBgSlot bg[4];           // 0x007c: the backgrounds, one BGInfo each
    s32 titleTimer;               // 0x00fc: frames since the title screen came up (subtask_title.cpp)
    u8 unk_0100[0x1e0 - 0x100];
    SubtaskStatusSprite sprites[4]; // 0x01e0: sprite resources of the player colours
    u8 unk_0220[0x10];
    NNSG2dCellAnimation cells[0x80]; // 0x0230: cell animations handed out by subTask_GetNewCellAnimation
    u8 cellDrawn[0x80];           // 0x2e30: one flag per cell animation in use
    SubtaskStatusSlot slots[4];   // 0x2eb0: the player panels
    u8 unk_2f10[0x2f28 - 0x2f10];
    s32 linkShown[5];             // 0x2f28: per player, the link state the lobby text was drawn for
    s32 slideX[4];                // 0x2f3c: per player, the pixels the panel still has to slide in from the right
    s32 gameStartScrollY;         // 0x2f4c: y offset of the game start screen, copied to panelPos[3].y
    s32 effCount;                 // 0x2f50: running screen effects (eff.cpp, also the symbol effCount)
    u8 effWorks[0x10];            // 0x2f54: one EffWork (also the symbol effWorks)
    s32 gameStartChoice;          // 0x2f64: selected line of the game start screen, 0 or 1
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
    u8 lobbyResult;               // 0x30d0: see ScreenFlags
    u8 lobbyNextScreen;           // 0x30d1
    s8 lobbyError;                // 0x30d2
    u8 unk_30d3[5];
    ScreenResourcePos panelPos[4]; // 0x30d8: background offsets; the lobby keeps object positions here
    s32 brightness;               // 0x30f8: master brightness of the sub screen
    s32 blendPlane1;              // 0x30fc: the four arguments of G2x_SetBlendAlpha_
    s32 blendPlane2;              // 0x3100
    s32 blendEv1;                 // 0x3104
    s32 blendEv2;                 // 0x3108
    struct SubtaskStatusWork *work; // 0x310c: work block of the current subtask screen (also subTaskWork)
} ScreenResources;

// The part of ScreenResources from 0x3000 on, under its own symbol
typedef struct ScreenFlags {
    u8 unk_00[0xb4];
    u32 objCharCount;      // 0xb4: screenResources.objCharCount
    u8 unk_b8[0xd0 - 0xb8];
    u8 lobbyResult;        // 0xd0: how the last lobby screen ended, 0 while nothing is reported
    u8 lobbyNextScreen;    // 0xd1: which screen follows, 1 to 4 (often read as signed)
    s8 lobbyError;         // 0xd2: -1 after a lost connection
    u8 unk_d3[0xe0 - 0xd3];
    s32 xBase; // 0xe0: horizontal offset of the status screen
    s32 yBase; // 0xe4: set by subtask_resourceCtrlCallback
    u8 unk_e8[0xf0 - 0xe8];
    s32 bg3OfsX; // 0xf0: cleared by update_change_stage
    s32 bg3OfsY; // 0xf4: set to the lobby timer by update_change_stage
    s32 brightness;        // 0xf8: master brightness of the sub screen
    s32 blendPlane1;       // 0xfc: the four arguments of G2x_SetBlendAlpha_
    s32 blendPlane2;       // 0x100
    s32 blendEv1;          // 0x104
    s32 blendEv2;          // 0x108
    struct SubtaskStatusWork *work; // 0x10c: work block of the current subtask screen (also subTaskWork)
} ScreenFlags;

extern ScreenResources screenResources;
extern ScreenFlags screenFlags;
extern OBJInfo screenObjInfo; // = screenResources.objInfo

#endif
