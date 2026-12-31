#include "engine/functions.h"
#include "actor/enemy/em14.h"
#include "global.h"
#include "engine/player.h"
#include "knife/message/knife_message.h"
#include "types.h"

// Actor em14, a wizzrobe that appears beside the chosen player, shoots and warps away.

void em14_init(Entity *e);
void em14_targetInit(Entity *e);
void em14_getpos_03c8c0(Entity *e);
void em14_appear(Entity *e);
void em14_move(Entity *e);
void em14_attack(Entity *e);
void em14_vanish(Entity *e);
void em14_wait(Entity *e);
void em14_normal(Entity *e);
void em14_damage(Entity *e);
void em14_stop(Entity *e);

static const u8 em14_hitbox[] = {0, 2, 0, 0, 0, 0, 5, 6};
static const EntityFunc em14_actionTable[] = {
    em14_init, em14_targetInit, em14_getpos_03c8c0, em14_appear, em14_move, em14_attack, em14_vanish, em14_wait,
};
// Eight choices for each player count: 0 is the player with the least health
static const u8 wiz_targetChoices[] = {
    0, 0, 0, 0, 0, 0, 0, 0, //
    0, 0, 0, 0, 0, 1, 1, 1, //
    0, 0, 0, 0, 1, 1, 1, 2, //
    0, 0, 0, 0, 1, 1, 2, 3, //
};
static const EntityFunc em14_stateTable[] = {em14_normal, em14_damage, KnockbackMove, EmDie, em14_stop, EnemyVanish};

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 em14_anim0[] = {12, 7, 0, 0, 13, 7, 0, 0, 14, 7, 0, 0x80, 0xc, 0};
static const u8 em14_anim1[] = {6, 7, 1, 0, 7, 7, 1, 0, 8, 7, 1, 0x80, 0xc, 0};
static const u8 em14_anim2[] = {0, 7, 0, 0, 1, 7, 0, 0, 2, 7, 0, 0x80, 0xc, 0};
static const u8 em14_anim3[] = {6, 7, 0, 0, 7, 7, 0, 0, 8, 7, 0, 0x80, 0xc, 0};
static const u8 em14_anim4[] = {
    15, 7, 0, 0, 16, 7, 0, 0, 17, 7, 0, 0, 12, 7, 0, 1, 13, 7, 0, 0, 14, 7, 0, 0x80,
    0xc, 0,
};
static const u8 em14_anim5[] = {9, 7, 1, 0, 10, 7, 1, 0, 11, 7, 1, 0, 6, 7, 1, 1, 7, 7, 1, 0, 8, 7, 1, 0x80, 0xc, 0};
static const u8 em14_anim6[] = {3, 7, 0, 0, 4, 7, 0, 0, 5, 7, 0, 0, 0, 7, 0, 1, 1, 7, 0, 0, 2, 7, 0, 0x80, 0xc, 0};
static const u8 em14_anim7[] = {9, 7, 0, 0, 10, 7, 0, 0, 11, 7, 0, 0, 6, 7, 0, 1, 7, 7, 0, 0, 8, 7, 0, 0x80, 0xc, 0};
extern const u8 *const em14_anims[] = {
    em14_anim0, em14_anim1, em14_anim2, em14_anim3, em14_anim4, em14_anim5, em14_anim6, em14_anim7,
};

// Offsets (x, y) from the target (child), picked by the facing direction
static const s16 em14_targetOffsets[] = {0, 48, 0, 64, -48, 0, -64, 0, 0, -48, 0, -64, 48, 0, 64, 0};

// Per-frame update: clears unk_6b when entryFlag is 1, then runs the handler for the enemy's condition.
void Em14(Entity *e) {
    if (V(e)->entryFlag == 1) {
        e->unk_6b = 0;
    }
    EnemyFunctionHandler(e, em14_stateTable);
}

// Normal condition: runs the handler of the current action.
void em14_normal(Entity *e) {
    em14_actionTable[e->action](e);
}

// Damage handler: only the shared knockback.
void em14_damage(Entity *e) {
    GenericKnockback(e, em14_stateTable);
}

// Stun handler: runs the shared stun code and puts the height back to 2 when the stun is over.
void em14_stop(Entity *e) {
    GenericConfused(e);
    if (e->confusedTime == 0) {
        e->z.HALF.HI = -2;
    }
}

// Sets the hidden time to 30 frames for each step of timer plus one, and the hitbox.
void em14_init(Entity *e) {
    e->action = 1;
    e->z.HALF.HI = -2;
    V(e)->waitFrames = (u16)((e->timer + 1) * 30);
    e->groundFxOffsetY = 5;
    e->hitbox = em14_hitbox;
}

// Chooses the player to attack (WizGetTarget).
void em14_targetInit(Entity *e) {
    e->action = 2;
    WizGetTarget(e);
}

// Waits until a free spot beside the target is found, then starts to appear.
void em14_getpos_03c8c0(Entity *e) {
    if (!em14_getpos_03cbe4(e)) {
        return;
    }
    e->action = 3;
    e->timer = 0x10;
    SoundReqClipped(e, 0x5c);
}

