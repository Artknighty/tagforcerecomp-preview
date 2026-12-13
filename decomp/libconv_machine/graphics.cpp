/* Small graphics and model state helpers. */
#include "machine.h"
#include <string.h>

using namespace libconv_machine;

static void swap_SetCamera(SwapCtx &x) {
    constexpr float kPi = 3.14159265358979323846f;
    constexpr float kAspectRatio = 480.0f / 272.0f;

    const uint32_t cameraAddress = here(x, kCameraPresetTable)
        + x.arg(0) * static_cast<uint32_t>(sizeof(CameraPreset));
    const CameraPreset &camera = x.at<CameraPreset>(cameraAddress);

    x.callNid(nid::MatrixMode, 0);
    x.callNid(nid::LoadIdentity);
    x.callNid(nid::Translate, cameraAddress);

    x.c->f[12].f = (camera.fieldOfViewDegrees * kPi) / 180.0f;
    x.c->f[13].f = kAspectRatio;
    x.c->f[14].f = camera.nearClipDistance;
    x.c->f[15].f = camera.farClipDistance;
    x.callNid(nid::SetPerspectiveProjection);

    x.callNid(nid::MatrixMode, 1);
    x.callNid(nid::LoadIdentity);
    GuestStack frame(x, 48);
    const uint32_t target = frame.addr() + 32;
    const uint32_t up = frame.addr() + 16;
    memcpy(x.mem(target), x.mem(here(x, kLookAtTarget)), sizeof(CameraVector));
    memcpy(x.mem(up), x.mem(here(x, kLookAtUp)), sizeof(CameraVector));
    x.callNid(nid::LookAt, cameraAddress + static_cast<uint32_t>(offsetof(CameraPreset, eyePosition)),
        target, up);
    x.ret(x.callNid(nid::UpdateViewMatrix));
}
static SwapReg reg_SetCamera({"libconv_machine.SetCamera", MODULE, fn::SetCamera, swap_SetCamera});

static void swap_CardTextureHook(SwapCtx &x) {
    constexpr uint32_t kCardTextureOffset = 0x160000;
    constexpr uint32_t kCardTextureWidth = 128;
    constexpr uint32_t kCardTextureHeight = 256;
    constexpr uint32_t kCardTextureBufferWidth = 256;

    const uint32_t listPointer = x.arg(0);
    const uint32_t mode = x.arg(2);
    if (mode > 1) { x.ret(0); return; }

    uint32_t list = x.at<uint32_t>(listPointer);
    list = ehsys::EnableState(x, list, ehsys::kTexture2D);
    list = ehsys::EnableState(x, list, ehsys::kBlend);
    list = ehsys::SetTextureFunction(x, list, 3, 1);
    list = ehsys::SetBlend(x, list, 0, 2, 3, 0, 0);
    list = ehsys::DisableState(x, list, ehsys::kDepthTest);
    list = ehsys::SetColor(x, list, 0xFFFFFFFF);
    list = x.callNid(nid::FlushTexture, list);
    list = x.callNid(nid::SetRenderTarget, list, kCardTextureOffset, 0xFFFFFFFF,
        kCardTextureWidth, kCardTextureHeight, 3);
    if (mode == 0) {
        list = x.callNid(nid::DrawCardPicture, list, 0, 0, runtimeState(x).currentCardId);
    }

    list = x.callNid(nid::ResetRenderTarget, list);
    list = x.callNid(nid::FlushTexture, list);
    list = ehsys::EnableState(x, list, ehsys::kTexture2D);
    list = ehsys::SetTextureMode(x, list, 3, 0, 0, 0);
    const uint32_t edram = x.callImport("sceGeEdramGetAddr");
    list = x.callNid(nid::SetTextureImage, list, 0, kCardTextureWidth, kCardTextureHeight,
        kCardTextureBufferWidth, edram + kCardTextureOffset);
    list = ehsys::SetTextureFunction(x, list, 0, 0);
    list = ehsys::SetTextureWrap(x, list, 1, 1);
    x.c->f[12].f = 0.0f;
    x.c->f[13].f = 1.0f;
    list = x.callNid(nid::SetUvOffset, list);
    x.c->f[12].f = 0.84375f;
    x.c->f[13].f = -0.6015625f;
    list = x.callNid(nid::SetUvScale, list);
    list = ehsys::EnableState(x, list, ehsys::kDepthTest);
    x.at<uint32_t>(listPointer) = list;
    x.ret(1);
}
static SwapReg reg_CardTextureHook({"libconv_machine.CardTextureHook", MODULE, fn::CardTextureHook, swap_CardTextureHook});

