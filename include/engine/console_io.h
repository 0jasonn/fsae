#ifndef ENGINE_CONSOLE_IO_H
#define ENGINE_CONSOLE_IO_H

#include "types.h"

// Disabled output hooks. The caller forwards either a byte or a terminated buffer.
void Stub_0200b118(const u8 *data);
void Stub_0200b11c(const u8 *data);

#endif
