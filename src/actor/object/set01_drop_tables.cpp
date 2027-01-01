#include "actor/object/set01.h"

// What a defeated enemy can drop (set01_spawnRandom): set01_dropTableByType picks the drop table of the enemy type, the
// item level of the player who defeated it picks one of its eight lists, and one of the list's 32 entries is taken at
// random. An entry is the id of the set object to create, 0xff for nothing.

static const u8 set01_drops0[] = {
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
};
// The lists of a table by item level
static const u8 *const set01_dropRows0[] = {
    set01_drops0, set01_drops0, set01_drops0, set01_drops0, set01_drops0, set01_drops0, set01_drops0, set01_drops0,
};
static const u8 set01_drops4[] = {
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
};
static const u8 *const set01_dropRows4[] = {
    set01_drops4, set01_drops4, set01_drops4, set01_drops4, set01_drops4, set01_drops4, set01_drops4, set01_drops4,
};
static const u8 set01_drops5[] = {
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2,
};
static const u8 *const set01_dropRows5[] = {
    set01_drops5, set01_drops5, set01_drops5, set01_drops5, set01_drops5, set01_drops5, set01_drops5, set01_drops5,
};
static const u8 set01_drops6[] = {
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3,
};
static const u8 *const set01_dropRows6[] = {
    set01_drops6, set01_drops6, set01_drops6, set01_drops6, set01_drops6, set01_drops6, set01_drops6, set01_drops6,
};
static const u8 set01_drops7[] = {
    3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
    3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 6, 6, 6, 6,
};
static const u8 *const set01_dropRows7[] = {
    set01_drops7, set01_drops7, set01_drops7, set01_drops7, set01_drops7, set01_drops7, set01_drops7, set01_drops7,
};
static const u8 set01_drops8_0[] = {
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 8, 8, 8, 8,
};
static const u8 set01_drops8_1[] = {
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 8, 8, 8, 8, 8, 8,
};
static const u8 set01_drops8_2[] = {
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
};
static const u8 set01_drops8_3[] = {
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
};
static const u8 set01_drops8_4[] = {
    6, 6, 6, 6, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
};
static const u8 set01_drops8_5[] = {
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
};
static const u8 set01_drops8_6[] = {
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
};
static const u8 set01_drops8_7[] = {
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
};
static const u8 *const set01_dropRows8[] = {
    set01_drops8_0, set01_drops8_1, set01_drops8_2, set01_drops8_3, set01_drops8_4, set01_drops8_5, set01_drops8_6,
    set01_drops8_7,
};
static const u8 set01_drops9_0[] = {
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 9, 9, 9, 9,
};
static const u8 set01_drops9_1[] = {
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 9, 9, 9, 9, 9, 9,
};
static const u8 set01_drops9_2[] = {
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9,
};
static const u8 set01_drops9_3[] = {
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 9, 9, 9, 9, 9, 9,
    9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9,
};
static const u8 set01_drops9_4[] = {
    8, 8, 8, 8, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9,
    9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9,
};
static const u8 set01_drops9_5[] = {
    9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9,
    9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9,
};
static const u8 set01_drops9_6[] = {
    9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9,
    9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9,
};
static const u8 set01_drops9_7[] = {
    9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9,
    9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9,
};
static const u8 *const set01_dropRows9[] = {
    set01_drops9_0, set01_drops9_1, set01_drops9_2, set01_drops9_3, set01_drops9_4, set01_drops9_5, set01_drops9_6,
    set01_drops9_7,
};
static const u8 set01_drops10_0[] = {
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9,
};
static const u8 set01_drops10_1[] = {
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 9, 9, 9, 9, 9, 9,
    9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9,
};
static const u8 set01_drops10_2[] = {
    8, 8, 8, 8, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9,
    9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9,
};
static const u8 set01_drops10_3[] = {
    9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9,
    9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9,
};
static const u8 set01_drops10_4[] = {
    9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9,
    9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 4, 4, 4, 4, 4, 4,
};
static const u8 set01_drops10_5[] = {
    9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9,
    9, 9, 9, 9, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
};
static const u8 set01_drops10_6[] = {
    9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9,
    9, 9, 9, 9, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
};
static const u8 set01_drops10_7[] = {
    9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9,
    9, 9, 9, 9, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
};
static const u8 *const set01_dropRows10[] = {
    set01_drops10_0, set01_drops10_1, set01_drops10_2, set01_drops10_3, set01_drops10_4, set01_drops10_5,
    set01_drops10_6, set01_drops10_7,
};
static const u8 set01_drops11_0[] = {
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 8, 8, 8, 8,
};
static const u8 set01_drops11_1[] = {
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 8, 8, 8, 8,
};
static const u8 set01_drops11_2[] = {
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 8, 8, 8, 8,
};
static const u8 set01_drops11_3[] = {
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 8, 8, 8, 8,
};
static const u8 set01_drops11_4[] = {
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 8, 8, 8, 8,
};
static const u8 set01_drops11_5[] = {
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 8, 8, 8, 8,
};
static const u8 set01_drops11_6[] = {
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 8, 8, 8, 8,
};
static const u8 set01_drops11_7[] = {
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 8, 8, 8, 8,
};
static const u8 *const set01_dropRows11[] = {
    set01_drops11_0, set01_drops11_1, set01_drops11_2, set01_drops11_3, set01_drops11_4, set01_drops11_5,
    set01_drops11_6, set01_drops11_7,
};
// The drop tables set01_dropTableByType selects from
const u8 *const *set01_dropTables[] = {
    set01_dropRows0, set01_dropRows0, set01_dropRows0, set01_dropRows0, set01_dropRows4, set01_dropRows5,
    set01_dropRows6, set01_dropRows7, set01_dropRows8, set01_dropRows9, set01_dropRows10, set01_dropRows11,
};
// Drop table of every enemy type
extern const u8 set01_dropTableByType[] = {
    5, 0, 0, 5, 5, 6, 5, 5, 6, 7, 0, 0, 0, 0, 0, 0,
    8, 5, 10, 8, 8, 8, 8, 7, 5, 5, 0, 8, 10, 7, 7, 0,
    7, 6, 7, 0, 8, 8, 6, 6, 9, 0, 0, 0, 0, 0, 0, 0,
};