static void swap_CloseLid(SwapCtx &x) {
    x.callLocal(fn::SetMeter, kLidClosedMeterValue);
    const uint32_t model = x.callLocal(fn::GetModel, kLidModelResourceId);
    if (!model) { x.ret(0); return; }
    const int32_t property = (int32_t)x.callNid(nid::GetModelProperty, model);
    x.at<ModelResourceState>(model).unknown0020 = (float)property;
    x.ret(1);
}
static SwapReg reg_CloseLid({"libconv_machine.CloseLid", MODULE, fn::CloseLid, swap_CloseLid});

static void swap_DrawHint(SwapCtx &x) {
    constexpr uint32_t kHintTextResource = 4144;
    constexpr uint32_t kHintTextIndex = 7;
    constexpr uint32_t kHintFontSize = 14;
    constexpr int32_t kHintCenterX = 30464;
    constexpr int32_t kHintCenterY = 17152;

    const uint32_t cursor = x.arg(0);
    const uint32_t textTable = x.callLocal(fn::GetResource, kHintTextResource);
    const uint32_t text = ehsys::GetText(x, textTable, kHintTextIndex);
    ehsys::SetFontSize(x, kHintFontSize, kHintFontSize);
    const int32_t width = (int32_t)x.callNid(nid::MeasureTextWidth, text) + 64;
    const int32_t height = ehsys::GetLineHeight(x) + 64;
    ehsys::BeginText(x, cursor);
    ehsys::DrawText(x, kHintCenterX - width, kHintCenterY - height, width, text);
    x.ret(ehsys::EndText(x));
}
static SwapReg reg_DrawHint({"libconv_machine.DrawHint", MODULE, fn::DrawHint, swap_DrawHint});

static void swap_DrawBackground(SwapCtx &x) {
    constexpr uint32_t kBackgroundTexture = 4097;
    constexpr int32_t kTileWidth = 64;
    constexpr int32_t kTileHeight = 256;
    constexpr int32_t kTopTileCount = 7;
    constexpr int32_t kSideTileWidth = 16;
    constexpr int32_t kSideTileHeight = 64;
    constexpr int32_t kBottomY = 256;

    uint32_t list = x.arg(0);
    const uint32_t texture = x.callLocal(fn::GetResource, kBackgroundTexture);
    if (!texture) { x.ret(list); return; }

    list = ehsys::BindTexture(x, list, texture);
    list = ehsys::SetColor(x, list, 0xFFFFFFFF);
    list = ehsys::SetTextureFilter(x, list, 0, 0);
    list = ehsys::SetSpriteSize(x, list, kTileWidth, kTileHeight, kTileWidth, kTileHeight);
    for (int32_t i = 0; i < kTopTileCount; ++i) {
        const int32_t offset = i * kTileWidth;
        list = ehsys::DrawSprite(x, list, offset, 0, 0, offset, 0, 0, 0);
    }

    const int32_t capX = kTopTileCount * kTileWidth;
    list = ehsys::SetSpriteSize(x, list, 32, kTileHeight, 32, kTileHeight);
    list = ehsys::DrawSprite(x, list, capX, 0, 0, capX, 0, 0, 0);
    list = ehsys::SetSpriteSize(x, list, kSideTileWidth, kSideTileHeight,
        kSideTileWidth, kSideTileHeight);
    for (int32_t i = 0; i < 4; ++i) {
        const int32_t offset = (i + 1) * kTileWidth;
        const int32_t sourceY = i * kTileWidth;
        list = ehsys::DrawSprite(x, list, 256 - offset, kBottomY, 0, 480, sourceY, 0, 3);
        list = ehsys::DrawSprite(x, list, 512 - offset, kBottomY, 0, 496, sourceY, 0, 3);
    }
    x.ret(list);
}
static SwapReg reg_DrawBackground({"libconv_machine.DrawBackground", MODULE, fn::DrawBackground, swap_DrawBackground});

