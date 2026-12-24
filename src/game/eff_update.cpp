#include "engine/functions.h"
#include "global.h"
#include "game/eff.h"
#include "knife/subtask/subtask_init.h"

// subTaskEffect() (0x0209bad8): runs every effect in the table at data_0217d190 (count in data_0217d18c). An effect
// that finishes (its step returns non-zero) has removed itself, so the index only advances while the result is 0.
void subTaskEffect(void) {
    s32 done = 0;
    s32 index = 0;

    if (data_0217d18c > 0) {
        EffWork *table = (EffWork *)data_0217d190;

        do {
            EffWork *work = &table[index];

            switch (work->kind) {
            case 0:
                effwk_del(work, index);
                done = 1;
                break;
            case 1:
                done = eff_cut_out(work, index);
                break;
            case 2:
                done = eff_cut_in(work, index);
                break;
            case 3:
                done = eff_fade_out(work, index);
                break;
            case 4:
                done = eff_fade_in(work, index);
                break;
            case 5:
                done = eff_fade_in2(work, index);
                break;
            case 6:
                done = eff_white_out(work, index);
                break;
            case 7:
                done = eff_white_in(work, index);
                break;
            }
            if (done == 0) {
                index++;
            }
        } while (index < data_0217d18c);
    }
}
