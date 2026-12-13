/* Module teardown and model-heap wrappers. */
#include "machine.h"

using namespace libconv_machine;

static void swap_ConvInit(SwapCtx &x) {
    x.callNid(nid::MemSet, kConversionRuntimeState + offsetof(ConversionRuntimeState, unknown5F80), 0, 3300);
    runtimeState(x).modelHeap = ehsys::InitHeap(x, here(x, 0x08F05F80), 0x600000);
    x.callImport("sceKernelChangeCurrentThreadAttr", 0, 0x4000);
    x.callLocal(fn::InitGraphics);
    x.callLocal(fn::ResetResources);
    x.callNidKeepRegs(nid::ReleaseSoundGroup);
    x.callNid(nid::StartSoundScene, kSoundScene);
    ehsys::SetUiFlag4(x, true);
    ehsys::SetUiFlag2(x, true);
    const bool japanese = ehsys::GetLanguage(x) == 0;
    ehsys::SetUiFlag1(x, japanese);
    ehsys::SetUiFlag8(x, !japanese);
}
static SwapReg reg_ConvInit({"libconv_machine.ConvInit", MODULE, fn::ConvInit, swap_ConvInit});

static void swap_Term(SwapCtx &x) {
    ConversionRuntimeState &state = runtimeState(x);
    uint16_t &step = state.termStep;
    if (step == 2) {
        x.ret(x.callNid(nid::CardPictureCacheIdle, state.cardPictureCache));
        return;
    }
    if (step > 2) { x.ret(0); return; }

    if (step == 0) {
        if (x.callNidKeepRegs(nid::PendingLoadsB) != 0) { x.ret(0); return; }
        x.callNid(nid::UnloadSoundScene, kSoundScene);
        ++step;
    }
    if (step == 1) {
        x.callNid(nid::ClearCardList);
        const uint32_t cache = state.cardPictureCache;
        if (cache) x.callNid(nid::CloseCardPictureCache, cache);
        ++step;
    }

    const uint32_t moduleId = state.loadedModuleId;
    if ((int32_t)moduleId > 0) {
        x.callImport("sceKernelStopModule", moduleId, 0, 0, 0, 0);
        x.callImport("sceKernelUnloadModule", moduleId);
    }
    x.callNid(nid::DestroyHeap, state.modelHeap);
    x.ret(0);
}
static SwapReg reg_Term({"libconv_machine.Term", MODULE, fn::Term, swap_Term});

static void swap_AllocateModel(SwapCtx &x) {
    x.ret(ehsys::Alloc(x, runtimeState(x).modelHeap, x.arg(0)));
}
static SwapReg reg_AllocateModel({"libconv_machine.AllocateModel", MODULE, fn::AllocateModel, swap_AllocateModel});

static void swap_FreeModel(SwapCtx &x) {
    x.ret(x.callNid(nid::Free, runtimeState(x).modelHeap, x.arg(0)));
}
static SwapReg reg_FreeModel({"libconv_machine.FreeModel", MODULE, fn::FreeModel, swap_FreeModel});
