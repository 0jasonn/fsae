#include "engine/functions.h"
#include "engine/slots_api.h"
#include "engine/oam_ring.h"
#include "global.h"
#include "types.h"
#include "ui/widget/ctrl_init_api.h"

// ctrl_init: functions Ctrl_initA (0x020bc0e4) and Ctrl_initB (0x020bc170), provisional names. They differ in the
// clear flag, the final mode and the three data tables.

extern u8 ctrlMainCellPath[];
extern u8 ctrlMainAnimPath[];
extern u8 ctrlMainCharPath[];
extern u8 ctrlSubCellPath[];
extern u8 ctrlSubAnimPath[];
extern u8 ctrlSubCharPath[];

extern "C" void *Ctrl_findEntryA(void *self, void *id);
extern "C" void *Ctrl_findEntryB(void *self, void *id);
extern "C" void *Ctrl_findEntryC(void *self, void *id);

// Controller record: the argument at +0, the entries found at +4 and +8, the block cleared at +0x2c18
typedef struct CtrlInit {
    void *arg;         // 0x00
    void *entryA;      // 0x04
    void *entryB;      // 0x08
    u8 unk_0c[0x2c18 - 0x0c];
} CtrlInit;

// Ctrl_initA(self, arg) (0x020bc0e4, provisional name): stores arg, clears 0x80 bytes of the block at +0x2c18 (flag 0),
// finds the entries A (+0xc) and B (+0x10) and the record C, clears three slots and calls ObjChar_Load with mode 1
void Ctrl_initA(void *selfv, void *arg) {
    CtrlInit *self = (CtrlInit *)selfv;
    void *record;
    s32 slots[9];

    self->arg = arg;
    OamRing_Alloc((OamRing *)((u8 *)self + 0x2c18), 0, 0x80, 0);
    self->entryA = Ctrl_findEntryA((u8 *)self + 0xc, ctrlMainCellPath);
    self->entryB = Ctrl_findEntryB((u8 *)self + 0x10, ctrlMainAnimPath);
    Ctrl_findEntryC(&record, ctrlMainCharPath);
    Slots_ClearThree(slots);
    ObjChar_Load(record, 0, 1, slots);
}

// Ctrl_initB(self, arg) (0x020bc170, provisional name): as Ctrl_initA with clear flag 1, other tables and mode 2
void Ctrl_initB(void *selfv, void *arg) {
    CtrlInit *self = (CtrlInit *)selfv;
    void *record;
    s32 slots[9];

    self->arg = arg;
    OamRing_Alloc((OamRing *)((u8 *)self + 0x2c18), 0, 0x80, 1);
    self->entryA = Ctrl_findEntryA((u8 *)self + 0xc, ctrlSubCellPath);
    self->entryB = Ctrl_findEntryB((u8 *)self + 0x10, ctrlSubAnimPath);
    Ctrl_findEntryC(&record, ctrlSubCharPath);
    Slots_ClearThree(slots);
    ObjChar_Load(record, 0, 2, slots);
}
