#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/comm/comm_interrupt_api.h"
#include "knife/comm/wm_irq.h"

// Knife::Comm::InterruptDisabledSection::~InterruptDisabledSection (deleting dtor, 0x02093b00): restores the interrupt
// master enable (REG_IME) saved in the section at +0x04, then frees the block. The read of REG_IME is kept (volatile).

#define REG_IME (*(volatile u16 *)0x04000208)


typedef struct InterruptDisabledSectionFields {
    void *vtbl;
    u32 savedIme; // 0x04
} InterruptDisabledSectionFields;

void *Knife_Comm_InterruptDisabledSection_dtor_InterruptDisabledSection_093b00(void *self) {
    ((InterruptDisabledSectionFields *)self)->vtbl = Knife_InterruptDisabledSection_vtable;
    (void)REG_IME;
    REG_IME = ((InterruptDisabledSectionFields *)self)->savedIme;
    operator delete(self);
    return self;
}
