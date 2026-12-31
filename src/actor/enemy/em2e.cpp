#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "actor/enemy/em2e.h"

// Actor em2e: an enemy that comes in up to four forms (type), warns before each of five randomly picked attacks (mode),
// and breaks into pieces, hiding in one of them.

typedef struct Vars_02036314 {
    /* 00 */ u8 unk_00[0x6e];
    /* 6e */ u16 unk_6e;
    /* 70 */ u8 mode;
    /* 71 */ u8 fxSpawned;
    /* 72 */ u16 homeX; // home x
    /* 74 */ s32 hideTimer;
    /* 78 */ u8 sparkTimer;
    /* 79 */ u8 displayType;
    /* 7a */ u8 sparkCount;
    /* 7b */ u8 unk_7b;
} Vars_02036314;
#define V(e) VARS(Vars_02036314, e)

#include "engine/map_state.h"

typedef struct Vars_Flag {
    /* 00 */ u8 unk_00[0x70];
    /* 70 */ s32 spawnFlag;
} Vars_Flag;

void em2e_init(Entity *e);
void em2e_gatherwait(Entity *e);
void em2e_sign(Entity *e);
void em2e_move(Entity *e);
void em2e_break(Entity *e);
void em2e_hide(Entity *e);
void em2e_die(Entity *e);

static const u16 em2e_hideTimes[] = {0x5dc, 0x4b0, 0x384, 0};
s32 em2e_type4Hidden; // flag set by em2e
static const EntityFunc em2e_actions[] = {
    em2e_init, em2e_gatherwait, em2e_sign, em2e_move, em2e_break, em2e_hide, em2e_die,
};

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 em2e_anim0[] = {0, 5, 0, 1, 1, 5, 0, 0, 0, 5, 0, 0, 2, 5, 0, 0, 3, 5, 0, 0, 4, 5, 0, 0x80, 0x18, 0};
static const u8 em2e_anim1[] = {
    43, 1, 0, 0, 5, 4, 0, 0, 43, 1, 0, 0, 6, 4, 0, 0, 43, 1, 0, 0, 7, 4, 0, 0,
    43, 1, 0, 0, 8, 4, 0, 0, 43, 1, 0, 0, 9, 4, 0, 0, 43, 1, 0, 0, 10, 4, 0, 0x80,
    0x30, 0,
};
static const u8 em2e_anim2[] = {
    44, 1, 0, 0, 12, 3, 0, 0, 44, 1, 0, 0, 13, 3, 0, 0, 44, 1, 0, 0, 14, 3, 0, 0,
    44, 1, 0, 0, 15, 3, 0, 0, 44, 1, 0, 0, 16, 3, 0, 0x80, 0x28, 0,
};
static const u8 em2e_anim3[] = {
    45, 1, 0, 0, 18, 2, 0, 0, 45, 1, 0, 0, 19, 2, 0, 0, 45, 1, 0, 0, 20, 2, 0, 0,
    45, 1, 0, 0, 21, 2, 0, 0, 45, 1, 0, 0, 22, 2, 0, 0x80, 0x28, 0,
};
static const u8 em2e_anim4[] = {24, 4, 0, 0, 25, 4, 0, 0, 26, 4, 0, 0, 27, 4, 0, 0, 28, 4, 0, 0x80, 0x14, 0};
static const u8 em2e_anim5[] = {39, 4, 0, 0, 35, 4, 0, 0, 36, 4, 0, 0, 37, 4, 0, 0, 38, 4, 0, 0x80, 0x10, 0};
static const u8 em2e_anim6[] = {39, 5, 0, 0, 40, 3, 0, 0, 41, 3, 0, 0, 41, 255, 0, 0x80};
static const u8 em2e_anim7[] = {
    29, 4, 0, 0, 30, 4, 0, 0, 31, 4, 0, 0, 32, 4, 0, 0, 33, 4, 0, 0, 34, 4, 0, 0x80,
    0x18, 0,
};
static const u8 em2e_anim8[] = {
    62, 9, 0, 0, 63, 9, 0, 0, 64, 9, 0, 0, 65, 9, 0, 0, 66, 9, 0, 0, 67, 9, 0, 0x80,
    0x18, 0,
};
static const u8 em2e_anim9[] = {57, 3, 0, 0, 58, 3, 0, 0, 59, 3, 0, 0, 60, 3, 0, 0, 61, 3, 0, 0, 61, 255, 0, 0x80};
static const u8 em2e_anim10[] = {
    46, 4, 0, 0, 47, 4, 0, 0, 48, 4, 0, 0, 49, 4, 0, 0, 50, 4, 0, 0, 51, 4, 0, 0,
    52, 4, 0, 0, 53, 4, 0, 0, 54, 4, 0, 0, 55, 4, 0, 0, 56, 4, 0, 0, 42, 4, 0, 0,
    42, 4, 0, 0x80,
};
static const u8 em2e_anim11[] = {41, 3, 0, 0, 40, 3, 0, 0x80, 8, 0};
extern const u8 *const em2e_anims[] = {
    em2e_anim0, em2e_anim1, em2e_anim2, em2e_anim3, em2e_anim4, em2e_anim5, em2e_anim6, em2e_anim7, em2e_anim8,
    em2e_anim9, em2e_anim10, em2e_anim11,
};

