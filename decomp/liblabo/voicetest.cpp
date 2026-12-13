/* liblabo swaps: the voice test ("Japanese Only" in the Labo menu). Four rows chosen with up/down and changed with left/right
 * (L = first value, R = last): character, variant, pack and voice. Cross plays the voice clip, triangle the character's music,
 * circle goes back to the menu. The screen shows the values, the character's name and the text of the chosen line. */
#include "labo.h"

using namespace liblabo;

/* FUN_08efd4d0: clears the voice test and reads labo/voicetest.ehp (the line tables) into the module's buffer */
static void swap_LoadVoiceTest(SwapCtx &x) {
    x.callNid(nid::MemSet, kVoiceTest, 0, sizeof(VoiceTest));
    voiceTest(x).archive = kVoiceTestBuffer;
    const uint32_t size = ehsys::FileSize(x, kVoiceTestDevice, kVoiceTestFile);
    x.callNid(nid::ReadWholeFile, kVoiceTestDevice, kVoiceTestFile, voiceTest(x).archive, size);
}
static SwapReg reg_LoadVoiceTest({"liblabo.LoadVoiceTest", MODULE, fn::LoadVoiceTest, swap_LoadVoiceTest});

/* FUN_08efd534: plays the music of the chosen character (variant and pack pick between versions) */
static void swap_PlayCharacterMusic(SwapCtx &x) {
    x.callNidKeepRegs(nid::EndLoadWait);
    const VoiceTest &v = voiceTest(x);
    const uint16_t character = v.value[kRowCharacter], variant = v.value[kRowVariant];
    uint16_t music = 0;
    if (character >= kFirstExtraVoiceSet) {
        music = (uint16_t)((character - kFirstExtraVoiceSet) * 3 + 228);
    } else if (character >= 41) {
        music = (uint16_t)((character - 2) * 3 + 93);
    } else {
        const uint16_t row = x.at<uint16_t>(kCharacterMusic + character * 6 + variant * 2);
        if (row) music = x.at<uint16_t>(kMusicTable + kMusicTableStride * row);
        if (character == 18 && variant == 2) music = 222;
    }
    if (music != 0) x.callNid(nid::StartSoundScene, (uint32_t)music + v.value[kRowPack]);
}
static SwapReg reg_PlayCharacterMusic({"liblabo.PlayCharacterMusic", MODULE, fn::PlayCharacterMusic, swap_PlayCharacterMusic});

/* The sound id of the chosen voice clip, without the voice number. */
static uint32_t voiceSound(const VoiceTest &v) {
    const uint32_t character = v.value[kRowCharacter], variant = v.value[kRowVariant], pack = v.value[kRowPack];
    if (character >= kFirstExtraVoiceSet) return (((character - kFirstExtraVoiceSet) * 3 + pack) * 53 + 19778) & 0xFFFF;
    uint32_t set = character;   /* some variants have their own voice set */
    if (character == 6 && variant == 0) set = 46;
    else if (character == 18 && variant == 0) set = 42;
    else if (character == 18 && variant == 2) set = 45;
    else if (character == 24 && variant == 1) set = 43;
    return (((set - 2) * 3 + pack) * 144 + 338) & 0xFFFF;
}

/* How many values a row has (the last one is count - 1). */
static int32_t rowCount(const VoiceTest &v, uint32_t row) {
    switch (row) {
    case kRowVoice: return v.value[kRowCharacter] < kFirstExtraVoiceSet ? kVoiceCount : kExtraVoiceCount;
    case kRowPack: return kPackCount;
    case kRowVariant: return kVariantCount;
    case kRowCharacter: return kCharacterCount;
    default: return 0;
    }
}

static const ehsys::PadState &pad(SwapCtx &x) { return x.at<ehsys::PadState>(ehsys::GetInput(x)); }

/* FUN_08efd62c: one frame of the voice test's input; 1 when circle closes it. Only the first button found is handled. */
static uint32_t voiceTestInput(SwapCtx &x) {
    VoiceTest &v = voiceTest(x);
    if (pad(x).pressed & (ehsys::GetButtonMask(x, kConfirmButton) & 0xFFFF)) {
        ehsys::PlaySound(x, voiceSound(v) + v.value[kRowVoice]);
        return 0;
    }
    if (pad(x).pressed & (ehsys::GetButtonMask(x, kCancelButton) & 0xFFFF)) return 1;
    uint16_t &value = v.value[v.row];
    if (pad(x).pressed & kButtonTriangle) x.callLocal(fn::PlayCharacterMusic);
    else if (pad(x).pressed & kButtonL) value = 0;
    else if (pad(x).pressed & kButtonR) value = (uint16_t)(rowCount(v, v.row) - 1);
    else if (pad(x).pressedOrRepeating & kButtonLeft) { if (value > 0) value--; }
    else if (pad(x).pressedOrRepeating & kButtonRight) { if ((int32_t)value < rowCount(v, v.row) - 1) value++; }
    else if (pad(x).pressedOrRepeating & kButtonUp) v.row = v.row == 0 ? kRowCount - 1 : v.row - 1;
    else if (pad(x).pressedOrRepeating & kButtonDown) v.row = v.row < kRowCount - 1 ? v.row + 1 : 0;
    return 0;
}
static void swap_VoiceTestInput(SwapCtx &x) { x.ret(voiceTestInput(x)); }
static SwapReg reg_VoiceTestInput({"liblabo.VoiceTestInput", MODULE, fn::VoiceTestInput, swap_VoiceTestInput});

/* FUN_08efd9fc: the character's name at the top right. Characters 2..40 (and the variants that have no name of their own) use the
 * game's own name for that character; some variants and the extra voice sets have a name in the module. */
