#include "engine/functions.h"
#include "global.h"
#include "actor/enemy/delprt.h"
#include "actor/enemy/em29.h"

// Overlay for the timer state of the em30 parts (also declared in em28.h, which clashes with em29.h).
typedef struct Vars_Timer {
    /* 00 */ u8 unk_00[0x74];
    /* 74 */ u8 stateCounter;
    /* 75 */ u8 unk_75;
    /* 76 */ u16 delay;           // 0x12c frames
} Vars_Timer;
#define VT(e) VARS(Vars_Timer, e)

// The body that carries the arms (the parent of every em30 part)
typedef struct Vars_Em30Body {
    /* 00 */ u8 unk_00[0x70];
    /* 70 */ u8 armFlags;         // two bits per arm (flagBits[type2] and flagBits[type2 + 2]), 0xff removes the parts
    /* 71 */ u8 unk_71[7];
    /* 78 */ u8 orbitOffsets[8];  // packed offsets, 0x88 = no offset (see Vars_020417e8)
} Vars_Em30Body;
#define VBODY(e) VARS(Vars_Em30Body, e)

// An arm (type 0) and, in the first bytes, its other parts
typedef struct Vars_Em30Arm {
    /* 00 */ u8 unk_00[0x70];
    /* 70 */ u8 startDirection;   // written only
    /* 71 */ u8 turnStep;         // change of direction per frame, signed
    /* 72 */ u8 chainFlags;       // bit 0: the chain segments (type 3) lean to the side the arm points to
    /* 73 */ u8 colorIndex;       // first of the two entries in em30_spriteTable
} Vars_Em30Arm;
#define VARM(e) VARS(Vars_Em30Arm, e)

// The flower (type 1)
typedef struct Vars_Em30Flower {
    /* 00 */ u8 unk_00[0x70];
    /* 70 */ u8 soundPlayed;      // the opening sound of this animation cycle was played
} Vars_Em30Flower;
#define VFLOWER(e) VARS(Vars_Em30Flower, e)

// Actor em30: moveInit, Em30, em30_type0, em30_type0_init, em30_type0_wait, type0_open, type0_blossom, type0_close,
// type0_suihei, type0_suiheiWait, type0_cercle, type0_kamae, type0_attackInit, type0_attackOpen, type0_attackBlossom,
// type0_attackClose, type0_attackEnd, em30_type1, em30_type2, em30_type3, setUde, setFlower,
// Enemy_SetSpriteFromTable, damageCheck, flowerTamaSet, Em30CheckAttack, Em30GetRightColor, Enemy_RunHandlerTable,
// em31_normal, em31_damage.

extern const EntityFunc em30_typeTable[];
extern const s8 em30_zByFrame[];
extern const EntityFunc em30_type0Table[];
extern const s16 trigTable[];

// moveInit (0x020421f8): fills the eight bytes at 0x78 with 0x88.
void moveInit(Entity *e) {
    VBODY(e)->orbitOffsets[0] = 0x88;
    VBODY(e)->orbitOffsets[1] = 0x88;
    VBODY(e)->orbitOffsets[2] = 0x88;
    VBODY(e)->orbitOffsets[3] = 0x88;
    VBODY(e)->orbitOffsets[4] = 0x88;
    VBODY(e)->orbitOffsets[5] = 0x88;
    VBODY(e)->orbitOffsets[6] = 0x88;
    VBODY(e)->orbitOffsets[7] = 0x88;
}

// Em30 (0x02042220): runs the handler for this type, takes over the hits of the parent, and removes
// this entity once the parent is gone.
void Em30(Entity *e) {
    em30_typeTable[e->type](e);
    if (VBODY(e->parent)->armFlags == 0xff) {
        PutObjWork(e);
    } else {
        e->z.HALF.HI = em30_zByFrame[(e->parent->frame & 0x70) >> 4];
        if (e->parent->contactFlags == 0xff) {
            e->iframes = e->parent->iframes;
        }
    }
    if (e->parent->health != 0) {
        return;
    }
    HajikeSet(e);
    PutObjWork(e);
}

// em30_type0 (0x020422a8): runs the handler for this action, then places the entity at a fixed offset
// from its parent, using the direction to index a table.
void em30_type0(Entity *e) {
    em30_type0Table[e->action](e);
    int dir = e->direction;
    e->x.HALF.HI = e->parent->x.HALF.HI + ((trigTable[dir] * 0x2c) >> 8);
    e->y.HALF.HI = e->parent->y.HALF.HI - ((trigTable[dir + 0x40] * 0x24) >> 8) - 4;
}

