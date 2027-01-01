#include "game/bganm_data.h"

// Background animation scripts of the rooms (run by BgAnm, game/frontcheck.cpp): the transfer records of every frame,
// the scripts and the table of scripts by id.
//
// A record is two words: the destination word and the resource id of the graphics. The destination word holds the
// offset in bits 0 to 15, the number of tiles or palettes minus 1 in bits 16 to 23, bit 28 set for a palette (clear
// for tiles) and bit 31 set when another record follows.
//
// A script entry is the records and the frame time; bit 31 of the time picks a random time from table (time & 0xff) of
// bgAnmRandomTimes. The last entry has no records and holds the number of entries to go back.

// Transfer records, named after the first script that uses them
static const u32 bgAnmRecords26_0[] = {0x000f0000, 0x270};
static const u32 bgAnmRecords27_5[] = {0x00003a60, 0x279};
static const u32 bgAnmRecords0_1[] = {0x000b6c00, 0x1f9};
static const u32 bgAnmRecords14_10[] = {0x00075a00, 0x246};
static const u32 bgAnmRecords25_3[] = {0x000f0200, 0x26f};
static const u32 bgAnmRecords3_3[] = {0x000d5a00, 0x213};
static const u32 bgAnmRecords29_2[] = {0x000c7c00, 0x264};
static const u32 bgAnmRecords31_0[] = {0x00039c00, 0x27c};
static const u32 bgAnmRecords0_3[] = {0x000b6c00, 0x1fb};
static const u32 bgAnmRecords2_1[] = {0x000f5600, 0x201};
static const u32 bgAnmRecords2_2[] = {0x000f5600, 0x202};
static const u32 bgAnmRecords2_3[] = {0x000f5600, 0x203};
static const u32 bgAnmRecords3_0[] = {0x000d5a00, 0x210};
static const u32 bgAnmRecords3_1[] = {0x000d5a00, 0x211};
static const u32 bgAnmRecords3_2[] = {0x000d5a00, 0x212};
static const u32 bgAnmRecords5_2[] = {0x00075800, 0x206};
static const u32 bgAnmRecords5_3[] = {0x00075800, 0x207};
static const u32 bgAnmRecords1_3[] = {0x00075400, 0x1ff};
static const u32 bgAnmRecords27_0[] = {0x00003a60, 0x274};
static const u32 bgAnmRecords27_1[] = {0x00003a60, 0x275};
static const u32 bgAnmRecords4_0[] = {0x800159c0, 0x20c, 0x00075f00, 0x214};
static const u32 bgAnmRecords4_1[] = {0x800159c0, 0x20d, 0x00075f00, 0x215};
static const u32 bgAnmRecords0_0[] = {0x000b6c00, 0x1f8};
static const u32 bgAnmRecords4_3[] = {0x800159c0, 0x20f, 0x00075f00, 0x217};
static const u32 bgAnmRecords5_0[] = {0x00075800, 0x204};
static const u32 bgAnmRecords5_1[] = {0x00075800, 0x205};
static const u32 bgAnmRecords29_1[] = {0x000c7c00, 0x263};
static const u32 bgAnmRecords15_2[] = {0x000b5800, 0x252};
static const u32 bgAnmRecords14_18[] = {0x00075b00, 0x24e};
static const u32 bgAnmRecords14_19[] = {0x00075b00, 0x24f};
static const u32 bgAnmRecords18_0[] = {0x00075500, 0x208};
static const u32 bgAnmRecords18_1[] = {0x00075500, 0x209};
static const u32 bgAnmRecords18_2[] = {0x00075500, 0x20a};
static const u32 bgAnmRecords18_3[] = {0x00075500, 0x20b};
static const u32 bgAnmRecords25_2[] = {0x000f0200, 0x26e};
static const u32 bgAnmRecords6_0[] = {0x100300c0, 0x69};
static const u32 bgAnmRecords6_1[] = {0x100300c0, 0x6a};
static const u32 bgAnmRecords6_2[] = {0x100300c0, 0x6b};
static const u32 bgAnmRecords6_3[] = {0x100300c0, 0x6c};
static const u32 bgAnmRecords32_2[] = {0x900300c0, 0x90, 0x10000140, 0x6f};
static const u32 bgAnmRecords7_0[] = {0x000b7c00, 0x218};
static const u32 bgAnmRecords7_1[] = {0x000b7c00, 0x219};
static const u32 bgAnmRecords7_2[] = {0x000b7c00, 0x21a};
static const u32 bgAnmRecords7_3[] = {0x000b7c00, 0x21b};
static const u32 bgAnmRecords31_1[] = {0x00039c00, 0x27d};
static const u32 bgAnmRecords8_0[] = {0x000f0000, 0x224};
static const u32 bgAnmRecords8_1[] = {0x000f0000, 0x225};
static const u32 bgAnmRecords8_2[] = {0x000f0000, 0x226};
static const u32 bgAnmRecords8_3[] = {0x000f0000, 0x227};
static const u32 bgAnmRecords17_2[] = {0x000962c0, 0x25a};
static const u32 bgAnmRecords9_0[] = {0x000f0200, 0x220};
static const u32 bgAnmRecords9_1[] = {0x000f0200, 0x221};
static const u32 bgAnmRecords9_2[] = {0x000f0200, 0x222};
static const u32 bgAnmRecords9_3[] = {0x000f0200, 0x223};
static const u32 bgAnmRecords26_2[] = {0x000f0000, 0x272};
static const u32 bgAnmRecords10_0[] = {0x000f7e00, 0x228};
static const u32 bgAnmRecords10_1[] = {0x000f7e00, 0x229};
static const u32 bgAnmRecords10_2[] = {0x000f7e00, 0x22a};
static const u32 bgAnmRecords10_3[] = {0x000f7e00, 0x22b};
static const u32 bgAnmRecords26_3[] = {0x000f0000, 0x273};
static const u32 bgAnmRecords11_0[] = {0x000f8000, 0x22c};
static const u32 bgAnmRecords11_1[] = {0x000f8000, 0x22d};
static const u32 bgAnmRecords11_2[] = {0x000f8000, 0x22e};
static const u32 bgAnmRecords11_3[] = {0x000f8000, 0x22f};
static const u32 bgAnmRecords32_3[] = {0x900300c0, 0x91, 0x10000140, 0x70};
static const u32 bgAnmRecords12_0[] = {0x000f8200, 0x230};
static const u32 bgAnmRecords12_1[] = {0x000f8200, 0x231};
static const u32 bgAnmRecords12_2[] = {0x000f8200, 0x232};
static const u32 bgAnmRecords12_3[] = {0x000f8200, 0x233};
static const u32 bgAnmRecords32_0[] = {0x900300c0, 0x8e, 0x10000140, 0x6d};
static const u32 bgAnmRecords21_0[] = {0x00030720, 0x234};
static const u32 bgAnmRecords21_1[] = {0x00030720, 0x235};
static const u32 bgAnmRecords21_2[] = {0x00030720, 0x236};
static const u32 bgAnmRecords21_3[] = {0x00030720, 0x237};
static const u32 bgAnmRecords27_2[] = {0x00003a60, 0x276};
static const u32 bgAnmRecords13_0[] = {0x000b5400, 0x238};
static const u32 bgAnmRecords13_1[] = {0x000b5400, 0x239};
static const u32 bgAnmRecords13_2[] = {0x000b5400, 0x23a};
static const u32 bgAnmRecords13_3[] = {0x000b5400, 0x23b};
static const u32 bgAnmRecords22_2[] = {0x000c7c00, 0x25e};
static const u32 bgAnmRecords14_0[] = {0x00075600, 0x23c};
static const u32 bgAnmRecords14_1[] = {0x00075600, 0x23d};
static const u32 bgAnmRecords14_2[] = {0x00075600, 0x23e};
static const u32 bgAnmRecords14_3[] = {0x00075600, 0x23f};
static const u32 bgAnmRecords14_4[] = {0x00075600, 0x240};
static const u32 bgAnmRecords14_5[] = {0x00075700, 0x241};
static const u32 bgAnmRecords14_6[] = {0x00075700, 0x242};
static const u32 bgAnmRecords14_7[] = {0x00075700, 0x243};
static const u32 bgAnmRecords14_8[] = {0x00075700, 0x244};
static const u32 bgAnmRecords14_9[] = {0x00075700, 0x245};
static const u32 bgAnmRecords30_0[] = {0x000c0000, 0x265};
static const u32 bgAnmRecords14_11[] = {0x00075a00, 0x247};
static const u32 bgAnmRecords14_12[] = {0x00075a00, 0x248};
static const u32 bgAnmRecords32_1[] = {0x900300c0, 0x8f, 0x10000140, 0x6e};
static const u32 bgAnmRecords14_14[] = {0x00075a00, 0x24a};
static const u32 bgAnmRecords24_2[] = {0x000b7c00, 0x26a};
static const u32 bgAnmRecords14_16[] = {0x00075b00, 0x24c};
static const u32 bgAnmRecords14_17[] = {0x00075b00, 0x24d};
static const u32 bgAnmRecords24_3[] = {0x000b7c00, 0x26b};
static const u32 bgAnmRecords4_2[] = {0x800159c0, 0x20e, 0x00075f00, 0x216};
static const u32 bgAnmRecords30_1[] = {0x000c0000, 0x266};
static const u32 bgAnmRecords15_0[] = {0x000b5800, 0x250};
static const u32 bgAnmRecords15_1[] = {0x000b5800, 0x251};
static const u32 bgAnmRecords25_1[] = {0x000f0200, 0x26d};
static const u32 bgAnmRecords15_3[] = {0x000b5800, 0x253};
static const u32 bgAnmRecords1_0[] = {0x00075400, 0x1fc};
static const u32 bgAnmRecords16_0[] = {0x00095ec0, 0x254};
static const u32 bgAnmRecords16_1[] = {0x00095ec0, 0x255};
static const u32 bgAnmRecords16_2[] = {0x00095ec0, 0x256};
static const u32 bgAnmRecords16_3[] = {0x00095ec0, 0x257};
static const u32 bgAnmRecords30_2[] = {0x000c0000, 0x267};
static const u32 bgAnmRecords17_0[] = {0x000962c0, 0x258};
static const u32 bgAnmRecords17_1[] = {0x000962c0, 0x259};
static const u32 bgAnmRecords26_1[] = {0x000f0000, 0x271};
static const u32 bgAnmRecords17_3[] = {0x000962c0, 0x25b};
static const u32 bgAnmRecords28_1[] = {0x000305c0, 0x27b};
static const u32 bgAnmRecords19_0[] = {0x900300c0, 0x69, 0x10000140, 0x6d};
static const u32 bgAnmRecords19_1[] = {0x900300c0, 0x6a, 0x10000140, 0x6e};
static const u32 bgAnmRecords19_2[] = {0x900300c0, 0x6b, 0x10000140, 0x6f};
static const u32 bgAnmRecords19_3[] = {0x900300c0, 0x6c, 0x10000140, 0x70};
static const u32 bgAnmRecords29_0[] = {0x000c7c00, 0x262};
static const u32 bgAnmRecords20_0[] = {0x00037d80, 0x21c};
static const u32 bgAnmRecords20_1[] = {0x00037d80, 0x21d};
static const u32 bgAnmRecords20_2[] = {0x00037d80, 0x21e};
static const u32 bgAnmRecords20_3[] = {0x00037d80, 0x21f};
static const u32 bgAnmRecords1_1[] = {0x00075400, 0x1fd};
static const u32 bgAnmRecords22_0[] = {0x000c7c00, 0x25c};
static const u32 bgAnmRecords22_1[] = {0x000c7c00, 0x25d};
static const u32 bgAnmRecords27_3[] = {0x00003a60, 0x277};
static const u32 bgAnmRecords27_4[] = {0x00003a60, 0x278};
static const u32 bgAnmRecords23_0[] = {0x00080000, 0x25f};
static const u32 bgAnmRecords23_1[] = {0x00080000, 0x260};
static const u32 bgAnmRecords23_2[] = {0x00080000, 0x261};
static const u32 bgAnmRecords14_15[] = {0x00075b00, 0x24b};
static const u32 bgAnmRecords24_0[] = {0x000b7c00, 0x268};
static const u32 bgAnmRecords24_1[] = {0x000b7c00, 0x269};
static const u32 bgAnmRecords28_0[] = {0x000305c0, 0x27a};
static const u32 bgAnmRecords2_0[] = {0x000f5600, 0x200};
static const u32 bgAnmRecords14_13[] = {0x00075a00, 0x249};
static const u32 bgAnmRecords25_0[] = {0x000f0200, 0x26c};
static const u32 bgAnmRecords0_2[] = {0x000b6c00, 0x1fa};
static const u32 bgAnmRecords1_2[] = {0x00075400, 0x1fe};

