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
