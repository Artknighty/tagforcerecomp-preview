/* BOOT swaps: the graphics list library's functions that take the context explicitly, its start-up and its callbacks
 * (see gu.h, README.md). Where the game's code leaves something in r2, the swap leaves the same. */
#include "gu.h"
#include <cstring>

#define MODULE "BOOT"
using namespace boot;

namespace {

/* what these may write, for TF_DECOMP_VERIFY: the given context block and the start of its free list space */
void regions_context(SwapCtx &x, Regions &out) {
    const uint32_t context = x.arg(0);
    out.push_back({context, kGuContextSize});
    out.push_back({x.at<uint32_t>(context + kGuListWrite), 0x40});
}

/* the depth range as the chip wants it: the viewport's z scale and centre, and the smaller and larger value */
void depthCommands(DisplayList &list, int32_t nearValue, int32_t farValue, int32_t offset) {
    const uint32_t sum = (uint32_t)nearValue + (uint32_t)farValue;
    const int32_t middle = (int32_t)(sum + (sum >> 31)) >> 1;   /* halved toward zero */
    const float scale = (float)middle - (float)nearValue;
    const float centre = (float)middle + (float)offset;
    uint32_t u;
    std::memcpy(&u, &scale, 4); list.floatCommand(ge::ViewportScaleZ, u);
    std::memcpy(&u, &centre, 4); list.floatCommand(ge::ViewportCentreZ, u);
    const bool inOrder = nearValue < farValue;
    list.put(ge::MinDepth << 24 | (uint32_t)(inOrder ? nearValue : farValue));
    list.put(ge::MaxDepth << 24 | (uint32_t)(inOrder ? farValue : nearValue));
}

}  // namespace

/* 08807070 (context, behaviour, value): a signal command (its low 16 bits the value) and an end; behaviour 3 also ends the
 * frame (finish). Other behaviours send nothing. r2 is left as 0x0E020000. */
static void swap_CtxSignal(SwapCtx &x) {
    const uint32_t behaviour = x.arg(1), value = x.arg(2) & 0xFFFF;
    x.ret(ge::Signal << 24 | 2 << 16);
    if (behaviour != 1 && behaviour != 2 && behaviour != 3) return;
    DisplayList list(x, x.arg(0));
    list.put(ge::Signal << 24 | behaviour << 16 | value);
    list.put(ge::End << 24);
    if (behaviour == 3) {
        list.put(ge::Finish << 24);
        list.put(ge::End << 24);
    }
    list.done();
}
static SwapReg reg_CtxSignal({"BOOT.CtxSignal", MODULE, fn::CtxSignal, swap_CtxSignal, false, regions_context});

/* 08807B18 (context, near, far): the depth range (kept), with the kept offset; r2 is left as the sign bit of near + far */
static void swap_CtxDepthRange(SwapCtx &x) {
    const uint32_t context = x.arg(0);
    const int32_t nearValue = (int32_t)x.arg(1), farValue = (int32_t)x.arg(2);
    x.at<int32_t>(context + kGuDepthNear) = nearValue;
    x.at<int32_t>(context + kGuDepthFar) = farValue;
    DisplayList list(x, context);
    depthCommands(list, nearValue, farValue, x.at<int32_t>(context + kGuDepthOffset));
    list.done();
    x.ret(((uint32_t)nearValue + (uint32_t)farValue) >> 31);
}
static SwapReg reg_CtxDepthRange({"BOOT.CtxDepthRange", MODULE, fn::CtxDepthRange, swap_CtxDepthRange, false, regions_context});

/* 08807BC0 (context, offset): the depth offset (kept), with the kept range; r2 as above */
static void swap_CtxDepthOffset(SwapCtx &x) {
    const uint32_t context = x.arg(0);
    const int32_t offset = (int32_t)x.arg(1);
    const int32_t nearValue = x.at<int32_t>(context + kGuDepthNear), farValue = x.at<int32_t>(context + kGuDepthFar);
    x.at<int32_t>(context + kGuDepthOffset) = offset;
    DisplayList list(x, context);
    depthCommands(list, nearValue, farValue, offset);
    list.done();
    x.ret(((uint32_t)nearValue + (uint32_t)farValue) >> 31);
}
static SwapReg reg_CtxDepthOffset({"BOOT.CtxDepthOffset", MODULE, fn::CtxDepthOffset, swap_CtxDepthOffset, false, regions_context});

/* 08807C6C (context, primitive): the primitive curved surfaces are cut into: points (0) -> 2, lines (2) -> 1, triangles (4) -> 0;
 * other values send nothing. r2 is left as the command alone. */