static void swap_DrawCharacterName(SwapCtx &x) {
    const VoiceTest &v = voiceTest(x);
    const int32_t character = v.value[kRowCharacter];
    const uint16_t variant = v.value[kRowVariant];
    if (character < kFirstCharacter) return;
    GuestStack text(x, 1024);
    uint32_t name = 0;   /* a module string to copy, 0 = use the game's name */
    bool own = false;
    if (character == 6) { if (variant == 1) name = 0x08F02F00; }
    else if (character == 18) { if (variant == 1) name = 0x08F02F14; else if (variant == 2) name = 0x08F02F28; }
    else if (character == 24) { if (variant == 1) name = 0x08F02F40; }
    else if (character == 41) name = 0x08F02F54;
    else if (character == 44) name = 0x08F02F60;
    else if (character >= 80) {
        if (character == 80) name = 0x08F02F70;
        else if (character == 81) name = 0x08F02F78;
        else if (character == 82) name = 0x08F02F80;
        else return;
    } else if (character >= kFirstExtraVoiceSet) {
        const int32_t n = character - kFirstExtraVoiceSet;
        x.callNid(nid::FormatString, text.addr(), x.at<uint32_t>(kExtraNameFormats + 4 * (n / 5)), (uint32_t)(n % 5));
        own = true;
    } else if (character >= 41) {
        return;
    }
    if (name) { x.callNid(nid::CopyString, text.addr(), name); own = true; }
    if (own) { x.callNid(nid::PrintText, 197, 10, text.addr()); return; }
    ehsys::DrawText(x, 12608, 640, 18112, x.callNid(nid::GetLanguageText, 0, (uint32_t)character));
}
static SwapReg reg_DrawCharacterName({"liblabo.DrawCharacterName", MODULE, fn::DrawCharacterName, swap_DrawCharacterName});

/* FUN_08efdc48: the chosen line: its number and its text, found through two tables in labo/voicetest.ehp (the voice-id table
 * of the character and variant, and its words table in the system language). Nothing when either table is missing. */
static void swap_DrawVoiceLine(SwapCtx &x) {
    const VoiceTest &v = voiceTest(x);
    const uint32_t character = v.value[kRowCharacter], variant = v.value[kRowVariant];
    GuestStack text(x, 256);
    x.callNid(nid::FormatString, text.addr(), kVoiceIdTableName, character, variant);
    const uint32_t idTable = ehsys::FindTexture(x, v.archive, text.addr(), 0);
    const uint32_t language = ehsys::GetLanguage(x);
    const int32_t letter = x.at<int8_t>(kLanguageLetters + language);
    x.callNid(nid::FormatString, text.addr(), kWordsTableName, character, variant, (uint32_t)letter);
    const uint32_t words = ehsys::FindTexture(x, v.archive, text.addr(), 0);
    if (idTable == 0 || words == 0) return;
    const uint32_t line = x.callNid(nid::VoiceTableRow, character < kFirstExtraVoiceSet, v.value[kRowPack], v.value[kRowVoice], idTable) & 0xFFFF;
    x.callNid(nid::FormatString, text.addr(), kLineNumberFormat, line - 1);
    x.callNid(nid::PrintText, 100, 90, text.addr());
    ehsys::DrawTextBox(x, 3200, 7680, 24320, 8320, ehsys::GetText(x, words, line), 0xFFFFFFFFu);
}
static SwapReg reg_DrawVoiceLine({"liblabo.DrawVoiceLine", MODULE, fn::DrawVoiceLine, swap_DrawVoiceLine});

/* FUN_08efdd78: draw function of the voice test: the cursor, the four rows, the name, the line and the help line */
static void swap_DrawVoiceTest(SwapCtx &x) {
    const VoiceTest &v = voiceTest(x);
    x.callNid(nid::SetTextColor, 0xFFFFFFFFu);
    ehsys::SetFontSize(x, 14, 14);
    x.callNid(nid::PrintText, 80, (uint32_t)(v.row * 20 + 10), kVoiceTestCursor);
    GuestStack text(x, 1024);
    const uint32_t character = v.value[kRowCharacter], pack = v.value[kRowPack], voice = v.value[kRowVoice];
    x.callNid(nid::FormatString, text.addr(), x.at<uint32_t>(kRowFormats + 4 * kRowCharacter), character);
    x.callNid(nid::PrintText, 100, 10, text.addr());
    x.callNid(nid::FormatString, text.addr(), x.at<uint32_t>(kRowFormats + 4 * kRowVariant), v.value[kRowVariant]);
    x.callNid(nid::PrintText, 100, 30, text.addr());
    x.callNid(nid::FormatString, text.addr(), x.at<uint32_t>(kRowFormats + 4 * kRowPack), x.at<uint32_t>(kPackNames + 4 * pack));
    x.callNid(nid::PrintText, 100, 50, text.addr());
    const uint32_t names = character < kFirstExtraVoiceSet ? kVoiceNames : kExtraVoiceNames;
    x.callNid(nid::FormatString, text.addr(), x.at<uint32_t>(kRowFormats + 4 * kRowVoice), voice, x.at<uint32_t>(names + 4 * voice));
    x.callNid(nid::PrintText, 100, 70, text.addr());
    x.callLocal(fn::DrawCharacterName);
    x.callLocal(fn::DrawVoiceLine);
    x.callNid(nid::PrintText, 10, 250, kVoiceTestHelp);
}
static SwapReg reg_DrawVoiceTest({"liblabo.DrawVoiceTest", MODULE, fn::DrawVoiceTest, swap_DrawVoiceTest});
