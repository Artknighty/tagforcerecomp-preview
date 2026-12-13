/* Shared declarations of the liblabo swaps: the Labo debug menu (scene 9), a developer menu left in the game that normal play never opens.
 * It lists eight sub-screens that live in other modules (Password Machine, Rental, Card Convert Machine, Card Album, List of Duelists,
 * Duel Ranking, Forbidden/Limited Card List, Tutorial) and a voice test ("Japanese Only") that plays the duelists' voice clips and music.
 * Each swaps file in this folder replaces generated game functions with readable C++ (docs/DECOMP.md). */
#pragma once
#include "../common/swap.h"
#include "../common/ehsys.h"
#include <stdint.h>

#define MODULE "liblabo"
namespace nid = ehsys::nid;

namespace liblabo {

constexpr uint32_t kBase = 0x08efca00;
constexpr uint32_t off(uint32_t addr) { return addr - kBase; }

/* The module's functions, by address. Each one is a Swap (callLocal(fn::X) runs the same code as the hook). */
namespace fn {
constexpr uint32_t ModuleStart = off(0x08efca00);
constexpr uint32_t Main = off(0x08efca34);
constexpr uint32_t Exit = off(0x08efd2c4);
constexpr uint32_t Draw = off(0x08efd2cc);
constexpr uint32_t DrawExit = off(0x08efd354);
constexpr uint32_t DrawMenu = off(0x08efd35c);
constexpr uint32_t OnModuleLoaded = off(0x08efd4a8);
constexpr uint32_t LoadVoiceTest = off(0x08efd4d0);
constexpr uint32_t PlayCharacterMusic = off(0x08efd534);
constexpr uint32_t VoiceTestInput = off(0x08efd62c);
constexpr uint32_t DrawCharacterName = off(0x08efd9fc);
constexpr uint32_t DrawVoiceLine = off(0x08efdc48);
constexpr uint32_t DrawVoiceTest = off(0x08efdd78);
}  // namespace fn

constexpr uint32_t kLaboScene = 9;
constexpr uint32_t kBlack = 0xFF000000u;
constexpr uint32_t kFadeFrames = 16;
constexpr uint32_t kConfirmButton = 0, kCancelButton = 1;   /* GetButtonMask(which): the confirm / cancel button of the game's region */
constexpr uint32_t kButtonTriangle = 0x1000, kButtonL = 0x100, kButtonR = 0x200;
constexpr uint32_t kButtonUp = 0x10, kButtonRight = 0x20, kButtonDown = 0x40, kButtonLeft = 0x80;

/* ---- the menu's state (module data) ---- */
enum LaboStep : uint32_t {
    kStepIdle = 0,         /* waits (a sub-screen module is being loaded) */
    kStepMenu = 1,         /* the list of entries */
    kStepFirstScreen = 2,  /* 2..9: the sub-screen of menu entry (step - 2) runs */
    kStepLastScreen = 9,
    kStepVoiceTest = 10,
    kStepClosing = 11,     /* waits for the fade out, then leaves the scene */
    kStepCount = 12,       /* any other value just waits */
};
enum LoadPhase : uint32_t {
    kLoadNone = 0,     /* the sub-screen module is still loading */
    kLoadReady = 1,    /* loaded and started: open the screen */
    kLoadRunning = 2,  /* the screen runs, one step per frame */
};
struct LaboState {
    uint32_t step;       /* +0x00 LaboStep */
    uint32_t load;       /* +0x04 LoadPhase */
    int32_t cursor;      /* +0x08 menu entry 0..8 */
    int32_t moduleId;    /* +0x0C kernel id of the loaded sub-screen module, 0 when none */
    uint32_t unused[3];  /* cleared with the rest at start */
};
static_assert(sizeof(LaboState) == 28, "LaboState layout");
constexpr uint32_t kLaboState = 0x09003034;

constexpr int32_t kMenuEntries = 9;
constexpr int32_t kVoiceTestEntry = 8;           /* "Japanese Only": the voice test, part of this module */
constexpr uint32_t kSubScreenFiles = 0x08F01CD0;  /* 32-byte module file names, one per menu entry */
constexpr uint32_t kSubScreenFileStride = 32;
constexpr uint32_t kDrawTable = 0x08F01DF0;      /* draw function for each LaboStep, 0 = a black screen */
constexpr uint32_t kMenuLabels = 0x08F01E20;      /* 64-byte labels, one per menu entry */
constexpr uint32_t kMenuLabelStride = 64;
constexpr uint32_t kMenuTitle = 0x08F02060;       /* "Labo Debug Menu" */
constexpr uint32_t kMenuCursor = 0x08F02070;      /* the mark in front of the chosen entry */
constexpr uint32_t kScriptData = 0x08F03010;      /* handed to RegisterScript */
constexpr uint32_t kMenuBackground = 0xFF404000u;
constexpr uint32_t kModuleQueueKind = 2, kModuleStartArgumentBytes = 4;

/* ---- the voice test (module data) ---- */
enum VoiceRow : uint16_t { kRowCharacter = 0, kRowVariant = 1, kRowPack = 2, kRowVoice = 3, kRowCount = 4 };
struct VoiceTest {
    uint16_t row;           /* +0x00 the row the cursor is on (VoiceRow) */
    uint16_t value[4];      /* +0x02 the value of each row: character, variant, pack, voice */
    uint16_t unused[3];
    uint32_t archive;       /* +0x10 the loaded labo/voicetest.ehp */
};
static_assert(sizeof(VoiceTest) == 20, "VoiceTest layout");
constexpr uint32_t kVoiceTest = 0x09003020;

constexpr uint32_t kVoiceTestBuffer = 0x08F03020;  /* where labo/voicetest.ehp is read to */
constexpr uint32_t kVoiceTestFile = 0x08F02074;    /* "labo/voicetest.ehp" */
constexpr uint32_t kVoiceTestDevice = 3;
constexpr uint32_t kMusicTable = 0x08F02088;       /* 6-byte rows, the first u16 is a music id */
constexpr uint32_t kMusicTableStride = 6;
constexpr uint32_t kCharacterMusic = 0x08F021A4;   /* [character][variant] u16 row of kMusicTable, 0 = none */
constexpr uint32_t kRowFormats = 0x08F022D8;       /* format string of each row's line */
constexpr uint32_t kPackNames = 0x08F02304;        /* name of each pack value */
constexpr uint32_t kExtraNameFormats = 0x08F02370; /* name format for the extra voice sets, one per group of five */
constexpr uint32_t kVoiceNames = 0x08F02BE4;       /* name of each voice of a story character */
constexpr uint32_t kExtraVoiceNames = 0x08F02E24;  /* name of each voice of an extra voice set */
constexpr uint32_t kLanguageLetters = 0x08F02EF8;  /* one letter per system language, for the words table's file name */
constexpr uint32_t kVoiceIdTableName = 0x08F02F88; /* "chr%03d%02d_voiceidchgtbl.bin" */
constexpr uint32_t kWordsTableName = 0x08F02FA8;   /* "chr%03d%02d_wordstbl_%c.bin" */
constexpr uint32_t kLineNumberFormat = 0x08F02FC4;
constexpr uint32_t kVoiceTestCursor = 0x08F02FD0;
constexpr uint32_t kVoiceTestHelp = 0x08F02FD4;

/* Character values of the voice test: below 2 nothing is shown; 50 and up are extra voice sets with their own sound ids and names. */
constexpr uint16_t kFirstCharacter = 2, kFirstExtraVoiceSet = 50;
constexpr uint16_t kCharacterCount = 83, kVariantCount = 3, kPackCount = 3, kVoiceCount = 144, kExtraVoiceCount = 53;

inline LaboState &state(SwapCtx &x) { return x.at<LaboState>(kLaboState); }
inline VoiceTest &voiceTest(SwapCtx &x) { return x.at<VoiceTest>(kVoiceTest); }
inline void touch(Regions &r, uint32_t addr, uint32_t len) { r.emplace_back(addr, len); }

}  // namespace liblabo
