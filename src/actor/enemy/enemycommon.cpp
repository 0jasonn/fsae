#include "engine/functions.h"
#include "actor/enemy/enemycommon.h"
#include "actor/enemy/enemy_main.h"
#include "game/ending.h"
#include "global.h"
#include "engine/player.h"

// Helpers shared by the enemies: set-up from the init table, directions, death, bullets, aim targets and item drops.

typedef int (*GetVGroupResultFunc)(Entity *, u16);

// Object ids dropped by a boss (EmBossDropRupee), one row of four per kind of drop
static const u8 emBossDropTable[][4] = {
    {1, 1, 1, 1},
    {1, 1, 2, 2},
    {2, 2, 2, 2},
    {2, 2, 3, 3},
    {3, 3, 3, 3},
    {3, 3, 3, 6},
    {3, 3, 6, 6},
    {3, 3, 6, 8},
};

// Main function of each enemy
extern const EntityFunc enemyMainTable[] = {
    em00_main, Em01, em02_main, Em03, em04_main, em05_main, Em06, em07_main,
    em08_main, Em09, Em0a, Em0b, Em0c, Em0d, Em0e, em0f_main,
    Em10, Em11, Em12, Em13, Em14, Em15, Em16, Em17,
    Em18, Em19, Em1a, Em1b, Em1c, Em1d, em1e_main, Em1f,
    Em20, Em21, Em22, Em23, Em24, Em25, Em26, Em27,
    Em28, Em29, Em2a, Em2b, Em2c, Em2d, em2e_main, em2f_main,
    Em30, Enemy_RunHandlerTable,
};

// Sets up a new enemy from its row of enemyInitTable (graphics, palette, health, attack values, speed); does nothing if
// that is done already. Returns TRUE when no graphics slot was free, so it has to be tried again.
BOOL EnemyInit(Entity *e) {
    const u16 *row;
    if (e->flags & 1) {
        return FALSE;
    }
    row = enemyInitTable + e->objId * 8;
    if (row[0] == 0xffff) {
        row = enemyInitIndirect[row[1]] + e->type * 8;
    }
    if (row[0] != 0) {
        if (row[0] & 0x8000) {
            e->tileLo = (u8)row[0];
            {
                u8 bits = (row[0] & 0x300) >> 8;
                e->spriteSettings.tileHi = bits;
            }
        } else {
            if (((GetVGroupResultFunc)GetVGroup)(e, row[0])) {
                return TRUE;
            }
        }
    }
    if (row[1] & 0x8000) {
        if (row[1] != 0x80ff) {
            e->spriteSettings.basePalette = row[1];
            e->spriteSettings.palette = e->spriteSettings.basePalette;
        }
    } else {
        e->spriteSettings.basePalette = GetObjColor(row[1] & 0xff);
        e->spriteSettings.palette = e->spriteSettings.basePalette;
    }
    e->flags = 1;
    e->spriteIndex = (u8)row[2];
    {
        u8 statusBits = (row[3] & 0x8000) >> 8;
        e->statusFlags = statusBits | 9;
    }
    e->hurtType = (u8)row[3];
    e->attackKnockback = (row[3] & 0x7f00) >> 8;
    e->attackDamage = (row[4] & 0xff00) >> 8;
    e->health = (u8)row[4];
    if (e->speed == 0) {
        e->speed = row[5];
    }
    e->hitType = (u8)row[6];
    e->collisionMask = row[7];
    e->animIndex = 0;
    UpdateSpriteForCollisionLayer(e);
    return FALSE;
}

// EmCharDir2 (0x02045a8c): the high nibble of a direction byte, or 0xff when the low nibble is clear.
u8 EmCharDir2(u8 a) {
    if ((a & 0xf) != 0) {
        return (u8)(a >> 4);
    }
    return 0xff;
}

// EmCharDir4 (0x02045aa0): quarter direction of a byte, 0xff for the value 4 in the low three bits.
u8 EmCharDir4(u8 a) {
    if ((a & 7) != 4) {
        return (u8)(((a + 4) & 0x1f) >> 3);
    }
    return 0xff;
}

