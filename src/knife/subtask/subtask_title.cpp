#include "engine/functions.h"
#include "engine/task_state.h"
#include "global.h"
#include "knife/subtask/subtask_init.h"
#include "game/eff.h"
#include "knife/subtask/subtask_title_api.h"
#include "engine/screen_globals.h"
#include "knife/app/knife_app.h"
#include "knife/subtask/subtask_work.h"

// subtask title and push start functions, 0x0209c6c0 to 0x0209c88c.

// subTask_empty_0 (0x0209c6c0): empty function, a table entry
void subTask_empty_0(void) {
}

// subTask_empty_1 (0x0209c6c4): empty function, a table entry
void subTask_empty_1(void) {
}

// Sub task step that waits until no effect runs, then changes to the requested sub task.
void subTask_nop(void) {
    if (screenResources.effCount <= 0) {
        ChangeSubTask(requestedSubTaskId);
    }
}

// Sets up the sub screen of the title: video memory, BG 3 graphics, wireless icon, BG 3 and OBJ on, cut in.
void subTask_title_init(void) {
    KnifeApp *app;

    screenResources.titleTimer = 0;
    subTask_init_vram(0);
    subTask_init_bg3(12, 13, 14);
    subTask_setupBuffer(0);
    Knife_Message_setPendingPtr(0);
    app = KnifeApp_getInstance();
    app->wirelessIcon.x = 0;
    app->wirelessIcon.charNo = 0;
    *(volatile u32 *)0x04001000 = (*(volatile u32 *)0x04001000 & ~0x1f00) | 0x1800;
    eff_cut_in_init();
}

// Ends the title sub task: clears the drawn cells and starts a white out.
void subTask_title_end(void) {
    ClearCellDrawn();
    eff_white_out_init(0x1000);
}

// subTask_title() (0x0209c770): counts up to 0x5a, then moves to subtask 2
void subTask_title(void) {
    s32 timer = screenResources.titleTimer;

    if (timer <= 0x5a) {
        timer++;
        screenResources.titleTimer = timer;
        return;
    }
    ChangeSubTask(2);
}

// Loads the BG and OBJ graphics of the push start screen, with the language parts, and fades in with the layers off.
void subTask_push_start_init(void) {
    SubtaskPushStartWork *work;
    KnifeApp *app;

    work = (SubtaskPushStartWork *)screenFlags.work;
    work->phase = 0;
    subTask_init_vram(0);
    subTask_init_bg3(15, 16, 17);
    subTask_init_bg2(18, 19, 35);
    subTask_init_bg2_lang(0, 0x2000);
    subTask_init_obj(23, 26, -1, -1);
    subTask_init_obj_lang(1, 0x2000);
    subTask_setupBuffer(0);
    Knife_Message_setPendingPtr(0x100);
    app = KnifeApp_getInstance();
    app->wirelessIcon.x = 0;
    app->wirelessIcon.charNo = 0;
    *(volatile u32 *)0x04001000 = *(volatile u32 *)0x04001000 & ~0x1f00;
    eff_fade_in_init(0x888);
}

// Turns the sub screen layers off and frees the slots and OBJ data.
void subTask_push_start_end(void) {
    u32 i;

    *(volatile u32 *)0x04001000 = *(volatile u32 *)0x04001000 & ~0x1f00;
    for (i = 0; i < 4; i++) {
        subTask_free_slot(i);
    }
    subTask_free_objinfo(&screenObjInfo);
}
