#include "engine/functions.h"
#include "global.h"
#include "knife/subtask/game_start.h"
#include "knife/subtask/subtask_ending_api.h"
#include "knife/app/knife_app.h"

// Functions in this file (original names from the debug build):
//   subTask_ending_init (0x020c8c60), subTask_ending_end (0x020c8cc4), subTask_ending_stub (empty stub)

// subTask_ending_init() (0x020c8c60): starts the ending subtask: the VRAM and object setup, the sub screen
// display control, and the fade in
void subTask_ending_init(void) {
    KnifeApp *app;
    u32 zero;

    subTask_init_vram(1);
    subTask_init_obj(0x2b, 0x2a, -1, -1);
    zero = 0;
    subTask_setupBuffer(zero);
    Knife_Message_setPendingPtr(4);
    app = KnifeApp_getInstance();
    app->wirelessIcon.x = zero;
    app->wirelessIcon.charNo = zero;
    *(u32 *)0x04001000 = (*(u32 *)0x04001000 & ~0x1f00) | 0x1000;
    eff_fade_in_init(0x1000);
}

// subTask_ending_end() (0x020c8cc4): frees the subtask slots and the object info block, then fades out
void subTask_ending_end(void) {
    u32 i;

    for (i = 0; i < 4; i++) {
        subTask_free_slot(i);
    }
    subTask_free_objinfo(&screenObjInfo);
    eff_fade_out_init(0x1000);
}

// subTask_ending_stub (0x020c8cf8): empty stub
void subTask_ending_stub(void) {
}
