#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "engine/entity.h"
#include "game/demo_event_flags.h"

// Demo Link (module link): the actions of the Link actor that set object 0x56 runs in the story sequences: standing,
// walking, item get, dying, struggling, stepping back, being blown away, standing up and the sword swing.

void knife_event_check(Entity *e);

extern const EntityFunc link_walkSubActions[]; // indexed by e->subAction
extern const EntityFunc link_itemgetSubActions[]; // indexed by e->subAction
extern const EntityFunc link_deadSubActions[]; // indexed by e->subAction
extern const EntityFunc link_jitabataSubActions[]; // indexed by e->subAction
extern const EntityFunc link_walkbackSubActions[]; // indexed by e->subAction
extern const EntityFunc link_buttobiSubActions[]; // indexed by e->subAction
extern const EntityFunc link_standupSubActions[]; // indexed by e->subAction

// First action: clears the sprite index and takes over a state already set for its player.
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

// Empty: action 1 does nothing until a state is set for the player. (Provisional name.)
void link_nop(Entity *e) {
}

// Sets the standing motion (0).
void link_stand(Entity *e) {
    playerWork[e->type].motionId = 0;
}

// Runs the handler of the current walk subaction.
void link_walk(Entity *e) {
    link_walkSubActions[e->subAction](e);
}

// Sets the walking motion (4).
void link_walk_init(Entity *e) {
    e->subAction++;
    playerWork[e->type].motionId = 4;
}

// After subtimer frames walks in the facing direction for timer frames, then stands. A timer of 0xff only animates.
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
    UpdateAnimationLoadGfx(e, e->spriteIndex);
}

// Runs the handler of the current item get subaction.
void link_itemget(Entity *e) {
    link_itemgetSubActions[e->subAction](e);
}

// Sets the item get motion (0xad).
void itemget_init(Entity *e) {
    e->subAction++;
    playerWork[e->type].motionId = 0xad;
}

// Animates up to the end of the animation and stands after timer frames (0xff: stays).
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
    UpdateAnimationLoadGfx(e, e->spriteIndex);
}

// Empty: action 5 does nothing. (Provisional name.)
void itemget_nop(Entity *e) {
}

// Runs the handler of the current dying subaction.
void link_dead(Entity *e) {
    link_deadSubActions[e->subAction](e);
}

// Sets the dying motion (0x1af).
void dead_init(Entity *e) {
    e->subAction++;
    playerWork[e->type].motionId = 0x1af;
}

// Animates up to the end of the animation; when stateTimer is set, jumps straight to the last frame.
void dead_move(Entity *e) {
    if (playerWork[e->type].stateTimer != 0) {
        if (!(e->frame & 0x80)) {
            do {
                UpdateAnimationSingleFrame(e);
            } while (!(e->frame & 0x80));
        }
        UpdateAnimationLoadGfx(e, e->spriteIndex);
        playerWork[e->type].stateTimer = 0;
        return;
    }
    if (e->frame & 0x80) {
        return;
    }
    UpdateAnimationLoadGfx(e, e->spriteIndex);
}

// Runs the handler of the current struggling subaction (jitabata = flailing about).
void link_jitabata(Entity *e) {
    link_jitabataSubActions[e->subAction](e);
}

// Sets the struggling motion (0x250).
void jitabata_init(Entity *e) {
    e->subAction++;
    playerWork[e->type].motionId = 0x250;
}

// Animates and loads the graphics of the frame.
void link_setMode(Entity *e) {
    UpdateAnimationLoadGfx(e, e->spriteIndex);
}

// Runs the handler of the current stepping back subaction.
void link_walkback(Entity *e) {
    link_walkbackSubActions[e->subAction](e);
}

// Starts walking backwards, against the facing direction, at speed 0x80.
void walkback_init(Entity *e) {
    e->subAction++;
    e->direction = ((e->animationState + 4) & 7) << 2;
    e->speed = 0x80;
    playerWork[e->type].motionId = 4;
}

