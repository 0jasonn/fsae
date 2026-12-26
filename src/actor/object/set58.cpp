#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "actor/object/set58.h"
#include "game/yousei.h"
#include "engine/display_state.h"
#include "engine/entity.h"
#include "game/rank_api.h"

// set58.cpp: 0x02073390 .. 0x0207432c, 49 functions. Address -> name:
//   0x02073390 Set58, 0x020733ac set58_body, 0x020733c8 body_init, 0x020734a4 body_sazanami, 0x02073588 body_hikari,
//   0x020735c8 body_wait, 0x02073640 body_appearwait, 0x020736cc body_move, 0x02073780 set58_hane,
//   0x0207379c hane_init, 0x0207382c hane_open, 0x02073890 set58_nop, 0x02073894 set58_hamon, 0x020738b0 hamon_init,
//   0x020738dc set58_hamonUpdate, 0x020738e8 set58_youseidama, 0x02073904 youseidama_init, 0x02073984 youseidama_up,
//   0x02073a18 youseidama_move, 0x02073a4c set58_aura, 0x02073a68 aura_init, 0x02073ac0 aura_up,
//   0x02073b48 aura_move, 0x02073bbc set58_milkcrown, 0x02073bd8 milkcrown_init, 0x02073c1c milkcrown_move,
//   0x02073c40 set58_sazanami, 0x02073c5c sazanami_init, 0x02073c88 sazanami_move, 0x02073cb0 set58_hikari,
//   0x02073ccc hikari_init, 0x02073d3c hikari_move, 0x02073da8 set58_tamahikari, 0x02073dc4 tamahikari_init,
//   0x02073df4 tamahikari_move, 0x02073e18 set58_kougyoku, 0x02073e60 kougyoku_init, 0x02073efc kougyoku_move,
//   0x02073fe4 kougyoku_wait, 0x02074020 kougyoku_down, 0x02074054 kougyoku2_move, 0x020740b0 kougyoku2_wait,
//   0x020740e0 kougyoku2_down, 0x0207415c kougyoku2_key, 0x0207417c set58_fairy, 0x02074198 kougyoku2_fairy_init,
//   0x02074218 kougyoku2_fairy_fuwafuwa, 0x020742cc set58_actionInit, 0x020742e4 setYouseiEffect

// Set58 actor family (module set58), 0x02073390 .. 0x020742cc: the body, hane, hamon, youseidama, aura, milkcrown,
// sazanami, hikari, tamahikari and kougyoku actors with their helpers. Address -> name:
//   0x02073390 Set58 (provisional name; dispatches on e->type)
//   0x020733ac set58_body (original name; dispatches on e->action)
//   0x020733c8 body_init (original name)
//   0x020734a4 body_sazanami (original name)

void Set58(Entity *e) {
    set58_typeActions[e->type](e);
}

void set58_body(Entity *e) {
    set58_bodyActions[e->action](e);
}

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

// body_sazanami (0x020734a4): ripple spawner of the set58 body. Once bit 4 of the game flags is set a countdown runs;
// at fixed values of it a ripple object is created at the next (x, y) offset of set58_sazanamiOffsets, and at 0 the
// actor switches to action 2.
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

// Set58 body actions (module set58). Address -> name:
//   0x02073588 body_hikari (original name)
//   0x020735c8 body_wait (original name)
//   0x02073640 body_appearwait (original name)
//   0x020736cc body_move (original name)

void body_hikari(Entity *e) {
    Entity *child;

    child = GetSetWork(0x58, 7, 0);
    if (child == NULL) {
        return;
    }
    ObjPosCopyOfs32(e, child, 0, 0x80000);
    e->action = 3;
}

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

// Set58 hane actions (module set58). Address -> name:
//   0x02073780 set58_hane (original name; dispatches on e->action)
//   0x0207379c hane_init (original name)

extern const EntityFunc set58_haneActions[]; // set58_haneActions, indexed by e->action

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

