/* BOOT: small one-line functions from all over the engine (see small.cpp, README.md) */
#pragma once
#include "boot.h"

namespace boot {
namespace fn {
constexpr uint32_t IsTerminal = off(0x088048F0);
constexpr uint32_t MathErrorHandler = off(0x08809BAC);
constexpr uint32_t ScanReadEnd = off(0x08810D14);
constexpr uint32_t Empty08818E64 = off(0x08818E64);
constexpr uint32_t Empty08818E6C = off(0x08818E6C);
constexpr uint32_t FloatAbs = off(0x08819C10);
constexpr uint32_t ScriptCommandNothing = off(0x088231B4);
constexpr uint32_t FileStubStart = off(0x0882AA90);
constexpr uint32_t ModelAnimationIndex = off(0x0882C758);
constexpr uint32_t ModelSetMask = off(0x0882CC94);
constexpr uint32_t ModelGetMask = off(0x0882CC9C);
constexpr uint32_t ScriptGetWord28 = off(0x0882F914);
constexpr uint32_t ScriptAttach = off(0x0882F91C);
constexpr uint32_t ScriptNothing = off(0x088309D0);
constexpr uint32_t SystemSaveSize = off(0x0883D70C);
constexpr uint32_t ScreenStepNothing = off(0x08840374);
constexpr uint32_t ScreenLeaveNothing = off(0x0884037C);
constexpr uint32_t RegionCode = off(0x08840384);
constexpr uint32_t TextAnswerZero = off(0x088416A8);
constexpr uint32_t MovieReaderStop = off(0x0884E748);
constexpr uint32_t MovieReaderState = off(0x0884E750);
constexpr uint32_t MovieSoundCount = off(0x0885023C);
constexpr uint32_t MoviePictureCount = off(0x088513C4);
constexpr uint32_t MoviePictureState = off(0x08851428);
constexpr uint32_t SoundHandleRelease = off(0x0885C10C);
}  // namespace fn
}  // namespace boot
