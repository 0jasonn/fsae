#include "engine/functions.h"
#include "knife/message/pictogram_ctor_api.h"
#include "knife/message/setuprt.h"

// Knife::Message::SetupTextRenderer (0x020a2b14): resets the text renderer, sets up the pictogram OAM buffers, screen buffers and
// scene arguments from the scene info, then allocates and initialises one render target per entry. Returns 0 on failure.
namespace Knife {
namespace Message {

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
