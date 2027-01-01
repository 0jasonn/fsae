#include "engine/functions.h"
#include "ui/fileselui.h"
#include "ui/lobby.h"
#include "ui/widget/uiobject.h"
#include "ui/oam_entry.h"
#include "sdk/gx/gx.h"
#include "sdk/gx/field_kind_api.h"
#include "knife/app/knife_manual.h"
#include "game/keyread.h"
#include "engine/blend_request.h"
#include "knife/message/rendertarget.h"
#include "engine/player.h"
#include "ui/session_flags.h"
#include "knife/message/gamestart.h"
#include "knife/subtask/subtask_bg_offset.h"
#include "sdk/gx/vram_group.h"
#include "knife/subtask/subtask_work.h"
#include "global.h"
#include "knife/subtask/subtask.h"
#include "knife/subtask/game_start.h"
#include "engine/screen_globals.h"
#include "knife/app/knife_app.h"

// subTask_game_start_reload (0x020c70ac): sets the state bytes of the subtask (1 and 2)
void subTask_game_start_reload(void) {
    screenFlags.lobbyResult = 1;
    screenFlags.lobbyNextScreen = 2;
}

// subTask_game_start_init_vram (0x020c70c8): clears the work counters, resets the BG offsets, assigns the sub screen
// VRAM banks and sets up the four sub screen backgrounds. With a nonzero mode the window values are the game start ones.
void subTask_game_start_init_vram(s32 mode) {
    SubtaskPushStartWork **work = (SubtaskPushStartWork **)&subTaskWork;

    (*work)->frameCount = 0;
    (*work)->blinkCount = 0;
    subTaskSetBG0Offset_reset();
    subTaskSetBG1Offset_reset();
    subTaskSetBG2Offset_reset();
    GXS_SetGraphicsMode(0);
    GX_SetBankForSubBG(4);
    GX_SetBankForSubBGExtPltt(0x80);
    *(volatile u16 *)0x0400100e = (*(volatile u16 *)0x0400100e & 0x43) | 0x1090;
    *(volatile u16 *)0x0400100c = (*(volatile u16 *)0x0400100c & 0x43) | 0x5100;
    *(volatile u16 *)0x0400100a = (*(volatile u16 *)0x0400100a & 0x43) | 0x5300;
    *(volatile u16 *)0x04001008 = (*(volatile u16 *)0x04001008 & 0x43) | 0x1500;
    *(volatile u16 *)0x04001008 = *(volatile u16 *)0x04001008 & ~3;
    *(volatile u16 *)0x0400100a = (*(volatile u16 *)0x0400100a & ~3) | 1;
    *(volatile u16 *)0x0400100c = (*(volatile u16 *)0x0400100c & ~3) | 2;
    *(volatile u16 *)0x0400100e = (*(volatile u16 *)0x0400100e & ~3) | 3;
    if (mode == 0) {
        screenFlags.blendPlane1 = 4;
        screenFlags.blendPlane2 = 0x3e;
        screenFlags.blendEv1 = 0xa;
        screenFlags.blendEv2 = 6;
    } else {
        screenFlags.blendPlane1 = 0;
        screenFlags.blendPlane2 = 0;
        screenFlags.blendEv1 = 0x1f;
        screenFlags.blendEv2 = 0x1f;
    }
}

