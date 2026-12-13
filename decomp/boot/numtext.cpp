/* BOOT swaps: numbers written as text (see numtext.h, README.md).
 *
 * Reading a number: TextToLong and friends (strtol, strtoul, strtoll, strtoull) skip spaces, take a sign, an optional 0x, then
 * digits while they fit; a number too big gives the largest value and errno = ERANGE.
 *
 * Big numbers: to print a double with all its digits, or read one exactly, the C library works with whole numbers of any size
 * (BigNumber, numtext.h), kept in free lists by size and built from 16-bit halves (the CPU multiplies 32 x 32 bits only into a
 * separate register pair, so the library code multiplies halves). They are written here the same way, in the same order of reads
 * and writes, so memory ends up the same; where the game's code does something surprising it is noted. */
#include "numtext.h"
#include <cstring>

#define MODULE "BOOT"
using namespace boot;

namespace {

uint32_t &word(SwapCtx &x, uint32_t address) { return x.at<uint32_t>(address); }
int32_t signedByte(SwapCtx &x, uint32_t address) { return (int8_t)*x.mem(address); }
/* the class bits of a character; the table is indexed with the signed character, as the game does */
uint8_t classOf(SwapCtx &x, int32_t ch) { return *x.mem(kCharClasses + (uint32_t)ch); }
uint32_t digitAddress(uint32_t number, int32_t i) { return number + kBigNumberDigits + 4 * (uint32_t)i; }
int32_t wordsOf(SwapCtx &x, uint32_t number) { return (int32_t)word(x, number + 16); }

/* ---- big numbers ---- */

uint32_t allocBig(SwapCtx &x, uint32_t state, int32_t k) {
    uint32_t lists = word(x, state + kStateFreeLists);
    if (lists == 0) {
        lists = x.callLocal(fn::AllocateZeroed, state, 4, 16);
        word(x, state + kStateFreeLists) = lists;
        if (lists == 0) return 0;
    }
    const uint32_t slot = lists + 4 * (uint32_t)k;
    uint32_t number = word(x, slot);
    if (number != 0) {
        word(x, slot) = word(x, number);   /* take it off the list */
    } else {
        const uint32_t size = 1u << (k & 31);
        number = x.callLocal(fn::AllocateZeroed, state, 1, size * 4 + kBigNumberDigits);
        if (number == 0) return 0;
        word(x, number + 4) = (uint32_t)k;
        word(x, number + 8) = size;
    }
    word(x, number + 16) = 0;   /* words */
    word(x, number + 12) = 0;   /* negative */
    return number;
}

/* answers the list slot used (the game's code leaves it in r2), or 0 for no number */
uint32_t freeBig(SwapCtx &x, uint32_t state, uint32_t number) {
    if (number == 0) return 0;
    const uint32_t slot = word(x, state + kStateFreeLists) + 4 * word(x, number + 4);
    word(x, number) = word(x, slot);
    word(x, slot) = number;
    return slot;
}

/* number * multiplier + add; grows the number into a bigger one (freeing the old) when a digit is added and it is full */
uint32_t multiplyAdd(SwapCtx &x, uint32_t state, uint32_t number, uint32_t multiplier, uint32_t add) {
    const int32_t words = wordsOf(x, number);
    uint32_t carry = add;
    int32_t i = 0;
    do {   /* the game's loop runs once even for a number of no words */
        const uint32_t d = word(x, digitAddress(number, i));
        const uint32_t low = (d & 0xFFFF) * multiplier + carry;
        const uint32_t high = (d >> 16) * multiplier + (low >> 16);
        carry = high >> 16;
        word(x, digitAddress(number, i)) = (high << 16) + (low & 0xFFFF);
    } while (++i < words);
    if (carry != 0) {
        if (!(words < (int32_t)word(x, number + 8))) {
            const uint32_t bigger = allocBig(x, state, (int32_t)word(x, number + 4) + 1);
            std::memcpy(x.mem(bigger + 12), x.mem(number + 12), 4 * wordsOf(x, number) + 8);   /* negative, words, digits */
            freeBig(x, state, number);
            number = bigger;
        }
        word(x, digitAddress(number, words)) = carry;
        word(x, number + 16) = (uint32_t)(words + 1);
    }
    return number;
}

uint32_t leadingZeroBits(uint32_t v) {
    uint32_t k = 0;
    if ((v & 0xFFFF0000) == 0) { k = 16; v <<= 16; }
    if ((v & 0xFF000000) == 0) { k += 8; v <<= 8; }
    if ((v & 0xF0000000) == 0) { k += 4; v <<= 4; }
    if ((v & 0xC0000000) == 0) { k += 2; v <<= 2; }
    if ((int32_t)v < 0) return k;
    if ((v & 0x40000000) == 0) return 32;
    return k + 1;
}

/* shifts the word at `at` right past its low zero bits and answers how many there were (32 for a zero word, left unwritten) */
uint32_t trailingZeroBits(SwapCtx &x, uint32_t at) {
    uint32_t v = word(x, at);
    if (v & 7) {
        if (v & 1) return 0;
        if (v & 2) { word(x, at) = v >> 1; return 1; }
        word(x, at) = v >> 2;
        return 2;
    }
    uint32_t k = 0;
    if ((v & 0xFFFF) == 0) { k = 16; v >>= 16; }
    if ((v & 0xFF) == 0) { k += 8; v >>= 8; }
    if ((v & 0xF) == 0) { k += 4; v >>= 4; }
    if ((v & 0x3) == 0) { k += 2; v >>= 2; }
    if ((v & 1) == 0) {
        k++;
        v >>= 1;
        if (v == 0) return 32;
    }
    word(x, at) = v;
    return k;
}

uint32_t bigFromInt(SwapCtx &x, uint32_t state, uint32_t value) {
    const uint32_t number = allocBig(x, state, 1);
    word(x, number + kBigNumberDigits) = value;
    word(x, number + 16) = 1;
    return number;
}

/* the digits nd0 before and nd after a '.' (skipped) of the text, with y9 the value of its first nine */
uint32_t bigFromDigits(SwapCtx &x, uint32_t state, uint32_t text, int32_t beforePoint, int32_t count, uint32_t firstNine) {
    const int32_t need = (count + 8) / 9;
    int32_t k = 0;
    for (uint32_t size = 1; (int32_t)size < need; size <<= 1) k++;
    uint32_t number = allocBig(x, state, k);
    word(x, number + kBigNumberDigits) = firstNine;
    word(x, number + 16) = 1;
    int32_t i = 9;
    if (beforePoint < 10) {
        text += 10;
    } else {
        text += 9;
        do number = multiplyAdd(x, state, number, 10, (uint32_t)(signedByte(x, text++) - '0'));
        while (++i < beforePoint);
        text++;   /* the point */
    }
    for (; i < count; i++) number = multiplyAdd(x, state, number, 10, (uint32_t)(signedByte(x, text++) - '0'));
    return number;
}

uint32_t multiplyBig(SwapCtx &x, uint32_t state, uint32_t a, uint32_t b) {
    if (wordsOf(x, a) < wordsOf(x, b)) std::swap(a, b);   /* a is the longer */
    const int32_t wa = wordsOf(x, a), wb = wordsOf(x, b);
    int32_t wc = wa + wb;
    int32_t k = (int32_t)word(x, a + 4);
    if ((int32_t)word(x, a + 8) < wc) k++;
    const uint32_t product = allocBig(x, state, k);
    const uint32_t xc0 = product + kBigNumberDigits;
    for (uint32_t p = xc0; p < xc0 + 4 * (uint32_t)wc; p += 4) word(x, p) = 0;
    const uint32_t xa = a + kBigNumberDigits, xae = xa + 4 * (uint32_t)wa;
    const uint32_t xbe = b + kBigNumberDigits + 4 * (uint32_t)wb;
    uint32_t row = xc0;
    for (uint32_t xb = b + kBigNumberDigits; xb < xbe; xb += 4, row += 4) {
        uint32_t y = word(x, xb) & 0xFFFF;   /* the low half of b's digit times all of a, added in */
        if (y != 0) {
            uint32_t pa = xa, pc = row, carry = 0;
            do {
                const uint32_t da = word(x, pa), dc = word(x, pc);
                pa += 4;
                const uint32_t low = (da & 0xFFFF) * y + (dc & 0xFFFF) + carry;
                carry = low >> 16;
                const uint32_t high = (da >> 16) * y + (dc >> 16) + carry;
                carry = high >> 16;
                word(x, pc) = (high << 16) | (low & 0xFFFF);
                pc += 4;
            } while (pa < xae);
            word(x, pc) = carry;
        }
        y = word(x, xb) >> 16;   /* the high half, one half-digit further up */
        if (y != 0) {
            uint32_t pa = xa, pc = row, carry = 0;
            uint32_t lowHalf = word(x, pc);
            do {
                const uint32_t da = word(x, pa);
                pa += 4;
                const uint32_t high = (da & 0xFFFF) * y + (word(x, pc) >> 16) + carry;
                word(x, pc) = (high << 16) | (lowHalf & 0xFFFF);
                carry = high >> 16;
                pc += 4;
                lowHalf = (da >> 16) * y + (word(x, pc) & 0xFFFF) + carry;
                carry = lowHalf >> 16;
            } while (pa < xae);
            word(x, pc) = lowHalf;
        }
    }
    for (uint32_t p = xc0 + 4 * (uint32_t)wc; wc > 0 && word(x, p -= 4) == 0; wc--) {}
    word(x, product + 16) = (uint32_t)wc;
    return product;
}

/* number * 5^k; the powers 5^4, 5^8, ... are made once and kept in the library state */
uint32_t multiplyByPowerOf5(SwapCtx &x, uint32_t state, uint32_t number, int32_t k) {
    if (k & 3) number = multiplyAdd(x, state, number, word(x, kSmallPowersOf5 + 4 * ((k & 3) - 1)), 0);
    k >>= 2;
    if (k == 0) return number;
    uint32_t power = word(x, state + kStatePowersOf5);
    if (power == 0) {
        power = bigFromInt(x, state, 625);
        word(x, state + kStatePowersOf5) = power;
        word(x, power) = 0;
    }
    for (;;) {
        const bool use = k & 1;
        k >>= 1;
        if (use) {
            const uint32_t product = multiplyBig(x, state, number, power);
            freeBig(x, state, number);
            number = product;
        }
        if (k == 0) return number;
        uint32_t next = word(x, power);
        if (next == 0) {
            next = multiplyBig(x, state, power, power);
            word(x, power) = next;
            word(x, next) = 0;
        }
        power = next;
    }
}

uint32_t shiftLeftBig(SwapCtx &x, uint32_t state, uint32_t number, int32_t bits) {
    const int32_t wholeWords = bits >> 5;
    int32_t k = (int32_t)word(x, number + 4);
    int32_t n1 = wholeWords + wordsOf(x, number) + 1;
    for (int32_t size = (int32_t)word(x, number + 8); size < n1; size <<= 1) k++;
    const uint32_t shifted = allocBig(x, state, k);
    uint32_t to = shifted + kBigNumberDigits;
    for (int32_t i = 0; i < wholeWords; i++, to += 4) word(x, to) = 0;
    uint32_t from = number + kBigNumberDigits;
    const uint32_t end = from + 4 * (uint32_t)wordsOf(x, number);
    bits &= 31;
    if (bits != 0) {
        uint32_t carry = 0;
        do {   /* runs once even for a number of no words */
            word(x, to) = word(x, from) << bits | carry;
            to += 4;
            carry = word(x, from) >> ((32 - bits) & 31);
            from += 4;
        } while (from < end);
        word(x, to) = carry;
        if (carry != 0) n1++;
    } else {
        do { word(x, to) = word(x, from); from += 4; to += 4; } while (from < end);
    }
    word(x, shifted + 16) = (uint32_t)(n1 - 1);
    freeBig(x, state, number);
    return shifted;
}

/* -1, 0 or 1 by value; first by how many words, which the game compares as plain numbers (any difference is answered) */
int32_t compareBig(SwapCtx &x, uint32_t a, uint32_t b) {
    const int32_t j = wordsOf(x, b);
    const int32_t difference = wordsOf(x, a) - j;
    if (difference != 0) return difference;
    const uint32_t first = a + kBigNumberDigits;
    uint32_t pa = first + 4 * (uint32_t)j - 4, pb = b + kBigNumberDigits + 4 * (uint32_t)j;
    for (;;) {
        pb -= 4;
        const uint32_t da = word(x, pa), db = word(x, pb);
        if (da != db) return da < db ? -1 : 1;
        if (!(first < pa)) return 0;
        pa -= 4;
    }
}

/* |a - b|, marked negative when b is the larger */
uint32_t subtractBig(SwapCtx &x, uint32_t state, uint32_t a, uint32_t b) {
    const int32_t order = compareBig(x, a, b);
    if (order == 0) {
        const uint32_t zero = allocBig(x, state, 0);
        word(x, zero + 16) = 1;
        word(x, zero + kBigNumberDigits) = 0;
        return zero;
    }
    uint32_t negative = 0;
    if (order < 0) { std::swap(a, b); negative = 1; }
    const uint32_t result = allocBig(x, state, (int32_t)word(x, a + 4));
    word(x, result + 12) = negative;
    int32_t wa = wordsOf(x, a);
    uint32_t pa = a + kBigNumberDigits, pb = b + kBigNumberDigits, pc = result + kBigNumberDigits;
    const uint32_t ae = pa + 4 * (uint32_t)wa, be = pb + 4 * (uint32_t)wordsOf(x, b);
    int32_t borrow = 0;
    do {
        const uint32_t da = word(x, pa), db = word(x, pb);
        pb += 4;
        const int32_t low = (int32_t)((da & 0xFFFF) - (db & 0xFFFF)) + borrow;
        borrow = low >> 16;
        const int32_t high = (int32_t)((da >> 16) - (db >> 16)) + borrow;
        borrow = high >> 16;
        word(x, pc) = (uint32_t)high << 16 | ((uint32_t)low & 0xFFFF);
        pa += 4;
        pc += 4;
    } while (pb < be);
    while (pa < ae) {
        const uint32_t da = word(x, pa);
        pa += 4;
        const int32_t low = (int32_t)(da & 0xFFFF) + borrow;
        borrow = low >> 16;
        const int32_t high = (int32_t)(da >> 16) + borrow;
        borrow = high >> 16;
        word(x, pc) = (uint32_t)high << 16 | ((uint32_t)low & 0xFFFF);
        pc += 4;
    }
    for (pc -= 4; word(x, pc) == 0; pc -= 4) wa--;
    word(x, result + 16) = (uint32_t)wa;
    return result;
}

/* the value of one unit in the last place of the double with high word `high` (the low word does not matter) */
uint64_t unitInLastPlace(uint32_t high) {
    const int32_t exponent = (int32_t)((high & 0x7FF00000) - 0x03400000);   /* minus 52 binary places */
    if (exponent > 0) return (uint64_t)(uint32_t)exponent << 32;
    const int32_t below = (int32_t)(0u - (uint32_t)exponent) >> 20;   /* a denormal answer */
    if (below < 20) return (uint64_t)(uint32_t)(0x80000 >> below) << 32;
    const int32_t shift = below - 20;
    return shift < 31 ? 1u << (31 - shift) : 1u;
}

/* the top 53 bits of a big number as a double in [1, 2), and (at `exponentOut`) how many bits the number has */
uint64_t bigToDouble(SwapCtx &x, uint32_t number, uint32_t exponentOut) {
    const uint32_t first = number + kBigNumberDigits;
    uint32_t p = first + 4 * (uint32_t)wordsOf(x, number) - 4;
    const uint32_t y = word(x, p);
    const uint32_t k = leadingZeroBits(y);
    word(x, exponentOut) = 32 - k;
    uint32_t high, low;
    if ((int32_t)k < 11) {
        const uint32_t w = first < p ? word(x, p - 4) : 0;
        high = 0x3FF00000 | y >> (11 - k);
        low = y << ((k + 21) & 31) | w >> ((11 - k) & 31);
    } else {
        uint32_t z = 0;
        if (first < p) { p -= 4; z = word(x, p); }
        const uint32_t shift = k - 11;
        if (shift == 0) {
            high = 0x3FF00000 | y;
            low = z;
        } else {
            high = 0x3FF00000 | y << shift | z >> ((0 - shift) & 31);
            const uint32_t w = first < p ? word(x, p - 4) : 0;
            low = z << shift | w >> ((0 - shift) & 31);
        }
    }
    return (uint64_t)high << 32 | low;
}

/* the double (low, high) as a whole big number times 2^exponent; `bitsOut` gets how many significant bits it has */
uint32_t doubleToBig(SwapCtx &x, uint32_t state, uint32_t low, uint32_t high, uint32_t exponentOut, uint32_t bitsOut) {
    const uint32_t number = allocBig(x, state, 1);
    const uint32_t digits = number + kBigNumberDigits;
    GuestStack scratch(x, 8);   /* the game keeps y and z on its stack for TrailingZeroBits */
    const uint32_t yAt = scratch.addr(), zAt = scratch.addr() + 4;
    word(x, zAt) = high & 0x000FFFFF;
    const uint32_t biased = (high & 0x7FFFFFFF) >> 20;
    if (biased != 0) word(x, zAt) |= 0x00100000;
    int32_t count, k;
    if (low != 0) {
        word(x, yAt) = low;
        k = (int32_t)trailingZeroBits(x, yAt);
        if (k != 0) {
            word(x, digits) = word(x, yAt) | word(x, zAt) << ((0 - k) & 31);
            word(x, zAt) = word(x, zAt) >> (k & 31);
        } else {
            word(x, digits) = word(x, yAt);
        }
        const uint32_t z = word(x, zAt);
        word(x, digits + 4) = z;
        count = z != 0 ? 2 : 1;
        word(x, number + 16) = (uint32_t)count;
    } else {
        k = (int32_t)trailingZeroBits(x, zAt);
        word(x, number + 16) = 1;
        count = 1;
        k += 32;
        word(x, digits) = word(x, zAt);
    }
    if (biased != 0) {
        word(x, exponentOut) = biased + (uint32_t)k - 1075;
        word(x, bitsOut) = 53 - (uint32_t)k;
    } else {
        word(x, exponentOut) = (uint32_t)k - 1074;
        word(x, bitsOut) = 32 * (uint32_t)count - leadingZeroBits(word(x, digits + 4 * (uint32_t)count - 4));
    }
    return number;
}

uint64_t callDouble(SwapCtx &x, uint32_t function, uint64_t a, uint64_t b) {
    x.callLocal(function, (uint32_t)a, (uint32_t)(a >> 32), (uint32_t)b, (uint32_t)(b >> 32));
    return (uint64_t)x.c->r[3] << 32 | x.c->r[2];
}

/* a / b as a double, from their top bits (through the game's own double divide) */
uint64_t bigRatio(SwapCtx &x, uint32_t a, uint32_t b) {
    GuestStack scratch(x, 8);
    uint64_t da = bigToDouble(x, a, scratch.addr());
    uint64_t db = bigToDouble(x, b, scratch.addr() + 4);
    const int32_t k = (int32_t)(word(x, scratch.addr()) - word(x, scratch.addr() + 4)) + 32 * (wordsOf(x, a) - wordsOf(x, b));
    /* the difference in size goes into the exponent (the high word) of one of them */
    if (k > 0) da += (uint64_t)((uint32_t)k << 20) << 32;
    else db -= (uint64_t)((uint32_t)k << 20) << 32;
    return callDouble(x, fn::DivideDouble, da, db);
}

/* 10^n as a double: from the table up to 1e23, else 1.0 times 10.0, n times */
uint64_t powerOf10(SwapCtx &x, int32_t n) {
    if (n < 24) return x.at<uint64_t>(kPowersOf10 + 8 * (uint32_t)n);
    uint64_t v = x.at<uint64_t>(kDoubleOneValue);
    const uint64_t ten = x.at<uint64_t>(kDoubleTenValue);
    for (; n > 0; n--) v = callDouble(x, fn::MultiplyDouble, v, ten);
    return v;
}

/* drops the high zero words of b after a subtraction: n is the index of its top word */
int32_t trimmedTop(SwapCtx &x, uint32_t first, uint32_t top, int32_t n) {
    for (uint32_t p = top - 4; first < p && word(x, p) == 0; p -= 4) n--;
    return n;
}

/* the next digit of b / S (0..9) for printing: b becomes the remainder */
uint32_t quotientDigit(SwapCtx &x, uint32_t b, uint32_t divisor) {
    int32_t n = wordsOf(x, divisor);
    if (wordsOf(x, b) < n) return 0;
    n--;
    const uint32_t sx = divisor + kBigNumberDigits, sxe = sx + 4 * (uint32_t)n;
    const uint32_t bx = b + kBigNumberDigits, bxe = bx + 4 * (uint32_t)n;
    const uint32_t top = word(x, bxe);
    const uint32_t under = word(x, sxe) + 1;
    if (under == 0) { psp_break(x.c, 0x0880A8EC); return 0; }   /* the compiler's divide-by-zero check */
    uint32_t q = top / under;
    if (q != 0) {
        uint32_t carry = 0, ps = sx, pb = bx;
        int32_t borrow = 0;
        do {
            const uint32_t ds = word(x, ps), db = word(x, pb);
            ps += 4;
            const uint32_t ys = (ds & 0xFFFF) * q + carry;
            const uint32_t zs = (ds >> 16) * q + (ys >> 16);
            const int32_t low = (int32_t)((db & 0xFFFF) - (ys & 0xFFFF)) + borrow;
            borrow = low >> 16;
            const int32_t high = (int32_t)((db >> 16) - (zs & 0xFFFF)) + borrow;
            carry = zs >> 16;
            borrow = high >> 16;
            word(x, pb) = (uint32_t)high << 16 | ((uint32_t)low & 0xFFFF);
            pb += 4;
        } while (!(sxe < ps));
        /* The game tests the top word as it was before the subtraction, not after (so this trim only runs when it was zero). */
        if (top == 0) {
            n = trimmedTop(x, bx, bxe, n);
            word(x, b + 16) = (uint32_t)n;
        }
    }
    if (compareBig(x, b, divisor) < 0) return q;
    q++;
    uint32_t carry = 0, ps = sx, pb = bx;
    int32_t borrow = 0;
    do {
        const uint32_t ds = word(x, ps), db = word(x, pb);
        ps += 4;
        const uint32_t ys = (ds & 0xFFFF) + carry;
        const uint32_t zs = (ds >> 16) + (ys >> 16);
        const int32_t low = (int32_t)((db & 0xFFFF) - (ys & 0xFFFF)) + borrow;
        borrow = low >> 16;
        const int32_t high = (int32_t)((db >> 16) - (zs & 0xFFFF)) + borrow;
        carry = zs >> 16;
        borrow = high >> 16;
        word(x, pb) = (uint32_t)high << 16 | ((uint32_t)low & 0xFFFF);
        pb += 4;
    } while (!(sxe < ps));
    const uint32_t newTop = bx + 4 * (uint32_t)n;
    if (word(x, newTop) == 0) {
        n = trimmedTop(x, bx, newTop, n);
        word(x, b + 16) = (uint32_t)n;
    }
    return q;
}

/* ---- reading numbers out of text ---- */

/* the start of the number: spaces skipped, the sign, a 0x when the base allows it, and the base chosen when it is 0.
 * `text` ends up just after the first character of the digits, which is answered. */
int32_t readNumberStart(SwapCtx &x, uint32_t &text, bool &negative, uint32_t &base) {
    int32_t ch;
    do ch = signedByte(x, text++);
    while (classOf(x, ch) & kClassSpace);
    negative = false;
    if (ch == '-') { negative = true; ch = signedByte(x, text++); }
    else if (ch == '+') ch = signedByte(x, text++);
    if ((base == 0 || base == 16) && ch == '0') {
        const int32_t next = signedByte(x, text);
        if (next == 'x' || next == 'X') { ch = signedByte(x, text + 1); text += 2; base = 16; }
    }
    if (base == 0) base = ch == '0' ? 8 : 10;
    return ch;
}

/* turns a digit character into its value in any base up to 36 (letters are 10 and up); false when it is no digit or letter */
bool digitValue(SwapCtx &x, int32_t &ch) {
    const uint8_t cls = classOf(x, ch);
    if (cls & kClassDigit) { ch -= '0'; return true; }
    if (!(cls & (kClassUpper | kClassLower))) return false;
    ch -= (cls & kClassUpper) ? 'A' - 10 : 'a' - 10;
    return true;
}

/* strtol / strtoul with a library state (for errno) */
uint32_t textToNumber32(SwapCtx &x, uint32_t state, uint32_t text, uint32_t endOut, uint32_t base, bool isSigned) {
    uint32_t s = text;
    bool negative;
    int32_t ch = readNumberStart(x, s, negative, base);
    const uint32_t limit = !isSigned ? 0xFFFFFFFFu : negative ? 0x80000000u : 0x7FFFFFFFu;
    const uint32_t cutoff = limit / base;
    const int32_t lastDigit = (int32_t)(limit % base);   /* compared as signed numbers, as the game does */
    uint32_t value = 0;
    int32_t any = 0;   /* 1 digits read, -1 too big */
    for (;; ch = signedByte(x, s++)) {
        if (!digitValue(x, ch) || !(ch < (int32_t)base)) break;
        if (any < 0 || value > cutoff || (value == cutoff && ch > lastDigit)) any = -1;
        else { any = 1; value = value * base + (uint32_t)ch; }
    }
    if (any < 0) {
        value = limit;
        word(x, state) = kErrorOutOfRange;
    } else if (negative) {
        value = 0 - value;
    }
    if (endOut != 0) word(x, endOut) = any != 0 ? s - 1 : text;
    return value;
}

/* strtoll / strtoull with a library state */
uint64_t textToNumber64(SwapCtx &x, uint32_t state, uint32_t text, uint32_t endOut, uint32_t base, bool isSigned) {
    uint32_t s = text;
    bool negative;
    int32_t ch = readNumberStart(x, s, negative, base);
    const uint64_t limit = !isSigned ? ~0ULL : negative ? 1ULL << 63 : ~0ULL >> 1;
    const uint64_t wideBase = (uint64_t)(int64_t)(int32_t)base;
    const uint64_t cutoff = limit / wideBase;
    const int32_t lastDigit = (int32_t)(uint32_t)(limit % wideBase);
    uint64_t value = 0;
    int32_t any = 0;
    for (;; ch = signedByte(x, s++)) {
        if (!digitValue(x, ch) || !(ch < (int32_t)base)) break;
        if (any < 0 || value > cutoff || (value == cutoff && ch > lastDigit)) any = -1;
        else { any = 1; value = value * wideBase + (uint64_t)(int64_t)ch; }
    }
    if (any < 0) {
        value = limit;
        word(x, state) = kErrorOutOfRange;
    } else if (negative) {
        value = 0 - value;
    }
    if (endOut != 0) word(x, endOut) = any != 0 ? s - 1 : text;
    return value;
}

uint32_t currentState(SwapCtx &x) { return x.callLocal(fn::CurrentLibraryState); }
void answer64(SwapCtx &x, uint64_t v) { x.c->r[2] = (uint32_t)v; x.c->r[3] = (uint32_t)(v >> 32); }

}  // namespace

