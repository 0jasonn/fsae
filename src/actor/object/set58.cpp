#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "actor/object/set58.h"
#include "game/yousei.h"
#include "engine/display_state.h"
#include "engine/entity.h"
#include "game/rank_api.h"

// Actor set58: the parts of a fairy scene on water, one per type: the body, the wings (hane), ripples (hamon,
// sazanami), the fairy orb (youseidama) with its aura and lights (hikari, tamahikari), the splash (milkcrown), the orbs
// given to the players (kougyoku) and small fairies. The bits of area mask 0 move the scene from step to step.

void sazanami_init(Entity *e);
void sazanami_move(Entity *e);
void kougyoku2_fairy_init(Entity *e);
void kougyoku2_fairy_fuwafuwa(Entity *e);
void hane_init(Entity *e);
void hane_open(Entity *e);
void set58_nop(Entity *e);
void youseidama_init(Entity *e);
void youseidama_up(Entity *e);
void youseidama_move(Entity *e);
void hamon_init(Entity *e);
void set58_hamonUpdate(Entity *e);
void set58_body(Entity *e);
void set58_hane(Entity *e);
void set58_hamon(Entity *e);
void set58_youseidama(Entity *e);
void set58_aura(Entity *e);
void set58_milkcrown(Entity *e);
void set58_sazanami(Entity *e);
void set58_hikari(Entity *e);
void set58_tamahikari(Entity *e);
void set58_kougyoku(Entity *e);
void set58_fairy(Entity *e);
void body_init(Entity *e);
void body_sazanami(Entity *e);
void body_hikari(Entity *e);
void body_wait(Entity *e);
void body_appearwait(Entity *e);
void body_move(Entity *e);
void aura_init(Entity *e);
void aura_up(Entity *e);
void aura_move(Entity *e);
void kougyoku_init(Entity *e);
void kougyoku_move(Entity *e);
void kougyoku_wait(Entity *e);
void kougyoku_down(Entity *e);
void tamahikari_init(Entity *e);
void tamahikari_move(Entity *e);
void kougyoku2_move(Entity *e);
void kougyoku2_wait(Entity *e);
void kougyoku2_down(Entity *e);
void kougyoku2_key(Entity *e);
void hikari_init(Entity *e);
void hikari_move(Entity *e);
void milkcrown_init(Entity *e);
void milkcrown_move(Entity *e);

static const u16 set58_cgIdsB[] = {32, 33, 0, 34, 0, 0, 0}; // indexed by gameState.stageNo
static const EntityFunc set58_sazanamiActions[] = {sazanami_init, sazanami_move}; // indexed by e->action

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 set58_anim0[] = {0, 15, 0, 0, 1, 15, 0, 0, 2, 15, 0, 0, 3, 15, 0, 0x80, 0x10, 0};
static const u8 set58_anim1[] = {0, 15, 0, 0, 1, 15, 0, 0, 2, 15, 0, 0, 3, 15, 0, 0x80, 0x10, 0};
static const u8 set58_anim2[] = {0, 255, 0, 0x80, 4, 0};
static const u8 set58_anim3[] = {
    0, 4, 0, 0, 1, 4, 0, 0, 2, 4, 0, 0, 3, 4, 0, 0, 4, 4, 0, 0, 5, 4, 0, 0,
    4, 4, 0, 0x80, 0x1c, 0,
};
static const u8 set58_anim4[] = {
    0, 3, 0, 0, 1, 5, 0, 0, 2, 4, 0, 0, 3, 4, 0, 0, 4, 4, 0, 0, 5, 5, 0, 0,
    6, 5, 0, 0, 7, 5, 0, 0, 7, 255, 0, 0x80, 0x24, 0,
};
static const u8 set58_anim5[] = {0, 10, 0, 0, 1, 10, 0, 0, 2, 10, 0, 0x80, 0xc, 0};
static const u8 set58_anim6[] = {0, 2, 0, 0, 1, 2, 0, 0x80, 8, 0};
static const u8 set58_anim7[] = {
    0, 2, 0, 0, 1, 2, 0, 0, 2, 2, 0, 0, 3, 2, 0, 0, 4, 2, 0, 0, 5, 2, 0, 0,
    2, 2, 0, 0, 3, 2, 0, 0x80, 0x20, 0,
};
static const u8 set58_anim8[] = {0, 255, 0, 0x80, 4, 0};
static const u8 set58_anim9[] = {
    0, 4, 0, 0, 1, 4, 0, 0, 2, 4, 0, 0, 3, 4, 0, 0, 4, 4, 0, 0, 5, 4, 0, 0,
    6, 4, 0, 0, 7, 4, 0, 0x80, 0x20, 0,
};
static const u8 set58_anim10[] = {
    0, 9, 0, 0, 1, 9, 0, 0, 2, 9, 0, 0, 3, 9, 0, 0, 4, 5, 0, 0, 5, 4, 0, 0,
    6, 9, 0, 0, 7, 5, 0, 0, 8, 4, 0, 0x80, 0x24, 0,
};
extern const u8 *const set58_anims5[] = {set58_anim7};

