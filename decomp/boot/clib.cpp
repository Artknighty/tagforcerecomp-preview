/* BOOT swaps: the C library's text, memory, random-number and search functions (see clib.h, README.md).
 * They work on guest memory directly. Each one gives the same result and leaves memory the same as the game's own code; where
 * the game's code copies in chunks (CopyMemory), so does this, because that decides what happens when the two blocks overlap. */
#include "clib.h"
#include <cstring>

#define MODULE "BOOT"
using namespace boot;

namespace {

uint8_t &byteAt(SwapCtx &x, uint32_t address) { return *x.mem(address); }
uint16_t &wideAt(SwapCtx &x, uint32_t address) { return x.at<uint16_t>(address); }

uint32_t textLength(SwapCtx &x, uint32_t text) {
    uint32_t n = 0;
    while (byteAt(x, text + n) != 0) n++;
    return n;
}
uint32_t wideTextLength(SwapCtx &x, uint32_t text) {
    uint32_t n = 0;
    while (wideAt(x, text + 2 * n) != 0) n++;
    return n;
}
/* Copies count bytes forward in chunks of `chunk` bytes, each chunk read whole before it is written (as the game's copy loops). */
void copyForwardInChunks(SwapCtx &x, uint32_t &to, uint32_t &from, uint32_t count, uint32_t chunk) {
    uint8_t buffer[16];
    for (uint32_t i = 0; i < count; i++, to += chunk, from += chunk) {
        std::memcpy(buffer, x.mem(from), chunk);
        std::memcpy(x.mem(to), buffer, chunk);
    }
}
/* The current C library state ("reent"): the running thread's own, else the shared one. */
uint32_t libraryState(SwapCtx &x) {
    const uint32_t thread = x.c->r[26];   /* k0: the thread's kernel block */
    if (thread != 0 && x.at<uint32_t>(thread + 4) != 0) return x.at<uint32_t>(thread + 4);
    return x.at<uint32_t>(kDefaultLibraryState);
}
/* A character in lower case, for the case-blind compare; the class table is indexed with the value as given. */
int32_t lowered(SwapCtx &x, int32_t ch) { return (byteAt(x, kCharClasses + ch) & kClassUpper) ? ch + 32 : ch; }

uint32_t findChar(SwapCtx &x, uint32_t text, uint8_t ch) {
    for (;; text++) {
        const uint8_t here = byteAt(x, text);
        if (here == ch) return text;
        if (here == 0) return 0;
    }
}
void copyWideTextUpTo(SwapCtx &x, uint32_t to, uint32_t from, uint32_t count) {
    for (uint32_t i = 0; i < count; i++, to += 2) {   /* after the end of `from`, the rest of `to` is filled with zeros */
        const uint16_t ch = wideAt(x, from);
        wideAt(x, to) = ch;
        if (ch != 0) from += 2;
    }
}

}  // namespace

/* 0880A5B4 abs(value) */
static void swap_Abs(SwapCtx &x) {
    const int32_t v = (int32_t)x.arg(0);
    x.ret(v < 0 ? 0u - (uint32_t)v : (uint32_t)v);
}
static SwapReg reg_Abs({"BOOT.Abs", MODULE, fn::Abs, swap_Abs, true});

/* 0880A694 bsearch(key, table, count, size, compare): the entry of a sorted table that `compare` says equals the key, or 0 */
static void swap_BinarySearch(SwapCtx &x) {
    const uint32_t key = x.arg(0), table = x.arg(1), count = x.arg(2), size = x.arg(3), compare = x.arg(4);
    uint32_t found = 0;
    if (count != 0 && size != 0) {
        uint32_t low = 0, high = count;
        do {
            const uint32_t middle = (low + high) >> 1;
            const uint32_t entry = table + (uint32_t)((int32_t)middle * (int32_t)size);
            const int32_t order = (int32_t)x.callAddr(compare, key, entry);
            if (order < 0) high = middle;
            else if (order > 0) low = middle + 1;
            else { found = entry; break; }
        } while (low < high);
    }
    x.ret(found);
}
static SwapReg reg_BinarySearch({"BOOT.BinarySearch", MODULE, fn::BinarySearch, swap_BinarySearch});

