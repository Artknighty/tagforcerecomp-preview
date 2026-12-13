/* BOOT's C library, numbers written as text: reading a number out of text (strtol and friends) and the big-number helpers the
 * library uses to print and read doubles exactly (newlib's "mprec" routines). See numtext.cpp. */
#pragma once
#include "clib.h"
#include "softfloat.h"

namespace boot {
namespace fn {
constexpr uint32_t ErrorCodeAddress = off(0x0880BF10);
constexpr uint32_t AllocateZeroed = off(0x0880A764);           /* calloc with a library state (not decompiled yet) */
constexpr uint32_t BigNumberQuotientDigit = off(0x0880A87C);
constexpr uint32_t BigNumberAlloc = off(0x0880E700);
constexpr uint32_t BigNumberFree = off(0x0880E7B8);
constexpr uint32_t BigNumberMultiplyAdd = off(0x0880E7E4);
constexpr uint32_t BigNumberFromDigits = off(0x0880E8F4);
constexpr uint32_t LeadingZeroBits = off(0x0880EA14);
constexpr uint32_t TrailingZeroBits = off(0x0880EA9C);
constexpr uint32_t BigNumberFromInt = off(0x0880EB54);
constexpr uint32_t BigNumberMultiply = off(0x0880EB88);
constexpr uint32_t BigNumberMultiplyByPowerOf5 = off(0x0880EDA0);
constexpr uint32_t BigNumberShiftLeft = off(0x0880EEB8);
constexpr uint32_t BigNumberCompare = off(0x0880EFF0);
constexpr uint32_t BigNumberSubtract = off(0x0880F058);
constexpr uint32_t DoubleUnitInLastPlace = off(0x0880F1D4);
constexpr uint32_t BigNumberToDouble = off(0x0880F244);
constexpr uint32_t DoubleToBigNumber = off(0x0880F368);
constexpr uint32_t BigNumberRatio = off(0x0880F4CC);
constexpr uint32_t PowerOf10 = off(0x0880F56C);
constexpr uint32_t TextToDoubleWithState = off(0x088116A4);    /* strtod's work (not decompiled yet) */
constexpr uint32_t TextToDouble = off(0x088126F8);
constexpr uint32_t TextToFloat = off(0x08812738);
constexpr uint32_t TextToLongWithState = off(0x08812784);
constexpr uint32_t TextToLong = off(0x08812948);
constexpr uint32_t TextToLongLongWithState = off(0x08812998);
constexpr uint32_t TextToUnsignedLongWithState = off(0x08812C68);
constexpr uint32_t TextToUnsignedLong = off(0x08812E14);
constexpr uint32_t TextToUnsignedLongLongWithState = off(0x08812E64);
}  // namespace fn

/* more character classes of kCharClasses */
constexpr uint8_t kClassLower = 0x02, kClassDigit = 0x04;
/* errno's value when a number does not fit */
constexpr uint32_t kErrorOutOfRange = 34;   /* ERANGE */

/* The C library state's fields for big numbers. */
constexpr uint32_t kStatePowersOf5 = 72;   /* the chain 5^4, 5^8, 5^16, ... kept between calls (a BigNumber, linked by `next`) */
constexpr uint32_t kStateFreeLists = 76;   /* 16 lists of spare BigNumbers, one per size class k (allocated on first use) */

/* A big whole number: `words` 32-bit digits, lowest first. Size class k holds up to 2^k digits. */
struct BigNumber {
    uint32_t next;       /* in a free list or the powers-of-5 chain */
    int32_t k;
    int32_t maxWords;
    int32_t negative;
    int32_t words;
    uint32_t digit[1];   /* digit[0 .. maxWords - 1] */
};
constexpr uint32_t kBigNumberDigits = 20;   /* offset of digit[0] */

/* data of the library */
constexpr uint32_t kSmallPowersOf5 = 0x08871838;   /* 5, 25, 125 */
constexpr uint32_t kPowersOf10 = 0x08871848;       /* the doubles 1e0 .. 1e23 */
constexpr uint32_t kDoubleOneValue = 0x08871960;   /* the double 1.0 */
constexpr uint32_t kDoubleTenValue = 0x08871968;   /* the double 10.0 */

}  // namespace boot
