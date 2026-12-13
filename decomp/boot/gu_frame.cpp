/* BOOT swaps: the graphics library's frame steps: buffers, swapping them, sending and calling lists, ending objects, waiting
 * for a signal (see gu.h, README.md). Where the game's code leaves something in r2, the swap leaves the same. */
#include "gu.h"

#define MODULE "BOOT"
using namespace boot;

namespace {

uint32_t state(SwapCtx &x, uint32_t offset) { return x.at<uint32_t>(kGuState + offset); }
void setState(SwapCtx &x, uint32_t offset, uint32_t value) { x.at<uint32_t>(kGuState + offset) = value; }
uint32_t hook(SwapCtx &x, int i) { return x.at<uint32_t>(kGuDisplayHooks + 4 * i); }
uint32_t high(uint32_t address) { return (address >> 24 & 0xF) << 16; }
uint32_t low(uint32_t address) { return address & 0xFFFFFF; }

/* what these may write, for TF_DECOMP_VERIFY: the state block with its contexts, the current context and the start of its
 * free list space, the callbacks */
void regions_frame(SwapCtx &x, Regions &out) {
    out.push_back({kGuState, 76 + kGuContextCount * kGuContextSize});
    out.push_back({kGuCallbacks, 48});
    if (const uint32_t context = currentContext(x)) {   /* none yet at start */
        out.push_back({context, kGuContextSize});
        out.push_back({x.at<uint32_t>(context + kGuListWrite), 0x40});
    }
}

}  // namespace

/* 08804F54 (id): waits until the chip has passed the signal with this id: looks in the ring of the last 16 ids, else waits
 * for the event flag, clears it and looks again. Answers 0, or the system's error. */
static void swap_WaitSignal(SwapCtx &x) {
    const uint32_t id = x.arg(0) & 0xFFFF;
    for (;;) {
        const int32_t count = x.at<int32_t>(kGuCallbacks + 40);
        for (int32_t i = 0; i < count && i < 16; i++)
            if (x.at<uint16_t>(kGuCallbacks + 8 + 2 * i) == id) { x.ret(0); return; }
        const int32_t waited = (int32_t)x.callImport("sceKernelWaitEventFlag", x.at<uint32_t>(kGuCallbacks + 44), 1, 0, 0, 0);
        if (waited < 0) { x.ret((uint32_t)waited); return; }
        const int32_t cleared = (int32_t)x.callImport("sceKernelClearEventFlag", x.at<uint32_t>(kGuCallbacks + 44), 0xFFFFFFFE);
        if (cleared < 0) { x.ret((uint32_t)cleared); return; }
    }
}
static SwapReg reg_WaitSignal({"BOOT.WaitSignal", MODULE, fn::WaitSignal, swap_WaitSignal, false, regions_frame});

/* 08805008 (list): calls another list from the current one: normally with a call command; in call mode 1 (state +16) with a
 * "call" signal and an end, after which the chip is told how far the list goes. Answers 0, or the chip's error. */
static void swap_CallList(SwapCtx &x) {
    const uint32_t list = x.arg(0);
    DisplayList out(x);
    if (state(x, 16) == 1) {
        out.put(ge::Signal << 24 | ge::SignalCall << 16 | (list >> 16 & 0xFFF));
        out.put(ge::End << 24 | (list & 0xFFFF));
        out.done();
        const int32_t result = (int32_t)x.callLocal(fn::UpdateListEnd);
        x.ret(result >= 0 ? 0 : (uint32_t)result);
        return;
    }
    out.put(ge::AddressHigh << 24 | high(list));
    out.put(ge::Call << 24 | low(list));
    out.done();
    x.ret(0);
}
static SwapReg reg_CallList({"BOOT.CallList", MODULE, fn::CallList, swap_CallList, false, regions_frame});

/* 088050BC (where, list, stall, a, b): hands a list to the chip, at the end of its queue or (where 1) at its head, with a small
 * parameter block on the stack; keeps the chip's id for it (state +24 ... the id lands at +28). Answers 0, or the error. */
