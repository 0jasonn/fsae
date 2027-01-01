#pragma define_section init ".init" RX
#pragma section init begin
#include "ui/fileselui.h"
// Placement form of operator new, used to construct the controller in its static storage.
#pragma use_simple_stdpnew on
inline void *operator new(size_t, void *p) throw() { return p; }

// Static initialiser: constructs the file select controller in place, with its members.
extern "C" void __sinit_020df458(void) {
    ::new (&fileSelCtrl) fileSelUIViewCtrl;
}
#pragma use_simple_stdpnew reset
#pragma section init end

