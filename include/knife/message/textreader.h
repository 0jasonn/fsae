#ifndef KNIFE_MESSAGE_TEXTREADER_H
#define KNIFE_MESSAGE_TEXTREADER_H

#include "knife/message/text_tokenizer.h"

namespace Knife {
namespace Message {

// Parameters that follow a tag
enum TagFormat {
    TagFormat_Error = -1,
    TagFormat_None,        // none
    TagFormat_Number,      // a 16 bit number
    TagFormat_Text,        // a text
    TagFormat_NumberTexts, // a 16 bit number and two texts
};

// Reads a text and passes its plain runs and tags to a listener (Knife::Message::TextReader)
class TextReader {
public:
    // One parameter of a tag: a number or a text
    struct Param {
        s32 value;
        Text text;
    };

    TextReader();
    virtual ~TextReader();
    BOOL readData(const Text *text, TextTokenizer *tokenizer);
    void cancel(void);
    void cleanup(void);
    void readTag(TextTokenizer *listener);
    void readParams(TagFormat format, Param *params);
    u16 readParam_U16(void);
    void readParam_Str(Text *out);

    u8 terminated;  // 0x04: the end tag was read
    u8 error;       // 0x05
    u8 reading;     // 0x06: set while a read is in progress, cancel asks for an end
    u8 cancelled;   // 0x07: set by cancel
    u8 insideRuby;  // 0x08: between the ruby tags
    Text remaining; // 0x0c: the text that is still to be read
};

}
}

#endif
