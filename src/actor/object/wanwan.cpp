#include "engine/functions.h"
#include "global.h"
#include "engine/player.h"
#include "actor/object/wanwan.h"
#include "engine/misc.h"
#include "engine/droprupees.h"
#include "engine/objutil.h"
#include "engine/obj_list.h"

// The chain dog (wanwan) that follows a player: its links, the biting head and the chain length.

void wanwan_move(Entity *e);

static const EntityFunc wanwan_actions[] = {wanwan_init, wanwan_move}; // Indexed by e->action
static const u8 wanwan_hitbox[] = {0, 0, 4, 0, 0, 0, 6, 6}; // Hit box of the head

// Entry of the chain dog: runs the handler of the current action unless the game is paused, then draws it.
void actorDispatch(Entity *e) {
    if (objActionsFrozen == 0) {
        wanwan_actions[e->action](e);
    }
    DrawEntity(e);
}

// Sets up one link of a player's chain dog and creates the next one; the sixth, with type2 bit 7, is the head.
void wanwan_init(Entity *e) {
    Entity *owner;
    Entity *child;
    void *resource;
    s32 resourceSize;
    void *app;

    owner = playerWork[e->type].entity;
    e->action++;
    e->spriteSettings.draw = 1;
    e->spriteSettings.palette = 4;
    e->spriteIndex = 9;
    e->speed = 0x180;
    e->x.WORD = owner->x.WORD;
    e->y.WORD = owner->y.WORD - 1;
    e->z.WORD = owner->z.WORD;
    e->layer = owner->layer | 0xc000;
    e->spriteSettings.tileHi = owner->spriteSettings.tileHi;
    e->tileLo = owner->tileLo + 0x10;
    e->spriteSettings.basePalette = 1;
    e->spriteSettings.palette = e->spriteSettings.basePalette;
    *(u16 *)&e->deathType = 0xa00;

    if (e->type2 & 0x80) {
        e->timer = 0x78;
        child = e->child;
        if (child != NULL) {
            child->parent = e;
        }
        e->spriteSettings.drawList = owner->spriteSettings.drawList - 1;
        e->spriteSettings.oamPriority = 1;
        e->attackDamage = 10;
        e->attackKnockback = 15;
        e->hurtType = 0x13;
        e->hitType = 0x1d;
        e->statusFlags = (owner->statusFlags + 1) & 0x7f;
        e->collisionMask = owner->collisionMask;
        e->hitbox = wanwan_hitbox;
        AddCheckSlot(e);
        e->groundFxOffsetY = 4;
        InitAnimationForceUpdate(e, 0xb);
        app = KnifeApp_getInstance();
        resource = KnifeApp_getZeldaResource_08dde0(app, &resourceSize, 0x98);
        QueueDma(0x6400200 + ((u32)e->type << 10), resource, (u16)resourceSize);
        EnqueueSFX(0x51);
    } else {
        e->spriteSettings.drawList = owner->spriteSettings.drawList;
        e->drawFlags.sortPriority = 0;
        e->spriteSettings.oamPriority = owner->spriteSettings.oamPriority;
        InitAnimationForceUpdate(e, 0xd);
    }

    if (e->type2 < 5) {
        child = GetObjWork();
        e->child = child;
        if (child != NULL) {
            child->parent = e;
            e->child->objId = 0x10;
            e->child->objKind = 8;
            e->child->type = e->type;
            e->child->type2 = e->type2 + 1;
            if (e->type2 == 4) {
                e->child->type2 |= 0x80;
                playerWork[e->type].unk_3d = 1;
            }
            RegistObjWork(6, e->child);
        }
    }
    if (e->type2 == 0) {
        e->parent = owner;
    }
}

// Wanwan (bow-wow chain) fields past the shared Entity header
typedef struct Vars_Wanwan {
    /* 00 */ u8 unk_00[0x64];
    /* 64 */ Entity *target; // entity the dog is chasing
    /* 68 */ u16 chaseTimer; // frames left of the chase
    /* 6a */ s16 radius;     // range of the chain link
} Vars_Wanwan;

#define WANWAN_V(e) VARS(Vars_Wanwan, e)

