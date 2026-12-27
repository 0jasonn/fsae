#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "game/cockpit.h"
#include "engine/irq.h"
#include "engine/local_player_index.h"
#include "engine/player.h"
#include "engine/cockpit_state.h"
#include "engine/frame_counter.h"
#include "engine/telop_request.h"
#include "engine/misc.h"
#include "actor/object/setdisp.h"
#include "game/cockpitdata.h"
#include "game/cockpit_move.h"
#include "game/mathutil.h"
#include "game/cockpit_bg_trans.h"
#include "engine/hud_tile_obj.h"
#include "game/cockpit_9.h"
#include "knife/message/selectiondialog.h"

// Cockpit (HUD) per-frame logic, rupee and heart displays: heartAlart, PinchCheck, pinch_bgm_check, kattiUpdate,
// cockpit_move, rupeeUpdate, heartUpdate, bg_trans_body, cockpit_bg_trans, cockpit_write_rupee, rupee_disp,
// addrupee_disp.

// Plays the heart alarm (sound 0x25) when the alarm timer is clear and the heart block is at most 0x10.
void heartAlart(void) {
    if ((frameState.frameCount & 0x3f) != 0 || frameCounter.pauseRequest != 0) {
        return;
    }
    if (cockpitState.hearts > 0x10) {
        return;
    }
    SoundReq(0x25);
}

// Returns 1 when a player with a low health (1..16) has a value above the counter at state+8.
s32 PinchCheck(void) {
    u8 i;
    s32 result;

    result = 0;
    for (i = 0; i < gameState.playerCount; i++) {
        if (playerWork[i].entity->health != 0 && playerWork[i].entity->health <= 0x10) {
            if (PlGetReviveCost() > gameState.score) {
                result = 1;
            }
        }
    }
    return result;
}

// Starts or stops the pinch music and the pinch telop, then updates the background music.
void pinch_bgm_check(void) {
    if (PinchCheck() != 0) {
        if (gameState.isPinch == 0) {
            gameState.isPinch = 1;
            TelopRequest(0x4b4);
            telopRequest.params[2] = (u16)PlGetReviveCost();
        }
    } else {
        gameState.isPinch = 0;
    }
    BgmSet();
}

// Loads the katti graphic of the current player's defense power-up level when the level has changed.
void kattiUpdate(void) {
    u8 kind;

    kind = localPlayerWork->nutBits.defense;
    if (cockpitState.kattiKind == kind) {
        return;
    }
    cockpitState.kattiKind = kind;
    QueueDma(0x6014200, KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), kattiGfxResIds[cockpitState.kattiKind]) + kattiGfxOffsets[cockpitState.kattiKind], 0x180);
}

