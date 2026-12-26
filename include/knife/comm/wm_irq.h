#ifndef KNIFE_COMM_WM_IRQ_H
#define KNIFE_COMM_WM_IRQ_H

#include "types.h"

// Stack copy of the Knife::Comm::InterruptDisabledSection the WirelessManager functions declare: the vtable (Knife_InterruptDisabledSection_vtable)
// at +0 and the REG_IME value saved at +4. Written out by hand (no constructor or destructor), so no out-of-line copy of the
// class is emitted into the object.
extern char Knife_InterruptDisabledSection_vtable[];

typedef struct WmIrqGuard {
    void *volatile vtbl;     // volatile: the stores to it are kept (the original never reads it back)
    u32 savedIme;
} WmIrqGuard;

// REG_IME, the interrupt master enable.
#define WM_REG_IME (*(volatile u16 *)0x04000208)

// Knife::Comm::InterruptDisabledSection as a stack instance: the vtable at 0 (Knife_InterruptDisabledSection_vtable), the REG_IME value saved
// at 4. The constructor saves REG_IME and clears it; the destructor restores it.
class WmInterruptSection {
public:
    WmInterruptSection(void) {
        u16 saved;

        vtbl = Knife_InterruptDisabledSection_vtable;
        saved = WM_REG_IME;
        WM_REG_IME = 0;
        savedIme = saved;
    }
    ~WmInterruptSection(void) {
        vtbl = Knife_InterruptDisabledSection_vtable;
        (void)WM_REG_IME;
        WM_REG_IME = savedIme;
    }

    void *vtbl;
    u32 savedIme;
};

#endif
