#include "engine/functions.h"
#include "global.h"
#include "actor/object/set40.h"
#include "actor/object/heart_lift.h"
#include "actor/object/stick_actions.h"
#include "engine/player.h"

// Actor set40: a handle that players can pull, made of three objects: the handle (mode 0), the stick on its rotating
// bar (mode 1) and the base, nemoto (mode 2).

void set40_init(Entity *e);
void set40_move(Entity *e);
void set40_lift(Entity *e);
void stick_init(Entity *e);
void heart_lift_move(Entity *e);
void heart_lift_end(Entity *e);

static const EntityFunc set40_actions[] = {set40_init, set40_move, set40_lift}; // handle (mode 0), indexed by action
static const EntityFunc set40_stickActions[] = {stick_init, stick_move}; // stick (mode 1), indexed by action
static const s8 set40_offsetByType[] = {0, 9, -9, 0, 0, -9, 9, 0}; // (x, y) offset of the handle per type
static const EntityFunc set40_liftSteps[] = {heart_lift_move, heart_lift_end}; // indexed by subAction - 5
// (x, y) offset of the pulling player, indexed by animationState
static const s8 set40_pullerOffsets[] = {0, 12, -10, 0, 0, -12, 10, 0};
static const u8 set40_hitboxEven[] = {0, 0, 4, 4, 4, 4, 2, 6}; // types 0 and 2
static const u8 set40_leverDirections[] = {16, 24, 0, 8}; // direction per type

// Animations: frame index, duration, flip and frame bits of every step.
static const u8 set40_anim0[] = {0, 255, 0, 0x80};
static const u8 set40_anim1[] = {1, 255, 0, 0x80};
static const u8 set40_anim2[] = {0, 255, 2, 0x80};
static const u8 set40_anim3[] = {1, 255, 1, 0x80};
static const u8 set40_anim6[] = {2, 255, 2, 0x80};
static const u8 set40_anim7[] = {3, 255, 1, 0};
static const u8 set40_anim4[] = {2, 255, 0, 0x80};
static const u8 set40_anim5[] = {3, 255, 0, 0};
static const u8 set40_anim8[] = {4, 255, 2, 0x80};
static const u8 set40_anim9[] = {5, 255, 1, 0x80};
static const u8 set40_anim10[] = {4, 255, 0, 0x80};
static const u8 set40_anim11[] = {5, 255, 0, 0x80};
static const u8 set40_anim12[] = {6, 255, 2, 0x80};
static const u8 set40_anim13[] = {7, 255, 1, 0x80};
static const u8 set40_anim14[] = {6, 255, 0, 0x80};
static const u8 set40_anim15[] = {7, 255, 0, 0x80};
static const u8 set40_anim16[] = {8, 255, 2, 0x80};
static const u8 set40_anim17[] = {9, 255, 1, 0x80};
static const u8 set40_anim18[] = {8, 255, 0, 0x80};
static const u8 set40_anim19[] = {9, 255, 0, 0x80};
static const u8 set40_anim20[] = {10, 255, 2, 0x80};
static const u8 set40_anim21[] = {11, 255, 1, 0x80};
static const u8 set40_anim22[] = {10, 255, 0, 0x80};
static const u8 set40_anim23[] = {11, 255, 0, 0x80};
static const u8 set40_anim24[] = {12, 255, 2, 0x80};
static const u8 set40_anim25[] = {13, 255, 1, 0x80};
static const u8 set40_anim26[] = {12, 255, 0, 0x80};
static const u8 set40_anim27[] = {13, 255, 0, 0x80};

static const u8 set40_hitboxOdd[] = {0, 0, 4, 4, 4, 4, 6, 2}; // types 1 and 3
extern const u8 *const set40_anims[] = {
    set40_anim0, set40_anim1, set40_anim2, set40_anim3, set40_anim4, set40_anim5, set40_anim6, set40_anim7,
    set40_anim8, set40_anim9, set40_anim10, set40_anim11, set40_anim12, set40_anim13, set40_anim14, set40_anim15,
    set40_anim16, set40_anim17, set40_anim18, set40_anim19, set40_anim20, set40_anim21, set40_anim22, set40_anim23,
    set40_anim24, set40_anim25, set40_anim26, set40_anim27,
};

static const u8 set40_timers[] = {32, 48, 80}; // indexed by timer

