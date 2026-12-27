#include "global.h"
#include "types.h"
#include "sdk/fs/stdconv_wrap_api.h"
#include "sdk/std/std_unicode.h"

// Five-argument forwards to the string conversion helpers. The fifth argument is on the stack and is copied to the
// same slot for the callee, so the wrappers keep the full argument list.

// Forwards to STD_ConvertStringSjisToUnicode.
u32 StdConv_SjisToUnicode(void *a, void *b, void *c, void *d, void *e) {
    return STD_ConvertStringSjisToUnicode(a, b, c, d, e);
}

// Forwards to STD_ConvertStringUnicodeToSjis.
u32 StdConv_UnicodeToSjis(void *a, void *b, void *c, void *d, void *e) {
    return STD_ConvertStringUnicodeToSjis(a, b, c, d, e);
}