// Warp-in effect, then it can be hit and gets ready to shoot.
void em14_appear(Entity *e) {
    UpdateAnimationSingleFrame(e);
    WizWarpAppear(e);
    if (e->timer != 0) {
        return;
    }
    e->action = 4;
    e->timer = 0x10;
    e->statusFlags |= 0x80;
}

// After 16 frames shoots (tama 5, type 2), retrying while no object is free.
void em14_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (--e->timer != 0) {
        return;
    }
    Entity *tama = GetTamaWork(5);
    if (tama == NULL) {
        e->timer++;
        return;
    }
    tama->type = 2;
    tama->direction = e->direction;
    tama->parent = e;
    e->action = 5;
    e->timer = 0x3c;
    InitAnimationForceUpdate(e, (e->animationState + 4) & 0xff);
}

// Waits 60 frames after the shot, then starts to warp away.
void em14_attack(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (--e->timer != 0) {
        return;
    }
    e->action = 6;
    WizVanishInit(e);
}

// Warp-out effect, then stays hidden for waitFrames.
void em14_vanish(Entity *e) {
    UpdateAnimationSingleFrame(e);
    WizWarpVanish(e);
    if (e->timer != 0) {
        return;
    }
    e->action = 7;
    V(e)->waitTimer = V(e)->waitFrames;
    e->spriteSettings.draw = 0;
}

// Waits while hidden, then starts over.
void em14_wait(Entity *e) {
    V(e)->waitTimer--;
    if (V(e)->waitTimer == 0) {
        e->action = 1;
    }
}

// WizGetTarget(OBJ_WORK_*): sorts the players by health (bubble passes depending on the player count), picks one of
// them with a random choice, falls back to the aim player when it is dead or flagged, and turns the actor towards it.
void WizGetTarget(Entity *e) {
    Entity *a;
    Entity *b;
    Entity *c;
    Entity *d;
    Entity *swap;
    u8 choice;

    a = playerWork[0].entity;
    b = playerWork[1].entity;
    c = playerWork[2].entity;
    d = playerWork[3].entity;
    if (gameState.playerCount == 2) {
        goto pass1;
    }
    if (gameState.playerCount == 3) {
        goto pass2;
    }
    if (gameState.playerCount != 4) {
        goto choose;
    }
    if (a->health > b->health) { swap = a; a = b; b = swap; }
    if (b->health > c->health) { swap = b; b = c; c = swap; }
    if (c->health > d->health) { swap = c; c = d; d = swap; }
pass2:
    if (a->health > b->health) { swap = a; a = b; b = swap; }
    if (b->health > c->health) { swap = b; b = c; c = swap; }
pass1:
    if (a->health > b->health) { swap = a; a = b; b = swap; }
choose:
    choice = wiz_targetChoices[(gameState.playerCount - 1) * 8 + (Random() & 7)];
    if (choice == 1) {
        goto pickB;
    }
    if (choice == 2) {
        goto pickC;
    }
    if (choice != 3) {
        e->child = a;
    } else {
        e->child = d;
    }
    goto checkChild;
pickB:
    e->child = b;
    goto checkChild;
pickC:
    e->child = c;
checkChild:
    if (e->child->health == 0 || (playerKeysPrev[e->child->type] & 0x1000) != 0) {
        e->child = EmGetAimPl();
    }
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        e->child = playerWork[Knife_Single_SinglePlay_GetInstance()[0]].entity;
    }
    e->direction = (GetFacingDirection(e, e->child) + 4) & 0x18;
}

// Actor fields of em14 past the shared Entity fields.
typedef struct Vars_Em14GetPos {
    /* 00 */ u8 unk_00[0x70];
    /* 70 */ s16 savedX; // x of the position when it was placed
    /* 72 */ s16 savedY; // y of the position when it was placed
} Vars_Em14GetPos;

// Chooses a facing, the target's (child) or a quarter turn from it either way, and places the actor at a matching
// offset from the target. Returns FALSE when that spot is blocked (collision value 1 to 0x1f).
BOOL em14_getpos_03cbe4(Entity *e) {
    const s16 *offset;
    u32 blockFlag;

    e->direction = ((e->child->animationState + ((s32)(Random() % 3) - 1) * 2) & 6) << 2;
    e->animationState = e->direction >> 3;
    offset = &em14_targetOffsets[(Random() & 2) + (e->direction >> 1)];
    e->x.HALF.HI = e->child->x.HALF.HI + offset[0];
    e->y.HALF.HI = e->child->y.HALF.HI + offset[1];
    e->layer = e->child->layer;
    ResolveCollisionLayer(e);
    blockFlag = GetCollisionDataAtEntity(e);
    if (blockFlag != 0 && blockFlag < 0x20) {
        return FALSE;
    }
    VARS(Vars_Em14GetPos, e)->savedX = e->x.HALF.HI;
    VARS(Vars_Em14GetPos, e)->savedY = e->y.HALF.HI;
    InitAnimationForceUpdate(e, e->animationState);
    return TRUE;
}
