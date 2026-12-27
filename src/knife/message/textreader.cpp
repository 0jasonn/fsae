#include "engine/functions.h"
#include "global.h"
#include "knife/message/textreader.h"
#include "knife/message/text_tokenizer.h"
#include "knife/message/textreader_readparam.h"
#include "knife/message/message_classes.h"
#include "knife/message/textreader_param.h"

// TextReader: reads a message text and passes the plain runs and the tags, with their parameters, to a listener (the
// TextTokenizer). The name of the constructor is provisional.

// TextReader::TextReader() (0x020a23bc): sets the vtable, clears the text at +0x0c and resets the reader
extern "C" void *Knife_Message_TextReader_TextReader(void *self);
void *Knife_Message_TextReader_TextReader(void *self) {
    *(void **)self = Knife_Message_TextReader_vtable;
    ((Knife::Message::Text *)((u8 *)self + 0x0c))->clear();
    Knife_Message_TextReader_cleanup(self);
    return self;
}

// TextReader::~TextReader() (0x020a23e8): sets the vtable, cleans up and returns the object
extern "C" void *Knife_Message_TextReader_dtor_TextReader_0a23e8(void *self);
void *Knife_Message_TextReader_dtor_TextReader_0a23e8(void *self) {
    KnifeTextReader *reader = (KnifeTextReader *)self;

    reader->vtbl = Knife_Message_TextReader_vtable;
    Knife_Message_TextReader_cleanup(reader);
    return reader;
}

// TextReader::~TextReader() (0x020a2408): the deleting destructor, as 0x020a23e8 and then operator delete
void *Knife_Message_TextReader_dtor_TextReader_0a2408(void *self) {
    KnifeTextReader *reader = (KnifeTextReader *)self;

    reader->vtbl = Knife_Message_TextReader_vtable;
    Knife_Message_TextReader_cleanup(reader);
    operator delete(reader);
    return reader;
}

// Reads a text: plain runs and tags (introduced by the character 0x7f) are passed to the listener. Returns the number
// of bytes consumed, or 0 if nothing was read or the read was ended early.
extern "C" BOOL Knife_Message_TextReader_readData(void *self, const Knife::Message::Text *text, void *listener) {
    KnifeTextReader *reader = (KnifeTextReader *)self;
    Knife::Message::TextTokenizer *tokenizer = (Knife::Message::TextTokenizer *)listener;
    Knife::Message::Text *remaining = (Knife::Message::Text *)&reader->remaining;
    Knife::Message::Text source;
    Knife::Message::Text word;
    u32 consumed;
    u32 ch;
    s32 result = 0;

    if (reader->reading != 0 || text == NULL || tokenizer == NULL) {
        return 0;
    }
    Knife_Message_TextReader_cleanup(self);
    source.data = remaining->data = text->data;
    reader->reading = 1;
    source.size = remaining->size = text->size;
    remaining->ces = text->ces;
    word.set(remaining->ces, NULL, 0);
    tokenizer->onBegin((Knife::Message::TextReader *)self, text);
    while (reader->terminated == 0 && reader->cancelled == 0 && remaining->size != 0) {
        ch = remaining->readFirstCharacter(&consumed);
        if (ch == 0) {
            break;
        }
        if (ch == 0x7f) {
            remaining->data = (u8 *)remaining->data + consumed;
            remaining->size -= consumed;
            if (word.data != NULL && word.size != 0) {
                tokenizer->onReadPlainText(&word);
                word.data = NULL;
                word.size = 0;
            }
            Knife_Message_TextReader_readTag(reader, tokenizer);
            if (reader->error != 0) {
                break;
            }
        } else {
            if (word.data == NULL) {
                word.data = remaining->data;
                word.size = 0;
            }
            remaining->data = (u8 *)remaining->data + consumed;
            remaining->size -= consumed;
            word.size += consumed;
        }
    }
    // The flags are passed on as they are stored (bool parameters).
    tokenizer->onEnd(*(bool *)&reader->error, *(bool *)&reader->cancelled);
    result = (u8 *)remaining->data - *(u8 **)&source.data;
    if (reader->error != 0) {
        result = 0;
    }
    Knife_Message_TextReader_cleanup(self);
    return result;
}