/* 0880CDD4: the C library state of the running thread */
static void swap_CurrentLibraryState(SwapCtx &x) { x.ret(libraryState(x)); }
static SwapReg reg_CurrentLibraryState({"BOOT.CurrentLibraryState", MODULE, fn::CurrentLibraryState, swap_CurrentLibraryState, true});

/* 0880CDFC isspace(ch): nonzero for a blank character (space, tab, new line...) */
static void swap_IsSpace(SwapCtx &x) {
    const uint32_t ch = x.arg(0);
    x.ret(ch < 256 ? (byteAt(x, kCharClasses + ch) & kClassSpace) : 0);
}
static SwapReg reg_IsSpace({"BOOT.IsSpace", MODULE, fn::IsSpace, swap_IsSpace, true});

/* 0880DB70 _mbtowc_r(state, out, text, size): reads one character of a byte string (this library knows only one-byte characters)
 * into the word at `out`; answers 1, 0 at the end of the text, -2 when `size` is 0. With no text it answers 0. */
static uint32_t readMultiByteChar(SwapCtx &x, uint32_t out, uint32_t text, uint32_t size) {
    if (text != 0 && size == 0) return (uint32_t)-2;
    if (text == 0) return 0;
    if (out != 0) x.at<uint32_t>(out) = byteAt(x, text);   /* (with no `out` the game writes into its own stack frame) */
    return byteAt(x, text) != 0 ? 1 : 0;
}
static void swap_ReadMultiByteChar(SwapCtx &x) { x.ret(readMultiByteChar(x, x.arg(1), x.arg(2), x.arg(3))); }
static void regions_ReadMultiByteChar(SwapCtx &x, Regions &out) { if (x.arg(1) != 0) out.push_back({x.arg(1), 4}); }
static SwapReg reg_ReadMultiByteChar({"BOOT.ReadMultiByteChar", MODULE, fn::ReadMultiByteChar, swap_ReadMultiByteChar, false, regions_ReadMultiByteChar});

/* 0880DA9C _mbrtowc_r(state, out, text, size, shiftState): the same with a shift state; no text means "reset" (reads ""). A bad
 * character (never, with one-byte characters) would clear the shift state and set errno. */
static uint32_t readMultiByteCharWithState(SwapCtx &x, uint32_t libState, uint32_t out, uint32_t text, uint32_t size, uint32_t shiftState) {
    if (text == 0) { out = 0; text = kEmptyText; size = 1; }
    const uint32_t result = readMultiByteChar(x, out, text, size);
    if (result == (uint32_t)-1) {
        x.at<uint32_t>(shiftState) = 0;
        x.at<uint32_t>(libState + kStateErrorCode) = kErrorBadCharacter;
    }
    return result;
}
static void swap_ReadMultiByteCharWithState(SwapCtx &x) {
    x.ret(readMultiByteCharWithState(x, x.arg(0), x.arg(1), x.arg(2), x.arg(3), x.arg(4)));
}
static void regions_ReadMultiByteCharWithState(SwapCtx &x, Regions &out) { if (x.arg(1) != 0 && x.arg(2) != 0) out.push_back({x.arg(1), 4}); }
static SwapReg reg_ReadMultiByteCharWithState({"BOOT.ReadMultiByteCharWithState", MODULE, fn::ReadMultiByteCharWithState, swap_ReadMultiByteCharWithState, false, regions_ReadMultiByteCharWithState});

/* 0880DB10 mbrtowc(out, text, size, shiftState): the same for the running thread's library state */
static void swap_ReadMultiByteCharRestartable(SwapCtx &x) {
    x.ret(readMultiByteCharWithState(x, libraryState(x), x.arg(0), x.arg(1), x.arg(2), x.arg(3)));
}
static void regions_ReadMultiByteCharRestartable(SwapCtx &x, Regions &out) { if (x.arg(0) != 0 && x.arg(1) != 0) out.push_back({x.arg(0), 4}); }
static SwapReg reg_ReadMultiByteCharRestartable({"BOOT.ReadMultiByteCharRestartable", MODULE, fn::ReadMultiByteCharRestartable, swap_ReadMultiByteCharRestartable, false, regions_ReadMultiByteCharRestartable});

