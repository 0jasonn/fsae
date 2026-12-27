#include "actor/object/ranking5.h"
#include "engine/bg_cnt_table.h"
#include "engine/functions.h"
#include "engine/misc.h"
#include "engine/effect_state.h"
#include "game/rankingsave.h"
#include "engine/vgroup.h"
#include "engine/blend_request.h"
#include "engine/display_state.h"
#include "engine/map_state.h"
#include "engine/frame_counter.h"
#include "engine/vblank_request.h"
#include "engine/disp_reset.h"
#include "engine/obj_move_func.h"
#include "engine/task_state.h"
#include "engine/local_player_index.h"
#include "game/ranking.h"
#include "global.h"
#include "knife/app/knife_app.h"

// Ranking commendation: make_hyosyo, ranking_hyosyo, ranking_exit, CalcRanking, ranking_getKey, ranking_noop.

extern const u16 rankingDemoYOffsets[];

// make_hyosyo() (0x020558c0): sorts the ranking table by rank, frees the line slots and starts every player's result
// walk: the best player walks in with a sparkle, the others are placed on their rank's step.
void make_hyosyo(void) {
    s8 i;
    s8 j;
    s8 worstRank;
    u8 keyPlayer;
    u8 keyRank;
    u16 keyScore;
    RankingEntry *rk = rankingEntries;

    for (i = 8; i < 0x10; i++) {
        vgroupSlots[i].state = 0xff;
        vgroupSlots[i].link = 0xff;
    }
    for (i = 1; i < gameState.playerCount; i++) {
        keyPlayer = rk[i].playerIndex;
        keyRank = rk[i].rank;
        keyScore = rk[i].score;
        j = i - 1;
        while (j >= 0 && rk[j].rank > keyRank) {
            rk[j + 1].playerIndex = rk[j].playerIndex;
            rk[j + 1].rank = rk[j].rank;
            rk[j + 1].score = rk[j].score;
            j--;
        }
        rk[j + 1].playerIndex = keyPlayer;
        rk[j + 1].rank = keyRank;
        rk[j + 1].score = keyScore;
    }
    worstRank = rk[gameState.playerCount - 1].rank;
    for (i = 0; i < gameState.playerCount; i++) {
        if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0) {
            if (rk[i].rank == 0) {
                DemoLinkWalkSet(rk[i].playerIndex, 0xff, 0);
                playerWork[rk[i].playerIndex].entity->y.HALF.HI = 0x178;
                if (gameState.score != 0 && gameState.active == 0) {
                    GetSetWork(0xd, 8, rk[i].playerIndex);
                }
            } else if (worstRank == rk[i].rank) {
                playerWork[rk[i].playerIndex].state = 7;
                playerWork[rk[i].playerIndex].entity->y.HALF.HI = rankingDemoYOffsets[gameState.playerCount * 3 + 2] + 0x178;
            } else {
                playerWork[rk[i].playerIndex].entity->y.HALF.HI = rankingDemoYOffsets[gameState.playerCount * 3 + rk[i].rank - 1] + 0x178;
            }
            GetSetWork(0xd, 9, (u8)(rk[i].playerIndex | (rk[i].rank << 4)));
        } else {
            playerWork[rk[i].playerIndex].state = (gameState.score >= 1000) ? 4 : 7;
            playerWork[rk[i].playerIndex].stateTimer = 0xff;
            playerWork[rk[i].playerIndex].stateParam = 0;
            playerWork[rk[i].playerIndex].entity->y.HALF.HI = 0x178;
        }
    }
}

// ranking_hyosyo() (0x02055b20): result presentation of the ranking scene: builds the player table and the layers, shows the
// scores for a while, fades out and then either returns to the stage select or chains the next task.
void ranking_hyosyo(void) {
    u8 step = taskSubStep;
    u8 zero = 0;

    switch (step) {
    case 0:
        if (blendRequest.blendEnabled != 0) {
            return;
        }
        make_hyosyo();
        effectState.removeFlag = 1;
        displayState.displayFlags = 0x1c40;
        displayState.bg[2].scrollX = 0;
        displayState.bg[2].scrollY = 0x130;
        displayState.bg[3].scrollX = 0;
        displayState.bg[3].scrollY = 0x130;
        mapState.scrollX = 0;
        mapState.scrollY = 0x130;
        taskSubStep++;
        if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0) {
            frameCounter.timer = (gameState.active != 0 || gameState.score == 0) ? 0x12c : 0x294;
        } else {
            frameCounter.timer = 0xb4;
        }
        FadeSet(0, 4);
        break;
    case 1:
        if (blendRequest.blendEnabled != 0) {
            return;
        }
        taskSubStep = step + 1;
        break;
    case 2:
        frameCounter.timer--;
        if (frameCounter.timer == 0) {
            taskSubStep = step + 1;
            SoundReq(0x80040000);
            FadeSet(1, 8);
        }
        break;
    case 3:
        if (blendRequest.blendEnabled != 0) {
            return;
        }
        SoundReq(0x80010000);
        ObjWorkPoolClear();
        ObjMoveInit();
        VGroupInit();
        DispReset();
        *(u16 *)0x05000000 = zero;
        mainPaletteBuffer[0] = zero;
        MIi_CpuClearFast(zero, (void *)0x06000000, 0x20000);
        if (gameState.active != 0) {
            Task_Chain(2);
            taskStep = 1;
            gameState.phaseFlags = 0x28;
            GameState_UpdatePhase();
        } else {
            taskSubStep = zero;
            taskStep++;
        }
        break;
    }
    objMoveFunc();
    DrawEntities();
}

