#include "actor/object/ranking5.h"
#include "engine/functions.h"
#include "engine/multisio_save.h"
#include "engine/player.h"
#include "game/clearkey.h"
#include "game/fs_api.h"
#include "game/rank_api.h"
#include "game/ranking.h"
#include "global.h"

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
        save->w18 += gameState.playerCounters[slot];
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
    if (save->bestCount < gameState.playerCounters[slot]) {
        save->bestCount = gameState.playerCounters[slot];
    }
    if (save->w18 >= 30000) {
        gameState.slots[slot].flags |= 0x1000;
        save->word00 |= 0x1000;
    }
    MIi_CpuCopy32(word, &save->b48, 4);
    return Save4SwordsFile(multiSioSelect.index);
}
