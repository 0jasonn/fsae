#include "engine/functions.h"
#include "global.h"
#include "actor/object/set41.h"
#include "engine/local_player_index.h"
#include "engine/player.h"
#include "engine/data_0212c500.h"
#include "engine/em12_type_masks.h"

// Set41 family (module set41), 0x0206c398 .. 0x0206c704. Address -> name: 0x0206c398 Set41, 0x0206c3b4 set41_init, 0x0206c4c0 appear,
// 0x0206c4e0 set41_wait, 0x0206c558 set41_appear, 0x0206c594 set41_move.

void Set41(Entity *e) {
    set41Table[e->action](e);
}

// set41_init (0x0206c3b4): type holds the kind (bits 0..2, 0 = visible from the start) and unk_16 (bits 3..7).
// counter starts at the timer and gets +0x1f4 when the timer is in set41Timers (offline play only).
void set41_init(Entity *e) {
    Vars_Set41 *v = VARS(Vars_Set41, e);
    Set41TimerList list;
    u32 i;

    e->unk_16 = (e->type >> 3) & 0x1f;
    e->type &= 7;
    if (e->type & 7) {
        e->action = 1;
    } else {
        e->spriteSettings.b0 = 1;
        func_02085fac(e);
        e->action = 3;
    }
    e->spriteSettings.b4 = 1;
    e->unk_2e = 4;
    e->z.HALF.HI -= 1;
    e->hitbox = set41Hitbox;
    v->typeBits = ParseTypeBits(e->type2);
    v->counter = e->timer;
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        list = set41Timers;
        for (i = 0; i < 12; i++) {
            if (list.values[i] == e->timer) {
                v->counter += 0x1f4;
                break;
            }
        }
    }
    InitAnimationForceUpdate(e, 0);
}

// Set41 family (module set41), 0x0206c4c0 .. 0x0206c594.
// Address -> name: 0x0206c4c0 appear, 0x0206c4e0 set41_wait, 0x0206c558 set41_appear

void appear(Entity *e) {
    u8 next;
    next = e->action + 1;
    e->timer = 0x14;
    e->action = next;
    KemuriSet(e);
}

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

void set41_appear(Entity *e) {
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    e->action++;
    e->spriteSettings.b0 = 1;
    func_02085fac(e);
}

// Set41 family (module set41). Address -> name:
//   0x0206c594 set41_move (original name)

extern const u32 flagBits[];        // flag per entity type (0x020cf9b8)
extern u32 data_02134900;           // pending message flag, cleared once the message is requested

#define SPRITE_WORD(e) (*(u32 *)&(e)->spriteSettings)

typedef struct Vars_Set41Move {
    /* 00 */ u8 unk_00[0x64];
    /* 64 */ u16 messageId; // message requested by the lever, 0x292 for the staff roll message
} Vars_Set41Move;

void set41_move(Entity *e) {
    Entity *player;
    u8 facing;
    void *app;

    UpdateAnimationSingleFrame(e);
    if (e->unk_47 != 0) {
        app = KnifeApp_getInstance();
        if (KnifeApp_isWirelessMode(app) == 0 && e->unk_47 == 2) {
            if (*Knife_Single_SinglePlay_GetInstance() == 0) {
                playerWork[e->unk_47 - 1].unk_0b = 0;
                e->unk_47 = 0;
                return;
            }
        }

        player = playerWork[e->unk_47 - 1].entity;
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
        e->unk_47 = 0;
        player->iframes = 0xf8;
        return;
    }

    if (data_02134900 == 0) {
        return;
    }
    if (data_0212c500 != 9 || VARS(Vars_Set41Move, e)->messageId != 0x292) {
        return;
    }
    MessageRequest(VARS(Vars_Set41Move, e)->messageId);
    data_02134900 = 0;
}
