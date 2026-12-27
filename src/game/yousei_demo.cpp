#include "engine/functions.h"
#include "global.h"
#include "engine/player.h"
#include "game/yousei.h"
#include "actor/object/zeldafade.h"
#include "engine/display_state.h"
#include "engine/effect_state.h"
#include "engine/task_state.h"
#include "engine/message_request.h"
#include "game/rupeelevel.h"
#include "engine/disp_reset.h"
#include "engine/blend_request.h"
#include "game/rank_api.h"
#include "game/clearkey.h"
#include "engine/em12_type_masks.h"
#include "engine/palette_buff.h"

// Yousei (fairy) demo: yousei_fade, yousei_msgFinishWait, getRupeeLevel, rupee_error, yousei_demo, goto_nextdemo,
// yousei_exit, yousei_end.

// Yousei demo fade, 0x02081f14 to 0x02082054.
//   yousei_fade (0x02081f14): step 0 counts effectState.timer down, then starts the fade and moves to step 1;
//   step 1 waits for ZeldaFadeFlagGet, bumps the demo step, sets every player to state 3 and finishes the fade.
//   yousei_msgFinishWait (0x02082008): 1 while any player's message window (bit 12 of playerKeysPrev) is open.

extern u16 playerKeysPrev[];

// Fairy demo: after effectState.timer runs out, runs a ZeldaFade, then sets the state of the players to 3 and goes to
// the next step.
void yousei_fade(void) {
    u8 i;

    switch (taskSubStep) {
    case 0:
        effectState.timer = effectState.timer - 1;
        if (effectState.timer != 0) {
            return;
        }
        displayState.blendCnt = 0x3f40;
        displayState.blendAlpha = 0x70c;
        ZeldaFadeSet(NULL, 1);
        displayState.displayFlags = displayState.displayFlags | 0x1700;
        taskSubStep = taskSubStep + 1;
        return;
    case 1:
        if (ZeldaFadeFlagGet() == 0) {
            return;
        }
        taskStep = taskStep + 1;
        taskSubStep = 0;
        for (i = 0; i < gameState.playerCount; i++) {
            playerWork[i].state = 3;
        }
        ZeldaFadeFinish();
        return;
    }
}

// Returns 1 while bit 0x1000 is set in the previous keys of any player, else 0.
int yousei_msgFinishWait(void) {
    u8 i;

    for (i = 0; i < gameState.playerCount; i++) {
        if (playerKeysPrev[i] & 0x1000) {
            return 1;
        }
    }
    return 0;
}

// Rupee level and the error message, 0x02082054 to 0x020820cc.
//   getRupeeLevel (0x02082054): maps the rupee count (game state word at +8) to a level 0 to 3.
//   rupee_error (0x02082094): requests the message, sets the two display bytes of messageRequest, then goto_nextdemo.

// Returns 0 to 3 for the score: below 1000, below 3000, below 5000, or more.
u32 getRupeeLevel(void) {
    u32 rupees;

    rupees = gameState.score;
    if (rupees < 1000) {
        return 0;
    }
    if (rupees < 0xbb8) {
        return 1;
    }
    if (rupees < 0x1388) {
        return 2;
    }
    return 3;
}

// Requests the message, sets its origin and draw bits and goes to demo step 3.
void rupee_error(u16 message) {
    MessageRequest(message);
    messageRequest.originBits = (messageRequest.originBits & ~0x1f) | 1;
    messageRequest.drawFlags = (messageRequest.drawFlags & ~0x1f) | 0xe;
    goto_nextdemo();
}

extern const u16 fairyDemoMessageByStage[]; // message ids of the fairy demo, indexed by gameState.stageNo