// cockpit_move() (0x02026e4c): per-frame HUD logic. Counts down the rupee gain and loss display timers, updates the
// katti, rupee and heart displays, refreshes the item graphics when the held item (or its flag) of a player changes,
// and counts down the per-player kakera timers that follow a heart pinch.
void cockpit_move(void) {
    s8 i;
    u8 zero;
    PlayerData *second;

    zero = 0;
    cockpitState.redraw = 1;
    if (cockpitState.rupeeLossTimer != 0) {
        if (cockpitState.rupeeLossTimer == 1) {
            cockpitState.rupeeLossTimer = 0;
            cockpitState.rupeeShown = 0;
            cockpitState.rupeeLoss = 0;
            if (cockpitState.rupeeGainTimer != 0) {
                cockpitState.rupeeShown = cockpitState.rupeeGain;
            }
            cockpitState.redraw = 1;
        } else if (frameCounter.pauseRequest == 0) {
            cockpitState.rupeeLossTimer = cockpitState.rupeeLossTimer - 1;
        }
    } else if (cockpitState.rupeeGainTimer != 0) {
        if (cockpitState.rupeeGainTimer == 1) {
            cockpitState.rupeeGainTimer = 0;
            cockpitState.rupeeShown = 0;
            cockpitState.rupeeGain = 0;
            cockpitState.redraw = 1;
        } else if (frameCounter.pauseRequest == 0) {
            cockpitState.rupeeGainTimer = cockpitState.rupeeGainTimer - 1;
        }
    }
    kattiUpdate();
    rupeeUpdate();
    heartUpdate(gameState.maxHearts[localPlayerIndex]);
    if (cockpitState.item != localPlayerWork->heldItem) {
        cockpitState.item = localPlayerWork->heldItem;
        cockpitState.itemState = localPlayerWork->magnetFlags & 2;
        make_item_color();
        make_item_char();
        cockpitState.redraw = 1;
    }
    if ((localPlayerWork->magnetFlags & 2) != cockpitState.itemState) {
        cockpitState.itemState = localPlayerWork->magnetFlags & 2;
        make_item_color();
    }
    if (!KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
        second = &playerWork[1];
        if (cockpitState.item2p != second->heldItem) {
            cockpitState.item2p = second->heldItem;
            cockpitState.itemState2p = second->magnetFlags & 2;
            make_item_color_2p();
            make_item_char_2p();
            cockpitState.redraw = 1;
        }
        if ((second->magnetFlags & 2) != cockpitState.itemState2p) {
            cockpitState.itemState2p = second->magnetFlags & 2;
            make_item_color_2p();
        }
    }
    heartAlart();
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
        for (i = 0; i < gameState.playerCount; i++) {
            if (cockpitState.kakeraTimer[i] == 0 && gameState.kakeraCount[i] >= 4) {
                Entity *player = playerWork[i].entity;
                EffectSet(player, 0x15, zero);
                TelopRequest(0x517);
                telopRequest.params[0] = (u16)(player->type + 1);
                telopRequest.params[2] = 500;
            }
            cockpitState.kakeraTimer[i] = cockpitState.kakeraTimer[i] - 1;
        }
    } else {
        if (cockpitState.kakeraTimer[0] == 0 && gameState.kakeraCount[0] >= 4) {
            Entity *player = playerWork[0].entity;
            Entity *player2 = playerWork[1].entity;
            EffectSet(player, 0x15, zero);
            EffectSet(player2, 0x15, zero);
            TelopRequest(0x517);
            telopRequest.params[0] = (u16)(player->type + 1);
            telopRequest.params[2] = 500;
        }
        cockpitState.kakeraTimer[0] = cockpitState.kakeraTimer[0] - 1;
    }
}

// Moves the displayed rupee count towards the counter at state+8 in steps of 1000, 100 or 10.
void rupeeUpdate(void) {
    s32 target;
    s32 diff;
    s32 current;
    u8 value;

    value = gameState.rupeeBonusFlags & 0x7f;
    if (cockpitState.rupeeBonus != value) {
        cockpitState.rupeeBonus = value;
        cockpitState.redraw = 1;
    }
    target = (s32)gameState.score;
    diff = abs_s32(target - cockpitState.rupees);
    if (diff == 0) {
        return;
    }
    if (diff > 1000) {
        current = cockpitState.rupees;
        if ((u32)current < (u32)target) {
            cockpitState.rupees = current + 1000;
        } else {
            cockpitState.rupees = current - 1000;
        }
    } else if (diff > 100) {
        current = cockpitState.rupees;
        if ((u32)current < (u32)target) {
            cockpitState.rupees = current + 100;
        } else {
            cockpitState.rupees = current - 100;
        }
    } else if (diff > 10) {
        current = cockpitState.rupees;
        if ((u32)current < (u32)target) {
            cockpitState.rupees = current + 10;
        } else {
            cockpitState.rupees = current - 10;
        }
    } else {
        cockpitState.rupees = target;
    }
    cockpitState.redraw = 1;
}

// Moves the heart display counter (byte 8) one step towards the health of the current player.
void heartUpdate(u16 kind) {
    s32 health;

    if ((frameCounter.frame & 3) != 0) {
        return;
    }
    cockpitState.heartKind = (u8)kind;
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0 || (playerWork[0].callState == 0 && playerWork[1].callState == 0)) {
        health = localPlayerWork->entity->health;
    } else {
        health = 0;
    }
    if (cockpitState.hearts == health) {
        return;
    }
    cockpitState.redraw = 1;
    if (cockpitState.hearts < health) {
        cockpitState.hearts += 1;
        if ((cockpitState.hearts & 7) == 0) {
            SoundReq(7);
        }
    } else {
        cockpitState.hearts -= 1;
    }
}

// Background of the cockpit: the rupee, heart and kakera parts are drawn again.
void bg_trans_body(void) {
    rupee_disp();
    addrupee_disp();
    heart_disp();
    if (cockpitState.mapStep != 0) {
        kakera_disp();
        kinomi_write();
    }
}

