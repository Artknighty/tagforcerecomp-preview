/* Card pictures and the conversion machine's flying-card animation. */
#include "machine.h"

using namespace libconv_machine;

namespace {

constexpr uint32_t kCardTextureOffset = 0x160000;
constexpr uint32_t kCardTextureWidth = 128;
constexpr uint32_t kCardTextureHeight = 256;
constexpr uint32_t kCardFanVertices = 0x08F0580C;
constexpr uint32_t kCardFanVertexCount = 6;
constexpr uint32_t kCardFanVertexBytes = 24;

static uint32_t renderCardTexture(SwapCtx &x, uint32_t list, uint16_t cardId,
    bool flushBeforeRender) {
    if (flushBeforeRender) list = x.callNid(nid::FlushTexture, list);
    list = x.callNid(nid::SetRenderTarget, list, kCardTextureOffset, 0xFFFFFFFF,
        kCardTextureWidth, kCardTextureHeight, 3);
    list = x.callNid(nid::DrawCardPicture, list, 0, 0, cardId);
    list = x.callNid(nid::ResetRenderTarget, list);
    list = x.callNid(nid::FlushTexture, list);
    list = ehsys::SetTextureFunction(x, list, 0, 0);
    list = ehsys::SetTextureMode(x, list, 3, 0, 0, 0);

    const uint32_t edram = x.callImport("sceGeEdramGetAddr");
    return x.callNid(nid::SetTextureImage, list, 0, kCardTextureWidth,
        kCardTextureHeight, kCardTextureWidth, edram + kCardTextureOffset);
}

static int32_t centeredHalf(int32_t value) {
    return value / 2;
}

static int32_t divideBy441(int32_t value) {
    return value / 441;
}

static uint32_t drawSelectedCard(SwapCtx &x, uint32_t list, const ConversionRuntimeState &state) {
    GuestStack cursorSlot(x, sizeof(uint32_t));
    x.at<uint32_t>(cursorSlot.addr()) = list;
    const uint32_t vertices = ehsys::ReserveListData(x, cursorSlot.addr(),
        kCardFanVertexCount * kCardFanVertexBytes);
    list = x.at<uint32_t>(cursorSlot.addr());

    list = renderCardTexture(x, list, state.currentCardId, false);
    list = ehsys::SetColor(x, list, (static_cast<uint32_t>(state.glow) << 24) | 0x00FFFFFF);
    x.callNid(nid::MemSet, vertices, 0, kCardFanVertexCount * kCardFanVertexBytes);

    const int32_t zoom = state.zoom < 129 ? state.zoom : 128;
    const int32_t width = (78 * zoom) / 128;
    const int32_t height = (112 * zoom) / 128;
    const int32_t left = 131 + centeredHalf(185 - width);
    const int32_t top = 90 + centeredHalf(141 - height);
    const uint32_t fan = here(x, kCardFanVertices);

    for (uint32_t i = 0; i < kCardFanVertexCount; ++i) {
        const uint32_t source = fan + i * 16;
        const uint32_t vertex = vertices + i * kCardFanVertexBytes;
        x.at<float>(vertex + 0) = x.at<float>(source + 8);
        x.at<float>(vertex + 4) = x.at<float>(source + 12);
        x.at<uint32_t>(vertex + 8) = (static_cast<uint32_t>(state.glow) << 24) | 0x00FFFFFF;
        x.at<float>(vertex + 12) = left + width * x.at<float>(source) / 108.0f;
        x.at<float>(vertex + 16) = top + height * x.at<float>(source + 4) / 154.0f;
    }

    return ehsys::DrawArray(x, list, 4, 0x8000019F, kCardFanVertexCount, 0, vertices);
}

static uint32_t drawFlyingCards(SwapCtx &x, uint32_t list, ConversionRuntimeState &state) {
    for (uint32_t i = 0; i < state.selectedCardCount; ++i) {
        FlyingCard &card = state.flyingCards[i];
        if (card.state != 3 || card.timer <= 0) continue;

        const int32_t progress = 21 - card.timer;
        const int32_t horizontalOffset = divideBy441(78 * progress * progress);
        const int32_t verticalOffset = divideBy441(112 * progress);
        const int32_t px = static_cast<int32_t>(card.x + 220.0f - centeredHalf(horizontalOffset));
        const int32_t py = static_cast<int32_t>(card.y + 160.0f - centeredHalf(verticalOffset));

        list = renderCardTexture(x, list, state.selectedCards[i], true);
        const uint32_t alpha = static_cast<uint32_t>((255 * progress) / 21) & 0xFF;
        list = ehsys::SetColor(x, list, (alpha << 24) | 0x00FFFFFF);
        list = ehsys::SetSpriteSize(x, list, 108, 154, 108, 154);
        list = ehsys::DrawSprite(x, list, px, py, 0, 0, 0, 0, 0);
    }
    return list;
}

static void updateFlash(ConversionRuntimeState &state) {
    const uint8_t mode = state.flashFadeFlags & 3;
    if (mode == 2) {
        if (state.flash < 9) {
            state.flash = static_cast<uint8_t>(state.flash - 8);
        } else {
            state.flash = 0;
            state.flashFadeFlags &= 0xFC;
        }
    } else if (mode == 1) {
        if (state.flash < 251) {
            state.flash = static_cast<uint8_t>(state.flash + 4);
        } else {
            state.flash = 255;
            state.flashFadeFlags &= 0xFC;
        }
    }
}

}  // namespace

static void swap_DrawCards(SwapCtx &x) {
    ConversionRuntimeState &state = runtimeState(x);
    uint32_t list = x.arg(0);

    if (state.flowState == 4 && state.currentCardId)
        list = drawSelectedCard(x, list, state);

    updateFlash(state);
    list = x.callLocal(fn::DrawFlash, list, state.flash);

    if (state.flowState == 4)
        list = drawFlyingCards(x, list, state);

    x.ret(list);
}
static SwapReg reg_DrawCards({"libconv_machine.DrawCards", MODULE, fn::DrawCards, swap_DrawCards});
