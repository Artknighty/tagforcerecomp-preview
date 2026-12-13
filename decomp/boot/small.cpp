/* BOOT swaps: small one-line functions from all over the engine: fixed answers, empty steps, one field read or stored
 * (see small.h, README.md). Each leaves r2 as the game's code does. */
#include "small.h"

#define MODULE "BOOT"
using namespace boot;

namespace {
void regions_store(SwapCtx &x, Regions &out) { out.push_back({x.arg(0), 0x80}); }
}  // namespace

/* answers a fixed number */
#define ANSWER(Name, function, value)                                                                                    \
    static void swap_##Name(SwapCtx &x) { x.ret(value); }                                                                \
    static SwapReg reg_##Name({"BOOT." #Name, MODULE, function, swap_##Name, false, nullptr});
/* does nothing (r2 untouched) */
#define NOTHING(Name, function)                                                                                          \
    static void swap_##Name(SwapCtx &) {}                                                                                \
    static SwapReg reg_##Name({"BOOT." #Name, MODULE, function, swap_##Name, false, nullptr});
/* answers the word at a field of the object given */
#define FIELD(Name, function, offset)                                                                                    \
    static void swap_##Name(SwapCtx &x) { x.ret(x.at<uint32_t>(x.arg(0) + (offset))); }                                  \
    static SwapReg reg_##Name({"BOOT." #Name, MODULE, function, swap_##Name, false, nullptr});
/* stores the second argument in a field of the object given (r2 untouched) */
#define STORE(Name, function, offset)                                                                                    \
    static void swap_##Name(SwapCtx &x) { x.at<uint32_t>(x.arg(0) + (offset)) = x.arg(1); }                              \
    static SwapReg reg_##Name({"BOOT." #Name, MODULE, function, swap_##Name, false, regions_store});

ANSWER(IsTerminal, fn::IsTerminal, 1)                    /* 088048F0: the C library's "is this a terminal": always yes */
ANSWER(MathErrorHandler, fn::MathErrorHandler, 0)        /* 08809BAC: the maths error handler: 0, use the default answer */
ANSWER(ScanReadEnd, fn::ScanReadEnd, 0)                  /* 08810D14: reading more for text scanning: nothing more (0) */
NOTHING(Empty08818E64, fn::Empty08818E64)                /* 08818E64, 08818E6C: empty steps */
NOTHING(Empty08818E6C, fn::Empty08818E6C)
ANSWER(ScriptCommandNothing, fn::ScriptCommandNothing, 0) /* 088231B4: a script command that does nothing */
ANSWER(FileStubStart, fn::FileStubStart, 1)              /* 0882AA90: a file system's start that has nothing to do: 1 */
FIELD(ModelAnimationIndex, fn::ModelAnimationIndex, 28)  /* 0882C758: a model's current animation (+28) */
STORE(ModelSetMask, fn::ModelSetMask, 100)               /* 0882CC94 / 0882CC9C: a model's mask (+100) */
FIELD(ModelGetMask, fn::ModelGetMask, 100)
FIELD(ScriptGetWord28, fn::ScriptGetWord28, 28)          /* 0882F914: a script object's word at +28 */
STORE(ScriptAttach, fn::ScriptAttach, 56)                /* 0882F91C: attaches something to a script object (+56) */
NOTHING(ScriptNothing, fn::ScriptNothing)                /* 088309D0: an empty script step */
ANSWER(SystemSaveSize, fn::SystemSaveSize, 0xFCA8)       /* 0883D70C: the size of the system save data (64,680 bytes) */
NOTHING(ScreenStepNothing, fn::ScreenStepNothing)        /* 08840374 / 0884037C: a screen's empty update and leave steps */
NOTHING(ScreenLeaveNothing, fn::ScreenLeaveNothing)
ANSWER(RegionCode, fn::RegionCode, 6)                    /* 08840384: the game's region code (6 in this European copy) */
ANSWER(TextAnswerZero, fn::TextAnswerZero, 0)            /* 088416A8: a text formatting step that answers 0 */
ANSWER(MovieReaderStop, fn::MovieReaderStop, 0)          /* 0884E748: stopping the movie file reader: nothing to do (0) */
FIELD(MovieReaderState, fn::MovieReaderState, 4)         /* 0884E750: the movie file reader's state (+4) */
FIELD(MovieSoundCount, fn::MovieSoundCount, 20)          /* 0885023C: a movie's sound count (+20) */
FIELD(MoviePictureCount, fn::MoviePictureCount, 24)      /* 088513C4: a movie's picture count (+24) */
FIELD(MoviePictureState, fn::MoviePictureState, 32)      /* 08851428: a movie's picture state (+32) */

/* 08819C10 (a float): its absolute value (the sign bit cleared), in f0 */
static void swap_FloatAbs(SwapCtx &x) { x.c->f[0].u = x.c->f[12].u & 0x7FFFFFFF; }
static SwapReg reg_FloatAbs({"BOOT.FloatAbs", MODULE, fn::FloatAbs, swap_FloatAbs, false, nullptr});

/* 0885C10C (sound handle): releases it: its "in use" byte (+10) is cleared */
static void swap_SoundHandleRelease(SwapCtx &x) { x.at<uint8_t>(x.arg(0) + 10) = 0; }
static SwapReg reg_SoundHandleRelease({"BOOT.SoundHandleRelease", MODULE, fn::SoundHandleRelease, swap_SoundHandleRelease, false, regions_store});