static void swap_CtxPatchPrimitive(SwapCtx &x) {
    const uint32_t primitive = x.arg(1);
    x.ret(ge::PatchPrimitive << 24);
    uint32_t value;
    if (primitive == 0) value = 2;
    else if (primitive == 2) value = 1;
    else if (primitive == 4) value = 0;
    else return;
    DisplayList list(x, x.arg(0));
    list.put(ge::PatchPrimitive << 24 | value);
    list.done();
}
static SwapReg reg_CtxPatchPrimitive({"BOOT.CtxPatchPrimitive", MODULE, fn::CtxPatchPrimitive, swap_CtxPatchPrimitive, false, regions_context});

/* 08807CDC (context, emissive, ambient, diffuse, specular): the model's colours */
static void swap_CtxModelColor(SwapCtx &x) {
    const uint32_t emissive = x.arg(1), ambient = x.arg(2), diffuse = x.arg(3), specular = x.arg(4);
    DisplayList list(x, x.arg(0));
    list.command(ge::MaterialEmissive, emissive);
    list.command(ge::MaterialDiffuse, diffuse);
    list.command(ge::MaterialAmbient, ambient);
    list.put(ge::MaterialAlpha << 24 | ambient >> 24);
    list.command(ge::MaterialSpecular, specular);
    list.done();
    x.ret(ge::MaterialSpecular << 24);
}
static SwapReg reg_CtxModelColor({"BOOT.CtxModelColor", MODULE, fn::CtxModelColor, swap_CtxModelColor, false, regions_context});

/* 08807D40 (context, which, colour): the material colours named by `which` (1 ambient and alpha, 2 diffuse, 4 specular) */
static void swap_CtxMaterial(SwapCtx &x) {
    const uint32_t which = x.arg(1), colour = x.arg(2);
    DisplayList list(x, x.arg(0));
    if (which & 1) {
        list.command(ge::MaterialAmbient, colour);
        list.put(ge::MaterialAlpha << 24 | colour >> 24);
    }
    if (which & 2) list.command(ge::MaterialDiffuse, colour);
    if (which & 4) list.command(ge::MaterialSpecular, colour);
    list.done();
    x.ret(ge::MaterialAlpha << 24);
}
static SwapReg reg_CtxMaterial({"BOOT.CtxMaterial", MODULE, fn::CtxMaterial, swap_CtxMaterial, false, regions_context});

/* 08807DD0 (context, clockwise) and 08808058 (context, smooth): one on/off command (front face is 1 when the argument is 0);
 * r2 is left as the old write position */
static void swap_CtxFrontFace(SwapCtx &x) {
    DisplayList list(x, x.arg(0));
    const uint32_t old = list.write;
    list.put(ge::FrontFace << 24 | (x.arg(1) == 0 ? 1u : 0u));
    list.done();
    x.ret(old);
}
static SwapReg reg_CtxFrontFace({"BOOT.CtxFrontFace", MODULE, fn::CtxFrontFace, swap_CtxFrontFace, false, regions_context});
static void swap_CtxShadeModel(SwapCtx &x) {
    DisplayList list(x, x.arg(0));
    const uint32_t old = list.write;
    list.put(ge::ShadeMode << 24 | (x.arg(1) != 0 ? 1u : 0u));
    list.done();
    x.ret(old);
}
static SwapReg reg_CtxShadeModel({"BOOT.CtxShadeModel", MODULE, fn::CtxShadeModel, swap_CtxShadeModel, false, regions_context});

/* 08807DFC (context, light, kind, parts, position): the light's position (three floats) and its kind; parts 6 (diffuse and
 * specular) is sent as 1, 8 as 2, anything else as 0. r2 is left as kind << 8. */
static void swap_CtxLight(SwapCtx &x) {
    const uint32_t light = x.arg(1), kind = x.arg(2), parts = x.arg(3), position = x.arg(4);
    const uint32_t partsValue = parts == 8 ? 2 : (parts == 6 ? 1 : 0);
    DisplayList list(x, x.arg(0));
    for (uint32_t i = 0; i < 3; i++) list.put((ge::LightPosition0 + 3 * light + i) << 24 | x.at<uint32_t>(position + 4 * i) >> 8);
    list.put((ge::LightType0 + light) << 24 | kind << 8 | partsValue);
    list.done();
    x.ret(kind << 8);
}
static SwapReg reg_CtxLight({"BOOT.CtxLight", MODULE, fn::CtxLight, swap_CtxLight, false, regions_context});