// FAKE MATCH: Random takes no argument, but these call sites only match when a value is in r0 at the call.
// Revisit once the real source shape is known (see docs/nonmatching/fake_random_arg.md).
#define RANDOM_WITH_ARG(x) (((u32 (*)(u32))Random)((u32)(x)))

extern const EntityFunc em29_stateTable[];
extern const u16 em29_scrollLimitsIn[];
extern const s8 em29_restZ[];
extern const s8 em29_sinkZ[];
extern const u16 em29_scrollLimitsOut[];
extern u8 encntSharedState[];
extern const u8 em31_typeFx[];
extern const u8 em31_randomFx[];
extern const EntityFunc em31_stateTable[];
extern const EntityFunc em31_handlerTable[];
extern const u8 em30_type0Hitbox[];

// Em29 (0x020417e8): a follower whose parent raises trigger bit 0 restarts in action 6.
// Then runs the action handler and, for type 2, the two helpers below and a 0x1e-frame cycle that plays sound 0x59.
void em30_type0_init(Entity *e) {
    if (setUde(e) == 0) {
        return;
    }
    e->action = 1;
    e->timer = 0x78;
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 8;
    e->drawFlags.shadowMode = 3;
    e->statusFlags |= 0x80;
    VARM(e)->startDirection = e->direction;
    e->hitbox = em30_type0Hitbox;
    VARM(e)->chainFlags = 1;
    InitAnimationForceUpdate(e, 0);
}
// em30_type0_wait (0x02042398): when the timer runs out, picks a turn sign from the direction, takes a
// remainder with a table value per player count, and goes to action 2 or 5 from the parent's flag bit for the type.

void em30_type0_wait(Entity *e) {
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    int sign = (e->direction > 0x80) ? 1 : -1;
    VARM(e)->turnStep = sign;
    VARM(e)->colorIndex = ((u32)RANDOM_WITH_ARG(sign) % em30_randRangeByPlayers[gameState.playerCount - 2]) << 1;
    if (VBODY(e->parent)->armFlags & flagBits[e->type2]) {
        e->action = 2;
    } else {
        e->action = 5;
    }
}
// type0_attackBlossom (0x02042818): counts the phase timer down. Above 0x5a the parts animate with bit 0x80 set
// when they are in play. Between 0x1e and 0x5a the bit is cleared. At 0x1e the bit is set again. At 0 this entity
// goes to action 0xc and both parts restart their animations.

extern const u32 flagBits[];

// type0_open (0x02042424): on an odd frame, finishes when setFlower succeeds.
void type0_open(Entity *e) {
    if (e->frame & 1) {
        if (setFlower(e) == 0) {
            return;
        }
        e->action = 3;
        e->timer = 0xf;
        e->groundFxOffsetY = 0;
        return;
    }
    UpdateAnimationSingleFrame(e);
}

// type0_blossom (0x02042468): advances the two parts and this entity; when the timer runs out, sets
// the parts to their next animations.
void type0_blossom(Entity *e) {
    UpdateAnimationSingleFrame(VPARTS(e)->partA);
    UpdateAnimationSingleFrame(VPARTS(e)->partB);
    UpdateAnimationSingleFrame(e);
    if (--e->timer != 0) {
        return;
    }
    e->action = 4;
    InitAnimationForceUpdate(e, 1);
    InitAnimationForceUpdate(VPARTS(e)->partA, 4);
    InitAnimationForceUpdate(VPARTS(e)->partB, 5);
}

// type0_close (0x020424cc): advances the parts; when the frame flag is set, clears the parent's flag and
// deletes both parts.
void type0_close(Entity *e) {
    UpdateAnimationSingleFrame(VPARTS(e)->partA);
    UpdateAnimationSingleFrame(VPARTS(e)->partB);
    UpdateAnimationSingleFrame(e);
    if (!(e->frame & 0x80)) {
        return;
    }
    e->action = 5;
    e->groundFxOffsetY = 8;
    VBODY(e->parent)->armFlags = 0;
    InitAnimationForceUpdate(e, 0);
    PutObjWork(VPARTS(e)->partA);
    PutObjWork(VPARTS(e)->partB);
}

