#include "engine/console_io.h"
extern "C" int func_0200b17c(void *self, u8 *buffer, u32 *count) {
    if (*count > 1) {
        u8 last = buffer[*count - 1];
        buffer[*count - 1] = 0;
        Stub_0200b11c(buffer);
        Stub_0200b118(&last);
    } else {
        Stub_0200b118(buffer);
    }
    return 0;
}
