/* BOOT swaps: the graphics list library's state setters (see gu.h, README.md).
 *
 * Each one appends a few commands to the current display list: a 32-bit word with the command number in the top byte and the
 * value in the low 24 bits (floats are cut to their top 24 bits). Several are only wrappers that pass the current context to the
 * same function taking a context (still generated). Where the game's code leaves something in r2, the swap leaves the same. */
#include "gu.h"
#include <cstring>

#define MODULE "BOOT"
using namespace boot;

namespace {

uint32_t currentContext(SwapCtx &x) { return x.at<uint32_t>(kCurrentGuContext); }

/* the display list of the current context, written from its write position; the position is stored back by done() */
struct DisplayList {
    SwapCtx &x;
    uint32_t context;
    uint32_t write;
    explicit DisplayList(SwapCtx &s) : x(s), context(currentContext(s)), write(s.at<uint32_t>(context + kGuListWrite)) {}
    void put(uint32_t word) { x.at<uint32_t>(write) = word; write += 4; }
    void command(uint32_t cmd, uint32_t value) { put(cmd << 24 | (value & 0xFFFFFF)); }
    void floatCommand(uint32_t cmd, uint32_t floatBits) { put(cmd << 24 | floatBits >> 8); }
    uint32_t done() { x.at<uint32_t>(context + kGuListWrite) = write; return write; }
};

uint32_t floatBits(float f) { uint32_t u; std::memcpy(&u, &f, 4); return u; }

/* what the setters may write, for TF_DECOMP_VERIFY: the context block and the start of the free list space */
void regions_list(SwapCtx &x, Regions &out) {
    const uint32_t context = currentContext(x);
    out.push_back({context, 0x200});
    out.push_back({x.at<uint32_t>(context + kGuListWrite), 0x40});
}

/* the wrappers: the same function with the current context as its first argument. Some of those functions return early
 * without touching r2, so r2 is first set as the wrapper's code leaves it (the second argument moved through it, or the upper
 * half of the context pointer's address), and the function's r2 stays. */
enum class WrapperR2 { Kept, SecondArgument, ContextHigh };
void withContext(SwapCtx &x, uint32_t function, int argCount, WrapperR2 r2) {
    const uint32_t a0 = x.arg(0), a1 = x.arg(1), a2 = x.arg(2), a3 = x.arg(3);
    const uint32_t ctx = currentContext(x);
    if (r2 == WrapperR2::SecondArgument) x.ret(a1);
    if (r2 == WrapperR2::ContextHigh) x.ret(kCurrentGuContextHigh);
    switch (argCount) {
    case 1: x.callLocal(function, ctx, a0); break;
    case 2: x.callLocal(function, ctx, a0, a1); break;
    case 3: x.callLocal(function, ctx, a0, a1, a2); break;
    default: x.callLocal(function, ctx, a0, a1, a2, a3); break;
    }
}

}  // namespace

#define WRAPPER(Name, function, target, args, r2)                                                                   \
    static void swap_##Name(SwapCtx &x) { withContext(x, fn::target, args, WrapperR2::r2); }                          \
    static SwapReg reg_##Name({"BOOT." #Name, MODULE, function, swap_##Name, false, regions_list});

WRAPPER(SetParam494, fn::SetParam494, CtxSetParam494, 1, Kept)
WRAPPER(DepthRange, fn::DepthRange, CtxDepthRange, 2, ContextHigh)
WRAPPER(DepthOffset, fn::DepthOffset, CtxDepthOffset, 1, Kept)
WRAPPER(PatchPrimitive, fn::PatchPrimitive, CtxPatchPrimitive, 1, Kept)
WRAPPER(Material, fn::Material, CtxMaterial, 2, ContextHigh)
WRAPPER(ModelColor, fn::ModelColor, CtxModelColor, 4, SecondArgument)
WRAPPER(FrontFace, fn::FrontFace, CtxFrontFace, 1, Kept)
WRAPPER(ShadeModel, fn::ShadeModel, CtxShadeModel, 1, Kept)
WRAPPER(Light, fn::Light, CtxLight, 4, SecondArgument)
WRAPPER(LightColor, fn::LightColor, CtxLightColor, 3, SecondArgument)