// TextReader::cancel() (0x020a25f8): asks the read to end, once it is in progress
void Knife_Message_TextReader_cancel(void *self) {
    KnifeTextReader *reader = (KnifeTextReader *)self;

    if (reader->reading != 0) {
        reader->cancelled = 1;
    }
}

// TextReader::cleanup() (0x020a260c): clears the read state
void Knife_Message_TextReader_cleanup(void *self) {
    KnifeTextReader *reader = (KnifeTextReader *)self;

    reader->terminated = 0;
    reader->error = 0;
    reader->reading = 0;
    reader->cancelled = 0;
    reader->insideRuby = 0;
    reader->remaining = 0;
    reader->paramPtr = NULL;
    reader->paramPos = 0;
}

// Reads the tag that follows the 0x7f marker (a 16-bit tag number and its parameters) and passes it to the listener; an
// unknown tag, or a new line inside ruby text, sets the error flag.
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

// TextReader::readParams(TagFormat, TextReader::Param*) (0x020a2978): reads the parameters of a tag as the format
// asks (0: none, 1: a u16, 2: a text, 3: a u16 and two texts); any other format sets the error flag at +5
extern "C" void Knife_Message_TextReader_readParams(void *self, s32 format, KnifeTextReaderTagParam *params) {
    switch (format) {
    case 0:
        break;
    case 1:
        params[0].value = Knife_Message_TextReader_readParam_U16(self);
        break;
    case 2:
        Knife_Message_TextReader_readParam_Str(self, &params[0].text);
        break;
    case 3:
        params[0].value = Knife_Message_TextReader_readParam_U16(self);
        Knife_Message_TextReader_readParam_Str(self, &params[1].text);
        Knife_Message_TextReader_readParam_Str(self, &params[2].text);
        break;
    default:
        ((KnifeTextReader *)self)->error = 1;
        break;
    }
}

// TextReader::readParam_U16() (0x020a29e8): reads the next 16-bit parameter, or 0 and the error flag once none is left
extern "C" u16 Knife_Message_TextReader_readParam_U16(void *a) {
    KnifeTextReader *reader = (KnifeTextReader *)a;
    u16 value;

    if ((u32)reader->paramPos < 2 || reader->error != 0) {
        reader->error = 1;
        return 0;
    }
    value = *(u16 *)reader->paramPtr;
    reader->paramPtr += 2;
    reader->paramPos = reader->paramPos + 2;
    return value;
}

// TextReader::readParam_Str(Text*) (0x020a2a2c): the text is the CES of the reader and the bytes from the parameter
// pointer. The reader embeds a Text at +0x0c (ces, data at +0x10 = paramPtr, size at +0x14 = paramPos); the characters
// are read through Text::readFirstCharacterAndStep. Code 0x7f ends the parameter, a zero code ends the text.
void Knife_Message_TextReader_readParam_Str(void *self, void *out) {
    KnifeTextReader *reader = (KnifeTextReader *)self;
    Knife::Message::Text *text = (Knife::Message::Text *)out;
    Knife::Message::Text *source = (Knife::Message::Text *)&reader->remaining;
    u32 length;
    u32 code;

    if (reader->error != 0) {
        text->ces = NULL;
        text->data = NULL;
        text->size = 0;
        return;
    }
    text->ces = (Knife::Message::ICharacterEncodingScheme *)Knife_Message_getCESObject_021770b4();
    text->data = reader->paramPtr;
    text->size = 0;
    for (;;) {
        code = source->readFirstCharacterAndStep(&length);
        if (code == 0x7f) {
            reader->error = 1;
            text->ces = NULL;
            text->data = NULL;
            text->size = 0;
            return;
        }
        if (code != 0) {
            text->size += length;
            continue;
        }
        if (((u32)reader->paramPtr & 1) == 0) {
            return;
        }
        if (reader->paramPos != 0) {
            reader->paramPtr = reader->paramPtr + 1;
            reader->paramPos -= 1;
            return;
        }
        reader->error = 1;
        text->ces = NULL;
        text->data = NULL;
        text->size = 0;
        return;
    }
}
