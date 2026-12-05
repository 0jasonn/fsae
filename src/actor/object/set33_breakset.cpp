#include "engine/functions.h"
#include "global.h"

extern const s8 data_020da86a[];
extern const s8 data_020da872[];
extern const s8 data_020da87c[];
extern const u16 data_020da8d4[];

void breakset(Entity *e) {
    Entity *spawn;
    const s8 *offsets;
    s16 count;
    u8 zero = 0;
    switch (e->type) {
    case 0:
        spawn = GetSetWork(0xf, 0xe, zero);
        if (spawn != NULL) {
            ObjPosCopy(e, spawn);
        }
        count = 3;
        offsets = data_020da86a;
        func_02085f98(e, 0x6b);
        break;
    case 1:
        spawn = GetSetWork(0xf, 0xe, zero);
        if (spawn != NULL) {
            ObjPosCopyOfs32(e, spawn, zero, 0x80000);
        }
        spawn = GetSetWork(0xf, 0xe, zero);
        if (spawn != NULL) {
            ObjPosCopyOfs32(e, spawn, zero, zero - 0x80000);
        }
        count = 4;
        offsets = data_020da872;
        func_02085f98(e, 0x6c);
        break;
    case 2:
        spawn = GetSetWork(0xf, 0xe, zero);
        if (spawn != NULL) {
            ObjPosCopyOfs32(e, spawn, -0x100000, -0x100000);
        }
        spawn = GetSetWork(0xf, 0xe, zero);
        if (spawn != NULL) {
            ObjPosCopyOfs32(e, spawn, -0x100000, 0x100000);
        }
        spawn = GetSetWork(0xf, 0xe, 0);
        if (spawn != NULL) {
            ObjPosCopyOfs32(e, spawn, 0x100000, -0x100000);
        }
        spawn = GetSetWork(0xf, 0xe, 0);
        if (spawn != NULL) {
            ObjPosCopyOfs32(e, spawn, 0x100000, 0x100000);
        }
        count = 5;
        offsets = data_020da87c;
        func_02085f98(e, 0x6d);
        break;
    }
    for (; count >= 0; count--) {
        spawn = GetSetWork(zero, (u8)data_020da8d4[Random() & 0x1f], 1);
        if (spawn != NULL) {
            spawn->direction = (Random() & 0x1f) | 0x80;
            ObjPosCopyOfs32(e, spawn, offsets[count * 2] << 16, offsets[count * 2 + 1] << 16);
        }
    }
}
