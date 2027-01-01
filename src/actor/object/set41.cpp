#include "engine/functions.h"
#include "ui/stagesel.h"
#include "global.h"
#include "actor/object/set41.h"
#include "engine/local_player_index.h"
#include "engine/player.h"
#include "engine/task_state.h"
#include "engine/em12_type_masks.h"

// Actor set41: something that shows a message when a player touches it. It is there from the start, or appears with
// smoke once a player holds a key or its switch bits are set.

void set41_init(Entity *e);
void set41_wait(Entity *e);
void set41_appear(Entity *e);
void set41_move(Entity *e);

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static u8 set41_anim0[] = {
    0, 4, 0, 0, 1, 2, 0, 0, 2, 4, 0, 0, 3, 2, 0, 0, 4, 4, 0, 0, 5, 2, 0, 0,
    6, 4, 0, 0, 7, 2, 0, 0, 8, 4, 0, 0, 9, 2, 0, 0, 10, 4, 0, 0, 11, 2, 0, 0,
    12, 4, 0, 0, 13, 5, 0, 0, 14, 6, 0, 0x80, 0x3c, 0,
};
extern const u8 *const set41_anims[] = {set41_anim0};

static u8 set41_hitbox[] = {0, 0, 0, 0, 0, 0, 10, 11};
static EntityFunc set41_actions[] = {set41_init, set41_wait, set41_appear, set41_move}; // indexed by action

// Runs the handler of the current action.
void Set41(Entity *e) {
    set41_actions[e->action](e);
}

// set41_init (0x0206c3b4): type holds the kind (bits 0..2, 0 = visible from the start) and unk_16 (bits 3..7).
// counter starts at the timer and gets +0x1f4 when the timer is one of bonusTimers (offline play
// only).
void set41_init(Entity *e) {
    Vars_Set41 *v = VARS(Vars_Set41, e);
    u32 i;

    e->unk_16 = (e->type >> 3) & 0x1f;
    e->type &= 7;
    if (e->type & 7) {
        e->action = 1;
    } else {
        e->spriteSettings.draw = 1;
        RegisterInteractEntity(e);
        e->action = 3;
    }
    e->spriteSettings.shadowType = 1;
    e->groundFxOffsetY = 4;
    e->z.HALF.HI -= 1;
    e->hitbox = set41_hitbox;
    v->typeBits = ParseTypeBits(e->type2);
    v->counter = e->timer;
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        u8 bonusTimers[] = {100, 101, 103, 104, 106, 120, 121, 122, 126, 140, 155, 158};

        for (i = 0; i < 12; i++) {
            if (bonusTimers[i] == e->timer) {
                v->counter += 0x1f4;
                break;
            }
        }
    }
    InitAnimationForceUpdate(e, 0);
}

// Makes smoke and starts a 20-frame wait before the actor shows.
void appear(Entity *e) {
    u8 next;
    next = e->action + 1;
    e->timer = 0x14;
    e->action = next;
    KemuriSet(e);
}

// Waits for the condition of its type: 1, a player holds a key; 2, its bits are set in the area mask.
void set41_wait(Entity *e) {
    Vars_Set41 *v = VARS(Vars_Set41, e);
    u8 i;

    if (e->type == 1) {
        for (i = 0; i < 4; i++) {
            if (gameState.keys[i] != 0) {
                appear(e);
                return;
            }
        }
    } else if (e->type == 2) {
        if (v->typeBits == (v->typeBits & em12_typeMasks[e->areaIndex])) {
            appear(e);
        }
    }
}

// Shows the actor when the wait ends.
void set41_appear(Entity *e) {
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    e->action++;
    e->spriteSettings.draw = 1;
    RegisterInteractEntity(e);
}

extern const u32 flagBits[];        // flag per entity type (0x020cf9b8)

#define SPRITE_WORD(e) (*(u32 *)&(e)->spriteSettings)

typedef struct Vars_Set41Move {
    /* 00 */ u8 unk_00[0x64];
    /* 64 */ u16 messageId; // message requested by the lever, 0x292 for the staff roll message
} Vars_Set41Move;

// Animates. On a touch sets its area mask bit, turns to the player and shows its message. In task step 9 it also shows
// message 0x292 when data_02134900 asks for it.
void set41_move(Entity *e) {
    Entity *player;
    u8 facing;
    void *app;

    UpdateAnimationSingleFrame(e);
    if (e->interactPlayer != 0) {
        app = KnifeApp_getInstance();
        if (KnifeApp_isWirelessMode(app) == 0 && e->interactPlayer == 2) {
            if (*Knife_Single_SinglePlay_GetInstance() == 0) {
                playerWork[e->interactPlayer - 1].facingLock = 0;
                e->interactPlayer = 0;
                return;
            }
        }

        player = playerWork[e->interactPlayer - 1].entity;
        em12_typeMasks[e->areaIndex] |= flagBits[e->unk_16];
        facing = GetFacingDirection(e, player);
        if ((facing & 0xf) != 0) {
            if (facing < 0x10) {
                SPRITE_WORD(e) |= 4;
            } else {
                SPRITE_WORD(e) &= ~4;
            }
        }
        if (localPlayerIndex == player->type || KnifeApp_isWirelessMode(app) == 0) {
            MessageRequest(VARS(Vars_Set41Move, e)->messageId);
            e->subtimer = 1;
        }
        e->interactPlayer = 0;
        player->iframes = 0xf8;
        return;
    }

    if (data_02134900 == 0) {
        return;
    }
    if (taskStep != 9 || VARS(Vars_Set41Move, e)->messageId != 0x292) {
        return;
    }
    MessageRequest(VARS(Vars_Set41Move, e)->messageId);
    data_02134900 = 0;
}