/* 08806688 (colour): the current colour, which is the material setting 7 (ambient, diffuse and specular) */
static void swap_Color(SwapCtx &x) { const uint32_t colour = x.arg(0); x.callLocal(fn::CtxMaterial, currentContext(x), 7, colour); }
static SwapReg reg_Color({"BOOT.Color", MODULE, fn::Color, swap_Color, false, regions_list});

/* 08806460, 08806474, 08806484: values kept in the context (+72 a 24-bit colour mask, +76, +80) for later commands */
static void swap_SetColorMaskValue(SwapCtx &x) { x.at<uint32_t>(currentContext(x) + 72) = x.arg(0) & 0xFFFFFF; }
static SwapReg reg_SetColorMaskValue({"BOOT.SetColorMaskValue", MODULE, fn::SetColorMaskValue, swap_SetColorMaskValue, false, regions_list});
static void swap_SetParam4C(SwapCtx &x) { x.at<uint32_t>(currentContext(x) + 76) = x.arg(0); }
static SwapReg reg_SetParam4C({"BOOT.SetParam4C", MODULE, fn::SetParam4C, swap_SetParam4C, false, regions_list});
static void swap_SetParam50(SwapCtx &x) { x.at<uint32_t>(currentContext(x) + 80) = x.arg(0); }
static SwapReg reg_SetParam50({"BOOT.SetParam50", MODULE, fn::SetParam50, swap_SetParam50, false, regions_list});

/* 088064BC (centreX, centreY, width, height): the viewport: half the size as the scale (y flipped), the centre */
static void swap_Viewport(SwapCtx &x) {
    const int32_t centreX = (int32_t)x.arg(0), centreY = (int32_t)x.arg(1), width = (int32_t)x.arg(2), height = (int32_t)x.arg(3);
    DisplayList list(x);
    list.floatCommand(ge::ViewportScaleX, floatBits((float)(width / 2)));
    list.floatCommand(ge::ViewportScaleY, floatBits((float)((int32_t)(0u - (uint32_t)height) / 2)));
    list.floatCommand(ge::ViewportCentreX, floatBits((float)centreX));
    list.floatCommand(ge::ViewportCentreY, floatBits((float)centreY));
    x.ret(list.done());
}
static SwapReg reg_Viewport({"BOOT.Viewport", MODULE, fn::Viewport, swap_Viewport, false, regions_list});

/* 088065B8 (x, y): the screen offset, in 1/16 pixels (the value is not cut to 24 bits, as in the game) */
static void swap_Offset(SwapCtx &x) {
    DisplayList list(x);
    list.put(ge::OffsetX << 24 | x.arg(0) << 4);
    list.put(ge::OffsetY << 24 | x.arg(1) << 4);
    x.ret(list.done());
}
static SwapReg reg_Offset({"BOOT.Offset", MODULE, fn::Offset, swap_Offset, false, regions_list});

/* 0880661C (colour): the material's ambient colour and alpha */
static void swap_Ambient(SwapCtx &x) {
    DisplayList list(x);
    list.command(ge::MaterialAmbientColour, x.arg(0));
    list.command(ge::MaterialAmbientAlpha, x.arg(0) >> 24);
    x.ret(list.done());
}
static SwapReg reg_Ambient({"BOOT.Ambient", MODULE, fn::Ambient, swap_Ambient, false, regions_list});

/* 088066B4 (colour): the scene's ambient light colour and alpha */
static void swap_AmbientColor(SwapCtx &x) {
    DisplayList list(x);
    list.command(ge::AmbientColour, x.arg(0));
    list.command(ge::AmbientAlpha, x.arg(0) >> 24);
    x.ret(list.done());
}
static SwapReg reg_AmbientColor({"BOOT.AmbientColor", MODULE, fn::AmbientColor, swap_AmbientColor, false, regions_list});