/* 0880BF10: where errno is (the first word of the library state) */
static void swap_ErrorCodeAddress(SwapCtx &x) { x.ret(currentState(x)); }
static SwapReg reg_ErrorCodeAddress({"BOOT.ErrorCodeAddress", MODULE, fn::ErrorCodeAddress, swap_ErrorCodeAddress, true});

/* 0880E700 (state, k): a big number of size class k, from the free list or newly allocated (0 when there is no memory) */
static void swap_BigNumberAlloc(SwapCtx &x) { x.ret(allocBig(x, x.arg(0), (int32_t)x.arg(1))); }
static SwapReg reg_BigNumberAlloc({"BOOT.BigNumberAlloc", MODULE, fn::BigNumberAlloc, swap_BigNumberAlloc});

/* 0880E7B8 (state, number): puts it back on its free list */
static void swap_BigNumberFree(SwapCtx &x) {
    if (const uint32_t slot = freeBig(x, x.arg(0), x.arg(1))) x.ret(slot);   /* r2 as the game's code leaves it (untouched for no number) */
}
static void regions_BigNumberFree(SwapCtx &x, Regions &out) {
    const uint32_t number = x.arg(1);
    if (number == 0) return;
    out.push_back({number, 4});
    out.push_back({word(x, x.arg(0) + kStateFreeLists) + 4 * word(x, number + 4), 4});
}
static SwapReg reg_BigNumberFree({"BOOT.BigNumberFree", MODULE, fn::BigNumberFree, swap_BigNumberFree, false, regions_BigNumberFree});

