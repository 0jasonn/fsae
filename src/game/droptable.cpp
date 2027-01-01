#include "game/droptable.h"

// Drop tables: what bushes, pots, chests and enemies give, by stage, item level and heart level. The spawn
// lists hold 32 kind codes, one picked at random.

// Kind 0x12 gives its first record when Random() & 0x1f is at most this, per heart level
u8 Set_Kind12Threshold[] = {32, 24, 16, 8, 3, 24, 0, 0};
// Spawn record per kind: set id, type, type2 and an unused byte
u8 Set_KindRecords[][4] = {
    {0, 1, 1, 1}, {0, 1, 1, 1}, {0, 2, 1, 5}, {0, 3, 1, 20}, {0, 6, 1, 50}, {0, 8, 1, 100}, {0, 9, 1, 200}, {0, 0, 1, 8},
    {0, 7, 1, 0}, {0, 10, 1, 0}, {0, 11, 1, 0}, {0, 12, 1, 0}, {0, 13, 1, 0}, {0, 4, 1, 0}, {0, 8, 1, 0}, {0, 9, 1, 0},
    {0, 5, 1, 0}, {0, 9, 0, 0}, {0, 9, 0, 0},
};
// Rupee gains of the item levels, one row per stage
u16 itemLevelThresholds[] = {
    150, 200, 250, 300, 350, 400, 3000, 9999,
    150, 200, 250, 300, 350, 400, 3000, 9999,
    150, 200, 250, 300, 350, 400, 3000, 9999,
    150, 200, 250, 300, 350, 400, 3000, 9999,
    150, 200, 250, 300, 350, 400, 3000, 9999,
    150, 200, 250, 300, 350, 400, 3000, 9999,
    150, 200, 250, 300, 350, 400, 3000, 9999,
};
static u8 chestList0[] = {
    1, 1, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 5, 14, 14, 17,
};
static u8 chestList1[] = {
    1, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 6, 14, 14, 17,
};
static u8 chestList2[] = {
    2, 2, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5, 6, 17, 17,
};
static u8 chestList3[] = {
    3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 6, 6, 6, 6, 17, 17,
};
static u8 chestList4[] = {
    3, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 17, 17, 17, 17,
};
static u8 chestList5[] = {
    4, 5, 5, 5, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17,
};
// Chest kind list per item level
u8 *takara_kindLists[] = {
    chestList0, chestList1, chestList2, chestList3, chestList4, chestList5, chestList5, chestList5,
};
static u8 chestFlagList0[] = {
    3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 6, 6, 17, 17,
};
static u8 chestFlagList1[] = {
    3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5, 5, 6, 6, 6, 17, 17,
};
static u8 chestFlagList2[] = {
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5, 5, 5, 4, 4, 5, 5, 17, 17, 17, 17,
};
static u8 chestFlagList3[] = {
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 17, 17, 17, 17,
};
static u8 chestFlagList4[] = {
    5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 17, 17, 17, 17, 17, 17, 17, 17,
};
static u8 chestFlagList5[] = {
    5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17,
};
// Chest kind list per item level, chests with a flag
u8 *takara_kindListsFlag[] = {
    chestFlagList0, chestFlagList1, chestFlagList2, chestFlagList3, chestFlagList4, chestFlagList5,
    chestFlagList5, chestFlagList5,
};
static u8 chestListB0[] = {
    3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 6, 6, 17, 17,
};
static u8 chestListB1[] = {
    3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5, 5, 6, 6, 6, 17, 17,
};
static u8 chestListB2[] = {
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5, 5, 5, 6, 6, 6, 6, 17, 17, 17, 17,
};
static u8 chestListB3[] = {
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 17, 17, 17, 17,
};
static u8 chestListB4[] = {
    5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 17, 17, 17, 17, 17, 17, 17, 17,
};
static u8 chestListB5[] = {
    5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17,
};
// Second chest kind list per item level
u8 *takara_kindLists2[] = {
    chestListB0, chestListB1, chestListB2, chestListB3, chestListB4, chestListB5, chestListB5, chestListB5,
};
// Chance out of 256 that Set_TrySpawnChild spawns, per kind table
u8 Set_SpawnChanceTable[8] = {48, 48, 48, 48, 12};
// Heart rows of a stage: [level][tier of the lowest counter]
static u8 heartRows0[][4] = {{1, 1, 2, 2}, {1, 2, 2, 2}, {1, 3, 3, 4}, {2, 3, 4, 4}};
static u8 heartRows1[][4] = {{4, 4, 4, 4}, {4, 4, 4, 4}, {4, 4, 4, 4}, {4, 4, 4, 4}};
static u8 heartRows2[][4] = {{1, 1, 2, 2}, {1, 2, 2, 2}, {1, 3, 3, 4}, {2, 3, 4, 4}};
static u8 heartRows3[][4] = {{1, 1, 2, 2}, {1, 2, 2, 2}, {1, 3, 3, 4}, {2, 3, 4, 4}};
static u8 heartRows4[][4] = {{1, 1, 2, 2}, {1, 2, 2, 2}, {1, 3, 3, 4}, {2, 3, 4, 4}};
// Heart level table of every stage
u8 (*heartLevelTables[])[4] = {heartRows3, heartRows4, heartRows2, heartRows0, heartRows3, heartRows3, heartRows1};
// Spawn table 0, stages 0, 1, 4, 6: one list per item level
static u8 spawnList0a0[] = {
    1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 18, 18, 18, 18, 18, 18, 18, 18, 12, 12, 14, 14, 9, 9, 10, 11, 11,
};
static u8 spawnList0a1[] = {
    17, 17, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 3, 3, 18, 18, 18, 18, 18, 18, 18, 18, 12, 12, 14, 14, 9, 9, 10, 11, 11,
};
static u8 spawnList0a2[] = {
    17, 17, 17, 1, 1, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 18, 18, 18, 18, 18, 18, 18, 18, 12, 14, 14, 9, 9, 9, 10, 11, 11,
};
static u8 spawnList0a3[] = {
    17, 17, 17, 17, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 18, 18, 18, 18, 18, 18, 18, 18, 14, 9, 9, 10, 9, 10, 11, 11,
};
static u8 spawnList0a4[] = {
    17, 17, 17, 17, 17, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 10, 11, 11, 11,
};
static u8 spawnList0a5[] = {
    17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 3, 3, 3, 3,
    18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 10, 11, 11, 11,
};
static u8 spawnList0a6[] = {
    17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 3, 3, 3, 3,
    18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 10, 11, 11, 11,
};
static u8 spawnList0a7[] = {
    17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 3, 3, 3, 3,
    18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 10, 11, 11, 11,
};
static u8 *spawnLevels0a[] = {
    spawnList0a0, spawnList0a1, spawnList0a2, spawnList0a3, spawnList0a4, spawnList0a5,
    spawnList0a6, spawnList0a7,
};
// Spawn table 0, stage 2: one list per item level
static u8 spawnList0b0[] = {
    17, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 12, 18, 18, 18, 18, 18, 18, 18, 18, 12, 14, 14, 9, 9, 10, 10, 11, 11,
};
static u8 spawnList0b1[] = {
    17, 17, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 3, 3, 18, 18, 18, 18, 18, 18, 18, 18, 12, 14, 14, 9, 9, 10, 10, 11, 11,
};
static u8 spawnList0b2[] = {
    17, 17, 17, 1, 1, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 18, 18, 18, 18, 18, 18, 18, 18, 12, 14, 14, 9, 9, 10, 10, 11, 11,
};
static u8 spawnList0b3[] = {
    17, 17, 17, 17, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 18, 18, 18, 18, 18, 18, 18, 18, 14, 9, 9, 10, 10, 10, 11, 11,
};
static u8 spawnList0b4[] = {
    17, 17, 17, 17, 17, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 18, 18, 18, 18, 18, 18, 18, 18, 9, 10, 10, 10, 11, 11, 11,
};
static u8 spawnList0b5[] = {
    17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 3, 3, 3, 3,
    18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 10, 11, 11, 11,
};
static u8 spawnList0b6[] = {
    17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 3, 3, 3, 3,
    18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 10, 11, 11, 11,
};
static u8 spawnList0b7[] = {
    17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 3, 3, 3, 3,
    18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 10, 11, 11, 11,
};
static u8 *spawnLevels0b[] = {
    spawnList0b0, spawnList0b1, spawnList0b2, spawnList0b3, spawnList0b4, spawnList0b5,
    spawnList0b6, spawnList0b7,
};
// Spawn table 0, stage 3: one list per item level
static u8 spawnList0c0[] = {
    2, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 12, 12, 18, 18, 18, 18, 18, 18, 18, 18, 14, 14, 9, 10, 11, 11, 11, 11,
};
static u8 spawnList0c1[] = {
    17, 2, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 3, 3, 18, 18, 18, 18, 18, 18, 18, 18, 12, 14, 14, 9, 10, 11, 11, 11, 11,
};
static u8 spawnList0c2[] = {
    17, 3, 17, 1, 1, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 18, 18, 18, 18, 18, 18, 18, 18, 12, 14, 14, 9, 10, 11, 11, 11, 11,
};
static u8 spawnList0c3[] = {
    17, 17, 17, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 18, 18, 18, 18, 18, 18, 18, 18, 14, 9, 9, 10, 10, 10, 11, 11,
};
static u8 spawnList0c4[] = {
    17, 17, 17, 17, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 10, 11, 11, 11,
};
static u8 spawnList0c5[] = {
    17, 17, 17, 17, 17, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 10, 11, 11, 11,
};
static u8 spawnList0c6[] = {
    17, 17, 17, 17, 17, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 10, 11, 11, 11,
};
static u8 spawnList0c7[] = {
    17, 17, 17, 17, 17, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 10, 11, 11, 11,
};
static u8 *spawnLevels0c[] = {
    spawnList0c0, spawnList0c1, spawnList0c2, spawnList0c3, spawnList0c4, spawnList0c5,
    spawnList0c6, spawnList0c7,
};
// Spawn table 0, stage 5: one list per item level
static u8 spawnList0d0[] = {
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 18, 18, 18, 18, 18, 18, 18, 18, 12, 12, 9, 9, 10, 11, 11,
};
static u8 spawnList0d1[] = {
    17, 17, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 18, 18, 18, 18, 18, 18, 18, 18, 12, 12, 9, 9, 10, 11, 11,
};
static u8 spawnList0d2[] = {
    17, 17, 17, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 18, 18, 18, 18, 18, 18, 18, 18, 12, 9, 9, 9, 10, 11, 11,
};
static u8 spawnList0d3[] = {
    17, 17, 17, 17, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 9, 10, 11, 11,
};
static u8 spawnList0d4[] = {
    17, 17, 17, 17, 17, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 10, 11, 11, 11,
};
static u8 spawnList0d5[] = {
    17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 3, 3, 3, 3,
    18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 10, 11, 11, 11,
};
static u8 spawnList0d6[] = {
    17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 3, 3, 3, 3,
    18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 10, 11, 11, 11,
};
static u8 spawnList0d7[] = {
    17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 3, 3, 3, 3,
    18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 10, 11, 11, 11,
};
static u8 *spawnLevels0d[] = {
    spawnList0d0, spawnList0d1, spawnList0d2, spawnList0d3, spawnList0d4, spawnList0d5,
    spawnList0d6, spawnList0d7,
};
// Spawn table 1, stages 0, 4, 5, 6: one list per item level
static u8 spawnList1a0[] = {
    2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 4, 18, 18, 18, 18, 18, 18, 18, 18, 12, 12, 12, 12, 9, 9, 10, 10, 11, 11,
};
static u8 spawnList1a1[] = {
    2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 4, 4, 18, 18, 18, 18, 18, 18, 18, 18, 12, 12, 12, 9, 9, 10, 10, 11, 11,
};
static u8 spawnList1a2[] = {
    2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 18, 18, 18, 18, 18, 18, 18, 18, 18, 12, 12, 9, 9, 10, 10, 11, 11,
};
static u8 spawnList1a3[] = {
    2, 2, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 18, 18, 18, 18, 18, 18, 18, 18, 18, 12, 9, 9, 10, 10, 11, 11,
};
static u8 spawnList1a4[] = {
    2, 2, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 18, 18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 11, 11,
};
static u8 spawnList1a5[] = {
    3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 18, 18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 11, 11,
};
static u8 spawnList1a6[] = {
    3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 18, 18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 11, 11,
};
static u8 spawnList1a7[] = {
    3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 18, 18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 11, 11,
};
static u8 *spawnLevels1a[] = {
    spawnList1a0, spawnList1a1, spawnList1a2, spawnList1a3, spawnList1a4, spawnList1a5,
    spawnList1a6, spawnList1a7,
};
// Spawn table 1, stage 1: one list per item level
static u8 spawnList1b0[] = {
    2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 4, 18, 18, 18, 18, 18, 18, 18, 18, 12, 12, 12, 12, 9, 9, 10, 10, 11, 11,
};
static u8 spawnList1b1[] = {
    2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 4, 4, 18, 18, 18, 18, 18, 18, 18, 18, 12, 12, 12, 9, 9, 10, 10, 11, 11,
};
static u8 spawnList1b2[] = {
    2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 18, 18, 18, 18, 18, 18, 18, 18, 18, 12, 12, 9, 9, 10, 10, 11, 11,
};
static u8 spawnList1b3[] = {
    2, 2, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 18, 18, 18, 18, 18, 18, 18, 18, 18, 12, 9, 9, 10, 10, 11, 11,
};
static u8 spawnList1b4[] = {
    2, 2, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 18, 18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 11, 11,
};
static u8 spawnList1b5[] = {
    3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 18, 18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 11, 11,
};
static u8 spawnList1b6[] = {
    3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 18, 18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 11, 11,
};
static u8 spawnList1b7[] = {
    3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 18, 18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 11, 11,
};
static u8 *spawnLevels1b[] = {
    spawnList1b0, spawnList1b1, spawnList1b2, spawnList1b3, spawnList1b4, spawnList1b5,
    spawnList1b6, spawnList1b7,
};
// Spawn table 1, stages 2, 3: one list per item level
static u8 spawnList1c0[] = {
    2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 4, 18, 18, 18, 18, 18, 18, 18, 18, 12, 12, 12, 12, 9, 9, 10, 10, 11, 11,
};
static u8 spawnList1c1[] = {
    2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 4, 4, 18, 18, 18, 18, 18, 18, 18, 18, 12, 12, 12, 9, 9, 10, 10, 11, 11,
};
static u8 spawnList1c2[] = {
    2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 18, 18, 18, 18, 18, 18, 18, 18, 18, 12, 12, 9, 9, 10, 10, 11, 11,
};
static u8 spawnList1c3[] = {
    2, 2, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 18, 18, 18, 18, 18, 18, 18, 18, 18, 12, 9, 9, 10, 10, 11, 11,
};
static u8 spawnList1c4[] = {
    2, 2, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 18, 18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 11, 11,
};
static u8 spawnList1c5[] = {
    3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 18, 18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 11, 11,
};
static u8 spawnList1c6[] = {
    3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 18, 18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 11, 11,
};
static u8 spawnList1c7[] = {
    3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 18, 18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 11, 11,
};
static u8 *spawnLevels1c[] = {
    spawnList1c0, spawnList1c1, spawnList1c2, spawnList1c3, spawnList1c4, spawnList1c5,
    spawnList1c6, spawnList1c7,
};
// Spawn table 2, stages 0, 4, 5, 6: one list per item level
static u8 spawnList2a0[] = {
    1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 18, 18, 18, 12, 12, 14, 14, 9, 9, 9, 10, 10, 10, 3, 3, 3, 3,
};
static u8 spawnList2a1[] = {
    17, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 18, 18, 18, 12, 14, 14, 9, 9, 9, 10, 10, 10,
};
static u8 spawnList2a2[] = {
    17, 17, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 18, 18, 18, 12, 14, 14, 14, 9, 9, 9, 10, 10, 10,
};
static u8 spawnList2a3[] = {
    17, 17, 17, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 18, 18, 18, 12, 14, 9, 9, 10, 10, 10,
};
static u8 spawnList2a4[] = {
    17, 17, 17, 17, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 18, 18, 18, 9, 9, 9, 10, 10, 10,
};
static u8 spawnList2a5[] = {
    17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 3, 3, 3, 3,
    18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 10, 11, 11, 11,
};
static u8 spawnList2a6[] = {
    17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 3, 3, 3, 3,
    18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 10, 11, 11, 11,
};
static u8 spawnList2a7[] = {
    17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 3, 3, 3, 3,
    18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 10, 11, 11, 11,
};
static u8 *spawnLevels2a[] = {
    spawnList2a0, spawnList2a1, spawnList2a2, spawnList2a3, spawnList2a4, spawnList2a5,
    spawnList2a6, spawnList2a7,
};
// Spawn table 2, stages 1, 2: one list per item level
static u8 spawnList2b0[] = {
    1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 18, 18, 18, 12, 12, 14, 14, 9, 9, 9, 10, 10, 10, 3, 3, 3, 3,
};
static u8 spawnList2b1[] = {
    17, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 18, 18, 18, 12, 14, 14, 9, 9, 9, 10, 10, 10,
};
static u8 spawnList2b2[] = {
    17, 17, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 18, 18, 18, 12, 14, 14, 14, 9, 9, 9, 10, 10, 10,
};
static u8 spawnList2b3[] = {
    17, 17, 17, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 18, 18, 18, 12, 14, 9, 9, 10, 10, 10,
};
static u8 spawnList2b4[] = {
    17, 17, 17, 17, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 18, 18, 18, 9, 9, 9, 10, 10, 10,
};
static u8 spawnList2b5[] = {
    17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 3, 3, 3, 3,
    18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 10, 11, 11, 11,
};
static u8 spawnList2b6[] = {
    17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 3, 3, 3, 3,
    18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 10, 11, 11, 11,
};
static u8 spawnList2b7[] = {
    17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 3, 3, 3, 3,
    18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 10, 11, 11, 11,
};
static u8 *spawnLevels2b[] = {
    spawnList2b0, spawnList2b1, spawnList2b2, spawnList2b3, spawnList2b4, spawnList2b5,
    spawnList2b6, spawnList2b7,
};
// Spawn table 2, stage 3: one list per item level
static u8 spawnList2c0[] = {
    1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 18, 18, 18, 12, 12, 14, 14, 9, 9, 9, 10, 10, 10, 3, 3, 3, 3,
};
static u8 spawnList2c1[] = {
    17, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 18, 18, 18, 12, 14, 14, 9, 9, 9, 10, 10, 10,
};
static u8 spawnList2c2[] = {
    17, 17, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 18, 18, 18, 12, 14, 14, 14, 9, 9, 9, 10, 10, 10,
};
static u8 spawnList2c3[] = {
    17, 17, 17, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 18, 18, 18, 12, 14, 9, 9, 10, 10, 10,
};
static u8 spawnList2c4[] = {
    17, 17, 17, 17, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 18, 18, 18, 9, 9, 9, 10, 10, 10,
};
static u8 spawnList2c5[] = {
    17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 3, 3, 3, 3,
    18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 10, 11, 11, 11,
};
static u8 spawnList2c6[] = {
    17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 3, 3, 3, 3,
    18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 10, 11, 11, 11,
};
static u8 spawnList2c7[] = {
    17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 3, 3, 3, 3,
    18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 10, 11, 11, 11,
};
static u8 *spawnLevels2c[] = {
    spawnList2c0, spawnList2c1, spawnList2c2, spawnList2c3, spawnList2c4, spawnList2c5,
    spawnList2c6, spawnList2c7,
};
// Spawn table 3, stages 0, 1, 2, 3, 4, 5, 6: one list per item level
static u8 spawnList3a0[] = {
    17, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 12, 12, 18, 18, 18, 18, 18, 18, 18, 18, 14, 14, 9, 9, 10, 10, 11, 11,
};
static u8 spawnList3a1[] = {
    17, 17, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 3, 3, 18, 18, 18, 18, 18, 18, 18, 18, 12, 14, 14, 9, 9, 10, 10, 11, 11,
};
static u8 spawnList3a2[] = {
    17, 17, 17, 1, 1, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 18, 18, 18, 18, 18, 18, 18, 18, 12, 14, 14, 9, 9, 10, 10, 11, 11,
};
static u8 spawnList3a3[] = {
    17, 17, 17, 17, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 18, 18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 9, 10, 10, 11, 11,
};
static u8 spawnList3a4[] = {
    17, 17, 17, 17, 2, 17, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 18, 18, 18, 18, 18, 18, 18, 18, 18, 9, 10, 10, 10, 11, 11, 11,
};
static u8 spawnList3a5[] = {
    17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 3, 3, 3, 3,
    18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 10, 11, 11, 11,
};
static u8 spawnList3a6[] = {
    17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 3, 3, 3, 3,
    18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 10, 11, 11, 11,
};
static u8 spawnList3a7[] = {
    17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 3, 3, 3, 3,
    18, 18, 18, 18, 18, 18, 18, 18, 9, 9, 10, 10, 10, 11, 11, 11,
};
static u8 *spawnLevels3a[] = {
    spawnList3a0, spawnList3a1, spawnList3a2, spawnList3a3, spawnList3a4, spawnList3a5,
    spawnList3a6, spawnList3a7,
};
// Spawn table 4, stages 0, 1, 2, 3, 4, 6: one list per item level
static u8 spawnList4a0[] = {
    1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 12, 12, 18, 18, 18, 18, 18, 18, 18, 18, 14, 14, 9, 10, 11, 11, 11, 11,
};
static u8 spawnList4a1[] = {
    1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 1, 12, 18, 18, 18, 18, 18, 18, 18, 18, 14, 14, 9, 10, 11, 11, 11, 11,
};
static u8 spawnList4a2[] = {
    1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 1, 12, 18, 18, 18, 18, 18, 18, 18, 18, 2, 14, 9, 10, 11, 11, 11, 11,
};
static u8 spawnList4a3[] = {
    1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 1, 1, 18, 18, 18, 18, 18, 18, 18, 18, 2, 3, 9, 10, 11, 11, 11, 11,
};
static u8 spawnList4a4[] = {
    1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 3, 2, 3, 18, 18, 18, 18, 18, 18, 18, 18, 17, 3, 9, 10, 11, 11, 11, 11,
};
static u8 spawnList4a5[] = {
    1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 18, 18, 18, 18, 18, 18, 18, 18, 17, 17, 9, 10, 11, 11, 11, 11,
};
static u8 spawnList4a6[] = {
    1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 18, 18, 18, 18, 18, 18, 18, 18, 9, 10, 11, 11, 11, 11, 17, 17,
};
static u8 spawnList4a7[] = {
    1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 18, 18, 18, 18, 18, 18, 18, 18, 9, 10, 11, 11, 11, 11, 17, 17,
};
static u8 *spawnLevels4a[] = {
    spawnList4a0, spawnList4a1, spawnList4a2, spawnList4a3, spawnList4a4, spawnList4a5,
    spawnList4a6, spawnList4a7,
};
// Spawn table 4, stage 5: one list per item level
static u8 spawnList4b0[] = {
    1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 12, 12, 18, 18, 18, 18, 18, 18, 18, 18, 1, 1, 9, 10, 11, 11, 11, 11,
};
static u8 spawnList4b1[] = {
    1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 1, 12, 18, 18, 18, 18, 18, 18, 18, 18, 1, 2, 9, 10, 11, 11, 11, 11,
};
static u8 spawnList4b2[] = {
    1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 1, 12, 18, 18, 18, 18, 18, 18, 18, 18, 2, 2, 9, 10, 11, 11, 11, 11,
};
static u8 spawnList4b3[] = {
    1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 1, 1, 18, 18, 18, 18, 18, 18, 18, 18, 2, 3, 9, 10, 11, 11, 11, 11,
};
static u8 spawnList4b4[] = {
    1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 3, 2, 3, 18, 18, 18, 18, 18, 18, 18, 18, 17, 3, 9, 10, 11, 11, 11, 11,
};
static u8 spawnList4b5[] = {
    1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 18, 18, 18, 18, 18, 18, 18, 18, 17, 17, 9, 10, 11, 11, 11, 11,
};
static u8 spawnList4b6[] = {
    1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 18, 18, 18, 18, 18, 18, 18, 18, 17, 17, 9, 10, 11, 11, 11, 11,
};
static u8 spawnList4b7[] = {
    1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 18, 18, 18, 18, 18, 18, 18, 18, 17, 17, 9, 10, 11, 11, 11, 11,
};
static u8 *spawnLevels4b[] = {
    spawnList4b0, spawnList4b1, spawnList4b2, spawnList4b3, spawnList4b4, spawnList4b5,
    spawnList4b6, spawnList4b7,
};
// Lists of one spawn table, per stage
static u8 **spawnStages0[] = {
    spawnLevels0a, spawnLevels0a, spawnLevels0b, spawnLevels0c, spawnLevels0a, spawnLevels0d, spawnLevels0a,
};
static u8 **spawnStages1[] = {
    spawnLevels1a, spawnLevels1b, spawnLevels1c, spawnLevels1c, spawnLevels1a, spawnLevels1a, spawnLevels1a,
};
static u8 **spawnStages2[] = {
    spawnLevels2a, spawnLevels2b, spawnLevels2b, spawnLevels2c, spawnLevels2a, spawnLevels2a, spawnLevels2a,
};
// Chest record per kind: set id, type, type2 and value written to +0x7e
u8 takara_kindRecords[][4] = {
    {11, 1, 0, 1}, {11, 1, 0, 1}, {11, 2, 0, 5}, {11, 3, 0, 20}, {11, 6, 0, 50}, {11, 8, 0, 100}, {11, 9, 0, 200},
    {11, 0, 1, 8}, {0, 7, 0, 0}, {11, 10, 0, 0}, {11, 11, 0, 0}, {11, 12, 0, 0}, {11, 13, 0, 0}, {11, 4, 0, 0},
    {0, 8, 0, 0}, {0, 9, 0, 0}, {11, 5, 2, 0}, {0, 9, 0, 0}, {0, 9, 0, 0},
};
static u8 **spawnStages3[] = {
    spawnLevels3a, spawnLevels3a, spawnLevels3a, spawnLevels3a, spawnLevels3a, spawnLevels3a, spawnLevels3a,
};
// Kind 0x11 gives its first record when Random() & 0x1f is at most this, per stage
u8 Set_Kind11Threshold[8] = {32, 32, 32, 32, 32, 32, 32};
static u8 **spawnStages4[] = {
    spawnLevels4a, spawnLevels4a, spawnLevels4a, spawnLevels4a, spawnLevels4a, spawnLevels4b, spawnLevels4a,
};
// Kind lists per table index, stage and item level
u8 ***Set_KindTables[] = {spawnStages0, spawnStages1, spawnStages2, spawnStages3, spawnStages4};