// subTask_game_start_init() (0x020c71f0, size 0x35c): sets up the game start screen. Clears the work block, resets the
// state, starts the fade or white in effect for the mode, allocates the four objects and the 0x600 byte screen buffer,
// and starts the animations of the two lines at their first frame.
void subTask_game_start_init(void) {
    u32 i;
    s32 j;
    KnifeApp *app;
    GameStartWork *work;
    UIObject *cell;
    u8 *requestFlag;
    s8 *modeFlag;

    gameStartWorkPtr = &gameStartWork;
    MI_CpuFill(&gameStartWork, 0, 0x6c);
    ((SubtaskPushStartWork *)screenResources.work)->frameCount = 0;
    subtask_init_hblank_raster(0);
    requestFlag = &menuReturnFlag;
    if (*requestFlag == 1) {
        modeFlag = &gameStartMode;
        if (*modeFlag == 2) {
            subTask_game_start_init_vram(0);
            subTask_init_bg3(0xf, 0x10, 0x11);
            eff_white_in_init(0x444);
        } else if (*modeFlag == 1) {
            SoundReq(0x1b2);
        }
        if (*modeFlag != 0) {
            subTask_init_obj(0x17, 0x1a, -1, -1);
            subTask_init_obj_lang(1, 0x2000);
            *(u32 *)0x04001000 = (*(u32 *)0x04001000 & ~0x1f00) | 0x1900;
        }
    } else {
        eff_fade_in_init(0x444);
        GXx_SetMasterBrightness_((void *)0x0400106c, -0x10);
        *(u32 *)0x04001000 = (*(u32 *)0x04001000 & ~0x1f00) | 0x900;
    }
    screenResources.gameStartScrollY = 0x40;
    screenResources.panelPos[3].x = 0;
    screenResources.panelPos[3].y = screenResources.gameStartScrollY;
    gameStartWorkPtr->cellCount = 4;
    gameStartWorkPtr->cells = (UIObject *)GlobalAlloc(gameStartWorkPtr->cellCount * 0x58);
    gameStartWorkPtr->state = 0;
    gameStartWorkPtr->buffer600 = (u8 *)GlobalAlloc(0x600);
    MIi_CpuClearFast(0, gameStartWorkPtr->buffer600, 0x600);
    DC_FlushRange(gameStartWorkPtr->buffer600, 0x600);
    subTaskSendScr(0, gameStartWorkPtr->buffer600, 0, 0x600);
    for (i = 0; i < gameStartWorkPtr->cellCount; i++) {
        UIObject_init(&gameStartWorkPtr->cells[i], (u8)i);
    }
    *requestFlag = 0;
    ((SubtaskPushStartWork *)screenResources.work)->phase = 0;
    *(s32 *)((u8 *)screenResources.work + 0x520) = 0;
    *(s32 *)((u8 *)screenResources.work + 0x524) = 0;
    screenResources.gameStartChoice = 0;
    screenResources.slots[0].frameCount = 0;
    screenResources.sprites[0].animStep = 0;
    screenResources.slots[0].x = 0;
    screenResources.slots[0].y = 0;
    Knife_Message_setPendingPtr(0);
    app = KnifeApp_getInstance();
    app->wirelessIcon.x = 0;
    app->wirelessIcon.charNo = 0;
    StartCellIds cellIds = {{9, 8, 11, 10}}; // cell animation of every object
    initCellAnimation(&gameStartWorkPtr->info, 0x18, 0x19);
    for (j = 0; j < 4; j++) {
        cell = &gameStartWorkPtr->cells[j];
        cell->cellResourceId = cellIds.ids[j];
        cell->scale = 0x1000;
        cell->cellPlayer = subTask_GetNewCellAnimation(&cell->cellIndex);
        work = gameStartWorkPtr;
        NNS_G2dInitCellAnimation(cell->cellPlayer, NNS_G2dGetAnimSequenceByIdx(work->info.animBank, cell->cellResourceId), work->info.cellBank);
    }
    gameStartWorkPtr->cells[0].scale = 0;
    gameStartWorkPtr->cells[0].cellPlayer->cursor.speed = 0;
    NNS_G2dSetCellAnimationCurrentFrame(gameStartWorkPtr->cells[0].cellPlayer, 0);
    gameStartWorkPtr->cells[1].scale = 0;
    gameStartWorkPtr->cells[1].cellPlayer->cursor.speed = 0;
    NNS_G2dSetCellAnimationCurrentFrame(gameStartWorkPtr->cells[1].cellPlayer, 1);
}

// subTask_game_start_end (0x020c754c): frees the four subtask slots, the object info blocks and the two cell blocks
// of the game start work.
void subTask_game_start_end(void) {
    u32 i;

    for (i = 0; i < 4; i++) {
        subTask_free_slot(i);
    }
    subTask_free_objinfo(&screenObjInfo);
    subTask_free_objinfo(&gameStartWorkPtr->info);
    GlobalFree(gameStartWorkPtr->cells);
    GlobalFree(gameStartWorkPtr->buffer600);
    ClearCellDrawn();
}

// subTask_game_start() (0x020c75a4, size 0x66c): the game start screen. Fades in, places the two lines and the cursor,
// moves the cursor with up and down, slides the lines away after A (then the next task, or the manual for the second
// line), and goes back to the opening when nothing was pressed for a while.

#define WORK ((SubtaskPushStartWork *)screenResources.work)
#define CELLS (gameStartWorkPtr->cells)

static inline void placeCell(s32 i, s32 x, s32 y) {
    CELLS[i].durationFP = 0;
    CELLS[i].pos.x = x << 12;
    CELLS[i].pos.y = y << 12;
    addOamUiObj(screenResources.work->oam, 0x10, &CELLS[i]);
}

static inline void placeCellOffset(s32 i, s32 x, s32 offset, const s32 &y) {
    x += offset;
    CELLS[i].durationFP = 0;
    CELLS[i].pos.x = x << 12;
    CELLS[i].pos.y = y << 12;
    addOamUiObj(screenResources.work->oam, 0x10, &CELLS[i]);
}

static inline void restartCell(s32 i, s32 sequence) {
    CELLS[i].scale = 0;
    CELLS[i].cellPlayer->cursor.speed = 0;
    NNS_G2dSetCellAnimationCurrentFrame(CELLS[i].cellPlayer, sequence);
}