/* 0880E7E4 (state, number, m, a): number * m + a */
static void swap_BigNumberMultiplyAdd(SwapCtx &x) { x.ret(multiplyAdd(x, x.arg(0), x.arg(1), x.arg(2), x.arg(3))); }
static SwapReg reg_BigNumberMultiplyAdd({"BOOT.BigNumberMultiplyAdd", MODULE, fn::BigNumberMultiplyAdd, swap_BigNumberMultiplyAdd});

/* 0880E8F4 (state, text, nd0, nd, y9): a big number from decimal digits */
static void swap_BigNumberFromDigits(SwapCtx &x) {
    x.ret(bigFromDigits(x, x.arg(0), x.arg(1), (int32_t)x.arg(2), (int32_t)x.arg(3), x.arg(4)));
}
static SwapReg reg_BigNumberFromDigits({"BOOT.BigNumberFromDigits", MODULE, fn::BigNumberFromDigits, swap_BigNumberFromDigits});

/* 0880EA14 (v): how many zero bits are above the highest 1 (32 for 0) */
static void swap_LeadingZeroBits(SwapCtx &x) { x.ret(leadingZeroBits(x.arg(0))); }
static SwapReg reg_LeadingZeroBits({"BOOT.LeadingZeroBits", MODULE, fn::LeadingZeroBits, swap_LeadingZeroBits, true});

