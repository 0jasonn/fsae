#ifndef SDK_MSL_MSL_CTYPE_H
#define SDK_MSL_MSL_CTYPE_H

// Character classes of the MSL ctype: one 16-bit entry for each of the 128 ASCII characters.
#include "types.h"

#define CT_ALPHA 0x001
#define CT_BLANK 0x002
#define CT_CNTRL 0x004
#define CT_DIGIT 0x008
#define CT_GRAPH 0x010
#define CT_LOWER 0x020
#define CT_PRINT 0x040
#define CT_PUNCT 0x080
#define CT_SPACE 0x100
#define CT_UPPER 0x200
#define CT_XDIGIT 0x400

// Entries of the tables
#define CTYPE_CONTROL CT_CNTRL
#define CTYPE_TAB (CT_CNTRL | CT_SPACE | CT_BLANK)
#define CTYPE_MOTION (CT_CNTRL | CT_SPACE) // line feed, vertical tab, form feed and carriage return
#define CTYPE_BLANK (CT_SPACE | CT_BLANK | CT_PRINT)
#define CTYPE_PUNCT (CT_PUNCT | CT_GRAPH | CT_PRINT)
#define CTYPE_DIGIT (CT_DIGIT | CT_XDIGIT | CT_GRAPH | CT_PRINT)
#define CTYPE_UPPER (CT_UPPER | CT_ALPHA | CT_GRAPH | CT_PRINT)
#define CTYPE_UPPER_HEX (CTYPE_UPPER | CT_XDIGIT)
#define CTYPE_LOWER (CT_LOWER | CT_ALPHA | CT_GRAPH | CT_PRINT)
#define CTYPE_LOWER_HEX (CTYPE_LOWER | CT_XDIGIT)

extern const u16 __ctype_mapC[];
extern const u16 __wctype_mapC[]; // the same for wide characters

#define MSL_ISUPPER(c) ((c) < 0x80 ? (__ctype_mapC[c] & CT_UPPER) : 0)
#define MSL_ISWUPPER(c) ((c) >= 0x80 ? 0 : (__wctype_mapC[c] & CT_UPPER))
#define MSL_ISDIGIT(c) ((u32)(c) < 0x80 ? (__ctype_mapC[c] & CT_DIGIT) : 0)

#endif
