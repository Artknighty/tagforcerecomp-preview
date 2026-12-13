/* The conversion animation state machine. */
#include "machine.h"

using namespace libconv_machine;

namespace {
constexpr uint32_t kConversionTextResource = 4144;
constexpr uint32_t kConversionTextBuffer = kConversionRuntimeState + offsetof(ConversionRuntimeState, messageText);
constexpr uint32_t kTextTyping = 1;
constexpr uint32_t kFlashFadeMask = 3;
constexpr uint32_t kFlashFadeValueMask = 0xFC;

void setTyping(ConversionRuntimeState &state, bool typing) {
    state.messageFlags = (uint8_t)((state.messageFlags & ~kTextTyping) | (typing ? kTextTyping : 0));
}

void setFlashFade(ConversionRuntimeState &state, uint8_t value) {
    state.flashFadeFlags = (uint8_t)((state.flashFadeFlags & kFlashFadeValueMask) | (value & kFlashFadeMask));
}

void setText(SwapCtx &x, ConversionRuntimeState &state, uint32_t index) {
    const uint32_t table = x.callLocal(fn::GetResource, kConversionTextResource);
    const uint32_t source = ehsys::GetText(x, table, index);
    x.callNid(nid::CopyText, kConversionTextBuffer, source);
    state.messageTextLength = (uint16_t)x.callNid(nid::CountVisibleChars, kConversionTextBuffer);
    state.messageCharacterCount = 0;
}

void pickResult(SwapCtx &x, ConversionRuntimeState &state) {
    state.currentCardId = (uint16_t)x.callLocal(fn::PickCard,
        state.selectedCardCount, state.selectedCardCount,
        kConversionRuntimeState + offsetof(ConversionRuntimeState, selectedCards));
}

void setFlashAnimations(SwapCtx &x, ConversionRuntimeState &state) {
    setFlashFade(state, 2);
    state.flash = 0xFF;
    x.callLocal(fn::SetAnimation, 1, 1);
    x.callLocal(fn::SetAnimation, 2, 1);
}
}  // namespace