/* 0880EA9C (pointer): how many zero bits are below the lowest 1, shifting the word there right past them */
static void swap_TrailingZeroBits(SwapCtx &x) { x.ret(trailingZeroBits(x, x.arg(0))); }
static void regions_word0(SwapCtx &x, Regions &out) { out.push_back({x.arg(0), 4}); }
static SwapReg reg_TrailingZeroBits({"BOOT.TrailingZeroBits", MODULE, fn::TrailingZeroBits, swap_TrailingZeroBits, false, regions_word0});

/* 0880EB54 (state, value): a one-word big number */
static void swap_BigNumberFromInt(SwapCtx &x) { x.ret(bigFromInt(x, x.arg(0), x.arg(1))); }
static SwapReg reg_BigNumberFromInt({"BOOT.BigNumberFromInt", MODULE, fn::BigNumberFromInt, swap_BigNumberFromInt});

/* 0880EB88 (state, a, b): a * b, a new number */
static void swap_BigNumberMultiply(SwapCtx &x) { x.ret(multiplyBig(x, x.arg(0), x.arg(1), x.arg(2))); }
static SwapReg reg_BigNumberMultiply({"BOOT.BigNumberMultiply", MODULE, fn::BigNumberMultiply, swap_BigNumberMultiply});

/* 0880EDA0 (state, number, k): number * 5^k (the old number is freed when replaced) */
static void swap_BigNumberMultiplyByPowerOf5(SwapCtx &x) { x.ret(multiplyByPowerOf5(x, x.arg(0), x.arg(1), (int32_t)x.arg(2))); }
static SwapReg reg_BigNumberMultiplyByPowerOf5({"BOOT.BigNumberMultiplyByPowerOf5", MODULE, fn::BigNumberMultiplyByPowerOf5, swap_BigNumberMultiplyByPowerOf5});