static void swap_SendList(SwapCtx &x) {
    const uint32_t where = x.arg(0), list = x.arg(1);
    const uint32_t param = x.c->r[29] - 32;
    x.at<uint32_t>(param + 0) = 16;
    x.at<uint32_t>(param + 4) = x.arg(2);
    x.at<uint32_t>(param + 8) = x.arg(3);
    x.at<uint32_t>(param + 12) = x.arg(4);
    x.at<uint32_t>(kGuState - 8) = 0;
    const int32_t result = (int32_t)x.callImport(where == 1 ? "sceGeListEnQueueHead" : "sceGeListEnQueue", list, 0, state(x, 32), param);
    if (result < 0) { x.ret((uint32_t)result); return; }
    setState(x, 28, (uint32_t)result);
    x.ret(0);
}
static void regions_send(SwapCtx &x, Regions &out) {
    out.push_back({kGuState - 8, 4});
    out.push_back({kGuState + 28, 4});
    out.push_back({x.c->r[29] - 32, 16});
}
static SwapReg reg_SendList({"BOOT.SendList", MODULE, fn::SendList, swap_SendList, false, regions_send});

/* 08805160 (format, width, height, display buffer, buffer width): the display hook (if any) first; keeps the settings, sets
 * the display mode and, while the screen is on, shows the display buffer. r2 is the last answer (or the "screen on" setting). */
static void swap_DisplayBuffers(SwapCtx &x) {
    const uint32_t format = x.arg(0), width = x.arg(1), height = x.arg(2), display = x.arg(3), bufferWidth = x.arg(4);
    if (const uint32_t h = hook(x, 2)) x.callAddr(h, format, width, height, display, bufferWidth);
    setState(x, 60, width);
    setState(x, 64, height);
    setState(x, 48, display);
    setState(x, 36, format);
    setState(x, 40, bufferWidth);
    x.callImport("sceDisplaySetMode", 0, state(x, 60), state(x, 64));
    const uint32_t on = state(x, 8);
    if (on == 1) x.callImport("sceDisplaySetFrameBuf", state(x, 20) + state(x, 48), bufferWidth, format, 1);
    else x.ret(on);
}
static SwapReg reg_DisplayBuffers({"BOOT.DisplayBuffers", MODULE, fn::DisplayBuffers, swap_DisplayBuffers, false, regions_frame});

/* 0880523C: the frame's end: the flush hook, then the draw and display buffers trade places (the new display buffer shown
 * while the screen is on), the toggle hook, and the drawing settings hook with the new draw buffer. Answers it. */
static void swap_SwapBuffers(SwapCtx &x) {
    if (const uint32_t h = hook(x, 0)) x.callAddr(h, kCurrentGuContextHigh);
    const uint32_t draw = state(x, 44), display = state(x, 48);
    setState(x, 48, draw);
    setState(x, 44, display);
    uint32_t a0 = display;
    if (state(x, 8) == 1) {
        a0 = state(x, 20) + draw;
        x.callImport("sceDisplaySetFrameBuf", a0, state(x, 40), state(x, 36), 0);
    }
    if (const uint32_t h = hook(x, 1)) x.callAddr(h, a0);
    if (const uint32_t h = hook(x, 3)) x.callAddr(h, state(x, 36), state(x, 44), state(x, 40));
    x.ret(state(x, 44));
}
static SwapReg reg_SwapBuffers({"BOOT.SwapBuffers", MODULE, fn::SwapBuffers, swap_SwapBuffers, false, regions_frame});

/* 08805304 (format, buffer, width): the draw buffer: the drawing settings hook (if any) first, then the commands, every
 * context's format and screen size, and the kept settings; the depth buffer, if none is set yet, goes right after the draw
 * buffer (height x width x 4 bytes), and its width defaults to this one. r2 is left as noted below. */
static void swap_DrawBufferSet(SwapCtx &x) {
    const uint32_t format = x.arg(0), buffer = x.arg(1), width = x.arg(2);
    if (const uint32_t h = hook(x, 3)) x.callAddr(h, format, buffer, width, x.arg(3));
    DisplayList list(x);
    list.put(ge::FramebufferFormat << 24 | format);
    list.put(ge::FramebufferPointer << 24 | low(buffer));
    list.put(ge::FramebufferWidth << 24 | high(buffer) | width);
    list.done();
    for (uint32_t i = 0; i < kGuContextCount; i++) {
        const uint32_t c = kGuContexts + i * kGuContextSize;
        x.at<uint32_t>(c + 28) = state(x, 60);
        x.at<uint32_t>(c + 32) = state(x, 64);
        x.at<uint32_t>(c + 24) = format;
    }
    setState(x, 36, format);
    setState(x, 44, buffer);
    setState(x, 40, width);
    uint32_t r2 = ge::FramebufferWidth << 24;
    if (state(x, 52) == 0) {
        r2 = state(x, 64);   /* the screen height */
        if (r2 != 0) setState(x, 52, buffer + (uint32_t)((int32_t)r2 * (int32_t)width) * 4);
    }
    if (state(x, 56) == 0) setState(x, 56, width);
    x.ret(r2);
}
static SwapReg reg_DrawBufferSet({"BOOT.DrawBufferSet", MODULE, fn::DrawBufferSet, swap_DrawBufferSet, false, regions_frame});

