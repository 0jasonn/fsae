#include "engine/functions.h"
#include "engine/data_0212c564.h"
#include "engine/vblank_request.h"
#include "engine/blend_request.h"
#include "engine/irq.h"
#include "global.h"
#include "engine/misc.h"
#include "engine/data_0212c500.h"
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

// Ranking: RankingTask, ranking_player_set, ranking_write_rupee, make_cockpit, calc_result, ranking_init,
// ranking_scroll, ranking_calc.

extern u8 data_0212c4b8;
extern u8 data_0212c4d4;
extern u16 data_0212c520;

extern u16 scrollArgs[];
extern u8 objAffineSetAlt[];
extern u8 data_0212c4e4;
extern u16 data_0212c510;
extern Entity *data_0212c534;
extern u16 playerKeysPrev[];
extern u8 plScratchBuffer[];
extern const EntityFunc entityDispatchTable[];

extern const u32 data_021186e4[];

extern const s8 *const data_0211525c[];

extern const VoidFunc rankingStepTable[];

void RankingTask(void) {
    rankingStepTable[data_0212c500]();
}

// ranking_player_set (0x02055194): puts the demo Link of every player on the ranking floor row (y 0x1d8) and
// spaces them by player count; each gets a colour (palette 0xc + index) and the local player becomes the camera
// target. Then the walk animation and the two set objects (type 0xd, kinds 0 and 2) of the player are created.
void ranking_player_set(void) {
    u8 i;
    Entity *link;
    for (i = 0; i < gameState.playerCount; i++) {
        link = func_02072554(i);
        link->spriteSettings.b0 = 1;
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
        link->spriteSettings.b16 = i + 0xc;
        link->spriteSettings.b20 = link->spriteSettings.b16;
        if (i == localPlayerIndex) {
            mapState.target = link;
        }
        DemoLinkWalkSet(i, 0xff, 0);
        GetSetWork(0xd, 0, i);
        GetSetWork(0xd, 2, i);
    }
}

// Rupee digits. Address -> name:
//   0x020552c0 ranking_write_rupee (original name, matches)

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
    MIi_CpuClearFast(0, data_021361a0, 0x1000);
    tile = 0x201c;
    icon = (u16 *)data_021361a0[cockpitState.bufferIndex] + 0x2d8;
    icon[0] = tile;
    score = gameState.score;
    icon[1] = tile + 1;
    icon[0x20] = tile + 2;
    icon[0x21] = tile + 3;
    ranking_write_rupee((u16 *)data_021361a0[cockpitState.bufferIndex] + 0x2de, score >= 99999 ? 99999 : score, 5,
                        0x3000);
    func_02026774();
}

// calc_result() (0x020553d4): computes each player's ranking value, sqrt(score) * player's count / score (score in
// gameState, counts in gameState.playerCounters), into effectState.rankValues; all four are 0 when the score is 0.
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
        values[0] = root * gameState.playerCounters[0] / gameState.score;
        values[1] = root * gameState.playerCounters[1] / gameState.score;
        values[2] = root * gameState.playerCounters[2] / gameState.score;
        values[3] = root * gameState.playerCounters[3] / gameState.score;
    } else {
        values[0] = root * gameState.playerCounters[0] / (u32)gameState.score;
        values[1] = root * gameState.playerCounters[1] / (u32)gameState.score;
        values[2] = root * gameState.playerCounters[2] / (u32)gameState.score;
        values[3] = root * gameState.playerCounters[3] / (u32)gameState.score;
    }
}

// Ranking screen scroll and init. Address -> name (original names):
//   0x02055650 ranking_scroll (matches)
//   0x020554c8 ranking_init (matches)

void ranking_init(void) {
    if (blendRequest.blendEnabled != 0) {
        return;
    }
    DispReset();
    *(u16 *)0x05000000 = 0x6739;
    data_021355a0[0] = 0x6739;
    ObjWorkPoolClear();
    ObjMoveInit();
    VGroupInit();
    ClearWorkBuffer();
    MemClearFast(&effectState, 0x28);
    ranking_noop();
    data_0212c4f8 = 0;
    if (gameState.unk_01 == 5) {
        gameState.unk_8e = 0;
        CgLoad(2);
    }
    CgLoad(0x14);
    *(u16 *)0x05000000 = 0x6739;
    data_021355a0[0] = 0x6739;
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
    data_0212c500++;
}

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

    data_0212c564();
    ranking_scroll();
    func_020830ec();
    step = data_0212c4dc;
    switch (step) {
    case 0:
        if (blendRequest.blendEnabled != 0) {
            break;
        }
        data_0212c4dc = ++step;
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
            data_0212c4dc++;
            effectState.timer = 0xb4;
            SoundReq(0x196);
        }
        break;
    case 2:
        effectState.timer--;
        if (effectState.timer != 0) {
            break;
        }
        data_0212c4dc = step + 1;
        FadeSet(1, 8);
        break;
    case 3:
        if (blendRequest.blendEnabled != 0) {
            break;
        }
        data_0212c500++;
        data_0212c4dc = 0;
        break;
    }
}