static const u32 em2e_resourceIds[] = {0x1a7, 0x1a8};
static const u8 em2e_modeWeights3[] = {0, 94, 30, 68, 64};
static const u8 em2e_modeWeights0[] = {120, 85, 51};
static const u8 em2e_hitbox[] = {0, 0, 10, 7, 7, 10, 14, 14};
static const u8 em2e_modeWeights1[] = {84, 84, 44, 44};
static const u8 em2e_modeWeights2[] = {0, 94, 44, 58, 60};
// For GetWeightedRandomIndex, by type - 1
static const u8 *em2e_modeWeights[] = {em2e_modeWeights0, em2e_modeWeights1, em2e_modeWeights2, em2e_modeWeights3};

// Per-frame update: runs the current action; a player it touches gets the lasting effect of set 0x55 (status bit
// 0x400).
void em2e_main(Entity *e) {
    em2e_actions[e->action](e);
    if (!(e->contactFlags & 0x80)) {
        return;
    }
    if (e->contactFlags & 0x7f) {
        return;
    }
    if (playerWork[e->contactedEntity->type].statusFlags & 0x400) {
        return;
    }
    Entity *obj = GetSetWork(0x55, 1, 0);
    if (obj == NULL) {
        return;
    }
    obj->child = e->contactedEntity;
    playerWork[e->contactedEntity->type].statusFlags |= 0x400;
}

// Sets up the enemy, hides the status panels, takes the camera and starts to assemble itself.
void em2e_init(Entity *e) {
    e->layer = 0x4000;
    e->spriteSettings.draw = 1;
    InitAnimationForceUpdate(e, 0);
    e->drawFlags.shadowMode = 2;
    e->hitbox = em2e_hitbox;
    e->direction = 0xff;
    e->deathType = 1;
    gatherInit(e);
    e->subtimer = 0x3c;
    V(e)->unk_7b = 0x1e;
    e->child = mapState.target;
    mapState.target = e;
    CockpitOff();
    em2e_type4Hidden = 0;
    V(e)->unk_6e = 0;
}

// Assembling: pieces fly in, the picture flickers between shapes, then the form is taken on and the first attack
// picked. After being destroyed it comes back as the next form.
void em2e_gatherwait(Entity *e) {
    if (e->type == 0) {
        BindPlayers();
        if (e->subtimer != 0) {
            e->subtimer--;
            return;
        }
    }
    if (e->health == 0) {
        if (gameState.level == e->type) {
            V(e)->displayType = 4;
        } else {
            V(e)->displayType = e->type + 1;
        }
    } else {
        V(e)->displayType = e->type;
    }
    if (V(e)->displayType >= 4) {
        V(e)->displayType = 4;
    }
    if (e->type >= 4) {
        e->type = 4;
    }
    if (e->zVelocity != 0) {
        UpdateAnimationSingleFrame(e);
        UpdateGravity(e, 0x2000);
        MoveDir(e);
        return;
    }
    if (V(e)->sparkTimer != 0) {
        if (--V(e)->sparkTimer % 4 != 0) {
            return;
        }
        Entity *fx = GetTamaWork(0xf);
        if (fx == NULL) {
            return;
        }
        if (Random() & 1) {
            fx->x.HALF.HI = e->x.HALF.HI + (Random() & 0xf);
        } else {
            fx->x.HALF.HI = e->x.HALF.HI - (Random() & 0xf);
        }
        if (Random() & 1) {
            fx->y.HALF.HI = e->y.HALF.HI + (Random() & 0xf);
        } else {
            fx->y.HALF.HI = e->y.HALF.HI - (Random() & 0xf);
        }
        fx->type2 = 4;
        fx->parent = e;
        if ((V(e)->sparkCount++ & 3) == 0) {
            EnqueueSFX(0xbb);
        }
        return;
    }
    if (e->timer != 0) {
        if (e->timer == 0x5a && e->type != 4) {
            EnqueueSFX(0xbc);
        }
        if (--e->timer & 1) {
            InitAnimationForceUpdate(e, 0);
            return;
        }
        int anim = V(e)->displayType;
        if (anim == 4) {
            return;
        }
        InitAnimationForceUpdate(e, anim);
        return;
    }
    if (e->type == 0) {
        mapState.target = e->child;
        SoundReq(0x19c);
        CockpitOn();
    }
    e->health = 1;
    e->type = V(e)->displayType;
    int next = V(e)->displayType;
    if (next == 4) {
        InitAnimationForceUpdate(e, 0);
    } else {
        InitAnimationForceUpdate(e, next);
        e->spriteSettings.shadowType = 2;
        e->statusFlags |= 0x80;
    }
    atSelect(e);
}

