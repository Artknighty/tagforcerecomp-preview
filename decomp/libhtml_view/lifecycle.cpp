/* libhtml_view swaps for module entry, the viewer's main loop, and PSP network/HTTP setup. */
#include "internal.h"

using namespace libhtml_view;

/* module_start registers the main and exit callbacks with the engine. */
static void swap_ModuleStart(SwapCtx &x) {
    x.callNid(nid::RegisterScript, x.addr(fn::Main), x.addr(fn::Exit), x.moved(kScriptData, kBase));
    x.ret(0);
}
static SwapReg reg_ModuleStart({"libhtml_view.ModuleStart", MODULE, fn::ModuleStart, swap_ModuleStart});

/* The help viewer raises its thread stack, initializes the screen, and steps it until it closes. */
static void swap_Main(SwapCtx &x) {
    x.callImport("sceKernelChangeCurrentThreadAttr", 0, 16384);
    x.callLocal(fn::Init);

    while (x.callLocal(fn::Step) == 0) {
        /* WaitFrame receives the registers left by the viewer step. */
        x.callNidKeepRegs(nid::WaitFrame);
    }

    x.callNid(nid::LeaveToScene, kHelpViewerScene, 0);
}
static SwapReg reg_Main({"libhtml_view.Main", MODULE, fn::Main, swap_Main});

/* The registered exit callback has an empty body. */
static void swap_Exit(SwapCtx &) {}
static SwapReg reg_Exit({"libhtml_view.Exit", MODULE, fn::Exit, swap_Exit, true});

/* Network modules are loaded in dependency order. A failure unloads the full list and returns that error. */
static void swap_LoadNetworkModules(SwapCtx &x) {
    static constexpr uint32_t modules[] = {
        kNetModuleCommon, kNetModuleInet, kNetModuleUriParser,
        kNetModuleHttpParser, kNetModuleHttp, kNetModuleSsl,
    };

    for (uint32_t module : modules) {
        const int32_t result = (int32_t)x.callImport("sceUtilityLoadNetModule", module);
        if (result < 0) {
            x.callLocal(fn::UnloadNetworkModules);
            x.ret((uint32_t)result);
            return;
        }
    }
    x.ret(0);
}
static SwapReg reg_LoadNetworkModules({"libhtml_view.LoadNetworkModules", MODULE, fn::LoadNetworkModules, swap_LoadNetworkModules});

/* Unload the network modules in reverse dependency order. */
static void swap_UnloadNetworkModules(SwapCtx &x) {
    static constexpr uint32_t modules[] = {
        kNetModuleSsl, kNetModuleHttp, kNetModuleHttpParser,
        kNetModuleUriParser, kNetModuleInet, kNetModuleCommon,
    };
    for (uint32_t module : modules) x.callImport("sceUtilityUnloadNetModule", module);
}
static SwapReg reg_UnloadNetworkModules({"libhtml_view.UnloadNetworkModules", MODULE, fn::UnloadNetworkModules, swap_UnloadNetworkModules});

/* Initialize SSL, HTTP, HTTPS certificates, and the system cookie store. Each failed stage tears down the partial setup. */
static void swap_InitHttp(SwapCtx &x) {
    int32_t result = (int32_t)x.callImport("sceSslInit", kHttpPoolSize);
    if (result < 0) {
        x.ret((uint32_t)result);
        return;
    }

    result = (int32_t)x.callImport("sceHttpInit", kHttpPoolSize);
    if (result < 0) {
        x.callLocal(fn::EndHttp);
        x.ret((uint32_t)result);
        return;
    }

    result = (int32_t)x.callImport("sceHttpsInit", 0, 0, 0, 0);
    if (result < 0) {
        x.callLocal(fn::EndHttp);
        x.ret((uint32_t)result);
        return;
    }

    result = (int32_t)x.callImport("sceHttpsLoadDefaultCert", 0, 0);
    if (result < 0) {
        x.callLocal(fn::EndHttp);
        x.ret((uint32_t)result);
        return;
    }

    result = (int32_t)x.callImport("sceHttpLoadSystemCookie");
    if (result < 0) {
        x.callLocal(fn::EndHttp);
        x.ret((uint32_t)result);
        return;
    }
    x.ret((uint32_t)result);
}
static SwapReg reg_InitHttp({"libhtml_view.InitHttp", MODULE, fn::InitHttp, swap_InitHttp});

/* End the cookie, HTTPS certificate, HTTP, and SSL facilities in the order used by the module. */
static void swap_EndHttp(SwapCtx &x) {
    x.callImport("sceHttpSaveSystemCookie");
    x.callImport("sceHttpsEnd");
    x.callImport("sceHttpEnd");
    x.callImport("sceSslEnd");
}
static SwapReg reg_EndHttp({"libhtml_view.EndHttp", MODULE, fn::EndHttp, swap_EndHttp});

/* Initialize the network stack and its Internet, resolver, and access-point services before HTTP. */
static void swap_InitNetwork(SwapCtx &x) {
    int32_t result = (int32_t)x.callLocal(fn::LoadNetworkModules);
    if (result < 0) {
        x.ret((uint32_t)result);
        return;
    }

    result = (int32_t)x.callImport("sceNetInit", kNetworkPoolSize, kNetworkThreadPriority, 0,
                                   kNetworkThreadPriority, 0);
    if (result < 0) {
        x.ret((uint32_t)result);
        return;
    }

    result = (int32_t)x.callImport("sceNetInetInit");
    if (result < 0) {
        x.callLocal(fn::EndNetwork);
        x.ret((uint32_t)result);
        return;
    }

    result = (int32_t)x.callImport("sceNetResolverInit");
    if (result < 0) {
        x.callLocal(fn::EndNetwork);
        x.ret((uint32_t)result);
        return;
    }

    result = (int32_t)x.callImport("sceNetApctlInit", kNetworkPoolSize, kApctlStackSize);
    if (result < 0) {
        x.callLocal(fn::EndNetwork);
        x.ret((uint32_t)result);
        return;
    }

    result = (int32_t)x.callLocal(fn::InitHttp);
    if (result < 0) {
        x.callLocal(fn::EndNetwork);
        x.ret((uint32_t)result);
        return;
    }
    x.ret((uint32_t)result);
}
static SwapReg reg_InitNetwork({"libhtml_view.InitNetwork", MODULE, fn::InitNetwork, swap_InitNetwork});

/* Shut down HTTP first, then the access-point, resolver, Internet, and core network services. */
static void swap_EndNetwork(SwapCtx &x) {
    x.callLocal(fn::EndHttp);
    x.callImport("sceNetApctlTerm");
    x.callImport("sceNetResolverTerm");
    x.callImport("sceNetInetTerm");
    x.callImport("sceNetTerm");
    x.callLocal(fn::UnloadNetworkModules);
}
static SwapReg reg_EndNetwork({"libhtml_view.EndNetwork", MODULE, fn::EndNetwork, swap_EndNetwork});
