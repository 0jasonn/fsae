#include "engine/functions.h"
#include "engine/misc.h"
#include "global.h"
#include "engine/entity.h"
#include "engine/callback_api.h"
#include "actor/object/gufu_vars.h"
#include "engine/effect_state.h"
#include "engine/map_state.h"
#include "engine/player.h"
#include "engine/message_request.h"

// Gufu (Vaati) hand and body actors of the opening demo (module gufu).

void gufu_body_init(Entity *e);
void gufu_body_move(Entity *e);
void gufu_body_kaiten(Entity *e);
void gufu_body_left(Entity *e);
void gufu_body_right(Entity *e);
void gufu_hand_init(Entity *e);
void gufu_hand_move(Entity *e);
void gufu_hand(Entity *e);
void gufu_body(Entity *e);

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 gufu_anim0[] = {
    20, 4, 0, 0, 0, 4, 0, 0, 1, 4, 0, 0, 2, 4, 0, 0, 3, 4, 0, 0, 0, 4, 0, 0,
    1, 4, 0, 0, 2, 4, 0, 0, 3, 4, 0, 0, 4, 6, 0, 1, 5, 6, 0, 0, 6, 4, 0, 0,
    7, 4, 0, 0, 8, 4, 0, 0, 9, 8, 0, 0, 10, 4, 0, 0, 11, 4, 0, 0, 12, 4, 0, 0,
    13, 4, 0, 2, 14, 4, 0, 0, 15, 5, 0, 0, 16, 5, 0, 0, 17, 5, 0, 0, 18, 5, 0, 0,
    19, 5, 0, 0x80,
};
static const u8 gufu_anim1[] = {
    0, 7, 0, 0, 1, 7, 0, 0, 2, 7, 0, 0, 3, 7, 0, 0, 4, 7, 0, 0, 5, 7, 0, 0,
    6, 7, 0, 0, 7, 7, 0, 0, 0, 7, 0, 0, 1, 7, 0, 0, 2, 7, 0, 0, 3, 7, 0, 0,
    4, 7, 0, 0, 5, 7, 0, 0, 6, 7, 0, 0, 7, 7, 0, 0, 0, 7, 0, 0, 1, 7, 0, 0,
    2, 7, 0, 0, 3, 7, 0, 0, 4, 7, 0, 0, 5, 7, 0, 0, 6, 7, 0, 0, 7, 7, 0, 0,
    8, 7, 0, 0, 9, 7, 0, 0, 10, 7, 0, 1, 3, 7, 0, 0, 4, 7, 0, 0, 5, 7, 0, 0,
    6, 7, 0, 0, 7, 7, 0, 0x80, 0x80, 0,
};
static const u8 gufu_anim2[] = {
    14, 7, 0, 0, 15, 7, 0, 0, 16, 7, 0, 0, 17, 7, 0, 0, 18, 7, 0, 0, 11, 7, 0, 0,
    12, 7, 0, 0, 13, 7, 0, 0, 14, 7, 0, 1, 15, 7, 0, 0x80, 0x20, 0,
};
static const u8 gufu_anim3[] = {
    15, 7, 0, 0, 16, 7, 0, 0, 17, 7, 0, 0, 18, 7, 0, 0, 19, 7, 0, 0, 20, 7, 0, 0,
    21, 6, 0, 0, 21, 1, 0, 0x80,
};

// Indexed by e->action
static EntityFunc gufu_bodyActions[] = {
    gufu_body_init, gufu_body_move, gufu_body_kaiten, gufu_body_left, gufu_body_right,
};
static EntityFunc gufu_handActions[] = {gufu_hand_init, gufu_hand_move}; // indexed by e->action
static EntityFunc gufu_typeActions[] = {gufu_hand, gufu_body}; // indexed by e->type
extern const u8 *const gufu_anims[] = {gufu_anim0, gufu_anim1, gufu_anim2, gufu_anim3};

// Runs the handler of e->type (hand or body). (Provisional name.)
void gufu_typeDispatch(Entity *e) {
    gufu_typeActions[e->type](e);
}

// Vaati's hand: runs the handler of the current action.
void gufu_hand(Entity *e) {
    gufu_handActions[e->action](e);
}

// Sets up the hand sprite (0x9a) with animation 0.
void gufu_hand_init(Entity *e) {
    e->action++;
    e->tileLo = 0x60;
    e->spriteSettings.draw = 2;
    e->spriteSettings.oamPriority = 0;
    e->spriteSettings.drawList = 0;
    e->spriteSettings.tileHi = 1;
    e->spriteIndex = 0x9a;
    InitAnimationForceUpdate(e, 0);
}

// At animation mark 2 plays two sounds and sets effectState.subState 1. At the end of the animation sets subState 2,
// creates set object 0x62 type 1 at (0x80, 0x38) and removes the hand.
void gufu_hand_move(Entity *e) {
    Entity *child;

    UpdateAnimationSingleFrame(e);
    if (e->frame == 2) {
        e->frame = 0;
        effectState.subState = 1;
        SoundReq(0x204);
        SoundReq(0x202);
        return;
    }
    if (e->frame & 0x80) {
        effectState.subState = 2;
        child = GetSetWork(0x62, 1, 0);
        child->x.HALF.HI = 0x80;
        child->y.HALF.HI = 0x38;
        PutObjWork(e);
    }
}

// Vaati's body: runs the handler of the current action.
void gufu_body(Entity *e) {
    gufu_bodyActions[e->action](e);
}