// type0_suihei (0x02042530): once the parent's low flags are 3, steps the direction; at a
// multiple of 0x40 it sets action 6 and marks the parent with a bit from flagBits.
void type0_suihei(Entity *e) {
    Entity *parent = e->parent;
    if ((VBODY(parent)->armFlags & 3) != 3) {
        return;
    }
    e->direction += (u8)(s8)VARM(e)->turnStep;
    if ((e->direction & 0x3f) != 0) {
        return;
    }
    e->action = 6;
    VARM(e)->chainFlags &= 0xfe;
    VBODY(parent)->armFlags |= (u8)flagBits[e->type2 + 2];
}

// type0_suiheiWait (0x020425a4): when the parent's flag byte is clear, switches to action 7 and sets
// the sprite priority (oamPriority copied into drawList).
void type0_suiheiWait(Entity *e) {
    if (VBODY(e->parent)->armFlags != 0) {
        return;
    }
    e->action = 7;
    e->spriteSettings.oamPriority = 1;
    e->spriteSettings.drawList = e->spriteSettings.oamPriority;
    VARM(e)->turnStep = 2;
}

// type0_cercle (0x020425e8): steps the direction; when it reaches 0xc0 or 0x40 with the parent
// flag set, switches to action 8 and toggles the parent's bit from flagBits.
void type0_cercle(Entity *e) {
    Entity *parent = e->parent;
    e->direction += (u8)(s8)VARM(e)->turnStep;
    if (VBODY(parent)->armFlags == 0) {
        return;
    }
    if ((u8)e->direction == 0xc0) {
        e->action = 8;
        VARM(e)->turnStep = 0xff;
        VARM(e)->chainFlags |= 1;
        VBODY(parent)->armFlags ^= (u8)flagBits[e->type2];
        e->spriteSettings.oamPriority = 2;
        e->spriteSettings.drawList = e->spriteSettings.oamPriority;
        return;
    }
    if ((u8)e->direction == 0x40) {
        e->action = 8;
        VARM(e)->turnStep = 1;
        VARM(e)->chainFlags |= 1;
        VBODY(parent)->armFlags ^= (u8)flagBits[e->type2];
        e->spriteSettings.oamPriority = 2;
        e->spriteSettings.drawList = e->spriteSettings.oamPriority;
    }
}

// type0_kamae (0x020426e0): turns the entity's direction by turnStep each frame until it reaches the end angle (0x60 or
// 0xa0), then switches to action 9, marks its flag bit in the parent and plays a sound.
void type0_kamae(Entity *e) {
    Entity *parent = e->parent;

    if (VBODY(parent)->armFlags & 4) {
        return;
    }
    e->direction += (s8)VARM(e)->turnStep;
    if ((s8)VARM(e)->turnStep > 0) {
        if (e->direction == 0x58) {
            e->direction = 0x60;
            e->action = 9;
            VBODY(parent)->armFlags |= (u8)flagBits[e->type2];
            EnqueueSFX(0x9e);
        }
    } else if (e->direction == 0xa8) {
        e->direction = 0xa0;
        e->action = 9;
        VBODY(parent)->armFlags |= (u8)flagBits[e->type2];
        EnqueueSFX(0x9e);
    }
}

// type0_attackInit (0x02042798): when the parent's low flags are clear, picks action 0xa or 0xd
// from the parent bit in flagBits.
void type0_attackInit(Entity *e) {
    u8 parentFlags = VBODY(e->parent)->armFlags;
    if (parentFlags & 3) {
        return;
    }
    if (parentFlags & flagBits[e->type2 + 2]) {
        e->action = 0xa;
    } else {
        e->action = 0xd;
    }
}

// type0_attackOpen (0x020427d4): on an odd frame, finishes when setFlower succeeds and starts
// a 0x12c-frame delay.
void type0_attackOpen(Entity *e) {
    if (e->frame & 1) {
        if (setFlower(e) == 0) {
            return;
        }
        e->action = 0xb;
        VT(e)->delay = 0x12c;
        VT(e)->stateCounter = 0;
        return;
    }
    UpdateAnimationSingleFrame(e);
}