static const u16 set58_kougyokuTable[] = {3, 3, 6, 1, 0, 3, 2}; // indexed by rank
extern const u8 *const set58_anims3[] = {set58_anim8};

static EntityFunc set58_fairyActions[] = {kougyoku2_fairy_init, kougyoku2_fairy_fuwafuwa}; // indexed by e->action
static const EntityFunc set58_haneActions[] = {hane_init, hane_open, set58_nop}; // indexed by e->action
// Indexed by e->action
static const EntityFunc set58_youseidamaActions[] = {youseidama_init, youseidama_up, youseidama_move};
extern const u8 *const set58_anims7[] = {set58_anim10};

static const EntityFunc set58_hamonActions[] = {hamon_init, set58_hamonUpdate}; // indexed by e->action
// Indexed by e->type
static const EntityFunc set58_typeActions[] = {
    set58_body, set58_hane, set58_hamon, set58_youseidama, set58_aura, set58_milkcrown, set58_sazanami, set58_hikari,
    set58_tamahikari, set58_kougyoku, set58_fairy, set58_body,
};
static const s16 set58_sazanamiOffsets[] = {0, 0, -32, -8, 16, 20, 24, -12, -16, 24}; // indexed by timer (x, y pairs)
// Indexed by e->action
static const EntityFunc set58_bodyActions[] = {
    body_init, body_sazanami, body_hikari, body_wait, body_appearwait, body_move,
};
static const EntityFunc set58_auraActions[] = {aura_init, aura_up, aura_move, PutObjWork}; // indexed by e->action
// Indexed by e->action
static const EntityFunc set58_kougyokuActions[] = {kougyoku_init, kougyoku_move, kougyoku_wait, kougyoku_down};
extern const u8 *const set58_anims9[] = {set58_anim3};

extern const u8 *const set58_anims6[] = {set58_anim1};

static const u16 set58_cgIdsA[] = {54, 55, 0, 56, 0, 0, 0, 0, 0, 0, 0, 0}; // indexed by gameState.stageNo
static const EntityFunc set58_tamahikariActions[] = {tamahikari_init, tamahikari_move}; // indexed by e->action
static u8 set58_fairyDirOffsets[] = {0xfe, 0xff, 1, 2}; // -2, -1, 1, 2 added to the direction, indexed by Random() & 3
// Indexed by e->action
static const EntityFunc set58_kougyoku2Actions[] = {
    kougyoku_init, kougyoku2_move, kougyoku2_wait, kougyoku2_down, kougyoku2_key,
};
static const EntityFunc set58_hikariActions[] = {hikari_init, hikari_move}; // indexed by e->action
extern const u8 *const set58_anims0[] = {set58_anim6};

extern const u8 *const set58_anims8[] = {set58_anim5};

