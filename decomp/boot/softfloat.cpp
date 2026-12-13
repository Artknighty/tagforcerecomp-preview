/* BOOT swaps: 64-bit integer multiply / divide and the software floating point (see softfloat.h, README.md).
 *
 * The PSP's CPU computes `float` in hardware but not `double`, so the compiler turned every double operation of the game into a
 * call to these routines (they are the GCC "fp-bit" kind: a number is taken apart into kind / sign / exponent / fraction, worked
 * on, then put together again with rounding). They are written here the same way, step by step, rather than with the PC's own
 * double arithmetic: the game's multiply and divide round twice when the answer is tinier than the smallest normal double, and
 * its "not a number" values keep their own conventions, so only the same steps give the same bits in every case. */
#include "softfloat.h"
#include <cstring>

#define MODULE "BOOT"
using namespace boot;

namespace {

/* the library's own data */
constexpr uint32_t kTheNaN = 0x088721B0;          /* DoubleParts answered for inf - inf, 0 * inf, 0 / 0, inf / inf */
constexpr uint32_t kMinIntAsDouble = 0x088E9AA0;  /* the double -2147483648, read instead of computed by IntToDouble */

constexpr uint64_t kDoubleOne = 1ULL << 60;   /* where an unpacked double fraction keeps its leading 1 (8 rounding bits below the 52) */
constexpr uint64_t kDoubleTwo = 1ULL << 61;
constexpr uint32_t kFloatOne = 1u << 30;      /* the same for floats (7 rounding bits) */
constexpr uint64_t kDoubleFractionMask = (1ULL << 52) - 1;

uint64_t joined(uint32_t low, uint32_t high) { return (uint64_t)high << 32 | low; }
void answer64(SwapCtx &x, uint64_t v) { x.c->r[2] = (uint32_t)v; x.c->r[3] = (uint32_t)(v >> 32); }
uint64_t doubleArg(SwapCtx &x, int i) { return joined(x.arg(i), x.arg(i + 1)); }

/* ---- taking numbers apart ----
 * Only the fields the game's code writes are written (a zero or infinity keeps whatever exponent and fraction were there).
 * The answer is what the game's code leaves in r2: the kind, but 1 for a denormal. */
uint32_t unpackDouble(uint64_t bits, DoubleParts &p) {
    const uint32_t biased = (uint32_t)(bits >> 52) & 0x7FF;
    uint64_t fraction = bits & kDoubleFractionMask;
    p.negative = (uint32_t)(bits >> 63);
    if (biased == 0) {
        if (fraction == 0) { p.kind = kZero; return kZero; }
        /* a denormal: shift it up to the normal position */
        int32_t exponent = -1022;
        fraction <<= 8;
        while (fraction < kDoubleOne) { fraction <<= 1; exponent--; }
        p.kind = kNormalNumber; p.exponent = exponent; p.fraction = fraction;
        return 1;
    }
    if (biased == 0x7FF) {
        if (fraction == 0) { p.kind = kInfinity; return kInfinity; }
        p.kind = (fraction & kDoubleQuietBit) ? kQuietNaN : kSignallingNaN;
        p.fraction = fraction;
        return p.kind;
    }
    p.kind = kNormalNumber;
    p.exponent = (int32_t)biased - 1023;
    p.fraction = fraction << 8 | kDoubleOne;
    return kNormalNumber;
}

uint32_t unpackFloat(uint32_t bits, FloatParts &p) {
    const uint32_t biased = (bits >> 23) & 0xFF;
    uint32_t fraction = bits & 0x7FFFFF;
    p.negative = bits >> 31;
    if (biased == 0) {
        if (fraction == 0) { p.kind = kZero; return kZero; }
        int32_t exponent = -126;
        fraction <<= 7;
        while (fraction < kFloatOne) { fraction <<= 1; exponent--; }
        p.kind = kNormalNumber; p.exponent = exponent; p.fraction = fraction;
        return 1;
    }
    if (biased == 0xFF) {
        if (fraction == 0) { p.kind = kInfinity; return kInfinity; }
        p.kind = (fraction & kFloatQuietBit) ? kQuietNaN : kSignallingNaN;
        p.fraction = fraction;
        return p.kind;
    }
    p.kind = kNormalNumber;
    p.exponent = (int32_t)biased - 127;
    p.fraction = fraction << 7 | kFloatOne;
    return kNormalNumber;
}

/* Rounds away the low `guardBits` bits to nearest, ties to even (the bits are only cleared later, by the shift). */
uint64_t roundGuard(uint64_t fraction, uint32_t guardBits) {
    const uint64_t mask = (1ULL << guardBits) - 1, half = 1ULL << (guardBits - 1);
    if ((fraction & mask) != half) return fraction + half - 1;
    if (fraction & (mask + 1)) return fraction + half;   /* a tie, and the kept part is odd: round up to even */
    return fraction;
}
/* Shifts right by `shift`, keeping a 1 in the lowest bit when anything shifted out was not zero. */
uint64_t shiftRightSticky(uint64_t fraction, uint32_t shift) {
    const uint64_t lost = fraction & ((1ULL << shift) - 1);
    return fraction >> shift | (lost != 0);
}

/* ---- putting numbers together ---- */
uint64_t packDouble(const DoubleParts &p) {
    uint64_t fraction = p.fraction;
    uint32_t biased = 0;
    if (p.kind == kSignallingNaN || p.kind == kQuietNaN) { biased = 0x7FF; fraction |= kDoubleQuietBit; }
    else if (p.kind == kInfinity) { biased = 0x7FF; fraction = 0; }
    else if (p.kind == kZero) fraction = 0;
    else if (fraction == 0) {}   /* a number that came out as nothing: zero */
    else if (p.exponent < -1022) {
        /* too small for a normal double: a denormal (or zero) */
        const uint32_t shift = (uint32_t)(-1022 - p.exponent);
        fraction = shift < 57 ? shiftRightSticky(fraction, shift) : 0;
        fraction = roundGuard(fraction, 8);
        if (fraction >= kDoubleOne) biased = 1;   /* rounding carried it up to the smallest normal */
        fraction >>= 8;
    } else if (p.exponent >= 1024) { biased = 0x7FF; fraction = 0; }   /* too large: infinity */
    else {
        biased = (uint32_t)(p.exponent + 1023);
        fraction = roundGuard(fraction, 8);
        if (fraction >= kDoubleTwo) { fraction >>= 1; biased++; }
        fraction >>= 8;
    }
    return (uint64_t)(p.negative & 1) << 63 | (uint64_t)(biased & 0x7FF) << 52 | (fraction & kDoubleFractionMask);
}

uint32_t packFloat(const FloatParts &p) {
    uint32_t fraction = p.fraction, biased = 0;
    if (p.kind == kSignallingNaN || p.kind == kQuietNaN) { biased = 0xFF; fraction |= kFloatQuietBit; }
    else if (p.kind == kInfinity) { biased = 0xFF; fraction = 0; }
    else if (p.kind == kZero) fraction = 0;
    else if (fraction == 0) {}
    else if (p.exponent < -126) {
        const uint32_t shift = (uint32_t)(-126 - p.exponent);
        fraction = shift < 26 ? (uint32_t)shiftRightSticky(fraction, shift) : 0;
        fraction = (uint32_t)roundGuard(fraction, 7);
        if (fraction >= kFloatOne) biased = 1;
        fraction >>= 7;
    } else if (p.exponent >= 128) { biased = 0xFF; fraction = 0; }
    else {
        biased = (uint32_t)(p.exponent + 127);
        fraction = (uint32_t)roundGuard(fraction, 7);
        if (fraction & 0x80000000u) { fraction >>= 1; biased++; }
        fraction >>= 7;
    }
    return (p.negative & 1) << 31 | (biased & 0xFF) << 23 | (fraction & 0x7FFFFF);
}

bool isNaN(const DoubleParts &p) { return p.kind == kSignallingNaN || p.kind == kQuietNaN; }

/* ---- arithmetic on the parts ---- */

/* a + b: answers one of a, b, `sum` (filled in) or the library's NaN. */
const DoubleParts *addParts(const DoubleParts *a, const DoubleParts *b, DoubleParts *sum, const DoubleParts *theNaN) {
    if (isNaN(*a)) return a;
    if (isNaN(*b)) return b;
    if (a->kind == kInfinity) return (b->kind == kInfinity && a->negative != b->negative) ? theNaN : a;
    if (b->kind == kInfinity) return b;
    if (b->kind == kZero) {
        if (a->kind != kZero) return a;
        *sum = *a;
        sum->negative = a->negative & b->negative;   /* -0 + -0 = -0, else +0 */
        return sum;
    }
    if (a->kind == kZero) return b;

    /* line the two fractions up on the larger exponent */
    int32_t exponent = a->exponent;
    uint64_t fa = a->fraction, fb = b->fraction;
    const int32_t gap = a->exponent - b->exponent;
    if ((gap > -gap ? gap : -gap) < 64) {
        for (int32_t i = 0; i < gap; i++) fb = fb >> 1 | (fb & 1);
        for (int32_t i = 0; i < -gap; i++) fa = fa >> 1 | (fa & 1);
        if (gap < 0) exponent = b->exponent;
    } else if (a->exponent > b->exponent) fb = 0;   /* too far apart: the smaller one is dropped */
    else { fa = 0; exponent = b->exponent; }

    uint64_t fraction;
    if (a->negative == b->negative) {
        fraction = fa + fb;
        sum->negative = a->negative;
        sum->exponent = exponent;
        sum->fraction = fraction;
    } else {
        const int64_t difference = (int64_t)(a->negative ? fb - fa : fa - fb);
        sum->negative = difference < 0;
        fraction = difference < 0 ? (uint64_t)-difference : (uint64_t)difference;
        sum->exponent = exponent;
        /* bring the leading 1 back up */
        while (fraction - 1 < kDoubleOne - 1) { fraction <<= 1; sum->exponent--; }
        sum->fraction = fraction;
    }
    sum->kind = kNormalNumber;
    if (fraction >= kDoubleTwo) { sum->fraction = fraction >> 1 | (fraction & 1); sum->exponent++; }
    return sum;
}

/* Three-way compare: below 0, 0 or above 0 as a is less than, equal to or greater than b; 1 when either is NaN. */
int32_t compareParts(const DoubleParts &a, const DoubleParts &b) {
    if (isNaN(a) || isNaN(b)) return 1;
    const int32_t aSign = a.negative ? -1 : 1;   /* "a is bigger" in a's direction */
    if (a.kind == kInfinity && b.kind == kInfinity) return (int32_t)(b.negative - a.negative);
    if (a.kind == kInfinity) return aSign;
    if (b.kind == kInfinity) return b.negative ? 1 : -1;
    if (a.kind == kZero && b.kind == kZero) return 0;
    if (a.kind == kZero) return b.negative ? 1 : -1;
    if (b.kind == kZero) return aSign;
    if (a.negative != b.negative) return aSign;
    if (a.exponent != b.exponent) return a.exponent > b.exponent ? aSign : -aSign;
    if (a.fraction != b.fraction) return a.fraction > b.fraction ? aSign : -aSign;
    return 0;
}

uint64_t multiplyDoubles(uint64_t x, uint64_t y, const DoubleParts &theNaN) {
    DoubleParts a{}, b{};
    unpackDouble(x, a);
    unpackDouble(y, b);
    const uint32_t negative = a.negative != b.negative;
    /* special cases: the answer is one of the inputs with the product's sign, or the library's NaN */
    if (isNaN(a)) { a.negative = negative; return packDouble(a); }
    if (isNaN(b)) { b.negative = negative; return packDouble(b); }
    if (a.kind == kInfinity) { if (b.kind == kZero) return packDouble(theNaN); a.negative = negative; return packDouble(a); }
    if (b.kind == kInfinity) { if (a.kind == kZero) return packDouble(theNaN); b.negative = negative; return packDouble(b); }
    if (a.kind == kZero) { a.negative = negative; return packDouble(a); }
    if (b.kind == kZero) { b.negative = negative; return packDouble(b); }

    /* the full 128-bit product of the fractions */
    const unsigned __int128 product = (unsigned __int128)a.fraction * b.fraction;
    uint64_t high = (uint64_t)(product >> 64), low = (uint64_t)product;
    DoubleParts p{};
    p.kind = kNormalNumber;
    p.negative = negative;
    p.exponent = a.exponent + b.exponent + 4;
    while (high >= kDoubleTwo) {
        p.exponent++;
        if (high & 1) low = low >> 1 | 1ULL << 63;
        high >>= 1;
    }
    while (high < kDoubleOne) {
        p.exponent--;
        high <<= 1;
        if (low & 1ULL << 63) high |= 1;
        low <<= 1;
    }
    /* a first rounding step on a tie in the rounding bits, using the low half (packDouble rounds again) */
    if ((high & 0xFF) == 0x80 && ((high & 0x100) || low != 0)) high += 0x80;
    p.fraction = high;
    return packDouble(p);
}

uint64_t divideDoubles(uint64_t x, uint64_t y, const DoubleParts &theNaN) {
    DoubleParts a{}, b{};
    unpackDouble(x, a);
    unpackDouble(y, b);
    if (isNaN(a)) return packDouble(a);
    if (isNaN(b)) return packDouble(b);
    a.negative ^= b.negative;
    if (a.kind == kInfinity || a.kind == kZero) return a.kind == b.kind ? packDouble(theNaN) : packDouble(a);
    if (b.kind == kInfinity) { a.fraction = 0; a.exponent = 0; return packDouble(a); }   /* a number / infinity: zero */
    if (b.kind == kZero) { a.kind = kInfinity; return packDouble(a); }

    /* long division, one bit of the quotient at a time */
    uint64_t numerator = a.fraction, quotient = 0;
    const uint64_t denominator = b.fraction;
    a.exponent -= b.exponent;
    if (numerator < denominator) { a.exponent--; numerator <<= 1; }
    for (uint64_t bit = kDoubleOne; bit != 0; bit >>= 1) {
        if (numerator >= denominator) { numerator -= denominator; quotient |= bit; }
        numerator <<= 1;
    }
    if ((quotient & 0xFF) == 0x80 && ((quotient & 0x100) || numerator != 0)) quotient += 0x80;
    a.fraction = quotient;
    return packDouble(a);
}

}  // namespace