// Em29 (0x020417e8): a follower whose parent raises trigger bit 0 restarts in action 6.
// Then runs the action handler and, for type 2, the two helpers below and a 0x1e-frame cycle that plays sound 0x59.
void type0_attackBlossom(Entity *e) {
    UpdateAnimationSingleFrame(e);
    W(e)->phaseTimer--;
    if (W(e)->phaseTimer > 0x5a) {
        damageCheck(e);
        if (VPARTS(e)->partA->frame != 0) {
            VPARTS(e)->partA->statusFlags |= 0x80;
        } else {
            UpdateAnimationSingleFrame(VPARTS(e)->partA);
        }
        if (VPARTS(e)->partB->frame != 0) {
            VPARTS(e)->partB->statusFlags |= 0x80;
            return;
        }
        UpdateAnimationSingleFrame(VPARTS(e)->partB);
        return;
    }
    if (W(e)->phaseTimer > 0x1e) {
        VPARTS(e)->partA->statusFlags &= 0x7f;
        VPARTS(e)->partB->statusFlags &= 0x7f;
        UpdateAnimationSingleFrame(VPARTS(e)->partA);
        UpdateAnimationSingleFrame(VPARTS(e)->partB);
        return;
    }
    if (W(e)->phaseTimer == 0x1e) {
        flowerTamaSet(e);
        VPARTS(e)->partA->statusFlags |= 0x80;
        VPARTS(e)->partB->statusFlags |= 0x80;
        return;
    }
    if (W(e)->phaseTimer != 0) {
        return;
    }
    e->action = 0xc;
    VPARTS(e)->partA->statusFlags &= 0x7f;
    VPARTS(e)->partB->statusFlags &= 0x7f;
    InitAnimationForceUpdate(e, 1);
    InitAnimationForceUpdate(VPARTS(e)->partA, 4);
    InitAnimationForceUpdate(VPARTS(e)->partB, 5);
}
// em30_type1 (0x020429c8): on the first action starts action 1 with animation 2 and sets up with
// Enemy_SetSpriteFromTable. Every frame updates the child through ObjPosCopyOfs32. While the frame bit 2 is set, plays sound 0x9c
// once, using the flag byte at 0x70 to remember it.

// type0_attackClose (0x0204294c): advances the parts; when the frame flag is set, goes to action 0xd, clears
// the parent's flag byte and deletes both parts.
void type0_attackClose(Entity *e) {
    UpdateAnimationSingleFrame(VPARTS(e)->partA);
    UpdateAnimationSingleFrame(VPARTS(e)->partB);
    UpdateAnimationSingleFrame(e);
    if (!(e->frame & 0x80)) {
        return;
    }
    e->action = 0xd;
    VBODY(e->parent)->armFlags = 0;
    InitAnimationForceUpdate(e, 0);
    PutObjWork(VPARTS(e)->partA);
    PutObjWork(VPARTS(e)->partB);
}

// type0_attackEnd (0x020429a8): while the parent's low flags are set, waits in action 1 for 0x3c frames.
void type0_attackEnd(Entity *e) {
    if (VBODY(e->parent)->armFlags & 3) {
        e->action = 1;
        e->timer = 0x3c;
    }
}

// Em29 (0x020417e8): a follower whose parent raises trigger bit 0 restarts in action 6.
// Then runs the action handler and, for type 2, the two helpers below and a 0x1e-frame cycle that plays sound 0x59.
void em30_type1(Entity *e) {
    if (e->action == 0) {
        e->action = 1;
        e->spriteSettings.draw = 1;
        e->hitbox = em30_type1Hitbox;
        InitAnimationForceUpdate(e, 2);
        Enemy_SetSpriteFromTable(e);
    }
    ObjPosCopyOfs32(e->child, e, 0, 1);
    if (e->frame & 2) {
        if (VFLOWER(e)->soundPlayed != 0) {
            return;
        }
        VFLOWER(e)->soundPlayed = 1;
        EnqueueSFX(0x9c);
    } else {
        VFLOWER(e)->soundPlayed = 0;
    }
}

// em30_type2 (0x02042a5c): on the first action starts action 1 with animation 3 and sets up with
// Enemy_SetSpriteFromTable. Every frame updates the child through ObjPosCopyOfs32.