static const EntityFunc set58_milkcrownActions[] = {milkcrown_init, milkcrown_move}; // indexed by e->action
extern const u8 *const set58_anims10[] = {set58_anim0};

extern const u8 *const set58_anims1[] = {set58_anim4};

extern const u8 *const set58_anims4[] = {set58_anim9};

extern const u8 *const set58_anims2[] = {set58_anim2};

// Runs the handler of the actor's type. (Provisional name.)
void Set58(Entity *e) {
    set58_typeActions[e->type](e);
}

// Runs the handler of the body's current action.
void set58_body(Entity *e) {
    set58_bodyActions[e->action](e);
}

// Resets the scene state and loads the body graphics. When all players have cleared difficulty 2, the type 0xb body
// takes its place.
void body_init(Entity *e) {
    set58_actionInit(e);
    set58_bodyState[0x30] = 0xff;
    set58_bodyState[0x31] = 0xff;
    set58_bodyState[0x32] = 0;
    set58_bodyState[0x34] = 0xff;
    set58_bodyState[0x35] = 0xff;
    set58_bodyState[0x36] = 0;
    e->timer = 0;
    V58(e)->countdown = 0x122;
    em12_typeMasks[0] = 0;
    if (e->type == 0xb) {
        CgLoad(set58_cgIdsA[gameState.stageNo]);
        return;
    }
    if (allPlayersClearedDifficulty2() != 0) {
        Entity *child = GetSetWork(0x58, 0xb, 0);
        if (child == NULL) {
            return;
        }
        ObjPosCopyOfs32(e, child, 0, 0);
        PutObjWork(e);
    } else {
        CgLoad(set58_cgIdsB[gameState.stageNo]);
    }
}

// Once bit 4 of area mask 0 is set, counts down and creates ripples at set times and places (set58_sazanamiOffsets); at
// 0 goes on to action 2.
void body_sazanami(Entity *e) {
    Entity *ripple;
    if (!(em12_typeMasks[0] & 0x10)) {
        return;
    }
    if (V58(e)->countdown != 0) {
        V58(e)->countdown--;
    }
    switch (V58(e)->countdown) {
        case 0:
            e->action = 2;
            return;
        case 0x82:
        case 0x96:
        case 0xaa:
        case 0xd2:
        case 0x121:
            break;
        case 0x104:
            return;
        default:
            return;
    }
    ripple = GetSetWork(0x58, 6, 0);
    if (ripple == NULL) {
        return;
    }
    ObjPosCopyOfs32(e, ripple, set58_sazanamiOffsets[e->timer] << 16, set58_sazanamiOffsets[e->timer + 1] << 16);
    e->timer += 2;
}

// Creates the light (type 7) below the body and goes on to body_wait.
void body_hikari(Entity *e) {
    Entity *child;

    child = GetSetWork(0x58, 7, 0);
    if (child == NULL) {
        return;
    }
    ObjPosCopyOfs32(e, child, 0, 0x80000);
    e->action = 3;
}

// Waits for bit 0 of area mask 0, then shows the body with a fade, a sound and a ripple.
void body_wait(Entity *e) {
    Entity *child;

    if ((em12_typeMasks[0] & 1) == 0) {
        return;
    }
    child = GetSetWork(0x58, 2, 0);
    if (child == NULL) {
        return;
    }
    ObjPosCopy(e, child);
    FadeSet(2, 4);
    SoundReq(0x218);
    e->action = 4;
    e->timer = 0x3c;
    e->spriteSettings.draw = 1;
}

// After 60 frames creates the wings (not when all players have cleared difficulty 2) and goes on to body_move.
void body_appearwait(Entity *e) {
    Entity *child;

    UpdateAnimationSingleFrame(e);
    if (e->timer != 0) {
        e->timer--;
        return;
    }
    if (allPlayersClearedDifficulty2() != 0) {
        e->action = 5;
        e->timer = 0x78;
        e->subtimer = 0;
        return;
    }
    child = GetSetWork(0x58, 1, 0);
    if (child == NULL) {
        return;
    }
    ObjPosCopyOfs32(e, child, 0, -0x140000);
    e->action = 5;
    e->timer = 0x78;
    e->subtimer = 0;
}