/* 088067BC (mode): one colour or separate specular colour; the game's code leaves the command in r2 */
static void swap_LightMode(SwapCtx &x) {
    DisplayList list(x);
    const uint32_t word = ge::LightMode << 24 | (x.arg(0) & 1);
    list.put(word);
    list.done();
    x.ret(word);
}
static SwapReg reg_LightMode({"BOOT.LightMode", MODULE, fn::LightMode, swap_LightMode, false, regions_list});

/* 088067E4 (light; f12, f13, f14): its attenuation, constant / linear / quadratic; r2 is left as f14's bits */
static void swap_LightAtt(SwapCtx &x) {
    const uint32_t base = 3 * x.arg(0);
    DisplayList list(x);
    list.put((ge::LightAttenuation0 + base) << 24 | x.c->f[12].u >> 8);
    list.put((ge::LightAttenuation0 + base + 1) << 24 | x.c->f[13].u >> 8);
    list.put((ge::LightAttenuation0 + base + 2) << 24 | x.c->f[14].u >> 8);
    list.done();
    x.ret(x.c->f[14].u);
}
static SwapReg reg_LightAtt({"BOOT.LightAtt", MODULE, fn::LightAtt, swap_LightAtt, false, regions_list});

/* 08806850 (light, direction (3 floats); f12 exponent, f13 cutoff): a spot light; r2 is left as the cutoff's top 24 bits */
static void swap_LightSpot(SwapCtx &x) {
    const uint32_t light = x.arg(0), direction = x.arg(1);
    DisplayList list(x);
    list.put((ge::SpotExponent0 + light) << 24 | x.c->f[12].u >> 8);
    list.put((ge::SpotCutoff0 + light) << 24 | x.c->f[13].u >> 8);
    for (uint32_t i = 0; i < 3; i++) list.put((ge::LightDirection0 + 3 * light + i) << 24 | x.at<uint32_t>(direction + 4 * i) >> 8);
    list.done();
    x.ret(x.c->f[13].u >> 8);
}
static SwapReg reg_LightSpot({"BOOT.LightSpot", MODULE, fn::LightSpot, swap_LightSpot, false, regions_list});

WRAPPER(TextureMode, fn::TextureMode, CtxTextureMode, 4, SecondArgument)
WRAPPER(Scissor, fn::Scissor, CtxScissor, 4, SecondArgument)

namespace {
/* a one-word setter: the command with the value as given (not cut to 24 bits); r2 is left as the new write position */
void oneWord(SwapCtx &x, uint32_t word) { DisplayList list(x); list.put(word); x.ret(list.done()); }
/* the same, for the setters whose code leaves the command word itself in r2 */
void oneWordReturningIt(SwapCtx &x, uint32_t word) { DisplayList list(x); list.put(word); list.done(); x.ret(word); }
/* a 28-bit address as two commands: its top 4 bits through the address-high command, then the low 24 bits */
void address(DisplayList &list, uint32_t cmd, uint32_t pointer) {
    list.put(ge::AddressHigh << 24 | (pointer >> 24 & 0xF) << 16);
    list.command(cmd, pointer);
}
/* the MIPS "load word right" read the game uses to take a float's top 24 bits in place: keeps the high byte of the command */
uint32_t loadWordRight(SwapCtx &x, uint32_t address, uint32_t into) {
    const uint32_t shift = 8 * (address & 3);
    return (into & ~(0xFFFFFFFFu >> shift)) | (x.at<uint32_t>(address & ~3u) >> shift);
}
}  // namespace

#define ONE_WORD(Name, function, expr, helper)                                                                   \
    static void swap_##Name(SwapCtx &x) { helper(x, expr); }                                                    \
    static SwapReg reg_##Name({"BOOT." #Name, MODULE, function, swap_##Name, false, regions_list});

