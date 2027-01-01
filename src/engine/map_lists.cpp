#include "engine/map_lists.h"
#include "actor/enemy/em2f.h"
#include "actor/object/multiroom.h"
#include "actor/object/set69_3.h"
#include "engine/bg_buff.h"
#include "game/triangle.h"

// Resource lists of the maps (see MapLoad): the rooms of MultiRoomInit with their BG animation lists, the lists of
// em2f and set69, and one list for every room part (PartsSet) and every frame (FrameSet).
// The lists are not in index order everywhere: mwcc lays out the variables of a file by a size sort, and this order of
// declaration is the one that gives the order of the original.

// The map work buffer that FrameSet and PartsSet copy into both BG layers, as the destinations of the lists
#define MAP_WORK    triangleTable             // layer 1
#define PART_WORK2  (triangleTable + 0x400)   // layer 2 of a part
#define FRAME_WORK2 (triangleTable + 0x1000)  // layer 2 of a frame

static const u16 multiRoom_bgAnm0[] = {0, 0xffff};
static const u16 multiRoom_bgAnm5[] = {19, 13, 14, 15, 16, 17, 0xffff};
static const u16 multiRoom_bgAnm2[] = {7, 8, 9, 10, 11, 12, 20, 21, 0xffff};
static const u16 multiRoom_bgAnm3[] = {6, 13, 14, 15, 16, 17, 0xffff};
static const u16 multiRoom_bgAnm13[] = {32, 13, 14, 15, 16, 17, 0xffff};
static const u16 multiRoom_bgAnm10[] = {29, 30, 0xffff};
static const u16 multiRoom_bgAnm8[] = {24, 25, 26, 27, 0xffff};
static const u16 multiRoom_bgAnm9[] = {28, 31, 0xffff};
static const u16 multiRoom_bgAnm6[] = {22, 23, 0xffff};
static const u16 multiRoom_bgAnm1[] = {1, 2, 3, 4, 18, 5, 0xffff};
static const MapLoadEntry multiRoom_map0[] = {
    {0xa | MAP_NEXT, (void *)0x06008000, 0xb},
    {0xc | MAP_NEXT, (void *)0x0600c000, 0xd},
    {0xe | MAP_NEXT, (void *)0x06010000, 0xf},
    {0x12 | MAP_NEXT, bgBuffLayer1.unk_7004, 0x13},
    {0x14 | MAP_NEXT, bgBuffLayer2.unk_7004, 0x15},
    {0x16 | MAP_NEXT, bgBuffLayer1.cellMap, 0x17},
    {0x18 | MAP_NEXT, bgBuffLayer2.cellMap, 0x19},
    {0x0 | MAP_NEXT, (void *)0x06003000, 0x1},
    {0xa, NULL, 0},
};
static const MapLoadEntry multiRoom_map1[] = {
    {0x1a | MAP_NEXT, (void *)0x06008000, 0x1b},
    {0x1c | MAP_NEXT, (void *)0x0600c000, 0x1d},
    {0x1e | MAP_NEXT, bgBuffLayer1.unk_7004, 0x1f},
    {0x20 | MAP_NEXT, bgBuffLayer2.unk_7004, 0x21},
    {0x22 | MAP_NEXT, bgBuffLayer1.cellMap, 0x23},
    {0x24 | MAP_NEXT, bgBuffLayer2.cellMap, 0x25},
    {0x18, NULL, 0},
};
static const MapLoadEntry multiRoom_map2[] = {
    {0x2c | MAP_NEXT, (void *)0x06008000, 0x2d},
    {0x2e | MAP_NEXT, (void *)0x0600c000, 0x2f},
    {0x30 | MAP_NEXT, bgBuffLayer1.unk_7004, 0x31},
    {0x32 | MAP_NEXT, bgBuffLayer2.unk_7004, 0x33},
    {0x34 | MAP_NEXT, bgBuffLayer1.cellMap, 0x35},
    {0x36 | MAP_NEXT, bgBuffLayer2.cellMap, 0x37},
    {0x8 | MAP_NEXT, (void *)0x06003000, 0x9},
    {0x19, NULL, 0},
};
static const MapLoadEntry multiRoom_map3[] = {
    {0x3a | MAP_NEXT, (void *)0x06008000, 0x3b},
    {0x3c | MAP_NEXT, (void *)0x0600c000, 0x3d},
    {0x3e | MAP_NEXT, bgBuffLayer1.unk_7004, 0x3f},
    {0x40 | MAP_NEXT, bgBuffLayer2.unk_7004, 0x41},
    {0x42 | MAP_NEXT, bgBuffLayer1.cellMap, 0x43},
    {0x44 | MAP_NEXT, bgBuffLayer2.cellMap, 0x45},
    {0x1a, NULL, 0},
};
static const MapLoadEntry multiRoom_map4[] = {
    {0x1a | MAP_NEXT, (void *)0x06008000, 0x1b},
    {0x1c | MAP_NEXT, (void *)0x0600c000, 0x1d},
    {0x2a | MAP_NEXT, (void *)0x0600b000, 0x2b},
    {0x28 | MAP_NEXT, (void *)0x0600f000, 0x29},
    {0x1e | MAP_NEXT, bgBuffLayer1.unk_7004, 0x1f},
    {0x20 | MAP_NEXT, bgBuffLayer2.unk_7004, 0x21},
    {0x22 | MAP_NEXT, bgBuffLayer1.cellMap, 0x23},
    {0x24 | MAP_NEXT, bgBuffLayer2.cellMap, 0x25},
    {0x1d, NULL, 0},
};
static const MapLoadEntry multiRoom_map6[] = {
    {0x48 | MAP_NEXT, (void *)0x06008000, 0x49},
    {0x4a | MAP_NEXT, (void *)0x0600c000, 0x4b},
    {0x4c | MAP_NEXT, bgBuffLayer1.unk_7004, 0x4d},
    {0x4e | MAP_NEXT, bgBuffLayer2.unk_7004, 0x4f},
    {0x50 | MAP_NEXT, bgBuffLayer1.cellMap, 0x51},
    {0x52 | MAP_NEXT, bgBuffLayer2.cellMap, 0x53},
    {0x2b, NULL, 0},
};
static const MapLoadEntry multiRoom_map7[] = {
    {0x54 | MAP_NEXT, (void *)0x06008000, 0x55},
    {0x56 | MAP_NEXT, (void *)0x0600c000, 0x57},
    {0x58 | MAP_NEXT, bgBuffLayer1.unk_7004, 0x59},
    {0x5a | MAP_NEXT, bgBuffLayer2.unk_7004, 0x5b},
    {0x5c | MAP_NEXT, bgBuffLayer1.cellMap, 0x5d},
    {0x5e | MAP_NEXT, bgBuffLayer2.cellMap, 0x5f},
    {0x2f, NULL, 0},
};
static const MapLoadEntry multiRoom_map8[] = {
    {0x60 | MAP_NEXT, (void *)0x06008000, 0x61},
    {0x62 | MAP_NEXT, (void *)0x0600c000, 0x63},
    {0x64 | MAP_NEXT, bgBuffLayer1.unk_7004, 0x65},
    {0x66 | MAP_NEXT, bgBuffLayer2.unk_7004, 0x67},
    {0x68 | MAP_NEXT, bgBuffLayer1.cellMap, 0x69},
    {0x6a | MAP_NEXT, bgBuffLayer2.cellMap, 0x6b},
    {0x2d, NULL, 0},
};
static const MapLoadEntry multiRoom_map9[] = {
    {0x78 | MAP_NEXT, (void *)0x06008000, 0x79},
    {0x7a | MAP_NEXT, (void *)0x0600c000, 0x7b},
    {0x58 | MAP_NEXT, bgBuffLayer1.unk_7004, 0x59},
    {0x5a | MAP_NEXT, bgBuffLayer2.unk_7004, 0x5b},
    {0x5c | MAP_NEXT, bgBuffLayer1.cellMap, 0x5d},
    {0x5e | MAP_NEXT, bgBuffLayer2.cellMap, 0x5f},
    {0x2c, NULL, 0},
};
static const MapLoadEntry multiRoom_map10[] = {
    {0x6c | MAP_NEXT, (void *)0x06008000, 0x6d},
    {0x6e | MAP_NEXT, (void *)0x0600c000, 0x6f},
    {0x70 | MAP_NEXT, bgBuffLayer1.unk_7004, 0x71},
    {0x72 | MAP_NEXT, bgBuffLayer2.unk_7004, 0x73},
    {0x74 | MAP_NEXT, bgBuffLayer1.cellMap, 0x75},
    {0x76 | MAP_NEXT, bgBuffLayer2.cellMap, 0x77},
    {0x33, NULL, 0},
};
static const MapLoadEntry multiRoom_map11[] = {
    {0x1a | MAP_NEXT, (void *)0x06008000, 0x1b},
    {0x1c | MAP_NEXT, (void *)0x0600c000, 0x1d},
    {0x1e | MAP_NEXT, bgBuffLayer1.unk_7004, 0x1f},
    {0x20 | MAP_NEXT, bgBuffLayer2.unk_7004, 0x21},
    {0x22 | MAP_NEXT, bgBuffLayer1.cellMap, 0x23},
    {0x24 | MAP_NEXT, bgBuffLayer2.cellMap, 0x25},
    {0x2a, NULL, 0},
};
static const MapLoadEntry multiRoom_map12[] = {
    {0x7c | MAP_NEXT, (void *)0x06008000, 0x7d},
    {0x7e | MAP_NEXT, (void *)0x0600c000, 0x7f},
    {0x30 | MAP_NEXT, bgBuffLayer1.unk_7004, 0x31},
    {0x32 | MAP_NEXT, bgBuffLayer2.unk_7004, 0x33},
    {0x34 | MAP_NEXT, bgBuffLayer1.cellMap, 0x35},
    {0x36 | MAP_NEXT, bgBuffLayer2.cellMap, 0x37},
    {0x8 | MAP_NEXT, (void *)0x06003000, 0x9},
    {0x30, NULL, 0},
};
static const MapLoadEntry multiRoom_map13[] = {
    {0x3a | MAP_NEXT, (void *)0x06008000, 0x3b},
    {0x3c | MAP_NEXT, (void *)0x0600c000, 0x3d},
    {0x3e | MAP_NEXT, bgBuffLayer1.unk_7004, 0x3f},
    {0x40 | MAP_NEXT, bgBuffLayer2.unk_7004, 0x41},
    {0x42 | MAP_NEXT, bgBuffLayer1.cellMap, 0x43},
    {0x44 | MAP_NEXT, bgBuffLayer2.cellMap, 0x45},
    {0x31, NULL, 0},
};
static const MapLoadEntry multiRoom_map14[] = {
    {0xa | MAP_NEXT, (void *)0x06008000, 0xb},
    {0xc | MAP_NEXT, (void *)0x0600c000, 0xd},
    {0xe | MAP_NEXT, (void *)0x06010000, 0xf},
    {0x12 | MAP_NEXT, bgBuffLayer1.unk_7004, 0x13},
    {0x14 | MAP_NEXT, bgBuffLayer2.unk_7004, 0x15},
    {0x16 | MAP_NEXT, bgBuffLayer1.cellMap, 0x17},
    {0x18 | MAP_NEXT, bgBuffLayer2.cellMap, 0x19},
    {0x0 | MAP_NEXT, (void *)0x06003000, 0x1},
    {0x32, NULL, 0},
};

