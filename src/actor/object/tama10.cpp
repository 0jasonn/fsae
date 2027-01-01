#include "engine/functions.h"
#include "global.h"
#include "engine/player.h"
#include "engine/local_player_index.h"
#include "actor/object/tama10.h"

// Actor tama10: a piece that circles its parent; a hit starts the parent or turns it into tama11.

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 tama10_anim0[] = {0, 4, 0, 0, 1, 4, 0, 1, 2, 4, 0, 0, 3, 4, 0, 1, 4, 4, 0, 0, 5, 4, 0, 0x81, 0x18, 0};
static const u8 tama10_anim1[] = {6, 4, 0, 0, 7, 4, 0, 1, 8, 4, 0, 0, 9, 4, 0, 1, 10, 4, 0, 0, 11, 4, 0, 0x81, 0x18, 0};

extern const u8 *const tama10_anims[] = {tama10_anim0, tama10_anim1};

static const EntityFunc tama10_actions[] = {tama10_init, tama10_move}; // Indexed by e->action

// Runs the state table entry of the actor and removes it when its parent is gone (health 0)
void tama10_dispatch(Entity *e) {
    tama10_actions[e->action](e);
    if (e->parent->health != 0) {
        return;
    }
    HajikeSet(e);
    PutObjWork(e);
}

// tama10_init (0x0207fb38): sets up the actor. A non-zero type whose player is the local one gets the piece number
// of that player in its sprite settings and starts animation 1; every other actor starts animation 0.
void tama10_init(Entity *e) {
    u32 rnd;

    e->action = 1;
    e->groundFxOffsetY = 8;
    e->timer = Random();
    e->spriteSettings.draw = 1;
    rnd = Random() & 3;
    e->frameDuration += (u8)(rnd - 2);
    e->spriteSettings.oamPriority = 1;
    e->spriteSettings.drawList = e->spriteSettings.oamPriority;
    switch (e->type) {
    case 0:
        InitAnimationForceUpdate(e, 0);
        break;
    default:
        e->hitType = 0x43;
        if (e->type - 1 == localPlayerIndex) {
            e->spriteSettings.palette = e->type + 6;
            e->spriteSettings.basePalette = e->spriteSettings.palette;
            InitAnimationForceUpdate(e, 1);
        } else {
            InitAnimationForceUpdate(e, 0);
        }
        break;
    }
    tama10_move(e);
}

// Parent actor fields used by tama10_move (Entity.parent)
typedef struct Vars_Tama10Parent {
    /* 00 */ u8 unk_00[0x70];
    /* 70 */ u8 parentState; // 0xff while the parent is in its final state, 1 once tama10_move has started it
    /* 71 */ u8 unk_71;
    /* 72 */ u8 moveScale;  // scales the trig values that move the object
    /* 73 */ u8 moveOffset; // added to the direction to choose the trig entry
} Vars_Tama10Parent;

// tama10_move (0x0207fc20): circles the parent at the distance and phase the parent gives, bobbing with its timer;
// a hit starts the parent (or turns into tama11), and it turns into tama11 when the parent is done
void tama10_move(Entity *e) {
    Entity *child;
    Entity *parent;
    s32 spriteBank;
    u8 angle;
    static s16 bobHeights[] = {-2, -3, -2, -1}; // height offsets, one per 8 frames

    if ((e->contactFlags & 0x80) != 0 && (u8)(e->contactFlags - 0x84) <= 0x9e) {
        if (e->type == 0) {
            child = GetTamaWork(0x11);
            if (child != NULL) {
                child->type2 = 3;
                child->direction = e->knockbackDirection;
                child->parent = e->parent;
                ObjPosCopy(e, child);
                EnqueueSFX(0xb4);
                PutObjWork(e);
                return;
            }
        } else {
            parent = e->parent;
            if (VARS(Vars_Tama10Parent, parent)->parentState == 0) {
                parent->subtimer = 1;
                VARS(Vars_Tama10Parent, e->parent)->parentState = 1;
            }
        }
    }
    UpdateAnimationSingleFrame(e);
    void *app = KnifeApp_getInstance();
    spriteBank = e->spriteSettings.basePalette;
    if (KnifeApp_isWirelessMode(app) == 0 && e->type != 0) {
        u8 *singlePlay = Knife_Single_SinglePlay_GetInstance();

        if (e->type - 1 == singlePlay[0]) {
            spriteBank = e->type + 6;
            if (e->animIndex != 1) {
                InitAnimationForceUpdate(e, 1);
            }
        } else {
            spriteBank = 6;
            if (e->animIndex != 0) {
                InitAnimationForceUpdate(e, 0);
            }
        }
    }
    if ((e->frame & 1) == 0) {
        spriteBank = 3;
    }
    e->spriteSettings.palette = spriteBank;

    parent = e->parent;
    angle = e->direction + VARS(Vars_Tama10Parent, parent)->moveOffset;
    e->x.HALF.HI = parent->x.HALF.HI + ((VARS(Vars_Tama10Parent, parent)->moveScale * trigTable[angle]) >> 8);
    e->y.HALF.HI = parent->y.HALF.HI - ((VARS(Vars_Tama10Parent, parent)->moveScale * trigTable[angle + 0x40]) >> 8);
    e->timer--;
    e->z.HALF.HI = bobHeights[((u8)e->timer >> 3) & 3];
    if (VARS(Vars_Tama10Parent, parent)->parentState != 0xff) {
        return;
    }
    child = GetTamaWork(0x11);
    if (child == NULL) {
        return;
    }
    child->direction = GetFacingDirection(e->parent, e);
    ObjPosCopy(e, child);
    PutObjWork(e);
}
