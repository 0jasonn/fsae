#include "engine/functions.h"
#include "engine/local_player_index.h"
#include "global.h"
#include "actor/object/setcommon.h"
#include "actor/object/setwork.h"
#include "engine/map_state.h"

// Radar actors (module rader; set object 0x10): type 0 is the parent, which follows the screen and tells where the
// players are, the others are the marks of single players.

extern const EntityFunc rp_actions[]; // indexed by e->action (parent)

void raderChild(Entity *e);
void raderParent(Entity *e);

// Runs the parent (type 0) or a mark. A mark records itself in gameState.radarChild while it is visible and then hides.
void Set10(Entity *e) {
    if (e->type == 0) {
        raderParent(e);
        return;
    }
    raderChild(e);
    gameState.radarChild[e->type2] = (e->spriteSettings.draw != 0) ? e : NULL;
    e->spriteSettings.draw = 0;
}

// Runs the handler of the parent's current action.
void raderParent(Entity *e) {
    rp_actions[e->action](e);
}

// Creates one radar mark per player (not for the own player in wireless play).
void rp_init(Entity *e) {
    Entity *child;
    s32 k;
    void *knife;
    s32 spawned;
    s32 i;

    for (k = 0; k < 4; k++) {
        *(u32 *)((u8 *)&gameState + k * 4 + 0x70) = 0;
    }
    spawned = 0;
    knife = KnifeApp_getInstance();
    for (i = 0; i < gameState.playerCount; i++) {
        if (!(i == localPlayerIndex && KnifeApp_isWirelessMode(knife))) {
            child = GetSetWork(0x10, 1, (u8)i);
            if (child != NULL) {
                child->parent = e;
                child->child = playerWork[i].entity;
                child->subtimer = spawned;
                spawned++;
            }
        }
    }
    e->action++;
}

// Fields of the radar parent past the shared Entity header (file-local overlay)
typedef struct Vars_RaderParent {
    /* 00 */ u8 unk_00[0x68];
    /* 68 */ u8 side[4];      // per player: side of the screen the player is off (0-7, 0xff = on screen)
    /* 6c */ u8 sideCount[8]; // number of players off screen on each side
    /* 74 */ u8 unk_74[4];
    /* 78 */ u8 slot[4];      // per player: index among the players on the same side
} Vars_RaderParent;

// Keeps the parent on the screen centre, toggles the radar with SELECT or on a SinglePlay request, and notes for every
// other player on which side off the screen they are and their place in that side's row.
void rp_main(Entity *e) {
    Vars_RaderParent *v = VARS(Vars_RaderParent, e);
    u8 me;
    s32 i;
    s32 j;
    u8 side;
    Entity *target;

    e->x.HALF.HI = mapState.scrollX + 0x70;
    e->y.HALF.HI = mapState.scrollY + 0x60;
    me = localPlayerIndex;
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        me = *Knife_Single_SinglePlay_GetInstance();
    }
    if (playerKeys[me] & 4) {
        gameState.radarFlags = (gameState.radarFlags ^ 1) & 0xd;
        if (!(gameState.radarFlags & 1)) {
            GetSetWorkSp(0x2e, 0, 0);
        }
    } else if ((Knife_Single_SinglePlay_GetInstance()[7] & 1) ||
               ((gameState.radarFlags & 1) && (Knife_Single_SinglePlay_GetInstance()[7] & 2))) {
        if (gameState.radarFlags & 1) {
            gameState.radarFlags |= 2;
            GetSetWorkSp(0x2e, 0, 0xff);
        } else {
            GetSetWorkSp(0x2e, 0, 0);
        }
    }
    gameState.radarFlags = (gameState.radarFlags & ~0xc) | (((gameState.radarFlags & 0xc) << 1) & 0xc);
    for (j = 0; j < 8; j++) {
        v->sideCount[j] = 0;
    }
    for (i = 0; i < gameState.playerCount; i++) {
        if (i == me) {
            continue;
        }
        target = playerWork[i].entity;
        if (target->y.HALF.HI < mapState.scrollY - 0x10) {
            if (target->x.HALF.HI < mapState.scrollX - 0x10) {
                side = 7;
            } else if (target->x.HALF.HI > mapState.scrollX + 0x110) {
                side = 1;
            } else {
                side = 0;
            }
        } else if (target->y.HALF.HI > mapState.scrollY + 0xd0) {
            if (target->x.HALF.HI < mapState.scrollX - 0x10) {
                side = 5;
            } else if (target->x.HALF.HI > mapState.scrollX + 0x110) {
                side = 3;
            } else {
                side = 4;
            }
        } else {
            if (target->x.HALF.HI < mapState.scrollX - 0x10) {
                side = 6;
            } else if (target->x.HALF.HI > mapState.scrollX + 0x110) {
                side = 2;
            } else {
                side = 0xff;
            }
        }
        v->side[i] = side;
        if (side != 0xff) {
            v->slot[i] = v->sideCount[side];
            v->sideCount[side]++;
        }
    }
}

extern const EntityFunc raderChildTable[]; // raderChildTable, indexed by e->action

// Runs the handler of a mark's current action and puts it in front.
void raderChild(Entity *e) {
    raderChildTable[e->action](e);
    e->spriteSettings.drawList = 0;
    e->drawFlags.sortPriority = 3;
    e->spriteSettings.oamPriority = 1;
}

// Sets up the mark: sprite 0x15, palette and animation by player (type2).
void rc_init(Entity *e) {
    e->spriteIndex = 0x15;
    e->spriteSettings.palette = e->type2 + 7;
    e->action++;
    e->timer = 8;
    e->x.HALF.HI = 6;
    e->y.HALF.HI = 6;
    InitAnimationForceUpdate(e, e->type2);
}
