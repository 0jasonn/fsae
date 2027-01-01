#include "engine/functions.h"
#include "actor/enemy/em29.h"
#include "global.h"
#include "actor/enemy/encnt.h"
#include "game/encnt.h"
#include "engine/frame_counter.h"
#include "game/spawn_scripts.h"

// Encounter (spawn) handling: Enemy_StartScript, Encnt_Reset, Enemy_ArmSharedState, Encounter, encnt_move,
// area_check, encnt_setinit, encnt_getpos, housha0, plback, plfront, housha1, nopos, housha0att, plbackatt,
// plfrontatt, plfrontinit, plbackinit, encnt_poscheck, encnt_setem.

void encnt_poscheck(void);
void plback(EncntEntry *e, u16 index);
void plfront(EncntEntry *e, u16 index);
void plbackatt(EncntEntry *e, u16 index);
void plfrontatt(EncntEntry *e, u16 index);

// Handler of every encounter state
static void (*const encntStateFuncs[])(void) = {encnt_move, encnt_setinit, encnt_getpos, encnt_poscheck, encnt_setem};
// Places a spawn slot, by the group's kind
static const EncntPosFunc encntPosFuncs[] = {
    housha0, plback, plfront, housha1, nopos, housha0att, plbackatt, plfrontatt,
};
// (x, y) step offsets, eight steps in each of the four directions
static const s8 encntStepOffsets[] = {
    0, 0, 8, -16, -8, -16, 0, -32, 8, -48, -8, -48, 8, -64, -8, -64,
    0, 0, 16, 8, 16, -8, 32, 0, 48, 8, 48, -8, 64, 8, 64, -8,
    0, 0, 8, 16, -8, 16, 0, 32, 8, 48, -8, 48, 8, 64, -8, 64,
    0, 0, -16, 8, -16, -8, -32, 0, -48, 8, -48, -8, -64, 8, -64, -8,
};
// Records to pick from: one row of eight per level (1..3), then per difficulty of stage 2
static u8 encntRecordChoices[] = {
    0, 0, 0, 1, 1, 1, 2, 2,
    2, 2, 2, 3, 3, 3, 4, 4,
    5, 5, 5, 6, 6, 6, 7, 7,
    0, 0, 0, 1, 1, 1, 2, 2,
    2, 2, 2, 3, 3, 3, 4, 4,
    5, 5, 5, 6, 6, 6, 7, 7,
};
// The encounter records (all eight are equal)
static RecordEntry encntRecordTable[] = {
    {960, 480, 675, 1800, 20, 32, 16},
    {960, 480, 675, 1800, 20, 32, 16},
    {960, 480, 675, 1800, 20, 32, 16},
    {960, 480, 675, 1800, 20, 32, 16},
    {960, 480, 675, 1800, 20, 32, 16},
    {960, 480, 675, 1800, 20, 32, 16},
    {960, 480, 675, 1800, 20, 32, 16},
    {960, 480, 675, 1800, 20, 32, 16},
};
// Spawn tables selected by the triggers of an area (area_check)
static u16 encntSpawnTables[][8] = {
    {0x0003, 0x0100, 0x0003, 0x0100, 0x0003, 0x0100, 0x0003, 0x0100},
    {0x0000, 0x0200, 0x0000, 0x0300, 0x0000, 0x0300, 0x0000, 0x0400},
    {0x0003, 0x0200, 0x0003, 0x0300, 0x0003, 0x0300, 0x0003, 0x0400},
    {0x0004, 0x0200, 0x0004, 0x0300, 0x0004, 0x0300, 0x0004, 0x0400},
    {0x0006, 0x0200, 0x0006, 0x0300, 0x0006, 0x0300, 0x0006, 0x0400},
    {0x0007, 0x0200, 0x0007, 0x0300, 0x0007, 0x0300, 0x0007, 0x0400},
    {0x0008, 0x0200, 0x0008, 0x0300, 0x0008, 0x0300, 0x0008, 0x0400},
    {0x000e, 0x0200, 0x000e, 0x0300, 0x000e, 0x0300, 0x000e, 0x0400},
    {0x001d, 0x0200, 0x001d, 0x0300, 0x001d, 0x0300, 0x001d, 0x0400},
    {0x001e, 0x0200, 0x001e, 0x0300, 0x001e, 0x0300, 0x001e, 0x0400},
    {0x0011, 0x0200, 0x0011, 0x0300, 0x0011, 0x0300, 0x0011, 0x0400},
    {0x0016, 0x0100, 0x0016, 0x0100, 0x0016, 0x0200, 0x0016, 0x0200},
    {0x0017, 0x0200, 0x0017, 0x0200, 0x0017, 0x0300, 0x0017, 0x0300},
    {0x0020, 0x0200, 0x0020, 0x0200, 0x0020, 0x0300, 0x0020, 0x0300},
    {0x0024, 0x0100, 0x0024, 0x0100, 0x0024, 0x0200, 0x0024, 0x0200},
    {0x0025, 0x0100, 0x0025, 0x0100, 0x0025, 0x0200, 0x0025, 0x0200},
    {0x0022, 0x0100, 0x0022, 0x0100, 0x0022, 0x0200, 0x0022, 0x0200},
    {0x0028, 0x0100, 0x0028, 0x0100, 0x0028, 0x0200, 0x0028, 0x0200},
    {0x0005, 0x0200, 0x0005, 0x0200, 0x0005, 0x0300, 0x0005, 0x0300},
    {0x0005, 0x0201, 0x0005, 0x0201, 0x0005, 0x0301, 0x0005, 0x0301},
    {0x0005, 0x0202, 0x0005, 0x0202, 0x0005, 0x0302, 0x0005, 0x0302},
    {0x0005, 0x0203, 0x0005, 0x0203, 0x0005, 0x0303, 0x0005, 0x0303},
    {0x000d, 0x0200, 0x000d, 0x0200, 0x000d, 0x0300, 0x000d, 0x0300},
    {0x000d, 0x0201, 0x000d, 0x0201, 0x000d, 0x0301, 0x000d, 0x0301},
    {0x000d, 0x0202, 0x000d, 0x0202, 0x000d, 0x0302, 0x000d, 0x0302},
    {0x000d, 0x0203, 0x000d, 0x0203, 0x000d, 0x0303, 0x000d, 0x0303},
    {0x0009, 0x0200, 0x0009, 0x0300, 0x0009, 0x0300, 0x0009, 0x0400},
    {0x0009, 0x0201, 0x0009, 0x0301, 0x0009, 0x0301, 0x0009, 0x0401},
    {0x0009, 0x0202, 0x0009, 0x0302, 0x0009, 0x0302, 0x0009, 0x0402},
    {0x0012, 0x0100, 0x0012, 0x0100, 0x0012, 0x0200, 0x0012, 0x0200},
    {0x0013, 0x4100, 0x0013, 0x4100, 0x0013, 0x4200, 0x0013, 0x4200},
    {0x0014, 0x4100, 0x0014, 0x4100, 0x0014, 0x4200, 0x0014, 0x4200},
    {0x0015, 0x4100, 0x0015, 0x4100, 0x0015, 0x4200, 0x0015, 0x4200},
    {0x0018, 0x0100, 0x0018, 0x0100, 0x0018, 0x0100, 0x0018, 0x0100},
    {0x001b, 0x0100, 0x001b, 0x0100, 0x001b, 0x0200, 0x001b, 0x0200},
    {0x0023, 0x0100, 0x0023, 0x0200, 0x0023, 0x0101, 0x0023, 0x0201},
};

