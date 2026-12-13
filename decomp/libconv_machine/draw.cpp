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