/* 0880EEB8 (state, number, bits): number << bits, a new number (the old one is freed) */
static void swap_BigNumberShiftLeft(SwapCtx &x) { x.ret(shiftLeftBig(x, x.arg(0), x.arg(1), (int32_t)x.arg(2))); }
static SwapReg reg_BigNumberShiftLeft({"BOOT.BigNumberShiftLeft", MODULE, fn::BigNumberShiftLeft, swap_BigNumberShiftLeft});

/* 0880EFF0 (a, b): compares two big numbers */
static void swap_BigNumberCompare(SwapCtx &x) { x.ret((uint32_t)compareBig(x, x.arg(0), x.arg(1))); }
static SwapReg reg_BigNumberCompare({"BOOT.BigNumberCompare", MODULE, fn::BigNumberCompare, swap_BigNumberCompare, true});

/* 0880F058 (state, a, b): |a - b| with its sign, a new number */
static void swap_BigNumberSubtract(SwapCtx &x) { x.ret(subtractBig(x, x.arg(0), x.arg(1), x.arg(2))); }
static SwapReg reg_BigNumberSubtract({"BOOT.BigNumberSubtract", MODULE, fn::BigNumberSubtract, swap_BigNumberSubtract});

/* 0880F1D4 (double): the size of one unit in its last place */
static void swap_DoubleUnitInLastPlace(SwapCtx &x) { answer64(x, unitInLastPlace(x.arg(1))); }
static SwapReg reg_DoubleUnitInLastPlace({"BOOT.DoubleUnitInLastPlace", MODULE, fn::DoubleUnitInLastPlace, swap_DoubleUnitInLastPlace, true, nullptr, Swap::InR2R3});

