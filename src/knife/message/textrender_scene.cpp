#include "engine/functions.h"
#include "knife/message/pictogram_ctor_api.h"
#include "knife/message/setuprt.h"
#include "knife/message/rtinfo.h"
#include "knife/message/textrender.h"
#include "knife/message/rendertarget_api.h"
#include "global.h"
#include "knife/message/pictogram_noop_api.h"
#include "sdk/runtime/cxx_exception.h"
#include "knife/message/initrt.h"
#include "knife/message/pictogram.h"

// Text rendering of a scene: sets up and cleans up the message text renderer and its render targets from a
// TextRenderSceneInfo, redraws a target and tells the extended text ids apart.

namespace Knife {
namespace Message {

// Resets the text renderer, sets up the pictogram renderers, screen buffers and text arguments from the scene info and
// creates one render target per entry, rendering its text. Returns 0 on failure.
s32 SetupTextRenderer(const TextRenderSceneInfo *info, Language language, IExTextGetter *getter) {
    PictOamPair oam = textRender_pictogramOamBuffers;
    s32 targetIndex;
    s32 bufferIndex;
    s32 argIndex;

    Knife_Message_CleanupTextRenderer();
    if (!messageTextRenderer.initialize(info->poolSize)) {
        return 0;
    }
    exTextState.getter = getter;
    mainPictogramRenderer.assignOam(oam.main + info->pictMainFirst, info->pictMainCount);
    mainPictogramRenderer.setCharInfo(&info->pictMain);
    mainPictogramRenderer.clearAllPictogram();
    subPictogramRenderer.assignOam(oam.sub + info->pictSubFirst, info->pictSubCount);
    subPictogramRenderer.setCharInfo(&info->pictSub);
    subPictogramRenderer.clearAllPictogram();
    Knife_Message_TextRenderer_setMainPictogramRenderer(&messageTextRenderer, &mainPictogramRenderer);
    Knife_Message_TextRenderer_setSubPictogramRenderer(&messageTextRenderer, &subPictogramRenderer);
    for (bufferIndex = 0; bufferIndex < 4; bufferIndex++) {
        messageTextRenderer.setScreenBuffer(info->bgBuffers[bufferIndex], true, bufferIndex);
        messageTextRenderer.setScreenBuffer(info->objBuffers[bufferIndex], false, bufferIndex);
    }
    for (argIndex = 0; argIndex < 4; argIndex++) {
        messageTextRenderer.sceneArgs[argIndex] = info->rendererArgs[argIndex];
    }
    messageTextRenderer.charSpacing = info->charSpacing;
    messageTextRenderer.lineSpacing = info->lineSpacing;
    exTextState.count = info->targetCount;
    exTextState.targets = (RenderTarget *)GlobalAlloc(info->targetCount * sizeof(RenderTarget));
    if (exTextState.targets == NULL) {
        OS_Terminate();
        Knife_Message_CleanupTextRenderer();
        return 0;
    }
    for (targetIndex = 0; targetIndex < exTextState.count; targetIndex++) {
        RenderTarget *target = &exTextState.targets[targetIndex];
        if (target != NULL) {
            Knife_Message_RenderTarget_RenderTarget(target);
        }
        if (!i_InitRenderTarget(targetIndex, &exTextState.targets[targetIndex], info, language)) {
            Knife_Message_CleanupTextRenderer();
            return 0;
        }
    }
    textRenderSceneInfo = info;
    exTextState.language = language;
    return 1;
}

}
}

// Render-target elements occupy 0x68 bytes. The first vtable slot destroys one
// element without freeing the array that owns it.
struct TargetView {
    virtual void destroy();
    u8 fields[0x64];
};
// Finalizes and destroys every render target, frees the array, finalizes the message text renderer and clears the scene
// state.
void Knife_Message_CleanupTextRenderer(void) {
    if (exTextState.targets) {
        for (s32 i = 0; i < exTextState.count; i++) {
            TargetView *target = (TargetView *)exTextState.targets + i;
            Knife_Message_RenderTarget_finalize(target);
            target = (TargetView *)exTextState.targets + i;
            target->destroy();
        }
        GlobalFree(exTextState.targets);
        exTextState.targets = 0;
    }
    exTextState.count = 0;
    messageTextRenderer.finalize();
    textRenderSceneInfo = 0;
    exTextState.language = (Knife::Message::Language)-1;
    exTextState.getter = 0;
}

// RenderTarget::~RenderTarget() (0x020a2dd4): sets the vtable, finalizes and returns the object
void *Knife_Message_RenderTarget_dtor_RenderTarget_0a2dd4(void *self) {
    *(u8 **)self = Knife_Message_RenderTarget_vtable;
    Knife_Message_RenderTarget_finalize(self);
    return self;
}