// The scripts, named after their id
static const BgAnmEntry bgAnmScript18[] = {
    {bgAnmRecords18_0, 10}, {bgAnmRecords18_1, 10}, {bgAnmRecords18_2, 10}, {bgAnmRecords18_3, 10}, {NULL, 4},
};
static const BgAnmEntry bgAnmScript6[] = {
    {bgAnmRecords6_0, 8}, {bgAnmRecords6_1, 8}, {bgAnmRecords6_2, 8}, {bgAnmRecords6_3, 8}, {bgAnmRecords6_2, 8},
    {bgAnmRecords6_1, 8}, {NULL, 6},
};
static const BgAnmEntry bgAnmScript7[] = {
    {bgAnmRecords7_0, 5}, {bgAnmRecords7_1, 5}, {bgAnmRecords7_2, 5}, {bgAnmRecords7_3, 5}, {NULL, 4},
};
static const BgAnmEntry bgAnmScript8[] = {
    {bgAnmRecords8_0, 12}, {bgAnmRecords8_1, 12}, {bgAnmRecords8_2, 12}, {bgAnmRecords8_3, 12}, {NULL, 4},
};
static const BgAnmEntry bgAnmScript9[] = {
    {bgAnmRecords9_0, 16}, {bgAnmRecords9_1, 16}, {bgAnmRecords9_2, 16}, {bgAnmRecords9_3, 16}, {NULL, 4},
};
static const BgAnmEntry bgAnmScript10[] = {
    {bgAnmRecords10_0, 10}, {bgAnmRecords10_1, 10}, {bgAnmRecords10_2, 10}, {bgAnmRecords10_3, 10}, {NULL, 4},
};
static const BgAnmEntry bgAnmScript11[] = {
    {bgAnmRecords11_0, 12}, {bgAnmRecords11_1, 12}, {bgAnmRecords11_2, 12}, {bgAnmRecords11_3, 12}, {NULL, 4},
};
static const BgAnmEntry bgAnmScript12[] = {
    {bgAnmRecords12_0, 16}, {bgAnmRecords12_1, 16}, {bgAnmRecords12_2, 16}, {bgAnmRecords12_3, 16}, {NULL, 4},
};
static const BgAnmEntry bgAnmScript19[] = {
    {bgAnmRecords19_0, 8}, {bgAnmRecords19_1, 8}, {bgAnmRecords19_2, 8}, {bgAnmRecords19_3, 8}, {bgAnmRecords19_2, 8},
    {bgAnmRecords19_1, 8}, {NULL, 6},
};
static const BgAnmEntry bgAnmScript20[] = {
    {bgAnmRecords20_0, 12}, {bgAnmRecords20_1, 12}, {bgAnmRecords20_2, 12}, {bgAnmRecords20_3, 12}, {NULL, 4},
};
static const BgAnmEntry bgAnmScript29[] = {
    {bgAnmRecords29_0, 10}, {bgAnmRecords29_1, 10}, {bgAnmRecords29_2, 10}, {NULL, 3},
};
static const BgAnmEntry bgAnmScript0[] = {
    {bgAnmRecords0_0, 8}, {bgAnmRecords0_1, 8}, {bgAnmRecords0_2, 8}, {bgAnmRecords0_3, 8}, {NULL, 4},
};
static const BgAnmEntry bgAnmScript1[] = {
    {bgAnmRecords1_0, 8}, {bgAnmRecords1_1, 8}, {bgAnmRecords1_2, 8}, {bgAnmRecords1_3, 8}, {NULL, 4},
};
static const BgAnmEntry bgAnmScript2[] = {
    {bgAnmRecords2_0, 16}, {bgAnmRecords2_1, 16}, {bgAnmRecords2_2, 16}, {bgAnmRecords2_3, 16}, {NULL, 4},
};
static const BgAnmEntry bgAnmScript3[] = {
    {bgAnmRecords3_0, 10}, {bgAnmRecords3_1, 10}, {bgAnmRecords3_2, 10}, {bgAnmRecords3_3, 10}, {NULL, 4},
};
static const BgAnmEntry bgAnmScript24[] = {
    {bgAnmRecords24_0, 10}, {bgAnmRecords24_1, 10}, {bgAnmRecords24_2, 10}, {bgAnmRecords24_3, 10}, {NULL, 4},
};
static const BgAnmEntry bgAnmScript14[] = {
    {bgAnmRecords14_0, 30}, {bgAnmRecords14_1, 8}, {bgAnmRecords14_2, 8}, {bgAnmRecords14_3, 8},
    {bgAnmRecords14_4, 8}, {bgAnmRecords14_0, 0x80000000}, {bgAnmRecords14_6, 8}, {bgAnmRecords14_7, 8},
    {bgAnmRecords14_8, 8}, {bgAnmRecords14_9, 8}, {bgAnmRecords14_5, 0x80000000}, {bgAnmRecords14_11, 8},
    {bgAnmRecords14_12, 8}, {bgAnmRecords14_13, 8}, {bgAnmRecords14_14, 8}, {bgAnmRecords14_10, 0x80000000},
    {bgAnmRecords14_16, 8}, {bgAnmRecords14_17, 8}, {bgAnmRecords14_18, 8}, {bgAnmRecords14_19, 8},
    {bgAnmRecords14_15, 0x80000000}, {NULL, 20},
};
static const BgAnmEntry bgAnmScript15[] = {
    {bgAnmRecords15_0, 10}, {bgAnmRecords15_1, 10}, {bgAnmRecords15_2, 10}, {bgAnmRecords15_3, 10}, {NULL, 4},
};
static const BgAnmEntry bgAnmScript16[] = {
    {bgAnmRecords16_0, 30}, {bgAnmRecords16_0, 0x80000001}, {bgAnmRecords16_1, 10}, {bgAnmRecords16_2, 10},
    {bgAnmRecords16_3, 10}, {bgAnmRecords16_0, 10}, {bgAnmRecords16_1, 10}, {bgAnmRecords16_2, 10},
    {bgAnmRecords16_3, 10}, {bgAnmRecords16_0, 10}, {bgAnmRecords16_1, 10}, {bgAnmRecords16_2, 10},
    {bgAnmRecords16_3, 10}, {bgAnmRecords16_0, 10}, {bgAnmRecords16_1, 10}, {bgAnmRecords16_2, 10},
    {bgAnmRecords16_3, 10}, {bgAnmRecords16_0, 0x80000002}, {bgAnmRecords16_1, 10}, {bgAnmRecords16_2, 10},
    {bgAnmRecords16_3, 10}, {bgAnmRecords16_0, 10}, {bgAnmRecords16_1, 10}, {bgAnmRecords16_2, 10},
    {bgAnmRecords16_3, 10}, {bgAnmRecords16_0, 10}, {bgAnmRecords16_1, 10}, {bgAnmRecords16_2, 10},
    {bgAnmRecords16_3, 10}, {bgAnmRecords16_0, 10}, {bgAnmRecords16_1, 10}, {bgAnmRecords16_2, 10},
    {bgAnmRecords16_3, 10}, {NULL, 32},
};
static const BgAnmEntry bgAnmScript30[] = {
    {bgAnmRecords30_0, 10}, {bgAnmRecords30_1, 10}, {bgAnmRecords30_2, 10}, {NULL, 3},
};
static const BgAnmEntry bgAnmScript31[] = {{bgAnmRecords31_0, 10}, {bgAnmRecords31_1, 10}, {NULL, 2}};
static const BgAnmEntry bgAnmScript21[] = {
    {bgAnmRecords21_0, 16}, {bgAnmRecords21_1, 16}, {bgAnmRecords21_2, 16}, {bgAnmRecords21_3, 16}, {NULL, 4},
};
static const BgAnmEntry bgAnmScript27[] = {
    {bgAnmRecords27_0, 10}, {bgAnmRecords27_1, 10}, {bgAnmRecords27_2, 10}, {bgAnmRecords27_3, 10},
    {bgAnmRecords27_4, 10}, {bgAnmRecords27_5, 10}, {NULL, 6},
};
static const BgAnmEntry bgAnmScript17[] = {
    {bgAnmRecords17_0, 30}, {bgAnmRecords17_0, 0x80000001}, {bgAnmRecords17_1, 10}, {bgAnmRecords17_2, 10},
    {bgAnmRecords17_3, 10}, {bgAnmRecords17_0, 10}, {bgAnmRecords17_1, 10}, {bgAnmRecords17_2, 10},
    {bgAnmRecords17_3, 10}, {bgAnmRecords17_0, 10}, {bgAnmRecords17_1, 10}, {bgAnmRecords17_2, 10},
    {bgAnmRecords17_3, 10}, {bgAnmRecords17_0, 10}, {bgAnmRecords17_1, 10}, {bgAnmRecords17_2, 10},
    {bgAnmRecords17_3, 10}, {bgAnmRecords17_0, 0x80000002}, {bgAnmRecords17_1, 10}, {bgAnmRecords17_2, 10},
    {bgAnmRecords17_3, 10}, {bgAnmRecords17_0, 10}, {bgAnmRecords17_1, 10}, {bgAnmRecords17_2, 10},
    {bgAnmRecords17_3, 10}, {bgAnmRecords17_0, 10}, {bgAnmRecords17_1, 10}, {bgAnmRecords17_2, 10},
    {bgAnmRecords17_3, 10}, {bgAnmRecords17_0, 10}, {bgAnmRecords17_1, 10}, {bgAnmRecords17_2, 10},
    {bgAnmRecords17_3, 10}, {NULL, 32},
};
static const BgAnmEntry bgAnmScript4[] = {
    {bgAnmRecords4_0, 10}, {bgAnmRecords4_1, 10}, {bgAnmRecords4_2, 10}, {bgAnmRecords4_3, 10}, {NULL, 4},
};
static const BgAnmEntry bgAnmScript5[] = {
    {bgAnmRecords5_0, 5}, {bgAnmRecords5_1, 5}, {bgAnmRecords5_2, 5}, {bgAnmRecords5_3, 5}, {NULL, 4},
};
static const BgAnmEntry bgAnmScript28[] = {{bgAnmRecords28_0, 10}, {bgAnmRecords28_1, 10}, {NULL, 2}};
static const BgAnmEntry bgAnmScript26[] = {
    {bgAnmRecords26_0, 24}, {bgAnmRecords26_1, 24}, {bgAnmRecords26_2, 24}, {bgAnmRecords26_3, 24}, {NULL, 4},
};
static const BgAnmEntry bgAnmScript13[] = {
    {bgAnmRecords13_0, 5}, {bgAnmRecords13_1, 5}, {bgAnmRecords13_2, 5}, {bgAnmRecords13_3, 5}, {NULL, 4},
};
static const BgAnmEntry bgAnmScript32[] = {
    {bgAnmRecords32_0, 8}, {bgAnmRecords32_1, 8}, {bgAnmRecords32_2, 8}, {bgAnmRecords32_3, 8}, {bgAnmRecords32_2, 8},
    {bgAnmRecords32_1, 8}, {NULL, 6},
};
static const BgAnmEntry bgAnmScript25[] = {
    {bgAnmRecords25_0, 24}, {bgAnmRecords25_1, 24}, {bgAnmRecords25_2, 24}, {bgAnmRecords25_3, 24}, {NULL, 4},
};
static const BgAnmEntry bgAnmScript22[] = {
    {bgAnmRecords22_0, 10}, {bgAnmRecords22_1, 10}, {bgAnmRecords22_2, 10}, {NULL, 3},
};
static const BgAnmEntry bgAnmScript23[] = {
    {bgAnmRecords23_0, 12}, {bgAnmRecords23_1, 12}, {bgAnmRecords23_2, 12}, {NULL, 3},
};

extern const BgAnmEntry *const bgAnmScripts[] = {
    bgAnmScript0, bgAnmScript1, bgAnmScript2, bgAnmScript3, bgAnmScript4, bgAnmScript5, bgAnmScript6, bgAnmScript7,
    bgAnmScript8, bgAnmScript9, bgAnmScript10, bgAnmScript11, bgAnmScript12, bgAnmScript13, bgAnmScript14,
    bgAnmScript15, bgAnmScript16, bgAnmScript17, bgAnmScript18, bgAnmScript19, bgAnmScript20, bgAnmScript21,
    bgAnmScript22, bgAnmScript23, bgAnmScript24, bgAnmScript25, bgAnmScript26, bgAnmScript27, bgAnmScript28,
    bgAnmScript29, bgAnmScript30, bgAnmScript31, bgAnmScript32,
};
