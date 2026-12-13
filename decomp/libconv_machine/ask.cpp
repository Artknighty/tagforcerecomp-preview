#include "machine.h"

using namespace libconv_machine;

namespace {
bool buttonPressed(SwapCtx &x, uint32_t role) {
    const uint32_t pad = ehsys::GetInput(x);
    const uint32_t mask = x.callNid(nid::GetButtonMask, role) & 0xFFFF;
    return (x.at<ehsys::PadState>(pad).pressed & mask) != 0;
}
}  // namespace

static void swap_Ask(SwapCtx &x) {
    ConversionRuntimeState &state = runtimeState(x);
    if (state.step > 1) { x.ret(0); return; }

    if (state.step == 0) {
        if (++state.timer < 2) { x.ret(0); return; }
        state.timer = 0;
        if (++state.messageCharacterCount >= state.messageTextLength) {
            ++state.step;
            state.messageFlags &= (uint8_t)~1;
        }
    }

    uint16_t nextState = state.flowState;
    if (state.flowState == 7) {
        if (buttonPressed(x, 1)) nextState = 8;
        else if (buttonPressed(x, 0)) nextState = 1;
    } else if (state.flowState == 6) {
        if (buttonPressed(x, 1)) nextState = 1;
        else if (buttonPressed(x, 0)) nextState = 8;
    }

    if (nextState != state.flowState) {
        state.step = 0;
        state.timer = 0;
        state.flowState = nextState;
        x.callNid(nid::FadeTo, 1, 0xFF000000, 16);
        x.callNid(nid::SetAttractTimer, 600);
    }
    x.ret(0);
}
static SwapReg reg_Ask({"libconv_machine.Ask", MODULE, fn::Ask, swap_Ask});
