#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "game/hit.h"
#include "actor/object/set_item_add.h"
#include "game/hit_6.h"
#include "game/hit_front.h"
#include "game/hit_tartnuck.h"

// Hit handlers of the module hit: decVital, shiledCheck, nakamaCheckTgtOnly, nakamaCheck, setKokin, hit_none,
// hit_shield, hit_orgdamage, hit_tgtdamage, hit_damage, hit_orghajiki, hit_tgthajiki, hit_hajiki, hit_item,
// hit_kokin, hit_orgkokin, hit_tgtkokin, hit_hajikikokin, hit_orghosei, hit_stalescape, hit_rupeelike, hit_jelly,
// hit_tgtstop, hit_plhajiki, hit_orgdamageonly, hit_tgtdamageonly, hit_damageonly, hit_orgdie, hit_tgtdie,
// hit_tgtstoponly, hit_wanwan, hit_tateorghajiki, hit_tatetgthajiki, hit_tatehajiki, hit_firerobe, hit_icerobe,
// hit_frontmuteki, hit_frontmuteki2, hit_wisp, hit_tartnuck, hit_dengekidamage, hit_trapkokin.

// Frames of a hit with the knockback byte k: -16 - k when bit 7 is set, k + 16 otherwise.
#define HIT_KNOCKBACK_SIMPLE(k) (((k) & 0x80) ? (-16 - (s8)(k)) : ((s8)(k) + 16))
// Frames of a hajiki or kokin hit: sk + sk/4 when bit 7 is set, otherwise the negated value.
#define HIT_KNOCKBACK_FRAMES(k) (((k) & 0x80) ? ((s8)(k) + (s8)(k) / 4) : -((s8)(k) + (s8)(k) / 4))
// The damage object of an entity type: PlayerData.entity of playerWork[type].
#define HIT_DAMAGE_OBJECT(e) (playerWork[(e)->type].entity)

// Damage of a hit on e from t: deals the damage to the health (or heart), plays the hit sound for some kinds and returns
// the damage left when it is positive.
u8 decVital(Entity *e, Entity *t) {
    s32 damage;
    PlayerData *player;

    if (e->objKind == 1) {
        player = &playerWork[e->type];
        damage = t->attackDamage - player->nutBits.defense;
        if (damage <= 1) {
            damage = 1;
        }
        damage = -(s8)damage;
        damage = AddHeart(e, (s16)damage);
        SoundReqClipped(e, 0xc3);
    } else {
        damage = (s16)(e->health - t->attackDamage);
        if (e->objKind == 3) {
            if (e->deathType != 0) {
                SoundReqClipped(e, 0x2d);
            } else {
                SoundReqClipped(e, 4);
            }
        }
    }
    if (damage <= 0) {
        e->statusFlags &= 0x7f;
        return 0;
    }
    return (u8)damage;
}

// Halves the invincibility frames and the second timer of the object that holds the shield: e when e is kind 8 with id 9,
// otherwise t.
void shiledCheck(Entity *e, Entity *t) {
    if (e->objKind == 8 && e->objId == 9) {
        e->iframes = (s8)e->iframes >> 1;
        e->knockbackDuration = (s8)e->knockbackDuration >> 1;
    } else {
        t->iframes = (s8)t->iframes >> 1;
        t->knockbackDuration = (s8)t->knockbackDuration >> 1;
    }
}

// Scales the invincibility of t by three quarters when t is a kind 8 or 1 object and e is a kind 8 or 1 object.
void nakamaCheckTgtOnly(Entity *e, Entity *t) {
    s8 frames;

    if (e->objKind != 8 && e->objKind != 1) {
        return;
    }
    if (t->objKind != 8 && t->objKind != 1) {
        return;
    }
    frames = t->iframes;
    t->iframes = (frames >> 1) + (frames >> 2);
    frames = t->knockbackDuration;
    t->knockbackDuration = (frames >> 1) + (frames >> 2);
}

// Scales the invincibility of both objects by three quarters when both are kind 8 or 1 objects.
void nakamaCheck(Entity *e, Entity *t) {
    s8 frames;

    if (e->objKind != 8 && e->objKind != 1) {
        return;
    }
    if (t->objKind != 8 && t->objKind != 1) {
        return;
    }
    frames = e->iframes;
    e->iframes = (frames >> 1) + (frames >> 2);
    frames = e->knockbackDuration;
    e->knockbackDuration = (frames >> 1) + (frames >> 2);
    frames = t->iframes;
    t->iframes = (frames >> 1) + (frames >> 2);
    frames = t->knockbackDuration;
    t->knockbackDuration = (frames >> 1) + (frames >> 2);
}

// Spawns an object of kind 0xf between e and t: the position and layer are the average of the two.
void setKokin(Entity *e, Entity *t) {
    Entity *child;

    child = GetSetWork(0xf, 0x10, 0);
    if (child == NULL) {
        return;
    }
    child->x.HALF.HI = (e->x.HALF.HI + t->x.HALF.HI) >> 1;
    child->y.HALF.HI = (e->y.HALF.HI + t->y.HALF.HI) >> 1;
    child->z.HALF.HI = (e->z.HALF.HI + t->z.HALF.HI) >> 1;
    child->layer = e->layer;
    UpdateSpriteForCollisionLayer(child);
}

