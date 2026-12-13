# libpassword: the Password Machine

The screen where the player types an 8-digit card password to get that card. It is the first entry of the Labo debug menu (`liblabo`). The module is `USRDIR/gmodule/libpassword.prx`, loaded at `0x08efca00`. Its pictures, keypad animations, digit tubes and texts are in `labo/password.ehp`.

All 33 functions of the module are C++ swaps here (`TF_DECOMP`, see `docs/DECOMP.md`). The game loads the module at `0x08efca00` (from the Labo test path) or at `0x091C4600` (in the story and beside the Labo menu); the swaps run in both copies, and every address of the module's own data goes through `here()` so it follows the copy that is running.

## How the screen runs

The host (the Labo menu) calls `Start` once, then `Step` once per logic frame until it returns non-zero, with `Draw` (export `PasswordDraw`) as the scene's draw callback. `Step` runs one scene from a table. The state is `PasswordState` (`password.h`), 0x1140 bytes at `0x09204080`.

| Scene | File | What happens |
|---|---|---|
| 0 loading | `screen.cpp` | `LoadStep` mounts `labo/password.ehp`, fetches the 17 resources (`GetResource`, `FindResource`) and the language's text table, then fades in |
| 1 welcome | `steps.cpp` | `Intro` types the welcome message while random keys flash; cross or circle shows it at once |
| 2 typing | `steps.cpp` | `Input`: the direction pad moves the cursor (rows wrap), confirm presses the key, square deletes, cancel asks to quit. With 8 digits typed, only enter, clear and back can be reached |
| 3 checking | `steps.cpp` | `Check`: "Analyzing password...", the tubes show the digits one by one, then the number is looked up |
| 4 found | `steps.cpp` | `Found`: the password and card name are typed, the picture rises, the card is unlocked, then "enter another?" |
| 5 not found | `steps.cpp` | `NotFound`: two messages, then "try again?" |
| 6 quit | `steps.cpp` | `Quit`: "quit?"; no goes back with the digits kept |
| 7 closing / 8 unload | `screen.cpp` | wait for the fade out; `Unload` frees the pictures and the sound scene in three steps, then `Step` returns 1 |

A card counts when its id is 4007..6957, `CardIsInGame` says yes, and it is not one of the six blocked ids in the module data (`IsLockedCard`, table at `0x08F0405C`).

`keypad.cpp` holds the keypad and tubes: `KeyAt`, `SelectKey`, `SetKeyAnimation`, `IsKeyAnimationDone`, `SetDigitGlyph`, `RefreshDigits` and `ResetKeypad`. `draw.cpp` holds the drawing: background, monitor shadow, message window (with its text cursor), keypad, tubes, the help line (`DrawCardHelp`) and the card picture (`DrawCardPicture`: drawn into video memory first, then as a sprite, or as 154 wavy lines while it rises).

Data tables are read from guest memory at their EU addresses (resource table `0x08F03F30`, pack name `0x08F04040`, language letters `0x08F04054`, blocked cards `0x08F0405C`, the two jump tables), not copied into the source.

## Testing notes

- The `0x091C4600` copy was checked the same way, hosted by the real Labo menu (a test mod opened scene 9; the Labo's Password Machine entry loads that copy): the same button script, shifted 162 frames, gives the same scene/step timeline with the swaps on and off, and the same 288,558 engine calls (used arguments and floats). Captures could not decide here: two runs of the same build already differ in about half of them (text smoothing next to the Labo).

- Normal play cannot open this screen in the recomp. It is a Labo sub-screen, and the recomp only has a translation of it at `0x08efca00`, where the Labo itself is loaded.
- A throwaway test mod (not in the repository) did this instead:
  - it sent the first scene switch out of the main menu (BOOT `0x08851788`, from scene 13) to scene 9;
  - it gave the game `libpassword.prx` when it asked for `liblabo.prx`;
  - it hosted the screen the way the Labo does (`Start` once, then `Step` each frame, `PasswordDraw` as draw callback);
  - it logged every change of scene, step and cursor.
- One replay (title, Story Mode, then the screen to frame 7300) went through these steps:
  - the welcome typed out in full;
  - clear, back and square with nothing typed;
  - digits typed, then removed with back, square and clear;
  - cursor wrap in both directions;
  - the 8-digit cursor rules, and square on enter;
  - Blue-Eyes White Dragon (89631139) found, unlocked with a button, "added" text skipped, confirm;
  - welcome skipped;
  - a wrong password, with the check text skipped and the not-found help skipped, then confirm;
  - quit question skipped and answered no;
  - quit question typed out and answered yes, then closing and unload.
- All 33 functions ran.
- With the swaps on and with `TF_DECOMP_SKIP=libpassword`:
  - the logged scene/step/cursor timeline is identical (125 changes);
  - all 102 captures (every 50 frames) are byte-identical;
  - every engine call is the same: 288,631 calls, same order, same arguments the callee uses, same float registers;
  - every call between the module's own functions has the same arguments.
- The game logic of this screen runs every second frame, so a wait of n in the code lasts 2n frames of a replay.
- Not exercised:
  - the cancel answer of the found and not-found questions (it returns 1 like the quit "yes", which was exercised);
  - the failure paths of loading (a missing pack or picture) and `Unload` with no picture cache;
  - the default mode of `SetKeyAnimation` (mode values other than 0–3, which the module never passes);
  - the Japanese text settings in `Start`.