// Ranking screen, exit phase machine: 0 starts the message and the fade, 1 waits for the fade, 2 resets the display.
// 0x02055d28 ranking_exit

void ranking_exit(void) {
    u8 msgScreen[0x38];
    u8 *screen;
    u16 msgLines;
    s32 saveResult;

    switch (taskSubStep) {
    case 0:
        CgLoad(0x15);
        SetCgColor(0, 0);
        *(u8 **)((u8 *)rankingStepTable + 0x64) = (u8 *)&KnifeApp_getInstance()->messageTokenizer;
        screen = msgScreen;
        MIi_CpuCopy32(rankingMsgScreenTemplate, screen, 0x38);
        saveResult = Save4Swords(localPlayerIndex);
        if (saveResult == 0) {
            msgScreen[0x12] = 0x23;
            msgLines = knife_MakeMsgScreen(0x7ee, screen);
        } else if ((u32)(saveResult - 3) <= 1) {
            Task_Chain(0xb);
        } else {
            msgScreen[0x12] = 3;
            msgLines = knife_MakeMsgScreen(0x7dc, screen);
        }
        SoundReq(0x79);
        displayState.bg[0].scrollX = 0;
        displayState.bg[0].scrollY = -(0xc0 - (msgLines + 2) * 8) / 2;
        displayState.bg[0].cnt = bgCntTable[0x12];
        displayState.displayFlags |= 0x100;
        FadeSet(0, 8);
        effectState.timer = 0x78;
        taskSubStep++;
        break;
    case 1:
        if (blendRequest.blendEnabled != 0) {
            return;
        }
        effectState.timer--;
        if (effectState.timer != 0) {
            return;
        }
        FadeSet(3, 8);
        taskSubStep++;
        break;
    case 2:
        if (blendRequest.blendEnabled != 0) {
            return;
        }
        DispReset();
        *(u16 *)0x05000000 = 0x6739;
        mainPaletteBuffer[0] = 0x6739;
        Task_Chain(5);
        break;
    }
}

// 0x02055f18 CalcRanking
// Builds the ranking table from the scores, sorts it by score, gives equal scores the same rank and sorts it back
// into player order. 0x02055f18 CalcRanking
void CalcRanking(void) {
    s8 i;
    s8 j;
    u16 rank;
    u8 keyPlayer;
    u8 keyRank;
    u16 keyScore;
    RankingEntry *rk;

    ranking_noop();
    rk = rankingEntries; // local pointer: keeps the table address loads after the call
    for (i = 0; i < gameState.playerCount; i++) {
        rk[i].playerIndex = i;
        rk[i].rank = 0;
        if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0) {
            rk[i].score = gameState.rupees[i];
        } else {
            rk[i].score = gameState.score;
        }
    }

    for (i = 1; i < gameState.playerCount; i++) {
        keyPlayer = rk[i].playerIndex;
        keyRank = rk[i].rank;
        keyScore = rk[i].score;
        j = i - 1;
        while (j >= 0 && rk[j].score < keyScore) {
            rk[j + 1].playerIndex = rk[j].playerIndex;
            rk[j + 1].rank = rk[j].rank;
            rk[j + 1].score = rk[j].score;
            j--;
        }
        rk[j + 1].playerIndex = keyPlayer;
        rk[j + 1].rank = keyRank;
        rk[j + 1].score = keyScore;
    }

    rank = 1;
    for (i = 1; i < gameState.playerCount; i++, rank++) {
        if (rk[i].score == rk[i - 1].score) {
            rk[i].rank = rk[i - 1].rank;
        } else {
            rk[i].rank = rank;
        }
    }

    for (i = 1; i < gameState.playerCount; i++) {
        keyPlayer = rk[i].playerIndex;
        keyRank = rk[i].rank;
        keyScore = rk[i].score;
        j = i - 1;
        while (j >= 0 && ((u8 *)rk)[j * 4] > keyPlayer /* same load as rk[j].playerIndex; written this way so it is not reused by the body */) {
            rk[j + 1].playerIndex = rk[j].playerIndex;
            rk[j + 1].rank = rk[j].rank;
            rk[j + 1].score = rk[j].score;
            j--;
        }
        rk[j + 1].playerIndex = keyPlayer;
        rk[j + 1].rank = keyRank;
        rk[j + 1].score = keyScore;
    }
}

// Ranking table accessors. Address -> name:
//   0x0205610c ranking_getKey (provisional, reads the sort key byte of entry 'index' of rankingEntries)
//   0x0205611c ranking_noop (provisional, empty function)

u8 ranking_getKey(u8 index) {
    return rankingEntryKeys[index * 4];
}

void ranking_noop(void) {
}