static void swap_DrawMachine(SwapCtx &x) {
    constexpr uint32_t kMachineTexture = 4098;
    constexpr int32_t kTileWidth = 64;
    constexpr int32_t kTileHeight = 160;
    constexpr int32_t kFirstTileX = 131;
    constexpr int32_t kTileY = 90;
    constexpr int32_t kTileCount = 3;

    uint32_t list = x.arg(0);
    const uint32_t texture = x.callLocal(fn::GetResource, kMachineTexture);
    if (!texture) { x.ret(list); return; }

    list = ehsys::BindTexture(x, list, texture);
    list = ehsys::SetColor(x, list, 0xFFFFFFFF);
    list = ehsys::SetTextureFilter(x, list, 0, 0);
    list = ehsys::SetSpriteSize(x, list, kTileWidth, kTileHeight, kTileWidth, kTileHeight);
    for (int32_t i = 0; i < kTileCount; ++i) {
        const int32_t offset = i * kTileWidth;
        list = ehsys::DrawSprite(x, list, kFirstTileX + offset, kTileY, 0, offset, 0, 0, 0);
    }
    x.ret(list);
}
static SwapReg reg_DrawMachine({"libconv_machine.DrawMachine", MODULE, fn::DrawMachine, swap_DrawMachine});

static void swap_Begin3D(SwapCtx &x) {
    uint32_t list = x.callNid(nid::BeginList, 2, 0);
    list = x.callNid(nid::SetLight, list, 0, kGraphicsLightA);
    list = x.callNid(nid::SetLight, list, 1, kGraphicsLightB);
    list = x.callNid(nid::EnableLights, list);
    list = x.callNid(nid::SetLightMode, list, 0);
    list = x.callNid(nid::SetLightMode, list, 1);
    list = x.callNid(nid::SetAmbientColour, list, 0xFF000000);
    list = x.callNid(nid::SetDrawOffset, list, 1808, 1912);
    list = x.callNid(nid::SetViewport, list, 2048, 2048, 480, 272);
    list = x.callNid(nid::SetDepthRange, list, 0xFFFF, 0);
    list = x.callNid(nid::SetBlend, list, 0, 2, 3, 0, 0);
    list = x.callNid(nid::EnableState, list, 4);
    list = x.callNid(nid::SetScissor, list, 0, 0, 480, 272);
    list = x.callNid(nid::EnableState, list, 2);
    list = x.callNid(nid::AlphaFunc, list, 6, 0, 255);
    list = x.callNid(nid::EnableState, list, 7);
    list = x.callNid(nid::DepthFunc, list, 7);
    list = x.callNid(nid::SetBlendColor, list, 0xFF0000FF);

    x.c->r[4] = list;
    x.c->r[5] = 0x00404040;
    x.c->f[12].f = 50.0f;
    x.c->f[13].f = 100.0f;
    list = x.callNidKeepRegs(nid::SetFog);
    list = x.callNid(nid::DisableState, list, 7);
    list = x.callNid(nid::SetTextureFilter, list, 1, 1);
    x.callNid(nid::EndList, list);

    x.callLocal(fn::SetCamera, 0);
    x.callNid(nid::MatrixMode, 2);
    x.ret(x.callNidKeepRegs(nid::LoadIdentity));
}
static SwapReg reg_Begin3D({"libconv_machine.Begin3D", MODULE, fn::Begin3D, swap_Begin3D});

struct GraphicsLightParameters {
    uint32_t unknown0000;
    uint32_t unknown0004;
    uint32_t unknown0008;
    uint32_t unknown000C;
    float unknown0010;
    float unknown0014;
    float unknown0018;
    uint8_t unknown001C[0x20];
};
static_assert(sizeof(GraphicsLightParameters) == 60, "graphics light parameter layout");
static_assert(offsetof(GraphicsLightParameters, unknown0010) == 0x10,
    "graphics light position offset");

