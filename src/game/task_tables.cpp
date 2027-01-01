#include "engine/task_callbacks.h"
#include "engine/functions.h"
#include "engine/radar_init.h"
#include "knife/subtask/subtask_title_api.h"
#include "knife/subtask/subtask_radar_api.h"
#include "knife/subtask/subtask_ending_api.h"
#include "knife/subtask/subtask_init.h"
#include "knife/message/gamestart.h"
#include "knife/message/staffroll.h"
#include "ui/lobby.h"
#include "ui/doorsel.h"
#include "game/demo_api.h"
#include "actor/object/sr_api.h"

// The handlers of the tasks and subtasks that main() runs every frame.

void subTask_push_start(void);
void subTask_wallpaper_request(void);
void subTask_fileSel(void);
void subTask_gameover(void);
void subTask_staffroll(void);
void subTask_game_start_end(void);
void subTask_wall_paper_end(void);
void subTask_fileSel_end(void);
void subTask_gameover_end(void);
void subTask_staffroll_releaseEntry(void);
void subTask_ending_end(void);
void subTask_fileSel_init(void);
void subTask_gameover_init(void);
void subTask_ending_init(void);

void write_native_init_047450(void);
void game00_select(void);
void YouseiDemoTask(void);
void StageSelTask(void);
void RankingTask(void);
void CommInfoTask(void);
void BootErrorInfoTask(void);
void TerminateInfoInfoTask(void);

// Task handlers, by taskId; the last two entries are empty.
TaskCallback taskTable[15] = {
    DemoTask, write_native_init_047450, game00_select, DoorSelTask, YouseiDemoTask, StageSelTask, RankingTask,
    OpeningTask, CommInfoTask, EndingTask, StaffrollTask, BootErrorInfoTask, TerminateInfoInfoTask,
};

// Subtask handlers, by subTaskId: when it is left, when it starts and every frame.
TaskCallback subTaskEndTable[] = {
    subTask_empty_1, subTask_title_end, subTask_push_start_end, subTask_game_start_end, subTask_lobby_end,
    subTask_wall_paper_end, subTask_radar_end, subTask_fileSel_end, subTask_gameover_end,
    subTask_staffroll_releaseEntry, subTask_ending_end,
};
TaskCallback subTaskInitTable[] = {
    subTask_empty_0, subTask_title_init, subTask_push_start_init, subTask_game_start_init, subTask_lobby_init,
    subTask_wall_paper_init, subTask_radar_init, subTask_fileSel_init, subTask_gameover_init, subTask_staffroll_init,
    subTask_ending_init,
};
TaskCallback subTaskTable[] = {
    subTask_nop, subTask_title, subTask_push_start, subTask_game_start, subTask_lobby, subTask_wallpaper_request,
    subTask_radar, subTask_fileSel, subTask_gameover, subTask_staffroll, subTask_ending_stub,
};
