#include "engine/functions.h"
#include "engine/obj_move_func.h"
#include "engine/vblank_request.h"
#include "engine/blend_request.h"
#include "engine/irq.h"
#include "global.h"
#include "engine/misc.h"
#include "engine/task_state.h"
#include "engine/palette_buff.h"
#include "game/keyread.h"
#include "engine/local_player_index.h"
#include "engine/player.h"
#include "game/ranking_player.h"
#include "game/rankingsave.h"
#include "sdk/fx/fx.h"
#include "engine/effect_state.h"
#include "engine/cockpit_state.h"
#include "game/clearbuf.h"
#include "engine/disp_reset.h"
#include "game/ranking.h"
#include "engine/com_work.h"
#include "game/pause_req.h"
#include "actor/object/ranking5.h"
#include "engine/bg_cnt_table.h"
#include "engine/vgroup.h"
#include "engine/display_state.h"
#include "engine/map_state.h"
#include "engine/frame_counter.h"
#include "knife/app/knife_app.h"
#include "knife/comm/msgscrn.h"

// Ranking scene (module ranking): players on the ranking floor, the score page, scrolling and the count down, then the
// awards (hyosyo = commendation): placing the players by rank, saving, and building the ranking table.

void ranking_init(void);

// Height of the step each player stands on: three places for every player count (playerCount * 3 + rank - 1)
static u16 rankingDemoYOffsets[] = {
    0, 0, 0,    // 0 players
    0, 0, 0,    // 1
    48, 48, 48, // 2
    24, 48, 48, // 3
    20, 40, 60, // 4
};
// Message screen of the save result, copied by ranking_exit with the tokenizer filled in
static KnifeMsgScrn rankingMsgScreenTemplate = {
    (u16 *)0x06000000, (u8 *)0x06014800, {0}, 0, 0x3040, 1, 1, 0, 1, 1, 0xf, {1, 0, 0}, 0xd0,
};
// Handlers by taskStep
static VoidFunc rankingStepTable[] = {ranking_init, ranking_calc, ranking_hyosyo, ranking_exit};

// Runs the current step of the ranking scene (rankingStepTable).
void RankingTask(void) {
    rankingStepTable[taskStep]();
}

// Puts the demo Link of every player on the ranking floor (y 0x1d8), spaced by player count, each in its own palette;
// the local player becomes the camera target. Also creates set object 0x0d types 0 and 2 (crystal, rupee plate) for
// each.
void ranking_player_set(void) {
    u8 i;
    Entity *link;
    for (i = 0; i < gameState.playerCount; i++) {
        link = Set56_Create(i);
        link->spriteSettings.draw = 1;
        link->y.HALF.HI = 0x1d8;
        switch (gameState.playerCount) {
            case 2:
                link->x.HALF.HI = (((i + 1) * 10) << 3) + 8;
                break;
            case 3:
                link->x.HALF.HI = ((i * 5 + 10) << 3) + 8;
                break;
            case 4:
                link->x.HALF.HI = ((i * 5 + 7) << 3) + 12;
                break;
        }
        link->spriteSettings.palette = i + 0xc;
        link->spriteSettings.basePalette = link->spriteSettings.palette;
        if (i == localPlayerIndex) {
            mapState.target = link;
        }
        DemoLinkWalkSet(i, 0xff, 0);
        GetSetWork(0xd, 0, i);
        GetSetWork(0xd, 2, i);
    }
}

// Writes value as digits two cells high, from the cell at cells leftwards, with the palette bits.
void ranking_write_rupee(u16 *cells, u32 value, u8 digits, u16 palette) {
    while (digits != 0) {
        u16 digit = value % 10;
        cells[0] = (digit + 0x20) | palette;
        cells[0x20] = (digit + 0x40) | palette;
        value /= 10;
        digits--;
        cells--;
    }
}

// make_cockpit() (0x02055328): draws the ranking scene's HUD page: clears both pages, puts the 2x2 rupee icon at row
// 0x16, column 0x18 and writes the group's score (at most 99999) as five digits next to it.
void make_cockpit(void) {
    u16 *icon;
    u32 score;
    u16 tile;

    cockpitState.redraw = 1;
    cockpitState.bufferIndex = 0;
    MIi_CpuClearFast(0, hudTileMap, 0x1000);
    tile = 0x201c;
    icon = (u16 *)hudTileMap[cockpitState.bufferIndex] + 0x2d8;
    icon[0] = tile;
    score = gameState.score;
    icon[1] = tile + 1;
    icon[0x20] = tile + 2;
    icon[0x21] = tile + 3;
    ranking_write_rupee((u16 *)hudTileMap[cockpitState.bufferIndex] + 0x2de, score >= 99999 ? 99999 : score, 5,
                        0x3000);
    CockpitRequestRedraw();
}

// calc_result() (0x020553d4): computes each player's ranking value, sqrt(score) * player's count / score (score in
// gameState, counts in gameState.rupees), into effectState.rankValues; all four are 0 when the score is 0.
// The wireless and single-cart arms compute the same thing; they are kept apart (the ROM has two copies), the cast
// in the second arm stops mwcc from merging them.
void calc_result(void) {
    u32 root;
    u16 *values = effectState.rankValues;

    if (gameState.score == 0) {
        values[0] = 0;
        values[1] = 0;
        values[2] = 0;
        values[3] = 0;
        return;
    }
    root = (u32)(FX_Sqrt(gameState.score << 12) << 4) >> 16;
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        values[0] = root * gameState.rupees[0] / gameState.score;
        values[1] = root * gameState.rupees[1] / gameState.score;
        values[2] = root * gameState.rupees[2] / gameState.score;
        values[3] = root * gameState.rupees[3] / gameState.score;
    } else {
        values[0] = root * gameState.rupees[0] / (u32)gameState.score;
        values[1] = root * gameState.rupees[1] / (u32)gameState.score;
        values[2] = root * gameState.rupees[2] / (u32)gameState.score;
        values[3] = root * gameState.rupees[3] / (u32)gameState.score;
    }
}