/* 0880DBB0 memchr(block, byte, size): the first place of `byte` in the block, or 0 */
static void swap_FindByte(SwapCtx &x) {
    const uint32_t block = x.arg(0), size = x.arg(2);
    const uint8_t wanted = (uint8_t)x.arg(1);
    uint32_t found = 0;
    for (uint32_t i = 0; i < size; i++)
        if (byteAt(x, block + i) == wanted) { found = block + i; break; }
    x.ret(found);
}
static SwapReg reg_FindByte({"BOOT.FindByte", MODULE, fn::FindByte, swap_FindByte, true});

/* 0880DC98 memcmp(a, b, size): 0 when the blocks are equal, else the difference of the first two bytes that differ */
static void swap_CompareMemory(SwapCtx &x) {
    const uint32_t a = x.arg(0), b = x.arg(1), size = x.arg(2);
    int32_t result = 0;
    for (uint32_t i = 0; i < size; i++) {
        const uint8_t p = byteAt(x, a + i), q = byteAt(x, b + i);
        if (p != q) { result = (int32_t)p - (int32_t)q; break; }
    }
    x.ret((uint32_t)result);
}
static SwapReg reg_CompareMemory({"BOOT.CompareMemory", MODULE, fn::CompareMemory, swap_CompareMemory, true});

/* 0880DD1C memcpy(to, from, size): when both are word-aligned it copies 16-byte chunks, then words, then bytes; otherwise words
 * (read and written unaligned), then bytes. Answers `to`. */
static void swap_CopyMemory(SwapCtx &x) {
    uint32_t to = x.arg(0), from = x.arg(1);
    const uint32_t start = to, size = x.arg(2);
    if (((to | from) & 3) == 0) {
        copyForwardInChunks(x, to, from, size >> 4, 16);
        copyForwardInChunks(x, to, from, (size & 15) >> 2, 4);
        copyForwardInChunks(x, to, from, size & 3, 1);
    } else {
        const int32_t words = (int32_t)size / 4;   /* the game divides the size as a signed number here */
        copyForwardInChunks(x, to, from, (uint32_t)words, 4);
        const int32_t rest = (int32_t)size - words * 4;
        if (rest > 0) copyForwardInChunks(x, to, from, (uint32_t)rest, 1);
    }
    x.ret(start);
}
static void regions_CopyMemory(SwapCtx &x, Regions &out) { out.push_back({x.arg(0), x.arg(2)}); }
static SwapReg reg_CopyMemory({"BOOT.CopyMemory", MODULE, fn::CopyMemory, swap_CopyMemory, false, regions_CopyMemory});

/* 0880DE40 memmove(to, from, size): copies a block that may overlap the destination. Answers `to`, except when the destination
 * starts inside the source (the copy then runs backwards): the game's version answers the END of the destination then. */
static void swap_MoveMemory(SwapCtx &x) {
    const uint32_t to = x.arg(0), from = x.arg(1), size = x.arg(2);
    if (size != 0) std::memmove(x.mem(to), x.mem(from), size);
    const bool backwards = from < to && to < from + size;
    x.ret(backwards ? to + size : to);
}
static SwapReg reg_MoveMemory({"BOOT.MoveMemory", MODULE, fn::MoveMemory, swap_MoveMemory, false, regions_CopyMemory});

/* 0880E140 memset(block, byte, size): fills the block with one byte; answers the block */
static void swap_FillMemory(SwapCtx &x) {
    const uint32_t block = x.arg(0), size = x.arg(2);
    if (size != 0) std::memset(x.mem(block), (uint8_t)x.arg(1), size);
    x.ret(block);
}
static SwapReg reg_FillMemory({"BOOT.FillMemory", MODULE, fn::FillMemory, swap_FillMemory, false, regions_CopyMemory});

/* 0880FF70 srand(seed): restarts the random numbers of the running thread from `seed` */
static void swap_SeedRandom(SwapCtx &x) {
    const uint32_t state = libraryState(x);
    x.at<uint64_t>(state + kStateRandomSeed) = x.arg(0);
    x.ret(state);   /* the game leaves the state's address in the result register */
}
static void regions_Random(SwapCtx &x, Regions &out) { out.push_back({libraryState(x) + kStateRandomSeed, 8}); }
static SwapReg reg_SeedRandom({"BOOT.SeedRandom", MODULE, fn::SeedRandom, swap_SeedRandom, false, regions_Random});