struct GraphicsMatrix3 {
    float values[9];
};
static_assert(sizeof(GraphicsMatrix3) == 36, "3x3 graphics matrix layout");

static void swap_InitGraphics(SwapCtx &x) {
    uint32_t list = x.callNid(nid::BeginList, 0, 0);
    list = x.callNid(nid::SetDrawOffset, list, 1808, 1912);
    list = x.callNid(nid::SetViewport, list, 2048, 2048, 480, 272);
    list = x.callNid(nid::SetDepthRange, list, 0xFFFF, 0);
    list = x.callNid(nid::SetBlend, list, 0, 2, 3, 0, 0);
    list = x.callNid(nid::EnableState, list, 4);
    list = x.callNid(nid::SetScissor, list, 0, 0, 480, 272);
    list = x.callNid(nid::EnableState, list, 2);
    list = x.callNid(nid::AlphaFunc, list, 6, 0, 255);
    list = x.callNid(nid::DisableState, list, 0);
    list = x.callNid(nid::DepthFunc, list, 7);
    list = x.callNid(nid::EnableState, list, 1);
    list = x.callNid(nid::SetFrontFace, list, 1);
    list = x.callNid(nid::EnableState, list, 5);
    list = x.callNid(nid::DisableState, list, 9);
    list = x.callNid(nid::SetShadeMode, list, 1);
    list = x.callNid(nid::EnableState, list, 8);
    list = x.callNid(nid::DisableState, list, 3);
    list = x.callNid(nid::DisableState, list, 6);
    list = x.callNid(nid::DisableState, list, 18);
    list = x.callNid(nid::DisableState, list, 17);
    list = x.callNid(nid::DisableState, list, 21);
    list = x.callNid(nid::SetBlendColor, list, 0xFF0000FF);
    list = x.callNid(nid::ClearScreenList, list);

    x.callNid(nid::SetAllocator, x.addr(fn::AllocateModel), x.addr(fn::FreeModel));
    x.callNid(nid::MemSet, kGraphicsLightB, 0, sizeof(GraphicsLightParameters));
    GraphicsLightParameters &lightB = x.at<GraphicsLightParameters>(kGraphicsLightB);
    lightB.unknown0004 = 0xFF000000;
    lightB.unknown0008 = 0xFFFFFFFF;
    lightB.unknown0010 = x.at<float>(here(x, 0x08F05878));
    lightB.unknown0014 = x.at<float>(here(x, 0x08F0587C));
    lightB.unknown0018 = x.at<float>(here(x, 0x08F05880));

    x.callNid(nid::MemSet, kGraphicsLightA, 0, sizeof(GraphicsLightParameters));
    GraphicsLightParameters &lightA = x.at<GraphicsLightParameters>(kGraphicsLightA);
    lightA.unknown0004 = 0xFF000000;
    lightA.unknown0008 = 0xFF404040;
    lightA.unknown0010 = x.at<float>(here(x, 0x08F0586C));
    lightA.unknown0014 = x.at<float>(here(x, 0x08F05870));
    lightA.unknown0018 = x.at<float>(here(x, 0x08F05874));

    list = x.callNid(nid::EnableLights, list);
    list = x.callNid(nid::SetLightMode, list, 0);
    list = x.callNid(nid::SetLightMode, list, 1);
    list = x.callNid(nid::SetAmbientColour, list, 0xFF000000);
    list = x.callNid(nid::SetColorMask, list, 0, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF);
    list = x.callNid(nid::SetStencilFunction, list, 7, 0xFFFFFFFF, 0xFFFFFFFF);

    x.c->r[4] = list;
    x.c->f[12].f = 10.0f;
    list = x.callNidKeepRegs(nid::SetDepthBias);

    x.c->r[4] = list;
    x.c->f[12].f = 50.0f;
    x.c->f[13].f = 100.0f;
    x.c->r[5] = 0x00404040;
    list = x.callNidKeepRegs(nid::SetFog);
    list = x.callNid(nid::DisableState, list, 7);

    x.callNid(nid::MatrixMode, 0);
    x.callNidKeepRegs(nid::LoadIdentity);
    x.c->f[12].f = 0.17453292f;
    x.c->f[13].f = 1.7647059f;
    x.c->f[14].f = 30.0f;
    x.c->f[15].f = 300.0f;
    x.callNidKeepRegs(nid::SetPerspectiveProjection);
    x.callNid(nid::MatrixMode, 1);
    x.callNidKeepRegs(nid::LoadIdentity);
    x.callNid(nid::MatrixMode, 2);
    x.callNidKeepRegs(nid::LoadIdentity);

    list = x.callNid(nid::SetClearColor, list, 0xFF770000);
    list = x.callNid(nid::SetClearStencil, list, 0);
    list = x.callNid(nid::SetClearDepth, list, 1);
    list = x.callNid(nid::SetTextureFilter, list, 1, 1);

    x.c->r[4] = list;
    x.c->f[12].f = 0.0f;
    x.c->f[13].f = 0.0f;
    list = x.callNidKeepRegs(nid::SetUvOffset);
    x.c->r[4] = list;
    x.c->f[12].f = 1.0f;
    x.c->f[13].f = -1.0f;
    list = x.callNidKeepRegs(nid::SetUvScale);
    list = x.callNid(nid::EnableState, list, 9);

    GuestStack stack(x, 112);
    const uint32_t matrixAddress = stack.addr() + 16;
    x.callNid(nid::Matrix3Identity, matrixAddress);
    for (uint32_t slot = 0; slot < 8; ++slot)
        list = x.callNid(nid::SetMatrix3, list, slot, matrixAddress);
    x.ret(x.callNid(nid::EndList, list));
}
static SwapReg reg_InitGraphics({"libconv_machine.InitGraphics", MODULE, fn::InitGraphics, swap_InitGraphics});

