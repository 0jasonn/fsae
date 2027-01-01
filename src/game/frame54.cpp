#include "engine/functions.h"
#include "game/part_native_init.h"
#include "global.h"

// Frame 0x54 (stageNo 1, room 3): its random blocks.

// Block lists of RandomBlockSet: (x, y) pairs ended by 0xff.
static const u8 blocks0[] = {0x15, 0x37, 0xff};
static const u8 blocks1[] = {0x19, 0x37, 0xff};
static const u8 blocks2[] = {0xb, 5, 0xff};
static const u8 blocks3[] = {0x19, 0x2f, 0xff};
static const u8 blocks4[] = {0x1d, 0x2f, 0xff};
static const u8 blocks5[] = {0x1a, 0x3b, 0xff};
static const u8 blocks6[] = {9, 5, 0xff};
static const u8 blocks7[] = {0xd, 5, 0xff};
static const u8 blocks8[] = {0xf, 5, 0xff};
static const u8 blocks9[] = {0x19, 0x35, 0xff};
static const u8 blocks10[] = {0x1d, 0x35, 0xff};
static const u8 blocks11[] = {0x16, 0x30, 0xff};
static const u8 blocks12[] = {0x16, 0x34, 0xff};
static const u8 blocks13[] = {0x1a, 0x3b, 0xff};
static const u8 blocks14[] = {0x1b, 0x39, 0xff};
static const u8 blocks15[] = {0x1b, 0x32, 0xff};
static const u8 blocks16[] = {0x1d, 0x31, 0xff};

// Sets up an area with random blocks: one list of each of five pairs, one of three and one of four.
void frame54_native_init(u8 param) {
    if (Random() & 1) {
        RandomBlockSet(blocks3, param);
    } else {
        RandomBlockSet(blocks4, param);
    }
    if (Random() & 1) {
        RandomBlockSet(blocks11, param);
    } else {
        RandomBlockSet(blocks12, param);
    }
    if (Random() & 1) {
        RandomBlockSet(blocks15, param);
    } else {
        RandomBlockSet(blocks16, param);
    }
    if (Random() & 1) {
        RandomBlockSet(blocks13, param);
    } else {
        RandomBlockSet(blocks5, param);
    }
    if (Random() & 1) {
        RandomBlockSet(blocks9, param);
    } else {
        RandomBlockSet(blocks10, param);
    }
    switch (Random() % 3) {
    case 0:
        RandomBlockSet(blocks0, param);
        break;
    case 1:
        RandomBlockSet(blocks1, param);
        break;
    case 2:
        RandomBlockSet(blocks14, param);
        break;
    }
    switch (Random() & 3) {
    case 0:
        RandomBlockSet(blocks6, param);
        break;
    case 1:
        RandomBlockSet(blocks2, param);
        break;
    case 2:
        RandomBlockSet(blocks7, param);
        break;
    case 3:
        RandomBlockSet(blocks8, param);
        break;
    }
}