/* 0880FFA8 rand(): the next random number, 0..0x7FFFFFFF (a 64-bit linear congruential generator, top bits) */
static void swap_Random(SwapCtx &x) {
    uint64_t &seed = x.at<uint64_t>(libraryState(x) + kStateRandomSeed);
    seed = seed * 0x5851F42D4C957F2DULL + 1;
    x.ret((uint32_t)(seed >> 32) & 0x7FFFFFFF);
}
static SwapReg reg_Random({"BOOT.Random", MODULE, fn::Random, swap_Random, false, regions_Random});

/* 08810FD0 strcasecmp(a, b): compares two texts ignoring upper / lower case; 0 when equal */
static void swap_CompareTextIgnoringCase(SwapCtx &x) {
    uint32_t a = x.arg(0), b = x.arg(1);
    uint8_t p, q;
    for (;;) {
        p = byteAt(x, a++);
        q = byteAt(x, b++);
        if (p == 0) break;
        if (lowered(x, (int8_t)p) != lowered(x, (int8_t)q)) break;   /* while comparing, bytes count as signed */
    }
    x.ret((uint32_t)(lowered(x, p) - lowered(x, q)));                /* the answer uses them unsigned */
}
static SwapReg reg_CompareTextIgnoringCase({"BOOT.CompareTextIgnoringCase", MODULE, fn::CompareTextIgnoringCase, swap_CompareTextIgnoringCase, true});

/* 0881128C strcpy(to, from): copies a text with its ending zero; answers `to` */
static void copyText(SwapCtx &x, uint32_t to, uint32_t from) {
    uint8_t ch;
    do { ch = byteAt(x, from++); byteAt(x, to++) = ch; } while (ch != 0);
}
static void swap_CopyText(SwapCtx &x) {
    const uint32_t to = x.arg(0);
    copyText(x, to, x.arg(1));
    x.ret(to);
}
static void regions_CopyText(SwapCtx &x, Regions &out) { out.push_back({x.arg(0), textLength(x, x.arg(1)) + 1}); }
static SwapReg reg_CopyText({"BOOT.CopyText", MODULE, fn::CopyText, swap_CopyText, false, regions_CopyText});

/* 0881106C strcat(to, from): adds a text to the end of another; answers `to` */
static void swap_AppendText(SwapCtx &x) {
    const uint32_t to = x.arg(0);
    copyText(x, to + textLength(x, to), x.arg(1));
    x.ret(to);
}
static void regions_AppendText(SwapCtx &x, Regions &out) { out.push_back({x.arg(0), textLength(x, x.arg(0)) + textLength(x, x.arg(1)) + 1}); }
static SwapReg reg_AppendText({"BOOT.AppendText", MODULE, fn::AppendText, swap_AppendText, false, regions_AppendText});

/* 08811118 strchr(text, ch): the first place of `ch` in the text (ch 0 finds the ending zero), or 0 */
static void swap_FindChar(SwapCtx &x) { x.ret(findChar(x, x.arg(0), (uint8_t)x.arg(1))); }
static SwapReg reg_FindChar({"BOOT.FindChar", MODULE, fn::FindChar, swap_FindChar, true});

/* 08811218 strcmp(a, b): 0 when the texts are equal, else the difference of the first two bytes that differ */
static void swap_CompareText(SwapCtx &x) {
    uint32_t a = x.arg(0), b = x.arg(1);
    uint8_t p, q;
    do { p = byteAt(x, a++); q = byteAt(x, b++); } while (p != 0 && p == q);
    x.ret((uint32_t)((int32_t)p - (int32_t)q));
}
static SwapReg reg_CompareText({"BOOT.CompareText", MODULE, fn::CompareText, swap_CompareText, true});

/* 08811258: the last step of strcmp, entered with the two bytes where it stopped (in r6 and r7): their difference */
static void swap_CompareTextResult(SwapCtx &x) { x.ret(x.c->r[6] - x.c->r[7]); }
static SwapReg reg_CompareTextResult({"BOOT.CompareTextResult", MODULE, fn::CompareTextResult, swap_CompareTextResult, true});

/* 08811324 strlen(text): how many bytes before the ending zero */
static void swap_TextLength(SwapCtx &x) { x.ret(textLength(x, x.arg(0))); }
static SwapReg reg_TextLength({"BOOT.TextLength", MODULE, fn::TextLength, swap_TextLength, true});