// Moves backwards for timer frames, then stands.
void walkback_move(Entity *e) {
    MoveDir(e);
    UpdateAnimationLoadGfx(e, e->spriteIndex);
    e->timer--;
    if (e->timer == 0) {
        playerWork[e->type].state = 2;
    }
}

// Runs the handler of the current subaction of being blown away (buttobi = sent flying).
void link_buttobi(Entity *e) {
    link_buttobiSubActions[e->subAction](e);
}

// Sets the motion 0xae and flies off in direction 9 at speed 0x400.
void buttobi_init(Entity *e) {
    e->subAction++;
    playerWork[e->type].motionId = 0xae;
    e->direction = 9;
    e->speed = 0x400;
}

// Spins along, slowing down, until x 0xb8; then lies down there with a sound. (kurukuru = spinning.)
void buttobi_kurukuru(Entity *e) {
    MoveDir(e);
    UpdateAnimationLoadGfx(e, e->spriteIndex);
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

// Plays the falling animation to its end. (batari = thud.)
void buttobi_batari(Entity *e) {
    if (e->frame & 0x80) {
        return;
    }
    UpdateAnimationLoadGfx(e, e->spriteIndex);
}

// Runs the handler of the current standing up subaction.
void link_standup(Entity *e) {
    link_standupSubActions[e->subAction](e);
}

// Jumps up (zVelocity 0x20000) with motion 0xc.
void standup_init(Entity *e) {
    e->subAction++;
    e->zVelocity = 0x20000;
    playerWork[e->type].motionId = 0xc;
    SoundReq(0xd);
}

// Animates and falls until landed, then plays a sound and stands.
void standup_move_072c24(Entity *e) {
    UpdateAnimationLoadGfx(e, e->spriteIndex);
    if (UpdateGravity(e, 0x4000) != 0) {
        return;
    }
    SoundReq(0xe);
    playerWork[e->type].state = 2;
}

extern const EntityFunc kenfuri_subActions[]; // indexed by e->subAction

// Sword swing sequence (kenfuri): runs the handler of the current subaction (kenfuri_subActions).
void link_kenfuri(Entity *e) {
    kenfuri_subActions[e->subAction](e);
}

// Type 0 starts walking up and left for the sequence; the other types (the copies) wait hidden with the sword motion.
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

// After timer walks until y 0xe2, then turns left.
void kenfuri_walk0(Entity *e) {
    if (e->timer != 0) {
        e->timer--;
        return;
    }
    UpdateAnimationLoadGfx(e, e->spriteIndex);
    MoveDir(e);
    if (e->y.HALF.HI >= 0xe2) {
        return;
    }
    e->y.HALF.HI = 0xe2;
    e->direction = 0x18;
    e->animationState = 6;
    e->subAction++;
}

// Walks left to x 0x80, faces down and stands for 0x3c frames.
void kenfuri_walk1(Entity *e) {
    UpdateAnimationLoadGfx(e, e->spriteIndex);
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

// Swings the sword after the pause (demoEventFlags bit 1); when the animation ends sets bit 2 and goes on.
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
        UpdateAnimationLoadGfx(e, e->spriteIndex);
        return;
    }
    SoundReq(0x80040008);
    SoundReq(0x20);
    demoEventFlags |= 4;
    e->subAction++;
}

// The copies stay on player 0's Link and animate, until demoEventFlags bit 3 sends all on.
void kenfuri_wait(Entity *e) {
    if (e->type != 0) {
        if ((e->frame & 0x80) == 0) {
            UpdateAnimationLoadGfx(e, e->spriteIndex);
        }
        e->x.HALF.HI = playerWork[0].entity->x.HALF.HI;
        e->y.HALF.HI = playerWork[0].entity->y.HALF.HI;
    }
    if (demoEventFlags & 8) {
        e->subAction++;
    }
}

// Moves along the path set for it until demoEventFlags bit 4, then stands. (bunshin = copy of oneself.)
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