const MapLoadEntry *const multiRoom_maps[] = {
    multiRoom_map0, multiRoom_map1, multiRoom_map2, multiRoom_map3, multiRoom_map4,
    multiRoom_map3, multiRoom_map6, multiRoom_map7, multiRoom_map8, multiRoom_map9,
    multiRoom_map10, multiRoom_map11, multiRoom_map12, multiRoom_map13, multiRoom_map14,
};

const u16 *const multiRoom_bgAnms[] = {
    multiRoom_bgAnm0, multiRoom_bgAnm1, multiRoom_bgAnm2, multiRoom_bgAnm3, multiRoom_bgAnm1,
    multiRoom_bgAnm5, multiRoom_bgAnm6, NULL, multiRoom_bgAnm8, multiRoom_bgAnm9,
    multiRoom_bgAnm10, multiRoom_bgAnm1, multiRoom_bgAnm2, multiRoom_bgAnm13, multiRoom_bgAnm0,
};

const MapLoadEntry em2f_mapData[] = {
    {0x10 | MAP_NEXT, (void *)0x06010000, 0x11},
    {0x2 | MAP_NEXT, (void *)0x06003000, 0x3},
    {0x27, NULL, 0},
};

static const MapLoadEntry partMap176[] = {{0x572 | MAP_NEXT, MAP_WORK, 0x573}, {0x574, PART_WORK2, 0x575}};
static const MapLoadEntry frameMap1[] = {{0x84 | MAP_NEXT, MAP_WORK, 0x85}, {0x86, FRAME_WORK2, 0x87}};
static const MapLoadEntry frameMap3[] = {{0x8c | MAP_NEXT, MAP_WORK, 0x8d}, {0x8e, FRAME_WORK2, 0x8f}};
static const MapLoadEntry frameMap4[] = {{0x90 | MAP_NEXT, MAP_WORK, 0x91}, {0x92, FRAME_WORK2, 0x93}};
static const MapLoadEntry frameMap5[] = {{0x94 | MAP_NEXT, MAP_WORK, 0x95}, {0x96, FRAME_WORK2, 0x97}};
static const MapLoadEntry frameMap6[] = {{0x98 | MAP_NEXT, MAP_WORK, 0x99}, {0x9a, FRAME_WORK2, 0x9b}};
static const MapLoadEntry frameMap94[] = {{0x9c | MAP_NEXT, MAP_WORK, 0x9d}, {0x9e, FRAME_WORK2, 0x9f}};
static const MapLoadEntry frameMap95[] = {{0xa0 | MAP_NEXT, MAP_WORK, 0xa1}, {0xa2, FRAME_WORK2, 0xa3}};
static const MapLoadEntry frameMap96[] = {{0xa4 | MAP_NEXT, MAP_WORK, 0xa5}, {0xa6, FRAME_WORK2, 0xa7}};
static const MapLoadEntry frameMap97[] = {{0xa8 | MAP_NEXT, MAP_WORK, 0xa9}, {0xaa, FRAME_WORK2, 0xab}};
static const MapLoadEntry frameMap98[] = {{0xac | MAP_NEXT, MAP_WORK, 0xad}, {0xae, FRAME_WORK2, 0xaf}};
static const MapLoadEntry frameMap99[] = {{0xb0 | MAP_NEXT, MAP_WORK, 0xb1}, {0xb2, FRAME_WORK2, 0xb3}};
static const MapLoadEntry frameMap100[] = {{0xb4 | MAP_NEXT, MAP_WORK, 0xb5}, {0xb6, FRAME_WORK2, 0xb7}};
static const MapLoadEntry frameMap101[] = {{0xb8 | MAP_NEXT, MAP_WORK, 0xb9}, {0xba, FRAME_WORK2, 0xbb}};
static const MapLoadEntry frameMap102[] = {{0xbc | MAP_NEXT, MAP_WORK, 0xbd}, {0xbe, FRAME_WORK2, 0xbf}};
static const MapLoadEntry frameMap103[] = {{0xc0 | MAP_NEXT, MAP_WORK, 0xc1}, {0xc2, FRAME_WORK2, 0xc3}};
static const MapLoadEntry frameMap104[] = {{0xc4 | MAP_NEXT, MAP_WORK, 0xc5}, {0xc6, FRAME_WORK2, 0xc7}};
static const MapLoadEntry frameMap105[] = {{0xc8 | MAP_NEXT, MAP_WORK, 0xc9}, {0xca, FRAME_WORK2, 0xcb}};
static const MapLoadEntry frameMap106[] = {{0xcc | MAP_NEXT, MAP_WORK, 0xcd}, {0xce, FRAME_WORK2, 0xcf}};
static const MapLoadEntry frameMap107[] = {{0xd0 | MAP_NEXT, MAP_WORK, 0xd1}, {0xd2, FRAME_WORK2, 0xd3}};
static const MapLoadEntry frameMap108[] = {{0xd4 | MAP_NEXT, MAP_WORK, 0xd5}, {0xd6, FRAME_WORK2, 0xd7}};
static const MapLoadEntry frameMap109[] = {{0xd8 | MAP_NEXT, MAP_WORK, 0xd9}, {0xda, FRAME_WORK2, 0xdb}};
static const MapLoadEntry frameMap110[] = {{0xdc | MAP_NEXT, MAP_WORK, 0xdd}, {0xde, FRAME_WORK2, 0xdf}};
static const MapLoadEntry frameMap111[] = {{0xe0 | MAP_NEXT, MAP_WORK, 0xe1}, {0xe2, FRAME_WORK2, 0xe3}};
static const MapLoadEntry frameMap112[] = {{0xe4 | MAP_NEXT, MAP_WORK, 0xe5}, {0xe6, FRAME_WORK2, 0xe7}};
static const MapLoadEntry frameMap113[] = {{0xe8 | MAP_NEXT, MAP_WORK, 0xe9}, {0xea, FRAME_WORK2, 0xeb}};
static const MapLoadEntry frameMap114[] = {{0xec | MAP_NEXT, MAP_WORK, 0xed}, {0xee, FRAME_WORK2, 0xef}};
static const MapLoadEntry frameMap115[] = {{0xf0 | MAP_NEXT, MAP_WORK, 0xf1}, {0xf2, FRAME_WORK2, 0xf3}};
static const MapLoadEntry frameMap116[] = {{0xf4 | MAP_NEXT, MAP_WORK, 0xf5}, {0xf6, FRAME_WORK2, 0xf7}};
static const MapLoadEntry frameMap117[] = {{0xf8 | MAP_NEXT, MAP_WORK, 0xf9}, {0xfa, FRAME_WORK2, 0xfb}};
static const MapLoadEntry frameMap118[] = {{0xfc | MAP_NEXT, MAP_WORK, 0xfd}, {0xfe, FRAME_WORK2, 0xff}};
static const MapLoadEntry frameMap7[] = {{0x100 | MAP_NEXT, MAP_WORK, 0x101}, {0x102, FRAME_WORK2, 0x103}};
static const MapLoadEntry frameMap8[] = {{0x104 | MAP_NEXT, MAP_WORK, 0x105}, {0x106, FRAME_WORK2, 0x107}};
static const MapLoadEntry frameMap9[] = {{0x108 | MAP_NEXT, MAP_WORK, 0x109}, {0x10a, FRAME_WORK2, 0x10b}};
static const MapLoadEntry frameMap10[] = {{0x10c | MAP_NEXT, MAP_WORK, 0x10d}, {0x10e, FRAME_WORK2, 0x10f}};
static const MapLoadEntry frameMap11[] = {{0x110 | MAP_NEXT, MAP_WORK, 0x111}, {0x112, FRAME_WORK2, 0x113}};
static const MapLoadEntry frameMap12[] = {{0x114 | MAP_NEXT, MAP_WORK, 0x115}, {0x116, FRAME_WORK2, 0x117}};
static const MapLoadEntry frameMap13[] = {{0x118 | MAP_NEXT, MAP_WORK, 0x119}, {0x11a, FRAME_WORK2, 0x11b}};
static const MapLoadEntry frameMap14[] = {{0x11c | MAP_NEXT, MAP_WORK, 0x11d}, {0x11e, FRAME_WORK2, 0x11f}};
static const MapLoadEntry frameMap15[] = {{0x120 | MAP_NEXT, MAP_WORK, 0x121}, {0x122, FRAME_WORK2, 0x123}};
static const MapLoadEntry frameMap16[] = {{0x124 | MAP_NEXT, MAP_WORK, 0x125}, {0x126, FRAME_WORK2, 0x127}};
static const MapLoadEntry partMap61[] = {{0x3a6 | MAP_NEXT, MAP_WORK, 0x3a7}, {0x3a8, PART_WORK2, 0x3a9}};
static const MapLoadEntry frameMap18[] = {{0x12c | MAP_NEXT, MAP_WORK, 0x12d}, {0x12e, FRAME_WORK2, 0x12f}};
static const MapLoadEntry frameMap19[] = {{0x130 | MAP_NEXT, MAP_WORK, 0x131}, {0x132, FRAME_WORK2, 0x133}};
static const MapLoadEntry frameMap20[] = {{0x134 | MAP_NEXT, MAP_WORK, 0x135}, {0x136, FRAME_WORK2, 0x137}};
static const MapLoadEntry frameMap21[] = {{0x138 | MAP_NEXT, MAP_WORK, 0x139}, {0x13a, FRAME_WORK2, 0x13b}};
static const MapLoadEntry frameMap22[] = {{0x13c | MAP_NEXT, MAP_WORK, 0x13d}, {0x13e, FRAME_WORK2, 0x13f}};
static const MapLoadEntry frameMap23[] = {{0x140 | MAP_NEXT, MAP_WORK, 0x141}, {0x142, FRAME_WORK2, 0x143}};
static const MapLoadEntry frameMap24[] = {{0x144 | MAP_NEXT, MAP_WORK, 0x145}, {0x146, FRAME_WORK2, 0x147}};
static const MapLoadEntry frameMap25[] = {{0x148 | MAP_NEXT, MAP_WORK, 0x149}, {0x14a, FRAME_WORK2, 0x14b}};
static const MapLoadEntry frameMap26[] = {{0x14c | MAP_NEXT, MAP_WORK, 0x14d}, {0x14e, FRAME_WORK2, 0x14f}};
static const MapLoadEntry frameMap27[] = {{0x150 | MAP_NEXT, MAP_WORK, 0x151}, {0x152, FRAME_WORK2, 0x153}};
static const MapLoadEntry frameMap28[] = {{0x154 | MAP_NEXT, MAP_WORK, 0x155}, {0x156, FRAME_WORK2, 0x157}};
static const MapLoadEntry frameMap29[] = {{0x158 | MAP_NEXT, MAP_WORK, 0x159}, {0x15a, FRAME_WORK2, 0x15b}};
static const MapLoadEntry partMap68[] = {{0x3c2 | MAP_NEXT, MAP_WORK, 0x3c3}, {0x3c4, PART_WORK2, 0x3c5}};
static const MapLoadEntry frameMap31[] = {{0x160 | MAP_NEXT, MAP_WORK, 0x161}, {0x162, FRAME_WORK2, 0x163}};
static const MapLoadEntry frameMap32[] = {{0x164 | MAP_NEXT, MAP_WORK, 0x165}, {0x166, FRAME_WORK2, 0x167}};
static const MapLoadEntry frameMap33[] = {{0x168 | MAP_NEXT, MAP_WORK, 0x169}, {0x16a, FRAME_WORK2, 0x16b}};
static const MapLoadEntry frameMap34[] = {{0x16c | MAP_NEXT, MAP_WORK, 0x16d}, {0x16e, FRAME_WORK2, 0x16f}};
static const MapLoadEntry frameMap35[] = {{0x170 | MAP_NEXT, MAP_WORK, 0x171}, {0x172, FRAME_WORK2, 0x173}};
static const MapLoadEntry frameMap36[] = {{0x174 | MAP_NEXT, MAP_WORK, 0x175}, {0x176, FRAME_WORK2, 0x177}};
static const MapLoadEntry frameMap37[] = {{0x178 | MAP_NEXT, MAP_WORK, 0x179}, {0x17a, FRAME_WORK2, 0x17b}};
static const MapLoadEntry frameMap38[] = {{0x17c | MAP_NEXT, MAP_WORK, 0x17d}, {0x17e, FRAME_WORK2, 0x17f}};
static const MapLoadEntry frameMap39[] = {{0x180 | MAP_NEXT, MAP_WORK, 0x181}, {0x182, FRAME_WORK2, 0x183}};
static const MapLoadEntry frameMap40[] = {{0x184 | MAP_NEXT, MAP_WORK, 0x185}, {0x186, FRAME_WORK2, 0x187}};
static const MapLoadEntry frameMap41[] = {{0x188 | MAP_NEXT, MAP_WORK, 0x189}, {0x18a, FRAME_WORK2, 0x18b}};
static const MapLoadEntry frameMap42[] = {{0x18c | MAP_NEXT, MAP_WORK, 0x18d}, {0x18e, FRAME_WORK2, 0x18f}};
static const MapLoadEntry frameMap43[] = {{0x190 | MAP_NEXT, MAP_WORK, 0x191}, {0x192, FRAME_WORK2, 0x193}};
static const MapLoadEntry frameMap44[] = {{0x194 | MAP_NEXT, MAP_WORK, 0x195}, {0x196, FRAME_WORK2, 0x197}};
static const MapLoadEntry frameMap45[] = {{0x198 | MAP_NEXT, MAP_WORK, 0x199}, {0x19a, FRAME_WORK2, 0x19b}};
static const MapLoadEntry frameMap46[] = {{0x19c | MAP_NEXT, MAP_WORK, 0x19d}, {0x19e, FRAME_WORK2, 0x19f}};
static const MapLoadEntry frameMap47[] = {{0x1a0 | MAP_NEXT, MAP_WORK, 0x1a1}, {0x1a2, FRAME_WORK2, 0x1a3}};
static const MapLoadEntry frameMap49[] = {{0x1a8 | MAP_NEXT, MAP_WORK, 0x1a9}, {0x1aa, FRAME_WORK2, 0x1ab}};
static const MapLoadEntry partMap77[] = {{0x3e6 | MAP_NEXT, MAP_WORK, 0x3e7}, {0x3e8, PART_WORK2, 0x3e9}};
static const MapLoadEntry partMap78[] = {{0x3ea | MAP_NEXT, MAP_WORK, 0x3eb}, {0x3ec, PART_WORK2, 0x3ed}};
static const MapLoadEntry frameMap50[] = {{0x1ac | MAP_NEXT, MAP_WORK, 0x1ad}, {0x1ae, FRAME_WORK2, 0x1af}};
static const MapLoadEntry frameMap73[] = {{0x1b4 | MAP_NEXT, MAP_WORK, 0x1b5}, {0x1b6, FRAME_WORK2, 0x1b7}};
static const MapLoadEntry frameMap74[] = {{0x1b8 | MAP_NEXT, MAP_WORK, 0x1b9}, {0x1ba, FRAME_WORK2, 0x1bb}};
static const MapLoadEntry frameMap75[] = {{0x1bc | MAP_NEXT, MAP_WORK, 0x1bd}, {0x1be, FRAME_WORK2, 0x1bf}};
static const MapLoadEntry frameMap76[] = {{0x1c0 | MAP_NEXT, MAP_WORK, 0x1c1}, {0x1c2, FRAME_WORK2, 0x1c3}};
static const MapLoadEntry frameMap77[] = {{0x1c4 | MAP_NEXT, MAP_WORK, 0x1c5}, {0x1c6, FRAME_WORK2, 0x1c7}};
static const MapLoadEntry frameMap78[] = {{0x1c8 | MAP_NEXT, MAP_WORK, 0x1c9}, {0x1ca, FRAME_WORK2, 0x1cb}};
static const MapLoadEntry frameMap79[] = {{0x1cc | MAP_NEXT, MAP_WORK, 0x1cd}, {0x1ce, FRAME_WORK2, 0x1cf}};
static const MapLoadEntry frameMap80[] = {{0x1d0 | MAP_NEXT, MAP_WORK, 0x1d1}, {0x1d2, FRAME_WORK2, 0x1d3}};
static const MapLoadEntry frameMap81[] = {{0x1d4 | MAP_NEXT, MAP_WORK, 0x1d5}, {0x1d6, FRAME_WORK2, 0x1d7}};
static const MapLoadEntry frameMap82[] = {{0x1d8 | MAP_NEXT, MAP_WORK, 0x1d9}, {0x1da, FRAME_WORK2, 0x1db}};
static const MapLoadEntry frameMap83[] = {{0x1dc | MAP_NEXT, MAP_WORK, 0x1dd}, {0x1de, FRAME_WORK2, 0x1df}};
static const MapLoadEntry frameMap84[] = {{0x1e0 | MAP_NEXT, MAP_WORK, 0x1e1}, {0x1e2, FRAME_WORK2, 0x1e3}};
static const MapLoadEntry frameMap85[] = {{0x1e4 | MAP_NEXT, MAP_WORK, 0x1e5}, {0x1e6, FRAME_WORK2, 0x1e7}};
static const MapLoadEntry frameMap60[] = {{0x228 | MAP_NEXT, MAP_WORK, 0x229}, {0x22a, FRAME_WORK2, 0x22b}};
static const MapLoadEntry frameMap87[] = {{0x1ec | MAP_NEXT, MAP_WORK, 0x1ed}, {0x1ee, FRAME_WORK2, 0x1ef}};
static const MapLoadEntry frameMap88[] = {{0x1f0 | MAP_NEXT, MAP_WORK, 0x1f1}, {0x1f2, FRAME_WORK2, 0x1f3}};
static const MapLoadEntry frameMap89[] = {{0x1f4 | MAP_NEXT, MAP_WORK, 0x1f5}, {0x1f6, FRAME_WORK2, 0x1f7}};
static const MapLoadEntry frameMap90[] = {{0x1f8 | MAP_NEXT, MAP_WORK, 0x1f9}, {0x1fa, FRAME_WORK2, 0x1fb}};
static const MapLoadEntry frameMap91[] = {{0x1fc | MAP_NEXT, MAP_WORK, 0x1fd}, {0x1fe, FRAME_WORK2, 0x1ff}};
static const MapLoadEntry frameMap92[] = {{0x200 | MAP_NEXT, MAP_WORK, 0x201}, {0x202, FRAME_WORK2, 0x203}};
static const MapLoadEntry partMap89[] = {{0x416 | MAP_NEXT, MAP_WORK, 0x417}, {0x418, PART_WORK2, 0x419}};
static const MapLoadEntry frameMap52[] = {{0x208 | MAP_NEXT, MAP_WORK, 0x209}, {0x20a, FRAME_WORK2, 0x20b}};
static const MapLoadEntry frameMap53[] = {{0x20c | MAP_NEXT, MAP_WORK, 0x20d}, {0x20e, FRAME_WORK2, 0x20f}};
static const MapLoadEntry frameMap54[] = {{0x210 | MAP_NEXT, MAP_WORK, 0x211}, {0x212, FRAME_WORK2, 0x213}};
static const MapLoadEntry frameMap55[] = {{0x214 | MAP_NEXT, MAP_WORK, 0x215}, {0x216, FRAME_WORK2, 0x217}};
static const MapLoadEntry frameMap59[] = {{0x224 | MAP_NEXT, MAP_WORK, 0x225}, {0x226, FRAME_WORK2, 0x227}};
static const MapLoadEntry partMap91[] = {{0x41e | MAP_NEXT, MAP_WORK, 0x41f}, {0x420, PART_WORK2, 0x421}};
static const MapLoadEntry partMap156[] = {{0x522 | MAP_NEXT, MAP_WORK, 0x523}, {0x524, PART_WORK2, 0x525}};
static const MapLoadEntry frameMap58[] = {{0x220 | MAP_NEXT, MAP_WORK, 0x221}, {0x222, FRAME_WORK2, 0x223}};
static const MapLoadEntry partMap92[] = {{0x422 | MAP_NEXT, MAP_WORK, 0x423}, {0x424, PART_WORK2, 0x425}};
static const MapLoadEntry frameMap61[] = {{0x22c | MAP_NEXT, MAP_WORK, 0x22d}, {0x22e, FRAME_WORK2, 0x22f}};
static const MapLoadEntry frameMap62[] = {{0x230 | MAP_NEXT, MAP_WORK, 0x231}, {0x232, FRAME_WORK2, 0x233}};
static const MapLoadEntry frameMap63[] = {{0x234 | MAP_NEXT, MAP_WORK, 0x235}, {0x236, FRAME_WORK2, 0x237}};
static const MapLoadEntry frameMap64[] = {{0x238 | MAP_NEXT, MAP_WORK, 0x239}, {0x23a, FRAME_WORK2, 0x23b}};
static const MapLoadEntry frameMap65[] = {{0x23c | MAP_NEXT, MAP_WORK, 0x23d}, {0x23e, FRAME_WORK2, 0x23f}};
static const MapLoadEntry frameMap66[] = {{0x240 | MAP_NEXT, MAP_WORK, 0x241}, {0x242, FRAME_WORK2, 0x243}};
static const MapLoadEntry frameMap67[] = {{0x244 | MAP_NEXT, MAP_WORK, 0x245}, {0x246, FRAME_WORK2, 0x247}};
static const MapLoadEntry frameMap68[] = {{0x248 | MAP_NEXT, MAP_WORK, 0x249}, {0x24a, FRAME_WORK2, 0x24b}};
static const MapLoadEntry frameMap69[] = {{0x24c | MAP_NEXT, MAP_WORK, 0x24d}, {0x24e, FRAME_WORK2, 0x24f}};
static const MapLoadEntry frameMap70[] = {{0x250 | MAP_NEXT, MAP_WORK, 0x251}, {0x252, FRAME_WORK2, 0x253}};
static const MapLoadEntry partMap160[] = {{0x532 | MAP_NEXT, MAP_WORK, 0x533}, {0x534, PART_WORK2, 0x535}};
static const MapLoadEntry partMap99[] = {{0x43e | MAP_NEXT, MAP_WORK, 0x43f}, {0x440, PART_WORK2, 0x441}};
static const MapLoadEntry frameMap119[] = {{0x25a | MAP_NEXT, MAP_WORK, 0x25b}, {0x25c, FRAME_WORK2, 0x25d}};
static const MapLoadEntry frameMap120[] = {{0x25e | MAP_NEXT, MAP_WORK, 0x25f}, {0x260, FRAME_WORK2, 0x261}};
static const MapLoadEntry frameMap121[] = {{0x262 | MAP_NEXT, MAP_WORK, 0x263}, {0x264, FRAME_WORK2, 0x265}};
static const MapLoadEntry frameMap122[] = {{0x266 | MAP_NEXT, MAP_WORK, 0x267}, {0x268, FRAME_WORK2, 0x269}};
static const MapLoadEntry frameMap123[] = {{0x26a | MAP_NEXT, MAP_WORK, 0x26b}, {0x26c, FRAME_WORK2, 0x26d}};
static const MapLoadEntry frameMap124[] = {{0x26e | MAP_NEXT, MAP_WORK, 0x26f}, {0x270, FRAME_WORK2, 0x271}};
static const MapLoadEntry frameMap125[] = {{0x272 | MAP_NEXT, MAP_WORK, 0x273}, {0x274, FRAME_WORK2, 0x275}};
static const MapLoadEntry frameMap126[] = {{0x276 | MAP_NEXT, MAP_WORK, 0x277}, {0x278, FRAME_WORK2, 0x279}};
static const MapLoadEntry frameMap127[] = {{0x27a | MAP_NEXT, MAP_WORK, 0x27b}, {0x27c, FRAME_WORK2, 0x27d}};
static const MapLoadEntry frameMap128[] = {{0x27e | MAP_NEXT, MAP_WORK, 0x27f}, {0x280, FRAME_WORK2, 0x281}};
static const MapLoadEntry frameMap129[] = {{0x282 | MAP_NEXT, MAP_WORK, 0x283}, {0x284, FRAME_WORK2, 0x285}};
static const MapLoadEntry frameMap130[] = {{0x286 | MAP_NEXT, MAP_WORK, 0x287}, {0x288, FRAME_WORK2, 0x289}};
static const MapLoadEntry frameMap131[] = {{0x28a | MAP_NEXT, MAP_WORK, 0x28b}, {0x28c, FRAME_WORK2, 0x28d}};
static const MapLoadEntry frameMap132[] = {{0x28e | MAP_NEXT, MAP_WORK, 0x28f}, {0x290, FRAME_WORK2, 0x291}};
static const MapLoadEntry frameMap133[] = {{0x292 | MAP_NEXT, MAP_WORK, 0x293}, {0x294, FRAME_WORK2, 0x295}};
static const MapLoadEntry frameMap134[] = {{0x296 | MAP_NEXT, MAP_WORK, 0x297}, {0x298, FRAME_WORK2, 0x299}};
static const MapLoadEntry frameMap135[] = {{0x29a | MAP_NEXT, MAP_WORK, 0x29b}, {0x29c, FRAME_WORK2, 0x29d}};
static const MapLoadEntry frameMap136[] = {{0x29e | MAP_NEXT, MAP_WORK, 0x29f}, {0x2a0, FRAME_WORK2, 0x2a1}};
static const MapLoadEntry frameMap137[] = {{0x2a2 | MAP_NEXT, MAP_WORK, 0x2a3}, {0x2a4, FRAME_WORK2, 0x2a5}};
static const MapLoadEntry frameMap138[] = {{0x2a6 | MAP_NEXT, MAP_WORK, 0x2a7}, {0x2a8, FRAME_WORK2, 0x2a9}};
static const MapLoadEntry frameMap139[] = {{0x2aa | MAP_NEXT, MAP_WORK, 0x2ab}, {0x2ac, FRAME_WORK2, 0x2ad}};
static const MapLoadEntry frameMap140[] = {{0x2ae | MAP_NEXT, MAP_WORK, 0x2af}, {0x2b0, FRAME_WORK2, 0x2b1}};
static const MapLoadEntry partMap0[] = {{0x2b2 | MAP_NEXT, MAP_WORK, 0x2b3}, {0x2b4, PART_WORK2, 0x2b5}};
static const MapLoadEntry partMap1[] = {{0x2b6 | MAP_NEXT, MAP_WORK, 0x2b7}, {0x2b8, PART_WORK2, 0x2b9}};
static const MapLoadEntry partMap2[] = {{0x2ba | MAP_NEXT, MAP_WORK, 0x2bb}, {0x2bc, PART_WORK2, 0x2bd}};
static const MapLoadEntry partMap3[] = {{0x2be | MAP_NEXT, MAP_WORK, 0x2bf}, {0x2c0, PART_WORK2, 0x2c1}};
static const MapLoadEntry partMap4[] = {{0x2c2 | MAP_NEXT, MAP_WORK, 0x2c3}, {0x2c4, PART_WORK2, 0x2c5}};
static const MapLoadEntry partMap5[] = {{0x2c6 | MAP_NEXT, MAP_WORK, 0x2c7}, {0x2c8, PART_WORK2, 0x2c9}};
static const MapLoadEntry partMap6[] = {{0x2ca | MAP_NEXT, MAP_WORK, 0x2cb}, {0x2cc, PART_WORK2, 0x2cd}};
static const MapLoadEntry partMap7[] = {{0x2ce | MAP_NEXT, MAP_WORK, 0x2cf}, {0x2d0, PART_WORK2, 0x2d1}};
static const MapLoadEntry partMap8[] = {{0x2d2 | MAP_NEXT, MAP_WORK, 0x2d3}, {0x2d4, PART_WORK2, 0x2d5}};
static const MapLoadEntry partMap9[] = {{0x2d6 | MAP_NEXT, MAP_WORK, 0x2d7}, {0x2d8, PART_WORK2, 0x2d9}};
static const MapLoadEntry partMap10[] = {{0x2da | MAP_NEXT, MAP_WORK, 0x2db}, {0x2dc, PART_WORK2, 0x2dd}};
static const MapLoadEntry partMap11[] = {{0x2de | MAP_NEXT, MAP_WORK, 0x2df}, {0x2e0, PART_WORK2, 0x2e1}};
static const MapLoadEntry partMap12[] = {{0x2e2 | MAP_NEXT, MAP_WORK, 0x2e3}, {0x2e4, PART_WORK2, 0x2e5}};
static const MapLoadEntry partMap13[] = {{0x2e6 | MAP_NEXT, MAP_WORK, 0x2e7}, {0x2e8, PART_WORK2, 0x2e9}};
static const MapLoadEntry partMap14[] = {{0x2ea | MAP_NEXT, MAP_WORK, 0x2eb}, {0x2ec, PART_WORK2, 0x2ed}};
static const MapLoadEntry partMap15[] = {{0x2ee | MAP_NEXT, MAP_WORK, 0x2ef}, {0x2f0, PART_WORK2, 0x2f1}};
static const MapLoadEntry partMap16[] = {{0x2f2 | MAP_NEXT, MAP_WORK, 0x2f3}, {0x2f4, PART_WORK2, 0x2f5}};
static const MapLoadEntry partMap17[] = {{0x2f6 | MAP_NEXT, MAP_WORK, 0x2f7}, {0x2f8, PART_WORK2, 0x2f9}};
static const MapLoadEntry partMap18[] = {{0x2fa | MAP_NEXT, MAP_WORK, 0x2fb}, {0x2fc, PART_WORK2, 0x2fd}};
static const MapLoadEntry partMap19[] = {{0x2fe | MAP_NEXT, MAP_WORK, 0x2ff}, {0x300, PART_WORK2, 0x301}};
static const MapLoadEntry partMap20[] = {{0x302 | MAP_NEXT, MAP_WORK, 0x303}, {0x304, PART_WORK2, 0x305}};
static const MapLoadEntry partMap21[] = {{0x306 | MAP_NEXT, MAP_WORK, 0x307}, {0x308, PART_WORK2, 0x309}};
static const MapLoadEntry partMap22[] = {{0x30a | MAP_NEXT, MAP_WORK, 0x30b}, {0x30c, PART_WORK2, 0x30d}};
static const MapLoadEntry partMap23[] = {{0x30e | MAP_NEXT, MAP_WORK, 0x30f}, {0x310, PART_WORK2, 0x311}};
static const MapLoadEntry partMap24[] = {{0x312 | MAP_NEXT, MAP_WORK, 0x313}, {0x314, PART_WORK2, 0x315}};
static const MapLoadEntry partMap25[] = {{0x316 | MAP_NEXT, MAP_WORK, 0x317}, {0x318, PART_WORK2, 0x319}};
static const MapLoadEntry partMap26[] = {{0x31a | MAP_NEXT, MAP_WORK, 0x31b}, {0x31c, PART_WORK2, 0x31d}};
static const MapLoadEntry partMap27[] = {{0x31e | MAP_NEXT, MAP_WORK, 0x31f}, {0x320, PART_WORK2, 0x321}};
static const MapLoadEntry partMap28[] = {{0x322 | MAP_NEXT, MAP_WORK, 0x323}, {0x324, PART_WORK2, 0x325}};
static const MapLoadEntry partMap29[] = {{0x326 | MAP_NEXT, MAP_WORK, 0x327}, {0x328, PART_WORK2, 0x329}};
static const MapLoadEntry partMap30[] = {{0x32a | MAP_NEXT, MAP_WORK, 0x32b}, {0x32c, PART_WORK2, 0x32d}};
static const MapLoadEntry partMap31[] = {{0x32e | MAP_NEXT, MAP_WORK, 0x32f}, {0x330, PART_WORK2, 0x331}};
static const MapLoadEntry partMap32[] = {{0x332 | MAP_NEXT, MAP_WORK, 0x333}, {0x334, PART_WORK2, 0x335}};
static const MapLoadEntry partMap33[] = {{0x336 | MAP_NEXT, MAP_WORK, 0x337}, {0x338, PART_WORK2, 0x339}};
static const MapLoadEntry partMap34[] = {{0x33a | MAP_NEXT, MAP_WORK, 0x33b}, {0x33c, PART_WORK2, 0x33d}};
static const MapLoadEntry partMap35[] = {{0x33e | MAP_NEXT, MAP_WORK, 0x33f}, {0x340, PART_WORK2, 0x341}};
static const MapLoadEntry partMap36[] = {{0x342 | MAP_NEXT, MAP_WORK, 0x343}, {0x344, PART_WORK2, 0x345}};
static const MapLoadEntry partMap198[] = {{0x5ca | MAP_NEXT, MAP_WORK, 0x5cb}, {0x5cc, PART_WORK2, 0x5cd}};
static const MapLoadEntry partMap38[] = {{0x34a | MAP_NEXT, MAP_WORK, 0x34b}, {0x34c, PART_WORK2, 0x34d}};
static const MapLoadEntry partMap39[] = {{0x34e | MAP_NEXT, MAP_WORK, 0x34f}, {0x350, PART_WORK2, 0x351}};
static const MapLoadEntry partMap40[] = {{0x352 | MAP_NEXT, MAP_WORK, 0x353}, {0x354, PART_WORK2, 0x355}};
static const MapLoadEntry frameMap2[] = {{0x88 | MAP_NEXT, MAP_WORK, 0x89}, {0x8a, FRAME_WORK2, 0x8b}};
static const MapLoadEntry partMap42[] = {{0x35a | MAP_NEXT, MAP_WORK, 0x35b}, {0x35c, PART_WORK2, 0x35d}};
static const MapLoadEntry partMap43[] = {{0x35e | MAP_NEXT, MAP_WORK, 0x35f}, {0x360, PART_WORK2, 0x361}};
static const MapLoadEntry partMap44[] = {{0x362 | MAP_NEXT, MAP_WORK, 0x363}, {0x364, PART_WORK2, 0x365}};
static const MapLoadEntry partMap45[] = {{0x366 | MAP_NEXT, MAP_WORK, 0x367}, {0x368, PART_WORK2, 0x369}};
static const MapLoadEntry partMap46[] = {{0x36a | MAP_NEXT, MAP_WORK, 0x36b}, {0x36c, PART_WORK2, 0x36d}};
static const MapLoadEntry partMap47[] = {{0x36e | MAP_NEXT, MAP_WORK, 0x36f}, {0x370, PART_WORK2, 0x371}};
static const MapLoadEntry partMap48[] = {{0x372 | MAP_NEXT, MAP_WORK, 0x373}, {0x374, PART_WORK2, 0x375}};
static const MapLoadEntry partMap49[] = {{0x376 | MAP_NEXT, MAP_WORK, 0x377}, {0x378, PART_WORK2, 0x379}};
static const MapLoadEntry partMap50[] = {{0x37a | MAP_NEXT, MAP_WORK, 0x37b}, {0x37c, PART_WORK2, 0x37d}};
static const MapLoadEntry partMap51[] = {{0x37e | MAP_NEXT, MAP_WORK, 0x37f}, {0x380, PART_WORK2, 0x381}};
static const MapLoadEntry partMap52[] = {{0x382 | MAP_NEXT, MAP_WORK, 0x383}, {0x384, PART_WORK2, 0x385}};
static const MapLoadEntry partMap53[] = {{0x386 | MAP_NEXT, MAP_WORK, 0x387}, {0x388, PART_WORK2, 0x389}};
static const MapLoadEntry partMap54[] = {{0x38a | MAP_NEXT, MAP_WORK, 0x38b}, {0x38c, PART_WORK2, 0x38d}};
static const MapLoadEntry partMap55[] = {{0x38e | MAP_NEXT, MAP_WORK, 0x38f}, {0x390, PART_WORK2, 0x391}};
static const MapLoadEntry partMap56[] = {{0x392 | MAP_NEXT, MAP_WORK, 0x393}, {0x394, PART_WORK2, 0x395}};
static const MapLoadEntry partMap57[] = {{0x396 | MAP_NEXT, MAP_WORK, 0x397}, {0x398, PART_WORK2, 0x399}};
static const MapLoadEntry partMap58[] = {{0x39a | MAP_NEXT, MAP_WORK, 0x39b}, {0x39c, PART_WORK2, 0x39d}};
static const MapLoadEntry partMap59[] = {{0x39e | MAP_NEXT, MAP_WORK, 0x39f}, {0x3a0, PART_WORK2, 0x3a1}};
static const MapLoadEntry partMap60[] = {{0x3a2 | MAP_NEXT, MAP_WORK, 0x3a3}, {0x3a4, PART_WORK2, 0x3a5}};
static const MapLoadEntry partMap141[] = {{0x4e6 | MAP_NEXT, MAP_WORK, 0x4e7}, {0x4e8, PART_WORK2, 0x4e9}};
static const MapLoadEntry partMap62[] = {{0x3aa | MAP_NEXT, MAP_WORK, 0x3ab}, {0x3ac, PART_WORK2, 0x3ad}};
static const MapLoadEntry partMap63[] = {{0x3ae | MAP_NEXT, MAP_WORK, 0x3af}, {0x3b0, PART_WORK2, 0x3b1}};
static const MapLoadEntry partMap64[] = {{0x3b2 | MAP_NEXT, MAP_WORK, 0x3b3}, {0x3b4, PART_WORK2, 0x3b5}};
static const MapLoadEntry partMap65[] = {{0x3b6 | MAP_NEXT, MAP_WORK, 0x3b7}, {0x3b8, PART_WORK2, 0x3b9}};
static const MapLoadEntry partMap66[] = {{0x3ba | MAP_NEXT, MAP_WORK, 0x3bb}, {0x3bc, PART_WORK2, 0x3bd}};
static const MapLoadEntry partMap67[] = {{0x3be | MAP_NEXT, MAP_WORK, 0x3bf}, {0x3c0, PART_WORK2, 0x3c1}};
static const MapLoadEntry partMap145[] = {{0x4f6 | MAP_NEXT, MAP_WORK, 0x4f7}, {0x4f8, PART_WORK2, 0x4f9}};
static const MapLoadEntry partMap69[] = {{0x3c6 | MAP_NEXT, MAP_WORK, 0x3c7}, {0x3c8, PART_WORK2, 0x3c9}};
static const MapLoadEntry partMap70[] = {{0x3ca | MAP_NEXT, MAP_WORK, 0x3cb}, {0x3cc, PART_WORK2, 0x3cd}};
static const MapLoadEntry partMap71[] = {{0x3ce | MAP_NEXT, MAP_WORK, 0x3cf}, {0x3d0, PART_WORK2, 0x3d1}};
static const MapLoadEntry partMap72[] = {{0x3d2 | MAP_NEXT, MAP_WORK, 0x3d3}, {0x3d4, PART_WORK2, 0x3d5}};
static const MapLoadEntry partMap73[] = {{0x3d6 | MAP_NEXT, MAP_WORK, 0x3d7}, {0x3d8, PART_WORK2, 0x3d9}};
static const MapLoadEntry partMap74[] = {{0x3da | MAP_NEXT, MAP_WORK, 0x3db}, {0x3dc, PART_WORK2, 0x3dd}};
static const MapLoadEntry partMap75[] = {{0x3de | MAP_NEXT, MAP_WORK, 0x3df}, {0x3e0, PART_WORK2, 0x3e1}};
static const MapLoadEntry partMap76[] = {{0x3e2 | MAP_NEXT, MAP_WORK, 0x3e3}, {0x3e4, PART_WORK2, 0x3e5}};

