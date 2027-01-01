#include "engine/functions.h"
#include "engine/oam_ring.h"
#include "global.h"
#include "types.h"
#include "ui/widget/ctrl_init_api.h"
#include "ui/widget/res_player_pool.h"
#include "engine/nns_g2d.h"
#include "ui/widget/ctrl_find_api.h"

// Set-up of the resource player pools of the main and the sub screen. The two differ in the clear flag, the final mode
// and the files they load.

// ResPlayerPool_setupMain(self, arg) (0x020bc0e4, provisional name): stores arg, clears 0x80 bytes of the block at +0x2c18 (flag 0),
// finds the entries A (+0xc) and B (+0x10) and the record C, resets an image proxy and calls ObjChar_Load with mode 1
void ResPlayerPool_setupMain(void *selfv, void *arg) {
    ResPlayerPool *self = (ResPlayerPool *)selfv;
    NNSG2dCharacterData *record;
    NNSG2dImageProxy image;

    self->menu = (u32)arg;
    OamRing_Alloc((OamRing *)self->oamRing, 0, 0x80, 0);
    self->cellFile = (u32)MenuFile_getCellBank(&self->cellBank, "M2U:/data/obj/nlv_skin.NCER");
    self->animFile = (u32)MenuFile_getAnimBank(&self->animBank, "M2U:/data/obj/nlv_skin.NANR");
    MenuFile_getCharacterData(&record, "M2U:/data/obj/nlv_skin.NCGR");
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
    self->cellFile = (u32)MenuFile_getCellBank(&self->cellBank, "M2U:/data/obj/nlv_skin_up_obj.NCER");
    self->animFile = (u32)MenuFile_getAnimBank(&self->animBank, "M2U:/data/obj/nlv_skin_up_obj.NANR");
    MenuFile_getCharacterData(&record, "M2U:/data/obj/nlv_skin_up_obj.NCGR");
    NNS_G2dInitImageProxy(&image);
    ObjChar_Load(record, 0, 2, &image);
}