// Handler 0: nothing happens and the hit is not consumed
BOOL hit_none(Entity *e, Entity *t, u8 mode) {
    return 0;
}

// Shield hit: lets the shield of e react to t, the hit is consumed
BOOL hit_shield(Entity *e, Entity *t, u8 mode) {
    shiledCheck(e, t);
    return 1;
}

// Original-side hit: the attacker e takes its damage from t and gets the knockback of t.
BOOL hit_orgdamage(Entity *e, Entity *t, u8 unused) {
    e->health = decVital(e, t);
    e->knockbackDuration = (*(u8 *)&t->attackKnockback);
    if ((*(u8 *)&t->attackKnockback) & 0x80) {
        e->iframes = -16 - (s8)(*(u8 *)&t->attackKnockback);
    } else {
        e->iframes = (s8)(*(u8 *)&t->attackKnockback) + 16;
    }
    if (t->iframes == 0) {
        t->iframes = 0xff;
    }
    return 1;
}

// Target-side hit: t takes its damage from e and the knockback of e.
BOOL hit_tgtdamage(Entity *e, Entity *t, u8 unused) {
    t->health = decVital(t, e);
    t->knockbackDuration = (*(u8 *)&e->attackKnockback);
    if ((*(u8 *)&t->attackKnockback) & 0x80) {
        t->iframes = -16 - (s8)(*(u8 *)&t->attackKnockback);
    } else {
        t->iframes = (s8)(*(u8 *)&t->attackKnockback) + 16;
    }
    if (e->iframes == 0) {
        e->iframes = 0xff;
    }
    return 1;
}

// Both sides take the hit: e from t and t from e.
BOOL hit_damage(Entity *e, Entity *t, u8 unused) {
    s32 frames;

    e->health = decVital(e, t);
    e->knockbackDuration = (*(u8 *)&t->attackKnockback);
    if ((*(u8 *)&t->attackKnockback) & 0x80) {
        frames = -16 - (s8)(*(u8 *)&t->attackKnockback);
    } else {
        frames = (s8)(*(u8 *)&t->attackKnockback) + 16;
    }
    e->iframes = frames;
    t->health = decVital(t, e);
    t->knockbackDuration = (*(u8 *)&e->attackKnockback);
    if ((*(u8 *)&t->attackKnockback) & 0x80) {
        t->iframes = -16 - (s8)(*(u8 *)&t->attackKnockback);
    } else {
        t->iframes = (s8)(*(u8 *)&t->attackKnockback) + 16;
    }
    return 1;
}

// Original-side hajiki hit: from the wireless check, kind 1 against kind 8 with a type below 2 is ignored; otherwise the
// hit applies the knockback of t to e and then e's knockback to t.
BOOL hit_orghajiki(Entity *e, Entity *t, u8 unused) {
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0 && Knife_Single_SinglePlay_GetInstance()[1] != 0) {
        if (e->objKind == 1 && t->objKind == 8 && t->type < 2) {
            return 0;
        }
    }
    e->knockbackDuration = *(u8 *)&t->attackKnockback;
    e->iframes = HIT_KNOCKBACK_FRAMES(*(u8 *)&t->attackKnockback);
    nakamaCheckTgtOnly(t, e);
    if (t->iframes == 0) {
        t->iframes = 0xff;
    }
    shiledCheck(e, t);
    return 1;
}

// Target-side hajiki hit: from the wireless check, kind 1 against kind 8 with a type below 2 is ignored; otherwise t
// takes the knockback of e and e gets the nakama check.
BOOL hit_tgthajiki(Entity *e, Entity *t, u8 unused) {
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0 && Knife_Single_SinglePlay_GetInstance()[1] != 0) {
        if (t->objKind == 1 && e->objKind == 8 && t->type < 2) {
            return 0;
        }
    }
    t->knockbackDuration = *(u8 *)&e->attackKnockback;
    t->iframes = HIT_KNOCKBACK_FRAMES(*(u8 *)&e->attackKnockback);
    nakamaCheckTgtOnly(e, t);
    if (e->iframes == 0) {
        e->iframes = 0xff;
    }
    return 1;
}

// Hajiki hit between two kind 8 objects with the same id: ignored for ids 1 to 3, otherwise both sides take the other's
// knockback and the nakama check runs.
BOOL hit_hajiki(Entity *e, Entity *t, u8 unused) {
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0 && Knife_Single_SinglePlay_GetInstance()[1] != 0) {
        if (e->objKind == 8 && t->objKind == 8 && t->objId == e->objId) {
            if ((u8)(t->objId + 0xff) <= 2) {
                return 0;
            }
        }
    }
    e->knockbackDuration = *(u8 *)&t->attackKnockback;
    e->iframes = HIT_KNOCKBACK_FRAMES(*(u8 *)&t->attackKnockback);
    t->knockbackDuration = *(u8 *)&e->attackKnockback;
    t->iframes = HIT_KNOCKBACK_FRAMES(*(u8 *)&e->attackKnockback);
    nakamaCheck(e, t);
    return 1;
}

