#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "game/cockpitdata.h"
#include "engine/player.h"
#include "game/mathutil.h"
#include "ui/message.h"
#include "actor/object/frontcheck.h"
#include "engine/cockpit_state.h"
#include "game/kakera_full.h"

// Item pickups: rupee, key and kakera counters: add_sub, AddRupee, AddKey, TryUsingKey, AddRupeeKakera,
// AddKakeraFull.

// Adds delta to value and clamps the result to the limit (the limit is returned when the sum is larger).
s32 add_sub(s32 value, s32 delta, s32 limit) {
    s32 sum;

    sum = value + delta;
    if (sum < 0) {
        return 0;
    }
    if (sum <= limit) {
        limit = sum;
    }
    return limit;
}

// Adds delta rupees (negative to pay, never below 0): updates the cockpit gain/loss counters and sound, then takes
// the amount from the entity owner's counter or, past its end, one rupee at a time round-robin from the players.

void AddRupee(Entity *e, s32 delta) {
    s32 amount;
    u8 i;
    u32 idx;
    u8 tries;
    u16 remaining;
    amount = (delta < 0 && (s32)gameState.score + delta < 0) ? -gameState.score : delta;
    if (gameState.rupeeBonusFlags != 0 && (gameState.rupeeBonusFlags & 0x80) == 0 && delta > 0) {
        delta = (s16)(delta << 1);
        amount = delta;
        SoundReq(0x8f);
    } else {
        SoundReq(8);
    }
    cockpitState.redraw = 1;
    if (amount >= 0) {
        cockpitState.rupeeGain += amount;
        cockpitState.rupeeGainTimer = 0x78;
        if (cockpitState.rupeeGain > 9999) {
            cockpitState.rupeeGain = 9999;
        }
        if (cockpitState.rupeeLossTimer == 0) {
            cockpitState.rupeeShown = cockpitState.rupeeGain;
        }
    } else {
        cockpitState.rupeeGainTimer = 0;
        cockpitState.rupeeGain = 0;
        cockpitState.rupeeLoss += amount;
        cockpitState.rupeeLossTimer = 0x3c;
        if (cockpitState.rupeeLoss < -9999) {
            cockpitState.rupeeLoss = -9999;
        }
        cockpitState.rupeeShown = cockpitState.rupeeLoss;
    }
    if (delta < 0 && gameState.score == 0) {
        return;
    }
    if (delta + data_0212c7d4[e->type] < 0) {
        remaining = abs_s32(delta) - data_0212c7d4[e->type];
        data_0212c7d4[e->type] = 0;
        do {
            tries = 4;
            do {
                gameState.rupeeTakeIndex = (gameState.rupeeTakeIndex + 1) & 3;
                idx = gameState.rupeeTakeIndex;
                if (gameState.playerCounters[idx] != 0) {
                    gameState.playerCounters[idx]--;
                    break;
                }
                tries--;
            } while (tries != 0);
            remaining--;
        } while (remaining != 0);
    } else {
        data_0212c7d4[e->type] = add_sub(data_0212c7d4[e->type], delta, 99999);
    }
    gameState.score = 0;
    for (i = 0; i < gameState.playerCount; i++) {
        gameState.score += gameState.playerCounters[i];
    }
    pinch_bgm_check();
}

// Adds one key of the entity's type and links the entity to the key work. Plays the key sound.
void AddKey(Entity *e) {
    Entity *keyWork;

    keyWork = GetSetWork(0x4b, 0, 0);
    if (keyWork != 0) {
        keyWork->contactedEntity = e;
    }
    gameState.keys[e->type] += 1;
    cockpitState.redraw = 1;
    SoundReq(9);
}

// Uses a key of the entity's player (GameState::unk_5c[type]) or, for player 0 in single play, the shared key counter
// unk_5c[1]. Returns 1 when a key was used.
BOOL TryUsingKey(Entity *e) {
    if (gameState.keys[e->type] != 0) {
        gameState.keys[e->type] -= 1;
        cockpitState.redraw = 1;
        return 1;
    }
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0 && e->type == 0) {
        if (Knife_Single_SinglePlay_GetInstance()[1] != 0 && gameState.keys[1] != 0) {
            gameState.keys[1] -= 1;
            cockpitState.redraw = 1;
            return 1;
        }
    }
    return 0;
}

// Counts one kakera for the entity's type and gives the telop for the collected count.
void AddRupeeKakera(Entity *e) {
    gameState.kakeraCount[e->type] += 1;
    SoundReq(0x8f);
    switch (gameState.kakeraCount[e->type]) {
    case 1:
        TelopRequest(0x515);
        telopRequest.params[0] = (u16)(e->type + 1);
        telopRequest.params[2] = 500;
        break;
    case 2:
    case 3:
        TelopRequest(0x516);
        telopRequest.params[0] = (u16)(e->type + 1);
        telopRequest.params[1] = (u16)(4 - gameState.kakeraCount[e->type]);
        break;
    case 4:
        cockpitState.kakeraTimer[e->type] = 0xf;
        break;
    }
}

// Turns four kakera of the entity's player (GameState::kakeraCount) into rupees: 250 with the rupeeBonusFlags flag, otherwise 500.
void AddKakeraFull(Entity *e) {
    s32 amount;

    if (gameState.kakeraCount[e->type] >= 4) {
        gameState.kakeraCount[e->type] -= 4;
        amount = gameState.rupeeBonusFlags != 0 ? 250 : 500;
        AddRupee(e, (s16)amount);
        SoundReq(0xf);
        if (gameState.kakeraCount[e->type] >= 4) {
            cockpitState.kakeraTimer[e->type] = 0x1e;
        }
    }
}