void em30_type2(Entity *e) {
    if (e->action == 0) {
        e->action = 1;
        e->spriteSettings.draw = 1;
        e->hitbox = em30_type2Hitbox;
        InitAnimationForceUpdate(e, 3);
        Enemy_SetSpriteFromTable(e);
    }
    ObjPosCopyOfs32(e->child, e, 0, 1);
}
// setUde (0x02042c18): allocates two parts, links both to this entity's parent and to this entity, copies
// this entity's position into each, and registers both. Returns FALSE when either allocation fails.

// em30_type3 (0x02042abc): a segment of the em30 chain: starts action 1 with animation 6, then every frame places itself
// between its parent and child (type2 = segment number) and, while the child is in the 0x60 or 0xa0 direction and
// flagged, shifts itself to the matching side.
void em30_type3(Entity *e) {
    Entity *parent;
    Entity *child;

    if (e->action == 0) {
        e->action = 1;
        e->spriteSettings.draw = 1;
        e->groundFxOffsetY = 8;
        e->drawFlags.shadowMode = 3;
        e->statusFlags |= 0x80;
        e->hitbox = em30_type3Hitbox;
        InitAnimationForceUpdate(e, 6);
    }
    e->spriteSettings.oamPriority = 1;
    e->spriteSettings.drawList = e->spriteSettings.oamPriority;
    UpdateAnimationSingleFrame(e);
    parent = e->parent;
    child = e->child;
    s32 quarterX = (child->x.WORD - parent->x.WORD) >> 2;
    e->x.WORD = parent->x.WORD + quarterX * e->type2;
    s32 quarterY = (child->y.WORD - parent->y.WORD) >> 2;
    e->y.WORD = parent->y.WORD + quarterY * e->type2;
    if ((VARM(child)->chainFlags & 1) == 0) {
        return;
    }
    if (child->direction == 0x60) {
        if (e->type2 == 2) {
            e->x.HALF.HI += 2;
            e->y.HALF.HI -= 4;
        } else {
            e->x.HALF.HI += 4;
            e->y.HALF.HI -= 6;
        }
    } else if (child->direction == 0xa0) {
        if (e->type2 == 2) {
            e->x.HALF.HI -= 2;
            e->y.HALF.HI -= 4;
        } else {
            e->x.HALF.HI -= 4;
            e->y.HALF.HI -= 6;
        }
    }
    e->spriteSettings.oamPriority = 2;
    e->spriteSettings.drawList = e->spriteSettings.oamPriority;
}

// Em29 (0x020417e8): a follower whose parent raises trigger bit 0 restarts in action 6.
// Then runs the action handler and, for type 2, the two helpers below and a 0x1e-frame cycle that plays sound 0x59.
BOOL setUde(Entity *e) {
    Entity *first;
    Entity *second;
    if ((first = GetObjWork()) != NULL && (second = GetObjWork2(first)) != NULL) {
        first->objKind = 3;
        second->objKind = 3;
        first->objId = 0x30;
        second->objId = 0x30;
        first->type = 3;
        second->type = 3;
        first->type2 = 2;
        second->type2 = 3;
        first->parent = e->parent;
        second->parent = e->parent;
        first->child = e;
        second->child = e;
        VARM(second)->startDirection = e->direction;
        ObjPosCopy(e, first);
        ObjPosCopy(e, second);
        RegistObjWork(4, first);
        RegistObjWork(4, second);
        return TRUE;
    }
    return FALSE;
}

// setFlower (0x02042cc8): like setUde with different types and directions. Stores the
// two parts in this entity's part slots and plays sound 0xa2.

int setFlower(Entity *e) {
    Entity *first;
    Entity *second;
    if ((first = GetObjWork()) != NULL && (second = GetObjWork2(first)) != NULL) {
        first->objKind = 3;
        second->objKind = 3;
        first->objId = 0x30;
        second->objId = 0x30;
        first->type = 1;
        second->type = 2;
        first->parent = e->parent;
        second->parent = e->parent;
        first->child = e;
        second->child = e;
        ObjPosCopy(e, first);
        ObjPosCopy(e, second);
        RegistObjWork(4, first);
        RegistObjWork(4, second);
        VPARTS(e)->partA = first;
        VPARTS(e)->partB = second;
        EnqueueSFX(0xa2);
        return 1;
    }
    return 0;
}
// Enemy_SetSpriteFromTable (0x02042d7c): picks the sprite index from em30_spriteTable by the child's state and this type,
// and copies it into the second sprite index field.