// Item hit: an item (kind 6, id 0) that hits the player is cleared of its flag and adds its item, otherwise t is cleared
// and the item of e's type is added.
BOOL hit_item(Entity *e, Entity *t, u8 unused) {
    if (e->objKind == 6 && e->objId == 0) {
        e->statusFlags &= 0x7f;
        SetItemAdd(e, playerWork[t->type].entity);
    } else {
        t->statusFlags &= 0x7f;
        SetItemAdd(t, playerWork[e->type].entity);
    }
    return 2;
}

// Kokin hit: e takes the frames of t's knockback and t those of e, then the kokin object is set between them.
BOOL hit_kokin(Entity *e, Entity *t, u8 unused) {
    e->iframes = HIT_KNOCKBACK_FRAMES(*(u8 *)&t->attackKnockback);
    t->iframes = HIT_KNOCKBACK_FRAMES(*(u8 *)&e->attackKnockback);
    setKokin(e, t);
    return 1;
}

// Original-side kokin hit: e takes the knockback of t as its damage knockback and the frames of both.
BOOL hit_orgkokin(Entity *e, Entity *t, u8 unused) {
    e->knockbackDuration = *(u8 *)&t->attackKnockback;
    e->iframes = HIT_KNOCKBACK_FRAMES(*(u8 *)&t->attackKnockback);
    t->iframes = HIT_KNOCKBACK_FRAMES(*(u8 *)&e->attackKnockback);
    setKokin(e, t);
    return 1;
}

// Target-side kokin hit: t takes the knockback of e as its damage knockback and the frames of both.
BOOL hit_tgtkokin(Entity *e, Entity *t, u8 unused) {
    t->knockbackDuration = *(u8 *)&e->attackKnockback;
    t->iframes = HIT_KNOCKBACK_FRAMES(*(u8 *)&e->attackKnockback);
    e->iframes = HIT_KNOCKBACK_FRAMES(*(u8 *)&t->attackKnockback);
    setKokin(e, t);
    return 1;
}

// Hajiki kokin hit: both sides take the knockback of the other as damage knockback and frames, then the kokin is set.
BOOL hit_hajikikokin(Entity *e, Entity *t, u8 unused) {
    e->knockbackDuration = *(u8 *)&t->attackKnockback;
    e->iframes = HIT_KNOCKBACK_FRAMES(*(u8 *)&t->attackKnockback);
    t->knockbackDuration = *(u8 *)&e->attackKnockback;
    t->iframes = HIT_KNOCKBACK_FRAMES(*(u8 *)&e->attackKnockback);
    setKokin(e, t);
    return 1;
}

// Hit that does nothing but its call (0x02085e08) with the same arguments.
BOOL hit_orghosei(Entity *e, Entity *t, u8 unused) {
    PushOutEntity(e, t);
    return 0;
}

// Stale hit: t is set to the stale state for 0xf4 frames; e is given the invincibility when it has none.
BOOL hit_stalescape(Entity *e, Entity *t, u8 unused) {
    t->subAction = 0xff;
    t->iframes = 0xf4;
    if (e->iframes == 0) {
        e->iframes = 0xff;
    }
    return 1;
}

// Rupee-like hit (hit handler table entry): when the rupee can be taken (the slot is neither busy nor flagged), the slot's
// flags are set, e is placed at t and takes over its sprite bits.
BOOL hit_rupeelike(Entity *e, Entity *t, u8 unused) {
    u16 bits;

    if (PlCanBeMoved(e) != 0) {
        if ((playerWork[e->type].statusFlags & 0x81) == 0 && playerWork[e->type].swimState == 0) {
            playerWork[e->type].itemsBlocked |= 0x80;
            playerWork[e->type].moveLock |= 0x80;
            bits = playerWork[e->type].statusFlags;
            bits |= 0x10;
            playerWork[e->type].statusFlags = bits;
            playerWork[e->type].jumpStatus = 0;
            ObjPosCopyOfs32(t, e, 0, 1);
            e->spriteSettings.drawList = t->spriteSettings.drawList;
            e->spriteSettings.oamPriority = t->spriteSettings.oamPriority;
            e->iframes = 0xff;
            t->iframes = 0xf8;
            return 1;
        }
    }
    return 0;
}

// Field of the plhajiki hit, at 0x70 of the entity (inside the actor-specific bytes).
typedef struct Vars_PlHit {
    u8 unk_00[0x70];
    u8 pushValue; // 0x70: knockback value of the other side, set by hit_plhajiki
} Vars_PlHit;

// Jelly hit: ignored (only t loses its status bit) when the type's flags have 0x60 set, otherwise e takes the knockback.
BOOL hit_jelly(Entity *e, Entity *t, u8 unused) {
    if (playerWork[e->type].hitFlags & 0x60) {
        t->statusFlags &= 0x7f;
    } else {
        e->knockbackDuration = *(u8 *)&t->attackKnockback;
        e->iframes = HIT_KNOCKBACK_FRAMES(*(u8 *)&t->attackKnockback);
    }
    return 1;
}