/* ---- swaps ---- */

/* 08816C3C: a * b for 64-bit numbers (the low 64 bits of the product) */
static void swap_Multiply64(SwapCtx &x) { answer64(x, doubleArg(x, 0) * doubleArg(x, 2)); }
static SwapReg reg_Multiply64({"BOOT.Multiply64", MODULE, fn::Multiply64, swap_Multiply64, true, nullptr, Swap::InR2R3});

/* 64-bit division by zero stops the game: the library's code divides 1 by the divisor first, and the compiler's check on that
 * division raises a "break" at these addresses (the emulator then ends with an error, as the PSP would stop). */
constexpr uint32_t kDivideByZeroTrap = 0x08816DF8, kRemainderByZeroTrap = 0x08817380;

/* 08816C64: a / b for unsigned 64-bit numbers */
static void swap_Divide64(SwapCtx &x) {
    const uint64_t d = doubleArg(x, 2);
    if (d == 0) { psp_break(x.c, kDivideByZeroTrap); return; }
    answer64(x, doubleArg(x, 0) / d);
}
static SwapReg reg_Divide64({"BOOT.Divide64", MODULE, fn::Divide64, swap_Divide64, true, nullptr, Swap::InR2R3});

/* 088171D8: a % b for unsigned 64-bit numbers */
static void swap_Remainder64(SwapCtx &x) {
    const uint64_t d = doubleArg(x, 2);
    if (d == 0) { psp_break(x.c, kRemainderByZeroTrap); return; }
    answer64(x, doubleArg(x, 0) % d);
}
static SwapReg reg_Remainder64({"BOOT.Remainder64", MODULE, fn::Remainder64, swap_Remainder64, true, nullptr, Swap::InR2R3});

