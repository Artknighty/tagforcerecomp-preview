/* libpassword swaps: the screen's life cycle (start, the per-frame step, the end) and its resources: the pack file
 * labo/password.ehp, the table of files found in it and the card picture cache. */
#include "password.h"

using namespace libpassword;

/* module_start: the module is a library, there is nothing to set up */
static void swap_ModuleStart(SwapCtx &x) { x.ret(0); }
static SwapReg reg_ModuleStart({"libpassword.ModuleStart", MODULE, fn::ModuleStart, swap_ModuleStart, true});

/* ---------------------------------------------------------------- resources */

/* FUN_08efcd6c: marks "no file read running" and sorts the resource table by id (FindResource searches it by halves). */
static void swap_ResetResources(SwapCtx &x) {
    x.callNid(nid::MemSet, here(x, kLoad), 0, 1);
    load(x) |= kLoadIdle;
    x.ret(x.callNid(nid::Sort, here(x, kResources), kResourceCount, sizeof(Resource), x.addr(fn::CompareResources)));
}
static void regions_ResetResources(SwapCtx &x, Regions &r) { touch(r, here(x, kLoad), 1); touch(r, here(x, kResources), sizeof(Resource) * kResourceCount); }
static SwapReg reg_ResetResources({"libpassword.ResetResources", MODULE, fn::ResetResources, swap_ResetResources, false, regions_ResetResources});

/* FUN_08efd1d0(a, b): sort order of two resource rows: by their 16-bit id */
static void swap_CompareResources(SwapCtx &x) { x.ret((uint32_t)x.at<uint16_t>(x.arg(0)) - x.at<uint16_t>(x.arg(1))); }
static SwapReg reg_CompareResources({"libpassword.CompareResources", MODULE, fn::CompareResources, swap_CompareResources, true});

/* FUN_08efd1e0(id, table, count): the row of `id` in a table of 16-byte rows sorted by id, or -1 */
static void swap_FindResource(SwapCtx &x) {
    const int32_t id = (int32_t)(x.arg(0) & 0xFFFF);
    const uint32_t table = x.arg(1);
    int32_t low = 0, high = (int32_t)x.arg(2) - 1;
    while (low <= high) {
        const int32_t middle = (low + high) / 2;
        const int32_t value = x.at<uint16_t>(table + 16 * middle);
        if (value == id) { x.ret((uint32_t)middle); return; }
        if (value < id) low = middle + 1; else high = middle - 1;
    }
    x.ret(0xFFFFFFFFu);
}
static SwapReg reg_FindResource({"libpassword.FindResource", MODULE, fn::FindResource, swap_FindResource, true});

/* FUN_08efcf4c: the pack, once its read was started; the first call while no read is running starts reading labo/password.ehp into
 * a block of the screen's heap (OnPackLoaded registers it when the read ends). Returns 0 until then. */
static void swap_RequestPack(SwapCtx &x) {
    const uint32_t pack = x.at<uint32_t>(here(x, kPack));
    if (pack) { x.ret(pack); return; }
    if (!(load(x) & kLoadIdle)) { x.ret(0); return; }
    load(x) &= ~kLoadIdle;
    const uint32_t size = ehsys::FileSize(x, kPackDevice, here(x, kPackFile));
    const uint32_t buffer = ehsys::Alloc(x, state(x).heap, size);
    x.at<uint32_t>(here(x, kPack)) = buffer;
    ehsys::ReadFileAsync(x, kPackDevice, here(x, kPackFile), buffer, size, x.addr(fn::OnPackLoaded), buffer);
    x.ret(0);
}
static SwapReg reg_RequestPack({"libpassword.RequestPack", MODULE, fn::RequestPack, swap_RequestPack});

/* FUN_08efd140(buffer, result): end of the pack's read. A positive result registers the pack and moves the load on one step. Returns
 * whether the read worked. */
static void swap_OnPackLoaded(SwapCtx &x) {
    const uint32_t buffer = x.arg(0);
    const bool ok = (int32_t)x.arg(1) > 0;
    if (ok) {
        if (buffer) ehsys::RegisterArchive(x, 0, buffer);
        setLoadStep(x, loadStep(x) + 1);
    }
    load(x) |= kLoadIdle;
    x.ret(ok);
}
static SwapReg reg_OnPackLoaded({"libpassword.OnPackLoaded", MODULE, fn::OnPackLoaded, swap_OnPackLoaded});

