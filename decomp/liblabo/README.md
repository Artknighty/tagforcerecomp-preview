# liblabo: the Labo debug menu (scene 9)

A developer menu left in the game. Normal play never opens it. It is scene 9, and the module is `USRDIR/gmodule/liblabo.prx`, loaded at `0x08efca00`. The screen is a plain list titled "Labo Debug Menu" with nine entries:

| Entry | What it opens | Module |
|---|---|---|
| Password Machine | the password screen | `libpassword` |
| Rental | the card picker | `libselect_card` |
| Card Convert Machine | the card converter | `libconv_machine` |
| Card Album | the card album | `libcardalbum` |
| List of Duelists | the character list | `libcharalist` |
| Duel Ranking | the statistics screen | `libduelrecord` |
| Forbidden/Limited Card List | the limited list | `liblimitlist` |
| Tutorial | the tutorial list | `libtutoriallist` |
| Japanese Only | the voice test (inside this module) | — |

All 13 functions of the module are C++ swaps here (`TF_DECOMP`, see `docs/DECOMP.md`).

## The menu (`menu.cpp`)

`ModuleStart` registers `Main` and `Exit` with the engine. `Main` sets the scene's draw callbacks, fades in and then runs one step per frame. The step lives in `LaboState` in the module data:

| Step | What happens |
|---|---|
| 0 | waits (a sub-screen module is loading) |
| 1 | the menu: up/down move the cursor (wrapping), circle fades out and closes, cross opens the entry |
| 2–9 | the entry's sub-screen: once its module is loaded (`OnModuleLoaded`), its start function runs, then its step function each frame until it returns non-zero; then the module is stopped and unloaded and the menu comes back |
| 10 | the voice test, until circle |
| 11 | waits for the fade out, clears the callbacks and leaves the scene |

Opening an entry queues its module file (`QueueLoad` kind 2) with `OnModuleLoaded` as the callback, waits for it, and starts it with one word, 1, as its argument. `Draw` calls the draw function the module's table holds for the step (the menu, the voice test, or nothing), or clears the screen to black.

## The voice test (`voicetest.cpp`)

There are four rows: character (0–82), variant (0–2), pack (0–2) and voice. The voice row has 0–143 values for story characters and 0–52 for the extra voice sets (character 50 and up). Up/down choose a row and left/right change its value. L jumps to the first value and R to the last. Cross plays the voice clip, triangle plays the character's music, and circle goes back.

- The sound id of a clip is computed from the character, the pack and the voice. A few variants have their own voice set.
- The music comes from a two-level table in the module data, with a formula for characters 41 and up.
- The screen shows the four values, the character's name and the line's text. Characters 2–40 use the game's own name for the character. Some variants and the extra sets have a name in the module.
- The line's text comes from two tables found in `labo/voicetest.ehp`.

## Testing notes

- In the EU release the menu cannot be reached and two parts of it cannot work:
  - **The debug text** (`PrintText`) reads the engine's text-conversion table. The game sets that table to empty at start, so in the recomp the first menu frame reads address 0 and the game crashes.
  - **`labo/voicetest.ehp` is not on the EU disc.** The voice test's file read retries forever.
- The recomp also has no load address for the sub-screen modules while the Labo is loaded, so entries 0–7 wait forever.
- To test, a throwaway mod (not in the repository):
  - redirected the title's switch to the duel (BOOT `0x08851788`, scene 13 → 6) to scene 9;
  - gave the converter a pass-through table, so English text draws;
  - skipped the missing file read.
- The replay drove the menu, the voice test (character, variant, pack and voice changes, L/R, music, clip), the return to the menu and the exit to the title.
- Through frame 2700, every engine drawing call (12,551 calls) has the same used arguments with the swaps on and off. Stack buffer addresses are the only exception. The voice test captures are byte-identical. The menu text's smoothing changes from run to run even with the same code, so the menu captures were not compared.
- `OnModuleLoaded` never runs in the recomp, because no sub-screen module can load. The mod called it directly with ids 0, −5 and 0x4321, and `TF_DECOMP_VERIFY` found no mismatch.
