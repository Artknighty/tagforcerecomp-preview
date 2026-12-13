/* Animation timing records and their optional sprite resources. */
#include "machine.h"

using namespace libconv_machine;

static void swap_SetAnimation(SwapCtx &x) {
    const uint32_t index = x.arg(0) & 0xFFFF;
    AnimationEntry &entry = animationEntry(x, index);
    const uint16_t interval = (uint16_t)x.arg(1);
    entry.interval = interval;
    if (interval) { x.ret(index << 2); return; }
    const uint32_t resource = x.callLocal(fn::GetResource, entry.resourceId);
    if (resource) x.callNid(nid::SetResourceFrame, resource, 0);
    x.ret(resource ? x.c->r[2] : 0);
}
static SwapReg reg_SetAnimation({"libconv_machine.SetAnimation", MODULE, fn::SetAnimation, swap_SetAnimation});

static void swap_GetAnimation(SwapCtx &x) {
    const uint32_t index = x.arg(0) & 0xFFFF;
    const AnimationEntry &entry = animationEntry(x, index);
    x.at<uint16_t>(x.arg(1)) = entry.resourceId;
    x.at<uint16_t>(x.arg(2)) = entry.interval;
    x.ret(index << 2);
}
static SwapReg reg_GetAnimation({"libconv_machine.GetAnimation", MODULE, fn::GetAnimation, swap_GetAnimation});

static void swap_DrawAnimation(SwapCtx &x) {
    const uint32_t list = x.arg(0);
    const uint32_t index = x.arg(1) & 0xFFFF;
    const AnimationEntry &entry = animationEntry(x, index);
    if (!entry.interval) { x.ret(list); return; }

    const uint32_t sprite = x.callLocal(fn::GetResource, entry.resourceId);
    if (!sprite) { x.ret(list); return; }

    GuestStack frameState(x, 96);
    x.callNid(nid::MemSet, frameState.addr(), 0, 96);
    x.at<uint32_t>(frameState.addr()) = x.at<uint32_t>(ehsys::FrameCounter(x));

    uint32_t cursor = ehsys::BeginSpriteDraw(x, list);
    if (entry.interval == 1) {
        cursor = ehsys::DrawSpriteResource(x, cursor, sprite, frameState.addr());
        if (!cursor) {
            cursor = ehsys::EndSpriteDraw(x, cursor);
            cursor = ehsys::EnableState(x, cursor, ehsys::kBlend);
            x.ret(ehsys::SetBlend(x, cursor, 0, 2, 3, 0, 0));
            return;
        }
    }

    const uint32_t nextFrame = x.callNid(nid::GetSpriteFrameCount, sprite) + entry.interval;
    const uint32_t length = x.callNid(nid::GetAnimationLength, sprite);
    uint32_t frame = nextFrame;
    if ((int32_t)nextFrame >= (int32_t)(length - 1)) {
        const uint32_t divisor = x.callNid(nid::GetAnimationLength, sprite) - 1;
        frame = divisor ? (uint32_t)((int32_t)nextFrame % (int32_t)divisor) : 0;
    }

    x.callNid(nid::SetResourceFrame, sprite, frame);
    cursor = ehsys::DrawSpriteResource(x, cursor, sprite, frameState.addr());
    cursor = ehsys::EndSpriteDraw(x, cursor);
    cursor = ehsys::EnableState(x, cursor, ehsys::kBlend);
    x.ret(ehsys::SetBlend(x, cursor, 0, 2, 3, 0, 0));
}
static SwapReg reg_DrawAnimation({"libconv_machine.DrawAnimation", MODULE, fn::DrawAnimation, swap_DrawAnimation});

static void swap_AnimationLength(SwapCtx &x) {
    const AnimationEntry &entry = animationEntry(x, x.arg(0) & 0xFFFF);
    const uint32_t resource = x.callLocal(fn::GetResource, entry.resourceId);
    if (!resource || !entry.interval) { x.ret(0); return; }
    const uint32_t length = x.callNid(nid::GetAnimationLength, resource);
    x.ret((int32_t)length / (int32_t)entry.interval);
}
static SwapReg reg_AnimationLength({"libconv_machine.AnimationLength", MODULE, fn::AnimationLength, swap_AnimationLength});

static void playAnimationSound(SwapCtx &x, uint32_t index, uint32_t fallbackSound) {
    const AnimationEntry &entry = animationEntry(x, index);
    if (!entry.interval) return;
    const uint32_t resource = x.callLocal(fn::GetResource, entry.resourceId);
    if (x.callNid(nid::GetSpriteFrameCount, resource) == 0) ehsys::PlaySound(x, fallbackSound);
}

static void swap_PlayAnimationSounds(SwapCtx &x) {
    playAnimationSound(x, 1, 25210);
    playAnimationSound(x, 6, 25207);
    playAnimationSound(x, 7, 25208);
}
static SwapReg reg_PlayAnimationSounds({"libconv_machine.PlayAnimationSounds", MODULE, fn::PlayAnimationSounds, swap_PlayAnimationSounds});

static void swap_SetMeter(SwapCtx &x) {
    const uint32_t value = x.arg(0) & 0xFFFF;
    const uint32_t resource = x.callLocal(fn::GetResource, 4115);
    if (!resource) { x.ret(0); return; }

    const uint32_t frame = value == 101 ? 114 : value == 100 ? 101 : (value + 1) & 0xFFFF;
    const uint32_t lastFrame = value == 101 ? 149 : value == 100 ? 102 : value + 2;
    x.ret(x.callNid(nid::SetSpriteFrame, resource, frame, lastFrame));
}
static SwapReg reg_SetMeter({"libconv_machine.SetMeter", MODULE, fn::SetMeter, swap_SetMeter});