/* 08817784: puts a FloatParts (r4) together into a float (f0) */
static void swap_PackFloat(SwapCtx &x) { x.c->f[0].u = packFloat(x.at<FloatParts>(x.arg(0))); }
static SwapReg reg_PackFloat({"BOOT.PackFloat", MODULE, fn::PackFloat, swap_PackFloat, true, nullptr, Swap::InF0});

/* 088178B4: takes the float at r4 apart into the FloatParts at r5 */
static void swap_UnpackFloat(SwapCtx &x) { x.ret(unpackFloat(x.at<uint32_t>(x.arg(0)), x.at<FloatParts>(x.arg(1)))); }
static void regions_UnpackFloat(SwapCtx &x, Regions &out) { out.push_back({x.arg(1), sizeof(FloatParts)}); }
static SwapReg reg_UnpackFloat({"BOOT.UnpackFloat", MODULE, fn::UnpackFloat, swap_UnpackFloat, false, regions_UnpackFloat});

/* 08817920: the last step of UnpackFloat, which other code jumps to: stores the kind (r2) into the parts at r5 */
static void swap_UnpackFloatStoreKind(SwapCtx &x) { x.at<uint32_t>(x.arg(1)) = x.c->r[2]; }
static void regions_UnpackFloatStoreKind(SwapCtx &x, Regions &out) { out.push_back({x.arg(1), 4}); }
static SwapReg reg_UnpackFloatStoreKind({"BOOT.UnpackFloatStoreKind", MODULE, fn::UnpackFloatStoreKind, swap_UnpackFloatStoreKind, false, regions_UnpackFloatStoreKind});

