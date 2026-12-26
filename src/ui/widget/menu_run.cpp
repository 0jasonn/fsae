#include "engine/functions.h"
#include "global.h"
#include "ui/widget/menu.h"
#include "ui/widget/menu_direction_input.h"
#include "ui/widget/menu_redraw.h"
#include "ui/widget/menu_update_backgrounds.h"
#include "ui/widget/menu_teardown_hardware.h"

// Menu_Run(MenuWork *) (0x020bce14): opening sequence (counter 16 down to 0), then the input loop that runs the
// state table of the menu (sub.state) until sub.isFinished is set, then the closing sequence
void Menu_Run(MenuWork *menu) {
    MenuInput input;
    s32 counter;
    s32 i;
    volatile u16 *lidReg;
    lidReg = (volatile u16 *)0x02ffffa8;

    OS_WaitVBlankIntr();
    GX_DispOn();
    *(u32 *)0x04001000 = *(u32 *)0x04001000 | 0x10000;
    counter = 0x11;
    do {
        counter--;
        Menu_Redraw(menu);
        OS_WaitVBlankIntr();
        Gx_setBrightnessPair((counter * 16) / 16);
        Menu_UpdateBackgrounds(menu, 0);
    } while (counter > 0);
    if (menu->sub.isFinished == 0) {
        do {
            Menu_ReadKeys(&menu->sub.keys);
            if ((((s32)(*lidReg & 0x8000)) >> 15) != 0) {
                PM_GoSleepMode(4, 0, 0);
            }
            ((MenuEvent *)&input)->kind = 0;
            ((MenuEvent *)&input)->value = 0;
            Touch_UpdateFilter(menu->sub.touchFilter, (MenuEvent *)&input);
            switch (menu->sub.state) {
            case 0:
                if (Menu_HandleInputB(menu, &input) != 0) {
                    break;
                }
                if (Menu_HandleInput(menu, &input) != 0) {
                    break;
                }
                if (Menu_HandleDrag(menu, &input) != 0) {
                    break;
                }
                if (Menu_HandleScrollKeys(menu) != 0) {
                    break;
                }
                Menu_DispatchKeys(menu);
                break;
            case 1:
                Menu_HandleInputB(menu, &input);
                break;
            case 2:
                Menu_HandleInput(menu, &input);
                break;
            case 3:
                Menu_HandleDrag(menu, &input);
                break;
            case 4:
                Menu_HandleScrollKeys(menu);
                break;
            }
            Menu_Redraw(menu);
            OS_WaitVBlankIntr();
            Menu_UpdateBackgrounds(menu, 0);
        } while (menu->sub.isFinished == 0);
    }
    for (i = 0; i < 0x11; i++) {
        Menu_Redraw(menu);
        OS_WaitVBlankIntr();
        Gx_setBrightnessPair((i * 16) / 16);
        Menu_UpdateBackgrounds(menu, 0);
    }
    Menu_teardownHardware(menu);
}
