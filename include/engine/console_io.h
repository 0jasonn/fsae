#ifndef ENGINE_CONSOLE_IO_H
#define ENGINE_CONSOLE_IO_H

#include "types.h"

// Disabled output hooks. The caller forwards either a byte or a terminated buffer.
void Stub_0200b118(const u8 *data);
void Stub_0200b11c(const u8 *data);

// Read, write and close procedures of the standard streams (close is declared in engine/stub_ret0_api.h).
#ifdef __cplusplus
extern "C" {
#endif
s32 Console_Read(void *self, u8 *buffer, u32 *count);
int Console_Write(void *self, u8 *buffer, u32 *count);
#ifdef __cplusplus
}
#endif

#endif