const MapLoadEntry set69_bgResetMap[] = {
    {0xe | MAP_NEXT, (void *)0x06010000, 0xf},
    {0x0 | MAP_NEXT, (void *)0x06003000, 0x1},
    {0xa, NULL, 0},
};

static const MapLoadEntry partMap150[] = {{0x50a | MAP_NEXT, MAP_WORK, 0x50b}, {0x50c, PART_WORK2, 0x50d}};
static const MapLoadEntry partMap79[] = {{0x3ee | MAP_NEXT, MAP_WORK, 0x3ef}, {0x3f0, PART_WORK2, 0x3f1}};
static const MapLoadEntry partMap80[] = {{0x3f2 | MAP_NEXT, MAP_WORK, 0x3f3}, {0x3f4, PART_WORK2, 0x3f5}};
static const MapLoadEntry partMap81[] = {{0x3f6 | MAP_NEXT, MAP_WORK, 0x3f7}, {0x3f8, PART_WORK2, 0x3f9}};
static const MapLoadEntry partMap82[] = {{0x3fa | MAP_NEXT, MAP_WORK, 0x3fb}, {0x3fc, PART_WORK2, 0x3fd}};
static const MapLoadEntry partMap83[] = {{0x3fe | MAP_NEXT, MAP_WORK, 0x3ff}, {0x400, PART_WORK2, 0x401}};
static const MapLoadEntry partMap84[] = {{0x402 | MAP_NEXT, MAP_WORK, 0x403}, {0x404, PART_WORK2, 0x405}};
static const MapLoadEntry frameMap86[] = {{0x1e8 | MAP_NEXT, MAP_WORK, 0x1e9}, {0x1ea, FRAME_WORK2, 0x1eb}};
static const MapLoadEntry partMap86[] = {{0x40a | MAP_NEXT, MAP_WORK, 0x40b}, {0x40c, PART_WORK2, 0x40d}};
static const MapLoadEntry partMap87[] = {{0x40e | MAP_NEXT, MAP_WORK, 0x40f}, {0x410, PART_WORK2, 0x411}};
static const MapLoadEntry partMap88[] = {{0x412 | MAP_NEXT, MAP_WORK, 0x413}, {0x414, PART_WORK2, 0x415}};
static const MapLoadEntry partMap155[] = {{0x51e | MAP_NEXT, MAP_WORK, 0x51f}, {0x520, PART_WORK2, 0x521}};
static const MapLoadEntry partMap90[] = {{0x41a | MAP_NEXT, MAP_WORK, 0x41b}, {0x41c, PART_WORK2, 0x41d}};
static const MapLoadEntry partMap129[] = {{0x4b6 | MAP_NEXT, MAP_WORK, 0x4b7}, {0x4b8, PART_WORK2, 0x4b9}};
static const MapLoadEntry frameMap57[] = {{0x21c | MAP_NEXT, MAP_WORK, 0x21d}, {0x21e, FRAME_WORK2, 0x21f}};
static const MapLoadEntry partMap93[] = {{0x426 | MAP_NEXT, MAP_WORK, 0x427}, {0x428, PART_WORK2, 0x429}};
static const MapLoadEntry partMap94[] = {{0x42a | MAP_NEXT, MAP_WORK, 0x42b}, {0x42c, PART_WORK2, 0x42d}};
static const MapLoadEntry frameMap71[] = {
    {0x254 | MAP_NEXT, MAP_WORK, 0x255},
    {0x256 | MAP_NEXT, FRAME_WORK2, 0x257},
    {0x25, NULL, 0},
};
static const MapLoadEntry partMap96[] = {{0x432 | MAP_NEXT, MAP_WORK, 0x433}, {0x434, PART_WORK2, 0x435}};
static const MapLoadEntry partMap97[] = {{0x436 | MAP_NEXT, MAP_WORK, 0x437}, {0x438, PART_WORK2, 0x439}};
static const MapLoadEntry partMap98[] = {{0x43a | MAP_NEXT, MAP_WORK, 0x43b}, {0x43c, PART_WORK2, 0x43d}};
static const MapLoadEntry partMap191[] = {{0x5ae | MAP_NEXT, MAP_WORK, 0x5af}, {0x5b0, PART_WORK2, 0x5b1}};
static const MapLoadEntry partMap100[] = {{0x442 | MAP_NEXT, MAP_WORK, 0x443}, {0x444, PART_WORK2, 0x445}};
static const MapLoadEntry partMap101[] = {{0x446 | MAP_NEXT, MAP_WORK, 0x447}, {0x448, PART_WORK2, 0x449}};
static const MapLoadEntry partMap102[] = {{0x44a | MAP_NEXT, MAP_WORK, 0x44b}, {0x44c, PART_WORK2, 0x44d}};
static const MapLoadEntry partMap103[] = {{0x44e | MAP_NEXT, MAP_WORK, 0x44f}, {0x450, PART_WORK2, 0x451}};
static const MapLoadEntry partMap104[] = {{0x452 | MAP_NEXT, MAP_WORK, 0x453}, {0x454, PART_WORK2, 0x455}};
static const MapLoadEntry partMap105[] = {{0x456 | MAP_NEXT, MAP_WORK, 0x457}, {0x458, PART_WORK2, 0x459}};
static const MapLoadEntry partMap106[] = {{0x45a | MAP_NEXT, MAP_WORK, 0x45b}, {0x45c, PART_WORK2, 0x45d}};
static const MapLoadEntry partMap107[] = {{0x45e | MAP_NEXT, MAP_WORK, 0x45f}, {0x460, PART_WORK2, 0x461}};
static const MapLoadEntry frameMap72[] = {
    {0x38 | MAP_NEXT, (void *)0x0600c400, 0x39},
    {0x1c | MAP_NEXT, NULL, 0},
    {0x258, MAP_WORK, 0x259},
};
static const MapLoadEntry partMap109[] = {{0x466 | MAP_NEXT, MAP_WORK, 0x467}, {0x468, PART_WORK2, 0x469}};
static const MapLoadEntry partMap110[] = {{0x46a | MAP_NEXT, MAP_WORK, 0x46b}, {0x46c, PART_WORK2, 0x46d}};
static const MapLoadEntry partMap111[] = {{0x46e | MAP_NEXT, MAP_WORK, 0x46f}, {0x470, PART_WORK2, 0x471}};
static const MapLoadEntry partMap112[] = {{0x472 | MAP_NEXT, MAP_WORK, 0x473}, {0x474, PART_WORK2, 0x475}};
static const MapLoadEntry partMap113[] = {{0x476 | MAP_NEXT, MAP_WORK, 0x477}, {0x478, PART_WORK2, 0x479}};
static const MapLoadEntry partMap114[] = {{0x47a | MAP_NEXT, MAP_WORK, 0x47b}, {0x47c, PART_WORK2, 0x47d}};
static const MapLoadEntry partMap115[] = {{0x47e | MAP_NEXT, MAP_WORK, 0x47f}, {0x480, PART_WORK2, 0x481}};
static const MapLoadEntry partMap116[] = {{0x482 | MAP_NEXT, MAP_WORK, 0x483}, {0x484, PART_WORK2, 0x485}};
static const MapLoadEntry partMap117[] = {{0x486 | MAP_NEXT, MAP_WORK, 0x487}, {0x488, PART_WORK2, 0x489}};
static const MapLoadEntry partMap118[] = {{0x48a | MAP_NEXT, MAP_WORK, 0x48b}, {0x48c, PART_WORK2, 0x48d}};
static const MapLoadEntry partMap119[] = {{0x48e | MAP_NEXT, MAP_WORK, 0x48f}, {0x490, PART_WORK2, 0x491}};
static const MapLoadEntry partMap120[] = {{0x492 | MAP_NEXT, MAP_WORK, 0x493}, {0x494, PART_WORK2, 0x495}};
static const MapLoadEntry partMap121[] = {{0x496 | MAP_NEXT, MAP_WORK, 0x497}, {0x498, PART_WORK2, 0x499}};
static const MapLoadEntry partMap122[] = {{0x49a | MAP_NEXT, MAP_WORK, 0x49b}, {0x49c, PART_WORK2, 0x49d}};
static const MapLoadEntry partMap123[] = {{0x49e | MAP_NEXT, MAP_WORK, 0x49f}, {0x4a0, PART_WORK2, 0x4a1}};
static const MapLoadEntry partMap124[] = {{0x4a2 | MAP_NEXT, MAP_WORK, 0x4a3}, {0x4a4, PART_WORK2, 0x4a5}};
static const MapLoadEntry partMap125[] = {{0x4a6 | MAP_NEXT, MAP_WORK, 0x4a7}, {0x4a8, PART_WORK2, 0x4a9}};
static const MapLoadEntry partMap126[] = {{0x4aa | MAP_NEXT, MAP_WORK, 0x4ab}, {0x4ac, PART_WORK2, 0x4ad}};
static const MapLoadEntry partMap127[] = {{0x4ae | MAP_NEXT, MAP_WORK, 0x4af}, {0x4b0, PART_WORK2, 0x4b1}};
static const MapLoadEntry partMap41[] = {{0x356 | MAP_NEXT, MAP_WORK, 0x357}, {0x358, PART_WORK2, 0x359}};
static const MapLoadEntry frameMap93[] = {
    {0x46 | MAP_NEXT, (void *)0x0600c400, 0x47},
    {0x1f | MAP_NEXT, NULL, 0},
    {0x204 | MAP_NEXT, MAP_WORK, 0x205},
    {0x206, FRAME_WORK2, 0x207},
};
static const MapLoadEntry partMap130[] = {{0x4ba | MAP_NEXT, MAP_WORK, 0x4bb}, {0x4bc, PART_WORK2, 0x4bd}};
static const MapLoadEntry partMap131[] = {{0x4be | MAP_NEXT, MAP_WORK, 0x4bf}, {0x4c0, PART_WORK2, 0x4c1}};
static const MapLoadEntry partMap132[] = {{0x4c2 | MAP_NEXT, MAP_WORK, 0x4c3}, {0x4c4, PART_WORK2, 0x4c5}};
static const MapLoadEntry partMap133[] = {{0x4c6 | MAP_NEXT, MAP_WORK, 0x4c7}, {0x4c8, PART_WORK2, 0x4c9}};
static const MapLoadEntry partMap134[] = {{0x4ca | MAP_NEXT, MAP_WORK, 0x4cb}, {0x4cc, PART_WORK2, 0x4cd}};
static const MapLoadEntry partMap135[] = {{0x4ce | MAP_NEXT, MAP_WORK, 0x4cf}, {0x4d0, PART_WORK2, 0x4d1}};
static const MapLoadEntry partMap136[] = {{0x4d2 | MAP_NEXT, MAP_WORK, 0x4d3}, {0x4d4, PART_WORK2, 0x4d5}};
static const MapLoadEntry partMap137[] = {{0x4d6 | MAP_NEXT, MAP_WORK, 0x4d7}, {0x4d8, PART_WORK2, 0x4d9}};
static const MapLoadEntry partMap138[] = {{0x4da | MAP_NEXT, MAP_WORK, 0x4db}, {0x4dc, PART_WORK2, 0x4dd}};
static const MapLoadEntry partMap139[] = {{0x4de | MAP_NEXT, MAP_WORK, 0x4df}, {0x4e0, PART_WORK2, 0x4e1}};
static const MapLoadEntry partMap140[] = {{0x4e2 | MAP_NEXT, MAP_WORK, 0x4e3}, {0x4e4, PART_WORK2, 0x4e5}};
static const MapLoadEntry partMap181[] = {{0x586 | MAP_NEXT, MAP_WORK, 0x587}, {0x588, PART_WORK2, 0x589}};
static const MapLoadEntry partMap142[] = {{0x4ea | MAP_NEXT, MAP_WORK, 0x4eb}, {0x4ec, PART_WORK2, 0x4ed}};
static const MapLoadEntry partMap143[] = {{0x4ee | MAP_NEXT, MAP_WORK, 0x4ef}, {0x4f0, PART_WORK2, 0x4f1}};
static const MapLoadEntry partMap144[] = {{0x4f2 | MAP_NEXT, MAP_WORK, 0x4f3}, {0x4f4, PART_WORK2, 0x4f5}};
static const MapLoadEntry partMap183[] = {{0x58e | MAP_NEXT, MAP_WORK, 0x58f}, {0x590, PART_WORK2, 0x591}};
static const MapLoadEntry partMap146[] = {{0x4fa | MAP_NEXT, MAP_WORK, 0x4fb}, {0x4fc, PART_WORK2, 0x4fd}};
static const MapLoadEntry partMap147[] = {{0x4fe | MAP_NEXT, MAP_WORK, 0x4ff}, {0x500, PART_WORK2, 0x501}};
static const MapLoadEntry partMap148[] = {{0x502 | MAP_NEXT, MAP_WORK, 0x503}, {0x504, PART_WORK2, 0x505}};
static const MapLoadEntry frameMap17[] = {
    {0x128 | MAP_NEXT, MAP_WORK, 0x129},
    {0x12a | MAP_NEXT, FRAME_WORK2, 0x12b},
    {0xb, NULL, 0},
};
static const MapLoadEntry frameMap30[] = {
    {0x15c | MAP_NEXT, MAP_WORK, 0x15d},
    {0x15e | MAP_NEXT, FRAME_WORK2, 0x15f},
    {0x26, NULL, 0},
};
static const MapLoadEntry partMap151[] = {{0x50e | MAP_NEXT, MAP_WORK, 0x50f}, {0x510, PART_WORK2, 0x511}};
static const MapLoadEntry partMap152[] = {{0x512 | MAP_NEXT, MAP_WORK, 0x513}, {0x514, PART_WORK2, 0x515}};
static const MapLoadEntry partMap85[] = {{0x406 | MAP_NEXT, MAP_WORK, 0x407}, {0x408, PART_WORK2, 0x409}};
static const MapLoadEntry partMap154[] = {{0x51a | MAP_NEXT, MAP_WORK, 0x51b}, {0x51c, PART_WORK2, 0x51d}};
static const MapLoadEntry partMap188[] = {{0x5a2 | MAP_NEXT, MAP_WORK, 0x5a3}, {0x5a4, PART_WORK2, 0x5a5}};
static const MapLoadEntry frameMap56[] = {{0x218 | MAP_NEXT, MAP_WORK, 0x219}, {0x21a, FRAME_WORK2, 0x21b}};
static const MapLoadEntry frameMap48[] = {{0x1a4 | MAP_NEXT, MAP_WORK, 0x1a5}, {0x1a6, FRAME_WORK2, 0x1a7}};
static const MapLoadEntry partMap95[] = {{0x42e | MAP_NEXT, MAP_WORK, 0x42f}, {0x430, PART_WORK2, 0x431}};
static const MapLoadEntry partMap159[] = {{0x52e | MAP_NEXT, MAP_WORK, 0x52f}, {0x530, PART_WORK2, 0x531}};
static const MapLoadEntry partMap206[] = {{0x5ea | MAP_NEXT, MAP_WORK, 0x5eb}, {0x5ec, PART_WORK2, 0x5ed}};
static const MapLoadEntry partMap161[] = {{0x536 | MAP_NEXT, MAP_WORK, 0x537}, {0x538, PART_WORK2, 0x539}};
static const MapLoadEntry partMap162[] = {{0x53a | MAP_NEXT, MAP_WORK, 0x53b}, {0x53c, PART_WORK2, 0x53d}};
static const MapLoadEntry partMap163[] = {{0x53e | MAP_NEXT, MAP_WORK, 0x53f}, {0x540, PART_WORK2, 0x541}};
static const MapLoadEntry partMap164[] = {{0x542 | MAP_NEXT, MAP_WORK, 0x543}, {0x544, PART_WORK2, 0x545}};
static const MapLoadEntry partMap108[] = {{0x462 | MAP_NEXT, MAP_WORK, 0x463}, {0x464, PART_WORK2, 0x465}};
static const MapLoadEntry partMap166[] = {{0x54a | MAP_NEXT, MAP_WORK, 0x54b}, {0x54c, PART_WORK2, 0x54d}};
static const MapLoadEntry partMap167[] = {{0x54e | MAP_NEXT, MAP_WORK, 0x54f}, {0x550, PART_WORK2, 0x551}};
static const MapLoadEntry partMap168[] = {{0x552 | MAP_NEXT, MAP_WORK, 0x553}, {0x554, PART_WORK2, 0x555}};
static const MapLoadEntry partMap169[] = {{0x556 | MAP_NEXT, MAP_WORK, 0x557}, {0x558, PART_WORK2, 0x559}};
static const MapLoadEntry partMap170[] = {{0x55a | MAP_NEXT, MAP_WORK, 0x55b}, {0x55c, PART_WORK2, 0x55d}};
static const MapLoadEntry frameMap51[] = {
    {0x26 | MAP_NEXT, (void *)0x0600c400, 0x27},
    {0x1e | MAP_NEXT, NULL, 0},
    {0x1b0 | MAP_NEXT, MAP_WORK, 0x1b1},
    {0x1b2, FRAME_WORK2, 0x1b3},
};
static const MapLoadEntry partMap172[] = {{0x562 | MAP_NEXT, MAP_WORK, 0x563}, {0x564, PART_WORK2, 0x565}};
static const MapLoadEntry partMap173[] = {{0x566 | MAP_NEXT, MAP_WORK, 0x567}, {0x568, PART_WORK2, 0x569}};
static const MapLoadEntry partMap174[] = {{0x56a | MAP_NEXT, MAP_WORK, 0x56b}, {0x56c, PART_WORK2, 0x56d}};
static const MapLoadEntry partMap175[] = {{0x56e | MAP_NEXT, MAP_WORK, 0x56f}, {0x570, PART_WORK2, 0x571}};
static const MapLoadEntry frameMap0[] = {{0x80 | MAP_NEXT, MAP_WORK, 0x81}, {0x82, FRAME_WORK2, 0x83}};
static const MapLoadEntry partMap177[] = {{0x576 | MAP_NEXT, MAP_WORK, 0x577}, {0x578, PART_WORK2, 0x579}};
static const MapLoadEntry partMap178[] = {{0x57a | MAP_NEXT, MAP_WORK, 0x57b}, {0x57c, PART_WORK2, 0x57d}};
static const MapLoadEntry partMap179[] = {{0x57e | MAP_NEXT, MAP_WORK, 0x57f}, {0x580, PART_WORK2, 0x581}};
static const MapLoadEntry partMap180[] = {{0x582 | MAP_NEXT, MAP_WORK, 0x583}, {0x584, PART_WORK2, 0x585}};
static const MapLoadEntry partMap201[] = {{0x5d6 | MAP_NEXT, MAP_WORK, 0x5d7}, {0x5d8, PART_WORK2, 0x5d9}};
static const MapLoadEntry partMap182[] = {{0x58a | MAP_NEXT, MAP_WORK, 0x58b}, {0x58c, PART_WORK2, 0x58d}};
static const MapLoadEntry partMap202[] = {{0x5da | MAP_NEXT, MAP_WORK, 0x5db}, {0x5dc, PART_WORK2, 0x5dd}};
static const MapLoadEntry partMap184[] = {{0x592 | MAP_NEXT, MAP_WORK, 0x593}, {0x594, PART_WORK2, 0x595}};
static const MapLoadEntry partMap149[] = {{0x506 | MAP_NEXT, MAP_WORK, 0x507}, {0x508, PART_WORK2, 0x509}};
static const MapLoadEntry partMap186[] = {{0x59a | MAP_NEXT, MAP_WORK, 0x59b}, {0x59c, PART_WORK2, 0x59d}};
static const MapLoadEntry partMap153[] = {{0x516 | MAP_NEXT, MAP_WORK, 0x517}, {0x518, PART_WORK2, 0x519}};
static const MapLoadEntry partMap205[] = {{0x5e6 | MAP_NEXT, MAP_WORK, 0x5e7}, {0x5e8, PART_WORK2, 0x5e9}};
static const MapLoadEntry partMap157[] = {{0x526 | MAP_NEXT, MAP_WORK, 0x527}, {0x528, PART_WORK2, 0x529}};
static const MapLoadEntry partMap158[] = {{0x52a | MAP_NEXT, MAP_WORK, 0x52b}, {0x52c, PART_WORK2, 0x52d}};
static const MapLoadEntry partMap214[] = {{0x60a | MAP_NEXT, MAP_WORK, 0x60b}, {0x60c, PART_WORK2, 0x60d}};
static const MapLoadEntry partMap192[] = {{0x5b2 | MAP_NEXT, MAP_WORK, 0x5b3}, {0x5b4, PART_WORK2, 0x5b5}};
static const MapLoadEntry partMap165[] = {{0x546 | MAP_NEXT, MAP_WORK, 0x547}, {0x548, PART_WORK2, 0x549}};
static const MapLoadEntry partMap194[] = {{0x5ba | MAP_NEXT, MAP_WORK, 0x5bb}, {0x5bc, PART_WORK2, 0x5bd}};
static const MapLoadEntry partMap195[] = {{0x5be | MAP_NEXT, MAP_WORK, 0x5bf}, {0x5c0, PART_WORK2, 0x5c1}};
static const MapLoadEntry partMap171[] = {{0x55e | MAP_NEXT, MAP_WORK, 0x55f}, {0x560, PART_WORK2, 0x561}};
static const MapLoadEntry partMap197[] = {{0x5c6 | MAP_NEXT, MAP_WORK, 0x5c7}, {0x5c8, PART_WORK2, 0x5c9}};
static const MapLoadEntry partMap37[] = {{0x346 | MAP_NEXT, MAP_WORK, 0x347}, {0x348, PART_WORK2, 0x349}};
static const MapLoadEntry partMap199[] = {{0x5ce | MAP_NEXT, MAP_WORK, 0x5cf}, {0x5d0, PART_WORK2, 0x5d1}};
static const MapLoadEntry partMap200[] = {{0x5d2 | MAP_NEXT, MAP_WORK, 0x5d3}, {0x5d4, PART_WORK2, 0x5d5}};
static const MapLoadEntry partMap211[] = {{0x5fe | MAP_NEXT, MAP_WORK, 0x5ff}, {0x600, PART_WORK2, 0x601}};
static const MapLoadEntry partMap212[] = {{0x602 | MAP_NEXT, MAP_WORK, 0x603}, {0x604, PART_WORK2, 0x605}};
static const MapLoadEntry partMap185[] = {{0x596 | MAP_NEXT, MAP_WORK, 0x597}, {0x598, PART_WORK2, 0x599}};
static const MapLoadEntry partMap204[] = {{0x5e2 | MAP_NEXT, MAP_WORK, 0x5e3}, {0x5e4, PART_WORK2, 0x5e5}};
static const MapLoadEntry partMap189[] = {{0x5a6 | MAP_NEXT, MAP_WORK, 0x5a7}, {0x5a8, PART_WORK2, 0x5a9}};
static const MapLoadEntry partMap190[] = {{0x5aa | MAP_NEXT, MAP_WORK, 0x5ab}, {0x5ac, PART_WORK2, 0x5ad}};
static const MapLoadEntry partMap193[] = {{0x5b6 | MAP_NEXT, MAP_WORK, 0x5b7}, {0x5b8, PART_WORK2, 0x5b9}};
static const MapLoadEntry partMap208[] = {{0x5f2 | MAP_NEXT, MAP_WORK, 0x5f3}, {0x5f4, PART_WORK2, 0x5f5}};
static const MapLoadEntry partMap196[] = {{0x5c2 | MAP_NEXT, MAP_WORK, 0x5c3}, {0x5c4, PART_WORK2, 0x5c5}};
static const MapLoadEntry partMap210[] = {{0x5fa | MAP_NEXT, MAP_WORK, 0x5fb}, {0x5fc, PART_WORK2, 0x5fd}};
static const MapLoadEntry partMap128[] = {{0x4b2 | MAP_NEXT, MAP_WORK, 0x4b3}, {0x4b4, PART_WORK2, 0x4b5}};
static const MapLoadEntry partMap203[] = {{0x5de | MAP_NEXT, MAP_WORK, 0x5df}, {0x5e0, PART_WORK2, 0x5e1}};
static const MapLoadEntry partMap187[] = {{0x59e | MAP_NEXT, MAP_WORK, 0x59f}, {0x5a0, PART_WORK2, 0x5a1}};
static const MapLoadEntry partMap207[] = {{0x5ee | MAP_NEXT, MAP_WORK, 0x5ef}, {0x5f0, PART_WORK2, 0x5f1}};
static const MapLoadEntry partMap209[] = {{0x5f6 | MAP_NEXT, MAP_WORK, 0x5f7}, {0x5f8, PART_WORK2, 0x5f9}};
static const MapLoadEntry partMap216[] = {{0x612 | MAP_NEXT, MAP_WORK, 0x613}, {0x614, PART_WORK2, 0x615}};
static const MapLoadEntry partMap213[] = {{0x606 | MAP_NEXT, MAP_WORK, 0x607}, {0x608, PART_WORK2, 0x609}};
static const MapLoadEntry partMap215[] = {{0x60e | MAP_NEXT, MAP_WORK, 0x60f}, {0x610, PART_WORK2, 0x611}};

