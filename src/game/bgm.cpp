#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "game/frame_load.h"

// The stage music and the theme number.

extern const u32 bgmGameModeTracks[];
extern const u32 bgmSpecialTracks[];
extern const u32 bgmVariantTracks[];

// Picks the track for the stage, floor and mode (with their own tracks for the rupee bonus and a pinch) and starts it
// when it differs. Keeps the music while the stage is being cleared, when periodicFlag is set and during track 0x1a1.
void BgmSet(void) {
    u32 trackId;
    u16 current;
    if (gameState.clearState >= 2) {
        return;
    }
    if (gameState.periodicFlag != 0) {
        return;
    }
    current = gameState.currentBgmId;
    if (current == 0x1a1) {
        return;
    }
    if (gameState.stageNo >= 5) {
        if (gameState.stageNo == 5) {
            trackId = bgmSpecialTracks[gameState.floorNo];
        } else {
            trackId = bgmVariantTracks[bgmIndexTable[gameState.gameMode][gameState.floorNo].frame->roomNo];
        }
    } else {
        trackId = bgmGameModeTracks[gameState.gameMode];
    }
    if (gameState.rupeeBonusFlags != 0) {
        trackId = 0x1a9;
    }
    if (gameState.isPinch != 0) {
        trackId = 0x1aa;
    }
    if (current == (u16)trackId) {
        return;
    }
    if (current != 0xffff) {
        SoundReq(0x80080000);
    } else {
        trackId = (u16)trackId;
    }
    gameState.currentBgmId = (u16)trackId;
    SoundReq(trackId);
}

// Sets themeNo from the room number of the floor in stages 5 and up, else 0.
void GameState_SetTrackVariant(void) {
    u8 key;
    gameState.themeNo = 0;
    if (gameState.stageNo < 5) {
        return;
    }
    key = bgmIndexTable[gameState.stageNo][gameState.floorNo].frame->roomNo;
    switch (key) {
        case 7:
            gameState.themeNo = 1;
            break;
        case 8:
            gameState.themeNo = 2;
            break;
        case 6:
            gameState.themeNo = 3;
            break;
        case 9:
            gameState.themeNo = 4;
            break;
        case 10:
            gameState.themeNo = 5;
            break;
        case 11:
            gameState.themeNo = 6;
            break;
        case 12:
            gameState.themeNo = 7;
            break;
        case 13:
            gameState.themeNo = 8;
            break;
        case 14:
            gameState.themeNo = 9;
            break;
        default:
            break;
    }
}