// Runs the part picked by mode. The main part also writes its value to set40Slots; the base only needs its init.
void Set40(Entity *e) {
    Vars_Set40 *v = VARS(Vars_Set40, e);

    switch (v->mode) {
    case 0:
        set40_actions[e->action](e);
        PushOutPlayers(e);
        set40Slots[v->slot] = v->value;
        break;
    case 1:
        set40_stickActions[e->action](e);
        break;
    case 2:
        if (e->action == 0) {
            nemoto_init(e);
        }
        break;
    }
}

// set40_init, 0x0206bd70: allocates the two helper objects (a lift object with mode 1 and a setup object with
// mode 2, both of kind 6, id 0x40), places the actor with the offset of its type and takes its slot and timer.
void set40_init(Entity *e) {
    Entity *lift;
    Entity *setup;
    lift = GetObjWork();
    if (lift == NULL) {
        return;
    }
    setup = GetObjWork2(lift);
    if (setup == NULL) {
        return;
    }
    lift->objKind = 6;
    setup->objKind = 6;
    lift->objId = 0x40;
    setup->objId = 0x40;
    lift->type = e->type;
    setup->type = e->type;
    lift->parent = e;
    setup->parent = e;
    VARS(Vars_Set40, lift)->mode = 1;
    VARS(Vars_Set40, setup)->mode = 2;
    ObjPosCopy(e, setup);
    setup->layer = 3 | e->layer;
    RegistObjWork(6, lift);
    RegistObjWork(6, setup);
    e->spriteSettings.draw = 1;
    e->speed = 0x80;
    e->action = 1;
    if (e->type & 1) {
        e->hitbox = set40_hitboxOdd;
    } else {
        e->hitbox = set40_hitboxEven;
    }
    e->carryFlags = 1;
    e->x.HALF.HI += set40_offsetByType[2 * e->type];
    VARS(Vars_Set40, e)->savedX = e->x.HALF.HI;
    e->y.HALF.HI += set40_offsetByType[e->type * 2 + 1];
    VARS(Vars_Set40, e)->savedY = e->y.HALF.HI;
    ObjPosCopy(e, lift);
    lift->layer = e->layer;
    VARS(Vars_Set40, e)->timerValue = set40_timers[e->timer];
    VARS(Vars_Set40, e)->slot = e->type2;
    InitAnimationForceUpdate(e, e->type);
}

// Can be grabbed; while value is not 0 it also moves toward the direction of its type and updates the base distance.
void set40_move(Entity *e) {
    RegisterCarryEntity(e);
    if (VARS(Vars_Set40, e)->value == 0) {
        return;
    }
    e->direction = e->type << 3;
    MoveDir(e);
    nemoto_setdist(e);
}

// Checks for pulling, then runs the carry step for subAction - 5.
void set40_lift(Entity *e) {
    ObjHippariCheck(e);
    set40_liftSteps[e->subAction - 5](e);
}

// While the player faces the handle's way (type) and animates, pulls the handle (nemoto_leverMove). On the first frame
// moves a player already facing that way one step into place when the cell is free.
void heart_lift_move(Entity *e) {
    Vars_HeartLift *v = VARS(Vars_HeartLift, e);
    Entity *player = playerWork[e->type2].entity;
    u16 x;
    u16 y;
    int blocked;

    if (v->phase == 0) {
        if (player->animationState == e->type * 2) {
            x = e->x.HALF.HI + set40_pullerOffsets[player->animationState];
            y = e->y.HALF.HI + set40_pullerOffsets[player->animationState + 1];
            blocked = GetCollisionDataAtWorldCoords(x, y, player->layer);
            if (blocked == 0 || (u8)(blocked - 0xf) >= 0x11) {
                player->x.HALF.HI = x;
                player->y.HALF.HI = y;
            }
        }
        v->phase = 1;
        e->subtimer = 2;
    }
    if ((player->animationState >> 1) != e->type) {
        return;
    }
    if (player->frame == 0) {
        return;
    }
    nemoto_leverMove(e);
    if (v->phase == 1) {
        v->phase = 2;
        EnqueueSFX(0xa4);
    }
}

// Keeps the handle registered for carrying while holdTimer runs, then goes back one action.
void heart_lift_end(Entity *e) {
    Vars_HeartLift *v = VARS(Vars_HeartLift, e);

    v->phase = 0;
    if (v->holdTimer == 0) {
        e->action--;
        return;
    }
    RegisterCarryEntity(e);
    v->holdTimer--;
}

// Sets up the stick one pixel higher, with the animation for its bar's type.
void stick_init(Entity *e) {
    e->action = 1;
    e->drawFlags.sortPriority = 0;
    e->y.HALF.HI -= 1;
    InitAnimationForceUpdate(e, e->parent->type + 8);
    UpdateSpriteForCollisionLayer(e);
}