// Stop hit on t: t takes its damage from e and the frames of e, and is stopped for 0xf0 frames.
BOOL hit_tgtstop(Entity *e, Entity *t, u8 unused) {
    t->health = decVital(t, e);
    t->knockbackDuration = *(u8 *)&e->attackKnockback;
    t->iframes = *(u8 *)&e->attackKnockback;
    t->iframes = HIT_KNOCKBACK_SIMPLE(*(u8 *)&e->attackKnockback);
    t->confusedTime = 0xf0;
    if (e->iframes == 0) {
        e->iframes = 0xff;
    }
    return 1;
}

// Plhajiki hit: only in wireless mode and when neither side is flagged; each side takes the sign-folded knockback of the
// other.
BOOL hit_plhajiki(Entity *e, Entity *t, u8 unused) {
    s32 folded;

    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0 && VARS(Vars_PlHit, e)->pushValue == 0 &&
        VARS(Vars_PlHit, t)->pushValue == 0) {
        e->knockbackDuration = *(u8 *)&t->attackKnockback;
        folded = (*(u8 *)&t->attackKnockback & 0x80) ? (s8)(*(u8 *)&t->attackKnockback) : -(s8)(*(u8 *)&t->attackKnockback);
        VARS(Vars_PlHit, e)->pushValue = folded;
        t->knockbackDuration = *(u8 *)&e->attackKnockback;
        folded = (*(u8 *)&e->attackKnockback & 0x80) ? (s8)(*(u8 *)&e->attackKnockback) : -(s8)(*(u8 *)&e->attackKnockback);
        VARS(Vars_PlHit, t)->pushValue = folded;
        return 1;
    }
    return 0;
}

// Original-side damage only: e takes its damage from t and the frames of t's knockback; t is given invincibility if none.
BOOL hit_orgdamageonly(Entity *e, Entity *t, u8 unused) {
    e->health = decVital(e, t);
    e->iframes = HIT_KNOCKBACK_SIMPLE(*(u8 *)&t->attackKnockback);
    if (t->iframes == 0) {
        t->iframes = 0xff;
    }
    return 1;
}

// Target-side damage only: t takes its damage from e and the frames of e's knockback; kind 3 objects get the flag.
BOOL hit_tgtdamageonly(Entity *e, Entity *t, u8 unused) {
    t->health = decVital(t, e);
    t->iframes = HIT_KNOCKBACK_SIMPLE(*(u8 *)&e->attackKnockback);
    if (t->objKind == 3) {
        t->knockbackDuration = 1;
    }
    if (e->iframes == 0) {
        e->iframes = 0xff;
    }
    return 1;
}

// Damage to both sides: e and t each take their damage and the frames of the other's knockback.
BOOL hit_damageonly(Entity *e, Entity *t, u8 unused) {
    e->health = decVital(e, t);
    e->iframes = HIT_KNOCKBACK_SIMPLE(*(u8 *)&t->attackKnockback);
    t->health = decVital(t, e);
    t->iframes = HIT_KNOCKBACK_SIMPLE(*(u8 *)&e->attackKnockback);
    if (t->objKind == 3) {
        t->knockbackDuration = 1;
    }
    return 1;
}

// Original-side death: e loses its health and status bit; t gets invincibility if none.
BOOL hit_orgdie(Entity *e, Entity *t, u8 unused) {
    e->health = 0;
    e->statusFlags &= 0x7f;
    if (t->iframes == 0) {
        t->iframes = 0xff;
    }
    return 1;
}

// Target-side death: t loses its health and status bit; e gets invincibility if none.
BOOL hit_tgtdie(Entity *e, Entity *t, u8 unused) {
    t->health = 0;
    t->statusFlags &= 0x7f;
    if (e->iframes == 0) {
        e->iframes = 0xff;
    }
    return 1;
}

// Target stop without damage: t is stopped for 0xf0 frames; e gets invincibility if none.
BOOL hit_tgtstoponly(Entity *e, Entity *t, u8 unused) {
    t->iframes = 0xf0;
    t->confusedTime = 0xf0;
    if (e->iframes == 0) {
        e->iframes = 0xff;
    }
    return 1;
}

// Wanwan hit: as hit_tgtdie.
BOOL hit_wanwan(Entity *e, Entity *t, u8 unused) {
    u8 flags;

    flags = t->statusFlags;
    t->health = 0;
    t->statusFlags = flags & 0x7f;
    if (e->iframes == 0) {
        e->iframes = 0xff;
    }
    return 1;
}

// Tate hit handlers: the template of the object's type gets invincibility 0x80 when it has none.