/* 0880541C (bits): sets all 22 drawing states at once from the bits; r2 is left as 1 << 21 when the last is on, else what the
 * switch answered for it */
static void swap_SetAllStatus(SwapCtx &x) {
    const uint32_t bits = x.arg(0);
    for (uint32_t i = 0; i < 22; i++) {
        const bool on = bits >> i & 1;
        x.callLocal(fn::CtxSwitch, currentContext(x), i, on ? 1 : 0);
        uint32_t &kept = x.at<uint32_t>(kGuState + kGuStateBits);
        if (on) { kept |= 1u << i; x.ret(1u << i); }
        else kept &= ~(1u << i);
    }
}
static SwapReg reg_SetAllStatus({"BOOT.SetAllStatus", MODULE, fn::SetAllStatus, swap_SetAllStatus, false, regions_frame});

/* 088054C8 (matrix): the 4 x 4 dither pattern (16 numbers, 4 bits each used), one command per row. r2 is left as the third
 * row's word without its first number. */
static void swap_SetDither(SwapCtx &x) {
    const uint32_t matrix = x.arg(0);
    auto row = [&](uint32_t r, bool withFirst) {
        uint32_t v = 0;
        for (uint32_t i = withFirst ? 0 : 1; i < 4; i++) v |= (x.at<uint32_t>(matrix + 16 * r + 4 * i) & 0xF) << (4 * i);
        return v;
    };
    DisplayList list(x);
    for (uint32_t r = 0; r < 4; r++) list.put((ge::Dither0 + r) << 24 | row(r, true));
    list.done();
    x.ret(row(2, false));
}
static SwapReg reg_SetDither({"BOOT.SetDither", MODULE, fn::SetDither, swap_SetDither, false, regions_frame});

/* 088055F4: closes the innermost open object: its placeholder becomes a jump to here (address high bits, then a conditional
 * jump), and when drawing straight to the chip, the chip is told how far the list goes. Answers 0, 0x80000025 when no object
 * is open, or the chip's error. */
static void swap_EndObject(SwapCtx &x) {
    const uint32_t context = currentContext(x);
    const int32_t depth = (int32_t)x.at<uint32_t>(context + kGuObjectDepth) - 1;
    if (depth < 0) { x.ret(0x80000025); return; }
    const uint32_t write = x.at<uint32_t>(context + kGuListWrite);
    const uint32_t placeholder = x.at<uint32_t>(context + kGuObjectStack + 4 * depth);
    x.at<uint32_t>(context + kGuObjectDepth) = (uint32_t)depth;
    x.at<uint32_t>(placeholder + 4) = ge::ConditionalJump << 24 | low(write);
    x.at<uint32_t>(placeholder + 0) = ge::AddressHigh << 24 | high(write);
    x.ret(0);
    if (state(x, kGuStateDirectOff) != 0) return;
    const int32_t result = (int32_t)x.callImport("sceGeListUpdateStallAddr", state(x, kGuStateListId), write);
    if (result < 0) x.ret((uint32_t)result);
}
static void regions_endObject(SwapCtx &x, Regions &out) {
    regions_frame(x, out);
    const uint32_t context = currentContext(x);
    if (!context) return;
    const int32_t depth = (int32_t)x.at<uint32_t>(context + kGuObjectDepth) - 1;
    if (depth >= 0 && depth < 32) out.push_back({x.at<uint32_t>(context + kGuObjectStack + 4 * depth), 8});
}
static SwapReg reg_EndObject({"BOOT.EndObject", MODULE, fn::EndObject, swap_EndObject, false, regions_endObject});
