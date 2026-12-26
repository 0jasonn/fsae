#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "engine/entity.h"
#include "game/demo_event_flags.h"

// link.cpp: 0x02072704 .. 0x02072fc8, 33 functions. Address -> name:
//   0x02072704 link_init_072704, 0x02072774 link_nop, 0x02072778 link_stand, 0x02072798 link_walk,
//   0x020727b4 link_walk_init, 0x020727e0 link_walk_move, 0x02072860 link_itemget, 0x0207287c itemget_init,
//   0x020728a8 itemget_move, 0x020728fc itemget_nop, 0x02072900 link_dead, 0x0207291c dead_init,
//   0x0207294c dead_move, 0x020729d4 link_jitabata, 0x020729f0 jitabata_init, 0x02072a1c link_setMode,
//   0x02072a2c link_walkback, 0x02072a48 walkback_init, 0x02072a94 walkback_move, 0x02072ae0 link_buttobi,
//   0x02072afc buttobi_init, 0x02072b38 buttobi_kurukuru, 0x02072bac buttobi_batari, 0x02072bc8 link_standup,
//   0x02072be4 standup_init, 0x02072c24 standup_move_072c24, 0x02072c70 link_kenfuri, 0x02072c8c kenfuri_init,
//   0x02072d7c kenfuri_walk0, 0x02072ddc kenfuri_walk1, 0x02072e44 kenfuri_kenfuri, 0x02072ef4 kenfuri_wait,
//   0x02072f5c kenfuri_bunshin

// Link actor (module link). Address -> name:
//   0x02072704 link_init_072704 (original name link_init; the suffix keeps it apart from other link_init)
//   0x02072774 link_nop (no-op, provisional name)
//   0x02072778 link_stand, 0x02072798 link_walk, 0x020727b4 link_walk_init, 0x020727e0 link_walk_move (original names)
//   0x02072860 link_itemget, 0x0207287c itemget_init, 0x020728a8 itemget_move (original names)
//   0x020728fc itemget_nop (no-op, provisional name)
//   0x02072900 link_dead, 0x0207291c dead_init, 0x0207294c dead_move (original names)
//   0x020729d4 link_jitabata, 0x020729f0 jitabata_init (original names)
//   0x02072a1c link_setMode (tail call of func_02085934 with spriteIndex)
//   0x02072a2c link_walkback, 0x02072a48 walkback_init, 0x02072a94 walkback_move (original names)
//   0x02072ae0 link_buttobi, 0x02072afc buttobi_init, 0x02072b38 buttobi_kurukuru, 0x02072bac buttobi_batari (original names)
//   0x02072bc8 link_standup, 0x02072be4 standup_init, 0x02072c24 standup_move_072c24 (original names)

void knife_event_check(Entity *e);

extern const EntityFunc link_walkSubActions[]; // indexed by e->subAction
extern const EntityFunc link_itemgetSubActions[]; // indexed by e->subAction
extern const EntityFunc link_deadSubActions[]; // indexed by e->subAction
extern const EntityFunc link_jitabataSubActions[]; // indexed by e->subAction
extern const EntityFunc link_walkbackSubActions[]; // indexed by e->subAction
extern const EntityFunc link_buttobiSubActions[]; // indexed by e->subAction
extern const EntityFunc link_standupSubActions[]; // indexed by e->subAction

void link_init_072704(Entity *e) {
    e->action++;
    e->spriteIndex = 0;
    if (playerWork[e->type].state != 0) {
        knife_event_check(e);
    }
    e->animIndex = 0xff;
    if (playerWork[e->type].motionId == 0) {
        playerWork[e->type].motionId = 0;
    }
}

void link_nop(Entity *e) {
}

void link_stand(Entity *e) {
    playerWork[e->type].motionId = 0;
}

void link_walk(Entity *e) {
    link_walkSubActions[e->subAction](e);
}

void link_walk_init(Entity *e) {
    e->subAction++;
    playerWork[e->type].motionId = 4;
}

void link_walk_move(Entity *e) {
    u8 anim;

    if (e->timer != 0xff) {
        if (e->subtimer != 0) {
            e->subtimer--;
        } else {
            anim = e->animationState;
            e->speed = 0x100;
            e->direction = anim << 2;
            MoveDir(e);
            e->timer--;
            if (e->timer == 0) {
                playerWork[e->type].state = 2;
            }
        }
    }
    func_02085934(e, e->spriteIndex);
}

void link_itemget(Entity *e) {
    link_itemgetSubActions[e->subAction](e);
}

void itemget_init(Entity *e) {
    e->subAction++;
    playerWork[e->type].motionId = 0xad;
}

void itemget_move(Entity *e) {
    if (e->timer != 0xff) {
        e->timer--;
        if (e->timer == 0) {
            playerWork[e->type].state = 2;
        }
    }
    if (e->frame & 0x80) {
        return;
    }
    func_02085934(e, e->spriteIndex);
}

void itemget_nop(Entity *e) {
}

void link_dead(Entity *e) {
    link_deadSubActions[e->subAction](e);
}

void dead_init(Entity *e) {
    e->subAction++;
    playerWork[e->type].motionId = 0x1af;
}

void dead_move(Entity *e) {
    if (playerWork[e->type].stateTimer != 0) {
        if (!(e->frame & 0x80)) {
            do {
                UpdateAnimationSingleFrame(e);
            } while (!(e->frame & 0x80));
        }
        func_02085934(e, e->spriteIndex);
        playerWork[e->type].stateTimer = 0;
        return;
    }
    if (e->frame & 0x80) {
        return;
    }
    func_02085934(e, e->spriteIndex);
}

