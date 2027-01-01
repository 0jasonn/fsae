#include "sdk/msl/msl_file.h"
#include "engine/console_io.h"
#include "engine/stub_ret0_api.h"

extern u8 stdin_buff[0x100];
extern u8 stdout_buff[0x100];
extern u8 stderr_buff[0x100];

// The standard streams. Modes: open mode, read (1) or write (2), unbuffered (0) or line buffered (1), console (2).
MslFile __files[3] = {
    {0, {0, 1, 1, 2}, {0}, {0}, 0, stdin_buff, sizeof(stdin_buff), stdin_buff, 0, 0, 0, 0, 0, (void *)Console_Read,
     (s32 (*)(u32, u32, s32 *, u32))Console_Write, (void *)Console_Close, 0},
    {1, {0, 2, 1, 2}, {0}, {0}, 0, stdout_buff, sizeof(stdout_buff), stdout_buff, 0, 0, 0, 0, 0, (void *)Console_Read,
     (s32 (*)(u32, u32, s32 *, u32))Console_Write, (void *)Console_Close, 0},
    {2, {0, 2, 0, 2}, {0}, {0}, 0, stderr_buff, sizeof(stderr_buff), stderr_buff, 0, 0, 0, 0, 0, (void *)Console_Read,
     (s32 (*)(u32, u32, s32 *, u32))Console_Write, (void *)Console_Close, 0},
};

// Flushes every open stream; -1 when one of them failed.
s32 __flush_all() {
    s32 result = 0;
    s32 index = 1;
    MslFile *file = __files;
    while (file != NULL) {
        if (file->mode.fileKind != 0 && fflush(file) != 0) {
            result = -1;
        }
        if (index < 3) {
            file = &__files[index++];
        } else {
            file = NULL;
        }
    }
    return result;
}