// Starts the script of the encounter enemy's type.
void Enemy_StartScript(Entity *e) {
    VS(e)->script = encntScripts[e->type2];
    honyaGetInfo(e);
}

// Encnt_Reset (0x0204363c, called by makemap_30): clears the encounter state and picks a random encounter record from
// the row of encntRecordChoices that belongs to the difficulty (mode 2) or the level, then copies the record's fields.
// The record assignment is written in both branches (the compiler merges the tails); with one assignment after the
// if/else the stored pointer is forwarded and the index multiply becomes smulbb instead of the ROM's mla + reload.
void Encnt_Reset(void) {
    MemClearFast(&encntState, 0x68);
    encntState.state = 0;
    encntSharedState[0] = 0;
    if (gameState.stageNo == 2) {
        encntState.record = &encntRecordTable[encntRecordChoices[(gameState.difficulty + 3) * 8 + (Random() & 7)]];
    } else {
        encntState.record = &encntRecordTable[encntRecordChoices[(gameState.level - 1) * 8 + (Random() & 7)]];
    }
    encntState.timerBase = encntState.record->a;
    encntState.recB = encntState.record->b;
    encntState.recC = encntState.record->c;
    encntState.recD = encntState.record->d;
    encntState.recE = encntState.record->e;
    encntState.timerRange = encntState.record->f;
    encntState.recG = encntState.record->g;
}

