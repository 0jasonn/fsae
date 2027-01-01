#include "engine/functions.h"
#include "game/part_native_init.h"
#include "global.h"

// Frame 0x4a (stageNo 1, room 3): its random blocks.

// Block lists of RandomBlockSet: (x, y) pairs ended by 0xff.
static const u8 blocks0[] = {0x16, 3, 0x17, 3, 0x18, 3, 0x16, 4, 0x17, 4, 0x18, 4, 0xff};
static const u8 blocks1[] = {0x11, 0x22, 0x12, 0x22, 0x13, 0x22, 6, 0x27, 7, 0x27, 8, 0x27, 0xff};
static const u8 blocks2[] = {3, 0x34, 0xa, 0x34, 0x11, 0x34, 0x18, 0x34, 0xff};
static const u8 blocks3[] = {6, 3, 7, 3, 8, 3, 6, 4, 7, 4, 8, 4, 0xff};
static const u8 blocks4[] = {6, 0xc, 7, 0xc, 8, 0xc, 6, 0xd, 7, 0xd, 8, 0xd, 0xff};
static const u8 blocks5[] = {4, 0x34, 0xb, 0x34, 0x12, 0x34, 0x19, 0x34, 0xff};
static const u8 blocks6[] = {0xa, 0x22, 0xb, 0x22, 0xc, 0x22, 0x15, 0x27, 0x16, 0x27, 0x17, 0x27, 0xff};
static const u8 blocks7[] = {5, 0x34, 0xc, 0x34, 0x13, 0x34, 0x1a, 0x34, 0xff};

// Sets up an area with random blocks: one of two lists, then two lists from each of two groups of three.
void frame4a_native_init(u8 param) {
    u8 roll;
    if (Random() & 1) {
        RandomBlockSet(blocks6, 0);
    } else {
        RandomBlockSet(blocks1, 0);
    }
    roll = Random();
    if (roll < 0x55) {
        RandomBlockSet(blocks3, 0);
        RandomBlockSet(blocks0, 0);
        RandomBlockSet(blocks2, 0);
        RandomBlockSet(blocks5, 0);
    } else if (roll < 0xaa) {
        RandomBlockSet(blocks3, 0);
        RandomBlockSet(blocks4, 0);
        RandomBlockSet(blocks2, 0);
        RandomBlockSet(blocks7, 0);
    } else {
        RandomBlockSet(blocks0, 0);
        RandomBlockSet(blocks4, 0);
        RandomBlockSet(blocks5, 0);
        RandomBlockSet(blocks7, 0);
    }
}