// Animates. After the first wait, creates the orb (type 9) once bit 6 of area mask 0 is set, and when all players have
// cleared difficulty 2 sets bit 5.
void body_move(Entity *e) {
    Entity *child;

    if (e->timer != 0) {
        e->timer--;
    } else {
        if (e->subtimer == 0 && (em12_typeMasks[0] & 0x40)) {
            child = GetSetWork(0x58, 9, 0);
            if (child != NULL) {
                ObjPosCopyOfs32(e, child, 0, -0x4c0000);
                child->parent = e;
                e->subtimer = 1;
            }
        }
        if (V58(e)->countdown == 0) {
            if (allPlayersClearedDifficulty2() != 0) {
                em12_typeMasks[0] |= 0x20;
                V58(e)->countdown = 1;
            }
        }
    }
    UpdateAnimationSingleFrame(e);
}

// Runs the handler of the wing's current action.
void set58_hane(Entity *e) {
    set58_haneActions[e->action](e);
}

// hane_init (0x0207379c): wing of the set58 scene. Shows the sprite with sprite word field bits 10-11 = 1, sets two
// display registers of the display control block, and starts the affine setup (scale 0x400 x 0x100, angle 0).
void hane_init(Entity *e) {
    set58_actionInit(e);
    e->drawFlags.sortPriority = 1;
    e->spriteSettings.draw = 1;
    *(u32 *)&e->spriteSettings = (*(u32 *)&e->spriteSettings & ~0xc00) | 0x400;
    displayStatePtr->blendCnt = 0xf40;
    displayStatePtr->blendAlpha = 0x809;
    AllocAffineSlot(e);
    e->speed = 0x400;
    scrollArgs.data[0] = 0x400;
    scrollArgs.data[1] = 0x100;
    scrollArgs.data[2] = 0;
    ObjAffineSet2(&scrollArgs, e);
}

extern KnifeObjAffineSrcData scrollArgs;     // scrollArgs

// Opens the wing by changing its x scale from 0x400 to 0x100, then sets bit 5 of area mask 0.
void hane_open(Entity *e) {
    s32 speed;

    speed = e->speed - 0x20;
    e->speed = speed;
    if (speed == 0x100) {
        e->action = 2;
        FreeAffineSlot(e);
        em12_typeMasks[0] |= 0x20;
        return;
    }
    scrollArgs.data[0] = speed;
    scrollArgs.data[1] = 0x100;
    scrollArgs.data[2] = 0;
    ObjAffineSet2(&scrollArgs, e);
}

// Empty: the last action of the wing. (Provisional name.)
void set58_nop(Entity *e) {
}

// Runs the handler of the ripple's current action. (Provisional name.)
void set58_hamon(Entity *e) {
    set58_hamonActions[e->action](e);
}

// Shows the ripple.
void hamon_init(Entity *e) {
    set58_actionInit(e);
    e->spriteSettings.draw = 1;
    e->drawFlags.sortPriority = 0;
}

// Animates the ripple. (Provisional name.)
void set58_hamonUpdate(Entity *e) {
    UpdateAnimationSingleFrame(e);
}

// Runs the handler of the fairy orb's current action. (Provisional name.)
void set58_youseidama(Entity *e) {
    set58_youseidamaActions[e->action](e);
}

// Creates the orb's aura and shows the orb, in the next palette when all players have cleared difficulty 2.
void youseidama_init(Entity *e) {
    Entity *child;
    child = GetSetWork(0x58, 4, 0);
    if (child != NULL) {
        ObjPosCopy(e, child);
        child->parent = e;
        set58_actionInit(e);
        e->subtimer = 0;
        e->spriteSettings.draw = 1;
    }
    if (allPlayersClearedDifficulty2() == 0) {
        return;
    }
    e->spriteSettings.palette = e->spriteSettings.palette + 1;
}

