/* Resource tables and asynchronous pack loading for the conversion machine. */
#include "machine.h"

using namespace libconv_machine;

static void swap_ModuleEntry(SwapCtx &x) { x.ret(0); }
static SwapReg reg_ModuleEntry({"libconv_machine.ModuleEntry", MODULE, fn::ModuleEntry, swap_ModuleEntry, true});

static void swap_CompareResources12(SwapCtx &x) {
    const uint32_t left = x.at<Resource12>(x.arg(0)).id;
    const uint32_t right = x.at<Resource12>(x.arg(1)).id;
    x.ret(left - right);
}
static SwapReg reg_CompareResources12({"libconv_machine.CompareResources12", MODULE, fn::CompareResources12, swap_CompareResources12, true});

static void swap_CompareResources(SwapCtx &x) {
    const uint32_t left = x.at<Resource16>(x.arg(0)).id;
    const uint32_t right = x.at<Resource16>(x.arg(1)).id;
    x.ret(left - right);
}
static SwapReg reg_CompareResources({"libconv_machine.CompareResources", MODULE, fn::CompareResources, swap_CompareResources, true});

static int32_t findResource(SwapCtx &x, uint16_t id, uint32_t table, int32_t count, uint32_t rowBytes) {
    int32_t low = 0, high = count - 1;
    while (low <= high) {
        const int32_t middle = low + (high - low) / 2;
        const uint32_t address = table + (uint32_t)middle * rowBytes;
        const uint16_t found = x.at<ResourceHeader>(address).id;
        if (found == id) return middle;
        if (found < id) low = middle + 1;
        else high = middle - 1;
    }
    return -1;
}

static void swap_FindResource12(SwapCtx &x) {
    x.ret((uint32_t)findResource(x, (uint16_t)x.arg(0), x.arg(1), (int32_t)x.arg(2), sizeof(Resource12)));
}
static SwapReg reg_FindResource12({"libconv_machine.FindResource12", MODULE, fn::FindResource12, swap_FindResource12, true});

static void swap_FindResource(SwapCtx &x) {
    x.ret((uint32_t)findResource(x, (uint16_t)x.arg(0), x.arg(1), (int32_t)x.arg(2), x.arg(3)));
}
static SwapReg reg_FindResource({"libconv_machine.FindResource", MODULE, fn::FindResource, swap_FindResource, true});

static void swap_ResetResources(SwapCtx &x) {
    x.callNid(nid::MemSet, kPackLoadFlags, 0, 1);
    packLoadState(x).flags |= 1;
    x.callNid(nid::Sort, here(x, kResources12), kResource12Count, sizeof(Resource12), x.addr(fn::CompareResources12));
    x.callNid(nid::Sort, here(x, kResources16), kResource16Count, sizeof(Resource16), x.addr(fn::CompareResources));
    x.ret(x.callNid(nid::Sort, here(x, kResources20), kResource20Count, sizeof(Resource20), x.addr(fn::CompareResources)));
}
static void regions_ResetResources(SwapCtx &x, Regions &regions) {
    touch(regions, kPackLoadFlags, 1);
    touch(regions, here(x, kResources12), sizeof(Resource12) * kResource12Count);
    touch(regions, here(x, kResources16), sizeof(Resource16) * kResource16Count);
    touch(regions, here(x, kResources20), sizeof(Resource20) * kResource20Count);
}
static SwapReg reg_ResetResources({"libconv_machine.ResetResources", MODULE, fn::ResetResources, swap_ResetResources, false, regions_ResetResources});