/* (min, mag) */
ONE_WORD(TextureFilter, fn::TextureFilter, ge::TextureFilter << 24 | x.arg(1) << 8 | x.arg(0), oneWord)
/* (u, v) */
ONE_WORD(TextureWrap, fn::TextureWrap, ge::TextureWrap << 24 | x.arg(1) << 8 | x.arg(0), oneWord)
ONE_WORD(TextureEnvColor, fn::TextureEnvColor, ge::TextureEnvColour << 24 | (x.arg(0) & 0xFFFFFF), oneWordReturningIt)
ONE_WORD(TextureSync, fn::TextureSync, ge::TextureSync << 24, oneWordReturningIt)
ONE_WORD(TextureFlush, fn::TextureFlush, ge::TextureFlush << 24, oneWordReturningIt)
/* (f12 slope) */
ONE_WORD(TextureSlope, fn::TextureSlope, ge::TextureSlope << 24 | x.c->f[12].u >> 8, oneWord)
/* (format, shift, mask, start) */
ONE_WORD(ClutMode, fn::ClutMode, ge::ClutFormat << 24 | x.arg(3) << 16 | x.arg(2) << 8 | x.arg(1) << 2 | x.arg(0), oneWord)
/* (test, reference, mask): one byte each */
ONE_WORD(AlphaFunc, fn::AlphaFunc, ge::AlphaTest << 24 | (x.arg(2) & 0xFF) << 16 | (x.arg(1) & 0xFF) << 8 | x.arg(0), oneWord)
ONE_WORD(DepthFunc, fn::DepthFunc, ge::DepthTest << 24 | x.arg(0), oneWordReturningIt)
ONE_WORD(DepthMask, fn::DepthMask, ge::DepthWriteOff << 24 | x.arg(0), oneWordReturningIt)
/* (test, reference, mask) */
ONE_WORD(StencilFunc, fn::StencilFunc, ge::StencilTest << 24 | x.arg(2) << 16 | x.arg(1) << 8 | x.arg(0), oneWord)
ONE_WORD(LogicalOp, fn::LogicalOp, ge::LogicOperation << 24 | (x.arg(0) & 0xF), oneWordReturningIt)
/* (on fail, on depth fail, on pass) */
ONE_WORD(StencilOp, fn::StencilOp, ge::StencilOperation << 24 | x.arg(2) << 16 | x.arg(1) << 8 | x.arg(0), oneWord)

/* 08806988 (function, alpha use): kept in the context, and sent with the context's higher bits */
static void swap_TextureFunc(SwapCtx &x) {
    const uint32_t function = x.arg(0), alphaUse = x.arg(1);
    DisplayList list(x);
    const uint32_t high = x.at<uint32_t>(list.context + kGuTextureFunctionHigh);
    x.at<uint32_t>(list.context + kGuTextureAlphaUse) = alphaUse;
    x.at<uint32_t>(list.context + kGuTextureFunction) = function;
    list.put(ge::TextureFunction << 24 | high << 16 | alphaUse << 8 | function);
    x.ret(list.done());
}
static SwapReg reg_TextureFunc({"BOOT.TextureFunc", MODULE, fn::TextureFunc, swap_TextureFunc, false, regions_list});

/* 08806A1C (mode; f12 bias): the bias times the scale, cut to a whole number and held to -128..127 */
static void swap_TextureLevelMode(SwapCtx &x) {
    const float scaled = x.c->f[12].f * x.at<float>(kTextureBiasScale);
    int32_t bias = f2i_(scaled, 1);
    const bool below128 = bias < 128;
    bias = bias > -128 ? bias : -128;
    if (!below128) bias = 127;
    DisplayList list(x);
    list.put(ge::TextureLevel << 24 | (uint32_t)(bias & 0xFF) << 16 | x.arg(0));
    x.ret(list.done());
}
static SwapReg reg_TextureLevelMode({"BOOT.TextureLevelMode", MODULE, fn::TextureLevelMode, swap_TextureLevelMode, false, regions_list});