const MapLoadEntry *const partMapTable[] = {
    partMap0, partMap1, partMap2, partMap3, partMap4,
    partMap5, partMap6, partMap7, partMap8, partMap9,
    partMap10, partMap11, partMap12, partMap13, partMap14,
    partMap15, partMap16, partMap17, partMap18, partMap19,
    partMap20, partMap21, partMap22, partMap23, partMap24,
    partMap25, partMap26, partMap27, partMap28, partMap29,
    partMap30, partMap31, partMap32, partMap33, partMap34,
    partMap35, partMap36, partMap37, partMap38, partMap39,
    partMap40, partMap41, partMap42, partMap43, partMap44,
    partMap45, partMap46, partMap47, partMap48, partMap49,
    partMap50, partMap51, partMap52, partMap53, partMap54,
    partMap55, partMap56, partMap57, partMap58, partMap59,
    partMap60, partMap61, partMap62, partMap63, partMap64,
    partMap65, partMap66, partMap67, partMap68, partMap69,
    partMap70, partMap71, partMap72, partMap73, partMap74,
    partMap75, partMap76, partMap77, partMap78, partMap79,
    partMap80, partMap81, partMap82, partMap83, partMap84,
    partMap85, partMap86, partMap87, partMap88, partMap89,
    partMap90, partMap91, partMap92, partMap93, partMap94,
    partMap95, partMap96, partMap97, partMap98, partMap99,
    partMap100, partMap101, partMap102, partMap103, partMap104,
    partMap105, partMap106, partMap107, partMap108, partMap109,
    partMap110, partMap111, partMap112, partMap113, partMap114,
    partMap115, partMap116, partMap117, partMap118, partMap119,
    partMap120, partMap121, partMap122, partMap123, partMap124,
    partMap125, partMap126, partMap127, partMap128, partMap129,
    partMap130, partMap131, partMap132, partMap133, partMap134,
    partMap135, partMap136, partMap137, partMap138, partMap139,
    partMap140, partMap141, partMap142, partMap143, partMap144,
    partMap145, partMap146, partMap147, partMap148, partMap149,
    partMap150, partMap151, partMap152, partMap153, partMap154,
    partMap155, partMap156, partMap157, partMap158, partMap159,
    partMap160, partMap161, partMap162, partMap163, partMap164,
    partMap165, partMap166, partMap167, partMap168, partMap169,
    partMap170, partMap171, partMap172, partMap173, partMap174,
    partMap175, partMap176, partMap177, partMap178, partMap179,
    partMap180, partMap181, partMap182, partMap183, partMap184,
    partMap185, partMap186, partMap187, partMap188, partMap189,
    partMap190, partMap191, partMap192, partMap193, partMap194,
    partMap195, partMap196, partMap197, partMap198, partMap199,
    partMap200, partMap201, partMap202, partMap203, partMap204,
    partMap205, partMap206, partMap207, partMap208, partMap209,
    partMap210, partMap211, partMap212, partMap213, partMap214,
    partMap215, partMap216,
};

