#ifndef ENGINE_TABLE_SET_API_H
#define ENGINE_TABLE_SET_API_H
#include "types.h"
extern "C" {
s32 ResPlayerPool_advance(u8 *self, s32 index, s32 value);
s32 ResPlayerPool_seek(u8 *self, s32 index, s32 value);
}
#endif
