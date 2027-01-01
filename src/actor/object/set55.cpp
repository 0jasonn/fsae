#include "engine/functions.h"
#include "engine/local_player_index.h"
#include "engine/player.h"
#include "global.h"
#include "engine/entity.h"
#include "engine/map_state.h"

// Actor set55: a lasting effect on the player entity in child, passed on to players it touches. Type 0 belongs to
// player status bit 0x800, other types to bit 0x400. The file also holds Set56_Create.

typedef struct Vars_Set55 {
    /* 00 */ u8 unk_00[0x64];
    /* 64 */ u16 lifetime; // set to 0x1e0 by set55_init for type != 0, counts down in set55_movef
} Vars_Set55;
#define V55(e) VARS(Vars_Set55, e)


void set55_movef(Entity *e);

void set55_init(Entity *e);
void set55_movei(Entity *e);

static EntityFunc set55_actionsType0[] = {set55_init, set55_movei}; // indexed by e->action, e->type == 0
static const s8 set55_xOffsets[] = {0, -4, 0, 4}; // indexed by animationState >> 1
static EntityFunc set55_actionsTypeN[] = {set55_init, set55_movef}; // indexed by e->action, e->type != 0
static const u8 set55_hitbox[] = {0, 0, 0, 0, 0, 0, 6, 6};

// Runs the handler of the current action; type 0 and the other types have their own tables. (Provisional name.)
void Set55(Entity *e) {
    if (e->type != 0) {
        set55_actionsTypeN[e->action](e);
    } else {
        set55_actionsType0[e->action](e);
    }
}

// Takes over the collision settings of the player. Type 0 copies the player's position (and in wireless play takes the
// camera for the local player); other types start a 480-frame effect.
void set55_init(Entity *e) {
    Entity *child;

    e->action++;
    e->hitbox = set55_hitbox;
    child = e->child;
    e->statusFlags = child->statusFlags | 0x80;
    e->collisionMask = child->collisionMask;
    e->hitType = 1;
    e->hurtType = 0x3f;
    if (e->type != 0) {
        e->timer = 0x78;
        V55(e)->lifetime = 0x1e0;
        e->spriteSettings.draw = 1;
        InitAnimationForceUpdate(e, 0);
        set55_movef(e);
        return;
    }
    e->x.WORD = child->x.WORD;
    e->y.WORD = child->y.WORD;
    e->layer = child->layer;
    e->spriteSettings.drawList = child->spriteSettings.drawList;
    e->drawFlags.sortPriority = child->drawFlags.sortPriority;
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        return;
    }
    if (localPlayerIndex == e->child->type) {
        mapState.target = e;
    }
}

// Type 0: while the player has status bit 0x800, passes it on to a player it touches, and ends on some contacts. When
// it ends it gives the camera back to the player and removes itself.
void set55_movei(Entity *e) {
    Entity *child;
    u8 playerIndex;

    child = e->child;
    if (playerWork[child->type].statusFlags & 0x1000) {
        playerWork[child->type].statusFlags &= 0xf7ff;
        mapState.target = e->child;
        PutObjWork(e);
        return;
    }
    playerIndex = localPlayerIndex;
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        playerIndex = *Knife_Single_SinglePlay_GetInstance();
    }
    child = e->child;
    if (playerWork[child->type].statusFlags & 0x800) {
        if (e->contactFlags & 0x80) {
            switch (e->contactFlags & 0x7f) {
            case 4:
            case 8:
            case 12:
            case 16:
            case 19:
                playerWork[child->type].statusFlags &= 0xf7ff;
                if (playerIndex == e->child->type) {
                    mapState.target = e->child;
                }
                PutObjWork(e);
                return;
            case 0: {
                Entity *contacted;
                Entity *created;

                contacted = e->contactedEntity;
                if ((playerWork[contacted->type].statusFlags & 0x1881) == 0 &&
                    playerWork[contacted->type].state == 0 && contacted->action == 1 &&
                    playerWork[contacted->type].entity->iframes == 0) {
                    created = GetSetWork(0x55, 0, 0);
                    if (created != NULL) {
                        created->child = e->contactedEntity;
                        playerWork[e->contactedEntity->type].statusFlags |= 0x800;
                        playerWork[e->contactedEntity->type].state = 0xd;
                    }
                }
                return;
            }
            default:
                return;
            }
        } else {
            e->layer = child->layer;
            return;
        }
    }
    if (playerIndex == child->type) {
        mapState.target = child;
    }
    PutObjWork(e);
}

// Stays beside the player and takes health every 120 frames (not with type bit 7). Ends after 480 frames, after 30
// frames with keys pressed, on some contacts or when status bit 0x400 is gone; touching another player passes it on.
void set55_movef(Entity *e) {
    u8 type;
    Entity *child;

    V55(e)->lifetime--;
    type = e->child->type;
    if ((playerWork[type].statusFlags & 0x1810) != 0 || V55(e)->lifetime == 0) {
        playerWork[type].statusFlags &= 0xfbff;
        PutObjWork(e);
        return;
    }
    if (playerKeys[type] != 0) {
        e->subtimer++;
    }
    if (e->subtimer > 0x1e) {
        playerWork[e->child->type].statusFlags &= 0xfbff;
        PutObjWork(e);
        return;
    }
    child = e->child;
    e->x.HALF.HI = child->x.HALF.HI + set55_xOffsets[child->animationState >> 1];
    e->y.HALF.HI = child->y.HALF.HI - 6;
    e->z.WORD = child->z.WORD;
    e->layer = child->layer;
    e->spriteSettings.drawList = child->spriteSettings.drawList;
    e->spriteSettings.oamPriority = child->spriteSettings.oamPriority;
    if ((child->animationState >> 1) != 2) {
        e->drawFlags.sortPriority = 3;
    } else {
        e->drawFlags.sortPriority = 1;
        e->y.HALF.HI -= 2;
    }
    if ((e->type & 0x80) == 0 && e->timer-- == 0) {
        AddHeart(e->child, -4);
        e->timer = 0x78;
        e->child->iframes = 0x10;
        SoundReqClipped(e->child, 0xc3);
    }
    if (playerWork[e->child->type].statusFlags & 0x400) {
        UpdateAnimationSingleFrame(e);
        if (e->type & 0x80) {
            return;
        }
        if ((e->contactFlags & 0x80) == 0) {
            return;
        }
        switch (e->contactFlags & 0x7f) {
        case 4:
        case 8:
        case 12:
        case 16:
            playerWork[e->child->type].statusFlags &= 0xfbff;
            PutObjWork(e);
            return;
        case 0:
            if (playerWork[e->contactedEntity->type].statusFlags & 0x400) {
                return;
            }
            {
                Entity *created = GetSetWork(0x55, 1, 0);
                if (created == NULL) {
                    return;
                }
                created->child = e->contactedEntity;
                playerWork[e->contactedEntity->type].statusFlags |= 0x400;
            }
            return;
        default:
            return;
        }
    } else {
        PutObjWork(e);
        return;
    }
}

// Creates the set actor 0x56 for player a, with that player's palette and tiles, and makes it the entity of the player.
Entity *Set56_Create(s32 a) {
    Entity *set;

    set = GetSetWork(0x56, a, 0);
    if (set != NULL) {
        set->spriteSettings.palette = (a + 7) & 0xf;
        set->spriteSettings.basePalette = set->spriteSettings.palette;
        set->tileLo = a << 5;
        set->animationState = 4;
        set->spriteSettings.drawList = 2;
        playerWork[a].entity = set;
    }
    return set;
}
