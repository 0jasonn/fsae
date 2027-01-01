#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "engine/entity.h"
#include "game/demo_event_flags.h"
#include "engine/em12_type_masks.h"
#include "engine/misc.h"

// Set actor 0x56: Link as a set actor, run in the story sequences: standing, walking, item get, dying, struggling,
// stepping back, being blown away, standing up and the sword swing sequence (kenfuri), after which the four Links
// merge back (link_union).

void knife_event_check(Entity *e);
void link_disp(Entity *e);

void standup_init(Entity *e);
void standup_move_072c24(Entity *e);
void buttobi_init(Entity *e);
void buttobi_kurukuru(Entity *e);
void buttobi_batari(Entity *e);
void link_init_072704(Entity *e);
void link_nop(Entity *e);
void link_stand(Entity *e);
void link_walk(Entity *e);
void link_itemget(Entity *e);
void itemget_nop(Entity *e);
void link_dead(Entity *e);
void link_jitabata(Entity *e);
void link_walkback(Entity *e);
void link_buttobi(Entity *e);
void link_standup(Entity *e);
void link_kenfuri(Entity *e);
void link_union(Entity *e);
void union_init(Entity *e);
void union_move(Entity *e);
void union_wait(Entity *e);
void jitabata_init(Entity *e);
void link_setMode(Entity *e);
void itemget_init(Entity *e);
void itemget_move(Entity *e);
void link_walk_init(Entity *e);
void link_walk_move(Entity *e);
void walkback_init(Entity *e);
void walkback_move(Entity *e);
void kenfuri_init(Entity *e);
void kenfuri_walk0(Entity *e);
void kenfuri_walk1(Entity *e);
void kenfuri_kenfuri(Entity *e);
void kenfuri_wait(Entity *e);
void kenfuri_bunshin(Entity *e);
void kenfuri_wait2(Entity *e);
void kenfuri_start(Entity *e);
void dead_init(Entity *e);
void dead_move(Entity *e);

static EntityFunc link_standupSubActions[] = {standup_init, standup_move_072c24}; // indexed by e->subAction
// Indexed by e->subAction
static EntityFunc link_buttobiSubActions[] = {buttobi_init, buttobi_kurukuru, buttobi_batari};
// Indexed by e->action
static EntityFunc link_actions[] = {
    link_init_072704, link_nop, link_stand, link_walk, link_itemget, itemget_nop, link_dead, link_jitabata,
    link_walkback, link_buttobi, link_standup, link_kenfuri, link_union,
};
// Indexed by e->subAction
static EntityFunc union_subActions[] = {union_init, union_move, union_wait};
static EntityFunc link_jitabataSubActions[] = {jitabata_init, link_setMode}; // indexed by e->subAction
static EntityFunc link_itemgetSubActions[] = {itemget_init, itemget_move}; // indexed by e->subAction
static u16 union_moveBounds[] = {504, 472}; // ObjAnimMoveSet bounds
static EntityFunc link_walkSubActions[] = {link_walk_init, link_walk_move}; // indexed by e->subAction
static EntityFunc link_walkbackSubActions[] = {walkback_init, walkback_move}; // indexed by e->subAction
// Indexed by e->subAction
static EntityFunc kenfuri_subActions[] = {
    kenfuri_init, kenfuri_walk0, kenfuri_walk1, kenfuri_kenfuri, kenfuri_wait, kenfuri_bunshin, kenfuri_wait2,
    kenfuri_start,
};
static EntityFunc link_deadSubActions[] = {dead_init, dead_move}; // indexed by e->subAction

// Applies the player's pending state, runs the current action and draws the player.
void Set56(Entity *e) {
    knife_event_check(e);
    link_actions[e->action](e);
    link_disp(e);
}

// Copies the pending state of the player that owns this entity (PlayerData indexed by e->type) into the entity
void knife_event_check(Entity *e) {
    PlayerData *pl;

    pl = &playerWork[e->type];
    if (e->action == 0 || pl->state == 0) {
        return;
    }
    e->action = pl->state;
    e->subAction = 0;
    e->timer = pl->stateTimer;
    e->subtimer = pl->stateParam;
    pl->state = 0;
}

// link_disp (0x02072684): updates the demo Link's sprite from the motion id of its player: bit 2 of the sprite word
// is set while the animation state is above 4 (facing), the low byte of the motion id (plus half the animation state
// below 0xa8) and the high byte select the frame; the animation is only restarted when they change.
void link_disp(Entity *e) {
    PlayerData *player = &playerWork[e->type];
    u16 motion = player->motionId;
    u8 low = motion;
    u8 high = motion >> 8;
    *(u32 *)&e->spriteSettings = (*(u32 *)&e->spriteSettings & ~4) | ((((u32)(e->animationState > 4)) << 31) >> 29);
    if (low < 0xa8) {
        low += e->animationState / 2u;
    }
    if (high == e->spriteIndex && low == e->animIndex) {
        return;
    }
    e->spriteIndex = high;
    InitAnimationLoadGfx(e, low, high);
}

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

// kenfuri_wait2, 0x02072fc8. When game flag 0x20 is set the actor leaves its wait: it picks its facing from its
// type, starts moving at speed 0x100, advances the sub action and puts its player into motion 4.
void kenfuri_wait2(Entity *e) {
    int facing;
    if ((demoEventFlags & 0x20) == 0) {
        return;
    }
    facing = 6;
    if (e->type > 1) {
        facing = 2;
    }
    e->animationState = facing;
    e->direction = e->animationState << 2;
    e->speed = 0x100;
    e->timer = 0xc;
    e->subAction++;
    playerWork[e->type].motionId = 4;
}

// Last kenfuri state: walks on, turns downward when timer runs out and is removed below the bottom of the screen.
void kenfuri_start(Entity *e) {
    UpdateAnimationLoadGfx(e, e->spriteIndex);
    MoveDir(e);
    if (e->timer != 0) {
        e->timer--;
        if (e->timer == 0) {
            e->animationState = 4;
            e->direction = 0x10;
        }
    }
    if (e->y.HALF.HI > 0x13c) {
        PutObjWork(e);
    }
}

// Demo Link merging with the others: runs the handler of the current subaction.
void link_union(Entity *e) {
    union_subActions[e->subAction](e);
}

// Starts a move of 0x78 frames to union_moveBounds.
void union_init(Entity *e) {
    ObjAnimMoveSet(e, union_moveBounds, 0x78);
    e->timer = 0x78;
    e->subAction++;
}

// Moves for 0x78 frames; then type 0 takes the palette of the ending player and waits 0x3c frames, the other types are
// removed.
void union_move(Entity *e) {
    e->spriteSettings.draw = 1;
    ObjAnimMoveLine(e);
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    e->subAction++;
    e->timer = 0x3c;
    if (e->type == 0) {
        e->spriteSettings.draw = 1;
        e->spriteSettings.palette = (gameState.endingPlayer + 7) & 0xf;
        e->spriteSettings.basePalette = e->spriteSettings.palette;
        SoundReq(0x208);
    } else {
        PutObjWork(e);
    }
}

// After the wait sets bit 3 of the flags of area 0 and puts the player of e->type back to standing (state 2).
void union_wait(Entity *e) {
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    em12_typeMasks[0] |= 8;
    playerWork[e->type].state = 2;
}
