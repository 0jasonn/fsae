#include "engine/functions.h"
#include "global.h"
#include "knife/subtask/subtask.h"
#include "knife/subtask/game_start.h"
#include "engine/screen_globals.h"

// Functions in this file (original names from the debug build):
//   subTask_game_start_reload (0x020c70ac). subTask_game_start_init_vram (0x020c70c8) is parked in scratch/agentG/nonmatching.


// subTask_game_start_reload (0x020c70ac): sets the state bytes of the subtask (1 and 2)
void subTask_game_start_reload(void) {
    ((u8 *)&data_0217d23c)[0xd0] = 1;
    ((u8 *)&data_0217d23c)[0xd1] = 2;
}