// Once the fade is over, loads the ranking scene: players, score page, result values and layers; then fades in.
void ranking_init(void) {
    if (blendRequest.blendEnabled != 0) {
        return;
    }
    DispReset();
    *(u16 *)0x05000000 = 0x6739;
    mainPaletteBuffer[0] = 0x6739;
    ObjWorkPoolClear();
    ObjMoveInit();
    VGroupInit();
    ClearWorkBuffer();
    MemClearFast(&effectState, 0x28);
    ranking_noop();
    soundReqBlocked = 0;
    if (gameState.stageNo == 5) {
        gameState.themeNo = 0;
        CgLoad(2);
    }
    CgLoad(0x14);
    *(u16 *)0x05000000 = 0x6739;
    mainPaletteBuffer[0] = 0x6739;
    DataLoad(1);
    DataLoad(0x23);
    DataLoad(gameState.playerCount + 0x22);
    ranking_player_set();
    make_cockpit();
    calc_result();
    CalcRanking();
    ComRequest(5);
    displayState.blendCnt = 0x3f40;
    displayState.blendAlpha = 0x720 - 0x14;
    displayState.bg[0].cnt = 0x54;
    displayState.bg[2].cnt = 0x844a;
    displayState.bg[3].cnt = 0x864b;
    displayState.bg[0].scrollX = 0;
    displayState.bg[0].scrollY = 0;
    displayState.bg[2].scrollX = 0;
    displayState.bg[2].scrollY = 0x140;
    displayState.bg[3].scrollX = 0;
    displayState.bg[3].scrollY = 0x140;
    mapState.scrollX = 0;
    mapState.scrollY = 0x140;
    displayState.displayFlags = 0x1d40;
    effectState.removeFlag = 0;
    FadeSet(2, 4);
    taskStep++;
}

// Moves the camera one pixel per frame toward the target (kept within 0 to 0x140) and scrolls the two backgrounds with
// it.
void ranking_scroll(void) {
    s32 wanted;
    s16 cameraX;

    if (mapState.target == 0) {
        return;
    }
    wanted = (s16)(mapState.target->y.HALF.HI - 0x60);
    if (wanted < 0) {
        wanted = 0;
    }
    if (wanted > 0x140) {
        wanted = 0x140;
    }
    cameraX = mapState.scrollY;
    if (cameraX != wanted) {
        if (cameraX < wanted) {
            wanted = cameraX + 1;
        } else {
            wanted = cameraX - 1;
        }
        mapState.scrollY = wanted;
    }
    displayState.bg[3].scrollY = mapState.scrollY;
    displayState.bg[2].scrollY = displayState.bg[3].scrollY;
}

// ranking_calc() (0x020556c0): runs the ranking scene: counts every player's score bar down (moving the player entity
// up with it), marks the players whose result is shown, then waits and fades out.
void ranking_calc(void) {
    u8 i;
    u16 *rank = effectState.rankValues;
    u8 step;

    objMoveFunc();
    ranking_scroll();
    DrawEntities();
    step = taskSubStep;
    switch (step) {
    case 0:
        if (blendRequest.blendEnabled != 0) {
            break;
        }
        taskSubStep = ++step;
        effectState.playerFlags = 0;
        effectState.finishedCount = 0;
        SoundReq(0x195);
        // fall through
    case 1:
        if ((frameState.frameCount & 0xf) == 0) {
            SoundReq(8);
        }
        for (i = 0; i < gameState.playerCount; i++) {
            if (rank[i] != 0) {
                if (playerWork[i].entity->y.HALF.HI <= -0x10) {
                    rank[i] = 0;
                } else {
                    playerWork[i].entity->y.HALF.HI--;
                    rank[i]--;
                }
            } else if (!(effectState.playerFlags & (1 << i))) {
                effectState.playerFlags |= 1 << i;
                effectState.finishedCount++;
                SoundReq(9);
                playerWork[i].state = 2;
            }
        }
        if (effectState.finishedCount == gameState.playerCount) {
            taskSubStep++;
            effectState.timer = 0xb4;
            SoundReq(0x196);
        }
        break;
    case 2:
        effectState.timer--;
        if (effectState.timer != 0) {
            break;
        }
        taskSubStep = step + 1;
        FadeSet(1, 8);
        break;
    case 3:
        if (blendRequest.blendEnabled != 0) {
            break;
        }
        taskStep++;
        taskSubStep = 0;
        break;
    }
}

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

// By taskSubStep: saves the game and shows the result message for 0x78 frames, then returns to the stage select.
void ranking_exit(void) {
    u8 msgScreen[0x38];
    u8 *screen;
    u16 msgLines;
    s32 saveResult;

    switch (taskSubStep) {
    case 0:
        CgLoad(0x15);
        SetCgColor(0, 0);
        rankingMsgScreenTemplate.appWork = &KnifeApp_getInstance()->messageTokenizer;
        screen = msgScreen;
        MIi_CpuCopy32(&rankingMsgScreenTemplate, screen, 0x38);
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

// Builds the ranking table from the scores, sorts it by score, gives equal scores the same rank and sorts it back
// into player order.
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

// Returns the rank (0 is first) of entry index of the ranking table. (Provisional name.)
u8 ranking_getKey(u8 index) {
    return rankingEntryKeys[index * 4];
}

// Empty; CalcRanking and ranking_init call it. (Provisional name.)
void ranking_noop(void) {
}
