#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "actor/object/set66.h"
#include "engine/vgroup.h"

// Actor set66: floor markers, one per player (type 1), made by the type 0 actor. Once all are stood on, the players are
// held in place and the scene goes on until enemy 0x2f is there.

void rr_type0_init_075064(Entity *e);
void rr_type0_wait(Entity *e);
void rr_type0_move(Entity *e);
void type0_setgufu(Entity *e);
void rr_type1_init_07525c(Entity *e);
void type1_charload(Entity *e);
void rr_type1_move(Entity *e);
void rr_type1_wait_07543c(Entity *e);
void rr_type1_vanish(Entity *e);
void set66_type0(Entity *e);
void set66_type1(Entity *e);

// Indexed by e->action
static const EntityFunc set66_type0Actions[] = {rr_type0_init_075064, rr_type0_wait, rr_type0_move, type0_setgufu};
// Indexed by e->action
static const EntityFunc set66_type1Actions[] = {
    rr_type1_init_07525c, type1_charload, rr_type1_move, rr_type1_wait_07543c, rr_type1_vanish,
};
static const EntityFunc set66_typeActions[] = {set66_type0, set66_type1}; // indexed by e->type

// Runs the handler of the actor's type.
void Set66(Entity *e) {
    set66_typeActions[e->type](e);
}

// Runs the handler of the current action.
void set66_type0(Entity *e) {
    set66_type0Actions[e->action](e);
}

// Creates a marker for every player, at the positions for the player count.
void rr_type0_init_075064(Entity *e) {
    const s16 *pos;
    u16 i;
    Entity *spawn;

    pos = rr_type0_posTable[gameState.playerCount - 1];
    for (i = 0; i < gameState.playerCount; i++) {
        spawn = GetSetWork(0x66, 1, (u8)i);
        if (spawn != NULL) {
            spawn->parent = e;
            ObjPosCopyOfs32(e, spawn, pos[0] << 16, pos[1] << 16);
            pos += 2;
        }
    }
    e->action = 1;
}

// Waits until every player stands on a marker and plStCheck lets all of them through, then holds them for the start.
void rr_type0_wait(Entity *e) {
    Vars_Set66 *v;
    u8 i;

    v = VARS(Vars_Set66, e);
    if (gameState.playerCount != CountBits(v->typeBits)) {
        return;
    }
    for (i = 0; i < gameState.playerCount; i++) {
        if (plStCheck(&playerWork[i])) {
            return;
        }
    }
    e->action = 2;
    v->typeBits = 0xffff;
    cockpitState.mode = 2;
    BindPlayers();
    Scene_SetFlag5();
    for (i = 0; i < gameState.playerCount; i++) {
        playerWork[i].state = 0xf;
        playerWork[i].motionId = 0xc3;
        playerWork[i].stateTimer = 0xb4;
        playerWork[i].stateParam = 1;
        playerWork[i].entity->animationState = 4;
    }
}

// Waits until each marker of a player has cleared its bit again, then goes on.
void rr_type0_move(Entity *e) {
    Vars_Set66 *v;

    v = VARS(Vars_Set66, e);
    BindPlayers();
    if (16 - gameState.playerCount == CountBits(v->typeBits)) {
        e->action = 3;
    }
}

// Keeps the players bound and removes itself once enemy 0x2f exists.
void type0_setgufu(Entity *e) {
    BindPlayers();
    if (GetEnemyWork(0x2f) != NULL) {
        PutObjWork(e);
    }
}

// Runs the handler of the current action.
void set66_type1(Entity *e) {
    set66_type1Actions[e->action](e);
}

// Starts the marker with a 30-frame delay.
void rr_type1_init_07525c(Entity *e) {
    e->action = 1;
    e->timer = 0x1e;
    e->spriteSettings.drawList = 3;
    InitAnimationForceUpdate(e, 0);
}

// After the delay, once the graphics group is loaded, copies the marker's tiles to VRAM and shows it.
void type1_charload(Entity *e) {
    Vars_Set66 *v;

    if (e->timer != 0) {
        e->timer--;
        return;
    }
    if (VGroupLoadWait(e)) {
        return;
    }
    v = VARS(Vars_Set66, e);
    QueueDma((u32)(0x6400000 + ((v->vramSlot + 1) << 9)),
                  KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0x9a) + 0x200, 0x100);
    e->action = 2;
    e->spriteSettings.draw = 1;
}

// rr_type1_move (0x020752f8): the rupee rush slot marker. Once all 16 slot bits of the parent are set it moves on
// (action 3). Otherwise it follows the player standing on it (GetTouchingPlayerMask returns one bit per player), sets or clears
// its own slot bit in the parent mask and its highlight, and tells the single player instance which players stand on it.
void rr_type1_move(Entity *e) {
    u8 touching;
    UpdateAnimationSingleFrame(e);
    if (VARS(Vars_Set66, e->parent)->typeBits == 0xffff) {
        e->action = 3;
        e->timer = 0x3c;
        rr_poscopy(e, e->child);
        return;
    }
    touching = GetTouchingPlayerMask(e);
    if (touching != 0) {
        if (touching & 1) {
            e->child = playerWork[0].entity;
        }
        if (touching & 2) {
            e->child = playerWork[1].entity;
        }
        if (touching & 4) {
            e->child = playerWork[2].entity;
        }
        if (touching & 8) {
            e->child = playerWork[3].entity;
        }
        if (!(VARS(Vars_Set66, e->parent)->typeBits & flagBits[e->type2])) {
            VARS(Vars_Set66, e->parent)->typeBits |= flagBits[e->type2];
            e->spriteSettings.palette = 1;
            EnqueueSFX(0x18);
        }
    } else {
        VARS(Vars_Set66, e->parent)->typeBits &= ~flagBits[e->type2];
        e->spriteSettings.palette = 0;
    }
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        u8 *instance;
        if (CountBits(touching) >= 2) {
            touching = 1;
        }
        instance = Knife_Single_SinglePlay_GetInstance();
        instance[8] |= touching;
        instance[9] = 0xff;
    }
}

// After the wait, starts the 360-frame lifetime and puts a set6b picture on the player of this marker.
void rr_type1_wait_07543c(Entity *e) {
    Vars_Set66 *v;
    Entity *spawn;

    UpdateAnimationSingleFrame(e);
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    e->action = 4;
    v = VARS(Vars_Set66, e);
    v->vanishTimer = 0x168;
    spawn = GetSetWork(0x6b, 0, 0);
    if (spawn == NULL) {
        return;
    }
    spawn->type = e->type2;
    ObjPosCopy(playerWork[e->type2].entity, spawn);
}

// Counts the lifetime down, blinking in the last 60 frames, then toggles its bit in the parent and removes itself.
void rr_type1_vanish(Entity *e) {
    Vars_Set66 *v;

    UpdateAnimationSingleFrame(e);
    v = VARS(Vars_Set66, e);
    v->vanishTimer--;
    if (v->vanishTimer == 0) {
        VARS(Vars_Set66, e->parent)->typeBits ^= flagBits[e->type2];
        PutObjWork(e);
        return;
    }
    if (v->vanishTimer >= 0x3c) {
        return;
    }
    e->spriteSettings.draw = e->spriteSettings.draw ^ 1;
}

// Copies the x and y of e to target.
void rr_poscopy(Entity *e, Entity *target) {
    target->x.WORD = e->x.WORD;
    target->y.WORD = e->y.WORD;
}