// Per frame of the game start screen: fades the text in, handles up, down and A, slides the text out and goes on
// (subtask 7, or the manual for the second choice); leaves by itself after gameStartIdleLimit frames without input.
void subTask_game_start(void) {
    UIPos2 posA = {128, 64};  // first line (object 0)
    UIPos2 posB = {128, 128}; // second line (object 1)
    UIPos2 posC = {232, 192}; // cursor frame (object 3)
    static u32 gameStartIdleLimit = 1800; // frames without input before the opening starts again
    u32 i;
    UIPos2 slidePos;

    if (GXx_GetMasterBrightness_((u16 *)0x0400106c) == -1) {
        if ((screenResources.gameStartScrollY = 0) == 0) {
            *(u32 *)0x04001000 = (*(u32 *)0x04001000 & ~0x1f00) | 0x1900;
            screenResources.blendPlane1 = 0x10;
            screenResources.blendPlane2 = 8;
            screenResources.blendEv1 = WORK->phase;
            screenResources.blendEv2 = 0x1f;
        }
    } else if (GXx_GetMasterBrightness_((u16 *)0x0400106c) >= 0) {
        if (WORK->phase < 0x1f) {
            if (WORK->frameCount > 0x78 || taskSubStep >= 3) {
                WORK->phase += 1;
            }
            screenResources.blendPlane1 = 0x10;
            screenResources.blendPlane2 = 8;
            screenResources.blendEv1 = WORK->phase;
            screenResources.blendEv2 = 0x1f - WORK->phase;
        }
        placeCellOffset(0, posA.x, screenResources.slots[0].x, posA.y);
        placeCellOffset(1, posB.x, screenResources.slots[0].x, posB.y);
        if (screenResources.sprites[0].animStep == 0 && taskSubStep >= 3) {
            placeCell(3, posC.x, posC.y);
            CELLS[2].pos.x = 0x2c000;
            CELLS[2].pos.y = ((screenResources.gameStartChoice << 6) + 0x40) << 12;
            addOamUiObj(screenResources.work->oam, 0x10, &CELLS[2]);
        }
    }
    for (i = 0; i < gameStartWorkPtr->cellCount; i++) {
        UIObject_update(&CELLS[i]);
    }
    if (gameStartWorkPtr->state == 1) {
        s32 level = screenResources.brightness;
        mainMasterBrightness = level;
        if (level < 0x10) {
            return;
        }
        Knife::runManual();
        return;
    }
    if (gameStartWorkPtr->state == 2) {
        if (blendRequest.blendEnabled != 0) {
            return;
        }
        GX_DispOff();
        Task_Chain(7);
        ChangeSubTask(2);
        return;
    }
    if (WORK->phase >= 0x1f && screenResources.sprites[0].animStep == 0 && taskSubStep >= 3) {
        if ((keysPressed & 1) != 0) {
            screenResources.slots[0].frameCount = 1;
            CELLS[3].visible = 0;
            SoundReq(0x3e);
        } else if ((keysPressed & 0x40) != 0 && screenResources.gameStartChoice > 0) {
            screenResources.gameStartChoice = 0;
            restartCell(0, 0);
            restartCell(1, 1);
            SoundReq(0x3d);
            gameStartWorkPtr->idleTimer = 0;
        } else if ((keysPressed & 0x80) != 0 && screenResources.gameStartChoice == 0) {
            screenResources.gameStartChoice = 1;
            restartCell(1, 0);
            restartCell(0, 1);
            SoundReq(0x3d);
            gameStartWorkPtr->idleTimer = 0;
        }
    }
    UIPos2 slideFrom = {};
    UIPos2 slideTo = {-256 << 12, 0}; // end of the slide that takes the two lines off the screen
    if (screenResources.slots[0].frameCount != 0) {
        screenResources.sprites[0].animStep += 0xcc;
        if (screenResources.sprites[0].animStep >= 0x1000) {
            screenResources.sprites[0].animStep = 0x1000;
            if (screenResources.gameStartChoice == 0) {
                ChangeSubTask(7);
            } else {
                gameStartWorkPtr->state = 1;
                SoundReq(0x80040000);
                eff_white_out_init(0x1000);
            }
        }
        slidePos = calc_easeOut(&slideFrom.x, &slideTo.x, screenResources.sprites[0].animStep);
        screenResources.slots[0].x = slidePos.x;
        screenResources.slots[0].y = slidePos.y;
        screenResources.slots[0].x >>= 12;
        screenResources.slots[0].y >>= 12;
    }
    WORK->frameCount += 1;
    if (screenResources.slots[0].frameCount != 0) {
        return;
    }
    if (taskSubStep < 3) {
        return;
    }
    gameStartWorkPtr->idleTimer++;
    if (gameStartWorkPtr->idleTimer < gameStartIdleLimit) {
        return;
    }
    if (OpeningTaskCanPrepareFinalize() == 0 || gameStartWorkPtr->state == 2) {
        return;
    }
    gameStartWorkPtr->state = 2;
    blendRequest.resetValue = -1;
    eff_white_out_init(0x444);
    FadeSet(3, 4);
    SoundReq(0x80040000);
    OpeningTaskPrepareFinalize();
}
