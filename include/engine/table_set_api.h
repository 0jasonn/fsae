#ifndef ENGINE_TABLE_SET_API_H
#define ENGINE_TABLE_SET_API_H
#include "types.h"
extern "C" {
s32 Table_setValueA(u8 *self, s32 index, s32 value);
s32 Table_setValueB(u8 *self, s32 index, s32 value);
}
#endif
