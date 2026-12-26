#ifndef KNIFE_MESSAGE_TEXTTAGS_H
#define KNIFE_MESSAGE_TEXTTAGS_H

#include "types.h"
#include "knife/message/text_tokenizer.h"

// Declarations used by the TextTokenizer tag handlers (src/wip/D/texttags*.cpp and the parked attempts in scratch/agentD/nonmatching).

extern "C" {
extern char Knife_Message_SelectTagToken_vtable[];   // SelectTagToken vtable (4 bytes)
extern char Knife_Message_WaitTagToken_vtable[];   // WaitTagToken vtable
extern char Knife_Message_AutoTagToken_vtable[];   // AutoTagToken vtable
extern char Knife_Message_SyncTagToken_vtable[];   // SyncTagToken vtable (4 bytes)
extern char Knife_Message_NextTagToken_vtable[];   // NextTagToken vtable
extern char Knife_Message_TextSETagToken_vtable[];   // TextSETagToken vtable
extern char Knife_Message_PictTagToken_vtable[];   // PictTagToken vtable
extern char Knife_Message_ButtonTagToken_vtable[];   // ButtonTagToken vtable
extern char Knife_Message_BlankTagToken_vtable[];   // BlankTagToken vtable
extern char Knife_Message_CenterTagToken_vtable[];   // CenterTagToken vtable (4 bytes)
extern char Knife_Message_RightTagToken_vtable[];   // RightTagToken vtable (4 bytes)
extern char Knife_Message_SizeTagToken_vtable[];   // SizeTagToken vtable
extern char Knife_Message_ColorTagToken_vtable[];   // ColorTagToken vtable
extern char Knife_Message_RubyBeginTagToken_vtable[];   // RubyBeginTagToken vtable (16 bytes)
extern char Knife_Message_RubyEndTagToken_vtable[];   // RubyEndTagToken vtable (4 bytes)

// Message formatting (0x0208fd50, message_localize.cpp; plain name in symbols.txt, so C linkage)
u32 Knife_Message_localizeValue(void *out, u32 outSize, const Knife::Message::ICharacterEncodingScheme *ces,
                                Knife::Message::Language language, s32 value);
void *Knife_Message_getCESObject_021770b4(void); // ces.cpp (0x0208fc6c)
void *Knife_Message_getCESObject_021770b8(void); // ces.cpp, the UTF-32 scheme
s32 Knife_Message_getGroupSeparator(s32 language, s32 value); // message_localize.cpp (0x0208ff18)
s32 Knife_Message_getGroupSize(s32 language, s32 value);      // message_localize.cpp (0x0208ffb4)
void Knife_Message_TextReader_cancel(void *self);   // 0x020a25f8: TextReader::cancel (plain name, self first)
BOOL Knife_Message_TextTokenizer_duplicateText(void *self, Knife::Message::Text *dst, const Knife::Message::Text *src); // 0x0208f2a8
}

namespace Knife {
namespace Message {

// Knife::Message::IAppInfoGetter: the application's info. Slot 0 gives the number for a value tag, slot 1 fills a text
// for the player name tag. Declared here without a definition, so no vtable is emitted.
class IAppInfoGetter {
public:
    virtual s32 slot0(s32 value) const;
    virtual void slot1(s32 value, Text *text) const;
};

// Singular or plural form of a number in a language (0x0208fea4, message_localize.cpp): 0 singular, 1 plural
s32 getGrammaticalNumber(Language language, int value);

}
}

#endif