/* 08806A74 (mode, row a, row b): the texture map mode (kept) and the two matrix rows; r2 is left as row b << 8 */
static void swap_TextureMapMode(SwapCtx &x) {
    const uint32_t mode = x.arg(0) & 3, rowA = x.arg(1), rowB = x.arg(2);
    DisplayList list(x);
    const uint32_t projection = x.at<uint32_t>(list.context + kGuTextureProjection);
    x.at<uint32_t>(list.context + kGuTextureMapMode) = mode;
    list.put(ge::TextureMapMode << 24 | projection << 8 | mode);
    list.put(ge::TextureProjection << 24 | rowB << 8 | rowA);
    list.done();
    x.ret(rowB << 8);
}
static SwapReg reg_TextureMapMode({"BOOT.TextureMapMode", MODULE, fn::TextureMapMode, swap_TextureMapMode, false, regions_list});

/* 08806AC4 (projection): kept, and sent with the kept map mode */
static void swap_TextureProjMapMode(SwapCtx &x) {
    const uint32_t projection = x.arg(0) & 3;
    DisplayList list(x);
    const uint32_t mode = x.at<uint32_t>(list.context + kGuTextureMapMode);
    x.at<uint32_t>(list.context + kGuTextureProjection) = projection;
    list.put(ge::TextureMapMode << 24 | projection << 8 | mode);
    x.ret(list.done());
}
static SwapReg reg_TextureProjMapMode({"BOOT.TextureProjMapMode", MODULE, fn::TextureProjMapMode, swap_TextureProjMapMode, false, regions_list});

/* 08806B1C (level, width, height, row width, pixels): one mipmap level's picture (sizes as powers of two), then a flush.
 * r2 is left as the size word without the width. */
static void swap_TextureImage(SwapCtx &x) {
    const uint32_t level = x.arg(0), width = x.arg(1), height = x.arg(2), rowWidth = x.arg(3), pixels = x.arg(4);
    const uint32_t widthPower = 31 - clz_(width), heightPower = 31 - clz_(height);
    DisplayList list(x);
    list.command(ge::TextureAddress0 + level, pixels);
    list.put((ge::TextureWidth0 + level) << 24 | (pixels >> 24 & 0xF) << 16 | rowWidth);
    const uint32_t sizeWithoutWidth = (ge::TextureSize0 + level) << 24 | heightPower << 8;
    list.put(sizeWithoutWidth | widthPower);
    list.put(ge::TextureFlush << 24);
    list.done();
    x.ret(sizeWithoutWidth);
}
static SwapReg reg_TextureImage({"BOOT.TextureImage", MODULE, fn::TextureImage, swap_TextureImage, false, regions_list});

/* 08806B9C (f12 u, f13 v): the texture offset */
static void swap_TextureOffset(SwapCtx &x) {
    DisplayList list(x);
    list.floatCommand(ge::TextureOffsetU, x.c->f[12].u);
    list.floatCommand(ge::TextureOffsetV, x.c->f[13].u);
    x.ret(list.done());
}
static SwapReg reg_TextureOffset({"BOOT.TextureOffset", MODULE, fn::TextureOffset, swap_TextureOffset, false, regions_list});

/* 08806C68 (blocks, palette): load a colour palette (the block count is not cut); r2 is left as the load command */
static void swap_ClutLoad(SwapCtx &x) {
    const uint32_t blocks = x.arg(0), palette = x.arg(1);
    DisplayList list(x);
    list.command(ge::ClutAddress, palette);
    list.put(ge::ClutAddressHigh << 24 | (palette >> 24 & 0xF) << 16);
    list.put(ge::ClutLoad << 24 | blocks);
    list.done();
    x.ret(ge::ClutLoad << 24);
}
static SwapReg reg_ClutLoad({"BOOT.ClutLoad", MODULE, fn::ClutLoad, swap_ClutLoad, false, regions_list});