void link_jitabata(Entity *e) {
    link_jitabataSubActions[e->subAction](e);
}

void jitabata_init(Entity *e) {
    e->subAction++;
    playerWork[e->type].motionId = 0x250;
}

void link_setMode(Entity *e) {
    func_02085934(e, e->spriteIndex);
}

void link_walkback(Entity *e) {
    link_walkbackSubActions[e->subAction](e);
}

void walkback_init(Entity *e) {
    e->subAction++;
    e->direction = ((e->animationState + 4) & 7) << 2;
    e->speed = 0x80;
    playerWork[e->type].motionId = 4;
}

void walkback_move(Entity *e) {
    MoveDir(e);
    func_02085934(e, e->spriteIndex);
    e->timer--;
    if (e->timer == 0) {
        playerWork[e->type].state = 2;
    }
}

void link_buttobi(Entity *e) {
    link_buttobiSubActions[e->subAction](e);
}

void buttobi_init(Entity *e) {
    e->subAction++;
    playerWork[e->type].motionId = 0xae;
    e->direction = 9;
    e->speed = 0x400;
}

void buttobi_kurukuru(Entity *e) {
    MoveDir(e);
    func_02085934(e, e->spriteIndex);
    e->speed -= 0x14;
    if (e->x.HALF.HI <= 0xb8) {
        return;
    }
    e->x.HALF.HI = 0xb8;
    e->subAction++;
    playerWork[e->type].motionId = 0x1af;
    e->animationState = 2;
    SoundReq(0x1fc);
}

void buttobi_batari(Entity *e) {
    if (e->frame & 0x80) {
        return;
    }
    func_02085934(e, e->spriteIndex);
}

void link_standup(Entity *e) {
    link_standupSubActions[e->subAction](e);
}

void standup_init(Entity *e) {
    e->subAction++;
    e->zVelocity = 0x20000;
    playerWork[e->type].motionId = 0xc;
    SoundReq(0xd);
}

void standup_move_072c24(Entity *e) {
    func_02085934(e, e->spriteIndex);
    if (UpdateGravity(e, 0x4000) != 0) {
        return;
    }
    SoundReq(0xe);
    playerWork[e->type].state = 2;
}

// Link actor (module link). Address -> name:
//   0x02072c70 link_kenfuri (original name, dispatches on e->subAction)
//   0x02072c8c kenfuri_init (original name)
//   0x02072d7c kenfuri_walk0 (original name)
//   0x02072ddc kenfuri_walk1 (original name)
//   0x02072e44 kenfuri_kenfuri (original name)
//   0x02072ef4 kenfuri_wait (original name)
//   0x02072f5c kenfuri_bunshin (original name)

extern const EntityFunc kenfuri_subActions[]; // indexed by e->subAction

void link_kenfuri(Entity *e) {
    kenfuri_subActions[e->subAction](e);
}

void kenfuri_init(Entity *e) {
    if (e->type == 0) {
        e->subAction++;
        e->direction = 0x1e;
        e->speed = 0x140;
        e->animationState = 0;
        e->timer = 0x1e;
        playerWork[e->type].motionId = 4;
    } else {
        e->subAction = 4;
        e->animationState = 4;
        playerWork[e->type].motionId = 0x1b1;
        e->spriteSettings.oamPriority = playerWork[0].entity->spriteSettings.oamPriority;
        e->spriteSettings.drawList = playerWork[0].entity->spriteSettings.drawList;
        e->spriteSettings.draw = 0;
    }
    e->drawFlags.sortPriority = 3 - e->type;
    e->groundFxOffsetY = 3;
    e->drawFlags.shadowMode = 1;
}

void kenfuri_walk0(Entity *e) {
    if (e->timer != 0) {
        e->timer--;
        return;
    }
    func_02085934(e, e->spriteIndex);
    MoveDir(e);
    if (e->y.HALF.HI >= 0xe2) {
        return;
    }
    e->y.HALF.HI = 0xe2;
    e->direction = 0x18;
    e->animationState = 6;
    e->subAction++;
}

void kenfuri_walk1(Entity *e) {
    func_02085934(e, e->spriteIndex);
    MoveDir(e);
    if (e->x.HALF.HI >= 0x80) {
        return;
    }
    e->x.HALF.HI = 0x80;
    e->animationState = 4;
    playerWork[e->type].motionId = 0;
    e->timer = 0x3c;
    e->subAction++;
}

void kenfuri_kenfuri(Entity *e) {
    if (e->timer != 0) {
        e->timer--;
        if (e->timer != 0) {
            return;
        }
        playerWork[e->type].motionId = 0x1b1;
        SoundReq(0x228);
        demoEventFlags |= 2;
        return;
    }
    if ((e->frame & 0x80) == 0) {
        func_02085934(e, e->spriteIndex);
        return;
    }
    SoundReq(0x80040008);
    SoundReq(0x20);
    demoEventFlags |= 4;
    e->subAction++;
}

void kenfuri_wait(Entity *e) {
    if (e->type != 0) {
        if ((e->frame & 0x80) == 0) {
            func_02085934(e, e->spriteIndex);
        }
        e->x.HALF.HI = playerWork[0].entity->x.HALF.HI;
        e->y.HALF.HI = playerWork[0].entity->y.HALF.HI;
    }
    if (demoEventFlags & 8) {
        e->subAction++;
    }
}

void kenfuri_bunshin(Entity *e) {
    e->spriteSettings.draw = 1;
    ObjAnimMoveLine(e);
    if ((demoEventFlags & 0x10) == 0) {
        return;
    }
    playerWork[e->type].motionId = 0;
    e->subAction++;
    e->spriteSettings.draw = 1;
}