// Set58 hane open, hamon and youseidama actions (module set58). Address -> name:
//   0x0207382c hane_open (original name)
//   0x02073890 set58_nop (provisional name, empty action)
//   0x02073894 set58_hamon (provisional name; dispatches on e->action)
//   0x020738b0 hamon_init (original name)
//   0x020738dc set58_hamonUpdate (provisional name), 0x020738e8 set58_youseidama (provisional)
//   0x02073904 youseidama_init (original name)

extern KnifeObjAffineSrcData scrollArgs;     // scrollArgs
extern const EntityFunc set58_hamonActions[]; // set58_hamonActions, indexed by e->action
extern const EntityFunc set58_youseidamaActions[]; // set58_youseidamaActions, indexed by e->action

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

void set58_nop(Entity *e) {
}

void set58_hamon(Entity *e) {
    set58_hamonActions[e->action](e);
}

void hamon_init(Entity *e) {
    set58_actionInit(e);
    e->spriteSettings.draw = 1;
    e->drawFlags.sortPriority = 0;
}

void set58_hamonUpdate(Entity *e) {
    UpdateAnimationSingleFrame(e);
}

void set58_youseidama(Entity *e) {
    set58_youseidamaActions[e->action](e);
}

// Youseidama (fairy ball) actor. Address -> name:
//   0x02073904 youseidama_init (original name)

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

// Set58 youseidama update (module set58). Address -> name:
//   0x02073984 youseidama_up (original name)
//   0x02073a18 youseidama_move (original name)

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

void youseidama_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    setYouseiEffect(e);
    if (em12_typeMasks[0] & 1) {
        PutObjWork(e);
    }
}

// Set58 aura actions (module set58). Address -> name:
//   0x02073a4c set58_aura (original name; dispatches on e->action)
//   0x02073a68 aura_init (original name)
//   0x02073ac0 aura_up (original name)
//   0x02073b48 aura_move (original name)

extern const EntityFunc set58_auraActions[]; // set58_auraActions, indexed by e->action

void set58_aura(Entity *e) {
    set58_auraActions[e->action](e);
}

void aura_init(Entity *e) {
    set58_actionInit(e);
    e->drawFlags.sortPriority = 0;
    e->spriteSettings.draw = 1;
    if (allPlayersClearedDifficulty2() == 0) {
        return;
    }
    e->spriteSettings.palette = e->spriteSettings.palette + 1;
}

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

// Set58 milkcrown, sazanami, hikari and tamahikari actors (module set58). Address -> name:
//   0x02073bbc set58_milkcrown (original name; dispatches on e->action)
//   0x02073bd8 milkcrown_init (original name)
//   0x02073c1c milkcrown_move (original name)
//   0x02073c40 set58_sazanami (original name; dispatches on e->action)
//   0x02073c5c sazanami_init (original name)
//   0x02073c88 sazanami_move (original name)
//   0x02073cb0 set58_hikari (original name; dispatches on e->action)
//   0x02073ccc hikari_init (original name)
//   0x02073d3c hikari_move (original name)
//   0x02073da8 set58_tamahikari (original name; dispatches on e->action)
//   0x02073dc4 tamahikari_init (original name)
//   0x02073df4 tamahikari_move (original name)

extern const EntityFunc set58_milkcrownActions[];  // set58_milkcrownActions, indexed by e->action
extern const EntityFunc set58_sazanamiActions[];   // set58_sazanamiActions, indexed by e->action
extern const EntityFunc set58_hikariActions[];     // set58_hikariActions, indexed by e->action
extern const EntityFunc set58_tamahikariActions[]; // set58_tamahikariActions, indexed by e->action

void set58_milkcrown(Entity *e) {
    set58_milkcrownActions[e->action](e);
}

void milkcrown_init(Entity *e) {
    set58_actionInit(e);
    e->spriteSettings.draw = 1;
    e->z.HALF.HI = 0;
    e->drawFlags.sortPriority = 1;
    SoundReq(0x213);
}

