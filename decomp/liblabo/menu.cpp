/* liblabo swaps: the Labo debug menu itself: module start, the main loop with its steps, the drawing callbacks and the callback of a
 * sub-screen module load. */
#include "labo.h"

using namespace liblabo;

/* module_start: registers Main and Exit with the engine */
static void swap_ModuleStart(SwapCtx &x) {
    x.callNid(nid::RegisterScript, x.addr(fn::Main), x.addr(fn::Exit), kScriptData);
    x.ret(0);
}
static SwapReg reg_ModuleStart({"liblabo.ModuleStart", MODULE, fn::ModuleStart, swap_ModuleStart});

/* FUN_08efd2c4 / FUN_08efd354: the exit function and the draw-exit callback do nothing */
static void swap_Nothing(SwapCtx &) {}
static SwapReg reg_Exit({"liblabo.Exit", MODULE, fn::Exit, swap_Nothing});
static SwapReg reg_DrawExit({"liblabo.DrawExit", MODULE, fn::DrawExit, swap_Nothing});

/* FUN_08efd4a8(unused, moduleId): load-queue callback of a sub-screen module; a positive id means it loaded. Returns nothing, but
 * leaves "was the id positive" in the result register like the original. */
static void swap_OnModuleLoaded(SwapCtx &x) {
    const int32_t moduleId = (int32_t)x.arg(1);
    x.ret(moduleId > 0);
    if (moduleId <= 0) return;
    LaboState &s = state(x);
    s.load = kLoadReady;
    s.moduleId = moduleId;
}
static void regions_OnModuleLoaded(SwapCtx &, Regions &r) { touch(r, kLaboState + 4, 8); }
static SwapReg reg_OnModuleLoaded({"liblabo.OnModuleLoaded", MODULE, fn::OnModuleLoaded, swap_OnModuleLoaded, false, regions_OnModuleLoaded});

/* Clears the screen to one colour (display list 0). */
static void clearScreen(SwapCtx &x, uint32_t colour) {
    uint32_t cursor = ehsys::BeginList(x, 0, 0);
    cursor = ehsys::SetClearColor(x, cursor, colour);
    cursor = ehsys::SetClearDepth(x, cursor, 0);
    cursor = ehsys::SetClearStencil(x, cursor, 0);
    cursor = ehsys::Clear(x, cursor, 0x17);
    ehsys::EndList(x, cursor);
}

/* FUN_08efd2cc: draw callback of the scene: the step's own draw function, or a black screen when it has none. The callback's
 * arguments are passed on unchanged. */
static void swap_Draw(SwapCtx &x) {
    const uint32_t draw = x.at<uint32_t>(kDrawTable + 4 * state(x).step);
    if (draw) { x.callAddr(draw, x.arg(0), x.arg(1), x.arg(2), x.arg(3), x.arg(4), x.arg(5), x.arg(6), x.arg(7)); return; }
    clearScreen(x, kBlack);
}
static SwapReg reg_Draw({"liblabo.Draw", MODULE, fn::Draw, swap_Draw});

/* FUN_08efd35c: the menu: title, a blinking mark at the chosen entry, the nine entries, then the fade overlay */
static void swap_DrawMenu(SwapCtx &x) {
    clearScreen(x, kMenuBackground);
    x.callNid(nid::SetFontLayer, 4);
    ehsys::SetFontSize(x, 20, 20);
    x.callNid(nid::SetTextColor, 0xFFFFFFFFu);
    x.callNid(nid::PrintText, 24, 2, kMenuTitle);
    const uint32_t frame = x.at<uint32_t>(ehsys::FrameCounter(x));
    if ((frame >> 3) & 1) x.callNid(nid::PrintText, 0, (uint32_t)(state(x).cursor * 24 + 48), kMenuCursor);
    for (int32_t i = 0; i < kMenuEntries; i++) x.callNid(nid::PrintText, 24, (uint32_t)(48 + 24 * i), kMenuLabels + kMenuLabelStride * i);
    GuestStack cursor(x, 16);
    x.at<uint32_t>(cursor.addr()) = ehsys::BeginList(x, 4, 0);
    ehsys::DrawFade(x, cursor.addr());
    ehsys::EndList(x, x.at<uint32_t>(cursor.addr()));
}
static SwapReg reg_DrawMenu({"liblabo.DrawMenu", MODULE, fn::DrawMenu, swap_DrawMenu});

/* Back to the menu from a sub-screen or the voice test. */
static void returnToMenu(SwapCtx &x) {
    ehsys::FadeFrom(x, 1, kBlack, kFadeFrames);
    ehsys::SetScreenOverlay(x, false);
    LaboState &s = state(x);
    s.step = kStepMenu;
    s.load = kLoadNone;
    s.moduleId = 0;
}

