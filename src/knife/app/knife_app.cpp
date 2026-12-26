#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/sound/m4a.h"
#include "knife/app/knife_app.h"
#include "engine/gz_memory.h"
#include "knife/app/knife_file_2.h"
#include "knife/message/kmsgreader.h"
#include "knife/comm/wireless_manager.h"
#include "knife/message/text_tokenizer.h"
#include "engine/language.h"
#include "ui/message.h"
#include "engine/chain.h"

using namespace Knife::Message;

// KnifeApp, the application object (module knife_app). Address -> name:
//   0x0208da4c KnifeApp::getInstance
//   0x0208daec KnifeApp::~KnifeApp (stays a plain extern "C" function: its D0/D1 mangled names cannot be resolved
//              to symbols.txt yet)
//   0x0208db24 KnifeApp::init
//   0x0208db60 KnifeApp::loadAllResource
//   0x0208dc84 KnifeApp::TextTokenizer_initWithData
//   0x0208dd8c KnifeApp_loadField20
//   0x0208ddcc KnifeApp::getZeldaResource (no size) and 0x0208dde0 KnifeApp::getZeldaResource
//   0x0208de38 KnifeApp::getZelmapResource and 0x0208de54 KnifeApp::isWirelessMode
//   0x0208dea0 KnifeApp::MessageRequest
//   0x0208dfa4 KnifeApp::getCurrentLanguage and 0x0208dfc0 KnifeApp_getField20Address

extern const char *knifeApp_fontFilePath;
extern u8 *zeldaData; // first Zelda resource archive
extern u8 *zeldaLangData; // second Zelda resource archive
extern u8 *zelmapData; // map table

// KnifeApp::getInstance (0x0208da4c): creates the application object on first use. It builds the wireless icon, the two
// text tokenizers and the HUD manager, sets the two tables, and registers the KnifeApp destructor.
extern "C" KnifeApp *KnifeApp_dtor_KnifeApp(KnifeApp *self);
extern "C" void *KnifeApp_getInstance(void);
void *KnifeApp_getInstance(void) {
    u8 *app;

    if ((knifeApp_instanceInitFlags & 1) == 0) {
        app = (u8 *)knifeApp_instance;
        Knife_Comm_WirelessIcon_WirelessIcon(knifeApp_instanceWirelessIcon);
        Knife_Message_TextTokenizer_ctor_08e3b4(knifeApp_instanceTextTokenizer);
        *(void **)(app + 0x80) = Knife_Message_TextRender_vtable;
        *(void **)(app + 0x108) = Knife_Message_MessageTextRender_vtable;
        *(void **)(app + 0x144) = Knife_Message_MessageTextRender_vtable;
        Knife_Message_TextTokenizer_ctor_08e3b4(app + 0x180);
        Knife_Message_TextTokenizer_ctor_08e3b4(app + 0x1bc);
        Knife_Hud_HudManager_ctor(app + 0x1f8);
        *(u32 *)(app + 0x30) = 0;
        __register_global_object(app, (void *)KnifeApp_dtor_KnifeApp, knifeApp_instanceDtorNode);
        knifeApp_instanceInitFlags |= 1;
    }
    return knifeApp_instance;
}

// KnifeApp::~KnifeApp (0x0208daec) and KnifeApp::init (0x0208db24).
// The destructor stays a plain extern "C" function: its D0/D1 mangled names cannot be resolved to symbols.txt yet.

// KnifeApp::~KnifeApp (0x0208daec): destroys the sub-objects (at +0x1f8, +0x1bc, +0x180, +0x44 and +0x04)
extern "C" KnifeApp *KnifeApp_dtor_KnifeApp(KnifeApp *self);
KnifeApp *KnifeApp_dtor_KnifeApp(KnifeApp *self) {
    Knife_Hud_HudManager_dtor_HudManager_09e004((u8 *)self + 0x1f8);
    Knife_Message_TextTokenizer_dtor_TextTokenizer_08e3f8((u8 *)self + 0x1bc);
    Knife_Message_TextTokenizer_dtor_TextTokenizer_08e3f8((u8 *)self + 0x180);
    Knife_Message_TextTokenizer_dtor_TextTokenizer_08e3f8((u8 *)self + 0x44);
    Knife_Comm_WirelessIcon_nop((u8 *)self + 0x4);
    return self;
}

