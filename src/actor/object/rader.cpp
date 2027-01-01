#include "engine/functions.h"
#include "engine/local_player_index.h"
#include "global.h"
#include "actor/object/setcommon.h"
#include "actor/object/setwork.h"
#include "engine/map_state.h"

// Radar actors (module rader; set object 0x10): type 0 is the parent, which follows the screen and tells where the
// players are, the others are the marks of single players.

void raderChild(Entity *e);
void raderParent(Entity *e);

void rp_init(Entity *e);
void rp_main(Entity *e);
void rc_init(Entity *e);
void rc_move(Entity *e);

static EntityFunc rp_actions[] = {rp_init, rp_main}; // indexed by e->action (parent)

// Animations of the mark, one per player (type2): frame, duration, flip and bits per step, then the go-back count
static u8 rader_anim0[] = {0, 6, 0, 0, 1, 6, 0, 0, 2, 6, 0, 0x80, 0xc, 0};
static u8 rader_anim1[] = {3, 6, 0, 0, 4, 6, 0, 0, 5, 6, 0, 0x80, 0xc, 0};
static u8 rader_anim2[] = {6, 6, 0, 0, 7, 6, 0, 0, 8, 6, 0, 0x80, 0xc, 0};
static u8 rader_anim3[] = {9, 6, 0, 0, 0xa, 6, 0, 0, 0xb, 6, 0, 0x80, 0xc, 0};

extern const u8 *rader_anims[] = {rader_anim0, rader_anim1, rader_anim2, rader_anim3};

static const s16 rc_targetPositions[] = {250, 6, 250, 186, 6, 186, 6, 6}; // target positions of a mark, pairs of (x, y)
static EntityFunc raderChildTable[] = {rc_init, rc_move}; // indexed by e->action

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

// Places the mark at the screen edge or corner on the side where its player (child) is, hidden while the player is on
// screen or is the one being played.
void rc_move(Entity *e) {
    Entity *child;
    u8 *parentState;
    s32 value;

    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        if (e->type2 == *Knife_Single_SinglePlay_GetInstance()) {
            e->spriteSettings.draw = 0;
            return;
        }
    }
    child = e->child;
    parentState = (u8 *)&e->parent->linkedEntity;
    value = parentState[e->type2 + 8];
    if (value != 0xff) {
        if (value & 1) {
            int i = value & 0xe;
            e->x.HALF.HI = rc_targetPositions[i];
            e->y.HALF.HI = rc_targetPositions[i + 1];
        } else {
            switch (value) {
            case 0:
                e->x.HALF.HI = child->x.HALF.HI - mapState.scrollX;
                e->y.HALF.HI = 6;
                break;
            case 2:
                e->x.HALF.HI = 0xfa;
                e->y.HALF.HI = child->y.HALF.HI - mapState.scrollY;
                break;
            case 4:
                e->x.HALF.HI = child->x.HALF.HI - mapState.scrollX;
                e->y.HALF.HI = 0xba;
                break;
            case 6:
                e->x.HALF.HI = 6;
                e->y.HALF.HI = child->y.HALF.HI - mapState.scrollY;
                break;
            }
        }
        if (e->y.HALF.HI < 6) {
            e->y.HALF.HI = 6;
        }
        if (e->y.HALF.HI > 0xba) {
            e->y.HALF.HI = 0xba;
        }
        if (e->x.HALF.HI < 6) {
            e->x.HALF.HI = 6;
        }
        if (e->x.HALF.HI > 0xfa) {
            e->x.HALF.HI = 0xfa;
        }
        e->spriteSettings.draw = 2;
    } else {
        e->spriteSettings.draw = 0;
    }
    UpdateAnimationSingleFrame(e);
}