/* 0880F244 (number, exponentOut): its top bits as a double */
static void swap_BigNumberToDouble(SwapCtx &x) { answer64(x, bigToDouble(x, x.arg(0), x.arg(1))); }
static void regions_word1(SwapCtx &x, Regions &out) { out.push_back({x.arg(1), 4}); }
static SwapReg reg_BigNumberToDouble({"BOOT.BigNumberToDouble", MODULE, fn::BigNumberToDouble, swap_BigNumberToDouble, false, regions_word1, Swap::InR2R3});

/* 0880F368 (state, -, double in r6:r7, exponentOut, bitsOut): a double as a big number times a power of 2 */
static void swap_DoubleToBigNumber(SwapCtx &x) { x.ret(doubleToBig(x, x.arg(0), x.arg(2), x.arg(3), x.arg(4), x.arg(5))); }
static SwapReg reg_DoubleToBigNumber({"BOOT.DoubleToBigNumber", MODULE, fn::DoubleToBigNumber, swap_DoubleToBigNumber});

/* 0880F4CC (a, b): a / b as a double */
static void swap_BigNumberRatio(SwapCtx &x) { answer64(x, bigRatio(x, x.arg(0), x.arg(1))); }
static SwapReg reg_BigNumberRatio({"BOOT.BigNumberRatio", MODULE, fn::BigNumberRatio, swap_BigNumberRatio, true, nullptr, Swap::InR2R3});

