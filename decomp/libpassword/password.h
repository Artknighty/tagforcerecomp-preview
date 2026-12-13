/* Shared declarations of the libpassword swaps: the Password Machine, the screen where the player types an 8-digit card password on
 * a keypad and, when the password belongs to a card that may be unlocked, gets that card. The module is a library: another module
 * (the story, or the Labo debug menu) calls PasswordStart once, PasswordStep every frame until it returns 1, and registers
 * PasswordDraw as the scene's draw callback. Each swaps file in this folder replaces generated game functions with readable C++
 * (docs/DECOMP.md). */
#pragma once
#include "../common/swap.h"
#include "../common/ehsys.h"
#include <stdint.h>

#define MODULE "libpassword"
namespace nid = ehsys::nid;

namespace libpassword {

constexpr uint32_t kBase = 0x08efca00;
constexpr uint32_t off(uint32_t addr) { return addr - kBase; }

/* The module's functions, by address. Each one is a Swap (callLocal(fn::X) runs the same code as the hook). */
namespace fn {
constexpr uint32_t ModuleStart = off(0x08efca00);
constexpr uint32_t Start = off(0x08efca08);              /* export PasswordStart */
constexpr uint32_t Step = off(0x08efcac0);               /* export PasswordStep */
constexpr uint32_t Unload = off(0x08efcc9c);
constexpr uint32_t ResetResources = off(0x08efcd6c);
constexpr uint32_t LoadStep = off(0x08efcdd0);
constexpr uint32_t RequestPack = off(0x08efcf4c);
constexpr uint32_t GetResource = off(0x08efcffc);
constexpr uint32_t OnPackLoaded = off(0x08efd140);
constexpr uint32_t CompareResources = off(0x08efd1d0);
constexpr uint32_t FindResource = off(0x08efd1e0);
constexpr uint32_t Draw = off(0x08efd244);               /* export PasswordDraw */
constexpr uint32_t DrawBackground = off(0x08efd394);
constexpr uint32_t DrawMessages = off(0x08efd51c);
constexpr uint32_t DrawMonitor = off(0x08efdce8);
constexpr uint32_t DrawKeypad = off(0x08efdd84);
constexpr uint32_t DrawDigits = off(0x08efde08);
constexpr uint32_t DrawCardHelp = off(0x08efded0);
constexpr uint32_t DrawCardPicture = off(0x08efe014);
constexpr uint32_t ResetKeypad = off(0x08efe37c);
constexpr uint32_t RefreshDigits = off(0x08efe3dc);
constexpr uint32_t Intro = off(0x08efe468);
constexpr uint32_t Input = off(0x08efe78c);
constexpr uint32_t Check = off(0x08efee54);
constexpr uint32_t Found = off(0x08eff274);
constexpr uint32_t NotFound = off(0x08eff840);
constexpr uint32_t Quit = off(0x08effbb4);
constexpr uint32_t IsLockedCard = off(0x08effe60);
constexpr uint32_t SetKeyAnimation = off(0x08effec8);
constexpr uint32_t IsKeyAnimationDone = off(0x08efffe0);
constexpr uint32_t SetDigitGlyph = off(0x08f00054);
constexpr uint32_t KeyAt = off(0x08f00118);
constexpr uint32_t SelectKey = off(0x08f0017c);
}  // namespace fn

constexpr uint32_t kBlack = 0xFF000000u, kWhite = 0xFFFFFFFFu;
constexpr uint32_t kFadeFrames = 16;
constexpr uint32_t kConfirmButton = 0, kCancelButton = 1;     /* GetButtonMask(which): the confirm / cancel button of the region */
constexpr uint32_t kButtonsCrossCircle = 0x6000;              /* either face button: skips a message being typed */
constexpr uint32_t kButtonSquare = 0x8000;                    /* deletes the last digit */
constexpr uint32_t kButtonUp = 0x10, kButtonRight = 0x20, kButtonDown = 0x40, kButtonLeft = 0x80;

/* ---- sounds ---- */
constexpr uint32_t kSoundScene = 336;          /* the screen's sound scene, started at start and unloaded at the end */
constexpr uint32_t kMenuLoopChannel = 8;       /* stopped when the screen opens */
constexpr uint32_t kSoundHum = 25214;          /* the machine's hum while the welcome message is typed */
constexpr uint32_t kSoundDigit = 25215, kSoundClear = 25216, kSoundBack = 25217, kSoundEnter = 25218;
constexpr uint32_t kSoundChecking = 25219, kSoundCardName = 25220, kSoundNotFound = 25221, kSoundCardShown = 25222;
constexpr uint32_t kAttractFrames = 600;

/* ---- the screen's state (0x1140 bytes of module memory, cleared by Start) ---- */
enum Scene : uint16_t {
    kSceneLoading = 0,    /* the resources load; then the screen fades in */
    kSceneIntro = 1,      /* the welcome message is typed out */
    kSceneInput = 2,      /* the player types on the keypad */
    kSceneCheck = 3,      /* the digits light up one by one, then the password is looked up */
    kSceneFound = 4,      /* a card: its name, its picture, the help text */
    kSceneNotFound = 5,   /* no card for that password */
    kSceneQuit = 6,       /* "quit?" question */
    kSceneClosing = 7,    /* waits for the fade out */
    kSceneUnload = 8,     /* frees the screen's resources; then Step returns 1 */
    kSceneCount = 9,
};
/* Keypad cursor and key animation (two bytes, packed in nibbles). Rows: 0 = the enter key, 1 = clear / 0 / back, 2..4 = digits 1-9. */
constexpr uint32_t kCursorAnimationMask = 0x0F;   /* byte 0, low nibble: 0 idle, 1 a key press is playing, 3 after a reset */
constexpr uint32_t kCursorColumnShift = 4;        /* byte 0, high nibble: column 0..2 */
constexpr uint32_t kCursorRowMask = 0x0F;         /* byte 1, low nibble: row 0..4 */
enum Key : uint8_t { kKeyClear = 10, kKeyBack = 11, kKeyEnter = 12, kNoKey = 255 };
enum Glyph : uint16_t { kGlyphBlank = 10, kGlyphCursor = 12, kGlyphLit = 13 };   /* digit tube pictures besides 0..9 */
constexpr int32_t kDigitCount = 8;

constexpr uint32_t kTypingSkipped = 0x01;   /* flags: the welcome message has finished once (no more random key flashes) */
constexpr uint32_t kTyping = 0x02;          /* flags: a message is being typed (the text cursor stays lit instead of blinking) */

struct PasswordState {
    uint16_t scene;               /* +0x000 Scene */
    uint16_t step;                /* +0x002 step inside the scene */
    uint8_t cursor[2];            /* +0x004 keypad cursor, see kCursor* */
    uint8_t digitCount;           /* +0x006 low nibble: digits typed so far */
    uint8_t digits[8];            /* +0x007 the typed digits 0..9 */
    uint8_t pad0F;
    uint32_t password;            /* +0x010 the typed number, once checked */
    uint16_t textLength;          /* +0x014 visible characters of the message being typed */
    uint16_t namePosition;        /* +0x016 characters of the card name copied so far */
    uint16_t textShown;           /* +0x018 characters of `text` shown */
    uint16_t text2Shown;          /* +0x01A characters of `text2` shown */
    uint16_t nameShown[0x45];     /* +0x01C the card name as typed out so far (UTF-16) */
    uint16_t nameFull[0x45];      /* +0x0A6 the whole card name line */
    uint16_t text[0x400];         /* +0x130 the message window's text */
    uint16_t text2[0x400];        /* +0x930 the second message (under the card name or the first message) */
    uint16_t cardId;              /* +0x1130 the card the password belongs to */
    uint16_t timer;               /* +0x1132 frames counted by the current step */
    uint8_t flags;                /* +0x1134 kTyping* */
    uint8_t pad1135[3];
    uint32_t heap;                /* +0x1138 the screen's heap (3 MB of module memory) */
    uint32_t cardPictures;        /* +0x113C the card picture cache */
};
static_assert(sizeof(PasswordState) == 0x1140, "PasswordState layout");
constexpr uint32_t kState = 0x09204080;
constexpr uint32_t kPack = 0x092051C0;             /* labo/password.ehp once loaded (just past the state; not cleared by Start) */
constexpr uint32_t kPictureCacheMemory = 0x092051C4;
constexpr uint32_t kPictureCacheBytes = 0xB000;
constexpr uint32_t kHeapMemory = 0x08F04080, kHeapBytes = 0x300000;
constexpr uint32_t kThreadAttribute = 0x4000;

constexpr uint32_t kCursorAddr = kState + 0x04;
constexpr uint32_t kDigitCountAddr = kState + 0x06;
constexpr uint32_t kNameShownAddr = kState + 0x1C;
constexpr uint32_t kNameFullAddr = kState + 0xA6;
constexpr uint32_t kTextAddr = kState + 0x130;
constexpr uint32_t kText2Addr = kState + 0x930;
constexpr uint32_t kTextBytes = 0x800;
constexpr uint32_t kNameShownBytes = 0x8A;

/* ---- loading (one byte of module memory: bit 0 = no file read running, bits 1..7 = load step) ---- */
constexpr uint32_t kLoad = 0x092101D0;
constexpr uint32_t kLoadIdle = 0x01;
constexpr uint32_t kLoadStepShift = 1, kLoadStepMask = 0x7F;

/* ---- the resource table: 17 rows of 16 bytes, sorted by id at start ---- */
struct Resource {
    uint16_t id;        /* +0 */
    uint16_t pad;
    uint32_t data;      /* +4 the file inside the pack once found (or the screen's own copy), 0 before */
    uint32_t name;      /* +8 file name inside the pack; %c = the language letter */
    uint32_t unused;
};
static_assert(sizeof(Resource) == 16, "Resource layout");
constexpr uint32_t kResources = 0x08F03F30;
constexpr int32_t kResourceCount = 17;
enum ResourceId : uint16_t {
    kResBackground = 0x1001, kResMonitor = 0x1002, kResIcon1 = 0x1003, kResIcon3 = 0x1004, kResFrame = 0x1005, kResSpellTrap = 0x1006,
    kResKeypad = 0x1010,          /* the 3x4 keypad animation */
    kResFirstDigit = 0x1011,      /* 0x1011..0x1018: one digit tube each; the screen keeps its own copy of each so they animate apart */
    kResLastDigit = 0x1018,
    kResStatNumbers = 0x1019,
    kResTexts = 0x1020,           /* the screen's text table of the language */
};
constexpr uint32_t kPackFile = 0x08F04040;          /* "labo/password.ehp" */
constexpr uint32_t kPackDevice = 3;
constexpr uint32_t kLanguageLetters = 0x08F04054;   /* one letter per system language for the file names */
constexpr uint32_t kLockedCards = 0x08F0405C;       /* 6 sorted card ids the machine never gives out */
constexpr int32_t kLockedCardCount = 6;

/* Text table rows (kResTexts). */
enum TextRow : uint32_t {
    kTextWelcome = 1, kTextCardNameFormat = 2, kTextFoundFormat = 3, kTextAddedToTrunk = 4,
    kTextHelpLabel1 = 5, kTextHelpLabel2 = 6, kTextHelp1 = 7, kTextHelp2 = 8,
    kTextQuitQuestion = 9, kTextNotFoundFormat = 10, kTextNotFoundHelp = 11, kTextChecking = 12,
};

/* Cards a password may give: ids 4007..6957 that are in the game and not in kLockedCards. */
constexpr int32_t kFirstCard = 4007, kCardEnd = 6958;

/* BOOT's random generator, reseeded so the welcome screen's key flashes are always the same */
constexpr uint32_t kRandomSlot = 0x08903988;
constexpr uint32_t kRandomSeeds = 0x088EC864;   /* 12-byte rows, the first word is the generator's state */
constexpr uint32_t kRandomRowBytes = 12;

/* ---- message window layout (1/64 pixel units where the engine wants them) ---- */
constexpr int32_t kMessageTop = 83;              /* top of the message window, in pixels */
constexpr int32_t kMessageHeight = 151;          /* pixels; texts scroll up by this much when the window is emptied */
constexpr uint32_t kMessageX = 1920, kMessageWidth = 17280, kMessageBoxHeight = 9664;

/* The module's own data, written at the addresses of the copy loaded at kBase; the game also loads the module at 0x091C4600 (in the
 * story), so every use goes through here() to reach the copy that is running. */
inline uint32_t here(SwapCtx &x, uint32_t address) { return x.moved(address, kBase); }
inline PasswordState &state(SwapCtx &x) { return x.at<PasswordState>(here(x, kState)); }
inline Resource &resource(SwapCtx &x, int32_t i) { return x.at<Resource>(here(x, kResources) + sizeof(Resource) * i); }
inline uint8_t &load(SwapCtx &x) { return x.at<uint8_t>(here(x, kLoad)); }
inline uint32_t loadStep(SwapCtx &x) { return (load(x) >> kLoadStepShift) & kLoadStepMask; }
inline void setLoadStep(SwapCtx &x, uint32_t s) { load(x) = (uint8_t)((load(x) & ~(kLoadStepMask << kLoadStepShift)) | ((s & kLoadStepMask) << kLoadStepShift)); }

inline uint32_t cursorAnimation(SwapCtx &x) { return state(x).cursor[0] & kCursorAnimationMask; }
inline uint32_t cursorColumn(SwapCtx &x) { return state(x).cursor[0] >> kCursorColumnShift; }
inline uint32_t cursorRow(SwapCtx &x) { return state(x).cursor[1] & kCursorRowMask; }
inline void setCursorAnimation(SwapCtx &x, uint32_t v) { uint8_t &b = state(x).cursor[0]; b = (uint8_t)((b & 0xF0) | (v & 0x0F)); }
inline void setCursorColumn(SwapCtx &x, uint32_t v) { uint8_t &b = state(x).cursor[0]; b = (uint8_t)((b & 0x0F) | ((v & 0x0F) << 4)); }
inline void setCursorRow(SwapCtx &x, uint32_t v) { uint8_t &b = state(x).cursor[1]; b = (uint8_t)((b & 0xF0) | (v & 0x0F)); }
inline uint32_t digitCount(SwapCtx &x) { return state(x).digitCount & 0x0F; }
inline void setDigitCount(SwapCtx &x, uint32_t v) { uint8_t &b = state(x).digitCount; b = (uint8_t)((b & 0xF0) | (v & 0x0F)); }
inline void setTyping(SwapCtx &x, bool on) { uint8_t &f = state(x).flags; f = (uint8_t)((f & ~kTyping) | (on ? kTyping : 0)); }

/* The key under the cursor. */
inline uint32_t keyUnderCursor(SwapCtx &x) { return x.callLocal(fn::KeyAt, cursorColumn(x), cursorRow(x)) & 0xFF; }
inline uint32_t text(SwapCtx &x, uint32_t row) { return ehsys::GetText(x, x.callLocal(fn::GetResource, kResTexts), row); }
inline void touch(Regions &r, uint32_t addr, uint32_t len) { r.emplace_back(addr, len); }

}  // namespace libpassword
