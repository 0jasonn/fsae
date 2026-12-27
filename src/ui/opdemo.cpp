#include "engine/functions.h"
#include "sdk/gx/gx.h"
#include "engine/misc.h"
#include "engine/effect_state.h"
#include "engine/message_request.h"
#include "engine/blend_request.h"
#include "engine/scene_slot.h"
#include "ui/opdemo.h"
#include "global.h"
#include "engine/irq.h"
#include "game/scene.h"
#include "engine/task_state.h"
#include "engine/obj_move_func.h"

// The scenes of the opening demo, run by op_demo from openingSceneTable, with the fairy, scroll and title helpers.

// scene_00() (0x0205114c, op_scene_00): the opening's first scene: the fairy and Link enter, the dialog lines are
// requested one after the other (each waits for the message window and arms the status display), then the NPC script runs
// and the scene fades out.
void op_scene_00(void) {
    Entity *e;

    switch (effectState.phase) {
    case 0:
        GX_DispOn();
        if (blendRequest.blendEnabled != 0) {
            return;
        }
        e = Set56_Create(0);
        e->spriteSettings.draw = 1;
        e->x.HALF.HI = 0x70;
        e->y.HALF.HI = 0x1a0;
        e->animationState = 0;
        e->spriteSettings.oamPriority = 2;
        e->groundFxOffsetY = 3;
        e->drawFlags.shadowMode = 1;
        GetNPC(0x5d, 0, 0);
        e = npcWorks[0].entity;
        e->x.HALF.HI = 0x90;
        e->y.HALF.HI = 0x198;
        effectState.phase++;
        return;
    case 1:
        if (effectState.stepTimer != 0) {
            return;
        }
        DemoLinkWalkSet(0, 0x68, 0);
        npcWorks[0].scriptArg = 2;
        npcWorks[0].dirArg = 0xe0;
        npcWorks[0].unk_06 = 0;
        npcWorks[0].entity->animationState = 0;
        npcWorks[0].entity->speed = 0x80;
        effectState.phase++;
        return;
    case 2:
        if (npcWorks[0].waitFlag == 0) {
            effectState.timer = 0x3c;
            effectState.phase++;
        }
        return;
    case 3:
        if (effectState.fadeActive == 0) {
            return;
        }
        if (effectState.timer == 8) {
            npcWorks[0].entity->animationState = 6;
        }
        effectState.timer--;
        if (effectState.timer != 0) {
            return;
        }
        MessageRequest(1);
        messageRequest.originBits = (messageRequest.originBits & ~0x1f) | 1;
        messageRequest.drawFlags = (messageRequest.drawFlags & ~0x1f) | 0x10;
        npcWorks[0].entity->animationState = 4;
        effectState.phase++;
        return;
    case 4:
        if ((messageRequest.phase & 0x7f) != 6) {
            return;
        }
        Status_ArmIfEnabled();
        effectState.phase++;
        DemoLinkWalkSet(0, 0x10, 0);
        effectState.timer = 0x10;
        return;
    case 5:
        effectState.timer--;
        if (effectState.timer == 0) {
            effectState.phase++;
        }
        return;
    case 6:
        effectState.timer = 0x3c;
        effectState.phase++;
        npcWorks[0].entity->animationState = 6;
        playerWork[0].entity->animationState = 2;
        MessageRequest(2);
        messageRequest.originBits = (messageRequest.originBits & ~0x1f) | 1;
        messageRequest.drawFlags = (messageRequest.drawFlags & ~0x1f) | 0x10;
        return;
    case 7:
        if ((messageRequest.phase & 0x7f) != 6) {
            return;
        }
        Status_ArmIfEnabled();
        effectState.phase++;
        effectState.timer = 0x10;
        return;
    case 8:
        effectState.timer--;
        if (effectState.timer != 0) {
            return;
        }
        MessageRequest(3);
        messageRequest.originBits = (messageRequest.originBits & ~0x1f) | 1;
        messageRequest.drawFlags = (messageRequest.drawFlags & ~0x1f) | 0x10;
        SoundReq(0x80040008);
        effectState.phase++;
        return;
    case 9:
        if ((messageRequest.phase & 0x7f) != 6) {
            return;
        }
        Status_ArmIfEnabled();
        effectState.phase++;
        DemoLinkWalkSet(0, 0x10, 0);
        playerWork[0].state = 8;
        playerWork[0].entity->animationState = 0;
        ScriptJump(&npcWorks[0], opdemoScript);
        return;
    case 10:
        if (ScriptMove(&npcWorks[0]) == 0) {
            return;
        }
        effectState.phase = 0;
        taskSubStep++;
        blendRequest.blendColor = 0;
        blendRequest.resetValue = 0x20fff0;
        PaletteFade_ClearBufferFlag();
        return;
    }
}

