#include "types.h"
#include "sdk/std/std_string.h"

// STD_SearchString(haystack, needle) (0x0201d908): strstr.
char *STD_SearchString(const char *haystack, const char *needle) {
    s32 i;
    const char *p;
    char c;
    s32 start = 0;

    if (*haystack != 0) {
        do {
            p = haystack + start;
            for (i = 0; (c = needle[i]) != 0 && p[i] == needle[i]; i++) {
            }
            if (c == 0) {
                return (char *)haystack + start;
            }
            start++;
        } while (haystack[start] != 0);
    }
    return NULL;
}