// yousei_demo, 0x020820cc. Fairy demo after the stage: taskSubStep waits for the fairy, checks the
// rupee level and the clear keys of every player, and requests the matching message.
void yousei_demo(void) {
    u8 i;
    switch (taskSubStep) {
    case 0:
        if (playerWork[0].entity->action != 2) {
            return;
        }
        taskSubStep++;
        effectState.timer = 0x5a;
        em12_typeMasks[0] |= 0x10;
        break;
    case 1: {
        u16 message;
        if ((em12_typeMasks[0] & 0x20) == 0) {
            return;
        }
        effectState.timer = effectState.timer - 1;
        if (effectState.timer != 0) {
            return;
        }
        message = fairyDemoMessageByStage[gameState.stageNo];
        if (allPlayersClearedDifficulty2() != 0) {
            message += 0x32;
        }
        MessageRequest(message);
        messageRequest.originBits = (messageRequest.originBits & ~0x1f) | 1;
        messageRequest.drawFlags = (messageRequest.drawFlags & ~0x1f) | 0xe;
        messageRequest.param = gameState.score;
        taskSubStep++;
        break;
    }
    case 2:
        if ((messageRequest.phase & 0x7f) != 6) {
            return;
        }
        Status_ArmIfEnabled();
        taskSubStep++;
        break;
    case 3:
        if (yousei_msgFinishWait() != 0) {
            return;
        }
        if (getRupeeLevel() == 0) {
            u16 message = 0x131;
            if (allPlayersClearedDifficulty2() != 0) {
                message += 0x32;
            }
            rupee_error(message);
            return;
        }
        switch (gameState.level) {
        case 0:
        case 1:
            if (ClearKeyCheck() >= 1) {
                for (i = 0; i < gameState.playerCount; i++) {
                    if ((gameState.slots[i].flags & 0x200) == 0) {
                        rupee_error(0x137);
                        return;
                    }
                }
            }
            break;
        case 2:
            if (ClearKeyCheck() >= 2) {
                u8 i;
                for (i = 0; i < gameState.playerCount; i++) {
                    if ((gameState.slots[i].flags & 0x800000) == 0) {
                        rupee_error(0x137);
                        return;
                    }
                }
            }
            if (getRupeeLevel() < 2) {
                rupee_error(0x13c);
                return;
            }
            break;
        case 3:
            if (ClearKeyCheck() == 3) {
                u16 message = 0x13d;
                if (allPlayersClearedDifficulty2() != 0) {
                    message += 0x32;
                }
                rupee_error(message);
                return;
            }
            if (getRupeeLevel() < 3) {
                rupee_error(0x13c);
                return;
            }
            break;
        }
        effectState.progress = ClearKeyCheck();
        ClearKeyUpdate(gameState.level);
        MessageRequest(RankCheck() + 0x131);
        messageRequest.originBits = (messageRequest.originBits & ~0x1f) | 1;
        messageRequest.drawFlags = (messageRequest.drawFlags & ~0x1f) | 0xe;
        taskSubStep++;
        break;
    case 4:
        if ((messageRequest.phase & 0x7f) != 6) {
            return;
        }
        Status_ArmIfEnabled();
        taskSubStep++;
        break;
    case 5:
        if (yousei_msgFinishWait() != 0) {
            return;
        }
        em12_typeMasks[0] |= 0x40;
        if ((em12_typeMasks[0] & 0x80) == 0) {
            return;
        }
        SoundReq(0x216);
        SoundReq(0xf);
        for (i = 0; i < gameState.playerCount; i++) {
            playerWork[i].state = 4;
            playerWork[i].stateTimer = 0x78;
        }
        taskSubStep++;
        break;
    case 6:
        if (playerWork[0].entity->action != 2) {
            return;
        }
        em12_typeMasks[0] |= 0x100;
        taskSubStep++;
        effectState.timer = 0x3c;
        break;
    case 7: {
        u16 message;
        effectState.timer = effectState.timer - 1;
        if (effectState.timer != 0) {
            return;
        }
        switch (gameState.level) {
        case 1:
            message = ClearKeyCheck() < 1 ? 0x135 : 0x136;
            break;
        case 2:
            message = ClearKeyCheck() < 2 ? 0x138 : 0x139;
            break;
        case 3:
            if (effectState.progress == 3) {
                message = 0x13d;
                if (allPlayersClearedDifficulty2() != 0) {
                    message += 0x32;
                }
            } else {
                message = ClearKeyCheck() < 3 ? 0x13a : 0x13b;
            }
            break;
        }
        MessageRequest(message);
        messageRequest.originBits = (messageRequest.originBits & ~0x1f) | 1;
        messageRequest.drawFlags = (messageRequest.drawFlags & ~0x1f) | 0xe;
        goto_nextdemo();
        break;
    }
    }
}

// yousei demo, from 0x02082598: goto_nextdemo sets the demo step to 3 and clears taskSubStep.

// Goes to demo step 3.
void goto_nextdemo(void) {
    taskStep = 3;
    taskSubStep = 0;
}

// Yousei demo exit and end, 0x020825bc to 0x020826b0.
//   yousei_exit (0x020825bc): three steps. Waits for the fade (messageRequest low bits == 6), then a message, then
//   sets the demo step to 4 and starts the fades and sounds.
//   yousei_end (0x0208265c): clears the backdrop colour, resets the object and text pools and jumps to task 6.

// Waits for the message and then yousei_msgFinishWait, and goes to step 4 with a fade and sound (one more when all
// players cleared difficulty 2).
void yousei_exit(void) {
    switch (taskSubStep) {
    case 0:
        if ((messageRequest.phase & 0x7f) == 6) {
            Status_ArmIfEnabled();
            taskSubStep = taskSubStep + 1;
        }
        break;
    case 1:
        if (yousei_msgFinishWait() == 0) {
            taskStep = 4;
            FadeSet(3, 2);
            SoundReq(2 + 0x210);
            if (allPlayersClearedDifficulty2() != 0) {
                SoundReq(3 + 0x238);
            }
        }
        break;
    }
}

// Once blending is off, resets the display, objects, messages and telop and chains to task 6.
void yousei_end(void) {
    if (blendRequest.blendEnabled != 0) {
        return;
    }
    DispReset();
    *(u16 *)0x5000000 = 0x6739;
    mainPaletteBuffer[0] = 0x6739;
    ObjWorkPoolClear();
    ObjMoveInit();
    MessageInitialize();
    TelopInitialize();
    Task_Chain(6);
}