// EmDie (0x02045ac0): spawns the death child of the enemy (or marks an existing one) and puts the enemy away.
void EmDie(Entity *e) {
    Entity *child;
    if (e->deathType != 0) {
        if (e->deathType & 0x80) {
            return;
        }
        child = GetSetWork(1, e->objId, e->deathType);
        if (child == NULL) {
            return;
        }
        ObjPosCopy(e, child);
        child->child = e;
        e->deathType |= 0x80;
        return;
    }
    if ((e->contactFlags & 0x7f) != 0x13) {
        child = GetSetWork(1, e->objId, 0);
        if (child != NULL) {
            ObjPosCopy(e, child);
            child->timer = e->unk_16;
            if (data_0212c540.unk_2 == 1) {
                child->type2 |= 0x80;
            }
        }
    }
    PutObjWork(e);
}

// EmPalamCopy (0x02045b74): copies the placement and scroll fields of src into dst.
void EmPalamCopy(Entity *src, Entity *dst) {
    dst->flags = src->flags & 0xfe;
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
    dst->layer = src->layer;
    dst->areaIndex = src->areaIndex;
    dst->linkedEntity = src->linkedEntity;
    dst->spawnSlot = src->spawnSlot;
    dst->unk_69 = src->unk_69;
    dst->unk_6b = src->unk_6b;
    *(u16 *)&dst->unk_6c[0] = *(u16 *)&src->unk_6c[0];
}

// EmGetTama (0x02045bd4): takes a free object, sets it up as a bullet of this enemy and registers it.
Entity *EmGetTama(Entity *e, u8 kind, u8 flags) {
    Entity *tama = GetObjWork();
    if (tama != NULL) {
        tama->objKind = 4;
        tama->objId = kind;
        tama->type = flags;
        ObjPosCopy(e, tama);
        RegistObjWork(5, tama);
    }
    return tama;
}

// EmDivPosSet (0x02045c20): copies the enemy's position to two pieces and nudges them apart by 6 units.
void EmDivPosSet(Entity *e, Entity *first, Entity *second) {
    if (first != NULL) {
        EmPalamCopy(e, first);
        if (GetCollisionDataRelativeToEntity(first, 6, 0) == 0) {
            if (first->x.HALF.HI + 6 < mapState.limitX) {
                first->x.HALF.HI = first->x.HALF.HI + 6;
            }
        }
    }
    if (second == NULL) {
        return;
    }
    EmPalamCopy(e, second);
    if (GetCollisionDataRelativeToEntity(second, -6, 0) != 0) {
        return;
    }
    if (first->x.HALF.HI - 6 >= 0) {
        second->x.HALF.HI = second->x.HALF.HI - 6;
    }
}

// EmMagneMove (0x02045cb0): pulls the enemy towards every player standing close enough on the same layer. A player counts
// when he faces the enemy; two players pulling in opposite directions cancel each other out, and each remaining pull is
// applied with the given speed (a pull that is not on one of the four directions also adds a sideways pull of 0x80).
// Returns the number of players that are still pulling.
u8 EmMagneMove(Entity *e, u16 speed) {
    u8 dir;
    PlayerData *pw;      // playerWork[i], the player being tested
    u8 j;
    u8 k;
    u8 base;
    u8 count;
    Entity *playerEntity;
    u8 i;
    u8 pullDir[4];

    pullDir[0] = pullDir[1] = pullDir[2] = pullDir[3] = 0xff;
    i = 0;
    count = 0;
    do {
        pw = &playerWork[i];
        if ((pw->magnetFlags & ~0xd2) == 0) {
            continue;
        }
        playerEntity = pw->entity;
        if (((e->layer & playerEntity->layer) >> 14) == 0) {
            continue;
        }
        if ((u16)(playerEntity->x.HALF.HI - e->x.HALF.HI + 0xc) > 0x18) {
            if ((u16)(playerEntity->y.HALF.HI - e->y.HALF.HI + 0xc) > 0x18) {
                continue;
            }
        }
        dir = GetFacingDirection(e, pw->entity);
        if (((dir + 0x14) & 0x18) >> 2 == pw->entity->animationState) {
            pullDir[count] = dir;
            count++;
        }
    } while (++i < gameState.playerCount);
    if (count != 0) {
        for (i = 0; i < count - 1; i++) {
            for (j = i + 1; j < count; j++) {
                if (((pullDir[i] + 0x14) & 0x18) == ((pullDir[j] + 4) & 0x18)) {
                    pullDir[i] = 0xff;
                    pullDir[j] = 0xff;
                    count -= 2;
                }
            }
        }
        for (k = 0; k < gameState.playerCount; k++) {
            if (pullDir[k] == 0xff) {
                continue;
            }
            base = (pullDir[k] + 4) & 0x18;
            LinearMoveDirection(e, speed, base);
            if ((pullDir[k] & 7) == 0) {
                continue;
            }
            if (((pullDir[k] - base) & 0x1f) < 0x10) {
                LinearMoveDirection(e, 0x80, (base + 8) & 0x18);
            } else {
                LinearMoveDirection(e, 0x80, (base - 8) & 0x18);
            }
        }
    }
    return count;
}