/* One frame of the menu. Returns false when the module could not be queued: Main then ends. */
static bool menuStep(SwapCtx &x) {
    LaboState &s = state(x);
    const uint32_t input = ehsys::GetInput(x);
    const ehsys::PadState &pad = x.at<ehsys::PadState>(input);
    if (pad.pressed & (ehsys::GetButtonMask(x, kCancelButton) & 0xFFFF)) {
        ehsys::FadeTo(x, 1, kBlack, kFadeFrames);
        s.step = kStepClosing;
        return true;
    }
    if (pad.pressed & (ehsys::GetButtonMask(x, kConfirmButton) & 0xFFFF)) {
        if (s.cursor == kVoiceTestEntry) {
            x.callLocal(fn::LoadVoiceTest);
            s.step = kStepVoiceTest;
            s.load = kLoadRunning;
            return true;
        }
        /* load the entry's module; OnModuleLoaded sets `load` once it is in memory */
        s.step = kStepIdle;
        s.load = kLoadNone;
        ehsys::SetScreenOverlay(x, true);
        if (x.callNid(nid::QueueLoad, kModuleQueueKind, kSubScreenFiles + kSubScreenFileStride * s.cursor, x.addr(fn::OnModuleLoaded), 0) == 0) return false;
        while (s.load == kLoadNone) x.callNidKeepRegs(nid::WaitFrame);
        GuestStack argument(x, 16);
        x.at<uint32_t>(argument.addr()) = 1;
        x.callImport("sceKernelStartModule", (uint32_t)s.moduleId, kModuleStartArgumentBytes, argument.addr(), 0, 0);
        s.step = kStepFirstScreen + s.cursor;
        return true;
    }
    const uint32_t directions = x.at<uint32_t>(input + 36);   /* +36: directions pressed or auto-repeating */
    if (directions & kButtonUp) s.cursor = (s.cursor + kMenuEntries - 1) % kMenuEntries;
    else if (directions & kButtonDown) s.cursor = (s.cursor + 1) % kMenuEntries;
    return true;
}

/* Opens the sub-screen of a step (2..9). Some of the start functions take no arguments; they get the registers as they are. */
static void startSubScreen(SwapCtx &x, uint32_t step) {
    switch (step) {
    case 2: x.callNidKeepRegs(nid::PasswordStart); break;
    case 3: x.callNid(nid::SelectCardStart, 0, 0, 0, 0); break;
    case 4: x.callNidKeepRegs(nid::ConvMachineStart); break;
    case 5: x.callNid(nid::CardAlbumStart, 0, 0); break;
    case 6: x.callNid(nid::StartCharaList, 0, 0); break;
    case 7: x.callNid(nid::DuelRecordStart, 0); break;
    case 8: x.callNid(nid::LimitListStart, 0, 0); break;
    case 9: x.callNid(nid::TutorialListStart, 0, 0); break;
    }
}
/* One frame of a sub-screen; true once it has closed. */
static bool stepSubScreen(SwapCtx &x, uint32_t step) {
    static const uint32_t kStep[8] = {nid::PasswordStep, nid::SelectCardStep, nid::ConvMachineStep, nid::CardAlbumPoll,
                                      nid::CharaListStep, nid::DuelRecordStep, nid::LimitListPoll, nid::TutorialListStep};
    return x.callNidKeepRegs(kStep[step - kStepFirstScreen]) != 0;
}

/* FUN_08efca34: the module's main thread. Sets up the scene, then runs one step per frame until the menu is closed. */
static void swap_Main(SwapCtx &x) {
    ehsys::SetScreenOverlay(x, false);
    x.callNid(nid::SetSceneCallbacks, kLaboScene, x.addr(fn::Draw), x.addr(fn::DrawExit));
    ehsys::FadeFrom(x, 1, kBlack, kFadeFrames);
    x.callNid(nid::MemSet, kLaboState, 0, sizeof(LaboState));
    LaboState &s = state(x);
    s.step = kStepMenu;
    for (;;) {
        x.callNidKeepRegs(nid::WaitFrame);
        const uint32_t step = s.step;
        if (step == kStepMenu) {
            if (!menuStep(x)) return;
        } else if (step >= kStepFirstScreen && step <= kStepLastScreen) {
            if (s.load == kLoadReady) {
                startSubScreen(x, step);
                s.load = kLoadRunning;
            } else if (s.load == kLoadRunning && stepSubScreen(x, step)) {
                x.callImport("sceKernelStopModule", (uint32_t)s.moduleId, 0, 0, 0, 0);
                x.callImport("sceKernelUnloadModule", (uint32_t)s.moduleId);
                returnToMenu(x);
            }
        } else if (step == kStepVoiceTest) {
            if (s.load == kLoadReady) {
                x.callLocal(fn::LoadVoiceTest);
                s.load = kLoadRunning;
            } else if (s.load == kLoadRunning && x.callLocal(fn::VoiceTestInput) != 0) {
                returnToMenu(x);
            }
        } else if (step == kStepClosing) {
            if (x.callNid(nid::IsFadeDone) == 0) continue;
            x.callNid(nid::SetSceneCallbacks, 0, 0, 0);
            ehsys::SetScreenOverlay(x, true);
            x.callNidKeepRegs(nid::WaitFrame);
            x.callNid(nid::LeaveToScene, kLaboScene, 0);
            return;
        }
    }
}
static SwapReg reg_Main({"liblabo.Main", MODULE, fn::Main, swap_Main});
