#include "game/frame_load.h"

// Part 0x6c for four players: its event and treasure lists, its info rows and its part record.

// Event lists for MultiEventSet (info rows 0 and 1), 4 halfwords per event; 0xffff ends a list.
static u16 part6c_events0[] = {
    0xc21, 0xa00, 0x10a8, 0x1b8,
    0xc21, 0xa00, 0x10b8, 0x1a8,
    0xc21, 0xa00, 0x1108, 0x1a8,
    0xc21, 0xa00, 0x1118, 0x1b8,
    0xc5e, 0x700, 0x48,   0x168,
    0xc5e, 0x700, 0x178,  0x178,
    0xffff, 0,
};
static u16 part6c_events1[] = {
    0x621, 0, 0x88,  0x128,
    0x621, 0, 0xe8,  0xd8,
    0x621, 0, 0x148, 0x128,
    0xffff, 0,
};

// Info row 2: an empty list.
static u16 part6c_list2[] = {0xffff};

// Treasure list (info row 3), 4 bytes per entry; 0xff ends it.
static u8 part6c_takara[] = {5, 4, 7, 0, 11, 4, 7, 0, 16, 4, 7, 0, 22, 4, 7, 0, 0xff, 0};

static u32 part6c_infoRows[8] = {
    (u32)part6c_events0, (u32)part6c_events1, (u32)part6c_list2, (u32)part6c_takara,
};

PartRecord part6cRecord = {0x6c, 4, 0, part6c_infoRows};