// Rises; at height 10 makes the splash (type 5), at height 20 plays a sound and goes on to youseidama_move.
void youseidama_up(Entity *e) {
    UpdateAnimationSingleFrame(e);
    e->z.WORD -= 0x8000;
    if (e->z.HALF.HI == -20) {
        e->action = 2;
        SoundReq(allPlayersClearedDifficulty2() != 0 ? 0x23a : 0x214);
        return;
    }
    if (e->z.HALF.HI != -10 || e->subtimer != 0) {
        return;
    }
    {
        Entity *child = GetSetWork(0x58, 5, 0);
        if (child == NULL) {
            return;
        }
        ObjPosCopyOfs32(e, child, 0, 0x40000);
    }
    e->subtimer = 1;
}

// Animates and gives off lights until bit 0 of area mask 0 is set, then removes itself.
void youseidama_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    setYouseiEffect(e);
    if (em12_typeMasks[0] & 1) {
        PutObjWork(e);
    }
}

// Runs the handler of the aura's current action.
void set58_aura(Entity *e) {
    set58_auraActions[e->action](e);
}

// Shows the aura, in the next palette when all players have cleared difficulty 2.
void aura_init(Entity *e) {
    set58_actionInit(e);
    e->drawFlags.sortPriority = 0;
    e->spriteSettings.draw = 1;
    if (allPlayersClearedDifficulty2() == 0) {
        return;
    }
    e->spriteSettings.palette = e->spriteSettings.palette + 1;
}

// Follows the orb; once at height 20 starts a 90-frame affine stretch.
void aura_up(Entity *e) {
    ObjPosCopy(e->parent, e);
    if (e->z.HALF.HI != -20) {
        return;
    }
    e->action = 2;
    e->timer = 0x5a;
    AllocAffineSlot(e);
    {
        u32 word = *(u32 *)&e->spriteSettings;
        u32 field = (word << 22) >> 30;
        field |= 2;
        word &= ~0x300;
        word |= (field << 30) >> 22;
        *(u32 *)&e->spriteSettings = word;
    }
    e->speed = 0x1000000;
    scrollArgs.data[0] = 0x100;
    scrollArgs.data[1] = 0x100;
    scrollArgs.data[2] = 0;
    ObjAffineSet2(&scrollArgs, e);
}

// Changes the y scale each frame; at the end sets bit 0 of area mask 0 and frees the affine slot.
void aura_move(Entity *e) {
    s32 speed;

    e->timer--;
    if (e->timer == 0) {
        em12_typeMasks[0] |= 1;
        e->action = 3;
        FreeAffineSlot(e);
        return;
    }
    speed = e->speed - 0x18000;
    e->speed = speed;
    scrollArgs.data[0] = 0x100;
    scrollArgs.data[1] = speed >> 16;
    scrollArgs.data[2] = 0;
    ObjAffineSet2(&scrollArgs, e);
}

// Runs the handler of the splash's current action.
void set58_milkcrown(Entity *e) {
    set58_milkcrownActions[e->action](e);
}

// Shows the splash (a milk crown) with its sound.
void milkcrown_init(Entity *e) {
    set58_actionInit(e);
    e->spriteSettings.draw = 1;
    e->z.HALF.HI = 0;
    e->drawFlags.sortPriority = 1;
    SoundReq(0x213);
}

// Animates once, then removes itself.
void milkcrown_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame & 0x80) {
        PutObjWork(e);
    }
}

// Runs the handler of the ripple's current action.
void set58_sazanami(Entity *e) {
    set58_sazanamiActions[e->action](e);
}

// Shows the ripple.
void sazanami_init(Entity *e) {
    set58_actionInit(e);
    e->spriteSettings.draw = 1;
    e->drawFlags.sortPriority = 0;
}