// Warning before an attack: shakes, spins or bounces by mode, then starts the attack.
void em2e_sign(Entity *e) {
    UpdateAnimationSingleFrame(e);
    UpdateGravity(e, 0x2000);
    switch (V(e)->mode) {
        case 4:
            if (e->z.WORD != 0) {
                return;
            }
            e->timer -= 10;
            if (e->timer != 0) {
                e->zVelocity = 0x30000;
                return;
            }
            break;
        case 0:
        case 1:
        case 2:
            e->x.HALF.HI = V(e)->homeX + (s8)e->subtimer;
            e->subtimer = -e->subtimer;
            if (--e->timer != 0) {
                return;
            }
            break;
        case 3:
            MoveDir(e);
            e->direction = (e->direction + 1) & 0x1f;
            break;
    }
    e->x.HALF.HI = V(e)->homeX;
    switch (V(e)->mode) {
        case 4:
            for (e->timer = gameState.playerCount << 2; e->timer != 0; e->timer--) {
                int spawnX = ((Random() & 0x1f) << 4) + 0x76;
                int spawnY = ((Random() & 0x1f) << 4) + 0xa8;
                firepostSet(e, spawnX, spawnY);
            }
            atSelect(e);
            return;
        case 0:
            e->direction = Random() & 0x1f;
            e->speed = 0x100;
            e->action = 3;
            e->zVelocity = 0x20000;
            e->timer = 5;
            firepostSet(e, e->x.HALF.HI, e->y.HALF.HI);
            return;
        case 1:
            e->direction = CalculateDirectionToEntity(e, playerWork[GetRandomPlayerIndex()].entity);
            e->timer = e->type + 3;
            e->speed = 0x100;
            e->action = 3;
            e->zVelocity = 0x20000;
            return;
        case 2: {
            Entity *fx = GetTamaWork(0xf);
            if (fx != NULL) {
                fx->x.HALF.HI = e->x.HALF.HI;
                fx->y.HALF.HI = e->y.HALF.HI;
                fx->timer = GetRandomPlayerIndex();
                fx->parent = e;
                V(e)->fxSpawned = 1;
            }
            atSelect(e);
            return;
        }
        case 3: {
            Entity *fx = GetTamaWork(0xf);
            if (fx != NULL) {
                fx->timer = GetRandomPlayerIndex();
                fx->x.HALF.HI = e->x.HALF.HI;
                fx->y.HALF.HI = e->y.HALF.HI;
                fx->type2 = 1;
                fx->parent = e;
            }
            atSelect(e);
            return;
        }
    }
}

// Hops: at each landing picks a new direction (random or towards a player, by mode) and may leave a fire post. After
// timer hops picks the next attack.
void em2e_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    LinearMoveUpdate(e);
    if (UpdateGravity(e, 0x2000) != 0) {
        return;
    }
    if (e->type < 4) {
        EnqueueSFX(0xa7);
    }
    if (--e->timer != 0) {
        if (e->type == 4) {
            EnqueueSFX(0x31);
        }
        e->zVelocity = 0x20000;
        if (V(e)->mode == 0) {
            e->direction = Random() & 0x1f;
        } else if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0) {
            e->direction = CalculateDirectionToEntity(e, playerWork[GetRandomPlayerIndex()].entity);
        } else {
            e->direction = CalculateDirectionToEntity(e, playerWork[*Knife_Single_SinglePlay_GetInstance()].entity);
        }
        firepostSet(e, e->x.HALF.HI, e->y.HALF.HI);
        return;
    }
    atSelect(e);
}