/* 08806CB8 (f12 near, f13 far, colour): fog; the distance word is 1 / (far - near), or 0 when they are equal */
static void swap_Fog(SwapCtx &x) {
    const float nearValue = x.c->f[12].f, farValue = x.c->f[13].f;
    const uint32_t colour = x.arg(0);
    const float range = farValue - nearValue;
    float distance = 0.0f;
    if (0.0f < range || range < 0.0f) distance = x.at<float>(kFogOne) / range;
    DisplayList list(x);
    list.command(ge::FogColour, colour);
    list.floatCommand(ge::FogFar, x.c->f[13].u);
    list.floatCommand(ge::FogDistance, floatBits(distance));
    list.done();
    x.ret(ge::FogDistance << 24);
}
static SwapReg reg_Fog({"BOOT.Fog", MODULE, fn::Fog, swap_Fog, false, regions_list});

/* 08806D3C (test, reference, mask): the colour test (the test value is not cut) */
static void swap_ColorFunc(SwapCtx &x) {
    DisplayList list(x);
    list.put(ge::ColourTest << 24 | x.arg(0));
    list.command(ge::ColourReference, x.arg(1));
    list.command(ge::ColourTestMask, x.arg(2));
    list.done();
    x.ret(ge::ColourTestMask << 24);
}
static SwapReg reg_ColorFunc({"BOOT.ColorFunc", MODULE, fn::ColorFunc, swap_ColorFunc, false, regions_list});

/* 08806E08 (mask): which colour bits and which alpha bits are not written */
static void swap_PixelMask(SwapCtx &x) {
    DisplayList list(x);
    list.command(ge::PixelMaskColour, x.arg(0));
    list.put(ge::PixelMaskAlpha << 24 | x.arg(0) >> 24);
    x.ret(list.done());
}
static SwapReg reg_PixelMask({"BOOT.PixelMask", MODULE, fn::PixelMask, swap_PixelMask, false, regions_list});

/* 08806F14 (operation, source, destination, fixed source, fixed destination): blending */
static void swap_BlendFunc(SwapCtx &x) {
    DisplayList list(x);
    list.put(ge::Blend << 24 | x.arg(0) << 8 | x.arg(2) << 4 | x.arg(1));
    list.command(ge::BlendFixedA, x.arg(3));
    list.command(ge::BlendFixedB, x.arg(4));
    list.done();
    x.ret(ge::BlendFixedB << 24);
}
static SwapReg reg_BlendFunc({"BOOT.BlendFunc", MODULE, fn::BlendFunc, swap_BlendFunc, false, regions_list});

/* 08806F6C (bone, matrix): one bone's 4x3 matrix (rows of a 4x4 one); the first word is the game's own 0xFF000000.
 * r2 is left as the upper half of the context pointer's address. */
static void swap_BoneMatrix(SwapCtx &x) {
    const uint32_t bone = x.arg(0), matrix = x.arg(1);
    DisplayList list(x);
    list.put(0xFF000000u);
    list.put(ge::BoneMatrixNumber << 24 | bone * 12);
    for (uint32_t row = 0; row < 4; row++)
        for (uint32_t column = 0; column < 3; column++)
            list.put(loadWordRight(x, matrix + 16 * row + 4 * column + 1, ge::BoneMatrixData << 24));
    list.done();
    x.ret(kCurrentGuContextHigh);
}
static SwapReg reg_BoneMatrix({"BOOT.BoneMatrix", MODULE, fn::BoneMatrix, swap_BoneMatrix, false, regions_list});

/* 08806300 (four values): kept in the context for sprite drawing */
static void swap_SetSpriteSize(SwapCtx &x) {
    const uint32_t context = currentContext(x);
    x.at<uint32_t>(context + kGuSpriteSize + 12) = x.arg(3);
    for (int i = 0; i < 3; i++) x.at<uint32_t>(context + kGuSpriteSize + 4 * i) = x.arg(i);
}
static SwapReg reg_SetSpriteSize({"BOOT.SetSpriteSize", MODULE, fn::SetSpriteSize, swap_SetSpriteSize, false, regions_list});

