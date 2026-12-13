/* BOOT swaps: the graphics library's setters on the current context, its buffers, its on/off states and callbacks
 * (see gu.h, README.md). Where the game's code leaves something in r2, the swap leaves the same. */
#include "gu.h"
#include <cstring>

#define MODULE "BOOT"
using namespace boot;

namespace {

/* what these may write, for TF_DECOMP_VERIFY: the state block with its contexts, the start of the current list's free
 * space, the callbacks and the display hooks */
void regions_state(SwapCtx &x, Regions &out) {
    out.push_back({kGuState, 76 + kGuContextCount * kGuContextSize});
    if (const uint32_t context = currentContext(x)) {   /* none yet at start */
        out.push_back({context, kGuContextSize});
        out.push_back({x.at<uint32_t>(context + kGuListWrite), 0x40});
    }
    out.push_back({kGuCallbacks, 48});
    out.push_back({kGuDisplayHooks, 16});
}

uint32_t state(SwapCtx &x, uint32_t offset) { return x.at<uint32_t>(kGuState + offset); }

/* the address high bits and low 24 bits of a buffer, as the chip wants them */
uint32_t high(uint32_t address) { return (address >> 24 & 0xF) << 16; }
uint32_t low(uint32_t address) { return address & 0xFFFFFF; }

}  // namespace

/* 08805690 (s, t): how finely curved surfaces are cut; r2 is left as the new write position */
static void swap_PatchDivide(SwapCtx &x) {
    DisplayList list(x);
    list.put(ge::PatchDivide << 24 | x.arg(1) << 8 | x.arg(0));
    x.ret(list.done());
}
static SwapReg reg_PatchDivide({"BOOT.PatchDivide", MODULE, fn::PatchDivide, swap_PatchDivide, false, regions_state});

/* 088056BC (which): which material colours follow the vertex colour (1 ambient, 2 diffuse, 4 specular); r2 is left as the word */
static void swap_ColorMaterial(SwapCtx &x) {
    const uint32_t word = ge::MaterialUpdate << 24 | (x.arg(0) & 7);
    DisplayList list(x);
    list.put(word);
    list.done();
    x.ret(word);
}
static SwapReg reg_ColorMaterial({"BOOT.ColorMaterial", MODULE, fn::ColorMaterial, swap_ColorMaterial, false, regions_state});

/* 088056E4 (power, a float): how sharp the specular highlight is; r2 is left as the new write position */
static void swap_SpecularPower(SwapCtx &x) {
    DisplayList list(x);
    list.floatCommand(ge::SpecularPower, x.c->f[12].u);
    x.ret(list.done());
}
static SwapReg reg_SpecularPower({"BOOT.SpecularPower", MODULE, fn::SpecularPower, swap_SpecularPower, false, regions_state});

/* 08805710 (u, v, floats): the texture scale; r2 is left as the new write position */
static void swap_TextureScale(SwapCtx &x) {
    DisplayList list(x);
    list.floatCommand(ge::TextureScaleU, x.c->f[12].u);
    list.floatCommand(ge::TextureScaleV, x.c->f[13].u);
    x.ret(list.done());
}
static SwapReg reg_TextureScale({"BOOT.TextureScale", MODULE, fn::TextureScale, swap_TextureScale, false, regions_state});

/* 08805754 (flush, toggle, display, draw): installs the four display hooks, then calls the display and drawing ones with the
 * current settings (pixel format, screen size; pixel format, draw buffer, buffer width). r2 is what the last one answers. */
static void swap_SetDisplayHooks(SwapCtx &x) {
    for (uint32_t i = 0; i < 4; i++) x.at<uint32_t>(kGuDisplayHooks + 4 * i) = x.arg(i);
    const uint32_t displayHook = x.arg(2), drawHook = x.arg(3);
    x.ret(kCurrentGuContextHigh);
    x.callAddr(displayHook, state(x, 36), state(x, 60), state(x, 64), drawHook);
    x.callAddr(drawHook, state(x, 36), state(x, 44), state(x, 40));
}
static SwapReg reg_SetDisplayHooks({"BOOT.SetDisplayHooks", MODULE, fn::SetDisplayHooks, swap_SetDisplayHooks, false, nullptr});