// Second opening scene: the mist darkens, the characters look around, an object drops in, the view scrolls up, three
// white flashes follow, then a message, and the view scrolls down into the next scene.
void op_scene_01(void) {
    switch (effectState.phase) {
        case 0:
            if ((frameState.frameCount & 0x1f) != 0) {
                return;
            }
            if (effectState.fadeStep < 7) {
                effectState.fadeStep++;
                return;
            }
            effectState.phase++;
            effectState.timer = 0x78;
            SoundReq(0x203);
            return;
        case 1:
            if ((frameState.frameCount & 0xf) == 0) {
                npcWorks[0].entity->animationState = (u8)((Random() & 3) << 1);
                playerWork[0].entity->animationState = (u8)((Random() & 3) << 1);
            }
            effectState.timer = effectState.timer - 1;
            if (effectState.timer == 0) {
                Entity *spawned;
                effectState.phase++;
                SoundReq(0x1ae);
                spawned = GetSetWork(0x62, 0, 0);
                spawned->x.HALF.HI = 0xa0;
                spawned->y.HALF.HI = 4;
            }
            return;
        case 2:
            if (npcWorks[0].entity != NULL && (frameState.frameCount & 0xf) == 0) {
                npcWorks[0].entity->animationState = (u8)((Random() & 3) << 1);
                playerWork[0].entity->animationState = (u8)((Random() & 3) << 1);
            }
            if (effectState.subState == 1) {
                PutNPC(0);
                effectState.subState = 0;
                return;
            }
            if (effectState.subState != 2) {
                return;
            }
            {
                Entity *spawned = GetSetWork(0x5a, 1, 0x14);
                spawned->x.HALF.HI = playerWork[0].entity->x.HALF.HI - 8;
                spawned->y.HALF.HI = playerWork[0].entity->y.HALF.HI - 0x10;
            }
            effectState.phase++;
            effectState.timer = 0x3c;
            DemoLinkWalkSet(0, 0x10, 0x10);
            playerWork[0].entity->animationState = 0;
            return;
        case 3:
            effectState.timer = effectState.timer - 1;
            if (effectState.timer == 0) {
                effectState.phase++;
            }
            return;
        case 4:
            if (mapState.scrollY > 0x10) {
                mapState.scrollY -= 8;
                displayState.bg[3].scrollY = mapState.scrollY;
                displayState.bg[2].scrollY = displayState.bg[3].scrollY;
                return;
            }
            mapState.scrollY = 0x10;
            displayState.bg[3].scrollY = 0x10;
            effectState.phase++;
            effectState.timer = 0x28;
            displayState.bg[2].scrollY = 0x10;
            SoundReq(0x1af);
            return;
        case 5:
            effectState.timer = effectState.timer - 1;
            if (effectState.timer == 0) {
                gufu_flash();
            }
            return;
        case 6:
            effectState.timer = effectState.timer - 1;
            if (effectState.timer == 0) {
                gufu_flash();
            }
            return;
        case 7:
            effectState.timer = effectState.timer - 1;
            if (effectState.timer == 0) {
                gufu_flash();
            }
            return;
        case 8:
            if (blendRequest.blendEnabled != 0) {
                return;
            }
            blendRequest.blendColor = 0;
            blendRequest.resetValue = 0x20fff0;
            PaletteFade_ClearBufferFlag();
            if ((frameState.frameCount & 7) != 0) {
                return;
            }
            if (effectState.fadeStep < 7) {
                effectState.fadeStep++;
                return;
            }
            effectState.phase++;
            MessageRequest(4);
            messageRequest.originBits = (messageRequest.originBits & ~0x1f) | 1;
            messageRequest.drawFlags = (messageRequest.drawFlags & ~0x1f) | 0x10;
            return;
        case 9:
            if ((messageRequest.phase & 0x7f) != 6) {
                return;
            }
            Status_ArmIfEnabled();
            effectState.phase++;
            effectState.sceneFlag = 1;
            SoundReq(0x1fa);
            return;
        case 10:
            opdemo_scroll();
            return;
        case 11:
            if ((frameState.frameCount & 1) == 0) {
                return;
            }
            if (mapState.scrollY < 0x88) {
                mapState.scrollY++;
                displayState.bg[3].scrollY = mapState.scrollY;
                displayState.bg[2].scrollY = displayState.bg[3].scrollY;
            } else {
                mapState.scrollY = 0x88;
                taskSubStep++;
                effectState.phase = 4;
                effectState.timer = 0x28;
            }
            return;
        default:
            return;
    }
}