// Knife_Message_RedrawText (0x020a2df4): stores up to four arguments in the renderer, then renders the message of target
// index, through the text object of the getter when the text is an extended one, otherwise by its text id
s32 Knife_Message_RedrawText(s32 index, const s32 *args) {
    Knife::Message::Text text;
    u32 textId;
    s32 i;

    if (exTextState.targets == 0) {
        return 0;
    }
    if (args != 0) {
        for (i = 0; i < 4; i++) {
            messageTextRenderer.sceneArgs[i] = args[i];
        }
    }
    textId = textRenderSceneInfo->targets[index].textId;
    if (Knife_Message_i_IsExText(textId) && exTextState.getter != 0) {
        text.clear();
        if (!exTextState.getter->getText(&text, textId, exTextState.language)) {
            return 0;
        }
        return messageTextRenderer.renderText(&exTextState.targets[index], &text);
    }
    return messageTextRenderer.renderText(&exTextState.targets[index], textId,
                                    exTextState.language);
}

// RenderTarget::GetRenderTarget(int) (0x020a2efc): the entry of the pool, or NULL while the pool is empty
extern "C" void *Knife_Message_GetRenderTarget(s32 index);
void *Knife_Message_GetRenderTarget(s32 index) {
    Knife::Message::RenderTarget *base = exTextState.targets;

    if (base == NULL) {
        return NULL;
    }
    return base + index;
}

namespace Knife {
namespace Message {

// i_InitRenderTarget(int, RenderTarget*, TextRenderSceneInfo const*, Language) (0x020a2f1c): sets up render target
// number index of the scene (BG or OBJ variant by its kind, main or sub screen by kind < 10), then renders its text, a
// text from the extended text getter when the id is an extended one, otherwise by id. Returns 0 on failure.
s32 i_InitRenderTarget(int index, RenderTarget *target, const TextRenderSceneInfo *info, Language language) {
    RenderTargetDesc *desc = &info->targets[index];
    bool isMain = desc->kind < 10;
    const PaletteSetting *palette;
    Text text;

    if (desc->kind == 4 || desc->kind == 0xe) {
        GXOamAttr *oam = info->oamMain;
        palette = (const PaletteSetting *)info->objPaletteMain;
        if (!isMain) {
            oam = info->oamSub;
            palette = (const PaletteSetting *)info->objPaletteSub;
        }
        if (!target->initialize_forOBJ(desc->area, oam, isMain, desc->charOffset, desc->cellX, desc->cellY, desc->widthCells, desc->heightCells, desc->v28, desc->v2c, desc->v30 != 0, desc->paletteNo, palette)) {
            return 0;
        }
        s16 posY = desc->posY;
        s16 posX = desc->posX;
        target->textStartX = posX;
        target->textStartY = posY;
    } else {
        palette = (const PaletteSetting *)info->bgPaletteMain;
        if (!isMain) {
            palette = (const PaletteSetting *)info->bgPaletteSub;
        }
        if (!target->initialize_forBG(desc->area, isMain, desc->kind % 10, desc->charOffset, desc->cellX, desc->cellY, desc->widthCells, desc->heightCells, desc->paletteNo, palette)) {
            return 0;
        }
        s16 posY = desc->posY;
        s16 posX = desc->posX;
        target->textStartX = posX;
        target->textStartY = posY;
        Knife_Message_RenderTarget_setPictogramOffset(target, desc->v28, desc->v2c);
        Knife_Message_RenderTarget_setPictogramPriority(target, desc->v30);
    }
    if (Knife_Message_i_IsExText(desc->textId) && exTextState.getter != NULL) {
        text.clear();
        if (!exTextState.getter->getText(&text, desc->textId, language)) {
            return 0;
        }
        return messageTextRenderer.renderText(target, &text);
    }
    return messageTextRenderer.renderText(target, desc->textId, language);
}

}
}

// i_IsExText(unsigned long) (0x020a3134): true for the character codes 0x2328 to 0x270f
s32 Knife_Message_i_IsExText(u32 code) {
    if (code >= 0x2328 && code <= 0x270f) {
        return 1;
    }
    return 0;
}

// RenderTarget::~RenderTarget() (0x020a3160): the deleting destructor, as 0x020a2dd4 and then operator delete
void *Knife_Message_RenderTarget_dtor_RenderTarget_0a3160(void *self) {
    *(u8 **)self = Knife_Message_RenderTarget_vtable;
    Knife_Message_RenderTarget_finalize(self);
    operator delete(self);
    return self;
}

// Knife_Message_destroyPictogramRenderers (name invented): the static destructor of the two pictogram renderers (main and
// sub, at mainPictogramRenderer)
void Knife_Message_destroyPictogramRenderers(void) {
    __cxa_vec_cleanup(&mainPictogramRenderer, 2, 0x208, (void *)Knife_Message_PictogramRenderer_noop);
}
