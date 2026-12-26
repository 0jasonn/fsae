#include "types.h"
#include "engine/functions.h"
#include "sdk/os/os_owner_info.h"
#include "ui/widget/menu.h"

// Two-letter language codes ("ja", "en", ...) indexed by OsOwnerInfo.language
extern const u16 menuLangCodes[];
// The resource path "langs"
extern const char menuLangListName[];

// The archive resource objects embedded in the menu at +0x403f8 and +0x40500 (vtable of arcResourceAccessorVtable). Only declared
// (never defined) so no vtable is emitted.
class ArcResource {
public:
    virtual void slot0() = 0;
    virtual void slot1() = 0;
    virtual void slot2() = 0;
    virtual void slot3() = 0;
    virtual void setLanguage(s32 lang) = 0;
    virtual void *mount(u32 tag, s32 lang, const char *path) = 0;
};

// The table Menu_FindLangTable finds in the "langs" resource
typedef struct LangEntry {
    u32 unk_00;
    const u16 *codes;
} LangEntry;

#pragma opt_common_subs off
// Picks the manual language (the console's one when lang is 0) and mounts the manual archive for it, falling back to
// the first language the archive lists
void Menu_LoadManual(void *menu, s32 lang) {
    OsOwnerInfo ownerInfo;
    LangEntry entry;

    if (lang == 0) {
        OS_GetOwnerInfoEx(&ownerInfo);
        lang = menuLangCodes[ownerInfo.language];
    }
    if (((ArcResource *)((u8 *)menu + 0x40500))->mount(0x6e746d63, lang, (const char *)menuManualListName) == NULL) {
        Menu_FindLangTable(&entry, (void *)menuLangListName, (u8 *)menu + 0x40500);
        lang = entry.codes[0];
    }
    ((ArcResource *)((u8 *)menu + 0x40500))->setLanguage(lang);
    ((ArcResource *)((u8 *)menu + 0x403f8))->setLanguage(lang);
}