// KnifeApp::init (0x0208db24): sets up the GzAllocator over the main arena, makes it the global allocator, enables the
// IRQ bit, initializes the file system and clears the 0x800-byte area at +0x4b0
void KnifeApp::init(void) {
    Gz_Memory_GzAllocator_init((Gz::Memory::GzAllocator *)this, -1);
    SetGlobalAllocator(this);
    OS_EnableIrqMask(0x40000);
    Knife::File::System::initialize(0x13);
    MIi_CpuClear16(0, (u8 *)this + 0x4b0, 0x800);
}

// KnifeApp::loadAllResource (0x0208db60): loads the three sound and resource files into their globals, the file chosen
// by a byte in languageIndex, the two Zelda resources and the text file, then starts the sound system.
// The three local tables are copies of rodata tables (paths, destinations and the nine file names).
typedef struct KnifeAppPathTable {
    const char *paths[3];
} KnifeAppPathTable;

typedef struct KnifeAppDestTable {
    void **dests[3];
} KnifeAppDestTable;

typedef struct KnifeAppNameTable {
    const char *names[9];
} KnifeAppNameTable;

extern KnifeAppPathTable knifeApp_dataFilePaths;
extern KnifeAppDestTable knifeApp_dataFileBuffers;
extern KnifeAppNameTable knifeApp_langDataFilePaths;
extern void *data_02171e10;

void KnifeApp_loadAllResource(void *self) {
    u32 size;
    KnifeAppPathTable paths;
    KnifeAppDestTable dests;
    KnifeAppNameTable names;
    u32 i;
    u32 id;

    paths = knifeApp_dataFilePaths;
    dests = knifeApp_dataFileBuffers;
    for (i = 0; i < 3; i++) {
        *dests.dests[i] = loadFile(&size, paths.paths[i], 0x20);
    }
    names = knifeApp_langDataFilePaths;
    zeldaLangData = (u8 *)loadFile(&size, names.names[languageIndex], 0x20);
    id = 0x27e;
    data_02171e10 = KnifeApp_getZeldaResource_08ddcc(self, id);
    cellAttrTable = KnifeApp_getZeldaResource_08ddcc(self, id + 1);
    KnifeApp_loadField20(self);
    {
        void *buffer = loadFile(&size, (const char *)knifeApp_messageFilePath, 0x20);
        KnifeApp_TextTokenizer_initWithData(self, buffer, size);
    }
    m4aSoundInit();
}

// KnifeApp::TextTokenizer_initWithData (0x0208dc84): takes the message data and its size, frees a previous buffer and
// initializes the three text tokenizers (at +0x1bc, +0x44 and +0x180) with the data and a pool each. The pools (0x400,
// 0x1000 and 0x400 bytes) are allocated the first time.
void KnifeApp_TextTokenizer_initWithData(void *self, void *data, u32 size) {
    u8 *app;

    app = (u8 *)self;
    if (*(void **)(app + 0x30) != NULL) {
        Knife_Message_TextTokenizer_finalize(app + 0x44);
        GlobalFree(*(void **)(app + 0x30));
        *(u32 *)(app + 0x40) = size;
        *(void **)(app + 0x30) = data;
        Knife_Message_TextTokenizer_initialize(app + 0x1bc, *(void **)(app + 0x30), *(u32 *)(app + 0x40), *(void **)(app + 0x34), 0x400);
        Knife_Message_TextTokenizer_initialize(app + 0x44, *(void **)(app + 0x30), *(u32 *)(app + 0x40), *(void **)(app + 0x38), 0x1000);
        Knife_Message_TextTokenizer_initialize(app + 0x180, *(void **)(app + 0x30), *(u32 *)(app + 0x40), *(void **)(app + 0x3c), 0x400);
    } else {
        *(void **)(app + 0x30) = data;
        *(u32 *)(app + 0x40) = size;
        *(void **)(app + 0x34) = GlobalAlloc(0x400);
        Knife_Message_TextTokenizer_initialize(app + 0x1bc, *(void **)(app + 0x30), *(u32 *)(app + 0x40), *(void **)(app + 0x34), 0x400);
        *(void **)(app + 0x38) = GlobalAlloc(0x1000);
        Knife_Message_TextTokenizer_initialize(app + 0x44, *(void **)(app + 0x30), *(u32 *)(app + 0x40), *(void **)(app + 0x38), 0x1000);
        *(void **)(app + 0x3c) = GlobalAlloc(0x400);
        Knife_Message_TextTokenizer_initialize(app + 0x180, *(void **)(app + 0x30), *(u32 *)(app + 0x40), *(void **)(app + 0x3c), 0x400);
    }
}