// White flash with its sound, then on to the next step of the scene after 20 frames.
void gufu_flash(void) {
    effectState.timer = 0x14;
    effectState.phase++;
    effectState.fadeStep = 0;
    blendRequest.resetValue = -1;
    PaletteFade_ClearBufferFlag();
    FadeSet(2, 8);
    SoundReq(0x1f9);
}

// gufu_scene_02 (0x02051994): opening scene 2 (the Gufu / fairy dialog): waits, asks for the two messages, arms the
// status display and fades out into the next scene.
void gufu_scene_02(void) {
    switch (effectState.phase) {
    case 4:
        effectState.timer--;
        if (effectState.timer != 0) {
            return;
        }
        MessageRequest(5);
        messageRequest.originBits = (messageRequest.originBits & ~0x1f) | 1;
        messageRequest.drawFlags = (messageRequest.drawFlags & ~0x1f) | 0x10;
        effectState.phase++;
        return;
    case 5:
        if ((messageRequest.phase & 0x7f) != 6) {
            return;
        }
        Status_ArmIfEnabled();
        effectState.phase++;
        effectState.timer = 0x3c;
        effectState.sceneFlag = 2;
        return;
    case 6:
        effectState.timer--;
        if (effectState.timer != 0) {
            return;
        }
        MessageRequest(6);
        messageRequest.originBits = (messageRequest.originBits & ~0x1f) | 1;
        messageRequest.drawFlags = (messageRequest.drawFlags & ~0x1f) | 0x10;
        effectState.phase++;
        return;
    case 7:
        if ((messageRequest.phase & 0x7f) != 6) {
            return;
        }
        Status_ArmIfEnabled();
        effectState.sceneFlag = 3;
        effectState.phase++;
        SoundReq(0x203);
        return;
    case 8:
        if (effectState.sceneFlag != 0) {
            return;
        }
        effectState.phase = 0;
        taskSubStep++;
        effectState.timer = 0x1e;
        return;
    }
}

// Fourth opening scene: waits, scrolls with the player, spawns an effect, fades down and asks the message box to close.
void scene_03(void) {
    switch (effectState.phase) {
        case 0:
            effectState.timer = effectState.timer - 1;
            if (effectState.timer == 0) {
                effectState.phase++;
                effectState.sceneFlag = 4;
            }
            break;
        case 1:
            mapState.target = playerWork[0].entity;
            effectState.timer = 0x78;
            break;
        case 2:
            opdemo_scroll();
            effectState.timer = effectState.timer - 1;
            if (effectState.timer != 0) {
                return;
            }
            effectState.phase++;
            effectState.sceneFlag = 5;
            {
                Entity *fx = GetSetWork(0x5a, 1, 0x14);
                fx->x.HALF.HI = playerWork[0].entity->x.HALF.HI - 8;
                fx->y.HALF.HI = playerWork[0].entity->y.HALF.HI - 8;
            }
            DemoLinkWalkSet(0, 8, 8);
            playerWork[0].state = 8;
            break;
        case 3:
            opdemo_scroll();
            effectState.timer = 0xb4;
            break;
        case 4:
            effectState.timer = effectState.timer - 1;
            if (effectState.timer == 0) {
                effectState.phase++;
            }
            break;
        case 5:
            if ((frameState.frameCount & 3) != 0) {
                return;
            }
            if (effectState.fadeStep < 0x10) {
                blendRequest.resetValue = -1;
                effectState.fadeStep++;
                return;
            }
            effectState.phase++;
            effectState.timer = 0x5a;
            Status_ArmIfEnabled();
            SoundReq(0x80040000);
            break;
        case 6: {
            u8 counter;
            effectState.timer = effectState.timer - 1;
            if (effectState.timer != 0) {
                return;
            }
            counter = taskSubStep;
            taskSubStep = counter + 1;
            effectState.phase = 0;
        }
        default:
            break;
    }
}

