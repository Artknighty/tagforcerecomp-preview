/* BOOT's C library (the parts every module uses for text and memory): where its functions and tables are.
 * The game was built with a C library for the PSP; these are its byte strings (char), the game's 16-bit text strings (wide, UTF-16),
 * memory blocks, the random numbers and a binary search. See clib.cpp. */
#pragma once
#include "boot.h"

namespace boot {
namespace fn {
constexpr uint32_t Abs = off(0x0880A5B4);
constexpr uint32_t BinarySearch = off(0x0880A694);
constexpr uint32_t CurrentLibraryState = off(0x0880CDD4);
constexpr uint32_t IsSpace = off(0x0880CDFC);
constexpr uint32_t ReadMultiByteCharWithState = off(0x0880DA9C);
constexpr uint32_t ReadMultiByteCharRestartable = off(0x0880DB10);
constexpr uint32_t ReadMultiByteChar = off(0x0880DB70);
constexpr uint32_t FindByte = off(0x0880DBB0);
constexpr uint32_t CompareMemory = off(0x0880DC98);
constexpr uint32_t CopyMemory = off(0x0880DD1C);
constexpr uint32_t MoveMemory = off(0x0880DE40);
constexpr uint32_t FillMemory = off(0x0880E140);
constexpr uint32_t SeedRandom = off(0x0880FF70);
constexpr uint32_t Random = off(0x0880FFA8);
constexpr uint32_t CompareTextIgnoringCase = off(0x08810FD0);
constexpr uint32_t AppendText = off(0x0881106C);
constexpr uint32_t FindChar = off(0x08811118);
constexpr uint32_t CompareText = off(0x08811218);
constexpr uint32_t CompareTextResult = off(0x08811258);
constexpr uint32_t CopyText = off(0x0881128C);
constexpr uint32_t TextLength = off(0x08811324);
constexpr uint32_t CompareTextUpTo = off(0x0881133C);
constexpr uint32_t CopyTextUpTo = off(0x08811458);
constexpr uint32_t FindLastChar = off(0x088115E0);
constexpr uint32_t FindText = off(0x08811648);
constexpr uint32_t CompareWideText = off(0x088409AC);
constexpr uint32_t WideTextLength = off(0x088409E4);
constexpr uint32_t WideCharIndex = off(0x08840A08);
constexpr uint32_t CopyWideText = off(0x08840A44);
constexpr uint32_t CopyWideTextUpTo = off(0x08840A64);
constexpr uint32_t AppendWideText = off(0x08840AA4);
constexpr uint32_t AppendWideTextUpTo = off(0x08840AE8);
constexpr uint32_t ReverseWideText = off(0x08840B3C);
}  // namespace fn

/* The C library's character classes: one byte per character 0..255 (bit 0x01 upper case, 0x08 space). CompareTextIgnoringCase
 * indexes it with a signed char, so for bytes 0x80..0xFF it reads the 128 bytes before the table, as the original does. */
constexpr uint32_t kCharClasses = 0x08871610;
constexpr uint8_t kClassUpper = 0x01, kClassSpace = 0x08;
/* an empty string the multibyte reader uses when it is given none */
constexpr uint32_t kEmptyText = 0x088717DC;
/* the C library state used when the running thread has none of its own (a pointer) */
constexpr uint32_t kDefaultLibraryState = 0x088E9E28;

/* The parts of the C library state (newlib's "reent" block) that these functions use. */
constexpr uint32_t kStateErrorCode = 0;     /* errno */
constexpr uint32_t kStateRandomSeed = 168;  /* 64-bit seed of rand() */
constexpr uint32_t kErrorBadCharacter = 138;   /* EILSEQ */

}  // namespace boot