// Original-side tate hit: e takes the knockback of t and the frames of t, the template and t are given invincibility.
BOOL hit_tateorghajiki(Entity *e, Entity *t, u8 unused) {
    e->knockbackDuration = *(u8 *)&t->attackKnockback;
    e->iframes = HIT_KNOCKBACK_FRAMES(*(u8 *)&t->attackKnockback);
    if (playerWork[e->type].entity->iframes == 0) {
        playerWork[e->type].entity->iframes = 0x80;
    }
    nakamaCheckTgtOnly(t, e);
    if (t->iframes == 0) {
        t->iframes = 0xff;
    }
    shiledCheck(e, t);
    return 1;
}

// Target-side tate hit: t takes the knockback of e and the frames of e; the template and e are given invincibility.
BOOL hit_tatetgthajiki(Entity *e, Entity *t, u8 unused) {
    t->knockbackDuration = *(u8 *)&e->attackKnockback;
    t->iframes = HIT_KNOCKBACK_FRAMES(*(u8 *)&e->attackKnockback);
    if (playerWork[t->type].entity->iframes == 0) {
        playerWork[t->type].entity->iframes = 0x80;
    }
    if (e->iframes == 0) {
        e->iframes = 0xff;
    }
    return 1;
}

// Shield bounce (tate: shield, hajiki: flick): knocks both sides back and gives the players of kind 8 objects hit
// frames. Skipped against a weapon of type 0 or 1 in some single player states.
BOOL hit_tatehajiki(Entity *e, Entity *t, u8 unused) {
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        if (Knife_Single_SinglePlay_GetInstance()[1] != 0) {
            if (t->objKind == 1 && e->objKind == 8 && e->type < 2) {
                return FALSE;
            }
        }
    }
    e->knockbackDuration = *(u8 *)&t->attackKnockback;
    e->iframes = HIT_KNOCKBACK_FRAMES(*(u8 *)&t->attackKnockback);
    if (e->objKind == 8) {
        if (HIT_DAMAGE_OBJECT(e)->iframes == 0) {
            HIT_DAMAGE_OBJECT(e)->iframes = 0x80;
        }
    }
    t->knockbackDuration = *(u8 *)&e->attackKnockback;
    t->iframes = HIT_KNOCKBACK_FRAMES(*(u8 *)&e->attackKnockback);
    if (t->objKind == 8) {
        if (HIT_DAMAGE_OBJECT(t)->iframes == 0) {
            HIT_DAMAGE_OBJECT(t)->iframes = 0x80;
        }
    }
    nakamaCheck(e, t);
    return 1;
}

// Hit of fire: sets the player on fire (set actor 0x55 type 1) unless already affected, and knocks them back.
BOOL hit_firerobe(Entity *e, Entity *t, u8 mode) {
    Entity *fire;

    if ((playerWork[e->type].statusFlags & 0x1401) == 0) {
        fire = GetSetWork(0x55, 1, 0);
        if (fire != NULL) {
            fire->child = e;
            playerWork[e->type].statusFlags = 0x400;
            e->animationState = (mode ^ 0x10) >> 2;
        }
    }
    e->knockbackDuration = *(u8 *)&t->attackKnockback;
    e->iframes = HIT_KNOCKBACK_SIMPLE(*(u8 *)&t->attackKnockback);
    if (t->iframes == 0) {
        t->iframes = 0xff;
    }
    return 1;
}

// Ice rope hit: on a fresh hit (no status bits 0x1881, state 0, action 1) spawns the ice object and damages e; while bit 0x80
// is set e only takes the damage.
BOOL hit_icerobe(Entity *e, Entity *t, u8 mode) {
    Entity *ice;
    u16 flags;

    flags = playerWork[e->type].statusFlags;
    if ((flags & 0x1881) == 0) {
        if (playerWork[e->type].state == 0 && e->action == 1) {
            ice = GetSetWork(0x55, 0, 0);
            if (ice != NULL) {
                ice->child = e;
                e->health = decVital(e, t);
                playerWork[e->type].statusFlags = 0x800;
                playerWork[e->type].state = 13;
            }
        }
    } else if (flags & 0x80) {
        e->health = decVital(e, t);
    }
    e->knockbackDuration = *(u8 *)&t->attackKnockback;
    e->iframes = HIT_KNOCKBACK_SIMPLE(*(u8 *)&t->attackKnockback);
    if (t->iframes == 0) {
        t->iframes = 0xff;
    }
    return 1;
}

// Target guarded in front: a hit from the guarded side bounces both, any other damages the target.
BOOL hit_frontmuteki(Entity *e, Entity *t, u8 mode) {
    s32 direction;

    mode = ((mode ^ 0x10) - 0xc) & 0x1f; // direction the guard faces
    direction = (t->direction - mode) & 0x1f;
    if (direction <= 0x18) {
        e->knockbackDuration = *(u8 *)&t->attackKnockback;
        e->iframes = HIT_KNOCKBACK_FRAMES(*(u8 *)&t->attackKnockback);
        t->knockbackDuration = *(u8 *)&e->attackKnockback;
        t->iframes = HIT_KNOCKBACK_FRAMES(*(u8 *)&e->attackKnockback);
        setKokin(e, t);
    } else {
        t->health = decVital(t, e);
        t->knockbackDuration = *(u8 *)&e->attackKnockback;
        t->iframes = HIT_KNOCKBACK_SIMPLE(*(u8 *)&t->attackKnockback);
        if (e->iframes == 0) {
            e->iframes = 0xff;
        }
    }
    return 1;
}

