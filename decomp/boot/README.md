# BOOT (ehsys, the engine library)

`BOOT` is the game's resident module: the engine every other Module calls (`libehsys_*`, the `NID`s in [ehsys.h](../common/ehsys.h)). The translator
makes 2,108 functions of it (`BOOT_f_<address>` in the generated code; counting secondary entries, 2291 hook points). The work goes area by area, one
pull request per batch; [PROGRESS.md](PROGRESS.md) lists every function and its status (rebuild it with `python tools/decomp/boot_progress.py
<install>/gen/BOOT.c`; per-function notes go in [progress.tsv](progress.tsv)). Method and rules: [docs/DECOMP.md](../../docs/DECOMP.md).

| Area | Files | Functions |
|---|---|---|
| Window drawing, layout and input | [window.cpp](window.cpp), [window_content.cpp](window_content.cpp), [window_layout.cpp](window_layout.cpp), [window_update.cpp](window_update.cpp) | 26 |
| C library: memory, byte texts, 16-bit texts, random numbers, search | [clib.cpp](clib.cpp), [clib.h](clib.h) | 33 |
| Arithmetic: 64-bit integers, software `double` and float conversions | [softfloat.cpp](softfloat.cpp), [softfloat.h](softfloat.h) | 27 |
| C library: numbers from text (`strtol` family), the big numbers behind printing and reading doubles | [numtext.cpp](numtext.cpp), [numtext.h](numtext.h) | 27 |
| Graphics list setters: one piece of drawing state, a draw or a copy as graphics-chip commands | [gu.cpp](gu.cpp), [gu.h](gu.h) | 57 |
| Graphics library: the functions taking a context, its start-up, chip callbacks, debug screen settings | [gu_context.cpp](gu_context.cpp), [gu.h](gu.h) | 24 |
| Graphics library: setters on the current context, buffers, on/off states, callbacks, pause/resume | [gu_state.cpp](gu_state.cpp), [gu.h](gu.h) | 26 |
| Graphics library: frame steps: buffers and their swap, sending and calling lists, ending objects, waiting for a signal | [gu_frame.cpp](gu_frame.cpp), [gu.h](gu.h) | 9 |
| Small one-line functions from across the engine: fixed answers, empty steps, one field read or stored | [small.cpp](small.cpp), [small.h](small.h) | 25 |

## Window drawing ([window.cpp](window.cpp), [window_content.cpp](window_content.cpp), [window.h](window.h), [boot.h](boot.h))

A window block (`WindowBlock`, 0x120 bytes; `libtitle::Window` is the same memory seen from the title code) holds up to 16 window items and the
set's own style. `DrawWindowContent` (`EF9B5D06`) is what a screen calls each frame to draw the set.