static void rotateCurrentMatrix(SwapCtx &x, uint32_t rotation, float angle) {
    x.c->f[12].f = angle;
    x.callNidKeepRegs(rotation);
}

struct LidAnimationRequest {
    float direction;
    uint8_t unknown0004[12];
};
static_assert(sizeof(LidAnimationRequest) == 16, "lid animation request layout");

static void swap_DrawLid(SwapCtx &x) {
    constexpr uint32_t kClosingMode = 1;
    constexpr uint32_t kOpeningMode = 2;
    constexpr uint8_t kLidModeMask = 0x06;
    constexpr uint8_t kLidModeShift = 1;
    constexpr uint8_t kLidTransitionMask = 0x0F;
    constexpr uint8_t kLidClosingComplete = 0x08;

    uint32_t list = x.callNid(nid::BeginList, 2, 0);
    list = x.callNid(nid::ApplyTextureState, list);
    x.callNid(nid::EndList, list);

    x.callLocal(fn::SetCamera, 1);
    x.callNid(nid::MatrixMode, 2);

    GuestStack stack(x, 96);
    const uint32_t setupAddress = stack.addr() + 44;
    const uint32_t requestAddress = stack.addr() + 28;
    x.callNid(nid::MemSet, setupAddress, 0, sizeof(ModelDrawSetup));
    ModelDrawSetup &setup = x.at<ModelDrawSetup>(setupAddress);
    setup.unknown0000 = 2;
    setup.unknown0004 = 2;
    x.callNidKeepRegs(nid::LoadIdentity);

    const uint32_t model = x.callLocal(fn::GetModel, kLidModelResourceId);
    x.callNid(nid::MemSet, requestAddress, 0, sizeof(LidAnimationRequest));
    LidAnimationRequest &request = x.at<LidAnimationRequest>(requestAddress);
    uint32_t mode = (runtimeState(x).lidState & kLidModeMask) >> kLidModeShift;
    if (mode == kOpeningMode) request.direction = 1.0f;
    else if (mode == kClosingMode) request.direction = -1.0f;
    x.callNid(nid::UpdateModel, model, requestAddress);

    mode = (runtimeState(x).lidState & kLidModeMask) >> kLidModeShift;
    ModelResourceState &modelState = x.at<ModelResourceState>(model);
    if (mode == kClosingMode) {
        if (modelState.unknown0020 < 0.0f) {
            modelState.unknown0020 = 0.0f;
            uint8_t &flags = runtimeState(x).lidState;
            flags = (uint8_t)((flags & ~kLidTransitionMask) | kLidClosingComplete);
        }
    } else if (mode == kOpeningMode) {
        const int32_t comparisonTarget = (int32_t)x.callNid(nid::GetModelProperty, model);
        if (modelState.unknown0020 >= (float)comparisonTarget) {
            const int32_t target = (int32_t)x.callNid(nid::GetModelProperty, model);
            modelState.unknown0020 = (float)target;
            runtimeState(x).lidState &= (uint8_t)~kLidTransitionMask;
        }
    }

    x.ret(x.callNid(nid::SetModelAnimation, model, setupAddress));
}
static SwapReg reg_DrawLid({"libconv_machine.DrawLid", MODULE, fn::DrawLid, swap_DrawLid});