void Enemy_SetSpriteFromTable(Entity *e) {
    e->spriteSettings.basePalette = em30_spriteTable[VARM(e->child)->colorIndex + e->type - 1];
    e->spriteSettings.palette = e->spriteSettings.basePalette;
}

// flowerTamaSet (0x02042f30): picks one of three spawn groups at random. Group 0 makes three type-2 parts
// (the two side ones are offset from this entity), group 1 makes three type-3 parts, and group 2 makes four type-1
// parts placed at this entity's position and plays sound 0x9f.

// damageCheck (0x02042dc8): checks both parts of the boss (the entities at 0x78 and 0x7c) for a hit of the matching
// kind. Only when both parts were hit by the same attack does the boss take damage: the parent gets its invulnerability
// frames from the knockback of the attack (copied to the child), loses the damage (halved outside wireless mode),
// resets its direction and drops rupees.
void damageCheck(Entity *e) {
    int hitFlags = 0;
    {
        Entity *partA = VPARTS(e)->partA;
        u8 contactA = partA->contactFlags;
        if ((contactA & 0x80) && (u16)(contactA - 0x84) <= 0x9f) {
            hitFlags |= 0x10;
            if (partA->spriteSettings.basePalette - 7 == partA->contactedEntity->type) {
                hitFlags |= 1;
            }
        }
    }
    {
        Entity *partB = VPARTS(e)->partB;
        u8 contactB = partB->contactFlags;
        if ((contactB & 0x80) && (u16)(contactB - 0x84) <= 0x9f) {
            hitFlags |= 0x20;
            if (partB->spriteSettings.basePalette - 7 == partB->contactedEntity->type) {
                hitFlags |= 2;
            }
        }
    }
    if (hitFlags == 0) {
        return;
    }
    if ((hitFlags & 3) != 3) {
        return;
    }
    u8 allFlags = 0xff;
    e->parent->contactFlags = allFlags;
    s32 invulnerableFrames = VPARTS(e)->partA->contactedEntity->attackKnockback;
    if (invulnerableFrames < 0) {
        invulnerableFrames = 0xef - allFlags - invulnerableFrames;
    } else {
        invulnerableFrames = invulnerableFrames + 16;
    }
    e->parent->iframes = invulnerableFrames;
    e->child->iframes = e->parent->iframes;
    u8 damageB = VPARTS(e)->partB->contactedEntity->attackDamage;
    u8 damage = VPARTS(e)->partA->contactedEntity->attackDamage;
    if (damage <= damageB) {
        damage = damageB;
    }
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        damage = damage >> 1;
    }
    if (e->parent->health > damage) {
        e->parent->health -= damage;
    } else {
        e->parent->health = 0;
    }
    e->knockbackDirection = 0;
    EmBossDropRupee(e, W(e)->bossDropCount[0]++, 0, 8);
    EnqueueSFX(0x2d);
}

// FAKE MATCH: Random takes no argument, but these call sites only match when a value is in r0 at the call.
// Revisit once the real source shape is known (see docs/nonmatching/fake_random_arg.md).
#define RANDOM_WITH_ARG(x) (((u32 (*)(u32))Random)((u32)(x)))