/* 08807E90 (context, light, part, colour): one or two of a light's colours (part 1 ambient, 2 diffuse, 3 both, 4 specular,
 * 6 diffuse and specular; 0, 5 and 7 up send nothing). The game jumps through a table; the pieces it jumps to are below. */
namespace {
void lightColours(SwapCtx &x, uint32_t context, uint32_t light, uint32_t colour, uint32_t first, int count) {
    DisplayList list(x, context);
    for (int i = 0; i < count; i++) list.command(ge::LightAmbient0 + 3 * light + first + i, colour);
    list.done();
}
}  // namespace
static void swap_CtxLightColor(SwapCtx &x) {
    const uint32_t context = x.arg(0), light = x.arg(1), part = x.arg(2), colour = x.arg(3);
    if (part >= 7) return;
    const uint32_t base = ge::LightAmbient0 + 3 * light;
    switch (part) {
    case 1: lightColours(x, context, light, colour, 0, 1); x.ret(base); break;
    case 2: lightColours(x, context, light, colour, 1, 1); x.ret(base + 1); break;
    case 3: lightColours(x, context, light, colour, 0, 2); x.ret((base + 1) << 24); break;
    case 4: lightColours(x, context, light, colour, 2, 1); x.ret(base + 2); break;
    case 6: lightColours(x, context, light, colour, 1, 2); x.ret(light << 1); break;
    default: x.ret(kLightColorTable); break;
    }
}
static SwapReg reg_CtxLightColor({"BOOT.CtxLightColor", MODULE, fn::CtxLightColor, swap_CtxLightColor, false, regions_context});

/* the table's targets 08807EE4 (diffuse), 08807F38 (specular), 08807F50 (diffuse and specular): entered with the context in
 * r8, the light in r5 and the colour in r7 */
namespace {
void regions_r8(SwapCtx &x, Regions &out) {
    const uint32_t context = x.c->r[8];
    out.push_back({context, kGuContextSize});
    out.push_back({x.at<uint32_t>(context + kGuListWrite), 0x40});
}
}  // namespace
static void swap_CtxLightColorDiffuse(SwapCtx &x) {
    const uint32_t light = x.c->r[5];
    lightColours(x, x.c->r[8], light, x.c->r[7], 1, 1);
    x.ret(ge::LightAmbient0 + 3 * light + 1);
}
static SwapReg reg_CtxLightColorDiffuse({"BOOT.CtxLightColorDiffuse", MODULE, fn::CtxLightColorDiffuse, swap_CtxLightColorDiffuse, false, regions_r8});
static void swap_CtxLightColorSpecular(SwapCtx &x) {
    const uint32_t light = x.c->r[5];
    lightColours(x, x.c->r[8], light, x.c->r[7], 2, 1);
    x.ret(ge::LightAmbient0 + 3 * light + 2);
}
static SwapReg reg_CtxLightColorSpecular({"BOOT.CtxLightColorSpecular", MODULE, fn::CtxLightColorSpecular, swap_CtxLightColorSpecular, false, regions_r8});
static void swap_CtxLightColorDiffuseSpecular(SwapCtx &x) {
    const uint32_t light = x.c->r[5];
    lightColours(x, x.c->r[8], light, x.c->r[7], 1, 2);
    x.ret(light << 1);
}
static SwapReg reg_CtxLightColorDiffuseSpecular({"BOOT.CtxLightColorDiffuseSpecular", MODULE, fn::CtxLightColorDiffuseSpecular,
                                                 swap_CtxLightColorDiffuseSpecular, false, regions_r8});

/* 08807F94 (context, format, levels, mode, swizzled): the texture mode and pixel format, then a texture flush */
static void swap_CtxTextureMode(SwapCtx &x) {
    const uint32_t format = x.arg(1), levels = x.arg(2), mode = x.arg(3), swizzled = x.arg(4);
    DisplayList list(x, x.arg(0));
    list.put(ge::TextureMode << 24 | levels << 16 | mode << 8 | swizzled);
    list.put(ge::TextureFormat << 24 | format);
    list.put(ge::TextureFlush << 24);
    x.ret(list.done());
}
static SwapReg reg_CtxTextureMode({"BOOT.CtxTextureMode", MODULE, fn::CtxTextureMode, swap_CtxTextureMode, false, regions_context});

/* 08807FD8 (context, x, y, width, height): the scissor rectangle (kept, as corners); sent only while the scissor is on.
 * r2 is left as y + height. */
