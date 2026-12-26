#include "knife/message/textreader.h"
#include "knife/message/textreader_readparam.h"
#include "knife/message/text_tokenizer.h"

void Knife_Message_TextReader_readTag(KnifeTextReader *reader, Knife::Message::TextTokenizer *listener) {
    KnifeTextReaderTagParam param[4];
    param[0].text.clear();
    param[1].text.clear();
    param[2].text.clear();
    param[3].text.clear();
    if ((u32)reader->paramPtr & 1) ++reader->paramPtr;
    u32 tag = Knife_Message_TextReader_readParam_U16(reader);
    if (reader->error) return;
    s32 format;
    if (tag >= 20) format = -1;
    else format = textReader_tagParamFormatTable[tag];
    Knife_Message_TextReader_readParams(reader, format, param);
    if (reader->error) return;
    switch (tag) {
    case 0: reader->terminated = 1; return;
    case 1:
        if (reader->insideRuby) { reader->error = 1; return; }
        listener->onReadNewLine(); return;
    case 2: listener->onReadWaitTag(param[0].value); return;
    case 3: listener->onReadAutoTag(param[0].value); return;
    case 4: listener->onReadSyncTag(); return;
    case 5: listener->onReadNextTag(param[0].value); return;
    case 6: listener->onReadSelectTag(); return;
    case 7: listener->onReadTextSETag((Knife::Message::Voice)param[0].value); return;
    case 8: listener->onReadPictTag((Knife::Message::Pictogram)param[0].value); return;
    case 9: listener->onReadValueTag(param[0].value); return;
    case 10: listener->onReadButtonTag((Knife::Message::Button)param[0].value); return;
    case 11: listener->onReadBlankTag(param[0].value); return;
    case 12: listener->onReadPlayerNameTag(param[0].value); return;
    case 13: listener->onReadSPSwitchTag(param[0].value, &param[1].text, &param[2].text); return;
    case 14: listener->onReadCenterTag(); return;
    case 15: listener->onReadRightTag(); return;
    case 16: listener->onReadSizeTag(param[0].value); return;
    case 17: listener->onReadColorTag((Knife::Message::ColorType)param[0].value); return;
    case 18: reader->insideRuby = 1; listener->onReadRubyBeginTag(&param[0].text); return;
    case 19: listener->onReadRubyEndTag(); reader->insideRuby = 0; return;
    default: reader->error = 1; listener->onReadError(); return;
    }
}