/* 0880631C (seven values): draws a sprite through the context function, then hands the list on */
static void swap_DrawSprite(SwapCtx &x) {
    uint32_t a[7];
    for (int i = 0; i < 7; i++) a[i] = x.arg(i);
    x.callLocal(fn::CtxDrawSprite, currentContext(x), a[0], a[1], a[2], a[3], a[4], a[5], a[6]);
    x.callLocal(fn::UpdateListEnd);
}
static SwapReg reg_DrawSprite({"BOOT.DrawSprite", MODULE, fn::DrawSprite, swap_DrawSprite, false, regions_list});

namespace {
/* the commands before a drawing command: vertex format, index and vertex addresses, each only when not zero.
 * Returns what the game's code leaves in r2 when nothing after changes it. */
uint32_t drawingSetup(DisplayList &list, uint32_t vertexType, uint32_t indices, uint32_t vertices, uint32_t r2) {
    if (vertexType) { list.command(ge::VertexType, vertexType); r2 = list.write; }
    if (indices) address(list, ge::IndexAddress, indices);
    if (vertices) { address(list, ge::VertexAddress, vertices); r2 = ge::VertexAddress << 24; }
    return r2;
}
}  // namespace

/* 08805FA0 (primitive, vertex type, count, indices, vertices): draw */
static void swap_DrawArray(SwapCtx &x) {
    const uint32_t primitive = x.arg(0), count = x.arg(2);
    DisplayList list(x);
    drawingSetup(list, x.arg(1), x.arg(3), x.arg(4), 0);
    list.put(ge::Primitive << 24 | (primitive & 7) << 16 | count);
    list.done();
    x.callLocal(fn::UpdateListEnd);
}
static SwapReg reg_DrawArray({"BOOT.DrawArray", MODULE, fn::DrawArray, swap_DrawArray, false, regions_list});

/* 08806070 (primitive, vertex type, count, times, indices, vertices): the same drawing command several times */
static void swap_DrawArrayN(SwapCtx &x) {
    const uint32_t primitive = x.arg(0), count = x.arg(2);
    const int32_t times = (int32_t)x.arg(3);
    DisplayList list(x);
    drawingSetup(list, x.arg(1), x.arg(4), x.arg(5), 0);
    for (int32_t i = 0; i < times; i++) list.put(ge::Primitive << 24 | (primitive & 7) << 16 | count);
    list.done();
    x.callLocal(fn::UpdateListEnd);
}
static SwapReg reg_DrawArrayN({"BOOT.DrawArrayN", MODULE, fn::DrawArrayN, swap_DrawArrayN, false, regions_list});

/* 08806158 (vertex type, u count, v count, indices, vertices): a curved (Bezier) surface */
static void swap_DrawBezier(SwapCtx &x) {
    const uint32_t uCount = x.arg(1), vCount = x.arg(2);
    DisplayList list(x);
    drawingSetup(list, x.arg(0), x.arg(3), x.arg(4), 0);
    list.put(ge::Bezier << 24 | vCount << 8 | uCount);
    list.done();
    x.callLocal(fn::UpdateListEnd);
}
static SwapReg reg_DrawBezier({"BOOT.DrawBezier", MODULE, fn::DrawBezier, swap_DrawBezier, false, regions_list});

/* 08806224 (vertex type, u count, v count, u edges, v edges, indices, vertices): a spline surface */
static void swap_DrawSpline(SwapCtx &x) {
    const uint32_t uCount = x.arg(1), vCount = x.arg(2), uEdges = x.arg(3), vEdges = x.arg(4);
    DisplayList list(x);
    drawingSetup(list, x.arg(0), x.arg(5), x.arg(6), 0);
    list.put(ge::Spline << 24 | vEdges << 18 | uEdges << 16 | vCount << 8 | uCount);
    list.done();
    x.callLocal(fn::UpdateListEnd);
}
static SwapReg reg_DrawSpline({"BOOT.DrawSpline", MODULE, fn::DrawSpline, swap_DrawSpline, false, regions_list});

