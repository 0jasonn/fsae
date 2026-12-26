#include "engine/functions.h"
#include "engine/oam_ring.h"
#include "global.h"
#include "types.h"
#include "ui/widget/ctrl_init_api.h"
#include "ui/widget/res_player_pool.h"
#include "engine/nns_g2d.h"

// ctrl_init: functions ResPlayerPool_setupMain (0x020bc0e4) and ResPlayerPool_setupSub (0x020bc170), provisional names. They differ in the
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

// ResPlayerPool_setupMain(self, arg) (0x020bc0e4, provisional name): stores arg, clears 0x80 bytes of the block at +0x2c18 (flag 0),
// finds the entries A (+0xc) and B (+0x10) and the record C, resets an image proxy and calls ObjChar_Load with mode 1
void ResPlayerPool_setupMain(void *selfv, void *arg) {
    ResPlayerPool *self = (ResPlayerPool *)selfv;
    NNSG2dCharacterData *record;
    NNSG2dImageProxy image;

    self->menu = (u32)arg;
    OamRing_Alloc((OamRing *)self->oamRing, 0, 0x80, 0);
    self->cellFile = (u32)Ctrl_findEntryA(&self->cursorTable, ctrlMainCellPath);
    self->animFile = (u32)Ctrl_findEntryB(&self->entryTable, ctrlMainAnimPath);
    Ctrl_findEntryC(&record, ctrlMainCharPath);
    NNS_G2dInitImageProxy(&image);
    ObjChar_Load(record, 0, 1, &image);
}

// ResPlayerPool_setupSub(self, arg) (0x020bc170, provisional name): as ResPlayerPool_setupMain with clear flag 1, other tables and mode 2
void ResPlayerPool_setupSub(void *selfv, void *arg) {
    ResPlayerPool *self = (ResPlayerPool *)selfv;
    NNSG2dCharacterData *record;
    NNSG2dImageProxy image;

    self->menu = (u32)arg;
    OamRing_Alloc((OamRing *)self->oamRing, 0, 0x80, 1);
    self->cellFile = (u32)Ctrl_findEntryA(&self->cursorTable, ctrlSubCellPath);
    self->animFile = (u32)Ctrl_findEntryB(&self->entryTable, ctrlSubAnimPath);
    Ctrl_findEntryC(&record, ctrlSubCharPath);
    NNS_G2dInitImageProxy(&image);
    ObjChar_Load(record, 0, 2, &image);
}
