#include "engine/functions.h"
#include "knife/message/setuprt.h"
#include "knife/message/rtinfo.h"
#include "knife/message/textrender.h"
#include "knife/message/rendertarget_api.h"
#include "global.h"
#include "sdk/runtime/cxx_exception.h"
#include "knife/message/initrt.h"
#include "knife/message/pictogram.h"
#include "knife/message/textrender_lifecycle.h"
#include "knife/placement_new.h"

using namespace Knife::Message;

// Text rendering of a scene: sets up and cleans up the message text renderer and its render targets from a
// TextRenderSceneInfo, redraws a target and tells the extended text ids apart.

const TextRenderSceneInfo *textRenderSceneInfo = NULL; // the scene set up by SetupTextRenderer

inline RenderTarget::~RenderTarget() {
    finalize();
}

// Resets the text renderer, sets up the pictogram renderers, screen buffers and text arguments from the scene info and
// creates one render target per entry, rendering its text. Returns 0 on failure.
s32 Knife::Message::SetupTextRenderer(const TextRenderSceneInfo *info, Language language, IExTextGetter *getter) {
    GXOamAttr *oam[2] = {(GXOamAttr *)0x07000000, (GXOamAttr *)0x07000400}; // main and sub screen
    s32 targetIndex;
    s32 bufferIndex;
    s32 argIndex;

    Knife_Message_CleanupTextRenderer();
    if (!messageTextRenderer.initialize(info->poolSize)) {
        return 0;
    }
    exTextState.getter = getter;
    mainPictogramRenderer.assignOam(oam[0] + info->pictMainFirst, info->pictMainCount);
    mainPictogramRenderer.setCharInfo(&info->pictMain);
    mainPictogramRenderer.clearAllPictogram();
    subPictogramRenderer.assignOam(oam[1] + info->pictSubFirst, info->pictSubCount);
    subPictogramRenderer.setCharInfo(&info->pictSub);
    subPictogramRenderer.clearAllPictogram();
    messageTextRenderer.setMainPictogramRenderer(&mainPictogramRenderer);
    messageTextRenderer.setSubPictogramRenderer(&subPictogramRenderer);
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
            ::new (target) RenderTarget;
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

// Finalizes and destroys every render target, frees the array, finalizes the message text renderer and clears the scene
// state.
void Knife_Message_CleanupTextRenderer(void) {
    if (exTextState.targets) {
        for (s32 i = 0; i < exTextState.count; i++) {
            exTextState.targets[i].finalize();
            exTextState.targets[i].~RenderTarget();
        }
        GlobalFree(exTextState.targets);
        exTextState.targets = 0;
    }
    exTextState.count = 0;
    messageTextRenderer.finalize();
    textRenderSceneInfo = 0;
    exTextState.language = (Language)-1;
    exTextState.getter = 0;
}

// Knife_Message_RedrawText (0x020a2df4): stores up to four arguments in the renderer, then renders the message of
// target index, through the text object of the getter when the text is an extended one, otherwise by its text id
s32 Knife_Message_RedrawText(s32 index, const s32 *args) {
    Text text;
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
    RenderTarget *base = exTextState.targets;

    if (base == NULL) {
        return NULL;
    }
    return base + index;
}

// i_InitRenderTarget(int, RenderTarget*, TextRenderSceneInfo const*, Language) (0x020a2f1c): sets up render target
// number index of the scene (BG or OBJ variant by its kind, main or sub screen by kind < 10), then renders its text, a
// text from the extended text getter when the id is an extended one, otherwise by id. Returns 0 on failure.
s32 Knife::Message::i_InitRenderTarget(int index, RenderTarget *target, const TextRenderSceneInfo *info, Language language) {
    const RenderTargetDesc *desc = &info->targets[index];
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
        target->setPictogramOffset(desc->v28, desc->v2c);
        target->setPictogramPriority(desc->v30);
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

// i_IsExText(unsigned long) (0x020a3134): true for the character codes 0x2328 to 0x270f
s32 Knife_Message_i_IsExText(u32 code) {
    if (code >= 0x2328 && code <= 0x270f) {
        return 1;
    }
    return 0;
}

// Knife_Message_destroyPictogramRenderers (name invented): the static destructor of the two pictogram renderers (main
// and sub, at mainPictogramRenderer)
void Knife_Message_destroyPictogramRenderers(void) {
    __cxa_vec_cleanup(&mainPictogramRenderer, 2, 0x208, (void *)_ZN5Knife7Message17PictogramRendererD1Ev);
}
