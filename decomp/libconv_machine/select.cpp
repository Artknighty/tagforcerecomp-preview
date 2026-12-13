/* The conversion machine's card selection flow. */
#include "machine.h"

using namespace libconv_machine;

namespace {

constexpr uint32_t kSelectStepTable = 0x08F050C8;
constexpr uint32_t kSelectFadeOutTarget = 0x08EFFBB8;
constexpr uint32_t kSelectWaitForFadeOutTarget = 0x08EFFBDC;
constexpr uint32_t kSelectOpenPickerTarget = 0x08EFFC04;
constexpr uint32_t kSelectPickerStepTarget = 0x08EFFC90;
constexpr uint32_t kSelectWaitForFadeInTarget = 0x08EFFCF4;
constexpr uint32_t kSelectPrepareMessageTarget = 0x08EFFD98;

constexpr uint32_t kMessageTextResource = 4144;
constexpr uint32_t kMessageIndex = 5;
constexpr uint32_t kFadeMode = 1;
constexpr uint32_t kBlack = 0xFF000000;
constexpr uint32_t kFadeFrames = 16;
constexpr uint32_t kSelectedCardLimit = 10;

struct CardPickerResources {
    uint32_t modelHeap;
    uint32_t cardPictureCache;
    uint32_t cardPack1;
    uint32_t cardPack2;
};
static_assert(sizeof(CardPickerResources) == 16, "card picker resource arguments");

}  // namespace

static void swap_Select(SwapCtx &x) {
    ConversionRuntimeState &state = runtimeState(x);
    if (state.step >= 6) { x.ret(0); return; }

    uint32_t target = x.at<uint32_t>(
        here(x, kSelectStepTable) + state.step * sizeof(uint32_t));

    if (target == here(x, kSelectFadeOutTarget)) {
        ehsys::FadeTo(x, kFadeMode, kBlack, kFadeFrames);
        ++state.step;
        target = here(x, kSelectWaitForFadeOutTarget);
    }

    if (target == here(x, kSelectWaitForFadeOutTarget)) {
        if (!ehsys::IsFadeDone(x)) { x.ret(0); return; }
        ++state.step;
        target = here(x, kSelectOpenPickerTarget);
    }

    if (target == here(x, kSelectOpenPickerTarget)) {
        GuestStack stack(x, 32);
        CardPickerResources &resources = x.at<CardPickerResources>(stack.addr() + 16);
        resources.modelHeap = state.modelHeap;
        resources.cardPictureCache = state.cardPictureCache;
        resources.cardPack1 = x.callLocal(fn::GetPackResource, 1);
        resources.cardPack2 = x.callLocal(fn::GetPackResource, 2);

        state.selectedCardCount = 0;
        x.callNid(nid::SelectCardStart, 1, stack.addr() + 16,
            kConversionRuntimeState + offsetof(ConversionRuntimeState, selectedCardCount),
            kConversionRuntimeState + offsetof(ConversionRuntimeState, selectedCards));
        state.lidState |= 1;
        ++state.step;
        target = here(x, kSelectPickerStepTarget);
    }

    if (target == here(x, kSelectPickerStepTarget)) {
        const uint32_t result = x.callNid(nid::SelectCardStep);
        if (result != 1) { x.ret(result); return; }
        ehsys::SetScreenOverlay(x, false);
        ehsys::FadeFrom(x, kFadeMode, kBlack, kFadeFrames);
        ++state.step;
        state.lidState &= (uint8_t)~1;
        target = here(x, kSelectWaitForFadeInTarget);
    }

    if (target == here(x, kSelectWaitForFadeInTarget)) {
        if (!ehsys::IsFadeDone(x)) { x.ret(0); return; }
        if ((int32_t)state.selectedCardCount >= (int32_t)kSelectedCardLimit)
            ++state.step;

        for (int32_t i = 0; i < (int32_t)state.selectedCardCount; ++i)
            x.callNid(nid::UnknownCae5e2ed, state.selectedCards[i], 0);

        x.callNid(nid::MemSet, kConversionRuntimeState + offsetof(ConversionRuntimeState, flyingCards),
            0, sizeof(state.flyingCards));
        state.flowState = 3;
        state.step = 0;
        state.timer = 0;
        x.ret(x.callLocal(fn::SetAnimation, 0));
        return;
    }

    if (target == here(x, kSelectPrepareMessageTarget)) {
        const uint32_t textTable = x.callLocal(fn::GetResource, kMessageTextResource);
        const uint32_t text = ehsys::GetText(x, textTable, kMessageIndex);
        const uint32_t destination =
            kConversionRuntimeState + offsetof(ConversionRuntimeState, messageText);
        x.callNid(nid::CopyText, destination, text);
        state.messageTextLength = (uint16_t)x.callNid(nid::CountVisibleChars, destination);
        state.messageCharacterCount = 0;
        state.step = 0;
        state.timer = 0;
        state.messageFlags |= 1;
        state.flowState = 7;
        x.ret(x.callLocal(fn::SetAnimation, 0));
        return;
    }

    x.ret(0);
}
static SwapReg reg_Select({"libconv_machine.Select", MODULE, fn::Select, swap_Select});