// Like hit_frontmuteki, but an unguarded hit confuses the target instead of damaging it.
BOOL hit_frontmuteki2(Entity *e, Entity *t, u8 mode) {
    s32 direction;

    mode = ((mode ^ 0x10) - 0xc) & 0x1f;
    direction = (t->direction - mode) & 0x1f;
    if (direction <= 0x18) {
        e->iframes = HIT_KNOCKBACK_FRAMES(*(u8 *)&t->attackKnockback);
        t->iframes = HIT_KNOCKBACK_FRAMES(*(u8 *)&e->attackKnockback);
        setKokin(e, t);
    } else {
        t->knockbackDuration = *(u8 *)&e->attackKnockback;
        t->iframes = *(u8 *)&e->attackKnockback; // overwritten below, kept for the match
        t->iframes = HIT_KNOCKBACK_FRAMES(*(u8 *)&e->attackKnockback);
        t->confusedTime = 0xf0;
        if (e->iframes == 0) {
            e->iframes = 0xff;
        }
    }
    return 1;
}

// Wisp hit. Vars overlay of the wisp's own field, placed after the shared Entity block.
typedef struct WispVars {
    u8 unk_00[0x72];
    u16 wispTimer; // set to 0x258 when a wisp hits
} WispVars;

// Wisp hit: blocks the player's items for 0x258 frames and knocks them back without damage.
BOOL hit_wisp(Entity *e, Entity *t, u8 unused) {
    u16 timer;
    u8 knockback;

    timer = 0x258;
    playerWork[e->type].itemsBlocked = 1;
    VARS(WispVars, e)->wispTimer = timer;
    e->knockbackDuration = *(u8 *)&t->attackKnockback;
    knockback = *(u8 *)&t->attackKnockback;
    if (knockback & 0x80) {
        e->iframes = timer - 0x268 - (s8)knockback;
    } else {
        e->iframes = (s8)knockback + 0x10;
    }
    if (t->iframes == 0) {
        t->iframes = 0xff;
    }
    return 1;
}

// The side a Darknut guards, by its animation state (compared with the side the hit comes from)
static const u8 tartnutGuardSides[] = {3, 2, 1, 2};

// Hit on a Darknut (tartnuck): from the side it guards (by its animation state) both bounce, from any other it takes
// damage.
BOOL hit_tartnuck(Entity *e, Entity *t, u8 mode) {
    mode = (((mode ^ 0x10) + 4) & 0x18) >> 3;
    if (tartnutGuardSides[t->animationState] == mode) {
        e->iframes = HIT_KNOCKBACK_FRAMES(*(u8 *)&t->attackKnockback);
        t->iframes = HIT_KNOCKBACK_FRAMES(*(u8 *)&e->attackKnockback);
        setKokin(e, t);
    } else {
        t->health = decVital(t, e);
        t->knockbackDuration = *(u8 *)&e->attackKnockback;
        t->iframes = HIT_KNOCKBACK_SIMPLE(*(u8 *)&t->attackKnockback);
        if (e->iframes == 0) {
            e->iframes = 0xff;
        }
    }
    return 1;
}

// Electric hit (dengeki): the player who owns e takes damage and knockback from t.
BOOL hit_dengekidamage(Entity *e, Entity *t, u8 mode) {
    HIT_DAMAGE_OBJECT(e)->contactFlags = t->hurtType | 0x80;
    HIT_DAMAGE_OBJECT(e)->iframes = HIT_KNOCKBACK_SIMPLE(*(u8 *)&t->attackKnockback);
    HIT_DAMAGE_OBJECT(e)->knockbackDuration = *(u8 *)&t->attackKnockback;
    HIT_DAMAGE_OBJECT(e)->knockbackDirection = mode ^ 0x10;
    HIT_DAMAGE_OBJECT(e)->health = decVital(HIT_DAMAGE_OBJECT(e), t);
    PlSetElectricShock(e);
    if (t->iframes == 0) {
        t->iframes = 0xff;
    }
    return 1;
}

// Trap kokin hit (hit_trapkokin).
// e takes the frames of t's knockback, t is given invincibility, and the kokin object is set between them.
BOOL hit_trapkokin(Entity *e, Entity *t, u8 unused) {
    e->iframes = HIT_KNOCKBACK_FRAMES(*(u8 *)&t->attackKnockback);
    t->iframes = 0xff;
    setKokin(e, t);
    return 1;
}

// The hit handlers, by the numbers of hitHandlerIndex
extern const HitFunc hitHandlerTable[] = {
    hit_none, hit_shield, hit_orgdamage, hit_tgtdamage,
    hit_damage, hit_orghajiki, hit_tgthajiki, hit_hajiki,
    hit_item, hit_kokin, hit_orgkokin, hit_tgtkokin,
    hit_hajikikokin, hit_orghosei, hit_stalescape, hit_rupeelike,
    hit_jelly, hit_tgtstop, hit_plhajiki, hit_orgdamageonly,
    hit_tgtdamageonly, hit_damageonly, hit_orgdie, hit_tgtdie,
    hit_tgtstoponly, hit_wanwan, hit_tateorghajiki, hit_tatetgthajiki,
    hit_tatehajiki, hit_firerobe, hit_icerobe, hit_frontmuteki,
    hit_frontmuteki2, hit_wisp, hit_tartnuck, hit_dengekidamage,
    hit_trapkokin,
};