static void swap_GetPackResource(SwapCtx &x) {
    const uint16_t id = (uint16_t)x.arg(0);
    int32_t row = -1;
    for (uint32_t i = 0; i < kPackResourceCount; ++i) {
        if (packResource(x, i).id == id) { row = (int32_t)i; break; }
    }
    if (row < 0) { x.ret(0); return; }

    PackResource &resource = packResource(x, (uint32_t)row);
    if (resource.buffer) { x.ret(resource.buffer); return; }
    if (!(packLoadState(x).flags & 1)) { x.ret(0); return; }

    GuestStack path(x, 256);
    const int8_t language = x.at<int8_t>(here(x, kLanguageLetters) + ehsys::GetLanguage(x));
    x.callNid(nid::FormatString, path.addr(), resource.pathFormat, (uint32_t)(int32_t)language);
    packLoadState(x).flags &= (uint8_t)~1;
    const uint32_t size = ehsys::FileSize(x, kPackDevice, path.addr());
    const uint32_t buffer = ehsys::Alloc(x, runtimeState(x).modelHeap, size);
    resource.buffer = buffer;
    ehsys::ReadFileAsync(x, kPackDevice, path.addr(), buffer, size, x.addr(fn::PackLoaded), buffer);
    x.ret(0);
}
static SwapReg reg_GetPackResource({"libconv_machine.GetPackResource", MODULE, fn::GetPackResource, swap_GetPackResource});

static uint32_t findTextureByFormat(SwapCtx &x, uint32_t archive, uint32_t pathFormat, int8_t letter) {
    GuestStack path(x, 256);
    x.callNid(nid::FormatString, path.addr(), pathFormat, (uint32_t)(int32_t)letter);
    return ehsys::FindTexture(x, archive, path.addr(), 0);
}

static void swap_GetResource(SwapCtx &x) {
    const uint16_t id = (uint16_t)x.arg(0);
    if (id & 0x8000) {
        const int32_t index = findResource(x, id, here(x, kResources12), (int32_t)kResource12Count, sizeof(Resource12));
        if (index < 0) { x.ret(0); return; }
        Resource12 &resource = x.at<Resource12>(here(x, kResources12) + sizeof(Resource12) * (uint32_t)index);
        if (resource.data) { x.ret(resource.data); return; }
        const uint32_t archive = x.callLocal(fn::GetPackResource, 1);
        if (!archive) { x.ret(0); return; }

        int8_t letter;
        if (id >= 0x8036 && id < 0x8038) {
            const uint32_t mode = x.callNid(nid::GetUiMode);
            letter = x.at<int8_t>(here(x, kUiVariantLetters) + mode);
        } else {
            letter = x.at<int8_t>(here(x, kLanguageLetters) + ehsys::GetLanguage(x));
        }
        resource.data = findTextureByFormat(x, archive, resource.name, letter);
        x.ret(resource.data);
        return;
    }

    if (id & 0x1000) {
        const int32_t index = findResource(x, id, here(x, kResources16), (int32_t)kResource16Count, sizeof(Resource16));
        if (index < 0) { x.ret(0); return; }
        Resource16 &resource = x.at<Resource16>(here(x, kResources16) + sizeof(Resource16) * (uint32_t)index);
        if (resource.buffer) { x.ret(resource.buffer); return; }
        const uint32_t archive = x.callLocal(fn::GetPackResource, 2);
        if (!archive) { x.ret(0); return; }
        const int8_t letter = x.at<int8_t>(here(x, kLanguageLetters) + ehsys::GetLanguage(x));
        resource.buffer = findTextureByFormat(x, archive, resource.pathFormat, letter);
        x.ret(resource.buffer);
        return;
    }
    x.ret(0);
}
static SwapReg reg_GetResource({"libconv_machine.GetResource", MODULE, fn::GetResource, swap_GetResource});