static void swap_DrawCard3D(SwapCtx &x) {
    const uint32_t stateAddress = x.arg(0);
    if (x.at<uint32_t>(stateAddress + offsetof(Card3DState, unknown000C)) != 1) return;
    if (x.at<int32_t>(stateAddress + offsetof(Card3DState, unknown0010)) < 0) return;

    uint32_t list = x.callNid(nid::BeginList, x.arg(0), 0);
    list = x.callNid(nid::ApplyTextureState, list);
    x.callNid(nid::EndList, list);

    x.callLocal(fn::SetCamera, 2);
    x.callNid(nid::MatrixMode, 2);

    GuestStack stack(x, 80);
    const uint32_t setupAddress = stack.addr() + 16;
    const uint32_t translationAddress = setupAddress + sizeof(ModelDrawSetup);
    x.callNid(nid::MemSet, setupAddress, 0, sizeof(ModelDrawSetup));
    ModelDrawSetup &setup = x.at<ModelDrawSetup>(setupAddress);
    setup.unknown0000 = 2;
    setup.unknown0004 = 3;
    x.callNidKeepRegs(nid::LoadIdentity);
    x.at<Vector3>(translationAddress) = x.at<Vector3>(stateAddress);
    x.callNid(nid::Translate, translationAddress);
    if (x.at<uint32_t>(stateAddress + offsetof(Card3DState, unknown000C)) == 1) {
        constexpr float kCardModelDisplayRotation = 3.3091445f;
        rotateCurrentMatrix(x, nid::RotateCurrentMatrixA, kCardModelDisplayRotation);
    }

    const uint32_t model = x.callLocal(fn::GetModel, kCard3DModelResourceId);
    x.callNid(nid::SetModelCallback, model, 0, 0);
    x.callNid(nid::UpdateModel, model, 0);
    x.ret(x.callNid(nid::SetModelAnimation, model, setupAddress));
}
static SwapReg reg_DrawCard3D({"libconv_machine.DrawCard3D", MODULE, fn::DrawCard3D, swap_DrawCard3D});