// Closes the shown message; once it is gone and the timer has run out, goes to the next step and has the fairy in slot
// say message effectId. Returns 1 then, 0 while waiting.
int fairy_talkmove(u8 slot, u16 effectId) {
    u8 mode = messageRequest.phase & 0x7f;
    if (mode == 6) {
        Status_ArmIfEnabled();
    }
    mode = messageRequest.phase & 0x7f;
    if (mode == 0) {
        effectState.activeSlot = 0xff;
        effectState.timer = effectState.timer - 1;
        if (effectState.timer == 0) {
            effectState.phase++;
            effectState.timer = 0x1e;
            fairy_talkset(slot, effectId);
            return 1;
        }
    }
    return 0;
}

// Fifth opening scene: the mist clears, three fairies appear, the view scrolls down and the fairies move and talk in
// turn.
void scene_04(void) {
    switch (effectState.phase) {
        case 0:
            mapState.scrollY = 0x10;
            displayState.bg[3].scrollY = 0x10;
            displayState.bg[2].scrollY = 0x10;
            SoundReq(0x800b01ad);
            effectState.phase++;
            return;
        case 1:
            if ((frameState.frameCount & 0x1f) != 0) {
                return;
            }
            effectState.fadeStep--;
            if (effectState.fadeStep != 0) {
                return;
            }
            effectState.phase++;
            effectState.timer = 0x78;
            npcWorks[0].entity = GetSetWork(0x5a, 0, 0);
            npcWorks[1].entity = GetSetWork(0x5a, 0, 1);
            npcWorks[2].entity = GetSetWork(0x5a, 0, 2);
            SoundReq(0x201);
            return;
        case 2:
            effectState.timer = effectState.timer - 1;
            if (effectState.timer != 0) {
                return;
            }
            MessageRequest(8);
            messageRequest.originBits = (messageRequest.originBits & ~0x1f) | 1;
            messageRequest.drawFlags = (messageRequest.drawFlags & ~0x1f) | 0x10;
            effectState.phase++;
            return;
        case 3:
            if ((frameState.frameCount & 1) == 0) {
                return;
            }
            mapState.scrollY++;
            displayState.bg[3].scrollY = mapState.scrollY;
            displayState.bg[2].scrollY = displayState.bg[3].scrollY;
            if (mapState.scrollY < 0x88) {
                return;
            }
            MessageRequest(9);
            messageRequest.originBits = (messageRequest.originBits & ~0x1f) | 1;
            messageRequest.drawFlags = (messageRequest.drawFlags & ~0x1f) | 0x10;
            effectState.phase++;
            return;
        case 4:
            if ((frameState.frameCount & 1) == 0) {
                return;
            }
            mapState.scrollY++;
            displayState.bg[3].scrollY = mapState.scrollY;
            displayState.bg[2].scrollY = displayState.bg[3].scrollY;
            if (mapState.scrollY < 0xa0) {
                return;
            }
            effectState.phase++;
            effectState.timer = 0x1e;
            fairy_set(1, 0, 0x78);
            return;
        case 5:
            effectState.timer = effectState.timer - 1;
            if (effectState.timer != 0) {
                return;
            }
            effectState.phase++;
            effectState.timer = 0x1e;
            fairy_set(0, 1, 0x78);
            return;
        case 6:
            effectState.timer = effectState.timer - 1;
            if (effectState.timer != 0) {
                return;
            }
            effectState.phase++;
            effectState.timer = 0xb4;
            fairy_set(2, 2, 0x78);
            return;
        case 7:
            if (effectState.timer == 0x3c) {
                Status_ArmIfEnabled();
            }
            effectState.timer = effectState.timer - 1;
            if (effectState.timer != 0) {
                return;
            }
            effectState.phase++;
            effectState.timer = 0x3c;
            playerWork[0].state = 0xa;
            return;
        case 8:
            if (effectState.timer == 0x1e) {
                playerWork[0].entity->animationState = 0;
            }
            effectState.timer = effectState.timer - 1;
            if (effectState.timer != 0) {
                return;
            }
            effectState.phase++;
            effectState.timer = 0x1e;
            fairy_talkset(0, 0xa);
            return;
        case 9:
            fairy_talkmove(1, 0xb);
            return;
        case 10:
            fairy_talkmove(2, 0xc);
            return;
        case 11:
            fairy_talkmove(0, 0xd);
            return;
        case 12:
            if ((messageRequest.phase & 0x7f) != 6) {
                return;
            }
            Status_ArmIfEnabled();
            effectState.activeSlot = 0xff;
            playerWork[0].state = 0xb;
            fairy_set(0, 3, 0x3c);
            fairy_set(1, 4, 0x3c);
            fairy_set(2, 5, 0x3c);
            SoundReq(0x201);
            effectState.phase++;
            return;
        case 13:
            opdemo_scroll();
            if ((demoEventFlags & 4) == 0) {
                return;
            }
            effectState.phase = 0;
            effectState.timer = 0x78;
            taskSubStep++;
            return;
        default:
            return;
    }
}