static void swap_CtxScissor(SwapCtx &x) {
    const uint32_t context = x.arg(0), left = x.arg(1), top = x.arg(2), width = x.arg(3), height = x.arg(4);
    const uint32_t right = left + width - 1, bottom = top + height - 1;
    const bool on = x.at<uint32_t>(context + kGuScissorOn) != 0;
    x.at<uint32_t>(context + kGuScissor) = left;
    x.at<uint32_t>(context + kGuScissor + 4) = top;
    x.at<uint32_t>(context + kGuScissor + 8) = right;
    x.at<uint32_t>(context + kGuScissor + 12) = bottom;
    if (on) {
        DisplayList list(x, context);
        const uint32_t corner = bottom << 10 | right;
        list.put(ge::Scissor1 << 24 | top << 10 | left);
        list.put(ge::Scissor2 << 24 | corner);
        list.put(ge::Region1 << 24);
        list.put(ge::Region2 << 24 | corner);
        list.done();
    }
    x.ret(top + height);
}
static SwapReg reg_CtxScissor({"BOOT.CtxScissor", MODULE, fn::CtxScissor, swap_CtxScissor, false, regions_context});

/* 08808130: the library's start: the state block and the five contexts set to their defaults (a 480 x 272 screen) */
static void swap_InitContexts(SwapCtx &x) {
    const uint32_t s = kGuState;
    x.at<uint32_t>(s + 60) = 480;
    x.at<uint32_t>(s + kGuStateDirectOff) = 0xFFFFFFFF;
    for (uint32_t o : {4u, 8u, 16u, 44u, 48u, 52u, 56u, 68u, 72u}) x.at<uint32_t>(s + o) = 0;
    x.at<uint32_t>(s + 40) = 480;
    x.at<uint32_t>(s + 36) = 1;
    x.at<uint32_t>(s + 64) = 272;
    for (uint32_t i = 0; i < kGuContextCount; i++) {
        const uint32_t c = kGuContexts + i * kGuContextSize;
        x.at<uint32_t>(c + 0) = 4;
        x.at<uint32_t>(c + 16) = 100;
        x.at<uint32_t>(c + 24) = 1;
        x.at<uint32_t>(c + 28) = 480;
        x.at<uint32_t>(c + 32) = 272;
        x.at<uint32_t>(c + 80) = 0xFFFF;
        x.at<uint32_t>(c + 88) = 1;
        for (uint32_t o : {20u, 36u, 40u, 44u, 48u, 52u, 56u, 60u, 64u, 68u, 72u, 76u, 84u, 92u, 96u, 100u, 104u, 108u, 112u, 116u})
            x.at<uint32_t>(c + o) = 0;
        x.at<uint32_t>(c + 248) = 0xFFFFFFFF;
    }
    x.at<uint32_t>(kGuPending) = 0;
    x.at<uint32_t>(kGuPending + 4) = 0;
}
static void regions_init(SwapCtx &, Regions &out) {
    out.push_back({kGuState, 76 + kGuContextCount * kGuContextSize});
    out.push_back({kGuPending, 8});
}
static SwapReg reg_InitContexts({"BOOT.InitContexts", MODULE, fn::InitContexts, swap_InitContexts, false, regions_init});

/* 0880823C: when drawing straight to the chip and no object is open, tells the chip how far the current list is written.
 * Answers 0, or the chip's error. */
static void swap_UpdateListEnd(SwapCtx &x) {
    x.ret(0);
    if (x.at<uint32_t>(kGuState + kGuStateDirectOff) != 0) return;
    const uint32_t context = x.at<uint32_t>(kCurrentGuContext);
    if (x.at<uint32_t>(context + kGuObjectDepth) != 0) return;
    const int32_t result = (int32_t)x.callImport("sceGeListUpdateStallAddr", x.at<uint32_t>(kGuState + kGuStateListId),
                                                  x.at<uint32_t>(context + kGuListWrite));
    x.ret(result >= 0 ? 0 : (uint32_t)result);
}
static SwapReg reg_UpdateListEnd({"BOOT.UpdateListEnd", MODULE, fn::UpdateListEnd, swap_UpdateListEnd, false, nullptr});

/* 08808084 (signal id, callbacks): the chip reached a signal: the id is kept in a ring of 16 (count at +40), the game's signal
 * callback (+0) is called with it, and the event flag (+44) is set */