// Animates until bit 1 of area mask 0 is set, then removes itself.
void sazanami_move(Entity *e) {
    if (em12_typeMasks[0] & 2) {
        PutObjWork(e);
    } else {
        UpdateAnimationSingleFrame(e);
    }
}

// Runs the handler of the light's current action.
void set58_hikari(Entity *e) {
    set58_hikariActions[e->action](e);
}

// Shows the light for 120 frames, with a sound.
void hikari_init(Entity *e) {
    set58_actionInit(e);
    e->timer = 0x78;
    e->spriteSettings.draw = 1;
    e->drawFlags.sortPriority = 1;
    if (allPlayersClearedDifficulty2() != 0) {
        e->spriteSettings.palette = e->spriteSettings.palette + 1;
    }
    SoundReq(0x212);
}

// After the wait, creates the fairy orb, sets bit 1 of area mask 0 and removes itself.
void hikari_move(Entity *e) {
    Entity *child;

    UpdateAnimationSingleFrame(e);
    if (e->timer != 0) {
        e->timer--;
        return;
    }
    child = GetSetWork(0x58, 3, 0);
    if (child == NULL) {
        return;
    }
    ObjPosCopyOfs32(e, child, 0, -0x80000);
    em12_typeMasks[0] |= 2;
    PutObjWork(e);
}

// Runs the handler of the orb light's current action.
void set58_tamahikari(Entity *e) {
    set58_tamahikariActions[e->action](e);
}

// Shows the orb light.
void tamahikari_init(Entity *e) {
    set58_actionInit(e);
    e->spriteSettings.draw = 1;
    e->drawFlags.sortPriority = 1;
}

// Animates once, then removes itself.
void tamahikari_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame & 0x80) {
        PutObjWork(e);
    }
}

extern const s16 trigTable[];                     // trigTable, indexed by timer + 0x40

// Fairy spot: the fairy floats around the point it was spawned at.
typedef struct Vars_Set58Fairy {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ s16 homeX; // x of the spot
    /* 62 */ s16 homeY; // y of the spot
} Vars_Set58Fairy;

// Runs the handler of the current action: type2 0 is the orb from the fairy, else a player's orb, which also animates.
void set58_kougyoku(Entity *e) {
    if (e->type2 == 0) {
        set58_kougyokuActions[e->action](e);
    } else {
        set58_kougyoku2Actions[e->action](e);
        UpdateAnimationSingleFrame(e);
    }
}

// Shows the orb in the palette of the rank (for rank 3 of the stage too).
void kougyoku_init(Entity *e) {
    s32 rank;

    set58_actionInit(e);
    e->spriteSettings.draw = 1;
    e->spriteSettings.oamPriority = 0;
    e->spriteSettings.drawList = 0;
    e->drawFlags.sortPriority = 3;
    e->speed = 0x80;
    e->direction = 0x10;
    rank = RankCheck();
    if (rank == 3) {
        rank = (u8)(rank + gameState.stageNo);
    }
    e->spriteSettings.basePalette = set58_kougyokuTable[rank];
    e->spriteSettings.palette = e->spriteSettings.basePalette;
}

// Moves down to 0x18 below its parent, then creates an orb for every player and hides.
void kougyoku_move(Entity *e) {
    u16 i;
    Entity *child;

    if (e->type2 == 0 && e->unk_16 == 0) {
        e->unk_16 = 1;
        SoundReq(0x215);
    }
    UpdateAnimationSingleFrame(e);
    MoveDir(e);
    if (e->parent->y.HALF.HI + 0x18 != e->y.HALF.HI) {
        return;
    }
    for (i = 0; i < gameState.playerCount; i++) {
        child = GetSetWork(0x58, 9, 1);
        if (child != NULL) {
            ObjPosCopy(e, child);
            child->child = playerWork[i].entity;
        }
    }
    e->action = 2;
    e->timer = 0x5a;
    e->spriteSettings.draw = 0;
}

// After 90 frames sets bit 2 of area mask 0.
void kougyoku_wait(Entity *e) {
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    e->action = 3;
    e->timer = 0x3c;
    em12_typeMasks[0] |= 4;
}