// Moves the four players to their target positions over 0x78 frames and plays sound 0x205 (bunshin = a second self).
void bunshin_set(void) {
    u8 i;
    demoEventFlags |= 8;
    i = 0;
    do {
        ObjAnimMoveSet(playerWork[i].entity, opdemoPlayerTargets[i], 0x78);
        i++;
    } while (i < 4);
    SoundReq(0x205);
}

// Sixth opening scene: the other three Links appear, they split apart, the fairies talk, the view scrolls up and the
// opening goes on to the title step.
void scene_05(void) {
    switch (effectState.phase) {
        case 0:
            effectState.timer = effectState.timer - 1;
            if (effectState.timer != 0) {
                return;
            }
            effectState.phase++;
            Set56_Create(1);
            Set56_Create(2);
            Set56_Create(3);
            playerWork[1].state = 0xb;
            playerWork[2].state = 0xb;
            playerWork[3].state = 0xb;
            return;
        case 1:
            blendRequest.resetValue = 0xf877ffff;
            blendRequest.blendColor = 0x1c;
            effectState.phase++;
            SoundReq(0x1fe);
            return;
        case 2:
            if (effectState.fadeStep < 0x10) {
                if ((frameState.frameCount & 7) == 0) {
                    effectState.fadeStep++;
                }
                return;
            }
            effectState.phase++;
            effectState.timer = 0x3c;
            return;
        case 3:
            effectState.timer = effectState.timer - 1;
            if (effectState.timer != 0) {
                return;
            }
            effectState.phase++;
            effectState.timer = 0xf0;
            bunshin_set();
            return;
        case 4:
            if (effectState.timer == 0x78) {
                SoundReq(0x208);
            }
            effectState.timer = effectState.timer - 1;
            if (effectState.timer != 0) {
                return;
            }
            effectState.phase++;
            SoundReq(0x1ff);
            return;
        case 5:
            if (effectState.fadeStep != 0) {
                if ((frameState.frameCount & 7) == 0) {
                    effectState.fadeStep--;
                }
                return;
            }
            effectState.phase++;
            effectState.timer = 0x78;
            SoundReq(0x1fd);
            return;
        case 6:
            effectState.timer = effectState.timer - 1;
            if (effectState.timer != 0) {
                return;
            }
            effectState.phase++;
            effectState.timer = 0x3c;
            demoEventFlags |= 0x10;
            SoundReq(0x222);
            SoundReq(0x800b01b0);
            return;
        case 7:
            effectState.timer = effectState.timer - 1;
            if (effectState.timer != 0) {
                return;
            }
            effectState.phase++;
            effectState.timer = 0x1e;
            fairy_talkset(0, 0xe);
            return;
        case 8:
            fairy_talkmove(1, 0xf);
            return;
        case 9:
            fairy_talkmove(2, 0x10);
            return;
        case 10:
            fairy_talkmove(0, 0x11);
            return;
        case 11:
            fairy_talkmove(1, 0x12);
            return;
        case 12:
            if ((messageRequest.phase & 0x7f) != 6) {
                return;
            }
            Status_ArmIfEnabled();
            effectState.activeSlot = 0xff;
            effectState.phase++;
            effectState.timer = 0x78;
            demoEventFlags |= 0x20;
            SoundReq(0x80040000);
            return;
        case 13:
            if ((frameState.frameCount & 1) == 0) {
                return;
            }
            if (mapState.scrollY > 0x5b) {
                mapState.scrollY--;
                displayState.bg[3].scrollY = mapState.scrollY;
                displayState.bg[2].scrollY = displayState.bg[3].scrollY;
                return;
            }
            SoundReq(0x1b1);
            effectState.phase++;
            effectState.timer = 0x1a4;
            return;
        case 14:
            if (effectState.timer == 0x3c) {
                SoundReq(0x201);
                fairy_set(0, 6, 0x28);
                fairy_set(1, 7, 0x28);
                fairy_set(2, 8, 0x28);
            }
            effectState.timer = effectState.timer - 1;
            if (effectState.timer != 0) {
                return;
            }
            blendRequest.resetValue = -1;
            PaletteFade_ClearBufferFlag();
            SetCgColor(0, 0x6739);
            effectState.stepTimer = 0;
            effectState.stepIndex = 0xff;
            taskStep = 2;
            taskSubStep = 0;
            keysPressed &= 0xfff7;
            return;
        default:
            return;
    }
}

