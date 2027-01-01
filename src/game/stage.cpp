#include "engine/functions.h"
#include "global.h"
#include "engine/player.h"
#include "game/clearkey.h"
#include "engine/entity.h"
#include "actor/object/ranking5.h"
#include "engine/multisio_save.h"
#include "game/fs_api.h"
#include "game/rank_api.h"
#include "game/ranking.h"
#include "game/stage.h"
#include "game/multiplay.h"
#include "game/clearkey_level.h"
#include "game/frame_load.h"
#include "engine/irq.h"

// The stage of a game: clear keys, score ranks, saving the result, the choice and the phases of the stages, the start
// values of a run, the stage music, the theme and the wave data of stage 5.

// key_check (0x02048ea8): bit mask of the two-bit fields of keys (field n -> bit n) that are at least threshold
s32 key_check(u8 keys, u8 threshold) {
    s32 result = 0;
    u8 v = keys;

    if ((v & 3) >= threshold) {
        result |= 1;
    }
    v >>= 2;
    if ((v & 3) >= threshold) {
        result |= 2;
    }
    v >>= 2;
    if ((v & 3) >= threshold) {
        result |= 4;
    }
    return result;
}

// Returns the highest level (1 to 3) that all three key fields of every player have reached, or 0.
u8 ClearKeyCheck(void) {
    u8 i;
    u8 keys;
    u8 cnt1;
    u8 cnt2;
    u8 cnt3;
    cnt1 = cnt2 = cnt3 = i = 0;
    for (i = 0; i < gameState.playerCount; i++) {
        keys = gameState.slots[i].fieldBits;
        if (key_check(keys, 1) == 7) cnt1++;
        if (key_check(keys, 2) == 7) cnt2++;
        if (key_check(keys, 3) == 7) cnt3++;
    }
    if (cnt3 == gameState.playerCount) return 3;
    if (cnt2 == gameState.playerCount) return 2;
    return cnt1 == gameState.playerCount;
}

// (mask, shift) of the bit field of GameSlot::fieldBits that belongs to each stage group
static u8 fieldBitsByStage[] = {0x03, 0, 0x30, 4, 0xc0, 6, 0x0c, 2, 0x30, 4, 0x30, 4, 0x30, 4};

// Raises the clear key level of the current stage group (GameState::stageNo < 5) in every player's field bits to at least
// `level`.
void ClearKeyUpdate(u8 level) {
    u8 mask;
    u8 shift;
    u8 value;
    u8 i;

    if (gameState.stageNo >= 5) {
        return;
    }
    shift = fieldBitsByStage[gameState.stageNo * 2 + 1];
    mask = fieldBitsByStage[gameState.stageNo * 2];
    value = level << shift;
    for (i = 0; i < gameState.playerCount; i++) {
        u8 bits = gameState.slots[i].fieldBits;
        if ((bits & mask) < value) {
            gameState.slots[i].fieldBits = (bits & ~mask) | value;
        }
    }
}

// Returns gameState.level (1 to 3) when the score has reached its target for that level (1000, 3000 or 5000), else 0.
int RankCheck(void) {
    switch (gameState.level) {
        case 1:
            if (gameState.score >= 0x3e8) {
                return 1;
            }
        case 2:
            if (gameState.score >= 0xbb8) {
                return 2;
            }
        case 3:
            if (gameState.score >= 0x1388) {
                return 3;
            }
    }
    return 0;
}

// Returns whether bit 1 of the slot flags of the player is set (kaitengiri = spin attack).
BOOL CheckCubeKaitengiri(Entity *e) {
    return (gameState.slots[e->type].flags & 2) != 0;
}

// Returns whether bit 0 of the slot flags of the player is set (ken beam = sword beam).
BOOL CheckKenBeam(Entity *e) {
    return (gameState.slots[e->type].flags & 1) != 0;
}