/* 08817978: a float from its parts given as arguments (kind, sign, exponent, fraction) */
static void swap_MakeFloat(SwapCtx &x) {
    FloatParts p{x.arg(0), x.arg(1), (int32_t)x.arg(2), x.arg(3)};
    x.c->f[0].u = packFloat(p);
}
static SwapReg reg_MakeFloat({"BOOT.MakeFloat", MODULE, fn::MakeFloat, swap_MakeFloat, true, nullptr, Swap::InF0});

/* 088179A8: float (f12) to double */
static void swap_FloatToDouble(SwapCtx &x) {
    FloatParts f{};
    unpackFloat(x.c->f[12].u, f);
    DoubleParts d{};
    d.kind = f.kind; d.negative = f.negative; d.exponent = f.exponent;
    d.fraction = (uint64_t)f.fraction << 30;   /* the float's leading 1 (bit 30) moves to bit 60 */
    answer64(x, packDouble(d));
}
static SwapReg reg_FloatToDouble({"BOOT.FloatToDouble", MODULE, fn::FloatToDouble, swap_FloatToDouble, true, nullptr, Swap::InR2R3});

/* 088179F4: puts a DoubleParts (r4) together into a double (r2:r3) */
static void swap_PackDouble(SwapCtx &x) { answer64(x, packDouble(x.at<DoubleParts>(x.arg(0)))); }
static SwapReg reg_PackDouble({"BOOT.PackDouble", MODULE, fn::PackDouble, swap_PackDouble, true, nullptr, Swap::InR2R3});