// EmGetAimPl (0x02045eb4): picks the enemy's aim target. Starts at a random player and walks round the players (in a
// random direction) until it finds one that is not pressing the pause key, has an entity and is alive; falls back to
// player 0's entity.
Entity *EmGetAimPl(void) {
    s8 index = Random() % gameState.playerCount;
    s8 step = (Random() & 1) ? 1 : -1;
    s8 tries;
    for (tries = 0; tries < gameState.playerCount; tries++) {
        PlayerData *player = &playerWork[index];
        if (!(playerKeysPrev[index] & 0x1000) && player->entity != NULL && player->entity->health != 0) {
            return player->entity;
        }
        index += step;
        if (index == gameState.playerCount) {
            index = 0;
        }
        if (index == -1) {
            index = gameState.playerCount - 1;
        }
    }
    return playerWork[0].entity;
}

// EmBossDropRupee (0x02045f8c): a boss drops four set-work objects around e. kind (clamped to 7) selects a row of four
// object ids in the boss drop table; the objects are created starting at a random column of the row, each one aimed
// 2 direction steps further round, and are placed at e's position plus the given offsets.
void EmBossDropRupee(Entity *e, u8 kind, s16 offsetX, s16 offsetY) {
    const u8 *row;
    u8 i;
    u8 column;
    u8 dropDirection;
    if (kind > 7) {
        kind = 7;
    }
    row = emBossDropTable[kind];
    column = Random() & 3;
    dropDirection = ((e->knockbackDirection ^ 0x10) - 3) & 0x1f;
    for (i = 0; i < 4; i++) {
        Entity *drop = GetSetWork(0, row[column], 1);
        if (drop != NULL) {
            drop->direction = dropDirection | 0x80;
            ObjPosCopyOfs32(e, drop, offsetX << 16, offsetY << 16);
        }
        column = (column + 1) & 3;
        dropDirection = (dropDirection + 2) & 0x1f;
    }
}

// MultiEventSet (0x0204602c): walks a list of 8-byte event records until the 0xffff terminator. Each record is
// registered as a stop block; the matching actors get their area and item bookkeeping updated.
void MultiEventSet(u16 *list, u8 a, u8 b, u8 c) {
    Entity *e;
    if (list[0] == 0xffff) {
        return;
    }
    do {
        if (RegistStopBlock(list, c) != 0) {
            e = GetObjWork();
            if (e != NULL) {
                if (InitObjFromEntry(e, list, c) != 0) {
                    e->areaIndex = c;
                    if (e->objKind == 6) {
                        if (e->objId != 0x21) {
                            if (e->objId == 0x2d) {
                                multiEventTypes[e->timer & 3] = e->type2;
                            }
                        } else {
                            e->tileLo = ItemRegist(e->type);
                            multiEventTypes[e->timer & 3] = e->type;
                        }
                    }
                }
            }
        }
        list += 4;
    } while (list[0] != 0xffff);
}