/* 08805EC4 (vertex type, count, indices, vertices): start an object with a bounding box test. Two words are kept free after
 * the box command (an address-high and a conditional jump, filled in when the object ends) and their place is pushed on the
 * context's object stack. */
static void swap_BeginObject(SwapCtx &x) {
    const uint32_t count = x.arg(1);
    DisplayList list(x);
    const uint32_t r2 = drawingSetup(list, x.arg(0), x.arg(2), x.arg(3), x.c->r[2]);
    list.put(ge::BoundingBox << 24 | count);
    const uint32_t reserved = list.write;
    list.write += 8;
    list.done();
    const uint32_t depth = x.at<uint32_t>(list.context + kGuObjectDepth);
    x.at<uint32_t>(list.context + kGuObjectDepth) = depth + 1;
    x.at<uint32_t>(list.context + kGuObjectStack + 4 * depth) = reserved;
    x.at<uint32_t>(reserved) = ge::AddressHigh << 24;
    x.at<uint32_t>(reserved + 4) = ge::ConditionalJump << 24;
    x.ret(r2);
}
static SwapReg reg_BeginObject({"BOOT.BeginObject", MODULE, fn::BeginObject, swap_BeginObject, false, regions_list});

/* 08806378 (format, source x, source y, width, height, source row width, source, destination x, then on the stack:
 * destination y, destination row width, destination): a block copy in video memory. Nothing is sent when either x plus the
 * width reaches 1024. r2 is left as the destination-width command. */
static void swap_CopyImage(SwapCtx &x) {
    const uint32_t format = x.arg(0), sourceX = x.arg(1), sourceY = x.arg(2), width = x.arg(3), height = x.arg(4);
    const uint32_t sourceRow = x.arg(5), source = x.arg(6), destinationX = x.arg(7);
    const uint32_t sp = x.c->r[29];
    const uint32_t destinationY = x.at<uint32_t>(sp), destinationRow = x.at<uint32_t>(sp + 4), destination = x.at<uint32_t>(sp + 8);
    x.ret(ge::CopyDestinationWidth << 24);
    if (((sourceX + width) | (destinationX + width)) & ~0x3FFu) return;
    DisplayList list(x);
    list.command(ge::CopySource, source);
    list.put(ge::CopySourceWidth << 24 | (source >> 24 & 0xF) << 16 | sourceRow);
    list.put(ge::CopySourcePosition << 24 | sourceY << 10 | sourceX);
    list.command(ge::CopyDestination, destination);
    list.put(ge::CopyDestinationWidth << 24 | (destination >> 24 & 0xF) << 16 | destinationRow);
    list.put(ge::CopyDestinationPosition << 24 | destinationY << 10 | destinationX);
    list.put(ge::CopySize << 24 | (height - 1) << 10 | (width - 1));
    list.put(ge::CopyStart << 24 | (format == 3 ? 1u : 0u));
    list.done();
}
static SwapReg reg_CopyImage({"BOOT.CopyImage", MODULE, fn::CopyImage, swap_CopyImage, false, regions_list});

/* 08807034 (index; f12 weight): one morph weight, after the game's own 0xFF000000 word */
static void swap_MorphWeight(SwapCtx &x) {
    DisplayList list(x);
    list.put(0xFF000000u);
    list.put((ge::MorphWeight0 + x.arg(0)) << 24 | x.c->f[12].u >> 8);
    list.done();
}
static SwapReg reg_MorphWeight({"BOOT.MorphWeight", MODULE, fn::MorphWeight, swap_MorphWeight, false, regions_list});