void milkcrown_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame & 0x80) {
        PutObjWork(e);
    }
}

void set58_sazanami(Entity *e) {
    set58_sazanamiActions[e->action](e);
}

void sazanami_init(Entity *e) {
    set58_actionInit(e);
    e->spriteSettings.draw = 1;
    e->drawFlags.sortPriority = 0;
}

void sazanami_move(Entity *e) {
    if (em12_typeMasks[0] & 2) {
        PutObjWork(e);
    } else {
        UpdateAnimationSingleFrame(e);
    }
}

void set58_hikari(Entity *e) {
    set58_hikariActions[e->action](e);
}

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

void set58_tamahikari(Entity *e) {
    set58_tamahikariActions[e->action](e);
}

void tamahikari_init(Entity *e) {
    set58_actionInit(e);
    e->spriteSettings.draw = 1;
    e->drawFlags.sortPriority = 1;
}

void tamahikari_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame & 0x80) {
        PutObjWork(e);
    }
}

// Set58 kougyoku (crystal ball) and kougyoku2 actors (module set58). Address -> name:
//   0x02073e18 set58_kougyoku (original name; type2 == 0 uses one action table, otherwise the kougyoku2 table)
//   0x02073e60 kougyoku_init (original name)
//   0x02073efc kougyoku_move (original name)
//   0x02073fe4 kougyoku_wait (original name)
//   0x02074020 kougyoku_down (original name)
//   0x02074054 kougyoku2_move (original name)
//   0x020740b0 kougyoku2_wait (original name)
//   0x020740e0 kougyoku2_down (original name)
//   0x0207415c kougyoku2_key (original name)
//   0x0207417c set58_fairy (original name; dispatches on e->action)
//   0x02074198 kougyoku2_fairy_init (original name)
//   0x02074218 kougyoku2_fairy_fuwafuwa (original name)

extern const EntityFunc set58_kougyokuActions[];  // set58_kougyokuActions, indexed by e->action
extern const EntityFunc set58_kougyoku2Actions[]; // set58_kougyoku2Actions, indexed by e->action
extern const u16 set58_kougyokuTable[];           // set58_kougyokuTable, indexed by rank
extern const EntityFunc set58_fairyActions[];     // set58_fairyActions, indexed by e->action
extern const u8 set58_fairyDirOffsets[];          // set58_fairyDirOffsets, indexed by Random() & 3
extern const s16 trigTable[];                     // trigTable (trigTable), indexed by timer + 0x40

// Fairy spot: the fairy floats around the point it was spawned at.
typedef struct Vars_Set58Fairy {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ s16 homeX; // x of the spot
    /* 62 */ s16 homeY; // y of the spot
} Vars_Set58Fairy;

void set58_kougyoku(Entity *e) {
    if (e->type2 == 0) {
        set58_kougyokuActions[e->action](e);
    } else {
        set58_kougyoku2Actions[e->action](e);
        UpdateAnimationSingleFrame(e);
    }
}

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

void kougyoku_wait(Entity *e) {
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    e->action = 3;
    e->timer = 0x3c;
    em12_typeMasks[0] |= 4;
}

void kougyoku_down(Entity *e) {
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    em12_typeMasks[0] |= 8;
    PutObjWork(e);
}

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

void kougyoku2_wait(Entity *e) {
    if (!(em12_typeMasks[0] & 4)) {
        return;
    }
    e->action = 3;
    e->timer = 0x14;
    e->direction = 0x10;
}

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

void kougyoku2_key(Entity *e) {
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    PutObjWork(e);
}

void set58_fairy(Entity *e) {
    set58_fairyActions[e->action](e);
}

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

// Set58 helpers (module set58). Address -> name:
//   0x020742cc set58_actionInit (provisional name; sets action 1 and forces the animation)
//   0x020742e4 setYouseiEffect (original name)

void set58_actionInit(Entity *e) {
    e->action = 1;
    InitAnimationForceUpdate(e, 0);
}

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