// Arms the shared encounter state (first byte of encntSharedState) and continues with the next set.
void Enemy_ArmSharedState(void) {
    encntSharedState[0] = 1;
    nextset();
}

// Runs the handler of the current encounter state unless the frame counter is stopped.
void Encounter(void) {
    if (frameCounter.stopRequest != 0) {
        return;
    }
    encntStateFuncs[encntState.state]();
}

// Counts the spawn timer down; when it ends, picks a player and, if an area is free, moves on to the next state.
void encnt_move(void) {
    if (encntSharedState[0] == 0) {
        return;
    }
    encntState.timer--;
    if (encntState.timer == 0) {
        if (GetVgRemain() >= 8 && encntSpawnCount <= 4) {
            if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0) {
                encntState.entity = playerWork[(Random() % gameState.playerCount) & 3].entity;
            } else {
                u32 idx = (Random() % gameState.playerCount) & 3;
                if (playerKeysPrev[idx] & 0x1000) {
                    idx ^= 1;
                }
                encntState.entity = playerWork[idx].entity;
            }
            int found = 1;
            if (!area_check(found)) {
                found = area_check(0);
            }
            if (found != 0) {
                encntState.state++;
                return;
            }
            nextset();
            return;
        } else {
            nextset();
            return;
        }
    } else if (encntState.timer == 1) {
        encntSpawnCount = 0;
        data_0212c540.flags |= 4;
    }
}

// Spawn trigger record of the area info table (GetInfoAdrs kind 4), 8 bytes; the list ends with x == 0xff.
typedef struct AreaTrigger {
    u8 x;
    u8 y;
    u8 width;
    u8 height;
    u8 spawnId[4];
} AreaTrigger;

// area_check (0x020438b4): true when the encounter player stands inside one of the trigger rectangles of the area's info
// table (kind 4) and that trigger has a spawn table for the current mode/level; it then selects the table.
BOOL area_check(u8 area) {
    AreaTrigger *trigger;
    Entity *player;
    u16 x;    // trigger x, then the player's x offset inside it
    u16 y;    // trigger y, then the player's y offset inside it
    u16 w;
    u16 h;
    u8 id;

    player = encntState.entity;
    trigger = (AreaTrigger *)GetInfoAdrs(area, 4);
    if (trigger == NULL) {
        return 0;
    }
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0 && (playerKeysPrev[player->type] & 0x1000)) {
        return 0;
    }
    for (; trigger->x != 0xff; trigger++) {
        x = ((AreaOffset *)areaOrigins)[area].x + trigger->x * 16;
        y = ((AreaOffset *)areaOrigins)[area].y + trigger->y * 16;
        x = player->x.HALF.HI - (s16)x;
        y = player->y.HALF.HI - (s16)y;
        w = trigger->width << 4;
        h = trigger->height << 4;
        if (x < w && y < h) {
            id = trigger->spawnId[gameState.stageNo == 2 ? gameState.difficulty : gameState.level - 1];
            if (id != 0) {
                encntState.table = encntSpawnTables[id];
                return 1;
            }
        }
    }
    return 0;
}

// Sets up a group of spawn slots from the encounter table around the player; gives up when too many of that enemy
// exist.
void encnt_setinit(void) {
    u8 index;
    int retry;
    u8 i;
    u8 angle;
    EntityNode *head;
    EntityNode *node;
    Entity *player;
    EncntEntry *entry;

    index = (Random() & 3) * 2;
    encntState.posA = encntState.table[index];
    encntState.posB = encntState.table[index + 1];
    encntState.limit = (encntState.table[index + 1] & 0x700) >> 8;
    encntState.kind = (encntState.table[index + 1] & 0xf000) >> 12;
    encntState.timerReload = (Random() & 1) + 3;
    retry = 0;
    for (head = objListHeads; head < objListHeads + 8; head++) {
        for (node = head->next; node != head; node = node->next) {
            if (((Entity *)node)->objKind == 3 && ((Entity *)node)->objId == encntState.posA) {
                if (retry++ > 8) {
                    nextset();
                    return;
                }
            }
        }
    }
    player = encntState.entity;
    angle = Random() & 0x1c;
    for (i = 0; i < encntState.limit; i++) {
        entry = &encntState.entries[i];
        entry->x = (u16)player->x.HALF.HI;
        entry->y = player->y.HALF.HI;
        entry->angle = angle;
        entry->taken = 0;
        entry->initialised = 0;
        angle = (angle + 4) & 0x1c;
    }
    encntState.state++;
    encntState.timer = encntState.timerReload;
}