/* FUN_08efcffc(id): the file of a resource, found in the pack the first time (0 while the pack is not loaded). The language letter
 * goes into the file name. The eight digit tubes share one file; each gets its own copy in the heap so they animate apart. */
static void swap_GetResource(SwapCtx &x) {
    const uint32_t id = x.arg(0);
    const int32_t row = (int32_t)x.callLocal(fn::FindResource, id, here(x, kResources), kResourceCount);
    if (row < 0) { x.ret(0); return; }
    Resource &r = resource(x, row);
    if (r.data) { x.ret(r.data); return; }
    const uint32_t pack = x.callLocal(fn::RequestPack);
    if (!pack) { x.ret(0); return; }
    const int8_t letter = x.at<int8_t>(here(x, kLanguageLetters) + ehsys::GetLanguage(x));
    GuestStack name(x, 256);
    x.callNid(nid::FormatString, name.addr(), r.name, (uint32_t)(int32_t)letter);
    r.data = ehsys::FindTexture(x, pack, name.addr(), 0);
    const int32_t id16 = (int32_t)(id & 0xFFFF);
    if (id16 >= kResFirstDigit && id16 <= kResLastDigit) {
        const uint32_t shared = r.data;
        const uint32_t size = x.callNid(nid::ArchiveEntrySize, pack, shared);
        r.data = ehsys::Alloc(x, state(x).heap, size);
        x.callNid(nid::MemCopy, r.data, shared, size);
    }
    x.ret(r.data);
}
static SwapReg reg_GetResource({"libpassword.GetResource", MODULE, fn::GetResource, swap_GetResource});

/* FUN_08efcdd0: one step of the loading; returns 1 when everything is ready. Step 0 opens the card picture cache and starts the
 * pack's read (its callback moves to step 1), step 1 waits for the cache, step 2 resets the keypad and hands the card frame
 * pictures to the card list drawing, step 3 finishes. */
static void swap_LoadStep(SwapCtx &x) {
    if (!(load(x) & kLoadIdle)) { x.ret(0); return; }
    PasswordState &s = state(x);
    switch (loadStep(x)) {
    case 0:
        s.cardPictures = x.callNid(nid::OpenCardPictureCache, here(x, kPictureCacheMemory), kPictureCacheBytes, 0);
        x.callLocal(fn::RequestPack);
        x.ret(0);
        return;
    case 1:
        if (x.callNid(nid::CardPictureCacheReady, s.cardPictures)) setLoadStep(x, loadStep(x) + 1);
        x.ret(0);
        return;
    case 2: {
        x.callLocal(fn::ResetKeypad);
        GuestStack setup(x, 48);   /* the card list's setup: five pictures, then at +0x1C the picture cache */
        x.callNid(nid::MemSet, setup.addr(), 0, 36);
        x.at<uint32_t>(setup.addr() + 0) = x.callLocal(fn::GetResource, kResIcon1);
        x.at<uint32_t>(setup.addr() + 4) = x.callLocal(fn::GetResource, kResIcon3);
        x.at<uint32_t>(setup.addr() + 8) = x.callLocal(fn::GetResource, kResStatNumbers);
        x.at<uint32_t>(setup.addr() + 12) = x.callLocal(fn::GetResource, kResFrame);
        x.at<uint32_t>(setup.addr() + 16) = x.callLocal(fn::GetResource, kResSpellTrap);
        x.at<uint32_t>(setup.addr() + 28) = s.cardPictures;
        x.callNid(nid::InitCardList, setup.addr());
        setLoadStep(x, loadStep(x) + 1);
        x.ret(0);
        return;
    }
    default:
        setLoadStep(x, 0);
        x.ret(1);
        return;
    }
}
static SwapReg reg_LoadStep({"libpassword.LoadStep", MODULE, fn::LoadStep, swap_LoadStep});

/* ---------------------------------------------------------------- the screen */

