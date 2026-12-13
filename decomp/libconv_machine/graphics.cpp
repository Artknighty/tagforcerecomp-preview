/* Small graphics and model state helpers. */
#include "machine.h"

using namespace libconv_machine;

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
