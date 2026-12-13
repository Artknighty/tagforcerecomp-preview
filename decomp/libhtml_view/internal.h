/* Shared names and constants for the Help pages viewer module. */
#pragma once

#include "../common/ehsys.h"
#include "../common/swap.h"
#include <stdint.h>

#define MODULE "libhtml_view"
namespace nid = ehsys::nid;

namespace libhtml_view {

constexpr uint32_t kBase = 0x08efca00;
constexpr uint32_t off(uint32_t address) { return address - kBase; }

namespace fn {
constexpr uint32_t ModuleStart = off(0x08efca00);
constexpr uint32_t Main = off(0x08efca34);
constexpr uint32_t Exit = off(0x08efca84);
constexpr uint32_t LoadNetworkModules = off(0x08efca8c);
constexpr uint32_t UnloadNetworkModules = off(0x08efcb34);
constexpr uint32_t InitHttp = off(0x08efcb78);
constexpr uint32_t EndHttp = off(0x08efcc44);
constexpr uint32_t InitNetwork = off(0x08efcc78);
constexpr uint32_t EndNetwork = off(0x08efcd58);
constexpr uint32_t LanguageToDownloadIndex = off(0x08efcd9c);
constexpr uint32_t BuildUrl = off(0x08efce14);
constexpr uint32_t BuildSavePath = off(0x08efceb8);
constexpr uint32_t StartViewer = off(0x08efcf08);
constexpr uint32_t UpdateViewer = off(0x08efd034);
constexpr uint32_t Init = off(0x08efd0e4);
constexpr uint32_t Step = off(0x08efd104);
}  // namespace fn

/* Opaque callback data passed to RegisterScript by module_start. */
constexpr uint32_t kScriptData = 0x08f01260;
constexpr uint32_t kHelpViewerScene = 14;

/* sceUtilityLoadNetModule ids, loaded in dependency order and unloaded in reverse. */
enum NetworkModule : uint32_t {
    kNetModuleCommon = 1,
    kNetModuleInet = 3,
    kNetModuleUriParser = 4,
    kNetModuleHttpParser = 5,
    kNetModuleHttp = 6,
    kNetModuleSsl = 7,
};

constexpr uint32_t kNetworkPoolSize = 0x20000;
constexpr uint32_t kNetworkThreadPriority = 42;
constexpr uint32_t kApctlStackSize = 48;
constexpr uint32_t kHttpPoolSize = 0x28000;

}  // namespace libhtml_view