/* 0881133C strncmp(a, b, count): strcmp over at most `count` bytes */
static void swap_CompareTextUpTo(SwapCtx &x) {
    const uint32_t a = x.arg(0), b = x.arg(1), count = x.arg(2);
    int32_t result = 0;
    for (uint32_t i = 0; i < count; i++) {
        const uint8_t p = byteAt(x, a + i), q = byteAt(x, b + i);
        if (p != q) { result = (int32_t)p - (int32_t)q; break; }
        if (p == 0) break;
    }
    x.ret((uint32_t)result);
}
static SwapReg reg_CompareTextUpTo({"BOOT.CompareTextUpTo", MODULE, fn::CompareTextUpTo, swap_CompareTextUpTo, true});

/* 08811458 strncpy(to, from, count): copies at most `count` bytes of a text and fills the rest of the `count` bytes with zeros
 * (so the copy has no ending zero when the text is that long); answers `to` */
static void swap_CopyTextUpTo(SwapCtx &x) {
    const uint32_t to = x.arg(0), from = x.arg(1), count = x.arg(2);
    uint32_t i = 0;
    for (; i < count; i++) {
        const uint8_t ch = byteAt(x, from + i);
        byteAt(x, to + i) = ch;
        if (ch == 0) { i++; break; }
    }
    for (; i < count; i++) byteAt(x, to + i) = 0;
    x.ret(to);
}
static void regions_CopyTextUpTo(SwapCtx &x, Regions &out) { out.push_back({x.arg(0), x.arg(2)}); }
static SwapReg reg_CopyTextUpTo({"BOOT.CopyTextUpTo", MODULE, fn::CopyTextUpTo, swap_CopyTextUpTo, false, regions_CopyTextUpTo});

/* 088115E0 strrchr(text, ch): the last place of `ch` in the text, or 0 */
static void swap_FindLastChar(SwapCtx &x) {
    const uint32_t text = x.arg(0);
    const uint8_t ch = (uint8_t)x.arg(1);
    if (x.arg(1) == 0) { x.ret(findChar(x, text, 0)); return; }   /* the game tests the whole register here */
    uint32_t last = 0;
    for (uint32_t at = findChar(x, text, ch); at != 0; at = findChar(x, at + 1, ch)) last = at;
    x.ret(last);
}
static SwapReg reg_FindLastChar({"BOOT.FindLastChar", MODULE, fn::FindLastChar, swap_FindLastChar, true});

/* 08811648 strstr(text, part): the first place where `part` appears in the text, or 0; an empty part is found at the start */
static void swap_FindText(SwapCtx &x) {
    const uint32_t text = x.arg(0), part = x.arg(1);
    uint32_t found = 0;
    if (byteAt(x, text) == 0) {
        found = byteAt(x, part) == 0 ? text : 0;
    } else {
        for (uint32_t at = text; byteAt(x, at) != 0; at++) {
            uint32_t i = 0;
            while (byteAt(x, part + i) != 0 && byteAt(x, part + i) == byteAt(x, at + i)) i++;
            if (byteAt(x, part + i) == 0) { found = at; break; }
        }
    }
    x.ret(found);
}
static SwapReg reg_FindText({"BOOT.FindText", MODULE, fn::FindText, swap_FindText, true});

/* 088409AC: compares two 16-bit texts; 0 when equal, else the difference of the first two characters that differ */
static void swap_CompareWideText(SwapCtx &x) {
    uint32_t a = x.arg(0), b = x.arg(1);
    uint16_t p, q;
    for (;; a += 2, b += 2) {
        p = wideAt(x, a);
        q = wideAt(x, b);
        if (p != q || p == 0) break;
    }
    x.ret(p == q ? 0 : (uint32_t)((int32_t)p - (int32_t)q));
}
static SwapReg reg_CompareWideText({"BOOT.CompareWideText", MODULE, fn::CompareWideText, swap_CompareWideText, true});

/* 088409E4: how many characters a 16-bit text has */
static void swap_WideTextLength(SwapCtx &x) { x.ret(wideTextLength(x, x.arg(0))); }
static SwapReg reg_WideTextLength({"BOOT.WideTextLength", MODULE, fn::WideTextLength, swap_WideTextLength, true});

