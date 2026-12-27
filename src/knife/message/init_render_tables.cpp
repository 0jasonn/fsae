#pragma define_section init ".init" RX
#pragma section init begin
#include "types.h"
extern u8 Knife_Message_CES_ASCII_vtable[], Knife_Message_CES_ISO8859_1_vtable[], Knife_Message_CES_UTF8_vtable[], Knife_Message_CES_UTF16LE_vtable[], Knife_Message_CES_UTF32LE_vtable[];
extern void *cesSchemeObjects[];
// Static initialiser: sets the vtable pointers of the five character encoding scheme objects.
extern "C" void __sinit_020df398(void) {
    cesSchemeObjects[2] = Knife_Message_CES_ASCII_vtable;
    cesSchemeObjects[0] = Knife_Message_CES_ISO8859_1_vtable;
    cesSchemeObjects[1] = Knife_Message_CES_UTF8_vtable;
    cesSchemeObjects[3] = Knife_Message_CES_UTF16LE_vtable;
    cesSchemeObjects[4] = Knife_Message_CES_UTF32LE_vtable;
}
#pragma section init end
