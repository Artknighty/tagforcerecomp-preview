/* Shared declarations for the conversion machine module. */
#pragma once
#include "../common/swap.h"
#include "../common/ehsys.h"
#include <stddef.h>
#include <stdint.h>

#define MODULE "libconv_machine"
namespace nid = ehsys::nid;

namespace libconv_machine {

constexpr uint32_t kBase = 0x08EFCA00;
constexpr uint32_t off(uint32_t address) { return address - kBase; }

namespace fn {
constexpr uint32_t ModuleEntry = off(0x08EFCA00);
constexpr uint32_t ConvInit = off(0x08EFCA08);
constexpr uint32_t ConvUpdate = off(0x08EFCABC);
constexpr uint32_t Term = off(0x08EFCBDC);
constexpr uint32_t CompareResources12 = off(0x08EFCCE4);
constexpr uint32_t FindResource12 = off(0x08EFCCF4);
constexpr uint32_t ResetResources = off(0x08EFCD60);
constexpr uint32_t LoadPoll = off(0x08EFCDFC);
constexpr uint32_t GetPackResource = off(0x08EFCF64);
constexpr uint32_t GetResource = off(0x08EFD090);
constexpr uint32_t GetModel = off(0x08EFD264);
constexpr uint32_t PackLoaded = off(0x08EFD3D4);
constexpr uint32_t CompareResources = off(0x08EFD464);
constexpr uint32_t FindResource = off(0x08EFD474);
constexpr uint32_t ModuleLoaded = off(0x08EFD4F0);
constexpr uint32_t Draw = off(0x08EFD550);
constexpr uint32_t DrawBackground = off(0x08EFD940);
constexpr uint32_t DrawMachine = off(0x08EFDAC8);
constexpr uint32_t DrawAnimation = off(0x08EFDB98);
constexpr uint32_t DrawMessage = off(0x08EFDCe4);
constexpr uint32_t DrawCards = off(0x08EFDED8);
constexpr uint32_t DrawFlash = off(0x08EFE5A4);
constexpr uint32_t DrawDim = off(0x08EFE77C);
constexpr uint32_t DrawName = off(0x08EFE840);
constexpr uint32_t DrawHint = off(0x08EFE95C);
constexpr uint32_t InitGraphics = off(0x08EFE9F8);
constexpr uint32_t Begin3D = off(0x08EFEE28);
constexpr uint32_t DrawLid = off(0x08EFF000);
constexpr uint32_t DrawCard3D = off(0x08EFF1EC);
constexpr uint32_t DrawResult3D = off(0x08EFF300);
constexpr uint32_t AllocateModel = off(0x08EFF430);
constexpr uint32_t FreeModel = off(0x08EFF440);
constexpr uint32_t CardTextureHook = off(0x08EFF450);
constexpr uint32_t SetCamera = off(0x08EFF5F4);
constexpr uint32_t CloseLid = off(0x08EFF700);
constexpr uint32_t Intro = off(0x08EFF74C);
constexpr uint32_t Select = off(0x08EFFB78);
constexpr uint32_t Insert = off(0x08EFFE34);
constexpr uint32_t Convert = off(0x08F000D8);
constexpr uint32_t Result = off(0x08F00AE0);
constexpr uint32_t Ask = off(0x08F0101C);
constexpr uint32_t PickCard = off(0x08F0122C);
constexpr uint32_t SetMeter = off(0x08F0128C);
constexpr uint32_t SetAnimation = off(0x08F0130C);
constexpr uint32_t GetAnimation = off(0x08F01374);
constexpr uint32_t AnimationLength = off(0x08F0139C);
constexpr uint32_t PlayAnimationSounds = off(0x08F01408);
}  // namespace fn

struct PackResource {
    uint16_t id;
    uint16_t padding;
    uint32_t buffer;
    uint32_t pathFormat;
};
static_assert(sizeof(PackResource) == 12, "PackResource layout");

struct Resource12 {
    uint16_t id;
    uint16_t padding;
    uint32_t data;
    uint32_t name;
};
static_assert(sizeof(Resource12) == 12, "Resource12 layout");

struct ResourceHeader {
    uint16_t id;
    uint16_t unknown02;
};
static_assert(sizeof(ResourceHeader) == 4, "ResourceHeader layout");

struct Resource16 {
    uint16_t id;
    uint16_t unknown02;
    uint32_t buffer;
    uint32_t pathFormat;
    uint32_t unknown0C;
};
static_assert(sizeof(Resource16) == 16, "Resource16 layout");

struct Resource20 {
    uint16_t id;
    uint16_t unknown02;
    uint32_t model;
    uint32_t modelSource;
    uint32_t modelMetadata;
    uint32_t modelCompanion;
};
static_assert(sizeof(Resource20) == 20, "Resource20 layout");

struct CardPool {
    uint32_t cardIds;
    uint32_t count;
};
static_assert(sizeof(CardPool) == 8, "CardPool layout");

struct AnimationEntry {
    uint16_t resourceId;
    uint16_t interval;
};
static_assert(sizeof(AnimationEntry) == 4, "AnimationEntry layout");

struct FlyingCard {
    float x;
    float y;
    float z;
    uint32_t state;
    int32_t timer;
};
static_assert(sizeof(FlyingCard) == 20, "flying card layout");

struct ConversionOutput {
    float x;
    float y;
    float z;
    uint32_t shown;
    float rotationX;
    float rotationZ;
};
static_assert(sizeof(ConversionOutput) == 24, "conversion output layout");

struct CameraVector {
    float x;
    float y;
    float z;
    float w;
};
static_assert(sizeof(CameraVector) == 16, "CameraVector layout");

struct CameraPreset {
    float translation[3];
    float fieldOfViewDegrees;
    float nearClipDistance;
    float farClipDistance;
    uint8_t unknown0018[8];
    CameraVector eyePosition;
};
static_assert(offsetof(CameraPreset, fieldOfViewDegrees) == 0x0C, "camera field of view offset");
static_assert(offsetof(CameraPreset, eyePosition) == 0x20, "camera eye position offset");
static_assert(sizeof(CameraPreset) == 48, "CameraPreset layout");

struct ModelResourceState {
    uint8_t unknown0000[0x20];
    float unknown0020;
};
static_assert(offsetof(ModelResourceState, unknown0020) == 0x20, "model state property offset");

struct Vector3 {
    float x;
    float y;
    float z;
};
static_assert(sizeof(Vector3) == 12, "Vector3 layout");

struct Card3DState {
    Vector3 translation;
    uint32_t unknown000C;
    int32_t unknown0010;
};
static_assert(offsetof(Card3DState, unknown0010) == 0x10, "card 3D state offset");

struct Result3DState {
    Vector3 translation;
    uint32_t unknown000C;
    float unknown0010;
    float unknown0014;
};
static_assert(offsetof(Result3DState, unknown0014) == 0x14, "result 3D state offset");

struct ModelDrawSetup {
    uint32_t unknown0000;
    uint32_t unknown0004;
    uint8_t unknown0008[0x2C];
};
static_assert(sizeof(ModelDrawSetup) == 52, "model draw setup layout");

struct PackLoadState {
    uint8_t unknown0000[0xC70];
    uint8_t flags;
};
static_assert(offsetof(PackLoadState, flags) == 0xC70, "PackLoadState flags offset");

struct ConversionRuntimeState {
    uint8_t unknown0000[0x5F80];
    uint16_t flowState;
    uint16_t step;
    uint16_t termStep;
    uint8_t unknown5F86[2];
    uint32_t selectedCardCount;
    uint16_t selectedCards[10];
    uint8_t unknown5FA0[0xB4];
    uint16_t currentCardId;
    uint8_t glow;
    uint8_t zoom;
    uint8_t unknown6058[2];
    uint16_t nameX;
    uint8_t nameFontWidth;
    uint8_t unknown605D;
    uint16_t messageTextLength;
    uint16_t messageCharacterCount;
    uint16_t messageText[504];
    uint8_t typingFlags;
    uint8_t unknown6453[0xF];
    uint8_t messageFlags;
    uint8_t unknown6463;
    uint32_t modelHeap;
    uint32_t cardPictureCache;
    uint16_t timer;
    uint8_t unknown646E[2];
    uint32_t loadedModuleId;
    uint8_t lidState;
    uint8_t flash;
    uint8_t flashFadeFlags;
    uint8_t unknown6477;
    FlyingCard flyingCards[100];
    ConversionOutput output;
    uint8_t unknown6C60[4];
};
static_assert(offsetof(ConversionRuntimeState, flowState) == 0x5F80, "runtime flow state offset");
static_assert(offsetof(ConversionRuntimeState, step) == 0x5F82, "runtime function step offset");
static_assert(offsetof(ConversionRuntimeState, termStep) == 0x5F84, "runtime teardown step offset");
static_assert(offsetof(ConversionRuntimeState, selectedCardCount) == 0x5F88, "selected card count offset");
static_assert(offsetof(ConversionRuntimeState, selectedCards) == 0x5F8C, "selected card list offset");
static_assert(offsetof(ConversionRuntimeState, currentCardId) == 0x6054, "runtime card id offset");
static_assert(offsetof(ConversionRuntimeState, glow) == 0x6056, "runtime glow offset");
static_assert(offsetof(ConversionRuntimeState, zoom) == 0x6057, "runtime zoom offset");
static_assert(offsetof(ConversionRuntimeState, nameX) == 0x605A, "runtime name position offset");
static_assert(offsetof(ConversionRuntimeState, nameFontWidth) == 0x605C, "runtime font width offset");
static_assert(offsetof(ConversionRuntimeState, messageTextLength) == 0x605E, "runtime text length offset");
static_assert(offsetof(ConversionRuntimeState, messageCharacterCount) == 0x6060, "runtime message character count offset");
static_assert(offsetof(ConversionRuntimeState, messageText) == 0x6062, "runtime message text offset");
static_assert(offsetof(ConversionRuntimeState, typingFlags) == 0x6452, "runtime typing flags offset");
static_assert(offsetof(ConversionRuntimeState, messageFlags) == 0x6462, "runtime message flags offset");
static_assert(offsetof(ConversionRuntimeState, modelHeap) == 0x6464, "runtime model heap offset");
static_assert(offsetof(ConversionRuntimeState, cardPictureCache) == 0x6468, "runtime picture cache offset");
static_assert(offsetof(ConversionRuntimeState, timer) == 0x646C, "runtime state timer offset");
static_assert(offsetof(ConversionRuntimeState, loadedModuleId) == 0x6470, "runtime module id offset");
static_assert(offsetof(ConversionRuntimeState, lidState) == 0x6474, "runtime lid state offset");
static_assert(offsetof(ConversionRuntimeState, flash) == 0x6475, "runtime flash alpha offset");
static_assert(offsetof(ConversionRuntimeState, flashFadeFlags) == 0x6476, "runtime flash fade flags offset");
static_assert(offsetof(ConversionRuntimeState, flyingCards) == 0x6478, "runtime flying card array offset");
static_assert(offsetof(ConversionRuntimeState, output) == 0x6C48, "runtime output pose offset");
static_assert(sizeof(ConversionRuntimeState) == 0x6C64, "conversion runtime state size");

constexpr uint32_t kPackResources = 0x08F0513C;
constexpr uint32_t kPackResourceCount = 2;
constexpr uint32_t kResources12 = 0x08F053DC;
constexpr uint32_t kResource12Count = 39;
constexpr uint32_t kResources16 = 0x08F056C8;
constexpr uint32_t kResource16Count = 12;
constexpr uint32_t kResources20 = 0x08F05768;
constexpr uint32_t kResource20Count = 2;
constexpr uint32_t kCameraPresetTable = 0x08F05890;
constexpr uint32_t kLookAtTarget = 0x08F05950;
constexpr uint32_t kLookAtUp = 0x08F05960;
constexpr uint32_t kLanguageLetters = 0x08F050A8;
constexpr uint32_t kUiVariantLetters = 0x08F05804;
constexpr uint32_t kModulePath = 0x08F057F0;
constexpr uint32_t kCardPools = 0x08F05C20;
constexpr uint32_t kAnimationEntries = 0x08F05F40;
constexpr uint32_t kCardPictureCacheMemory = 0x08F06C64;
constexpr uint32_t kCardPictureCacheBytes = 0x6A000;
constexpr uint32_t kModelMetadataMagic = 0x544D4754;
constexpr uint32_t kLidModelResourceId = 4128;
constexpr uint32_t kCard3DModelResourceId = 4129;
constexpr uint32_t kLidClosedMeterValue = 101;

constexpr uint32_t kPackLoadState = 0x09570000;
constexpr uint32_t kPackLoadFlags = kPackLoadState + offsetof(PackLoadState, flags);
constexpr uint32_t kGraphicsLightA = kPackLoadState + 0xCB0;
constexpr uint32_t kGraphicsLightB = kPackLoadState + 0xC74;
constexpr uint32_t kConversionRuntimeState = 0x09500000;
constexpr uint32_t kResult3DState = kConversionRuntimeState + 0x6C48;
constexpr uint32_t kSoundScene = 336;
constexpr uint32_t kPackDevice = 3;

inline uint32_t here(SwapCtx &x, uint32_t address) { return x.moved(address, kBase); }
inline PackResource &packResource(SwapCtx &x, uint32_t i) {
    return x.at<PackResource>(here(x, kPackResources) + sizeof(PackResource) * i);
}
inline PackLoadState &packLoadState(SwapCtx &x) { return x.at<PackLoadState>(kPackLoadState); }
inline ConversionRuntimeState &runtimeState(SwapCtx &x) { return x.at<ConversionRuntimeState>(kConversionRuntimeState); }
inline AnimationEntry &animationEntry(SwapCtx &x, uint32_t index) {
    return x.at<AnimationEntry>(here(x, kAnimationEntries) + sizeof(AnimationEntry) * index);
}
inline uint32_t loadStep(SwapCtx &x) { return (packLoadState(x).flags >> 1) & 0x7F; }
inline void setLoadStep(SwapCtx &x, uint32_t step) {
    uint8_t &flags = packLoadState(x).flags;
    flags = (uint8_t)((flags & 1) | ((step & 0x7F) << 1));
}
inline void touch(Regions &regions, uint32_t address, uint32_t length) { regions.emplace_back(address, length); }

}  // namespace libconv_machine
