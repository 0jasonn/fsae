#include "engine/functions.h"
#include "engine/os_owner_api.h"
#include "sdk/std/std_snprintf_api.h"
#include "global.h"
#include "types.h"
#include "ui/widget/ctrl_loadbg.h"

// ctrl_loadbg: function Ctrl_loadBgResources (0x020bbfd0), provisional name Ctrl_loadBgResources.

extern u8 ctrlColorPalettePathFormat[];
extern u8 ctrlBgCharPath[];
extern u8 ctrlBg03ScreenPath[];
extern u8 ctrlBg02ScreenPath[];
extern u8 ctrlBg00ScreenPath[];

// Ctrl_loadBgResources() (0x020bbfd0, provisional name): formats a name with the owner flag, looks up the entries it needs
// and loads the three background resources from them.
void Ctrl_loadBgResources(void) {
    char name[0x40];
    NNSG2dImagePaletteProxy block;
    NNSG2dPaletteData *handle;
    s32 entry14;
    s32 entry10;
    s32 entry0c;
    s32 entry08;

    handle = 0;
    STD_TSNPrintf(name, 0x40, ctrlColorPalettePathFormat, OS_getOwnerFlag());
    MenuFile_getPaletteData(&handle, name);
    NNS_G2dInitImagePaletteProxy(&block);
    NNS_G2dLoadPalette(handle, 0, 1, &block);
    NNS_G2dLoadPalette(handle, 0, 2, &block);
    MenuFile_getCharacterData(&entry14, ctrlBgCharPath);
    MenuFile_getScreenData(&entry10, ctrlBg03ScreenPath);
    BgLoad_Resources(0, entry10, entry14, (s32)handle, 0, 0);
    MenuFile_getScreenData(&entry0c, ctrlBg02ScreenPath);
    BgLoad_Resources(1, entry0c, 0, 0, 0, 0);
    MenuFile_getScreenData(&entry08, ctrlBg00ScreenPath);
    BgLoad_Resources(2, entry08, 0, 0, 0, 0);
}