/* 0880F56C (n): 10^n as a double */
static void swap_PowerOf10(SwapCtx &x) { answer64(x, powerOf10(x, (int32_t)x.arg(0))); }
static SwapReg reg_PowerOf10({"BOOT.PowerOf10", MODULE, fn::PowerOf10, swap_PowerOf10, true, nullptr, Swap::InR2R3});

/* 0880A87C (b, S): the next printed digit, b / S, leaving the remainder in b */
static void swap_BigNumberQuotientDigit(SwapCtx &x) { x.ret(quotientDigit(x, x.arg(0), x.arg(1))); }
static void regions_BigNumberQuotientDigit(SwapCtx &x, Regions &out) { out.push_back({x.arg(0) + 16, 4 + 4 * wordsOf(x, x.arg(0))}); }
static SwapReg reg_BigNumberQuotientDigit({"BOOT.BigNumberQuotientDigit", MODULE, fn::BigNumberQuotientDigit, swap_BigNumberQuotientDigit, false, regions_BigNumberQuotientDigit});

/* 088126F8 (text, endOut): strtod, through the library's reader (not decompiled yet) */
static void swap_TextToDouble(SwapCtx &x) {
    const uint32_t text = x.arg(0), endOut = x.arg(1);
    x.callLocal(fn::TextToDoubleWithState, currentState(x), text, endOut);   /* its answer stays in r2:r3 */
}
static SwapReg reg_TextToDouble({"BOOT.TextToDouble", MODULE, fn::TextToDouble, swap_TextToDouble});

