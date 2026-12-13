/* Small drawing helpers for the conversion machine. */
#include "machine.h"

using namespace libconv_machine;

static void swap_DrawDim(SwapCtx &x) {
    uint32_t cursor = x.arg(0);
    const uint32_t alpha = x.arg(1) & 0xFF;
    cursor = ehsys::DisableState(x, cursor, 1);
    cursor = ehsys::DisableState(x, cursor, 9);
    cursor = ehsys::SetTextureFunction(x, cursor, 4, 0);
    cursor = ehsys::SetColor(x, cursor, alpha << 24);
    cursor = ehsys::SetSpriteSize(x, cursor, 0, 0, 480, 272);
    cursor = ehsys::DrawSprite(x, cursor, 0, 0, 0, 0, 0, 0, 0);
    cursor = ehsys::EnableState(x, cursor, 9);
    cursor = ehsys::SetTextureFunction(x, cursor, 0, 1);
    cursor = ehsys::SetColor(x, cursor, 0xFFFFFFFFu);
    x.ret(ehsys::EnableState(x, cursor, 1));
}
static SwapReg reg_DrawDim({"libconv_machine.DrawDim", MODULE, fn::DrawDim, swap_DrawDim});

static void swap_DrawName(SwapCtx &x) {
    const uint32_t cursor = x.arg(0);
    const int32_t y = (int32_t)x.arg(1);
    const int32_t column = (int32_t)x.arg(2);
    const ConversionRuntimeState &state = runtimeState(x);
    const uint32_t name = ehsys::CardName(x, state.currentCardId);

    ehsys::SetUiFlag4(x, false);
    ehsys::BeginText(x, cursor);
    if (name) {
        ehsys::SetFontSize(x, state.nameFontWidth, 18);
        ehsys::SetTextColor(x, 0xFF0000FFu);
        ehsys::DrawTextAligned(x, (column + 1) << 6, y << 6, 30720, name);
        ehsys::DrawTextAligned(x, (y + 2) << 6, (column + 1) << 6, 30720, name);
        ehsys::DrawTextAligned(x, (y + 1) << 6, column << 6, 30720, name);
        ehsys::DrawTextAligned(x, (y + 1) << 6, (column + 2) << 6, 30720, name);
        ehsys::SetTextColor(x, 0xFFFFFFFFu);
        ehsys::DrawTextAligned(x, (y + 1) << 6, (column + 1) << 6, 30720, name);
    }
    ehsys::SetUiFlag4(x, true);
    x.ret(ehsys::EndText(x));
}
static SwapReg reg_DrawName({"libconv_machine.DrawName", MODULE, fn::DrawName, swap_DrawName});

static void swap_DrawMessage(SwapCtx &x) {
    constexpr uint32_t kMessageTextResource = 4144;
    constexpr uint32_t kMessageMarkerIndex = 1;
    constexpr int32_t kTextBoxX = 2368;
    constexpr int32_t kTextBoxY = 1856;
    constexpr int32_t kTextBoxWidth = 18176;
    constexpr int32_t kTextBoxHeight = 1920;
    constexpr int32_t kLineWrapWidth = 322;

    uint32_t cursor = x.arg(0);
    ehsys::BeginText(x, cursor);
    ehsys::SetTextColor(x, 0xFFFFFFFF);
    ehsys::SetFontSize(x, 14, 14);
    const uint32_t messageText = kConversionRuntimeState + offsetof(ConversionRuntimeState, messageText);
    ehsys::DrawTextBox(x, kTextBoxX, kTextBoxY, kTextBoxWidth, kTextBoxHeight,
        messageText, runtimeState(x).messageCharacterCount);
    cursor = ehsys::EndText(x);

    ConversionRuntimeState &state = runtimeState(x);
    if (state.flowState == 5) { x.ret(cursor); return; }
    ehsys::SetFontSize(x, 14, 14);
    if (!(state.messageFlags & 1) && !(x.at<uint32_t>(ehsys::FrameCounter(x)) & 8)) {
        x.ret(cursor);
        return;
    }

    const int32_t cursorXUnits = (int32_t)x.callNid(nid::GetTextCursorX);
    const int32_t cursorYUnits = (int32_t)x.callNid(nid::GetTextCursorY);
    const int32_t lineHeightUnits = ehsys::GetLineHeight(x);
    int32_t cursorX = cursorXUnits >> 6;
    int32_t lineY = (cursorYUnits - lineHeightUnits) >> 6;

    const uint32_t textTable = x.callLocal(fn::GetResource, kMessageTextResource);
    const uint32_t markerText = ehsys::GetText(x, textTable, kMessageMarkerIndex);
    GuestStack marker(x, 4);
    x.at<uint16_t>(marker.addr()) = x.at<uint16_t>(markerText);
    x.at<uint16_t>(marker.addr() + 2) = 0;
    const int32_t markerWidth = ehsys::TextWidth(x, marker.addr()) >> 6;
    const int32_t lineHeight = lineHeightUnits >> 6;
    if (cursorX + markerWidth >= kLineWrapWidth) lineY += lineHeight;

    cursor = x.callNid(nid::DisableState, cursor, ehsys::kTexture2D);
    cursor = ehsys::SetTextureFunction(x, cursor, 4, 0);
    cursor = ehsys::SetColor(x, cursor, x.callNid(nid::GetTextColor));
    cursor = ehsys::SetSpriteSize(x, cursor, 0, 0, markerWidth - 2, lineHeight);
    cursor = ehsys::DrawSprite(x, cursor, cursorX + 1, lineY, 0, 0, 0, 0, 0);
    cursor = ehsys::EnableState(x, cursor, ehsys::kTexture2D);
    cursor = ehsys::SetTextureFunction(x, cursor, 0, 1);
    x.ret(ehsys::SetColor(x, cursor, 0xFFFFFFFF));
}
static SwapReg reg_DrawMessage({"libconv_machine.DrawMessage", MODULE, fn::DrawMessage, swap_DrawMessage});