/* 08817C5C: takes the double at r4 apart into the DoubleParts at r5 */
static void swap_UnpackDouble(SwapCtx &x) {
    const uint32_t in = x.arg(0);
    x.ret(unpackDouble(joined(x.at<uint32_t>(in), x.at<uint32_t>(in + 4)), x.at<DoubleParts>(x.arg(1))));
}
static void regions_UnpackDouble(SwapCtx &x, Regions &out) { out.push_back({x.arg(1), sizeof(DoubleParts)}); }
static SwapReg reg_UnpackDouble({"BOOT.UnpackDouble", MODULE, fn::UnpackDouble, swap_UnpackDouble, false, regions_UnpackDouble});

/* 08817D70: adds the DoubleParts at r4 and r5, using r6 for the sum if needed; answers where the result is */
static void swap_AddDoubleParts(SwapCtx &x) {
    const uint32_t a = x.arg(0), b = x.arg(1), sum = x.arg(2);
    const DoubleParts *result = addParts(&x.at<DoubleParts>(a), &x.at<DoubleParts>(b), &x.at<DoubleParts>(sum), &x.at<DoubleParts>(kTheNaN));
    x.ret(result == &x.at<DoubleParts>(a) ? a : result == &x.at<DoubleParts>(b) ? b : result == &x.at<DoubleParts>(sum) ? sum : kTheNaN);
}
static void regions_AddDoubleParts(SwapCtx &x, Regions &out) { out.push_back({x.arg(2), sizeof(DoubleParts)}); }
static SwapReg reg_AddDoubleParts({"BOOT.AddDoubleParts", MODULE, fn::AddDoubleParts, swap_AddDoubleParts, false, regions_AddDoubleParts});

