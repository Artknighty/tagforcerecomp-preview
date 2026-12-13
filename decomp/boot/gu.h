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
/* the same settings, taking the context explicitly (not decompiled yet; the wrappers below pass the current context) */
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
/* hands the list written so far to the graphics chip when drawing straight to it (not decompiled yet) */
constexpr uint32_t UpdateListEnd = off(0x0880823C);
}  // namespace fn

/* the current graphics context (a pointer); its word at +8 is where the next command is written in the display list */
constexpr uint32_t kCurrentGuContext = 0x088EF5E8;
constexpr uint32_t kGuListWrite = 8;
/* the upper half the game's code loads to reach that pointer (some functions leave it in r2) */
constexpr uint32_t kCurrentGuContextHigh = 0x088F0000;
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
constexpr uint32_t AmbientColour = 0x55, AmbientAlpha = 0x58;
constexpr uint32_t MaterialAmbientColour = 0x5C, MaterialAmbientAlpha = 0x5D;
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

}  // namespace boot