// Moves the spawn slots with the handler of the group's kind until the timer ends, then goes on to the next state.
void encnt_getpos(void) {
    if (encntSharedState[0] == 0) {
        nextset();
        return;
    }
    u16 i;
    for (i = 0; i < encntState.limit; i++) {
        encntPosFuncs[encntState.kind](&encntEntries[i], i);
    }
    encntState.timer--;
    if (encntState.timer == 0) {
        encntState.state++;
        encntState.timer = 0x31;
    }
}

// housha0: moves a free spawn slot one step along its direction (angle 0..63, trigTable steps in 1/16). The slot is taken
// when the new position hits a blocked cell of the two occupancy grids (relative to the map origin), otherwise it moves.
void housha0(EncntEntry *e, u16 index) {
    u16 x;
    u16 y;
    u16 cell;

    if (e->taken != 0) {
        return;
    }
    x = (e->x + (trigTable[e->angle * 8] >> 4)) & 0x3ff;
    y = (e->y + (trigTable[e->angle * 8 + 0x40] >> 4)) & 0x3ff;
    cell = (x - mapState.originX) >> 4 | ((y - mapState.originY) >> 4) << 6;
    if (bgBuffLayer1.attr[cell] != 0 || bgBuffLayer2.attr[cell] != 0) {
        e->taken = 1;
    } else {
        e->x = x;
        e->y = y;
    }
}

// plback (0x02043cb8): runs plbackinit once, then moves the slot like housha0.
void plback(ENCNT_ *encnt, u16 index) {
    if (encnt->initialised == 0) {
        plbackinit(encnt, index);
    }
    if (encnt->taken == 0) {
        housha0(encnt, index);
    }
}

// plfront (0x02043cf0): the same as plback with plfrontinit in place of plbackinit.
void plfront(ENCNT_ *encnt, u16 index) {
    if (encnt->initialised == 0) {
        plfrontinit(encnt, index);
    }
    if (encnt->taken == 0) {
        housha0(encnt, index);
    }
}

// housha1: moves a free spawn slot along a random direction. On the first call the direction is picked at random (0..63);
// every call adds the step of that direction (trigTable, sine and cosine in 1/16 steps) to the slot position, wrapped to the
// 0x3ff range.
void housha1(EncntEntry *e, u16 index) {
    if (e->initialised == 0) {
        e->initialised++;
        e->angle = Random() & 0x3f;
    }
    e->x = (e->x + ((trigTable[e->angle * 4] << 4) >> 8)) & 0x3ff;
    e->y = (e->y + ((trigTable[e->angle * 4 + 0x40] << 4) >> 8)) & 0x3ff;
}

// Spawn kind without a path: puts the slot at (0, 0) and ends the movement in this frame.
void nopos(EncntEntry *e, u16 index) {
    e->x = 0;
    e->y = 0;
    encntState.timer = 1;
}

// housha0att: like housha0, but also counts blocked cells of the two neighbour grids around the target cell. The slot is
// taken when the target cell itself is blocked (counts 2) or when two or more neighbours are blocked.
void housha0att(EncntEntry *e, u16 index) {
    u16 x;
    u16 y;
    u16 cell;
    u16 i;
    u16 blocked;

    if (e->taken != 0) {
        return;
    }
    x = (e->x + (trigTable[e->angle * 8] >> 4)) & 0x3ff;
    y = (e->y + (trigTable[e->angle * 8 + 0x40] >> 4)) & 0x3ff;
    cell = (x - mapState.originX) >> 4 | ((y - mapState.originY) >> 4) << 6;
    blocked = 0;
    if (bgBuffLayer1.attr[cell] != 0 || bgBuffLayer2.attr[cell] != 0) {
        blocked = 2;
    }
    for (i = 0; i < 4; i++) {
        if (bgBuffLayer1.attr[cell + cellDeltaTable[i]] != 0 || bgBuffLayer2.attr[cell + cellDeltaTable[i]] != 0) {
            blocked++;
        }
    }
    if (blocked >= 2) {
        e->taken = 1;
    } else {
        e->x = x;
        e->y = y;
    }
}

// plbackatt and plfrontatt run the init function when initialised is clear, then housha0att when taken is clear.
void plbackatt(EncntEntry *e, u16 index) {
    if (e->initialised == 0) {
        plbackinit(e, index);
    }
    if (e->taken == 0) {
        housha0att(e, index);
    }
}