/* FUN_08efca08 (export PasswordStart): clears the state, makes the heap, starts the sound scene and sets the text options of the
 * language (Japanese uses the other text style flags). Leaves the last call's result in the result register like the original. */
static void swap_Start(SwapCtx &x) {
    x.callNid(nid::MemSet, here(x, kState), 0, sizeof(PasswordState));
    state(x).heap = ehsys::InitHeap(x, here(x, kHeapMemory), kHeapBytes);
    x.callImport("sceKernelChangeCurrentThreadAttr", 0, kThreadAttribute);
    x.callLocal(fn::ResetResources);
    x.callNidKeepRegs(nid::ReleaseSoundGroup);
    x.callNid(nid::StartSoundScene, kSoundScene);
    ehsys::SetUiFlag4(x, true);
    ehsys::SetUiFlag2(x, true);
    const bool japanese = ehsys::GetLanguage(x) == 0;
    ehsys::SetUiFlag1(x, japanese);
    ehsys::SetUiFlag8(x, !japanese);
    x.callNid(nid::SetTextFlags, 0x80);
}
static SwapReg reg_Start({"libpassword.Start", MODULE, fn::Start, swap_Start});

/* Leaves a finished scene (found / not found / quit): fade out, then close. */
static void beginClosing(SwapCtx &x) {
    PasswordState &s = state(x);
    s.step = 0;
    s.timer = 0;
    s.scene = kSceneClosing;
    ehsys::FadeTo(x, 1, kBlack, kFadeFrames);
    ehsys::SetAttractTimer(x, kAttractFrames);
}

/* FUN_08efcac0 (export PasswordStep): one frame of the screen; returns 1 once it has closed and freed its resources. */
static void swap_Step(SwapCtx &x) {
    PasswordState &s = state(x);
    switch (s.scene) {
    case kSceneLoading:
        if (x.callLocal(fn::LoadStep) == 0) break;
        s.scene = kSceneIntro;
        ehsys::FadeFrom(x, 1, kBlack, kFadeFrames);
        x.callNid(nid::StopSoundChannel, kMenuLoopChannel);
        ehsys::PlaySound(x, kSoundHum);
        ehsys::SetScreenOverlay(x, false);
        break;
    case kSceneIntro: x.callLocal(fn::Intro); break;
    case kSceneInput: x.callLocal(fn::Input); break;
    case kSceneCheck: x.callLocal(fn::Check); break;
    case kSceneFound: if (x.callLocal(fn::Found)) beginClosing(x); break;
    case kSceneNotFound: if (x.callLocal(fn::NotFound)) beginClosing(x); break;
    case kSceneQuit: if (x.callLocal(fn::Quit)) beginClosing(x); break;
    case kSceneClosing: if (x.callNid(nid::IsFadeDone)) s.scene = kSceneUnload; break;
    case kSceneUnload: if (x.callLocal(fn::Unload)) { x.ret(1); return; } break;
    default: break;
    }
    x.ret(0);
}
static SwapReg reg_Step({"libpassword.Step", MODULE, fn::Step, swap_Step});

/* FUN_08efcc9c: frees the screen, one part per frame (uses `step`): waits for the sound loads and unloads the sound scene, clears
 * the card list and closes the picture cache, then waits for the cache to finish. Returns 1 when done. */
static void swap_Unload(SwapCtx &x) {
    PasswordState &s = state(x);
    switch (s.step) {
    case 0:
        if (x.callNidKeepRegs(nid::PendingLoadsB) != 0) break;
        x.callNid(nid::UnloadSoundScene, kSoundScene);
        s.step++;
        break;
    case 1:
        x.callNid(nid::SetTextFlags, 0);
        x.callNidKeepRegs(nid::ClearCardList);
        if (s.cardPictures == 0) break;   /* (never happens: the cache is opened while loading) */
        x.callNid(nid::CloseCardPictureCache, s.cardPictures);
        s.step++;
        break;
    case 2:
        if (x.callNid(nid::CardPictureCacheIdle, s.cardPictures) == 0) break;
        x.ret(1);
        return;
    }
    x.ret(0);
}
static SwapReg reg_Unload({"libpassword.Unload", MODULE, fn::Unload, swap_Unload});