// Transfers the background page when it is requested, otherwise adds the current page to the pending pages.
void cockpit_bg_trans(void) {
    if (cockpitState.redraw != 0) {
        bg_trans_body();
        cockpitState.transMask = 1 << cockpitState.bufferIndex;
        return;
    }
    switch (cockpitState.transMask & 3) {
    case 0:
    case 3:
    default:
        return;
    case 1:
    case 2:
        if ((cockpitState.transMask & (1 << cockpitState.bufferIndex)) != 0) {
            return;
        }
        bg_trans_body();
        cockpitState.transMask |= (u8)(1 << cockpitState.bufferIndex);
    }
}

// Writes the decimal digits of value, count of them from the right, to the tile map: two rows of tiles (the second 0x40
// bytes below the first), each digit gets its own tile (0x20 + digit and 0x40 + digit, OR-ed with the flags).
void cockpit_write_rupee(u16 *dst, u32 value, u8 count, u16 flags) {
    u32 digit;

    if (count == 0) {
        return;
    }
    do {
        digit = value % 10;
        dst[0] = (digit + 0x20) | flags;
        dst[0x20] = (digit + 0x40) | flags;
        value = value / 10;
        count -= 1;
        dst -= 1;
    } while (count != 0);
}

// Draws the rupee count (up to 99999, at least three digits) and its icon, which blinks during a rupee bonus.
void rupee_disp(void) {
    u32 rupees;
    u8 digits;
    u16 *page;
    u16 base;
    u16 base1;
    u16 base2;
    u16 *q;

    rupees = cockpitState.rupees;
    if (rupees >= 99999) {
        rupees = 99999;
    }
    if (rupees < 1000) {
        digits = 3;
    } else {
        digits = 4;
        if (rupees >= 10000) {
            digits = 5;
        }
    }
    page = (u16 *)hudTileMap[cockpitState.bufferIndex];
    q = page + 0x2d8;
    q[0] = 0;
    q[0x20] = 0;
    q[1] = 0;
    q[0x21] = 0;
    page = (u16 *)hudTileMap[cockpitState.bufferIndex] + (0x1d - digits) + 0x2c0;
    base = cockpitState.rupeeBonus == 0 ? 0x201c : rupeeBonusBlinkAttrs[cockpitObj.frame / 8];
    base1 = base + 1;
    base2 = base1 + 1;
    page[0] = base;
    page[1] = base1;
    page[0x20] = base2;
    page[0x21] = base2 + 1;
    cockpit_write_rupee((u16 *)hudTileMap[cockpitState.bufferIndex] + 0x2de, rupees, digits, 0x3000);
}

// Draws the signed amount of the latest rupee gain or loss above the count, unless a modal pause dialog covers it.
void addrupee_disp(void) {
    s32 frame[4];
    s32 value;
    u16 flags;
    u32 digits;
    u16 *page;
    u16 *p;
    u16 i;

    if (frameCounter.pauseRequest != 0 && (frameCounter.pauseRequest & 3) == localPlayerIndex &&
        Knife_Message_selectionDialog_isModal(&pauseDialogWindow) != 0) {
        Knife_Message_selectionDialog_getFrameSize(&pauseDialogWindow, &frame[3], &frame[2], &frame[1], &frame[0]);
        if (frame[2] + frame[0] >= 0x14) {
            return;
        }
    }
    p = (u16 *)hudTileMap[cockpitState.bufferIndex] + 0x29a;
    for (i = 0; i < 6; i++, p++) {
        p[0] = 0;
        p[0x20] = 0;
    }
    value = cockpitState.rupeeShown;
    if (value == 0) {
        return;
    }
    flags = value >= 0 ? 0x1000 : 0;
    if (value < 0) {
        value = -value;
    }
    if (value > 9999) {
        value = 9999;
    }
    if (value < 10) {
        digits = 1;
    } else if (value < 100) {
        digits = 2;
    } else {
        digits = 3;
        if (value >= 1000) {
            digits = 4;
        }
    }
    cockpit_write_rupee((u16 *)hudTileMap[cockpitState.bufferIndex] + 0x29e, value, digits, flags);
    page = (u16 *)hudTileMap[cockpitState.bufferIndex] + (0x1e - digits) + 0x280;
    if (cockpitState.rupeeShown > 0) {
        page[0] = 0x1030;
        page[0x20] = 0x1050;
    } else {
        page[0] = 0x31;
        page[0x20] = 0x51;
    }
}