// Handler of every hit, a number in hitHandlerTable: one row of 64 hurt types of the attacker (Entity.hurtType) per hit
// type of the object that is hit (Entity.hitType). The last row ends at hurt type 0x3b.
extern const u8 hitHandlerIndex[] = {
    // hit type 0x00
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    // hit type 0x01
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1,
    // hit type 0x02
    18, 28, 28, 28, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 0, 6, 6, 6, 6, 6, 6, 0, 0, 6, 6, 6, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x03
    5, 28, 28, 28, 1, 1, 1, 1, 1, 1, 1, 1, 7, 7, 7, 0, 7, 7, 7, 9, 1, 1, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x04
    5, 26, 26, 26, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 1, 7, 7, 1, 0, 1, 1, 1, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x05
    8, 0, 0, 0, 8, 8, 8, 8, 8, 8, 8, 8, 0, 0, 0, 0, 0, 0, 0, 25, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x06
    2, 28, 28, 28, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 0, 3, 3, 3, 25, 24, 3, 3, 3, 3, 3, 3, 0, 0, 0, 0, 0,
    0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x07
    2, 28, 28, 28, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 0, 3, 3, 3, 25, 3, 3, 3, 3, 3, 3, 3, 0, 0, 0, 0, 0,
    0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x08
    1, 0, 0, 0, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 0, 3, 3, 3, 25, 3, 3, 3, 3, 3, 3, 3, 0, 0, 0, 0, 0,
    0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x09
    2, 28, 28, 28, 14, 14, 14, 14, 14, 14, 14, 14, 3, 3, 3, 0, 3, 3, 3, 25, 24, 3, 3, 3, 3, 3, 3, 0, 0, 0, 0, 0,
    0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x0a
    2, 28, 28, 28, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 0, 3, 3, 3, 25, 3, 3, 3, 3, 3, 3, 3, 0, 0, 0, 0, 0,
    0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x0b
    2, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x0c
    2, 26, 26, 26, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x0d
    16, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 6, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x0e
    5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x0f
    2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x10
    2, 26, 26, 26, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 0, 6, 6, 6, 6, 1, 1, 1, 6, 6, 6, 6, 0, 0, 0, 0, 0,
    0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x11
    2, 26, 26, 26, 0, 0, 0, 0, 6, 6, 6, 6, 0, 0, 0, 0, 0, 0, 0, 6, 1, 1, 1, 6, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x12
    28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 0, 28, 28, 28, 26, 27, 27, 1, 27, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 27, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x13
    15, 0, 0, 0, 20, 20, 20, 23, 20, 3, 3, 23, 20, 20, 20, 0, 20, 20, 20, 25, 24, 20, 3, 3, 20, 20, 20, 0, 0, 0, 0, 0,
    0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x14
    1, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 20, 1, 1, 1, 1, 0, 0, 0, 0, 0,
    0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x15
    2, 28, 28, 28, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 25, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0,
    0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x16
    2, 26, 26, 26, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 0, 0, 0, 0, 0, 36, 36, 0, 1, 10, 10, 10, 0, 0, 0, 0, 0,
    0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x17
    2, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x18
    2, 28, 28, 28, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 0, 3, 3, 3, 6, 1, 1, 3, 3, 3, 3, 3, 0, 0, 0, 0, 0,
    0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x19
    7, 28, 28, 28, 6, 6, 6, 6, 6, 6, 6, 6, 1, 1, 1, 0, 6, 6, 6, 6, 1, 1, 6, 6, 6, 6, 6, 0, 0, 0, 0, 0,
    0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x1a
    2, 26, 26, 26, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 0, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 0, 0, 0, 0, 0,
    0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x1b
    2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0,
    0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x1c
    2, 26, 26, 26, 20, 20, 20, 20, 20, 20, 20, 20, 9, 9, 9, 0, 20, 20, 20, 0, 9, 9, 3, 20, 20, 20, 20, 0, 0, 0, 0, 0,
    0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x1d
    5, 26, 26, 26, 5, 5, 5, 9, 9, 9, 9, 9, 1, 1, 1, 0, 0, 0, 0, 0, 1, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x1e
    2, 26, 26, 26, 9, 9, 9, 9, 9, 9, 9, 9, 1, 1, 1, 0, 1, 1, 1, 0, 9, 1, 1, 1, 9, 9, 9, 0, 0, 0, 0, 0,
    0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x1f
    5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x20
    2, 28, 28, 28, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 0, 3, 3, 3, 0, 24, 3, 3, 3, 3, 3, 3, 0, 0, 0, 0, 0,
    0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x21
    2, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x22
    29, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x23
    30, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0,
    0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x24
    2, 26, 26, 26, 20, 20, 20, 3, 20, 20, 3, 3, 20, 20, 20, 0, 20, 20, 20, 0, 24, 20, 3, 3, 20, 20, 20, 0, 0, 0, 0, 0,
    0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x25
    2, 28, 28, 28, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 0, 6, 6, 6, 25, 6, 6, 23, 6, 6, 6, 6, 0, 0, 0, 0, 0,
    0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x26
    7, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 0, 6, 6, 6, 25, 6, 6, 6, 6, 28, 28, 28, 0, 0, 0, 0, 0,
    0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x27
    2, 28, 28, 28, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x28
    2, 28, 28, 28, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 0, 3, 3, 3, 25, 9, 3, 3, 3, 3, 3, 3, 0, 0, 0, 0, 0,
    0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x29
    2, 26, 26, 26, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x2a
    7, 28, 28, 28, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 0, 0, 0, 0, 0, 0, 0, 6, 0, 7, 7, 7, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x2b
    2, 26, 26, 26, 20, 20, 20, 3, 20, 20, 3, 3, 20, 20, 20, 0, 20, 20, 20, 0, 9, 20, 3, 3, 20, 20, 20, 0, 0, 0, 0, 0,
    0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x2c
    2, 26, 26, 26, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 0, 9, 9, 9, 0, 9, 9, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x2d
    1, 0, 0, 28, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 0, 3, 3, 3, 0, 3, 3, 3, 3, 3, 3, 3, 0, 0, 0, 0, 0,
    0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x2e
    2, 28, 28, 28, 12, 12, 12, 11, 12, 12, 12, 11, 10, 10, 10, 0, 12, 12, 12, 25, 9, 9, 6, 6, 11, 11, 11, 0, 0, 0, 0, 0,
    0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x2f
    2, 28, 28, 28, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 0, 3, 3, 3, 25, 17, 3, 3, 3, 3, 3, 3, 0, 0, 0, 0, 0,
    0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x30
    2, 28, 28, 28, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 0, 31, 31, 31, 25, 32, 31, 3, 31, 31, 31, 31, 0, 0, 0, 0, 0,
    0, 0, 0, 31, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x31
    15, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x32
    2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x33
    2, 28, 28, 28, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 0, 3, 3, 3, 25, 1, 3, 3, 3, 3, 3, 3, 0, 0, 0, 0, 0,
    0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x34
    2, 28, 28, 28, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 0, 7, 7, 7, 0, 1, 1, 0, 7, 7, 7, 7, 0, 0, 0, 0, 0,
    0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x35
    2, 28, 28, 28, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 0, 3, 3, 3, 0, 24, 3, 3, 3, 3, 3, 3, 0, 0, 0, 0, 0,
    0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x36
    33, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x37
    2, 26, 26, 26, 10, 10, 10, 10, 0, 0, 0, 0, 10, 10, 10, 0, 10, 10, 10, 0, 9, 9, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x38
    2, 26, 26, 26, 9, 9, 9, 9, 9, 9, 9, 9, 0, 0, 0, 0, 9, 9, 9, 1, 9, 9, 1, 1, 9, 9, 9, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x39
    0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 1, 7, 7, 7, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x3a
    29, 28, 28, 28, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 0, 3, 3, 3, 25, 1, 3, 3, 3, 3, 3, 3, 0, 0, 0, 0, 0,
    0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x3b
    2, 28, 28, 28, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 0, 31, 31, 31, 0, 9, 9, 3, 6, 31, 31, 31, 0, 0, 0, 0, 0,
    0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x3c
    2, 28, 28, 28, 34, 34, 34, 34, 34, 34, 34, 34, 34, 34, 34, 0, 34, 34, 34, 0, 9, 9, 34, 34, 34, 34, 34, 0, 0, 0, 0, 0,
    0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x3d
    2, 26, 26, 26, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 5, 5, 5, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    // hit type 0x3e
    0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x3f
    2, 26, 26, 26, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0,
    0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x40
    2, 26, 26, 26, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 0, 9, 9, 9, 0, 9, 9, 0, 1, 9, 9, 9, 0, 0, 0, 0, 0,
    0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x41
    5, 26, 26, 26, 6, 6, 6, 6, 6, 6, 6, 6, 0, 0, 0, 0, 6, 6, 6, 0, 6, 6, 6, 6, 6, 6, 6, 0, 0, 0, 0, 0,
    0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x42
    2, 26, 26, 26, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    // hit type 0x43
    2, 26, 26, 26, 35, 35, 35, 35, 35, 35, 35, 35, 35, 35, 35, 0, 35, 35, 35, 0, 1, 1, 0, 0, 35, 35, 35, 0, 0, 0, 0, 0,
    0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x44
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 25, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x45
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x46
    5, 26, 26, 26, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x47
    7, 28, 28, 28, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 0, 6, 6, 6, 6, 1, 1, 1, 6, 6, 6, 6, 0, 0, 0, 0, 0,
    0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    // hit type 0x48
    5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1,
};
