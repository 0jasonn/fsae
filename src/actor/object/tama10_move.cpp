#include "engine/functions.h"
#include "global.h"
#include "actor/object/tama10.h"

// Tama10 actor, move (module tama10). Address -> name:
//   0x0207fc20 tama10_move (original tama10_move(OBJ_WORK_*))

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
    e->z.HALF.HI = tama10_bobHeights[((u8)e->timer >> 3) & 3];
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
