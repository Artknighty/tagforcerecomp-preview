/* BOOT's graphics list library (a "GU" layer over the PSP's graphics chip, the GE): functions that set one piece of drawing state by
 * appending commands to the current display list. See gu.cpp. */
#pragma once
#include "boot.h"

namespace boot {
namespace fn {
/* the functions decompiled here, in address order */
constexpr uint32_t BeginObject = off(0x08805EC4);
constexpr uint32_t DrawArray = off(0x08805FA0);
constexpr uint32_t DrawArrayN = off(0x08806070);
constexpr uint32_t DrawBezier = off(0x08806158);
constexpr uint32_t DrawSpline = off(0x08806224);
constexpr uint32_t SetSpriteSize = off(0x08806300);
constexpr uint32_t DrawSprite = off(0x0880631C);
constexpr uint32_t CopyImage = off(0x08806378);
constexpr uint32_t SetColorMaskValue = off(0x08806460);
constexpr uint32_t SetParam4C = off(0x08806474);
constexpr uint32_t SetParam50 = off(0x08806484);
constexpr uint32_t SetParam494 = off(0x08806494);
constexpr uint32_t Viewport = off(0x088064BC);
constexpr uint32_t DepthRange = off(0x08806564);
constexpr uint32_t DepthOffset = off(0x08806590);
constexpr uint32_t Offset = off(0x088065B8);
constexpr uint32_t PatchPrimitive = off(0x088065F4);
constexpr uint32_t Ambient = off(0x0880661C);
constexpr uint32_t Material = off(0x0880665C);
constexpr uint32_t Color = off(0x08806688);
constexpr uint32_t AmbientColor = off(0x088066B4);
constexpr uint32_t ModelColor = off(0x088066F4);
constexpr uint32_t FrontFace = off(0x08806730);
constexpr uint32_t ShadeModel = off(0x08806758);
constexpr uint32_t Light = off(0x08806780);
constexpr uint32_t LightMode = off(0x088067BC);
constexpr uint32_t LightAtt = off(0x088067E4);
constexpr uint32_t LightSpot = off(0x08806850);
constexpr uint32_t LightColor = off(0x088068EC);
constexpr uint32_t TextureMode = off(0x08806920);
constexpr uint32_t TextureFilter = off(0x0880695C);
constexpr uint32_t TextureFunc = off(0x08806988);
constexpr uint32_t TextureEnvColor = off(0x088069C8);
constexpr uint32_t TextureWrap = off(0x088069F0);
constexpr uint32_t TextureLevelMode = off(0x08806A1C);
constexpr uint32_t TextureMapMode = off(0x08806A74);
constexpr uint32_t TextureProjMapMode = off(0x08806AC4);
constexpr uint32_t TextureSync = off(0x08806AFC);
constexpr uint32_t TextureImage = off(0x08806B1C);
constexpr uint32_t TextureOffset = off(0x08806B9C);
constexpr uint32_t TextureFlush = off(0x08806BE0);
constexpr uint32_t TextureSlope = off(0x08806C00);
constexpr uint32_t ClutMode = off(0x08806C2C);
constexpr uint32_t ClutLoad = off(0x08806C68);
constexpr uint32_t Fog = off(0x08806CB8);
constexpr uint32_t ColorFunc = off(0x08806D3C);
constexpr uint32_t AlphaFunc = off(0x08806D84);
constexpr uint32_t DepthFunc = off(0x08806DC0);
constexpr uint32_t DepthMask = off(0x08806DE4);
constexpr uint32_t PixelMask = off(0x08806E08);
constexpr uint32_t Scissor = off(0x08806E48);
constexpr uint32_t StencilFunc = off(0x08806E84);
constexpr uint32_t LogicalOp = off(0x08806EB8);
constexpr uint32_t StencilOp = off(0x08806EE0);
constexpr uint32_t BlendFunc = off(0x08806F14);
constexpr uint32_t BoneMatrix = off(0x08806F6C);
constexpr uint32_t MorphWeight = off(0x08807034);
/* the same settings, taking the context explicitly (the wrappers pass the current context); see gu_context.cpp */
constexpr uint32_t CtxSetParam494 = off(0x088077BC);
constexpr uint32_t CtxDepthRange = off(0x08807B18);
constexpr uint32_t CtxDepthOffset = off(0x08807BC0);
constexpr uint32_t CtxPatchPrimitive = off(0x08807C6C);
constexpr uint32_t CtxModelColor = off(0x08807CDC);
constexpr uint32_t CtxMaterial = off(0x08807D40);
constexpr uint32_t CtxFrontFace = off(0x08807DD0);
constexpr uint32_t CtxLight = off(0x08807DFC);
constexpr uint32_t CtxLightColor = off(0x08807E90);
constexpr uint32_t CtxShadeModel = off(0x08808058);
constexpr uint32_t CtxDrawSprite = off(0x0880763C);
constexpr uint32_t CtxTextureMode = off(0x08807F94);
constexpr uint32_t CtxScissor = off(0x08807FD8);
constexpr uint32_t CtxSignal = off(0x08807070);
constexpr uint32_t CtxLightColorDiffuse = off(0x08807EE4), CtxLightColorSpecular = off(0x08807F38), CtxLightColorDiffuseSpecular = off(0x08807F50);
constexpr uint32_t SignalHandler = off(0x08808084), FinishHandler = off(0x08808100), InitContexts = off(0x08808130);
constexpr uint32_t SetDisplayHooks = off(0x08805754);
constexpr uint32_t DebugOpen = off(0x088086F0), DebugToggle = off(0x0880874C), DebugSetDisplay = off(0x08808760), DebugSetDraw = off(0x0880877C);
constexpr uint32_t SetVblankHandler = off(0x08808790);
/* hands the list written so far to the graphics chip when drawing straight to it */
constexpr uint32_t UpdateListEnd = off(0x0880823C);
/* batch 06: the current-context setters, buffers, status and callbacks (gu_state.cpp) */
constexpr uint32_t PatchDivide = off(0x08805690);
constexpr uint32_t ColorMaterial = off(0x088056BC);
constexpr uint32_t SpecularPower = off(0x088056E4);
constexpr uint32_t TextureScale = off(0x08805710);
constexpr uint32_t Term = off(0x088057C0);
constexpr uint32_t SyncAll = off(0x08805838);
constexpr uint32_t GetMemory = off(0x08805854);
constexpr uint32_t CheckList = off(0x088058FC);
constexpr uint32_t Signal = off(0x08805960);
constexpr uint32_t SetCallback = off(0x08805998);
constexpr uint32_t Break = off(0x088059D4);
constexpr uint32_t Continue = off(0x088059F4);
constexpr uint32_t SetStateWord16 = off(0x08805A10);
constexpr uint32_t SendStallAddress = off(0x08805ACC);
constexpr uint32_t Display = off(0x08805AE8);
constexpr uint32_t DrawBufferAll = off(0x08805B54);
constexpr uint32_t DrawBuffer = off(0x08805BC8);
constexpr uint32_t DrawBufferList = off(0x08805C84);
constexpr uint32_t DepthBuffer = off(0x08805CD4);
constexpr uint32_t Enable = off(0x08805D28);
constexpr uint32_t Disable = off(0x08805D80);
constexpr uint32_t SetStatus = off(0x08805DDC);
constexpr uint32_t GetStatus = off(0x08805E68);
constexpr uint32_t GetAllStatus = off(0x08805E8C);
constexpr uint32_t SetMatrix = off(0x08805E98);
constexpr uint32_t DisplayBuffers = off(0x08805160);
constexpr uint32_t SyncWait = off(0x08804DB0);
constexpr uint32_t CtxSwitch = off(0x0880712C);
constexpr uint32_t CtxSetMatrix = off(0x08807338);
/* batch 07: frame steps, buffers, sending lists (gu_frame.cpp) */
constexpr uint32_t WaitSignal = off(0x08804F54);
constexpr uint32_t CallList = off(0x08805008);
constexpr uint32_t SendList = off(0x088050BC);
constexpr uint32_t SwapBuffers = off(0x0880523C);
constexpr uint32_t DrawBufferSet = off(0x08805304);
constexpr uint32_t SetAllStatus = off(0x0880541C);
constexpr uint32_t SetDither = off(0x088054C8);
constexpr uint32_t EndObject = off(0x088055F4);
}  // namespace fn

/* the current graphics context (a pointer); its word at +8 is where the next command is written in the display list */
constexpr uint32_t kCurrentGuContext = 0x088EF5E8;
constexpr uint32_t kGuListWrite = 8;
/* the upper half the game's code loads to reach that pointer (some functions leave it in r2) */
constexpr uint32_t kCurrentGuContextHigh = 0x088F0000;
/* the library's state block: +12 not drawing straight to the chip, +24 the chip's list id, +72 the current context pointer
 * (kCurrentGuContext); then five contexts of 252 bytes from 0x088EF5EC */
constexpr uint32_t kGuState = 0x088EF5A0, kGuStateDirectOff = 12, kGuStateListId = 24;
constexpr uint32_t kGuContexts = 0x088EF5EC, kGuContextSize = 252, kGuContextCount = 5;
constexpr uint32_t kGuPending = 0x088EF570;   /* two words cleared at start */
/* the game's signal (+0) and finish (+4) callbacks, and (+44) the event flag the signal callback sets */
constexpr uint32_t kGuCallbacks = 0x088EF570;
constexpr uint32_t kGuBreakParam = 0x088EF560;   /* filled in by sceGeBreak */
constexpr uint32_t kGuDisplayHooks = 0x088EFAD8;   /* four functions: flush, toggle, display settings, drawing settings */
/* in the state block: +0 started, +8 display on, +16 (set by SetStateWord16), +20 video memory base, +32 the chip callback id,
 * +36 pixel format, +40 display buffer width, +44/+48 draw / display buffer, +52/+56 depth buffer and its width,
 * +60/+64 screen width and height, +68 the enabled-state bits */
constexpr uint32_t kGuStateBits = 68;
/* the debug text screen: its video memory address, its settings, whether it is shown and opened */
constexpr uint32_t kDebugVram = 0x088F7EF8, kDebugDisplay = 0x088F7EFC, kDebugDrawSize = 0x088F7F00, kDebugDisplaySize = 0x088F7F08;
constexpr uint32_t kDebugShown = 0x088EFEE8, kDebugOpened = 0x088EFEEC;
constexpr uint32_t kDebugHooks[4] = {0x0880847C, 0x0880874C, 0x08808760, 0x0880877C};   /* flush, toggle, display, draw */
/* the light-colour jump table (its address is what some paths leave in r2) */
constexpr uint32_t kLightColorTable = 0x08870BF0;
/* the vertical-blank interrupt number */
constexpr uint32_t kVblankInterrupt = 30;
/* context words */
constexpr uint32_t kGuScissorOn = 36, kGuScissor = 40;   /* x0, y0, x1, y1 */
constexpr uint32_t kGuDepthNear = 84, kGuDepthFar = 88, kGuDepthOffset = 92;
/* other context words used here */
constexpr uint32_t kGuSpriteSize = 56;         /* 4 words kept for sprite drawing */
constexpr uint32_t kGuTextureFunctionHigh = 96; /* bits kept above the texture function's two settings */
constexpr uint32_t kGuTextureFunction = 100, kGuTextureAlphaUse = 104;
constexpr uint32_t kGuTextureProjection = 108, kGuTextureMapMode = 112;
constexpr uint32_t kGuObjectDepth = 116, kGuObjectStack = 120;
/* floats the game reads: the texture level bias scale and the fog's 1.0 */
constexpr uint32_t kTextureBiasScale = 0x088E99A4, kFogOne = 0x088E99A8;

/* graphics chip commands: the top byte of a 32-bit list word, the value in the low 24 bits */
namespace ge {
constexpr uint32_t ViewportScaleX = 0x42, ViewportScaleY = 0x43, ViewportCentreX = 0x45, ViewportCentreY = 0x46;
constexpr uint32_t OffsetX = 0x4C, OffsetY = 0x4D;
constexpr uint32_t MaterialEmissive = 0x54, MaterialAmbient = 0x55, MaterialDiffuse = 0x56, MaterialSpecular = 0x57, MaterialAlpha = 0x58;
constexpr uint32_t SceneAmbient = 0x5C, SceneAmbientAlpha = 0x5D;
constexpr uint32_t Signal = 0x0E, End = 0x0C, Finish = 0x0F, Region1 = 0x15, Region2 = 0x16, PatchPrimitive = 0x37, ShadeMode = 0x50;
constexpr uint32_t ViewportScaleZ = 0x44, ViewportCentreZ = 0x47, LightType0 = 0x5F, LightPosition0 = 0x63, LightAmbient0 = 0x8F;
constexpr uint32_t FrontFace = 0x9B, TextureMode = 0xC2, TextureFormat = 0xC3, Scissor1 = 0xD4, Scissor2 = 0xD5, MinDepth = 0xD6, MaxDepth = 0xD7;
constexpr uint32_t Jump = 0x08, PatchDivide = 0x36, TextureScaleU = 0x48, TextureScaleV = 0x49, MaterialUpdate = 0x53, SpecularPower = 0x5B;
constexpr uint32_t FramebufferPointer = 0x9C, FramebufferWidth = 0x9D, DepthBufferPointer = 0x9E, DepthBufferWidth = 0x9F, FramebufferFormat = 0xD2;
constexpr uint32_t Call = 0x0A, SignalCall = 0x11, Dither0 = 0xE2;
constexpr uint32_t LightMode = 0x5E;
constexpr uint32_t LightDirection0 = 0x6F;    /* + 3 per light: x, y, z */
constexpr uint32_t LightAttenuation0 = 0x7B;  /* + 3 per light: constant, linear, quadratic */
constexpr uint32_t VertexAddress = 0x01, IndexAddress = 0x02, Primitive = 0x04, Bezier = 0x05, Spline = 0x06;
constexpr uint32_t BoundingBox = 0x07, ConditionalJump = 0x09, AddressHigh = 0x10, VertexType = 0x12;
constexpr uint32_t MorphWeight0 = 0x2C, BoneMatrixNumber = 0x2A, BoneMatrixData = 0x2B, TextureOffsetU = 0x4A, TextureOffsetV = 0x4B;
constexpr uint32_t ClutAddress = 0xB0, ClutAddressHigh = 0xB1, CopySource = 0xB2, CopySourceWidth = 0xB3;
constexpr uint32_t CopyDestination = 0xB4, CopyDestinationWidth = 0xB5, TextureAddress0 = 0xA0, TextureWidth0 = 0xA8;
constexpr uint32_t TextureSize0 = 0xB8, TextureMapMode = 0xC0, TextureProjection = 0xC1, ClutLoad = 0xC4, ClutFormat = 0xC5;
constexpr uint32_t TextureFilter = 0xC6, TextureWrap = 0xC7, TextureLevel = 0xC8, TextureFunction = 0xC9;
constexpr uint32_t TextureEnvColour = 0xCA, TextureFlush = 0xCB, TextureSync = 0xCC, FogFar = 0xCD, FogDistance = 0xCE;
constexpr uint32_t FogColour = 0xCF, TextureSlope = 0xD0, ColourTest = 0xD8, ColourReference = 0xD9, ColourTestMask = 0xDA;
constexpr uint32_t AlphaTest = 0xDB, StencilTest = 0xDC, StencilOperation = 0xDD, DepthTest = 0xDE, Blend = 0xDF;
constexpr uint32_t BlendFixedA = 0xE0, BlendFixedB = 0xE1, LogicOperation = 0xE6, DepthWriteOff = 0xE7;
constexpr uint32_t PixelMaskColour = 0xE8, PixelMaskAlpha = 0xE9, CopyStart = 0xEA, CopySourcePosition = 0xEB;
constexpr uint32_t CopyDestinationPosition = 0xEC, CopySize = 0xEE;
constexpr uint32_t SpotExponent0 = 0x87, SpotCutoff0 = 0x8B;   /* + 1 per light */
}  // namespace ge

inline uint32_t currentContext(SwapCtx &x) { return x.at<uint32_t>(kCurrentGuContext); }

/* a context's display list, written from its write position; the position is stored back by done() */
struct DisplayList {
    SwapCtx &x;
    uint32_t context;
    uint32_t write;
    explicit DisplayList(SwapCtx &s) : DisplayList(s, currentContext(s)) {}
    DisplayList(SwapCtx &s, uint32_t ctx) : x(s), context(ctx), write(s.at<uint32_t>(ctx + kGuListWrite)) {}
    void put(uint32_t word) { x.at<uint32_t>(write) = word; write += 4; }
    void command(uint32_t cmd, uint32_t value) { put(cmd << 24 | (value & 0xFFFFFF)); }
    void floatCommand(uint32_t cmd, uint32_t floatBits) { put(cmd << 24 | floatBits >> 8); }
    uint32_t done() { x.at<uint32_t>(context + kGuListWrite) = write; return write; }
};

}  // namespace boot
