/* BOOT's arithmetic helpers: 64-bit integer multiply / divide and the software floating point for `double` (the PSP's CPU has a
 * single-precision FPU only, so the compiler turns every double operation into a call here). See softfloat.cpp. */
#pragma once
#include "boot.h"

namespace boot {
namespace fn {
constexpr uint32_t Multiply64 = off(0x08816C3C);
constexpr uint32_t Divide64 = off(0x08816C64);
constexpr uint32_t Remainder64 = off(0x088171D8);
constexpr uint32_t PackFloat = off(0x08817784);
constexpr uint32_t UnpackFloat = off(0x088178B4);
constexpr uint32_t UnpackFloatStoreKind = off(0x08817920);
constexpr uint32_t MakeFloat = off(0x08817978);
constexpr uint32_t FloatToDouble = off(0x088179A8);
constexpr uint32_t PackDouble = off(0x088179F4);
constexpr uint32_t UnpackDouble = off(0x08817C5C);
constexpr uint32_t AddDoubleParts = off(0x08817D70);
constexpr uint32_t AddDouble = off(0x088180B8);
constexpr uint32_t SubtractDouble = off(0x08818120);
constexpr uint32_t MultiplyDouble = off(0x08818194);
constexpr uint32_t DivideDouble = off(0x0881850C);
constexpr uint32_t CompareDoubleParts = off(0x08818730);
constexpr uint32_t DoubleEqual = off(0x08818894);
constexpr uint32_t DoubleNotEqual = off(0x0881891C);
constexpr uint32_t DoubleGreater = off(0x088189A4);
constexpr uint32_t DoubleGreaterOrEqual = off(0x08818A2C);
constexpr uint32_t DoubleLess = off(0x08818AB4);
constexpr uint32_t DoubleLessOrEqual = off(0x08818B3C);
constexpr uint32_t IntToDouble = off(0x08818BC4);
constexpr uint32_t DoubleToInt = off(0x08818CA0);
constexpr uint32_t NegateDouble = off(0x08818D74);
constexpr uint32_t MakeDouble = off(0x08818DB8);
constexpr uint32_t DoubleToFloat = off(0x08818DEC);
}  // namespace fn

/* What kind of number an unpacked value is. */
enum NumberKind : uint32_t { kSignallingNaN = 0, kQuietNaN = 1, kZero = 2, kNormalNumber = 3, kInfinity = 4 };

/* A float taken apart (16 bytes): for a number, value = fraction * 2^(exponent - 30), the fraction's top bit (bit 30) set.
 * For a NaN the fraction is the raw 23-bit payload. */
struct FloatParts {
    uint32_t kind;       /* NumberKind */
    uint32_t negative;   /* sign: 1 = negative */
    int32_t exponent;
    uint32_t fraction;
};
/* A double taken apart (24 bytes): for a number, value = fraction * 2^(exponent - 60), the fraction's top bit (bit 60) set.
 * For a NaN the fraction is the raw 52-bit payload. */
struct DoubleParts {
    uint32_t kind;
    uint32_t negative;
    int32_t exponent;
    uint32_t unknown12;
    uint64_t fraction;
};
static_assert(sizeof(FloatParts) == 16 && sizeof(DoubleParts) == 24, "game layout");

/* This library's "quiet" bit of a float NaN is bit 20 (not bit 22 as in IEEE): it marks NaNs it makes with it and tests it. */
constexpr uint32_t kFloatQuietBit = 0x100000;
constexpr uint64_t kDoubleQuietBit = 0x8000000000000ULL;

}  // namespace boot
