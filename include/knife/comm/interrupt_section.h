#ifndef KNIFE_COMM_INTERRUPT_SECTION_H
#define KNIFE_COMM_INTERRUPT_SECTION_H

#include "types.h"

// REG_IME, the interrupt master enable
#define WM_REG_IME (*(volatile u16 *)0x04000208)

// The inline functions of the SDK that switch the interrupt master enable (REG_IME); both return the old value.
static inline BOOL OS_DisableIrq(void) {
    u16 previous = WM_REG_IME;

    WM_REG_IME = 0;
    return (BOOL)previous;
}

static inline BOOL OS_RestoreIrq(BOOL enable) {
    u16 previous = WM_REG_IME;

    WM_REG_IME = (u16)enable;
    return (BOOL)previous;
}

namespace Knife {
namespace Comm {

// Keeps the interrupts off while it lives: an object on the stack of every WirelessManager function that reads or
// changes what the WM callbacks change too.
class InterruptDisabledSection {
public:
    // With disableNow FALSE the interrupts stay on until disable is called.
    InterruptDisabledSection(BOOL disableNow = TRUE) {
        if (disableNow) {
            disable();
        } else {
            savedIme = WM_REG_IME;
        }
    }

    virtual ~InterruptDisabledSection() {
        OS_RestoreIrq(savedIme);
    }

    void disable(void) {
        savedIme = OS_DisableIrq();
    }

private:
    BOOL savedIme; // 0x04
};

}
}

#endif