/* 088057C0: stops the library: deletes the event flag and the chip callback, clears the ids, the current context and the
 * started flag. Answers 0, or 0x80000001 when it was not started. */
static void swap_Term(SwapCtx &x) {
    if (state(x, 0) == 0) { x.ret(0x80000001); return; }
    x.callImport("sceKernelDeleteEventFlag", x.at<uint32_t>(kGuCallbacks + 44));
    x.callImport("sceGeUnsetCallback", state(x, 32));
    x.at<uint32_t>(kGuCallbacks + 44) = 0xFFFFFFFF;
    x.at<uint32_t>(kGuState + 32) = 0xFFFFFFFF;
    x.at<uint32_t>(kGuState + 72) = 0;
    x.at<uint32_t>(kGuState + 0) = 0;
    x.ret(0);
}
static SwapReg reg_Term({"BOOT.Term", MODULE, fn::Term, swap_Term, false, regions_state});

/* 08805838: waits until the chip has drawn everything (the wait with mode 0) */
static void swap_SyncAll(SwapCtx &x) { x.callLocal(fn::SyncWait, 0); }
static SwapReg reg_SyncAll({"BOOT.SyncAll", MODULE, fn::SyncAll, swap_SyncAll, false, nullptr});

/* 08805854 (size): reserves space inside the list: a jump over `size` bytes (rounded up to 4); answers the space's address */
static void swap_GetMemory(SwapCtx &x) {
    DisplayList list(x);
    const uint32_t space = list.write + 8;
    const uint32_t after = space + ((x.arg(0) + 3) & ~3u);
    list.put(ge::AddressHigh << 24 | high(after));
    list.put(ge::Jump << 24 | low(after));
    list.write = after;
    list.done();
    x.ret(space);
}
static SwapReg reg_GetMemory({"BOOT.GetMemory", MODULE, fn::GetMemory, swap_GetMemory, false, regions_state});

/* 088058FC: how many bytes of the current list are written */
static void swap_CheckList(SwapCtx &x) {
    const uint32_t context = currentContext(x);
    x.ret(x.at<uint32_t>(context + kGuListWrite) - x.at<uint32_t>(context + 4));
}
static SwapReg reg_CheckList({"BOOT.CheckList", MODULE, fn::CheckList, swap_CheckList, false, nullptr});

/* 08805960 (behaviour, value): a signal in the current list, then the chip is told how far the list goes */
static void swap_Signal(SwapCtx &x) {
    x.callLocal(fn::CtxSignal, currentContext(x), x.arg(0), x.arg(1) & 0xFFFF);
    x.callLocal(fn::UpdateListEnd);
}
static SwapReg reg_Signal({"BOOT.Signal", MODULE, fn::Signal, swap_Signal, false, nullptr});

/* 08805998 (which, function): sets the signal (1) or finish (4) callback; answers the old one (0 for other values) */
static void swap_SetCallback(SwapCtx &x) {
    const uint32_t which = x.arg(0);
    uint32_t old = 0;
    if (which == 1 || which == 4) {
        const uint32_t slot = kGuCallbacks + (which == 4 ? 4 : 0);
        old = x.at<uint32_t>(slot);
        x.at<uint32_t>(slot) = x.arg(1);
    }
    x.ret(old);
}
static SwapReg reg_SetCallback({"BOOT.SetCallback", MODULE, fn::SetCallback, swap_SetCallback, false, regions_state});