static uint64_t addDoubles(SwapCtx &x, uint64_t first, uint64_t second, bool subtract) {
    DoubleParts a{}, b{}, sum{};
    unpackDouble(first, a);
    unpackDouble(second, b);
    if (subtract) b.negative ^= 1;
    return packDouble(*addParts(&a, &b, &sum, &x.at<DoubleParts>(kTheNaN)));
}

/* 088180B8: a + b for doubles */
static void swap_AddDouble(SwapCtx &x) { answer64(x, addDoubles(x, doubleArg(x, 0), doubleArg(x, 2), false)); }
static SwapReg reg_AddDouble({"BOOT.AddDouble", MODULE, fn::AddDouble, swap_AddDouble, true, nullptr, Swap::InR2R3});

/* 08818120: a - b for doubles */
static void swap_SubtractDouble(SwapCtx &x) { answer64(x, addDoubles(x, doubleArg(x, 0), doubleArg(x, 2), true)); }
static SwapReg reg_SubtractDouble({"BOOT.SubtractDouble", MODULE, fn::SubtractDouble, swap_SubtractDouble, true, nullptr, Swap::InR2R3});

/* 08818194: a * b for doubles */
static void swap_MultiplyDouble(SwapCtx &x) { answer64(x, multiplyDoubles(doubleArg(x, 0), doubleArg(x, 2), x.at<DoubleParts>(kTheNaN))); }
static SwapReg reg_MultiplyDouble({"BOOT.MultiplyDouble", MODULE, fn::MultiplyDouble, swap_MultiplyDouble, true, nullptr, Swap::InR2R3});

/* 0881850C: a / b for doubles */
static void swap_DivideDouble(SwapCtx &x) { answer64(x, divideDoubles(doubleArg(x, 0), doubleArg(x, 2), x.at<DoubleParts>(kTheNaN))); }
static SwapReg reg_DivideDouble({"BOOT.DivideDouble", MODULE, fn::DivideDouble, swap_DivideDouble, true, nullptr, Swap::InR2R3});

/* 08818730: compares the DoubleParts at r4 and r5 (see compareParts) */
static void swap_CompareDoubleParts(SwapCtx &x) { x.ret((uint32_t)compareParts(x.at<DoubleParts>(x.arg(0)), x.at<DoubleParts>(x.arg(1)))); }
static SwapReg reg_CompareDoubleParts({"BOOT.CompareDoubleParts", MODULE, fn::CompareDoubleParts, swap_CompareDoubleParts, true, nullptr});

/* The six double comparisons all answer the three-way compare; they differ only in what they answer for a NaN, chosen so that
 * the test the compiler puts after each call comes out false. */
static void compareDoubles(SwapCtx &x, int32_t ifNaN) {
    DoubleParts a{}, b{};
    unpackDouble(doubleArg(x, 0), a);
    unpackDouble(doubleArg(x, 2), b);
    x.ret((uint32_t)(isNaN(a) || isNaN(b) ? ifNaN : compareParts(a, b)));
}
/* 08818894: a == b (answer 0 when equal) */
static void swap_DoubleEqual(SwapCtx &x) { compareDoubles(x, 1); }
static SwapReg reg_DoubleEqual({"BOOT.DoubleEqual", MODULE, fn::DoubleEqual, swap_DoubleEqual, true, nullptr});
/* 0881891C: a != b (answer not 0 when different) */
static void swap_DoubleNotEqual(SwapCtx &x) { compareDoubles(x, 1); }
static SwapReg reg_DoubleNotEqual({"BOOT.DoubleNotEqual", MODULE, fn::DoubleNotEqual, swap_DoubleNotEqual, true, nullptr});
/* 088189A4: a > b (answer above 0) */
static void swap_DoubleGreater(SwapCtx &x) { compareDoubles(x, -1); }
static SwapReg reg_DoubleGreater({"BOOT.DoubleGreater", MODULE, fn::DoubleGreater, swap_DoubleGreater, true, nullptr});
/* 08818A2C: a >= b (answer 0 or above) */
static void swap_DoubleGreaterOrEqual(SwapCtx &x) { compareDoubles(x, -1); }
static SwapReg reg_DoubleGreaterOrEqual({"BOOT.DoubleGreaterOrEqual", MODULE, fn::DoubleGreaterOrEqual, swap_DoubleGreaterOrEqual, true, nullptr});
/* 08818AB4: a < b (answer below 0) */
static void swap_DoubleLess(SwapCtx &x) { compareDoubles(x, 1); }
static SwapReg reg_DoubleLess({"BOOT.DoubleLess", MODULE, fn::DoubleLess, swap_DoubleLess, true, nullptr});
/* 08818B3C: a <= b (answer 0 or below) */
static void swap_DoubleLessOrEqual(SwapCtx &x) { compareDoubles(x, 1); }
static SwapReg reg_DoubleLessOrEqual({"BOOT.DoubleLessOrEqual", MODULE, fn::DoubleLessOrEqual, swap_DoubleLessOrEqual, true, nullptr});