// Save4Swords(slot) (0x020490d8): adds the result of the finished game to the save entry of the selected file (stage
// flags, counters and statistics) and writes it
s32 Save4Swords(u8 slot) {
    MultiSioEntry *save;
    GameSlot *gs;
    GameSlotWord *word;
    save = &saveSlots[multiSioSelect.index];
    gs = &gameState.slots[slot];
    word = &gameState.slotWords[slot];

    CalcRanking();
    if (gameState.score != 0) {
        if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0) {
            for (u8 i = 0; i < gameState.playerCount; i++) {
                if (ranking_getKey(i) == 0) {
                    if (gs->counter < 999) {
                        gameState.slots[i].counter++;
                    }
                }
            }
        }
    }
    for (u8 i = 0; i < gameState.playerCount; i++) {
        if (gameState.stageNo == 2) {
            gameState.slots[i].flags |= 8;
            gameState.slots[i].flags |= 0x400;
        }
        if (gameState.slots[i].counter >= 5) {
            gameState.slots[i].flags |= 0x1000;
        }
        if (gameState.slots[i].counter >= 10) {
            gameState.slots[i].flags |= 4;
        }
        if (gameState.difficulty == 2) {
            gameState.slots[i].flags |= 0x200;
            gameState.slots[i].flags |= 0x1000000;
        }
        if (gameState.difficulty == 1) {
            gameState.slots[i].flags |= 0x800000;
        }
        switch (gameState.slotWords[i].stageProgress & 3) {
        case 1:
            gameState.slots[i].flags |= 0x40000;
            break;
        case 2:
            gameState.slots[i].flags |= 0x80000;
            break;
        }
        switch ((gameState.slotWords[i].stageProgress & 0xf0) >> 4) {
        case 1:
            gameState.slots[i].flags |= 0x2000;
            gameState.slotWords[i].stageProgress = (u8)(gameState.slotWords[i].stageProgress & 0xf3) | 8;
            break;
        case 3:
            gameState.slots[i].flags |= 0x4000;
            gameState.slotWords[i].stageProgress = (u8)(gameState.slotWords[i].stageProgress & 0xf3) | 0xc;
            break;
        }
    }
    {
        u8 level = gameState.level;
        if ((u32)RankCheck() >= level) {
            ClearKeyUpdate(level);
        }
    }
    save->word00 = gs->flags;
    save->b05 = gs->fieldBits;
    save->h06 = gs->counter;
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0) {
        save->w18 += gameState.rupees[slot];
    } else {
        save->w18 += gameState.score;
    }
    if (save->w18 > 9999999) {
        save->w18 = 9999999;
    }
    save->total += gameState.totalFrameCount;
    save->playTime += gameState.phaseTimer;
    if (save->bestScore < gameState.score) {
        save->bestScore = gameState.score;
    }
    if (save->bestCount < gameState.rupees[slot]) {
        save->bestCount = gameState.rupees[slot];
    }
    if (save->w18 >= 30000) {
        gameState.slots[slot].flags |= 0x1000;
        save->word00 |= 0x1000;
    }
    MIi_CpuCopy32(word, &save->b48, 4);
    return Save4SwordsFile(multiSioSelect.index);
}

// Sets periodicFlag (0x81) on every third phase (phaseTimer % 3 == 2), else clears it, and returns whether it is set.
BOOL isBossFloor(void) {
    gameState.periodicFlag = (gameState.phaseTimer % 3 == 2) ? 0x81 : 0;
    return gameState.periodicFlag != 0;
}

// Picks a random stageNo from 0 to 3 that differs from the current one.
void shuffleStage(void) {
    u8 oldIndex = gameState.stageNo;
    u8 newIndex;
    do {
        newIndex = Random() & 3;
        gameState.stageNo = newIndex;
    } while (newIndex == oldIndex);
}

// GameState_UpdatePhase (0x02049454): advances the stage phase at the end of a floor. While the phase machine runs
// (active) it follows phaseFlags (0xf0 and up: done, 0x10: restart the timer, 0x20: reset the per-player items and the
// score, 0x40: next phase); in the modes from 5 it counts to 3 and refills the held items; otherwise the difficulty
// decides whether a boss floor comes next and which stage index (stageNo) is drawn. Returns TRUE when the phase is over.
BOOL GameState_UpdatePhase(void) {
    BOOL one = TRUE;
    u32 zero = 0;
    u8 i;
    int slot;

    if (gameState.active != 0) {
        gameState.periodicFlag = zero;
        if (gameState.phaseFlags >= 0xf0) {
            return one;
        }
        if (gameState.phaseFlags & 0x10) {
            gameState.phaseTimer = one;
        }
        if (gameState.phaseFlags & 0x20) {
            for (i = 0; i < 4; i++) {
                gameState.rupees[i] = zero;
                gameState.kakeraCount[i] = zero;
                gameState.heldItems[i] = 9;
                gameState.health[i] = 0x28;
            }
            gameState.score = gameState.phaseTimer = gameState.rupeeBonusFlags = zero;
            PlWorkClear();
        }
        if (gameState.phaseFlags & 0x40) {
            gameState.phaseTimer++;
        }
    } else if (gameState.stageNo >= 5) {
        if (++gameState.phaseTimer == 3) {
            return one;
        }
        for (slot = zero; slot < gameState.playerCount; slot++) {
            gameState.heldItems[slot] = 9;
        }
    } else {
        gameState.phaseTimer++;
        switch (gameState.difficulty) {
        case 0:
            if (gameState.periodicFlag != 0) {
                return one;
            }
            isBossFloor();
            return FALSE;
        case 1:
            if (gameState.periodicFlag != 0) {
                return one;
            }
            isBossFloor();
            if (gameState.periodicFlag != 0) {
                gameState.stageNo = 2;
            } else {
                shuffleStage();
            }
            return FALSE;
        case 2:
            if (gameState.periodicFlag != 0 && gameState.stageNo == 2) {
                return one;
            }
            shuffleStage();
            if (isBossFloor()) {
                gameState.stageNo = 0xff;
                if (gameState.phaseTimer == 0xb) {
                    gameState.stageNo = 2;
                }
                if (gameState.stageNo == 2) {
                    return FALSE;
                }
                shuffleStage();
                while (gameState.stageNo == 2 || (gameState.usedPickMask & (one << gameState.stageNo))) {
                    shuffleStage();
                }
                gameState.usedPickMask |= (u8)(one << gameState.stageNo);
            }
            break;
        }
    }
    return FALSE;
}

