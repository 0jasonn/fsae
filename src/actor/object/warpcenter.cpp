#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "engine/em12_type_masks.h"
#include "actor/object/set2e.h"
#include "actor/object/warpcenter.h"
#include "knife/comm/single_play.h"
#include "engine/vgroup.h"
#include "actor/object/warphole.h"

// Set object 4: warp holes where the players choose the way on, placed around a centre (warpcenter).

void warphole_init(Entity *e);
void warphole_wait(Entity *e);
void warphole_move(Entity *e);
void warphole_wait2(Entity *e);
void warphole(Entity *e);

static const s16 warpcenter_offsets3[] = {-24, 24, 0, -24, 24, 24};
// Indexed by e->action
static const EntityFunc warphole_actions[] = {
    warphole_init, warphole_wait, warphole_move, warphole_wait2, warphole_exit,
};
static const EntityFunc set04_typeActions[] = {warpcenter, warphole}; // indexed by e->type
static const s16 warpcenter_offsets1[] = {0, 0};
static const s16 warpcenter_offsets4[] = {-24, -24, -24, 24, 24, -24, 24, 24};
static const s16 warpcenter_offsets2[] = {-24, 0, 24, 0};
// By player count - 1, (x, y) offsets of the places; also used by rupee rush
const s16 *rr_type0_posTable[] = {
    warpcenter_offsets1, warpcenter_offsets2, warpcenter_offsets3, warpcenter_offsets4,
};

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 warphole_anim0[] = {
    0, 10, 0, 0, 1, 10, 0, 0, 2, 10, 0, 0, 3, 10, 0, 0, 2, 10, 0, 0, 1, 10, 0, 0x80,
    0x18, 0,
};
static const u8 warphole_anim1[] = {
    0, 10, 0, 0, 1, 10, 0, 0, 2, 10, 0, 0, 3, 10, 0, 0, 2, 10, 0, 0, 1, 10, 0, 0x80,
    0x18, 0,
};
extern const u8 *const warphole_anims[] = {warphole_anim0, warphole_anim1};

// Runs the set04 handler for the type of the actor (set object 4: 0 the warp hole, 1 one of the places around it).
void set04_typeDispatch(Entity *e) {
    set04_typeActions[e->type](e);
}

// warpcenter, 0x0205dd0c: spawns the four (or playerCount) set-4 children around the centre, a set-0x37 marker when
// the game is not active, and moves the camera target. The ROM tests periodicFlag twice (the redundant == 0 return is kept).
void warpcenter(Entity *e) {
    u8 index;
    s32 lim;
    u8 limit;
    const s16 *offsets;
    Entity *child;

    e->action = 1;
    if (gameState.periodicFlag != 0) {
        if (gameState.periodicFlag == 0) {
            return;
        }
        if ((em12_typeMasks[0] & 1) == 0) {
            return;
        }
    }
    if (taskId == 2) {
        lim = gameState.playerCount - 1;
    } else {
        lim = 3;
    }
    limit = lim;
    offsets = rr_type0_posTable[limit];
    for (index = 0; index <= limit; index++) {
        child = GetSetWork(4, 1, e->type2);
        if (child != NULL) {
            child->x.HALF.HI = e->x.HALF.HI + offsets[index * 2];
            child->y.HALF.HI = e->y.HALF.HI + offsets[index * 2 + 1];
            ResolveCollisionLayer(child);
        }
    }
    if (gameState.active == 0 && gameState.periodicFlag == 0) {
        child = GetSetWork(0x37, 0, 0);
        if (child != NULL) {
            ObjPosCopy(e, child);
        }
    }
    gameState.targetX = e->x.HALF.HI;
    gameState.targetY = e->y.HALF.HI;
    PutObjWork(e);
}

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
        Knife_Single_SinglePlay_SetWarpInfo(Knife_Single_SinglePlay_GetInstance(), gameState.warpPlayerMask,
                                            gameState.phaseFlags);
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