// After 60 frames sets bit 3 of area mask 0 and removes itself.
void kougyoku_down(Entity *e) {
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    em12_typeMasks[0] |= 8;
    PutObjWork(e);
}

// Flies to the point 0x20 above its player.
void kougyoku2_move(Entity *e) {
    Entity *child;

    child = e->child;
    if (child->x.HALF.HI == e->x.HALF.HI && child->y.HALF.HI - 0x20 == e->y.HALF.HI) {
        e->action = 2;
        return;
    }
    e->direction = CalculateDirectionTo(e->x.HALF.HI, e->y.HALF.HI, child->x.HALF.HI, child->y.HALF.HI - 0x20);
    MoveDir(e);
}

// Waits for bit 2 of area mask 0, then starts to come down.
void kougyoku2_wait(Entity *e) {
    if (!(em12_typeMasks[0] & 4)) {
        return;
    }
    e->action = 3;
    e->timer = 0x14;
    e->direction = 0x10;
}

// Comes down for 20 frames; once bit 3 of area mask 0 is set, creates the set59 picture there.
void kougyoku2_down(Entity *e) {
    Entity *child;

    if (e->timer != 0) {
        e->timer--;
        MoveDir(e);
        return;
    }
    if (!(em12_typeMasks[0] & 8)) {
        return;
    }
    child = GetSetWork(0x59, 0, 0);
    if (child == NULL) {
        return;
    }
    ObjPosCopy(e, child);
    child->y.WORD += 1;
    e->action = 4;
    e->timer = 0x3c;
}

// Removes itself after 60 frames.
void kougyoku2_key(Entity *e) {
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    PutObjWork(e);
}

// Runs the handler of the small fairy's current action.
void set58_fairy(Entity *e) {
    set58_fairyActions[e->action](e);
}

// Remembers the spot it was made at, takes a random direction and shows the fairy.
void kougyoku2_fairy_init(Entity *e) {
    Vars_Set58Fairy *v = VARS(Vars_Set58Fairy, e);

    e->spriteSettings.draw = 1;
    e->spriteSettings.oamPriority = 1;
    e->spriteSettings.drawList = 0;
    v->homeX = e->x.HALF.HI;
    v->homeY = e->y.HALF.HI;
    e->direction = Random() & 0x1f;
    e->speed = 0x20;
    set58_actionInit(e);
    if (allPlayersClearedDifficulty2() != 0) {
        e->spriteSettings.palette = e->spriteSettings.palette + 1;
    }
}

// Drifts and bobs around its spot; when it strays, heads back with a random error (fuwafuwa: floating softly).
void kougyoku2_fairy_fuwafuwa(Entity *e) {
    Vars_Set58Fairy *v = VARS(Vars_Set58Fairy, e);

    MoveDir(e);
    UpdateAnimationSingleFrame(e);
    if ((u16)(v->homeX - e->x.HALF.HI) > 12 || (u16)(v->homeY - e->y.HALF.HI) > 12) {
        e->direction = CalculateDirectionTo(e->x.HALF.HI, e->y.HALF.HI, v->homeX, v->homeY);
        e->direction = (e->direction + set58_fairyDirOffsets[Random() & 3]) & 0x1f;
    }
    e->z.HALF.HI = ((trigTable[e->timer + 0x40] << 2) >> 8) - 8;
    e->timer++;
}

// Sets action 1 and starts animation 0. (Provisional name.)
void set58_actionInit(Entity *e) {
    e->action = 1;
    InitAnimationForceUpdate(e, 0);
}

// Every 48 frames creates an orb light (type 8) at the fairy orb.
void setYouseiEffect(Entity *e) {
    Entity *child;

    if (e->timer != 0) {
        e->timer--;
        return;
    }
    child = GetSetWork(0x58, 8, 0);
    if (child == NULL) {
        return;
    }
    ObjPosCopy(e, child);
    e->timer = 0x30;
}