static void swap_SignalHandler(SwapCtx &x) {
    const uint32_t id = x.arg(0) & 0xFFFF, callbacks = x.arg(1);
    const int32_t count = x.at<int32_t>(callbacks + 40);
    const uint32_t callback = x.at<uint32_t>(callbacks + 0);   /* read before the id is stored, as the game does */
    const int32_t roundedDown = count - count % 16;
    x.at<uint16_t>(callbacks + 8 + 2 * (count % 16)) = (uint16_t)id;
    x.at<int32_t>(callbacks + 40) = count + 1;
    if (callback) x.callAddr(callback, id, (uint32_t)roundedDown, callback, x.arg(0));
    x.callImport("sceKernelSetEventFlag", x.at<uint32_t>(callbacks + 44), 1);
}
static SwapReg reg_SignalHandler({"BOOT.SignalHandler", MODULE, fn::SignalHandler, swap_SignalHandler, false, nullptr});

/* 08808100 (id, callbacks): the chip finished a list: the game's finish callback (+4), if any, is called with the id */
static void swap_FinishHandler(SwapCtx &x) {
    const uint32_t id = x.arg(0) & 0xFFFF, callback = x.at<uint32_t>(x.arg(1) + 4);
    if (callback) x.callAddr(callback, id, x.arg(1));
    else x.ret(0);
}
static SwapReg reg_FinishHandler({"BOOT.FinishHandler", MODULE, fn::FinishHandler, swap_FinishHandler, false, nullptr});

/* 088086F0: opens the debug text screen: keeps the video memory address, hides it, installs its display hooks, marks it opened */
static void swap_DebugOpen(SwapCtx &x) {
    x.at<uint32_t>(kDebugVram) = x.callImport("sceGeEdramGetAddr");
    x.at<uint32_t>(kDebugShown) = 0;
    x.callLocal(fn::SetDisplayHooks, kDebugHooks[0], kDebugHooks[1], kDebugHooks[2], kDebugHooks[3]);
    x.at<uint32_t>(kDebugOpened) = 1;
    x.ret(1);
}
static SwapReg reg_DebugOpen({"BOOT.DebugOpen", MODULE, fn::DebugOpen, swap_DebugOpen, false, nullptr});

/* 0880874C: shows or hides the debug text screen */
static void swap_DebugToggle(SwapCtx &x) { x.at<uint32_t>(kDebugShown) = x.at<uint32_t>(kDebugShown) == 0 ? 1 : 0; }
static void regions_debugShown(SwapCtx &, Regions &out) { out.push_back({kDebugShown, 4}); }
static SwapReg reg_DebugToggle({"BOOT.DebugToggle", MODULE, fn::DebugToggle, swap_DebugToggle, false, regions_debugShown});

/* 08808760 (a, b, c) and 0880877C (unused, b, c): the debug screen's display and drawing settings; r2 is left as 0x088F0000 */
static void swap_DebugSetDisplay(SwapCtx &x) {
    x.at<uint32_t>(kDebugDisplay) = x.arg(0);
    x.at<uint32_t>(kDebugDisplaySize) = x.arg(1);
    x.at<uint32_t>(kDebugDisplaySize + 4) = x.arg(2);
    x.ret(kCurrentGuContextHigh);
}
static void regions_debug(SwapCtx &, Regions &out) { out.push_back({kDebugVram, 0x18}); }
static SwapReg reg_DebugSetDisplay({"BOOT.DebugSetDisplay", MODULE, fn::DebugSetDisplay, swap_DebugSetDisplay, false, regions_debug});
static void swap_DebugSetDraw(SwapCtx &x) {
    x.at<uint32_t>(kDebugDrawSize) = x.arg(1);
    x.at<uint32_t>(kDebugDrawSize + 4) = x.arg(2);
    x.ret(kCurrentGuContextHigh);
}
static SwapReg reg_DebugSetDraw({"BOOT.DebugSetDraw", MODULE, fn::DebugSetDraw, swap_DebugSetDraw, false, regions_debug});

/* 08808790 (sub-handler number, handler, argument): installs (and turns on) a vertical-blank handler, or removes it when the
 * handler is 0 */
static void swap_SetVblankHandler(SwapCtx &x) {
    const uint32_t number = x.arg(0), handler = x.arg(1), argument = x.arg(2);
    if (handler == 0) {
        x.callImport("sceKernelReleaseSubIntrHandler", kVblankInterrupt, number, 0, argument);
        return;
    }
    if ((int32_t)x.callImport("sceKernelRegisterSubIntrHandler", kVblankInterrupt, number, handler, argument) >= 0)
        x.callImport("sceKernelEnableSubIntr", kVblankInterrupt, number);
}
static SwapReg reg_SetVblankHandler({"BOOT.SetVblankHandler", MODULE, fn::SetVblankHandler, swap_SetVblankHandler, false, nullptr});