static void swap_Convert(SwapCtx &x) {
    ConversionRuntimeState &state = runtimeState(x);

    if (state.step >= 2 && state.step < 8) {
        const uint32_t pad = x.callNid(nid::GetInput);
        if (x.at<ehsys::PadState>(pad).pressed & 0x6000) {
            for (uint32_t i = 0; i < state.selectedCardCount; ++i) {
                state.flyingCards[i].state = 4;
                state.flyingCards[i].timer = 0;
            }
            x.callLocal(fn::SetAnimation, 6, 0);
            pickResult(x, state);
            x.callLocal(fn::SetAnimation, 7, 0);
            x.callNid(nid::StopSoundScene, 0x6276);
            setFlashAnimations(x, state);
            state.glow = 0;
            state.zoom = 0;
            state.timer = 0;
            state.step = 8;
        }
    }

    bool complete = false;
    switch (state.step) {
    case 0:
        setText(x, state, 4);
        state.timer = 0;
        setTyping(state, true);
        ++state.step;
        state.currentCardId = 0;
        state.glow = 0;
        state.zoom = 0;
        break;
    case 1:
        if (++state.timer >= 2) {
            if (++state.messageCharacterCount >= state.messageTextLength) {
                ++state.step;
                setTyping(state, false);
                setFlashFade(state, 1);
                state.flash = 0;
                x.callLocal(fn::SetAnimation, 4, 3);
                x.callLocal(fn::SetAnimation, 5, 1);
                x.callNid(nid::PlaySound, 0x6276);
            }
            state.timer = 0;
        }
        break;
    case 2:
        for (uint32_t i = 0; i < state.selectedCardCount; ++i) {
            state.flyingCards[i].state = 3;
            state.flyingCards[i].timer = -3 * (int32_t)i - 4;
        }
        ++state.step;
        break;
    case 3: {
        FlyingCard *last = nullptr;
        for (uint32_t i = 0; i < state.selectedCardCount; ++i) {
            FlyingCard &card = state.flyingCards[i];
            const int32_t frame = ++card.timer;
            last = &card;
            if (frame > 21) {
                card.state = 4;
                card.timer = 0;
            } else if (frame > 0) {
                const int32_t radius = 100 - frame * 100 / 21;
                const uint32_t random = x.callNid(nid::GetConversionCardValue);
                const int32_t degrees = frame * (20 - (int32_t)(random % 10)) % 360;
                const float angle = 3.1415927f * (float)degrees / 180.0f;
                x.c->f[12].f = angle;
                x.callNid(nid::Cosine);
                card.x = (float)radius * x.c->f[0].f;
                x.c->f[12].f = angle;
                x.callNid(nid::Sine);
                card.y = (float)radius * x.c->f[0].f;
            }
        }
        if (last && last->state == 4) {
            x.callLocal(fn::SetAnimation, 4, 4);
            ++state.step;
        }
        [[fallthrough]];
    }
    case 4:
        if (++state.timer == 45) x.callLocal(fn::SetAnimation, 6, 1);
        if (state.timer > 336) {
            x.callLocal(fn::SetAnimation, 4, 5);
            x.callLocal(fn::SetAnimation, 6, 0);
            x.callLocal(fn::SetAnimation, 7, 1);
            state.timer = 0;
            ++state.step;
        }
        break;
    case 5:
        if (++state.timer >= x.callLocal(fn::AnimationLength, 7)) {
            pickResult(x, state);
            state.timer = 0;
            ++state.step;
        }
        break;
    case 6: {
        ++state.timer;
        const uint32_t length = x.callLocal(fn::AnimationLength, 7);
        if (length) {
            state.glow = (uint8_t)(state.timer * (128 / length));
            state.zoom = (uint8_t)(state.timer * (64 / length) + 64);
        } else {
            state.glow = 0;
            state.zoom = 64;
        }
        if (state.timer >= length) {
            x.callLocal(fn::SetAnimation, 7, 0);
            state.glow = 128;
            state.timer = 0;
            ++state.step;
            x.callNid(nid::StopSoundScene, 0x6276);
            x.callNid(nid::PlaySound, 0x6279);
        }
        break;
    }
    case 7:
        ++state.timer;
        state.glow = (uint8_t)(128 - state.timer * 5);
        state.zoom = (uint8_t)(state.timer * 2 + 128);
        if (state.timer >= 24) {
            setFlashAnimations(x, state);
            state.glow = 0;
            state.zoom = 0;
            state.timer = 0;
            ++state.step;
        }
        break;
    case 8:
        if (++state.timer >= 64) {
            x.callLocal(fn::SetAnimation, 5, 0);
            state.timer = 0;
            ++state.step;
        }
        break;
    case 9:
        if (++state.timer >= 32) {
            state.output.shown = 1;
            state.output.x = -0.3f;
            state.output.y = 52.4f;
            state.output.z = 9.9f;
            state.timer = 0;
            ++state.step;
            x.callNid(nid::PlaySound, 0x627B);
        }
        break;
    case 10:
        state.output.y += 0.6666667f;
        state.output.z -= 0.03f;
        if (++state.timer >= 24) {
            x.callLocal(fn::SetAnimation, 4, 0);
            state.timer = 0;
            ++state.step;
        }
        break;
    case 11:
        if (++state.timer >= 16) {
            x.callLocal(fn::SetAnimation, 8, 1);
            state.timer = 0;
            ++state.step;
            x.callNid(nid::PlaySound, 0x627C);
        }
        break;
    case 12:
        ++state.timer;
        state.output.x += 0.44583333f;
        state.output.y += 4.6666665f;
        state.output.z -= 0.26666668f;
        state.output.rotationX += 3.75f;
        state.output.rotationZ += 7.5f;
        if (state.timer >= 21) x.callLocal(fn::SetAnimation, 8, 0);
        if (state.timer >= 24) {
            state.messageCharacterCount = 0;
            x.callLocal(fn::SetAnimation, 1, 0);
            x.callLocal(fn::SetAnimation, 2, 0);
            state.flowState = 5;
            state.step = 0;
            state.timer = 0;
            state.nameX = 480;
            complete = true;
        }
        break;
    default:
        break;
    }

    x.callLocal(fn::PlayAnimationSounds);
    x.ret(complete);
}
static SwapReg reg_Convert({"libconv_machine.Convert", MODULE, fn::Convert, swap_Convert});