/* 088059D4 (mode) and 088059F4: pause and resume the chip */
static void swap_Break(SwapCtx &x) { x.callImport("sceGeBreak", x.arg(0), kGuBreakParam); }
static SwapReg reg_Break({"BOOT.Break", MODULE, fn::Break, swap_Break, false, nullptr});
static void swap_Continue(SwapCtx &x) { x.callImport("sceGeContinue", x.arg(0), x.arg(1), x.arg(2), x.arg(3)); }
static SwapReg reg_Continue({"BOOT.Continue", MODULE, fn::Continue, swap_Continue, false, nullptr});

/* 08805A10 (value): keeps a value in the state block (+16) */
static void swap_SetStateWord16(SwapCtx &x) { x.at<uint32_t>(kGuState + 16) = x.arg(0); }
static SwapReg reg_SetStateWord16({"BOOT.SetStateWord16", MODULE, fn::SetStateWord16, swap_SetStateWord16, false, regions_state});

/* 08805ACC: tells the chip how far the current list goes */
static void swap_SendStallAddress(SwapCtx &x) { x.callLocal(fn::UpdateListEnd); }
static SwapReg reg_SendStallAddress({"BOOT.SendStallAddress", MODULE, fn::SendStallAddress, swap_SendStallAddress, false, nullptr});

/* 08805AE8 (on): turns the screen on (shows the display buffer) or off; answers the old setting */
static void swap_Display(SwapCtx &x) {
    const uint32_t on = x.arg(0);
    if (on) x.callImport("sceDisplaySetFrameBuf", state(x, 20) + state(x, 48), state(x, 40), state(x, 36), 1);
    else x.callImport("sceDisplaySetFrameBuf", 0, 0, 0, 1);
    const uint32_t old = state(x, 8);
    x.at<uint32_t>(kGuState + 8) = on;
    x.ret(old);
}
static SwapReg reg_Display({"BOOT.Display", MODULE, fn::Display, swap_Display, false, regions_state});

/* 08805B54 (a, b, c, d): sets the display buffers (with the kept pixel format), then gives every context the pixel format
 * and screen size */
static void swap_DrawBufferAll(SwapCtx &x) {
    x.callLocal(fn::DisplayBuffers, state(x, 36), x.arg(0), x.arg(1), x.arg(2), x.arg(3));
    for (uint32_t i = 0; i < kGuContextCount; i++) {
        const uint32_t c = kGuContexts + i * kGuContextSize;
        x.at<uint32_t>(c + 24) = state(x, 36);
        x.at<uint32_t>(c + 28) = state(x, 60);
        x.at<uint32_t>(c + 32) = state(x, 64);
    }
}
static SwapReg reg_DrawBufferAll({"BOOT.DrawBufferAll", MODULE, fn::DrawBufferAll, swap_DrawBufferAll, false, regions_state});

/* the draw buffer commands: pixel format, buffer address and width */
namespace {
void drawBufferCommands(DisplayList &list, uint32_t format, uint32_t buffer, uint32_t width) {
    list.put(ge::FramebufferFormat << 24 | format);
    list.put(ge::FramebufferPointer << 24 | low(buffer));
    list.put(ge::FramebufferWidth << 24 | high(buffer) | width);
}
}  // namespace

/* 08805BC8 (format, buffer, width): the drawing settings hook (if any) is called first; then the current context takes the
 * format and screen size and the commands are sent. r2 is left as the width command alone. */
static void swap_DrawBuffer(SwapCtx &x) {
    const uint32_t format = x.arg(0), buffer = x.arg(1), width = x.arg(2);
    const uint32_t hook = x.at<uint32_t>(kGuDisplayHooks + 12);
    if (hook) x.callAddr(hook, format, buffer, width, x.arg(3));
    const uint32_t context = currentContext(x);
    x.at<uint32_t>(context + 24) = format;
    x.at<uint32_t>(context + 28) = state(x, 60);
    x.at<uint32_t>(context + 32) = state(x, 64);
    DisplayList list(x, context);
    drawBufferCommands(list, format, buffer, width);
    list.done();
    x.ret(ge::FramebufferWidth << 24);
}
static SwapReg reg_DrawBuffer({"BOOT.DrawBuffer", MODULE, fn::DrawBuffer, swap_DrawBuffer, false, regions_state});