// Sets up the body sprite (0x9b), loads its graphics (resource 0x1e6) and starts animation 1.
void gufu_body_init(Entity *e) {
    e->action++;
    e->tileLo = 0x60;
    e->spriteSettings.draw = 1;
    e->spriteSettings.oamPriority = 0;
    e->spriteSettings.drawList = 0;
    e->spriteSettings.tileHi = 1;
    e->spriteIndex = 0x9b;
    CallbackForJpeg((void *)0x6402c00, KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0x1e6));
    InitAnimationForceUpdate(e, 1);
}

// Acts on effectState.sceneFlag: 1 flies down, followed by the camera, until y passes 0xa0 and the next phase starts; 2
// and 3 play other animations; 4 sets up the circling and goes on to it.
void gufu_body_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    switch (effectState.sceneFlag) {
    case 0:
        break;
    case 1:
        mapState.target = e;
        e->direction = 0x10;
        e->speed = 0x80;
        MoveDir(e);
        if (e->y.HALF.HI <= 0xa0) {
            return;
        }
        effectState.phase = effectState.phase + 1;
        effectState.sceneFlag = 0;
        return;
    case 2:
        if (e->frame != 1) {
            return;
        }
        InitAnimationForceUpdate(e, 2);
        effectState.sceneFlag = 0;
        return;
    case 3:
        if (e->frame == 1) {
            InitAnimationForceUpdate(e, 3);
            return;
        }
        if (!(e->frame & 0x80)) {
            return;
        }
        InitAnimationForceUpdate(e, 1);
        effectState.sceneFlag = 0;
        return;
    case 4: {
        Vars_GufuBody *v;

        UpdateAnimationSingleFrame(e);
        v = VARS(Vars_GufuBody, e);
        v->angle = 0xc0;
        v->radiusX = 0x10;
        v->radiusY = 4;
        e->action = e->action + 1;
        e->timer = 0x80;
        return;
    }
    }
}

extern const s16 trigTable[]; // trigTable, 256 entries of sin, cos is 0x40 entries later

// Circles on an ellipse around (0x80, 0xac), faster with each step of subAction and growing a little, then flies off
// (direction 0x17, speed 0x800). (kaiten = rotation.)
void gufu_body_kaiten(Entity *e) {
    Vars_GufuBody *v = VARS(Vars_GufuBody, e);

    UpdateAnimationSingleFrame(e);
    e->x.HALF.HI = ((trigTable[v->angle + 0x40] * v->radiusX) >> 8) + 0x80;
    e->y.HALF.HI = ((trigTable[v->angle] * v->radiusY) >> 8) + 0xac;
    switch (e->subAction) {
    case 0:
        v->angle -= 2;
        if (--e->timer == 0) {
            e->timer = 0x40;
            e->subAction++;
        }
        return;
    case 1:
        v->angle -= 4;
        if (--e->timer == 0) {
            e->timer = 0x20;
            e->subAction++;
        }
        return;
    case 2:
    case 3:
    case 4:
        v->angle -= 8;
        e->timer--;
        if (e->timer != 0) {
            return;
        }
        e->timer = 0x20;
        e->subAction++;
        v->radiusX++;
        v->radiusY++;
        return;
    case 5:
        v->angle -= 8;
        e->timer--;
        if (e->timer != 0) {
            return;
        }
        e->action++;
        e->subAction = 0;
        e->direction = 0x17;
        e->speed = 0x800;
        SoundReq(0x1fb);
        DemoLinkWalkSet(0, 8, 0);
        return;
    }
}

// Flies on until x is left of -0x40, then turns player 0 to the left, starts a walk of the demo and the next phase.
void gufu_body_left(Entity *e) {
    UpdateAnimationSingleFrame(e);
    MoveDir(e);
    if (e->x.HALF.HI >= -0x40) {
        return;
    }
    e->action++;
    playerWork[0].entity->animationState = 6;
    DemoLinkWalkSet(0, 0x10, 0);
    effectState.phase = effectState.phase + 1;
}

// Once sceneFlag reaches 5: flies to player 0, then on to the right while message 7 is shown, and removes itself at the
// end of that path, starting the next phase.
void gufu_body_right(Entity *e) {
    u16 pos[2];

    UpdateAnimationSingleFrame(e);
    if (effectState.sceneFlag < 5) {
        return;
    }
    switch (e->subAction) {
    case 0:
        pos[0] = playerWork[0].entity->x.HALF.HI;
        pos[1] = playerWork[0].entity->y.HALF.HI;
        ObjAnimMoveSet(e, pos, 0x1e);
        SoundReq(0x1fb);
        e->subAction++;
        return;
    case 1:
        if (ObjAnimMoveLine(e) == 0) {
            return;
        }
        pos[0] = 0x12c;
        pos[1] = playerWork[0].entity->y.HALF.HI - 0x20;
        ObjAnimMoveSet(e, pos, 0x1e);
        playerWork[0].state = 9;
        MessageRequest(7);
        messageRequest.originBits = (messageRequest.originBits & ~0x1f) | 1;
        messageRequest.drawFlags = (messageRequest.drawFlags & ~0x1f) | 0x10;
        SoundReq(0x202);
        e->subAction++;
        return;
    case 2:
        if (ObjAnimMoveLine(e) == 0) {
            return;
        }
        effectState.phase++;
        PutObjWork(e);
        return;
    }
}