/* 08818BC4: a 32-bit int to double */
static void swap_IntToDouble(SwapCtx &x) {
    const int32_t value = (int32_t)x.arg(0);
    if (value == INT32_MIN) { answer64(x, joined(x.at<uint32_t>(kMinIntAsDouble), x.at<uint32_t>(kMinIntAsDouble + 4))); return; }
    DoubleParts p{};
    p.negative = value < 0;
    if (value == 0) { p.kind = kZero; answer64(x, packDouble(p)); return; }
    p.kind = kNormalNumber;
    p.exponent = 60;
    p.fraction = (uint64_t)(value < 0 ? -value : value);
    while (p.fraction < kDoubleOne) { p.fraction <<= 1; p.exponent--; }
    answer64(x, packDouble(p));
}
static SwapReg reg_IntToDouble({"BOOT.IntToDouble", MODULE, fn::IntToDouble, swap_IntToDouble, true, nullptr, Swap::InR2R3});

/* 08818CA0: double to a 32-bit int, cutting off the fraction; NaN gives 0, too large values the largest int of their sign */
static void swap_DoubleToInt(SwapCtx &x) {
    DoubleParts p{};
    unpackDouble(doubleArg(x, 0), p);
    const uint32_t largest = p.negative ? 0x80000000u : 0x7FFFFFFFu;
    uint32_t value = 0;
    if (p.kind == kInfinity) value = largest;
    else if (p.kind == kNormalNumber && p.exponent >= 0) {
        if (p.exponent >= 31) value = largest;
        else {
            value = (uint32_t)(p.fraction >> (60 - p.exponent));
            if (p.negative) value = 0u - value;
        }
    }
    x.ret(value);
}
static SwapReg reg_DoubleToInt({"BOOT.DoubleToInt", MODULE, fn::DoubleToInt, swap_DoubleToInt, true, nullptr});

/* 08818D74: -a for a double (a NaN comes back quiet, with its sign turned) */
static void swap_NegateDouble(SwapCtx &x) {
    DoubleParts p{};
    unpackDouble(doubleArg(x, 0), p);
    p.negative = p.negative == 0;
    answer64(x, packDouble(p));
}
static SwapReg reg_NegateDouble({"BOOT.NegateDouble", MODULE, fn::NegateDouble, swap_NegateDouble, true, nullptr, Swap::InR2R3});

/* 08818DB8: a double from its parts given as arguments (kind, sign, exponent in r4..r6, fraction in r8:r9) */
static void swap_MakeDouble(SwapCtx &x) {
    DoubleParts p{};
    p.kind = x.arg(0); p.negative = x.arg(1); p.exponent = (int32_t)x.arg(2);
    p.fraction = joined(x.c->r[8], x.c->r[9]);
    answer64(x, packDouble(p));
}
static SwapReg reg_MakeDouble({"BOOT.MakeDouble", MODULE, fn::MakeDouble, swap_MakeDouble, true, nullptr, Swap::InR2R3});

/* 08818DEC: double to float (f0) */
static void swap_DoubleToFloat(SwapCtx &x) {
    DoubleParts d{};
    unpackDouble(doubleArg(x, 0), d);
    FloatParts f{d.kind, d.negative, d.exponent, 0};
    f.fraction = (uint32_t)(d.fraction >> 30) | ((d.fraction & 0x3FFFFFFF) != 0);   /* bit 60 to bit 30, the rest kept as "not exact" */
    x.c->f[0].u = packFloat(f);
}
static SwapReg reg_DoubleToFloat({"BOOT.DoubleToFloat", MODULE, fn::DoubleToFloat, swap_DoubleToFloat, true, nullptr, Swap::InF0});