/* 08812738 (text, endOut): strtof: the same, then made a float (f0) */
static void swap_TextToFloat(SwapCtx &x) {
    const uint32_t text = x.arg(0), endOut = x.arg(1);
    x.callLocal(fn::TextToDoubleWithState, currentState(x), text, endOut);
    x.callLocal(fn::DoubleToFloat, x.c->r[2], x.c->r[3]);
}
static SwapReg reg_TextToFloat({"BOOT.TextToFloat", MODULE, fn::TextToFloat, swap_TextToFloat});

/* what strtol and friends may write: the end pointer and errno */
static void regionsWithState(SwapCtx &x, Regions &out, uint32_t state, uint32_t endOut) {
    out.push_back({state, 4});
    if (endOut != 0) out.push_back({endOut, 4});
}
static void regions_withStateArg(SwapCtx &x, Regions &out) { regionsWithState(x, out, x.arg(0), x.arg(2)); }
static void regions_currentState(SwapCtx &x, Regions &out) { regionsWithState(x, out, currentState(x), x.arg(1)); }

/* 08812784 (state, text, endOut, base): strtol */
static void swap_TextToLongWithState(SwapCtx &x) { x.ret(textToNumber32(x, x.arg(0), x.arg(1), x.arg(2), x.arg(3), true)); }
static SwapReg reg_TextToLongWithState({"BOOT.TextToLongWithState", MODULE, fn::TextToLongWithState, swap_TextToLongWithState, false, regions_withStateArg});

/* 08812948 (text, endOut, base) */
static void swap_TextToLong(SwapCtx &x) {
    const uint32_t text = x.arg(0), endOut = x.arg(1), base = x.arg(2);
    x.ret(textToNumber32(x, currentState(x), text, endOut, base, true));
}
static SwapReg reg_TextToLong({"BOOT.TextToLong", MODULE, fn::TextToLong, swap_TextToLong, false, regions_currentState});

/* 08812998 (state, text, endOut, base): strtoll, answered in r2:r3 */
static void swap_TextToLongLongWithState(SwapCtx &x) { answer64(x, textToNumber64(x, x.arg(0), x.arg(1), x.arg(2), x.arg(3), true)); }
static SwapReg reg_TextToLongLongWithState({"BOOT.TextToLongLongWithState", MODULE, fn::TextToLongLongWithState, swap_TextToLongLongWithState, false, regions_withStateArg, Swap::InR2R3});

/* 08812C68 (state, text, endOut, base): strtoul */
static void swap_TextToUnsignedLongWithState(SwapCtx &x) { x.ret(textToNumber32(x, x.arg(0), x.arg(1), x.arg(2), x.arg(3), false)); }
static SwapReg reg_TextToUnsignedLongWithState({"BOOT.TextToUnsignedLongWithState", MODULE, fn::TextToUnsignedLongWithState, swap_TextToUnsignedLongWithState, false, regions_withStateArg});

/* 08812E14 (text, endOut, base) */
static void swap_TextToUnsignedLong(SwapCtx &x) {
    const uint32_t text = x.arg(0), endOut = x.arg(1), base = x.arg(2);
    x.ret(textToNumber32(x, currentState(x), text, endOut, base, false));
}
static SwapReg reg_TextToUnsignedLong({"BOOT.TextToUnsignedLong", MODULE, fn::TextToUnsignedLong, swap_TextToUnsignedLong, false, regions_currentState});

/* 08812E64 (state, text, endOut, base): strtoull, answered in r2:r3 */
static void swap_TextToUnsignedLongLongWithState(SwapCtx &x) { answer64(x, textToNumber64(x, x.arg(0), x.arg(1), x.arg(2), x.arg(3), false)); }
static SwapReg reg_TextToUnsignedLongLongWithState({"BOOT.TextToUnsignedLongLongWithState", MODULE, fn::TextToUnsignedLongLongWithState, swap_TextToUnsignedLongLongWithState, false, regions_withStateArg, Swap::InR2R3});