/* 08840A08: the position of a character in a 16-bit text, or -1 */
static void swap_WideCharIndex(SwapCtx &x) {
    const uint32_t text = x.arg(0);
    const uint16_t ch = (uint16_t)x.arg(1);
    int32_t index = -1;
    for (uint32_t i = 0; wideAt(x, text + 2 * i) != 0; i++)
        if (wideAt(x, text + 2 * i) == ch) { index = (int32_t)i; break; }
    x.ret((uint32_t)index);
}
static SwapReg reg_WideCharIndex({"BOOT.WideCharIndex", MODULE, fn::WideCharIndex, swap_WideCharIndex, true});

/* 08840A44: copies a 16-bit text with its ending zero; answers `to` */
static void copyWideText(SwapCtx &x, uint32_t to, uint32_t from) {
    uint16_t ch;
    do { ch = wideAt(x, from); wideAt(x, to) = ch; from += 2; to += 2; } while (ch != 0);
}
static void swap_CopyWideText(SwapCtx &x) {
    const uint32_t to = x.arg(0);
    copyWideText(x, to, x.arg(1));
    x.ret(to);
}
static void regions_CopyWideText(SwapCtx &x, Regions &out) { out.push_back({x.arg(0), 2 * (wideTextLength(x, x.arg(1)) + 1)}); }
static SwapReg reg_CopyWideText({"BOOT.CopyWideText", MODULE, fn::CopyWideText, swap_CopyWideText, false, regions_CopyWideText});

/* 08840A64: copies `count` characters of a 16-bit text, zeros after its end; answers `to` */
static void swap_CopyWideTextUpTo(SwapCtx &x) {
    const uint32_t to = x.arg(0);
    copyWideTextUpTo(x, to, x.arg(1), x.arg(2));
    x.ret(to);
}
static void regions_CopyWideTextUpTo(SwapCtx &x, Regions &out) { out.push_back({x.arg(0), 2 * x.arg(2)}); }
static SwapReg reg_CopyWideTextUpTo({"BOOT.CopyWideTextUpTo", MODULE, fn::CopyWideTextUpTo, swap_CopyWideTextUpTo, false, regions_CopyWideTextUpTo});

/* 08840AA4: adds a 16-bit text to the end of another; answers `to` */
static void swap_AppendWideText(SwapCtx &x) {
    const uint32_t to = x.arg(0);
    copyWideText(x, to + 2 * wideTextLength(x, to), x.arg(1));
    x.ret(to);
}
static void regions_AppendWideText(SwapCtx &x, Regions &out) {
    out.push_back({x.arg(0), 2 * (wideTextLength(x, x.arg(0)) + wideTextLength(x, x.arg(1)) + 1)});
}
static SwapReg reg_AppendWideText({"BOOT.AppendWideText", MODULE, fn::AppendWideText, swap_AppendWideText, false, regions_AppendWideText});

/* 08840AE8: adds `count` characters to the end of a 16-bit text (zeros after the added text's end, no ending zero of its own) */
static void swap_AppendWideTextUpTo(SwapCtx &x) {
    const uint32_t to = x.arg(0);
    copyWideTextUpTo(x, to + 2 * wideTextLength(x, to), x.arg(1), x.arg(2));
    x.ret(to);
}
static void regions_AppendWideTextUpTo(SwapCtx &x, Regions &out) { out.push_back({x.arg(0) + 2 * wideTextLength(x, x.arg(0)), 2 * x.arg(2)}); }
static SwapReg reg_AppendWideTextUpTo({"BOOT.AppendWideTextUpTo", MODULE, fn::AppendWideTextUpTo, swap_AppendWideTextUpTo, false, regions_AppendWideTextUpTo});

/* 08840B3C: turns a 16-bit text back to front in place; answers its length */
static void swap_ReverseWideText(SwapCtx &x) {
    const uint32_t text = x.arg(0);
    const uint32_t length = wideTextLength(x, text);
    for (uint32_t i = 0; i < length / 2; i++) std::swap(wideAt(x, text + 2 * i), wideAt(x, text + 2 * (length - 1 - i)));
    x.ret(length);
}
static void regions_ReverseWideText(SwapCtx &x, Regions &out) { out.push_back({x.arg(0), 2 * wideTextLength(x, x.arg(0))}); }
static SwapReg reg_ReverseWideText({"BOOT.ReverseWideText", MODULE, fn::ReverseWideText, swap_ReverseWideText, false, regions_ReverseWideText});