/* 08805C84 (format, buffer, width): the same commands only */
static void swap_DrawBufferList(SwapCtx &x) {
    DisplayList list(x);
    drawBufferCommands(list, x.arg(0), x.arg(1), x.arg(2));
    list.done();
    x.ret(ge::FramebufferWidth << 24);
}
static SwapReg reg_DrawBufferList({"BOOT.DrawBufferList", MODULE, fn::DrawBufferList, swap_DrawBufferList, false, regions_state});

/* 08805CD4 (buffer, width): the depth buffer (kept in the state block); r2 is left as its low 24 bits */
static void swap_DepthBuffer(SwapCtx &x) {
    const uint32_t buffer = x.arg(0), width = x.arg(1);
    DisplayList list(x);
    list.put(ge::DepthBufferPointer << 24 | low(buffer));
    list.put(ge::DepthBufferWidth << 24 | high(buffer) | width);
    list.done();
    x.at<uint32_t>(kGuState + 56) = width;
    x.at<uint32_t>(kGuState + 52) = buffer;
    x.ret(low(buffer));
}
static SwapReg reg_DepthBuffer({"BOOT.DepthBuffer", MODULE, fn::DepthBuffer, swap_DepthBuffer, false, regions_state});

/* 08805D28 / 08805D80 (state) and 08805DDC (state, on): turn one drawing state on or off in the current context and keep it
 * in the state bits */
namespace {
void setState(SwapCtx &x, uint32_t which, bool on, bool presetR2) {
    if (presetR2) x.ret(kCurrentGuContextHigh);   /* the switch leaves r2 alone for states 22 and up */
    x.callLocal(fn::CtxSwitch, currentContext(x), which, on ? 1 : 0);
    uint32_t &bits = x.at<uint32_t>(kGuState + kGuStateBits);
    if (on) bits |= 1u << (which & 31);
    else bits &= ~(1u << (which & 31));
}
}  // namespace
static void swap_Enable(SwapCtx &x) { setState(x, x.arg(0), true, true); }
static SwapReg reg_Enable({"BOOT.Enable", MODULE, fn::Enable, swap_Enable, false, regions_state});
static void swap_Disable(SwapCtx &x) { setState(x, x.arg(0), false, true); }
static SwapReg reg_Disable({"BOOT.Disable", MODULE, fn::Disable, swap_Disable, false, regions_state});
static void swap_SetStatus(SwapCtx &x) { setState(x, x.arg(0), x.arg(1) != 0, false); }
static SwapReg reg_SetStatus({"BOOT.SetStatus", MODULE, fn::SetStatus, swap_SetStatus, false, regions_state});

/* 08805E68 (state): whether a drawing state is on (states 22 and up are always off); 08805E8C: all the state bits */
static void swap_GetStatus(SwapCtx &x) {
    const int32_t which = (int32_t)x.arg(0);
    x.ret(which < 22 ? state(x, kGuStateBits) >> (which & 31) & 1 : 0);
}
static SwapReg reg_GetStatus({"BOOT.GetStatus", MODULE, fn::GetStatus, swap_GetStatus, false, nullptr});
static void swap_GetAllStatus(SwapCtx &x) { x.ret(state(x, kGuStateBits)); }
static SwapReg reg_GetAllStatus({"BOOT.GetAllStatus", MODULE, fn::GetAllStatus, swap_GetAllStatus, false, nullptr});

/* 08805E98 (which, matrix): a matrix, on the current context */
static void swap_SetMatrix(SwapCtx &x) {
    x.ret(kCurrentGuContextHigh);   /* left as it is for kinds the callee ignores */
    x.callLocal(fn::CtxSetMatrix, currentContext(x), x.arg(0), x.arg(1));
}
static SwapReg reg_SetMatrix({"BOOT.SetMatrix", MODULE, fn::SetMatrix, swap_SetMatrix, false, nullptr});
