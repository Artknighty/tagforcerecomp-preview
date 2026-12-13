#include "machine.h"

using namespace libconv_machine;

static void swap_Insert(SwapCtx &x) {
    ConversionRuntimeState &state = runtimeState(x);
    bool complete = false;

    switch (state.step) {
    case 0:
        for (uint32_t i = 0; i < state.selectedCardCount; ++i) {
            FlyingCard &card = state.flyingCards[i];
            card.x = 0.0f;
            card.y = 250.0f + 0.01f * (float)i;
            card.z = 20.0f;
            card.state = 1;
            card.timer = -4 - 3 * (int32_t)i;
        }
        ++state.step;
        break;

    case 1: {
        FlyingCard *lastActive = nullptr;
        for (uint32_t i = 0; i < state.selectedCardCount; ++i) {
            FlyingCard &card = state.flyingCards[i];
            if (card.state != 1) continue;

            lastActive = &card;
            const int32_t frame = ++card.timer;
            if (frame >= 22) {
                card.timer = 0;
                card.state = 2;
            }
            if (frame < 0) continue;
            if (frame == 0) {
                const uint32_t sound = 25200 + (x.callNid(nid::GetConversionCardValue) & 3);
                x.callNid(nid::PlaySound, sound);
            }
            card.y -= 10.476190567016602f;
            card.z -= 1.4285714626312256f;
        }

        if (lastActive && lastActive->state == 2) {
            x.callLocal(fn::SetAnimation, 0, 0);
            state.lidState = (uint8_t)((state.lidState & ~7u) | 4u);
            ++state.step;
            x.callNid(nid::PlaySound, 25205);
        }
        break;
    }

    case 2:
        if (state.lidState & 4) break;
        state.timer = 0;
        ++state.step;
        break;

    case 3: {
        const uint32_t timer = ++state.timer;
        const uint32_t count = state.selectedCardCount;
        if (timer >= count) {
            x.callLocal(fn::SetMeter, count);
            state.flowState = 4;
            state.step = 0;
            complete = true;
        }
        x.callLocal(fn::SetMeter, timer);
        break;
    }

    default:
        break;
    }

    x.ret(complete);
}
static SwapReg reg_Insert({"libconv_machine.Insert", MODULE, fn::Insert, swap_Insert});