typedef struct Vars_StickParent {
    /* 00 */ u8 unk_00[0x7c];
    /* 7c */ u16 phase; // rotation counter of the bar (hidden below 8)
} Vars_StickParent;

// Follows the bar (its parent): hidden until the bar has started, then placed along the arm by the low bits of the
// phase and animated with the facing given by its high bits.
void stick_move(Entity *e) {
    u32 facing;
    u16 offset;
    Entity *parent = e->parent;

    if (VARS(Vars_StickParent, parent)->phase < 8) {
        e->spriteSettings.draw = 0;
        return;
    }
    e->spriteSettings.draw = 1;
    offset = (VARS(Vars_StickParent, parent)->phase - 8) & 7;
    switch (e->type) {
    case 0:
        e->y.HALF.HI = parent->y.HALF.HI - offset - 0x10;
        break;
    case 1:
        e->x.HALF.HI = parent->x.HALF.HI + offset + 0x11;
        break;
    case 2:
        e->y.HALF.HI = parent->y.HALF.HI + offset + 0x10;
        break;
    case 3:
        e->x.HALF.HI = parent->x.HALF.HI - offset - 0x11;
        break;
    }
    facing = (u16)((VARS(Vars_StickParent, e->parent)->phase - 8) >> 4);
    if (facing != e->animationState) {
        e->animationState = facing;
        InitAnimationForceUpdate(e, e->type + facing * 4 + 8);
    }
}

// Sets up the base of the handle with animation type + 4.
void nemoto_init(Entity *e) {
    e->action = 1;
    e->spriteSettings.draw = 1;
    InitAnimationForceUpdate(e, e->type + 4);
    UpdateSpriteForCollisionLayer(e);
}

extern const s16 trigTable[];        // sine table, sin at [dir * 8], cos at [dir * 8 + 0x40]
typedef struct Vars_NemotoLever {
    /* 00 */ u8 unk_00[0x72];
    /* 72 */ u16 holdTimer;    // set to 0x258 when no wireless session is active
    /* 74 */ u8 unk_74[2];
    /* 76 */ u16 progress;     // compared with target
    /* 78 */ u8 unk_78[4];
    /* 7c */ u16 target;
} Vars_NemotoLever;

// While the handle can still be pulled, pushes the player the lever's way and moves the handle along; plays a sound
// while pulling and another one at the end.
void nemoto_leverMove(Entity *e) {
    Vars_NemotoLever *v = VARS(Vars_NemotoLever, e);
    Entity *player;
    u8 dir;
    s16 oldX;
    s16 oldY;
    s16 delta;
    s16 step;
    s32 sinValue;
    s32 cosValue;

    player = playerWork[e->type2].entity;
    dir = set40_leverDirections[e->type];
    if (v->progress > v->target) {
        oldX = player->x.HALF.HI;
        oldY = player->y.HALF.HI;
        LinearMoveDirection(player, e->speed, dir);
        if (oldX != player->x.HALF.HI || oldY != player->y.HALF.HI) {
            switch (e->type) {
            case 0:
                delta = player->y.HALF.HI - oldY;
                break;
            case 1:
                delta = oldX - player->x.HALF.HI;
                break;
            case 2:
                delta = oldY - player->y.HALF.HI;
                break;
            case 3:
                delta = player->x.HALF.HI - oldX;
                break;
            }
            step = delta << 8;
            sinValue = trigTable[dir * 8];
            cosValue = trigTable[dir * 8 + 0x40];
            e->x.WORD += step * sinValue;
            e->y.WORD -= step * cosValue;
            nemoto_setdist(e);
            if (v->progress <= v->target) {
                EnqueueSFX(0x12);
            } else {
                e->subtimer--;
                if (e->subtimer == 0) {
                    e->subtimer = 8;
                    EnqueueSFX(0x8b);
                }
            }
        }
    }
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        v->holdTimer = 0x258;
    }
}

// Stores in value how far the handle has moved from (savedX, savedY) in the direction of its type: down, left, up or
// right.
void nemoto_setdist(Entity *e) {
    Vars_Set40 *v = VARS(Vars_Set40, e);

    switch (e->type) {
    case 0:
        v->value = e->y.HALF.HI - v->savedY;
        break;
    case 1:
        v->value = v->savedX - e->x.HALF.HI;
        break;
    case 2:
        v->value = v->savedY - e->y.HALF.HI;
        break;
    case 3:
        v->value = e->x.HALF.HI - v->savedX;
        break;
    }
}
