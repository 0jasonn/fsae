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

// gufu_hand_body.cpp: 0x02074680 .. 0x02074c6c, 10 functions. Address -> name:
//   0x02074680 gufu_typeDispatch, 0x0207469c gufu_hand, 0x020746b8 gufu_hand_init, 0x02074704 gufu_hand_move,
//   0x0207478c gufu_body, 0x020747a8 gufu_body_init, 0x0207481c gufu_body_move, 0x02074934 gufu_body_kaiten,
//   0x02074aa4 gufu_body_left, 0x02074b0c gufu_body_right

// Gufu hand and body actors (module gufu). Address -> name:
//   0x02074680 gufu_typeDispatch (provisional name; dispatches on e->type)
//   0x0207469c gufu_hand (original name; dispatches on e->action)
//   0x020746b8 gufu_hand_init (original name)
//   0x02074704 gufu_hand_move (original name)
//   0x0207478c gufu_body (original name; dispatches on e->action)
//   0x020747a8 gufu_body_init (original name)

extern const EntityFunc gufu_typeActions[]; // gufu_typeActions, indexed by e->type
extern const EntityFunc gufu_handActions[]; // gufu_handActions, indexed by e->action
extern const EntityFunc gufu_bodyActions[]; // gufu_bodyActions, indexed by e->action

void gufu_typeDispatch(Entity *e) {
    gufu_typeActions[e->type](e);
}

void gufu_hand(Entity *e) {
    gufu_handActions[e->action](e);
}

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

void gufu_body(Entity *e) {
    gufu_bodyActions[e->action](e);
}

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

// Gufu body movement (module gufu). Address -> name:
//   0x0207481c gufu_body_move (original name; switch on effectState.sceneFlag)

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

// Gufu body rotation (module gufu). Address -> name:
//   0x02074934 gufu_body_kaiten (original name; subAction 0..5 steps the rotation, see below)
//   0x02074aa4 gufu_body_left (original name)
//   0x02074b0c gufu_body_right (original name)

extern const s16 trigTable[]; // trigTable, 256 entries of sin, cos is 0x40 entries later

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