const MapLoadEntry *const frameMapTable[] = {
    frameMap0, frameMap1, frameMap2, frameMap3, frameMap4,
    frameMap5, frameMap6, frameMap7, frameMap8, frameMap9,
    frameMap10, frameMap11, frameMap12, frameMap13, frameMap14,
    frameMap15, frameMap16, frameMap17, frameMap18, frameMap19,
    frameMap20, frameMap21, frameMap22, frameMap23, frameMap24,
    frameMap25, frameMap26, frameMap27, frameMap28, frameMap29,
    frameMap30, frameMap31, frameMap32, frameMap33, frameMap34,
    frameMap35, frameMap36, frameMap37, frameMap38, frameMap39,
    frameMap40, frameMap41, frameMap42, frameMap43, frameMap44,
    frameMap45, frameMap46, frameMap47, frameMap48, frameMap49,
    frameMap50, frameMap51, frameMap52, frameMap53, frameMap54,
    frameMap55, frameMap56, frameMap57, frameMap58, frameMap59,
    frameMap60, frameMap61, frameMap62, frameMap63, frameMap64,
    frameMap65, frameMap66, frameMap67, frameMap68, frameMap69,
    frameMap70, frameMap71, frameMap72, frameMap73, frameMap74,
    frameMap75, frameMap76, frameMap77, frameMap78, frameMap79,
    frameMap80, frameMap81, frameMap82, frameMap83, frameMap84,
    frameMap85, frameMap86, frameMap87, frameMap88, frameMap89,
    frameMap90, frameMap91, frameMap92, frameMap93, frameMap94,
    frameMap95, frameMap96, frameMap97, frameMap98, frameMap99,
    frameMap100, frameMap101, frameMap102, frameMap103, frameMap104,
    frameMap105, frameMap106, frameMap107, frameMap108, frameMap109,
    frameMap110, frameMap111, frameMap112, frameMap113, frameMap114,
    frameMap115, frameMap116, frameMap117, frameMap118, frameMap119,
    frameMap120, frameMap121, frameMap122, frameMap123, frameMap124,
    frameMap125, frameMap126, frameMap127, frameMap128, frameMap129,
    frameMap130, frameMap131, frameMap132, frameMap133, frameMap134,
    frameMap135, frameMap136, frameMap137, frameMap138, frameMap139,
    frameMap140,
};