static void swap_GetModel(SwapCtx &x) {
    const uint16_t id = (uint16_t)x.arg(0);
    const int32_t index = (int32_t)x.callLocal(fn::FindResource, id, here(x, kResources20),
        kResource20Count, sizeof(Resource20));
    if (index < 0) { x.ret(0); return; }
    Resource20 &resource = x.at<Resource20>(here(x, kResources20) + sizeof(Resource20) * (uint32_t)index);
    if (resource.model) { x.ret(resource.model); return; }
    if (!(id & 0x1000)) { x.ret(0); return; }

    const uint32_t archive = x.callLocal(fn::GetPackResource, 2);
    if (!archive) { x.ret(0); return; }
    const uint32_t source = ehsys::FindTexture(x, archive, resource.modelSource, 0);
    const uint32_t metadata = resource.modelMetadata
        ? ehsys::FindTexture(x, archive, resource.modelMetadata, 0) : 0;
    const uint32_t companion = resource.modelCompanion
        ? ehsys::FindTexture(x, archive, resource.modelCompanion, 0) : 0;

    if (!metadata) {
        resource.model = x.callNid(nid::LoadModelResource, source, 0);
    } else if (x.at<uint32_t>(metadata) == kModelMetadataMagic) {
        resource.model = x.callNid(nid::LoadModelResource, source, 0);
        resource.model = x.callNid(nid::ConfigureModelResource, resource.model, metadata);
    } else {
        resource.model = x.callNid(nid::LoadModelResource, source, metadata);
    }
    if (companion) {
        resource.model = x.callNid(nid::AttachModelResource, resource.model, companion);
    }
    x.ret(resource.model);
}
static SwapReg reg_GetModel({"libconv_machine.GetModel", MODULE, fn::GetModel, swap_GetModel});

static void swap_PackLoaded(SwapCtx &x) {
    const bool success = (int32_t)x.arg(1) > 0;
    uint8_t &flags = packLoadState(x).flags;
    if (success) {
        if (x.arg(0)) x.callNid(nid::RegisterArchive, 0, x.arg(0));
        uint32_t step = ((uint32_t)flags >> 1) & 0x7F;
        step = (step + 1) & 0x7F;
        flags = (uint8_t)((flags & 1) | (step << 1));
    }
    flags |= 1;
    x.ret(success);
}
static SwapReg reg_PackLoaded({"libconv_machine.PackLoaded", MODULE, fn::PackLoaded, swap_PackLoaded});

static void swap_LoadPoll(SwapCtx &x) {
    const uint8_t flags = packLoadState(x).flags;
    if (!(flags & 1)) { x.ret(0); return; }

    switch (loadStep(x)) {
    case 0:
        runtimeState(x).cardPictureCache = x.callNid(nid::OpenCardPictureCache,
            here(x, kCardPictureCacheMemory), kCardPictureCacheBytes, 0);
        x.callLocal(fn::GetPackResource, 2);
        x.ret(0);
        return;
    case 1:
        x.callLocal(fn::GetPackResource, 1);
        x.ret(0);
        return;
    case 2:
        if (!x.callNid(nid::CardPictureCacheReady, runtimeState(x).cardPictureCache)) {
            x.ret(0);
            return;
        }
        setLoadStep(x, loadStep(x) + 1);
        x.ret(0);
        return;
    case 3:
        x.callNid(nid::QueueLoad, 2, here(x, kModulePath), x.addr(fn::ModuleLoaded), 0);
        setLoadStep(x, loadStep(x) + 1);
        x.ret(0);
        return;
    default:
        x.callLocal(fn::CloseLid);
        setLoadStep(x, 0);
        x.ret(1);
        return;
    }
}
static SwapReg reg_LoadPoll({"libconv_machine.LoadPoll", MODULE, fn::LoadPoll, swap_LoadPoll});

static void swap_ModuleLoaded(SwapCtx &x) {
    const uint32_t moduleId = x.arg(0);
    if ((int32_t)x.arg(1) <= 0) { x.ret(0); return; }
    GuestStack status(x, 4);
    x.callImport("sceKernelStartModule", moduleId, 4, status.addr(), 0, 0);
    runtimeState(x).loadedModuleId = moduleId;
    x.ret(1);
}
static SwapReg reg_ModuleLoaded({"libconv_machine.ModuleLoaded", MODULE, fn::ModuleLoaded, swap_ModuleLoaded});

static void swap_PickCard(SwapCtx &x) {
    const CardPool &pool = x.at<CardPool>(here(x, kCardPools) + sizeof(CardPool) * x.arg(0));
    const int32_t count = (int32_t)pool.count;
    const int32_t selected = (int32_t)x.callNidKeepRegs(nid::GetConversionCardValue) % count;
    x.ret(x.at<uint16_t>(pool.cardIds + 2 * selected));
}
static SwapReg reg_PickCard({"libconv_machine.PickCard", MODULE, fn::PickCard, swap_PickCard});