// KnifeApp_loadField20 (0x0208dd8c): loads the file named by knifeApp_fontFilePath into the object at +0x20 (when it could be read)
extern "C" void KnifeApp_loadField20(void *self);
void KnifeApp_loadField20(void *self) {
    u32 size;
    void *buffer;

    buffer = loadFile(&size, knifeApp_fontFilePath, 0x20);
    if (buffer == NULL) {
        return;
    }
    TextBox_SetDefaultHandler((u8 *)self + 0x20, buffer);
}

// KnifeApp::getZeldaResource (0x0208ddcc): the data of a resource, without its size
u8 *KnifeApp_getZeldaResource_08ddcc(void *a, s32 id) {
    s32 size;

    return (u8 *)KnifeApp_getZeldaResource_08dde0(a, &size, id);
}

// KnifeApp::getZeldaResource (0x0208dde0): returns the data of a resource of the Zelda resource archives and stores its
// size. Ids from 0x1000 use the second archive (zeldaLangData), the others the first one (zeldaData). An archive is
// a table of (offset, size) entries at its start; the offsets are relative to the archive.

typedef struct ZeldaResourceEntry {
    u32 offset;
    u32 size;
} ZeldaResourceEntry;

void *KnifeApp_getZeldaResource_08dde0(void *app, s32 *size, s32 id) {
    u8 *base;
    u32 offset;

    if ((u32)id >= 0x1000) {
        base = zeldaLangData;
        offset = ((ZeldaResourceEntry *)base)[id - 0x1000].offset;
        *size = ((ZeldaResourceEntry *)base)[id - 0x1000].size;
        return base + offset;
    }
    base = zeldaData;
    offset = ((ZeldaResourceEntry *)base)[id].offset;
    *size = ((ZeldaResourceEntry *)base)[id].size;
    return base + offset;
}

// KnifeApp::getZelmapResource (0x0208de38) and KnifeApp::isWirelessMode (0x0208de54).
extern u8 *zelmapData;

// KnifeApp::getZelmapResource (0x0208de38): an entry of the map table. Even ids are offsets from the table base, odd ids
// are the raw entry.
u32 KnifeApp_getZelmapResource(void *app, u32 id) {
    u32 *table;
    u32 value;

    table = (u32 *)zelmapData;
    value = table[id];
    if ((id & 1) == 0) {
        return (u32)table + value;
    }
    return value;
}

// KnifeApp::isWirelessMode (0x0208de54): true when the wireless mode flag is set, or when the wireless manager has a
// state other than zero
int KnifeApp_isWirelessMode(void *a) {
    u8 *manager;

    manager = (u8 *)Knife_Comm_WirelessManager_getInstance();
    if (wirelessShutdownPending[0] != 0) {
        return 1;
    }
    if (*(u32 *)(manager + 0x1c9c) != 0) {
        return ((Knife::Comm::WirelessManager *)(manager))->getState() != 0;
    }
    return 0;
}

extern "C" {
void KnifeApp_MessageRequest(void *self, s32 textId, void *tokenizer, void *analyzer, s32 value);
}

// KnifeApp::MessageRequest (0x0208dea0): tokenizes the message, then lets each token analyze itself. Tokens with no
// parts analyze once with index 0; the others analyze each part from the first index up to their count.
void KnifeApp_MessageRequest(void *self, s32 textId, void *tokenizer, void *analyzer, s32 value) {
    struct {
        void *vtbl;
        s32 zero;
        s32 value;
    } info;
    TextTokenizer *text = (TextTokenizer *)tokenizer;
    s32 language;
    s32 i;
    s32 j;
    Token *token;

    info.vtbl = appInfoGetterVtable;
    info.zero = 0;
    info.value = value;
    language = KnifeApp_getCurrentLanguage(KnifeApp_getInstance());
    text->tokenize(textId, (Language)language, (const IAppInfoGetter *)&info);
    for (i = 0; i < text->tokenCount; i++) {
        token = text->tokens[i];
        if (token->getLength() != 0) {
            for (j = 0; j < token->getLength(); j++) {
                token->analyze((ITokenAnalyzer *)analyzer, j);
            }
        } else {
            token->analyze((ITokenAnalyzer *)analyzer, 0);
        }
    }
}

// KnifeApp::getCurrentLanguage (0x0208dfa4): the language entry of the table at languageIdTable, chosen by the byte at
// languageIndex
extern s32 languageIdTable[];
s32 KnifeApp_getCurrentLanguage(void *self) {
    return languageIdTable[languageIndex];
}

// KnifeApp_getField20Address (0x0208dfc0): the address of the 0x20 field of the application object
void *KnifeApp_getField20Address(void *self) {
    return (u8 *)self + 0x20;
}