// Breaks apart: blinks and throws out pieces, the first of which becomes its core (child), then hides.
void em2e_break(Entity *e) {
    if (e->type == 4 && em2e_type4Hidden != 0) {
        e->action = 6;
        return;
    }
    e->spriteSettings.draw ^= 1;
    e->statusFlags &= 0x7f;
    if (e->subtimer != 0) {
        if (V(e)->hideTimer-- != 0) {
            return;
        }
        V(e)->hideTimer = 5;
        if (e->timer != 0) {
            Entity *fx = GetTamaWork(0xf);
            if (fx != NULL) {
                fx->x.HALF.HI = e->x.HALF.HI;
                fx->y.HALF.HI = e->y.HALF.HI;
                fx->z.HALF.HI = e->z.HALF.HI;
                fx->type = e->type;
                fx->type2 = 3;
                fx->parent = e;
                if (e->timer == e->subtimer) {
                    e->child = fx;
                    fx->health = 0x20;
                    VARS(Vars_Flag, fx)->spawnFlag = 1;
                }
            }
            e->timer--;
            return;
        }
        e->action++;
        V(e)->hideTimer = em2e_hideTimes[e->type - 1];
        if (e->type == 4 && em2e_type4Hidden == 0) {
            V(e)->hideTimer = 0x258;
        }
        e->spriteSettings.draw = 0;
        if (e->type == 4) {
            em2e_type4Hidden++;
        }
        return;
    }
    e->subtimer = (Random() & 7) + 1;
    V(e)->hideTimer = 5;
}

// Hidden at the core piece: if that is destroyed in time the form is beaten, else it assembles again after the wait.
void em2e_hide(Entity *e) {
    Entity *target = e->child;
    e->x.HALF.HI = target->x.HALF.HI;
    e->y.HALF.HI = target->y.HALF.HI;
    if (target->health == 0) {
        V(e)->hideTimer = 0;
        e->health = 0;
        EnqueueSFX(0xa3);
    }
    if (V(e)->hideTimer-- != 0) {
        return;
    }
    if (e->child->health != 0) {
        em2e_type4Hidden = 0;
    }
    e->spriteSettings.draw ^= 1;
    InitAnimationForceUpdate(e, 0);
    gatherInit(e);
    e->direction = CalculateDirectionTo(e->x.HALF.HI, e->y.HALF.HI, 0x1f8, 0x1f8);
}

// Runs the common death and marks the type as 5.
void em2e_die(Entity *e) {
    EmDie(e);
    e->type = 5;
}

// Starts assembling: jumps and collects pieces for a while; a beaten form 1 or 2 also loads the pictures of the next.
void gatherInit(Entity *e) {
    if (e->health == 0) {
        u8 level = e->type;
        if (level < 3 && level != 0) {
            s32 size;
            void *data = KnifeApp_getZeldaResource_08dde0(KnifeApp_getInstance(), &size, em2e_resourceIds[level - 1]);
            QueueDma(0x6403000, data, size);
        }
    }
    e->zVelocity = 0x30000;
    e->action = 1;
    e->timer = 0x5a;
    V(e)->sparkTimer = 0x78;
    e->groundFxOffsetY = 2;
    e->spriteSettings.shadowType = 1;
    V(e)->sparkCount = 0;
}

// Picks the next attack (mode) by the form's weighted odds, never the same twice in a row, and starts its warning. Mode
// 2 comes first.
void atSelect(Entity *e) {
    if (V(e)->mode != 2 && V(e)->fxSpawned == 0) {
        V(e)->mode = 2;
    } else {
        u8 mode;
        do {
            mode = GetWeightedRandomIndex((u32)em2e_modeWeights[e->type - 1]);
        } while (V(e)->mode == mode || (mode == 2 && V(e)->fxSpawned != 0));
        V(e)->mode = mode;
    }
    e->timer = 0x1e;
    e->subtimer = 2;
    e->direction = 8;
    e->speed = 0x200;
    e->action = 2;
    V(e)->homeX = e->x.HALF.HI;
}

// Half of the time leaves a fire post (tama 0xf, type2 2) at (x, y).
void firepostSet(Entity *e, u16 x, u16 y) {
    if (Random() & 1) {
        return;
    }
    Entity *fx = GetTamaWork(0xf);
    if (fx != NULL) {
        fx->x.HALF.HI = x;
        fx->y.HALF.HI = y;
        fx->type2 = 2;
        fx->parent = e;
    }
}