// wanwan_move, 0x02081640. Head of the chain (type2 bit 7): wakes up and chases an overlapping entity or player,
// then moves; the other links follow their parent.
void wanwan_move(Entity *e) {
    Entity *end;
    Entity *link;
    Entity *node;
    Entity *player;
    u8 i;
    u8 flag = playerWork[e->type].unk_3d;
    Entity *owner = playerWork[e->type].entity;
    if (flag == 0) {
        PutObjWork(e);
        RemoveCheckSlot(e);
        return;
    }
    if ((e->contactFlags & 0x80) && (e->contactFlags & 0x7f) == 0) {
        DropRupees(e->contactedEntity->type, 0xb);
    }
    if (e->type2 & 0x80) {
        e->iframes = 0;
        UpdateAnimationSingleFrame(e);
        if (e->timer-- == 0) {
            e->timer = 0x78;
            end = (Entity *)&objListHeads[4];
            node = (Entity *)((EntityNode *)end)->next;
            while (node != end) {
                if (node != WANWAN_V(e)->target && CheckEntityOverlap(e, node, 0x30, 0x30) != 0 &&
                    (node->statusFlags & 0x80) != 0) {
                    e->direction = GetFacingDirection(e, node);
                    ObjCdirSet(e);
                    InitAnimationForceUpdate(e, (e->animationState >> 1) + 9);
                    e->speed = 0x300;
                    e->subAction = 1;
                    WANWAN_V(e)->target = node;
                    WANWAN_V(e)->chaseTimer = 3;
                    e->statusFlags |= 0x80;
                    EnqueueSFX(0x51);
                    break;
                }
                node = (Entity *)((EntityNode *)node)->next;
            }
            if (e->subAction != 1 && KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0) {
                for (i = 0; i < gameState.playerCount; i++) {
                    if (i != e->type &&
                        (player = playerWork[i].entity) != WANWAN_V(e)->target &&
                        CheckEntityOverlap(e, player, 0x30, 0x30) != 0) {
                        e->direction = GetFacingDirection(e, playerWork[i].entity);
                        ObjCdirSet(e);
                        InitAnimationForceUpdate(e, (e->animationState >> 1) + 9);
                        e->speed = 0x300;
                        e->subAction = 1;
                        WANWAN_V(e)->target = playerWork[i].entity;
                        WANWAN_V(e)->chaseTimer = 3;
                        e->statusFlags |= 0x80;
                        break;
                    }
                }
            }
            if (e->subAction != 1) {
                WANWAN_V(e)->target = NULL;
            }
        }
        if (e->subAction == 1 && (e->contactFlags & 0x80) && e->contactedEntity == WANWAN_V(e)->target) {
            WANWAN_V(e)->target = NULL;
        }
        MoveDir(e);
        link = e;
        if (e->type2 != 0) {
            do {
                wanwan_rangeCk(link->parent, link, WANWAN_V(e)->radius);
                link = link->parent;
            } while (link->type2 != 0);
        }
        if (playerWork[e->type].unk_3d & 2) {
            if (CheckEntityOverlap(e, owner, 2, 2) != 0) {
                playerWork[e->type].unk_3d = 0;
            }
        }
        if (UpdateGravity(e, 0x2000) != 0) {
            return;
        }
        e->zVelocity = 0x10000;
        if (e->subAction != 1) {
            e->speed = 0x180;
            e->direction = Random() & 0x9f;
            ObjCdirSet(e);
            InitAnimationForceUpdate(e, (e->animationState >> 1) + 9);
        } else {
            if (WANWAN_V(e)->chaseTimer-- == 0) {
                e->subAction = 0;
                e->statusFlags &= 0x7f;
                return;
            }
            if (WANWAN_V(e)->target != NULL) {
                e->direction = GetFacingDirection(e, WANWAN_V(e)->target);
            }
            ObjCdirSet(e);
            InitAnimationForceUpdate(e, (e->animationState >> 1) + 9);
        }
    } else {
        ResolveCollisionLayer(e);
        e->drawFlags.sortPriority = 1;
        if ((playerWork[e->type].unk_3d & 2) && WANWAN_V(e)->radius != 0) {
            WANWAN_V(e)->radius -= 0x80;
        }
        if (e->type2 != 0) {
            return;
        }
        wanwan_rangeCk(e, e->parent, WANWAN_V(e)->radius);
        link = e;
        if (e->type2 & 0x80) {
            return;
        }
        do {
            wanwan_rangeCk(link->child, link, WANWAN_V(e)->radius);
            link = link->child;
        } while ((link->type2 & 0x80) == 0);
    }
}

// wanwan_rangeCk (0x02081a8c): keeps a within the given radius of b; on each axis a moves by the part of its distance that
// exceeds the radius component in the direction of b. Returns the sum of both moves.
s32 wanwan_rangeCk(Entity *a, Entity *b, s16 radius) {
    s16 dx;
    s16 dy;
    u8 angle;
    s32 limitX;
    s32 limitY;
    s32 deltaX;
    s32 deltaY;
    s32 moveX;
    s32 moveY;

    dx = b->x.HALF.HI - a->x.HALF.HI;
    dy = b->y.HALF.HI - a->y.HALF.HI;
    angle = CalculateAngle(dx, dy);
    deltaX = b->x.WORD - a->x.WORD;
    deltaY = b->y.WORD - a->y.WORD;

    limitX = radius * trigTable[angle];
    moveX = deltaX - limitX;
    if (limitX < 0) {
        limitX = -limitX;
    }
    if (deltaX < 0) {
        deltaX = -deltaX;
    }
    if (deltaX - limitX <= 0) {
        moveX = 0;
    }

    limitY = -(radius * trigTable[angle + 0x40]);
    moveY = deltaY - limitY;
    if (limitY < 0) {
        limitY = -limitY;
    }
    if (deltaY < 0) {
        deltaY = -deltaY;
    }
    if (deltaY - limitY <= 0) {
        moveY = 0;
    }

    a->x.WORD += moveX;
    a->y.WORD += moveY;
    return moveX + moveY;
}
