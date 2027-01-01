#pragma define_section init ".init" RX
#pragma section init begin
#include "types.h"
// The vtables of the schemes, generated in ces_encodings.cpp: the first slot is entry 2.
extern "C" void *_ZTVN5Knife7Message9CES_ASCIIE[], *_ZTVN5Knife7Message13CES_ISO8859_1E[], *_ZTVN5Knife7Message8CES_UTF8E[], *_ZTVN5Knife7Message11CES_UTF16LEE[], *_ZTVN5Knife7Message11CES_UTF32LEE[];
extern void *cesSchemeObjects[];
// Static initialiser: constructs the five character encoding schemes.
extern "C" void __sinit_020df398(void) {
    cesSchemeObjects[2] = &_ZTVN5Knife7Message9CES_ASCIIE[2];
    cesSchemeObjects[0] = &_ZTVN5Knife7Message13CES_ISO8859_1E[2];
    cesSchemeObjects[1] = &_ZTVN5Knife7Message8CES_UTF8E[2];
    cesSchemeObjects[3] = &_ZTVN5Knife7Message11CES_UTF16LEE[2];
    cesSchemeObjects[4] = &_ZTVN5Knife7Message11CES_UTF32LEE[2];
}
#pragma section init end