// Sends the fairy in npc slot to entry index of fairyMoveTable (flags is the duration in frames) and plays sound 0x201.
void fairy_set(u8 slot, u8 index, u8 flags) {
    ObjAnimMoveSet(npcWorks[slot].entity, fairyMoveTable[index], flags);
    npcWorks[slot].entity->action = 1;
    SoundReq(0x201);
}

// Has the fairy in npc slot say message effectId and starts its talk action.
void fairy_talkset(u8 slot, u16 effectId) {
    MessageRequest(effectId);
    messageRequest.originBits = (messageRequest.originBits & ~0x1f) | 1;
    messageRequest.drawFlags = (messageRequest.drawFlags & ~0x1f) | 0x10;
    effectState.activeSlot = slot;
    npcWorks[slot].entity->action = 3;
}

// Scrolls BG 2 and BG 3 by one pixel towards the camera target, keeping the vertical scroll in 0..0xa0.
void opdemo_scroll(void) {
    s32 desired;
    s32 next;
    if (mapState.target == NULL) {
        return;
    }
    desired = (s16)(mapState.target->y.HALF.HI - 0x60);
    if (desired < 0) {
        desired = 0;
    }
    if (desired > 0xa0) {
        desired = 0xa0;
    }
    if (mapState.scrollY != desired) {
        if (mapState.scrollY < desired) {
            next = mapState.scrollY + 1;
        } else {
            next = mapState.scrollY - 1;
        }
        mapState.scrollY = next;
    }
    displayState.bg[3].scrollY = mapState.scrollY;
    displayState.bg[2].scrollY = displayState.bg[3].scrollY;
}

// Title step of the opening: runs the current title sub step (opTitleTable), then moves and draws the objects.
void op_title(void) {
    effectState.progress = opTitleState & 0xf;
    opTitleTable[taskSubStep]();
    objMoveFunc();
    DrawEntities();
}