// Em29 (0x020417e8): a follower whose parent raises trigger bit 0 restarts in action 6.
// Then runs the action handler and, for type 2, the two helpers below and a 0x1e-frame cycle that plays sound 0x59.
void flowerTamaSet(Entity *e) {
    Entity *spawned;
    switch (RANDOM_WITH_ARG((u32)e) % 3) {
    case 0:
        spawned = GetTamaWork(5);
        if (spawned != NULL) {
            spawned->type = 2;
            spawned->type2 = 1;
            spawned->direction = 0x10;
            spawned->parent = e;
            ObjPosCopy(e, spawned);
        }
        spawned = GetTamaWork(5);
        if (spawned != NULL) {
            spawned->type = 2;
            spawned->type2 = 1;
            spawned->direction = 0x10;
            spawned->parent = e;
            ObjPosCopyOfs32(e, spawned, -0xc0000, 0);
        }
        spawned = GetTamaWork(5);
        if (spawned != NULL) {
            spawned->type = 2;
            spawned->type2 = 1;
            spawned->direction = 0x10;
            spawned->parent = e;
            ObjPosCopyOfs32(e, spawned, 0xc0000, 0);
        }
        break;
    case 1:
        spawned = GetTamaWork(5);
        if (spawned != NULL) {
            spawned->type = 3;
            spawned->type2 = 1;
            spawned->direction = 0x10;
            spawned->parent = e;
            ObjPosCopy(e, spawned);
        }
        spawned = GetTamaWork(5);
        if (spawned != NULL) {
            spawned->type = 3;
            spawned->type2 = 1;
            spawned->direction = 0xd;
            spawned->parent = e;
            ObjPosCopy(e, spawned);
        }
        spawned = GetTamaWork(5);
        if (spawned != NULL) {
            spawned->type = 3;
            spawned->type2 = 1;
            spawned->direction = 0x13;
            spawned->parent = e;
            ObjPosCopy(e, spawned);
        }
        break;
    case 2:
        spawned = GetTamaWork(0xb);
        if (spawned != NULL) {
            spawned->type = 1;
            spawned->direction = 0x14;
            ObjPosCopy(e, spawned);
        }
        spawned = GetTamaWork(0xb);
        if (spawned != NULL) {
            spawned->type = 1;
            spawned->direction = 0x12;
            ObjPosCopy(e, spawned);
        }
        spawned = GetTamaWork(0xb);
        if (spawned != NULL) {
            spawned->type = 1;
            spawned->direction = 0xe;
            ObjPosCopy(e, spawned);
        }
        spawned = GetTamaWork(0xb);
        if (spawned != NULL) {
            spawned->type = 1;
            spawned->direction = 0xc;
            ObjPosCopy(e, spawned);
        }
        EnqueueSFX(0x9f);
        break;
    }
}
// Em30CheckAttack (0x02043148): true for a part (tags 3/0x30, type 0, action 0xb) whose phase timer is past 0x5a.

BOOL Em30CheckAttack(Entity *e) {
    if (e->objKind == 3 && e->objId == 0x30 && e->type == 0 && e->action == 0xb) {
        if (W(e)->phaseTimer > 0x5a) {
            return TRUE;
        }
    }
    return FALSE;
}

// Em30GetRightColor (0x02043184): the sprite index of part B for a part with tags 3/0x30, or 0xff otherwise.

u8 Em30GetRightColor(Entity *e) {
    if (e->objKind != 3 || e->objId != 0x30) {
        return 0xff;
    }
    return VPARTS(e)->partB->spriteSettings.basePalette - 7;
}

// Enemy_RunHandlerTable (0x020431b8): runs this entity's handler from em31_handlerTable.

void Enemy_RunHandlerTable(Entity *e) {
    EnemyFunctionHandler(e, em31_handlerTable);
}

// em31_normal (0x020431cc): runs the handler for this entity's action from em31_stateTable.

void em31_normal(Entity *e) {
    em31_stateTable[e->action](e);
}

// em31_damage (0x020431e8): a contact byte from 0x84 up to 0x22 (wrapping past 0xff) sets the direction from
// unk_3e, may flip bit 2 of the sprite settings, and spawns an effect at this entity. Contact 0x80 turns this entity by
// two steps. Then the generic knockback handler runs.

void em31_damage(Entity *e) {
    u8 contact = e->contactFlags;
    u8 offset = contact - 0x84;
    if (offset <= 0x9e) {
        e->direction = e->knockbackDirection;
        if (e->knockbackDirection & 0xf) {
            SPRITE_BIT2(e)->bit2 = ((e->knockbackDirection >> 4) ^ 1) & 1;
        }
        e->speed = 0x480;
        u8 value;
        if (e->type != 0) {
            value = em31_typeFx[e->type - 1];
        } else {
            value = em31_randomFx[RANDOM_WITH_ARG(e->speed) & 0xf];
        }
        Entity *fx = GetSetWork(0, value, 1);
        if (fx != NULL) {
            fx->direction = (e->direction ^ 0x10) | 0x80;
            ObjPosCopy(e, fx);
        }
    } else if (contact == 0x80) {
        int step = (RANDOM_WITH_ARG(offset) & 1) ? 2 : -2;
        u8 turned = e->direction + (u8)step;
        e->direction = turned & 0x1f;
    }
    GenericKnockback(e, em31_handlerTable);
}

// em31_move (0x020433dc): animates, runs honyaMove, and removes the entity when it is outside the
// box around (0x168, 0x190) of size (0x120, 0xd0).
