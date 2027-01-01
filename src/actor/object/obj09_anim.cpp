#include "types.h"

// Animations of the actors with spriteIndex 9 (arrows, bombs, wanwan): the animTables entry 9 and its lists. Used by
// the GBA-era code.

static u8 obj09_anim14[] = {12, 1, 0, 0, 15, 1, 0, 0, 16, 1, 0, 0x80, 12, 0};
static u8 obj09_anim9[] = {37, 8, 0, 0, 38, 8, 0, 0x80, 8, 0};
// Read by the GBA-era code
u8 data_021166a4[] = {0, 0, 1, 0, 0, 1, 8, 8};
static u8 obj09_anim13[] = {13, 1, 0, 0, 14, 1, 0, 0, 11, 1, 0, 0x80, 12, 0};
static u8 obj09_anim12[] = {34, 0xff, 0, 0x80, 4, 0};
static u8 obj09_anim7[] = {
    20, 2, 0, 0, 21, 2, 0, 0, 22, 1, 0, 0, 23, 1, 0, 1,
    24, 2, 0, 0, 25, 2, 0, 0, 26, 2, 0, 0, 27, 2, 0, 0,
    27, 0xff, 0, 0x80,
};
static u8 obj09_anim4[] = {8, 2, 0, 0, 9, 2, 0, 0, 8, 2, 0, 0, 10, 2, 0, 0x80, 16, 0};
static u8 obj09_anim5[] = {17, 0xff, 0, 0x80, 4, 0};
static u8 obj09_anim10[] = {39, 8, 1, 0, 40, 8, 1, 0x80, 8, 0};
static u8 obj09_anim8[] = {4, 4, 0, 0, 8, 4, 0, 0, 4, 4, 1, 0, 8, 4, 2, 0x80, 16, 0};
static u8 obj09_anim0[] = {0, 4, 0, 0, 1, 4, 0, 0, 2, 4, 0, 0, 1, 4, 1, 0x80, 16, 0};
static u8 obj09_anim3[] = {4, 2, 0, 0, 5, 2, 0, 0, 4, 2, 0, 0, 6, 2, 0, 0x80, 16, 0};
static u8 obj09_anim6[] = {18, 3, 0, 0, 19, 3, 0, 0x80, 8, 0};
static u8 obj09_anim2[] = {7, 0xff, 0, 0x80, 4, 0};
static u8 obj09_anim15[] = {41, 4, 0, 0, 42, 0xff, 0, 0, 42, 0xff, 0, 0x80};
static u8 obj09_anim1[] = {3, 0xff, 0, 0x80, 4, 0};
static u8 obj09_anim11[] = {35, 8, 0, 0, 36, 8, 0, 0x80, 8, 0};
u8 *obj09_anims[] = {
    obj09_anim0, obj09_anim1, obj09_anim2, obj09_anim3, obj09_anim4, obj09_anim5,
    obj09_anim6, obj09_anim7, obj09_anim8, obj09_anim9, obj09_anim10, obj09_anim11,
    obj09_anim10, obj09_anim12, obj09_anim13, obj09_anim14, obj09_anim15,
};