static void swap_DrawResult3D(SwapCtx &x) {
    if (x.at<uint32_t>(kResult3DState + offsetof(Result3DState, unknown000C)) == 0) return;

    uint32_t list = x.callNid(nid::BeginList, 2, 0);
    list = x.callNid(nid::ApplyTextureState, list);
    x.callNid(nid::EndList, list);

    x.callLocal(fn::SetCamera, 3);
    x.callNid(nid::MatrixMode, 2);

    GuestStack stack(x, 80);
    const uint32_t setupAddress = stack.addr() + 16;
    const uint32_t translationAddress = setupAddress + sizeof(ModelDrawSetup);
    x.callNid(nid::MemSet, setupAddress, 0, sizeof(ModelDrawSetup));
    ModelDrawSetup &setup = x.at<ModelDrawSetup>(setupAddress);
    setup.unknown0000 = 3;
    setup.unknown0004 = 3;
    x.callNidKeepRegs(nid::LoadIdentity);
    x.at<Vector3>(translationAddress) = x.at<Vector3>(kResult3DState);
    x.callNid(nid::Translate, translationAddress);

    constexpr float kPi = 3.14159274f;
    constexpr float kHalfTurnDegrees = 180.0f;
    rotateCurrentMatrix(x, nid::RotateCurrentMatrixB, kPi);
    const float firstRotation = x.at<float>(kResult3DState + offsetof(Result3DState, unknown0010));
    rotateCurrentMatrix(x, nid::RotateCurrentMatrixA, kPi * firstRotation / kHalfTurnDegrees);
    const float secondRotation = x.at<float>(kResult3DState + offsetof(Result3DState, unknown0014));
    rotateCurrentMatrix(x, nid::RotateCurrentMatrixC,
        kPi * (kHalfTurnDegrees + secondRotation) / kHalfTurnDegrees);

    const uint32_t model = x.callLocal(fn::GetModel, kCard3DModelResourceId);
    x.callNid(nid::SetModelCallback, model, 0, x.addr(fn::CardTextureHook));
    x.callNid(nid::UpdateModel, model, 0);
    x.ret(x.callNid(nid::SetModelAnimation, model, setupAddress));
}
static SwapReg reg_DrawResult3D({"libconv_machine.DrawResult3D", MODULE, fn::DrawResult3D, swap_DrawResult3D});

static void swap_DrawFlash(SwapCtx &x) {
    constexpr uint32_t kRenderTargetOffset = 0x174000;
    constexpr uint32_t kRenderTargetSize = 512;
    constexpr uint32_t kFlashSourceWidth = 480;
    constexpr uint32_t kFlashSourceHeight = 272;
    constexpr uint32_t kScreenWidth = 480;
    constexpr uint32_t kScreenHeight = 272;

    uint32_t list = x.arg(0);
    const uint32_t alpha = x.arg(1) & 0xFF;
    if (!alpha) { x.ret(list); return; }
    if (alpha == 0xFF) {
        list = x.callLocal(fn::DrawAnimation, list, 4);
        if (!list) { x.ret(0); return; }
    }

    list = x.callNid(nid::FlushTexture, list);
    list = x.callNid(nid::SetRenderTarget, list, kRenderTargetOffset, 0xFFFFFFFF,
        kRenderTargetSize, kRenderTargetSize, 3);
    list = x.callNid(nid::DisableState, list, 9);
    list = ehsys::SetTextureFunction(x, list, 4, 0);
    list = ehsys::SetColor(x, list, 0xFF000000);
    list = ehsys::SetSpriteSize(x, list, 0, 0, kFlashSourceWidth, kFlashSourceHeight);
    list = ehsys::DrawSprite(x, list, 0, 0, 0, 0, 0, 0, 0);
    list = x.callNid(nid::EnableState, list, 9);
    list = ehsys::SetTextureFunction(x, list, 0, 1);
    list = ehsys::SetColor(x, list, 0xFFFFFFFF);
    list = x.callLocal(fn::DrawAnimation, list, 4);
    list = x.callNid(nid::ResetRenderTarget, list);
    list = x.callNid(nid::FlushTexture, list);
    list = ehsys::SetTextureMode(x, list, 3, 0, 0, 0);
    const uint32_t edram = x.callNid(nid::GetEdramAddress);
    list = x.callNid(nid::SetTextureImage, list, 0, kRenderTargetSize, kRenderTargetSize,
        kRenderTargetSize, edram + kRenderTargetOffset);
    list = ehsys::SetColor(x, list, (alpha << 24) | 0x00FFFFFF);
    list = ehsys::SetSpriteSize(x, list, kScreenWidth, kScreenHeight, kScreenWidth, kScreenHeight);
    list = ehsys::DrawSprite(x, list, 0, 0, 0, 0, 0, 0, 0);
    x.ret(ehsys::SetTextureFunction(x, list, 0, 1));
}
static SwapReg reg_DrawFlash({"libconv_machine.DrawFlash", MODULE, fn::DrawFlash, swap_DrawFlash});