| Function | Swap | What it does |
|---|---|---|
| `FUN_08848a14` (`EF9B5D06`) | `BOOT.DrawWindowContent` | the whole set: the frames of its windows, then the content: the grid of cells (background, selection highlight, per-cell callback, overlay), the scroll arrows and the dialog buttons; fades everything by rewriting the alpha of the colour commands while the set opens or closes |
| `FUN_088418b8` (`14BFFB01`) | `BOOT.DrawWindows` | lays out and draws the frame of every window item, lowest priority first |
| `FUN_08842808` | `BOOT.DrawWindowItem` | one window: the frame (a mesh of 16-bit sprites bound to the block's frame sheet, optional overlay mesh), the body text and the title text |
| `FUN_08841b8c` (`8AC7E9E7`) | `BOOT.WindowTextBottom` | the y the cells start at: just below the window's body text |
| `FUN_08843984`, `FUN_0884a1fc` | `BOOT.FindWindowItem`, `BOOT.WindowAnimationStep` | find the item of a style; how far a window's open / close animation is |
| `FUN_08849f44` (`646197AD`), `FUN_08849e40` (`40D6B29D`), `FUN_08849fb8` | `BOOT.DrawCellBackground`, `BOOT.DrawSelectedCell`, `BOOT.DrawBoxSprites` | a cell's blue background, the orange pulsing highlight of the selected cell, and the nine-piece box both use |
| `FUN_0884a4a0` (`91E5BB91`), `FUN_08849b0c` (`B7DFD65E`) | `BOOT.DrawScrollArrow`, `BOOT.DrawWindowButton` | a blinking scroll arrow; a dialog button with its label |
| `39ADDA9F` (`FUN_088493cc`) | `BOOT.UpdateWindow` ([window_update.cpp](window_update.cpp)) | one frame of a window set's input and state: opening, reading the pad (move the selection among cells or dialog buttons, confirm, cancel), the answer animation, closing; answers -1 nothing, -2 cancelled, else the chosen cell or button |
| `FUN_0884a2c8`, `FUN_0884a3d0`, `5B4DADF5`, `0190A327` | `BOOT.SelectPreviousCell`, `SelectNextCell`, `MoveSelectionBack`, `MoveSelectionOn` | the selection one cell back or on (wrapping or not, skipping cells that cannot be chosen) |
| `B0F320E6`, `FA53F08C`, `F60A4259`, `8171F765` | `BOOT.BeginClose`, `StartItemClosing`, `ItemSettled`, `ConfirmCancelMask` | start closing a window; whether its item has finished appearing or disappearing; the pad masks of confirm and cancel |
| `FUN_08843aa0` and the VFPU helpers `0881d3d8`, `0881d5c0`, `0881d334` | `BOOT.FadeColour` | the colour `factor` of the way between two colours, through floats (so a byte b comes back as b - 1: the engine's own rounding); the animations use it to halve the alpha. Checked against the generated code on 100000 random colours and factors: no difference |
| `FUN_0884368c` | `BOOT.PlaceRect` | the corners of a rectangle for one of seven anchors |
| `FUN_08841e9c` | `BOOT.LayoutWindowItem` ([window_layout.cpp](window_layout.cpp)) | one frame of an item's layout: the item's phase (new, opening, shown, closing, closed), the size worked out from the text when the style changed, the five-step open / close animation (texts hidden and half-faded, the window grown from or shrunk to half its height, a ghost overlay) and the frame mesh |
| `FUN_08842c68`, `FUN_088435b4`, `FUN_08843808`, `FUN_088439cc` | `BOOT.BuildFrameMesh`, `BOOT.FrameVertexCount`, `StyleDiffers` | the frame mesh: eight border pieces, the filler column in rows of eight pixels, the tail and the title strip, as sprites (two vertices each) in the display list's data; how many vertices it needs; whether a style changed |

Natives call each other directly, so only the entry points above show as "first call" in the log; `tools/decomp/decomp_compare_skip.sh BOOT ...` compares captures
with all of them on and off.

PC style: `DrawWindowItem` asks `pcStyleWindow` ([pc_style.h](../common/pc_style.h), implemented in `libtitle/panels.cpp`) to draw a glass panel over the
frame's rectangle instead of the frame's sprites; it declines (and the game's frame is drawn) unless the PC style is on and libtitle is on a screen
whose sheet has the pieces (the options / card list screens, which include Free Duel).

The window drawing, layout and input paths of BOOT are all decompiled. The text and GU wrappers in [ehsys.h](../common/ehsys.h) are named but still generated code.
Debt: `boot::WindowBlock` and `libtitle::Window` describe the same memory; the title code should move to the former.

## C library ([clib.cpp](clib.cpp), [clib.h](clib.h))

The game was linked with a C library (newlib) for its memory blocks and texts, plus its own helpers for the 16-bit texts that card names
and messages use. These are leaf functions called from everywhere, many times per frame; the swaps work on guest memory directly.

| Address | Swap | What it does |
|---|---|---|
| `0880A5B4`, `0880CDFC` | `Abs`, `IsSpace` | `abs`; `isspace` through the library's character-class table (`kCharClasses`) |
| `0880A694` | `BinarySearch` | `bsearch` with a game compare function |
| `0880CDD4` | `CurrentLibraryState` | the C library state of the running thread (`k0`'s block), else the shared one (`kDefaultLibraryState`) |
| `0880DB70`, `0880DA9C`, `0880DB10` | `ReadMultiByteChar`, `...WithState`, `...Restartable` | `mbtowc` / `mbrtowc`: one-byte characters only |
| `0880DBB0`, `0880DC98` | `FindByte`, `CompareMemory` | `memchr`, `memcmp` |
| `0880DD1C`, `0880DE40`, `0880E140` | `CopyMemory`, `MoveMemory`, `FillMemory` | `memcpy` (in 16-byte, then 4-byte chunks when aligned, which decides overlapping copies), `memmove`, `memset` |
| `0880FF70`, `0880FFA8` | `SeedRandom`, `Random` | `srand` / `rand`: a 64-bit generator in the library state (+168) |
| `08810FD0`, `08811218`, `08811258`, `0881133C` | `CompareTextIgnoringCase`, `CompareText`, `CompareTextResult`, `CompareTextUpTo` | `strcasecmp`, `strcmp` (and its last step, a separate piece of code), `strncmp` |
| `0881106C`, `0881128C`, `08811458`, `08811324` | `AppendText`, `CopyText`, `CopyTextUpTo`, `TextLength` | `strcat`, `strcpy`, `strncpy`, `strlen` |
| `08811118`, `088115E0`, `08811648` | `FindChar`, `FindLastChar`, `FindText` | `strchr`, `strrchr`, `strstr` |
| `088409AC` .. `08840B3C` | `CompareWideText`, `WideTextLength`, `WideCharIndex`, `CopyWideText(UpTo)`, `AppendWideText(UpTo)`, `ReverseWideText` | the same for 16-bit texts; `WideCharIndex` answers a position (-1 when absent), `ReverseWideText` its length |

Quirks kept: `memmove` answers the END of the destination when it copied backwards (overlap with the destination after the source);
`strcasecmp` compares bytes as signed while looping and unsigned in its answer; `strrchr` tests the whole register for "character 0".

Checked: the replay `sessao_20261213_124536` (title to Free Duel, 3,800 frames) gives 15 identical captures with these swaps on and skipped
(`TF_DECOMP_SKIP`), and `TF_DECOMP_VERIFY` finds no difference; 20 of the 33 run there. All 33 were also called directly (460 calls with
edge cases: unaligned and overlapping blocks, empty texts, bytes above 0x7F, counts 0..100) from a test-only plugin under
`TF_DECOMP_VERIFY`, with no difference. `BinarySearch` calls back into the game, so verify does not run it twice; the replay covers it.

## Arithmetic ([softfloat.cpp](softfloat.cpp), [softfloat.h](softfloat.h))

The PSP's processor does `float` maths in hardware but has no `double` unit and no 64-bit divide, so the compiler turned those
operations into calls to a small library (GCC's "fp-bit" software floating point and its 64-bit helpers). A double is taken apart
into kind / sign / exponent / fraction (`DoubleParts`, `FloatParts`), worked on, then put together with round-to-nearest-even.

| Address | Swap | What it does |
|---|---|---|
| `08816C3C`, `08816C64`, `088171D8` | `Multiply64`, `Divide64`, `Remainder64` | 64-bit `*`, unsigned `/` and `%` (dividing by zero stops the game, as the original's built-in check does) |
| `088178B4`, `08817920`, `08817784`, `08817978` | `UnpackFloat`, `UnpackFloatStoreKind`, `PackFloat`, `MakeFloat` | a float taken apart / put together |
| `08817C5C`, `088179F4`, `08818DB8` | `UnpackDouble`, `PackDouble`, `MakeDouble` | the same for doubles (rounding and denormals happen in `PackDouble`) |
| `08817D70`, `08818730` | `AddDoubleParts`, `CompareDoubleParts` | add and compare on taken-apart numbers |
| `088180B8`, `08818120`, `08818194`, `0881850C` | `AddDouble`, `SubtractDouble`, `MultiplyDouble`, `DivideDouble` | `+ - * /` for doubles |
| `08818894` .. `08818B3C` | `DoubleEqual`, `DoubleNotEqual`, `DoubleGreater`, `DoubleGreaterOrEqual`, `DoubleLess`, `DoubleLessOrEqual` | comparisons: a three-way answer; for a NaN each answers the value that makes its test false |
| `08818BC4`, `08818CA0`, `088179A8`, `08818DEC`, `08818D74` | `IntToDouble`, `DoubleToInt`, `FloatToDouble`, `DoubleToFloat`, `NegateDouble` | conversions and `-a` |

Written step by step like the original rather than with the PC's own `double` maths, because the results differ in corners:
multiply and divide round twice when the answer is a denormal, NaNs keep this library's conventions (a float NaN's "quiet" bit is
bit 20, a NaN result of `*` takes the product's sign, `inf - inf` and `0 * inf` give the library's own NaN at `088721B0`), and
`DoubleToInt` answers the largest int of the right sign for values out of range.

Checked: in the replay only the 64-bit integer functions run (captures identical with the swaps on and skipped, verify clean).
All 27 were called directly from a test-only plugin under `TF_DECOMP_VERIFY` (which now also compares r3 and f0 for these):
about 76,000 calls with random numbers, ±0, infinities, NaNs, denormals, values near overflow and short mantissas that make exact
ties, with no difference. A deliberately wrong build was caught on every call. Dividing by zero stops at the same `break` with
the swap and the original.

## Numbers and text ([numtext.cpp](numtext.cpp), [numtext.h](numtext.h))

Reading a whole number out of text, and the "big number" helpers the C library uses to turn a double into its exact decimal digits
and back. A `BigNumber` is a whole number of any size stored as 32-bit words, lowest first; spare ones are kept in 16 free lists in
the library state (+76, by size class), and the powers 5^4, 5^8, ... are made once and kept there too (+72).

| Address | Swap | What it does |
|---|---|---|
| `0880BF10` | `ErrorCodeAddress` | where `errno` is (the first word of the library state) |
| `08812784`, `08812948` | `TextToLongWithState`, `TextToLong` | `strtol`: spaces, sign, `0x`, digits in base 2..36 while they fit; too big gives the largest value and `errno` = 34 |
| `08812C68`, `08812E14` | `TextToUnsignedLongWithState`, `TextToUnsignedLong` | `strtoul` |
| `08812998`, `08812E64` | `TextToLongLongWithState`, `TextToUnsignedLongLongWithState` | `strtoll`, `strtoull` (answers in r2:r3) |
| `088126F8`, `08812738` | `TextToDouble`, `TextToFloat` | `strtod` / `strtof`: call the library's reader at `088116A4` (still generated) |
| `0880E700`, `0880E7B8`, `0880EB54` | `BigNumberAlloc`, `BigNumberFree`, `BigNumberFromInt` | take one from its free list or allocate it; give it back; a one-word number |
| `0880E7E4`, `0880E8F4` | `BigNumberMultiplyAdd`, `BigNumberFromDigits` | `n * m + a` (grows the number when full); a number from decimal digits |
| `0880EB88`, `0880EDA0`, `0880EEB8` | `BigNumberMultiply`, `BigNumberMultiplyByPowerOf5`, `BigNumberShiftLeft` | `a * b`; `n * 5^k`; `n << k` |
| `0880EFF0`, `0880F058`, `0880A87C` | `BigNumberCompare`, `BigNumberSubtract`, `BigNumberQuotientDigit` | compare; `|a - b|`; the next printed digit (`b / S`, leaving the remainder) |
| `0880EA14`, `0880EA9C` | `LeadingZeroBits`, `TrailingZeroBits` | zero bits above the top 1 / below the lowest 1 (the second also shifts the word) |
| `0880F244`, `0880F368`, `0880F4CC` | `BigNumberToDouble`, `DoubleToBigNumber`, `BigNumberRatio` | between big numbers and doubles; `a / b` as a double |
| `0880F1D4`, `0880F56C` | `DoubleUnitInLastPlace`, `PowerOf10` | one unit in a double's last place; `10^n` (table up to 1e23, then multiplied by 10) |

The products and differences are worked on 16-bit halves, in the same order of reads and writes as the original, so the memory
ends up the same. One surprise kept: after subtracting, `BigNumberQuotientDigit` checks the top word as it was *before* the
subtraction to decide whether to drop zero words.

Checked: these do not run in the replays. A test-only plugin made 30,000 random calls of all 27 (big numbers built from digits,
multiplied, shifted, subtracted, divided; numbers read from random texts in many bases, with signs, `0x`, overflow; doubles read
from random decimal texts): a running hash of every answer and every big number made was the same with the swaps on and with
them skipped (`TF_DECOMP_SKIP`), and `TF_DECOMP_VERIFY` found no difference in the 13 that declare what they write.

## Graphics list setters ([gu.cpp](gu.cpp), [gu.h](gu.h))

The engine draws by writing commands for the PSP's graphics chip into a display list. The current graphics context (a pointer
at `0x088EF5E8`) holds the list's write position at +8; each command is one 32-bit word, the command number in the top byte and
the value in the low 24 bits (a float is sent as its top 24 bits). These functions each set one piece of state.

| Address | Swap | What it does |
|---|---|---|
| `08805FA0`, `08806070`, `08806158`, `08806224` | `DrawArray`, `DrawArrayN`, `DrawBezier`, `DrawSpline` | the vertex format, index and vertex addresses (each only when not zero), then the drawing command (once, or several times); then the list is handed on (`UpdateListEnd`, still generated) |
| `08805EC4` | `BeginObject` | the same set-up and a bounding-box command, then two words left free and pushed on the context's object stack (filled in when the object ends) |
| `08806378` | `CopyImage` | a block copy in video memory (source, destination, positions, size); nothing is sent when either x plus the width reaches 1024 |
| `08806300`, `0880631C` | `SetSpriteSize`, `DrawSprite` | four values kept for sprites; a sprite through the context function, then the list handed on |
| `088064BC`, `088065B8`, `08806E08` | `Viewport`, `Offset`, `PixelMask` | the viewport (half the size as the scale, y flipped, and the centre); the screen offset in 1/16 pixels; the colour and alpha bits not written |
| `0880661C`, `088066B4`, `08806688` | `Ambient`, `AmbientColor`, `Color` | the scene's ambient light; the material's ambient colour; the current colour (material setting 7) |
| `088067BC`, `088067E4`, `08806850` | `LightMode`, `LightAtt`, `LightSpot` | lighting: one colour or a separate specular one; a light's attenuation; a spot light's exponent, cut-off and direction |
| `0880695C`, `08806988`, `088069C8`, `088069F0`, `08806A1C` | `TextureFilter`, `TextureFunc`, `TextureEnvColor`, `TextureWrap`, `TextureLevelMode` | texture filtering, how the texture mixes with the colour (kept in the context), its blend colour, wrapping, mipmap mode and bias (held to -128..127) |
| `08806A74`, `08806AC4`, `08806B1C`, `08806B9C` | `TextureMapMode`, `TextureProjMapMode`, `TextureImage`, `TextureOffset` | texture mapping (kept in the context); one mipmap level's picture (sizes as powers of two) and a flush; the texture offset |
| `08806AFC`, `08806BE0`, `08806C00` | `TextureSync`, `TextureFlush`, `TextureSlope` | one-word texture commands |
| `08806C2C`, `08806C68` | `ClutMode`, `ClutLoad` | a colour palette's format and loading it |
| `08806CB8` | `Fog` | fog colour, far distance and 1 / (far - near) (0 when they are equal) |
| `08806D3C`, `08806D84`, `08806DC0`, `08806DE4`, `08806E84`, `08806EE0` | `ColorFunc`, `AlphaFunc`, `DepthFunc`, `DepthMask`, `StencilFunc`, `StencilOp` | the colour, alpha, depth and stencil tests |
| `08806EB8`, `08806F14` | `LogicalOp`, `BlendFunc` | the logic operation; blending (with its two fixed colours) |
| `08806F6C`, `08807034` | `BoneMatrix`, `MorphWeight` | a bone's 4x3 matrix; a morph weight (each after a 0xFF000000 word, as in the game) |
| `08806460`, `08806474`, `08806484` | `SetColorMaskValue`, `SetParam4C`, `SetParam50` | values kept in the context for later commands |
| `08806494`, `08806564`, `08806590`, `088065F4`, `0880665C`, `088066F4`, `08806730`, `08806758`, `08806780`, `088068EC`, `08806920`, `08806E48` | `SetParam494`, `DepthRange`, `DepthOffset`, `PatchPrimitive`, `Material`, `ModelColor`, `FrontFace`, `ShadeModel`, `Light`, `LightColor`, `TextureMode`, `Scissor` | wrappers: the same function taking the context, given the current one (most are in [gu_context.cpp](gu_context.cpp)) |

Many of these leave a value in `r2` that callers do not use (the new write position, the command word, or a part of one);
each swap leaves the same value, so the registers match the original exactly.

Checked: the two long replays (3848 and 4000 frames) reach 10 of them (the start-up set-up: viewport, offset, scissor, depth,
front face and the context values), with `TF_DECOMP_VERIFY` clean. A test-only plugin pointed the current context at a scratch one
and made 40,000 random calls of all 57: a running hash of `r2`, the context block and every list word written was the same with
the swaps on and skipped (`TF_DECOMP_SKIP`), and `TF_DECOMP_VERIFY` was clean.

## Graphics library: context functions, start-up, callbacks ([gu_context.cpp](gu_context.cpp), [gu.h](gu.h))

The library keeps a state block at `0x088EF5A0` (+12 set when the list is not drawn straight by the chip, +24 the chip's list
id, +72 the current context pointer) and five contexts of 252 bytes from `0x088EF5EC`.

| Address | Swap | What it does |
|---|---|---|
| `08807070` | `CtxSignal` | a signal command (behaviour 1, 2 or 3, a 16-bit value) and an end; 3 also ends the frame |
| `08807B18`, `08807BC0` | `CtxDepthRange`, `CtxDepthOffset` | the depth range and offset (both kept in the context) as the viewport's z scale and centre and the smaller / larger depth |
| `08807C6C` | `CtxPatchPrimitive` | what curved surfaces are cut into (points, lines or triangles) |
| `08807CDC`, `08807D40` | `CtxModelColor`, `CtxMaterial` | the model's glow, ambient, diffuse and specular colours; the material colours named by a mask (1 ambient, 2 diffuse, 4 specular) |
| `08807DD0`, `08808058` | `CtxFrontFace`, `CtxShadeModel` | which way round faces the camera; flat or smooth shading |
| `08807DFC` | `CtxLight` | a light's position and kind |
| `08807E90`, `08807EE4`, `08807F38`, `08807F50` | `CtxLightColor` and the three pieces its jump table enters | one or two of a light's colours (1 ambient, 2 diffuse, 3 both, 4 specular, 6 diffuse and specular) |
| `08807F94` | `CtxTextureMode` | texture mode and pixel format, then a texture flush |
| `08807FD8` | `CtxScissor` | the scissor rectangle (kept as corners), sent only while the scissor is on |
| `08808130` | `InitContexts` | the start: the state block and the five contexts set to their defaults (a 480 x 272 screen) |
| `0880823C` | `UpdateListEnd` | after a draw: when the chip draws the list as it is written and no object is open, tells it how far the list goes (`sceGeListUpdateStallAddr`) |
| `08808084`, `08808100` | `SignalHandler`, `FinishHandler` | the chip's callbacks: a signal id kept in a ring of 16, the game's callback called and the event flag set; the finish callback |
| `088086F0`, `0880874C`, `08808760`, `0880877C` | `DebugOpen`, `DebugToggle`, `DebugSetDisplay`, `DebugSetDraw` | the debug text screen: open it (video memory address; its flush, toggle and two settings functions become the display hooks), show / hide it, its display and drawing settings |
| `08808790` | `SetVblankHandler` | installs and turns on a vertical-blank handler, or removes it |

Checked: a test-only plugin made 30,000 random calls of all 24 on a scratch context and scratch callback blocks (the game's own
state, debug settings and display hooks saved and put back): a running hash of `r2`, the context, the list and every other
place they write was the same with the swaps on and skipped, and `TF_DECOMP_VERIFY` was clean. Not covered by direct calls:
`UpdateListEnd` telling the chip (it would send the scratch list; it runs on every draw in the replays),
`SetVblankHandler` installing a handler (only removing one was called), and the signal and finish callbacks calling a game
callback.

## Graphics library: current-context setters, buffers, states, callbacks ([gu_state.cpp](gu_state.cpp), [gu.h](gu.h))

| Address | Swap | What it does |
|---|---|---|
| `08805690`, `088056BC`, `088056E4`, `08805710` | `PatchDivide`, `ColorMaterial`, `SpecularPower`, `TextureScale` | how finely curves are cut; which material colours follow the vertex colour; specular sharpness; texture scale |
| `08805754` | `SetDisplayHooks` | installs four display hooks (flush, toggle, display settings, drawing settings) and calls the last two with the current settings |
| `088057C0` | `Term` | stops the library (event flag and chip callback removed) |
| `08805838`, `08805ACC` | `SyncAll`, `SendStallAddress` | wait until the chip has drawn everything; tell the chip how far the list goes |
| `08805854`, `088058FC` | `GetMemory`, `CheckList` | reserve space inside the list (a jump over it); how many bytes of the list are written |
| `08805960`, `08805998` | `Signal`, `SetCallback` | a signal in the current list; the game's signal (1) or finish (4) callback |
| `088059D4`, `088059F4` | `Break`, `Continue` | pause and resume the chip |
| `08805A10` | `SetStateWord16` | keeps a value in the state block (+16) |
| `08805AE8` | `Display` | screen on (shows the display buffer) or off |
| `08805B54`, `08805BC8`, `08805C84`, `08805CD4` | `DrawBufferAll`, `DrawBuffer`, `DrawBufferList`, `DepthBuffer` | the draw / display / depth buffers |
| `08805D28`, `08805D80`, `08805DDC`, `08805E68`, `08805E8C` | `Enable`, `Disable`, `SetStatus`, `GetStatus`, `GetAllStatus` | turn a drawing state on or off (kept as bits) and read it back |
| `08805E98` | `SetMatrix` | a matrix on the current context |

`Enable`, `Disable`, `SetMatrix` and `SetDisplayHooks` load `0x088F0000` into `r2` before calling on; the switch they call
leaves `r2` alone for states 22 and up (and the matrix call for kinds above 3), so the swaps leave the same.

Checked: a test-only plugin made 30,000 random calls of 24 of them (the current context pointed at a scratch one, the
chip never told about the scratch list, the game's own state put back after every call): a hash of `r2` and everything
written, kept per function, was the same with the swaps on and skipped, and `TF_DECOMP_VERIFY` was clean, as it was in
two long replays. Not covered by direct calls: `Break` and `Continue` (they would pause the real chip; not reached in the
replays), `Term` stopping the library (only the "not started" answer), and the float setters with varied values (they ran
with the floats the game had in its registers).

## Graphics library: frame steps ([gu_frame.cpp](gu_frame.cpp), [gu.h](gu.h))

| Address | Swap | What it does |
|---|---|---|
| `08804F54` | `WaitSignal` | waits until the chip has passed a signal id (looks in the ring of the last 16, else waits on the event flag) |
| `08805008` | `CallList` | calls another list: a call command, or in call mode 1 (state +16, set by `SetStateWord16`) a "call" signal and an end |
| `088050BC` | `SendList` | hands a list to the chip, at the end or the head of its queue; keeps the chip's id for it (state +28) |
| `08805160` | `DisplayBuffers` | the display settings (format, size, display buffer, width), the display mode, and the buffer shown while the screen is on |
| `0880523C` | `SwapBuffers` | the frame's end: draw and display buffers trade places; the display hooks are called around it |
| `08805304` | `DrawBufferSet` | the draw buffer (commands, every context, the kept settings); a depth buffer is placed after it if none is set |
| `0880541C` | `SetAllStatus` | all 22 drawing states at once from a set of bits |
| `088054C8` | `SetDither` | the 4 x 4 dither pattern |
| `088055F4` | `EndObject` | closes the innermost object (its placeholder becomes a jump to here) |

Checked: a test-only plugin made 30,000 random calls of all but `SendList`: the hash of `r2` and everything written, per
function too, was the same with the swaps on and skipped and under `TF_DECOMP_VERIFY` (`WaitSignal` only with the id already
in the ring, so it never waited on the real flag). `SendList` would hand a real list to the chip, so it was checked in the
replay: all 15 screenshots of a full session were identical with the swaps on and skipped. Under `TF_DECOMP_VERIFY` its only
difference is the chip's list id one higher, because the original and the swap each send the list.

## Small one-line functions ([small.cpp](small.cpp), [small.h](small.h))

Functions whose whole body is one step, written with four macros: `ANSWER` (a fixed number, e.g. the region code 6 or the
system save size 0xFCA8), `NOTHING` (an empty step), `FIELD` (one word of the object given) and `STORE` (the second argument
into one field), plus `FloatAbs` and `SoundHandleRelease`. Each address and meaning is in the file's comments.

Checked: 10,000 random direct calls (on a scratch block of random words, with `r2` randomised before each call) gave the
same hash with the swaps on, skipped and under `TF_DECOMP_VERIFY`; a deliberate mistake changed it; a long replay with
verify was clean (13 reached). `FloatAbs` works on float registers, which the test cannot set or read: marked done.
