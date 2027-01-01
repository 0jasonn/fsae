#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"

typedef struct Vars_Set65 {
    /* 00 */ u8 unk_00[0x64];
    /* 64 */ u32 telopTimer; // frames until the message is shown again
} Vars_Set65;

// Message of the parent's state 1 to 4, in wireless mode and otherwise
static const u16 set65_telopIdsWireless[4] = {1003, 1004, 1005, 1006};
static const u16 set65_telopIds[4] = {1003, 1004, 1005, 1006};

static inline u16 Set65_getTelopId(const Entity *e) {
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0) {
        return set65_telopIdsWireless[e->parent->type - 1];
    }
    return set65_telopIds[e->parent->type - 1];
}

// Set65 (0x02074ee0): shows the telop of the parent's current state, again every 0x708 frames, and catches the free
// players who walk past x 0x2aa with a set55 object
void Set65(Entity *e) {
    u8 i;

    if (e->parent->type >= 5) {
        e->subtimer = 1;
    }
    if (e->parent->type != 0 && e->subtimer == 0) {
        if (e->type != e->parent->type) {
            VARS(Vars_Set65, e)->telopTimer = 0;
        }
        if (VARS(Vars_Set65, e)->telopTimer != 0) {
            VARS(Vars_Set65, e)->telopTimer--;
        } else {
            TelopRequest(Set65_getTelopId(e));
            VARS(Vars_Set65, e)->telopTimer = 0x708;
        }
        e->type = e->parent->type;
    }
    for (i = 0; i < gameState.playerCount; i++) {
        PlayerData *p = &playerWork[i];
        Entity *pe = p->entity;
        if (pe->x.HALF.HI > 0x2aa && pe->action == 1 && pe->iframes == 0 && (p->statusFlags & 0x880) == 0) {
            Entity *spawn = GetSetWork(0x55, 0, 0);
            if (spawn != NULL) {
                spawn->child = p->entity;
                p->statusFlags = 0x800;
                p->state = 0xd;
            }
        }
    }
}