// Like plbackatt, for a slot that starts in front of the player.
void plfrontatt(EncntEntry *e, u16 index) {
    if (e->initialised == 0) {
        plfrontinit(e, index);
    }
    if (e->taken == 0) {
        housha0att(e, index);
    }
}

// plfrontinit (0x02043f70): first run of a spawn slot in front of the player: marks the slot initialised, takes the
// player's facing angle (the animation state when the direction is locked, else the rounded direction) and moves the
// slot by the step table entry for that angle.
void plfrontinit(EncntEntry *e, u16 index) {
    Entity *player;
    int step;

    e->initialised++;
    player = encntState.entity;
    if (player->direction & 0x80) {
        e->angle = player->animationState << 2;
    } else {
        e->angle = (player->direction + 4) & 0x18;
    }
    step = (e->angle + index) * 2;
    e->x += (u16)encntStepOffsets[step];
    e->y += (u16)encntStepOffsets[step + 1];
}

// plbackinit (0x02043fec): the same for a slot behind the player (the opposite angle, ^ 0x10).
void plbackinit(EncntEntry *e, u16 index) {
    Entity *player;
    int step;

    e->initialised++;
    player = encntState.entity;
    if (player->direction & 0x80) {
        e->angle = (player->animationState << 2) ^ 0x10;
    } else {
        e->angle = ((player->direction + 4) & 0x18) ^ 0x10;
    }
    step = (e->angle + index) * 2;
    e->x += (u16)encntStepOffsets[step];
    e->y += (u16)encntStepOffsets[step + 1];
}

// encnt_poscheck (0x0204406c): marks the spawn slots that are blocked by the map grid or too close to the player.
void encnt_poscheck(void) {
    EncntEntry *entry;
    u16 playerX;
    u16 playerY;
    u16 i;
    u16 cell;
    s16 diff;

    playerX = encntState.entity->x.HALF.HI;
    playerY = encntState.entity->y.HALF.HI;
    for (i = 0; i < encntState.limit; i++) {
        entry = &encntState.entries[i];
        entry->taken = 0;
        switch (encntState.kind) {
            case 0:
            case 1:
            case 2:
            case 5:
            case 6:
            case 7:
            default:
                entry->x = (entry->x & 0x3f0) + 8;
                entry->y = (entry->y & 0x3f0) + 8;
                cell = ((entry->x - mapState.originX) >> 4) | (((entry->y - mapState.originY) >> 4) << 6);
                if (bgBuffLayer1.attr[cell] != 0 || bgBuffLayer2.attr[cell] != 0) {
                    entry->taken = 1;
                }
            case 3:
                diff = entry->x - playerX;
                if (diff > -0x20 && diff < 0x20) {
                    diff = entry->y - playerY;
                    if (diff > -0x20 && diff < 0x20) {
                        entry->taken = 1;
                    }
                }
            case 4:
                break;
        }
    }
    encntState.state++;
}

// encnt_setem (0x020441cc): spawns the enemy of every free slot (a set object for kinds other than 4, an enemy for kind 4).
void encnt_setem(void) {
    EncntEntry *entry;
    u16 i;
    Entity *spawned;

    if (encntSharedState[0] == 0) {
        nextset();
        return;
    }
    if (encntState.kind != 4) {
        for (i = 0; i < encntState.limit; i++) {
            entry = &encntState.entries[i];
            if (entry->taken == 0) {
                spawned = GetSetWork(10, 0, 0);
                if (spawned != NULL) {
                    SPAWNV(spawned)->posA = encntState.posA;
                    SPAWNV(spawned)->posB = encntState.posB;
                    spawned->x.HALF.HI = entry->x;
                    spawned->y.HALF.HI = entry->y;
                    SPAWNV(spawned)->lifeTime = 0x4b0;
                    ResolveCollisionLayer(spawned);
                }
            }
        }
        nextset();
        return;
    }
    encntState.timer--;
    if (encntState.timer != 0) {
        return;
    }
    for (i = 0; i < encntState.limit; i++) {
        entry = &encntState.entries[i];
        if (entry->taken == 0) {
            spawned = GetEnemyWork(encntState.posA);
            if (spawned != NULL) {
                spawned->type = encntState.posB;
                spawned->x.HALF.HI = entry->x;
                spawned->y.HALF.HI = entry->y;
                SPAWNV(spawned)->lifeTime = 0x4b0;
                ResolveCollisionLayer(spawned);
            }
        }
    }
    nextset();
}
