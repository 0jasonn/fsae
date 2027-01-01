#include "engine/functions.h"
#include "game/part_native_init.h"
#include "global.h"

// Frame 0x20 (stageNo 0, room 1): its random blocks.

// Block lists of RandomBlockSet: (x, y) pairs ended by 0xff.
static const u8 blocks0[] = {3, 0x23, 4, 0x22, 5, 0x21, 0xff};
static const u8 blocks1[] = {0xa, 0x1a, 0xb, 0x1b, 0xc, 0x1c, 0xff};
static const u8 blocks2[] = {3, 4, 4, 4, 5, 4, 0xff};
static const u8 blocks3[] = {0x11, 4, 0x12, 4, 0x13, 4, 0xff};
static const u8 blocks4[] = {0xa, 0x15, 0xb, 0x14, 0xc, 0x13, 0xff};
static const u8 blocks5[] = {0x24, 0x29, 0xff};
static const u8 blocks6[] = {0x11, 0xe, 0x12, 0xd, 0x13, 0xc, 0xff};
static const u8 blocks7[] = {0x24, 0x26, 0xff};
static const u8 blocks8[] = {0xa, 4, 0xb, 4, 0xc, 4, 0xff};

// Sets up an area with random blocks: one list of each of two pairs, two of three further lists, and one of a last
// pair.
void frame20_native_init(u8 param) {
    u8 roll = Random();
    if (Random() & 1) {
        RandomBlockSet(blocks0, 0);
    } else {
        RandomBlockSet(blocks1, 0);
    }
    if (Random() & 1) {
        RandomBlockSet(blocks4, 0);
    } else {
        RandomBlockSet(blocks6, 0);
    }
    if (roll < 0x55) {
        RandomBlockSet(blocks2, 0);
        RandomBlockSet(blocks8, 0);
    } else if (roll < 0xaa) {
        RandomBlockSet(blocks2, 0);
        RandomBlockSet(blocks3, 0);
    } else {
        RandomBlockSet(blocks8, 0);
        RandomBlockSet(blocks3, 0);
    }
    if (Random() & 1) {
        RandomBlockSet(blocks7, 0);
    } else {
        RandomBlockSet(blocks5, 0);
    }
}
