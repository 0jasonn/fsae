#include "global.h"
#include "knife/message/textreader.h"
#include "knife/message/texttags.h"

// TextReader: reads a message text and passes the plain runs and the tags, with their parameters, to a listener (the
// TextTokenizer).

using namespace Knife::Message;

// Parameters of each tag, by tag number
static const s32 textReader_tagParamFormatTable[] = {
    TagFormat_None, TagFormat_None, TagFormat_Number, TagFormat_Number, TagFormat_None,
    TagFormat_Number, TagFormat_None, TagFormat_Number, TagFormat_Number, TagFormat_Number,
    TagFormat_Number, TagFormat_Number, TagFormat_Number, TagFormat_NumberTexts, TagFormat_None,
    TagFormat_None, TagFormat_Number, TagFormat_Number, TagFormat_Text, TagFormat_None,
};

TextReader::TextReader() {
    remaining.clear();
    cleanup();
}

TextReader::~TextReader() {
    cleanup();
}

// Reads a text: plain runs and tags (introduced by the character 0x7f) are passed to the listener. Returns the number
// of bytes consumed, or 0 if nothing was read or the read was ended early.
BOOL TextReader::readData(const Text *text, TextTokenizer *tokenizer) {
    Text source;
    Text word;
    u32 consumed;
    u32 ch;
    s32 result = 0;

    if (reading != 0 || text == NULL || tokenizer == NULL) {
        return 0;
    }
    cleanup();
    source.data = remaining.data = text->data;
    reading = 1;
    source.size = remaining.size = text->size;
    remaining.ces = text->ces;
    word.set(remaining.ces, NULL, 0);
    tokenizer->onBegin(this, text);
    while (terminated == 0 && cancelled == 0 && remaining.size != 0) {
        ch = remaining.readFirstCharacter(&consumed);
        if (ch == 0) {
            break;
        }
        if (ch == 0x7f) {
            remaining.data = (u8 *)remaining.data + consumed;
            remaining.size -= consumed;
            if (word.data != NULL && word.size != 0) {
                tokenizer->onReadPlainText(&word);
                word.data = NULL;
                word.size = 0;
            }
            readTag(tokenizer);
            if (error != 0) {
                break;
            }
        } else {
            if (word.data == NULL) {
                word.data = remaining.data;
                word.size = 0;
            }
            remaining.data = (u8 *)remaining.data + consumed;
            remaining.size -= consumed;
            word.size += consumed;
        }
    }
    // The flags are passed on as they are stored (bool parameters).
    tokenizer->onEnd(*(bool *)&error, *(bool *)&cancelled);
    result = (u8 *)remaining.data - *(u8 **)&source.data;
    if (error != 0) {
        result = 0;
    }
    cleanup();
    return result;
}

// TextReader::cancel() (0x020a25f8): asks the read to end, once it is in progress
void TextReader::cancel(void) {
    if (reading != 0) {
        cancelled = 1;
    }
}

// TextReader::cleanup() (0x020a260c): clears the read state
void TextReader::cleanup(void) {
    terminated = 0;
    error = 0;
    reading = 0;
    cancelled = 0;
    insideRuby = 0;
    remaining.ces = NULL;
    remaining.data = NULL;
    remaining.size = 0;
}

// Reads the tag that follows the 0x7f marker (a 16-bit tag number and its parameters) and passes it to the listener; an
// unknown tag, or a new line inside ruby text, sets the error flag.
void TextReader::readTag(TextTokenizer *listener) {
    Param param[4];
    param[0].text.clear();
    param[1].text.clear();
    param[2].text.clear();
    param[3].text.clear();
    if ((u32)remaining.data & 1) remaining.data = (u8 *)remaining.data + 1;
    u32 tag = readParam_U16();
    if (error) return;
    TagFormat format;
    if (tag >= 20) format = TagFormat_Error;
    else format = (TagFormat)textReader_tagParamFormatTable[tag];
    readParams(format, param);
    if (error) return;
    switch (tag) {
    case 0: terminated = 1; return;
    case 1:
        if (insideRuby) { error = 1; return; }
        listener->onReadNewLine(); return;
    case 2: listener->onReadWaitTag(param[0].value); return;
    case 3: listener->onReadAutoTag(param[0].value); return;
    case 4: listener->onReadSyncTag(); return;
    case 5: listener->onReadNextTag(param[0].value); return;
    case 6: listener->onReadSelectTag(); return;
    case 7: listener->onReadTextSETag((Voice)param[0].value); return;
    case 8: listener->onReadPictTag((Pictogram)param[0].value); return;
    case 9: listener->onReadValueTag(param[0].value); return;
    case 10: listener->onReadButtonTag((Button)param[0].value); return;
    case 11: listener->onReadBlankTag(param[0].value); return;
    case 12: listener->onReadPlayerNameTag(param[0].value); return;
    case 13: listener->onReadSPSwitchTag(param[0].value, &param[1].text, &param[2].text); return;
    case 14: listener->onReadCenterTag(); return;
    case 15: listener->onReadRightTag(); return;
    case 16: listener->onReadSizeTag(param[0].value); return;
    case 17: listener->onReadColorTag((ColorType)param[0].value); return;
    case 18: insideRuby = 1; listener->onReadRubyBeginTag(&param[0].text); return;
    case 19: listener->onReadRubyEndTag(); insideRuby = 0; return;
    default: error = 1; listener->onReadError(); return;
    }
}

// TextReader::readParams(TagFormat, TextReader::Param*) (0x020a2978): reads the parameters of a tag as the format
// asks; any other format sets the error flag
void TextReader::readParams(TagFormat format, Param *params) {
    switch (format) {
    case TagFormat_None:
        break;
    case TagFormat_Number:
        params[0].value = readParam_U16();
        break;
    case TagFormat_Text:
        readParam_Str(&params[0].text);
        break;
    case TagFormat_NumberTexts:
        params[0].value = readParam_U16();
        readParam_Str(&params[1].text);
        readParam_Str(&params[2].text);
        break;
    default:
        error = 1;
        break;
    }
}

// TextReader::readParam_U16() (0x020a29e8): reads the next 16-bit parameter, or 0 and the error flag once none is left
u16 TextReader::readParam_U16(void) {
    u16 value;

    if (remaining.size < 2 || error != 0) {
        error = 1;
        return 0;
    }
    value = *(u16 *)remaining.data;
    remaining.data = (u8 *)remaining.data + 2;
    remaining.size += 2;
    return value;
}

// TextReader::readParam_Str(Text*) (0x020a2a2c): reads a text parameter; text gets the place in the source text and
// the size in bytes. Code 0x7f ends the parameter, a zero code ends the text.
void TextReader::readParam_Str(Text *text) {
    u32 length;
    u32 code;

    if (error != 0) {
        text->ces = NULL;
        text->data = NULL;
        text->size = 0;
        return;
    }
    text->ces = (ICharacterEncodingScheme *)Knife_Message_getCESObject_021770b4();
    text->data = remaining.data;
    text->size = 0;
    for (;;) {
        code = remaining.readFirstCharacterAndStep(&length);
        if (code == 0x7f) {
            error = 1;
            text->ces = NULL;
            text->data = NULL;
            text->size = 0;
            return;
        }
        if (code != 0) {
            text->size += length;
            continue;
        }
        if (((u32)remaining.data & 1) == 0) {
            return;
        }
        if (remaining.size != 0) {
            remaining.data = (u8 *)remaining.data + 1;
            remaining.size -= 1;
            return;
        }
        error = 1;
        text->ces = NULL;
        text->data = NULL;
        text->size = 0;
        return;
    }
}