// Sets the game mode and gives every player the values a new run starts with.
static inline void SetStartValues(u8 mode) {
    gameState.gameMode = mode;
    gameState.heldItems[0] = gameState.heldItems[1] = gameState.heldItems[2] = gameState.heldItems[3] = 9;
    gameState.health[0] = gameState.health[1] = gameState.health[2] = gameState.health[3] = 0x28;
    gameState.maxHearts[0] = gameState.maxHearts[1] = gameState.maxHearts[2] = gameState.maxHearts[3] = 6;
    gameState.currentBgmId = 0xffff;
}

// MultiWorkInit() (0x02049654): resets the game state block for a new run, keeping the header word, the enemy type
// flags, the per-slot save words, the mode-5/6 floor and byte 0x8e, and clears the saved multiplay record.
#pragma opt_dead_code off
void MultiWorkInit(void) {
    int i;
    u32 savedHeader;
    u8 savedSlotWords[0x10];
    s8 savedFlags[0x20];
    u8 savedUnk8e;
    u8 savedFloor;

    savedHeader = *(u32 *)&gameState;
    savedUnk8e = gameState.themeNo;
    if ((u8)(gameState.stageNo + 0xfb) <= 1) {
        savedFloor = gameState.floorNo;
    }
    MIi_CpuCopy32(gameState.slotWords, savedSlotWords, 0x10);
    MIi_CpuCopy32(gameState.slots, savedFlags, 0x20);
    MIi_CpuClear32(0, &gameState, 0xa0);
    *(u32 *)&gameState = savedHeader;
    MIi_CpuCopy32(savedFlags, gameState.slots, 0x20);
    gameState.level = ClearKeyLevelCheck();
    SetStartValues(gameState.active != 0 ? 4 : gameState.stageNo);
    if (gameState.difficulty != 0) {
        gameState.stageNo = Random() & 3;
    }
    MIi_CpuCopy32(savedSlotWords, gameState.slotWords, 0x10);
    gameState.themeNo = savedUnk8e;
    if ((u8)(gameState.stageNo + 0xfb) <= 1) {
        gameState.floorNo = savedFloor;
    }
    gameState.radarFlags = 1;
    for (i = 0; i < 4; i++) {
        multiSaveBlock.counters[i] = 0;
        multiSaveBlock.kakeraCount[i] = 0;
        multiSaveBlock.heldItems[i] = 9;
        multiSaveBlock.health[i] = 0x28;
        multiSaveBlock.maxHearts[i] = 6;
        multiSaveBlock.nutBits[i] = 0;
    }
    multiSaveBlock.score = 0;
    multiSaveBlock.reviveCount = 0;
}
#pragma opt_dead_code reset

// Track of every game mode (stages below 5)
static u32 bgmGameModeTracks[] = {0x800c0198, 0x800c019a, 0x800c019b, 0x800c0199, 0x800c01a8, 0x800c019a, 0x800c019a};
// Tracks of stage 5 by floor
static u32 bgmSpecialTracks[] = {
    0x800c01f0, 0x800c01ed, 0x800c01eb, 0x800c01f1, 0x800c01ef,
    0x800c01eb, 0x800c01f0, 0x800c01ee, 0x800c01ec,
};
// Tracks of the other stages from 5 up, by the room number of the floor
static u32 bgmVariantTracks[] = {
    0x800c019b, 0x800c0198, 0x800c0199, 0x800c019a, 0x800c01a8,
    0x800c01a8, 0x800c01a8, 0x800c01a8, 0x800c01a8, 0x800c01a8,
    0x800c01f1, 0x800c0198, 0x800c0199, 0x800c019a, 0x800c019b,
};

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
void GameState_SetThemeNo(void) {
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

// Wave data of the floors of stage 5 (UnlockTokiWave and LoadTokiWave), by floor
static u16 tokiWaveLockIds[] = {0x1f0, 0x1ed, 0x1eb, 0x1f1, 0x1ef, 0x1eb, 0x1f0, 0x1ee, 0x1ec};
static u16 tokiWaveUnlockIds[] = {0x1f0, 0x1ed, 0x1eb, 0x1f1, 0x1ef, 0x1eb, 0x1f0, 0x1ee, 0x1ec};

// Loads and locks the wave data of the current floor.
void LoadTokiWave(void) {
    m4aLoadWaveData(tokiWaveLockIds[gameState.floorNo]);
    m4aLockWaveData(tokiWaveLockIds[gameState.floorNo]);
}

// Unlocks the wave data of the current floor.
void UnlockTokiWave(void) {
    m4aUnlockWaveData(tokiWaveUnlockIds[gameState.floorNo]);
}
