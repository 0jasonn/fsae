#include "engine/functions.h"
#include "global.h"
#include "engine/player.h"
#include "knife/comm/single_play.h"
#include "engine/vgroup.h"
#include "actor/object/warphole.h"

// Actor warphole: a warp hole where the players choose the way on.

extern const EntityFunc warphole_actions[]; // state table indexed by e->action

// Runs the handler of the current action.
void warphole(Entity *e) {
    warphole_actions[e->action](e);
}

// warphole_init, 0x0205de50. Starts the warp hole hidden from the sprite layers; while the game state is active it
// shows itself and skips the first wait action.
void warphole_init(Entity *e) {
    e->action++;
    e->statusFlags = 0;
    e->timer = 0x1e;
    e->subtimer = 0;
    e->spriteSettings.drawList = 3;
    e->drawFlags.sortPriority = 0;
    if (gameState.active != 0) {
        e->spriteSettings.draw = 1;
        e->action++;
    }
    InitAnimationForceUpdate(e, 0);
}

// After 30 frames, once its graphics are ready, loads the picture of the stage and shows the warp hole.
void warphole_wait(Entity *e) {
    u8 *resource;
    u8 kind;

    if (e->timer == 0) {
        if (VGroupLoadWait(e)) {
            return;
        }
        resource = KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0x9a);
        kind = gameState.stageNo;
        if (kind >= 5) {
            if (kind == 5) {
                QueueDma(0x6400000 + ((e->vgroupIndex + 1) << 9), resource + 0x400, 0x100);
            } else if (kind == 6) {
                QueueDma(0x6400000 + ((e->vgroupIndex + 1) << 9), resource + 0x500, 0x100);
            }
        } else {
            QueueDma(0x6400000 + ((e->vgroupIndex + 1) << 9), resource + (kind << 8), 0x100);
        }
        e->spriteSettings.draw = 1;
        e->action = e->action + 1;
    } else {
        e->timer--;
    }
}

// Lights up while exactly one player stands on it and records them for this hole (type2). Goes on once clearState
// reaches 2.
void warphole_move(Entity *e) {
    u8 playerMask;

    UpdateAnimationSingleFrame(e);
    if (gameState.clearState >= 2) {
        e->action = e->action + 1;
        return;
    }
    playerMask = GetTouchingPlayerMask(e);
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0 && playerMask == 3) {
        playerMask = 1;
    }
    if (CountBits(playerMask) == 1) {
        if (e->type2 != gameState.phaseFlags) {
            gameState.warpPlayerMask = 0;
            gameState.phaseFlags = e->type2;
        }
        gameState.warpPlayerMask |= playerMask;
        Knife_Single_SinglePlay_SetWarpInfo(Knife_Single_SinglePlay_GetInstance(), gameState.warpPlayerMask, gameState.phaseFlags);
        if (e->subtimer == 0) {
            EnqueueSFX(0x18);
            e->spriteSettings.palette = 1;
        }
        e->subtimer = 1;
    } else {
        if (e->subtimer == 1) {
            e->spriteSettings.palette = 0;
        }
        e->subtimer = 0;
    }
}

// Puts dst at the x and y of src, on the ground.
void pos_copy(Entity *src, Entity *dst) {
    dst->x.WORD = src->x.WORD;
    dst->y.WORD = src->y.WORD;
    dst->z.HALF.HI = 0;
}

// When clearState reaches 3 the chosen hole changes colour and creates set actor 0x42. Keeps the players on it in
// place.
void warphole_wait2(Entity *e) {
    u8 flag;
    Entity *target;

    if (gameState.clearState >= 3 && gameState.phaseFlags == e->type2) {
        flag = 0;
        e->action = e->action + 1;
        e->spriteSettings.palette = 1;
        InitAnimationForceUpdate(e, flag);
        if ((GetTouchingPlayerMask(e) & 1) == 0) {
            flag = 1;
        }
        target = GetSetWork(0x42, flag, 0);
        if (target != NULL) {
            ObjPosCopy(e, target);
        }
    } else {
        UpdateAnimationSingleFrame(e);
    }
    warphole_exit(e);
}

// Moves every player touching the hole to its position.
void warphole_exit(Entity *e) {
    int players = GetTouchingPlayerMask(e);

    if (players & 1) {
        pos_copy(e, playerWork[0].entity);
    }
    if (players & 2) {
        pos_copy(e, playerWork[1].entity);
    }
    if (players & 4) {
        pos_copy(e, playerWork[2].entity);
    }
    if (players & 8) {
        pos_copy(e, playerWork[3].entity);
    }
}
