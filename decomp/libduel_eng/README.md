# `libduel_eng`: duel rules and state

`libduel_eng` is loaded at `0x09E6B800` alongside `libduel_mgr` and `libduel_draw`. This module owns the duel's rules and mutable state; its field-card records live at `0x09F79D1C`, with one `0x14`-byte slot per zone and player records `0xFAC` bytes apart.

## Current C++ swaps

| C++ name | Original | Purpose |
|---|---:|---|
| `ReadCardSlotFlag9` | `FUN_09f49ca0` | Reads bit 9 from the selected field-card slot's state word. The meaning of this bit is still unknown. |
| `FindCardEffectEntry` | `FUN_09f462c8` | Walks an indexed effect list and returns the matching entry when its kind is 0–5. |
| `FindCardEffectEntryOfKind` | `FUN_09f4631c` | The same search, restricted to one kind. |
| `FindCardEffectEntryByValue` | `FUN_09f46378` | Finds kind 1/2 entries with no extra flags, optionally matching the 16-bit value. |
| `CountCardEffectEntries` | `FUN_09f4640c` | Counts entries of kind 0–5 with a given effect code. |
| `CountCardEffectEntriesByValue` | `FUN_09f464b4` | Counts entries by effect code and 16-bit value. |
| `HasFieldCardEffect` | `FUN_09f465c0` | Tests whether a field-card slot has an effect code. |
| `HasFieldCardEffectWithValue` | `FUN_09f4670c` | Tests for a kind 0–5 entry with the effect code and value. |
| `HasFieldCardEffectOfKind` | `FUN_09f4679c` | Tests for an effect code in one exact kind. |
| `HasFieldCardEffectKind1Or2` | `FUN_09f467f0` | Tests for a kind 1/2 entry with no extra flags, regardless of value. |
| `HasFieldCardEffectKind1Or2WithValue` | `FUN_09f46844` | Tests for a kind 1/2 entry with no extra flags and a matching value. |
| `GetFieldCardEffectValue` | `FUN_09f46898` | Looks up an effect code on a player's field-card slot and returns its 16-bit value, or `-1` when absent. |
| `IsCardNameRestricted` | `FUN_09f4faec` | Checks active field slots for card `0x1368`, compares card ids through `CardIdsEquivalent`, and tests the restriction's effect value. |
| `GetEffectiveFieldCardId` | `libduel_eng_EA6BA0BA` | Resolves the card id after the duel's identity-changing field effects and restriction checks. |
| `CardHasAttribute` | `FUN_09f49e18` | Compares a card's attribute, read through the `CardAttribute` ehsys import, with a requested code; preserves the original a1 register value across the import call. |
| `IsActiveFieldCardWithId` | `FUN_09f4c238` | Matches an effective card id, applies the field-slot eligibility mask, then checks the per-slot suppression bit. |
| `IsFieldCardTargetSelectable` | `FUN_09f4c338` | Checks the slot's +0x08 value and requires bit 1 in its state word to be clear; target-selection callers use it as an eligibility test. |
| `IsFieldCardCategoryInEffectSet` | `FUN_09f49cd8` | Uses flag 9 for three special card ids; otherwise asks the engine whether the card category belongs to its effect-capable set. |
| `CountActiveFieldCardsWithId` | `FUN_09f4c704` | Counts active matching card ids in the appropriate monster, spell/trap, or field-spell zones. |
| `CountOtherActiveFieldCardsWithId` | `FUN_09f4c490` | Counts active matches for one player while excluding one zone; field spells retain the original special case. |
| `CountActiveCardIdOnAllowedSides` | `FUN_09f4c984` | Counts across both sides or applies the two exclusion bits to count only allowed sides. |
| `IsDuelTargetAllowed` | `libduel_eng_331C6B94` | Checks continuous-effect and target-restriction records before allowing a monster or spell/trap zone as a target. |
| `CanSelectFieldZone` | `FUN_09f4e2c4` | Requires an empty zone, no occupied target override there, and approval from `IsDuelTargetAllowed`. |
| `FirstSelectableMonsterZone` | `FUN_09f4e500` | Returns the first monster zone from the game's priority table that can be selected, or `-1`. |
| `CountAvailableMonsterZones` | `FUN_09f4e3b0` | Counts selectable monster zones, capped by card `0x16DF`'s total-field-card limit when active. |
| `CopyGuestWord` | `FUN_09f49e44` | Copies one 32-bit word between guest addresses (33 callers). |
| `GuestWordsEqual` | `FUN_09f49e64` | True when two guest words are equal. |
| `PlayerStateBit1` | `FUN_09f55cdc` | Bit 1 of the word at +0x11C of a player's record. |
| `IsGlobal7D4A8State6` | `FUN_09eaa4f4` | True when engine global `0x09F7D4A8` is 6 (meaning not mapped yet). |
| `IsGlobal7D4C8SetAndState11` | `FUN_09e9c844` | True when `0x09F7D4C8` is non-zero and `0x09F7D4D0` is 11 (104 callers). |
| `IsRecordBitDiffersAndState5` | `FUN_09e76edc` | Compares bit 0 of a record's byte +2 with `0x09F7D460`, then tests `0x09F7D46C == 5`. |
| `CurrentListItemAddress` / `IsCursorAtListEnd` | `FUN_09f62cd4` / `FUN_09f62d18` | Cursor helpers over the list at `0x09F7E00C` with counter `0x09F7E008`. |
| `SaveMonsterZones` / `RestoreMonsterZones` | `FUN_09e75994` / `FUN_09e759d8` | Copy both players' five monster slots (100 bytes each) to and from a buffer. |

### Exported getters and setters (`duel_api.cpp`)

The engine's export table hands these small accessors to the manager, drawing and AI modules. Each reads or writes one duel-wide word or one field of a player record.

| C++ name | Original | Purpose |
|---|---:|---|
| `GetDuelRequestBuffer` | `FUN_09f622d0` | Returns the address of the duel request buffer used by the networking path. |
| `GetDuelPlayerRecords` | `FUN_09f622c4` | Returns the base address of the two duel player records. |
| `GetPlayerDuelDeckBuffer` | `FUN_09f622dc` | Returns the selected player's `0x108`-byte duel deck buffer address; the original does not mask the player index. |
| `GetDuelUnknown3830Value` | `FUN_09f623f4` | Reads a 16-bit entry from the array at `0x09F7D51C` using the argument as an index; the data's meaning is not mapped. |
| `GetDuelSetupValue228` | `FUN_09f6240c` | Reads the 32-bit word at setup-data offset `0x228` (`0x09F77AA8`); its meaning is not mapped. |
| `GetTurnPlayer` / `GetPhase` / `GetTurnNumber` | `FUN_09f62600` / `FUN_09f6260c` / `FUN_09f62644` | Whose turn, the phase number, the turn counter (from 0). |
| `IsMainPhase` | `FUN_09f62618` | True in phase 2 or 4 (Main 1 / Main 2). |
| `IsGlobal7D478State3` / `GetGlobal7D47C` | `FUN_09f62650` / `FUN_09f62664` | Two duel-wide words whose meaning is not mapped yet. |
| `SetGlobal77880` / `GetGlobal77880` | `FUN_09f62670` / `FUN_09f6267c` | Store/read `0x09F77880` (random seed or setup mode: not settled). |
| `SetLocalPlayer` / `GetLocalPlayer` / `GetLocalOpponent` | `FUN_09f62688` / `FUN_09f62694` / `FUN_09f626a0` | The player shown at the bottom, and the other one. |
| `IsLocalPlayer` / `IsLocalOpponent` | `FUN_09f626b0` / `FUN_09f626c4` | Compare a player with the local player / its opponent. |
| `SetPlayerControlType` | `FUN_09f626dc` | Store a player's controller (the index is not masked, as in the original). |
| `IsHumanControlled` / `IsCpuControlled` / `IsControlType2` / `IsPlayer0ControlType3` | `FUN_09f626f4` / `FUN_09f62714` / `FUN_09f62734` / `FUN_09f62754` | Test a player's controller (0, 1 = CPU, 2; player 0 for 3). |
| `GetLifePoints` / `SetLifePoints` | `FUN_09f627b0` / `FUN_09f627d4` | A player's LP (record +0). |
| `GetHandCount` / `GetDeckCount` / `GetGraveyardCount` / `GetExtraDeckCount` / `GetCount1C` | `FUN_09f6297c` / `FUN_09f629a0` / `FUN_09f629e8` / `FUN_09f629c4` / `FUN_09f62a0c` | Card counts at record +0x0C/+0x10/+0x14/+0x18/+0x1C (+0x1C probably banished). |
| `GetListedCardId` | `FUN_09f627f8` | Card id of an entry in the 4-byte list at `0x09F7BC58`. |
| `GetZoneCardId` / `GetZoneFaceUp` / `GetZoneDefense` / `GetZoneStateBit5` / `GetZoneLink` | `FUN_09f62a30` / `FUN_09f62ab8` / `FUN_09f62aec` / `FUN_09f62b20` / `FUN_09f62b58` | A zone's card id, +0x08 face up, +0x06 defence, bit 5 of +0x10, word +0x0C. |
| `GetChainRecords` | `FUN_09f62c38` | Returns the address `0x09F781E0`. |

Verified 2026-12-13 on the recorded duel `sessao_20261212_204023` (frames 0-7,800, with the mods it was recorded with): `TF_DECOMP_VERIFY=1 TF_DECOMP_VERIFY_ONLY=libduel_eng.` reported no mismatch, and the captures at every 1,000 frames were byte-identical with and without this file's swaps. Reached by that duel: 19 of the 32 (turn player, phase, turn number, LP get/set, the hand/deck/Graveyard/Extra Deck counts, listed card id, local player get/set/opponent, `IsLocalPlayer`, `IsHumanControlled`, `SetPlayerControlType`, `SetGlobal77880`, `GetZoneDefense`, `GetChainRecords`). Not reached yet: `IsMainPhase`, `IsGlobal7D478State3`, `GetGlobal7D47C`, `GetGlobal77880`, `IsLocalOpponent`, `IsCpuControlled`, `IsControlType2`, `IsPlayer0ControlType3`, `GetCount1C`, `GetZoneCardId`, `GetZoneFaceUp`, `GetZoneStateBit5`, `GetZoneLink`.

`GetDuelPlayerRecords` (`FUN_09f622c4`) was added later. Replaying that session did not call it, so this swap remains unverified.

`GetPlayerDuelDeckBuffer` (`FUN_09f622dc`) was added later. A replay through frame 20,000 remained on the Normal Duel versus screen and did not call it, so this swap remains unverified.

`GetDuelSetupValue228` (`FUN_09f6240c`) was added later and has not been reached by a runtime replay, so this swap remains unverified.

`GetDuelUnknown3830Value` (`FUN_09f623f4`) was added later and has not been reached by a runtime replay, so this swap remains unverified.

Written from the EU generated code. The names were cross-checked against the US decompilation's export names (thiago-cipitelli/tagforce-decomp, GPL-3.0), used as a reference only: no code was taken from it.

`duel_data.h` names the known parts of a field-card slot and leaves the rest as `unknownNN`. Effect entries are 8-byte linked-list nodes at `0x09F7C458`, indexed by 16-bit ids; 0 terminates the list. Extend the structures only when the generated code and observed duel state support the field's meaning.

## Coverage

The full recorded Free Duel against Jaden is `sessao_20261012_213918` (50,807 frames; the duel ends at frame 49,909). It exercises the manager, drawing and engine modules together. Function tracing of `libduel_eng` was split to fit the Windows environment-variable limit; the first half completed, while tracing the hottest second-half addresses timed out at frame 19,445. Use the recorded input session as the Oracle, and avoid assuming that partial traces cover the whole duel.

All 25 registered swaps were exercised by this duel. The field/effect queries and restriction check passed `TF_DECOMP_VERIFY=1` through frame 12,000; `GetEffectiveFieldCardId` through frame 5,000; `CardHasAttribute` through frame 12,000; and field-card eligibility/category/count, target, zone and monster-availability queries through frames 6,000 or 12,000. No verify run reported a mismatch. Incremental full-session comparisons kept all 13 captures identical: first with the then-current `libduel_eng` batch skipped, then with each later swap isolated against its generated body. `CountCardEffectEntriesOfKind` exists in the effect-list format but was not called by this session and has not been swapped.

## Builds

The swaps compile into every build (`decomp/libduel_eng/*.cpp`, glob in `tools/build.sh`), including the single build `gen/pkg/TagForceRecomp/TagForceRecomp.exe`; `sh tools/build.sh` also refreshes `TagForceRecomp_bg.exe` next to it, the executable replays use.

The module is not complete: all functions without a C++ swap still run as generated code.

## Latest verification (2026-10-23)

A complete CPU-vs-CPU Free Duel (`python tools/test/tf.py duelo --auto --fim --lento`) with `TF_DECOMP_VERIFY=1 TF_DECOMP_VERIFY_ONLY=libduel_eng.` ran to the end with no mismatch and no crash. `CopyGuestWord`, `GuestWordsEqual`, `PlayerStateBit1`, `IsGlobal7D4A8State6`, `SaveMonsterZones` and `RestoreMonsterZones` were exercised. `IsGlobal7D4C8SetAndState11`, `IsRecordBitDiffersAndState5`, `CurrentListItemAddress` and `IsCursorAtListEnd` were not reached by that duel and stay unverified. Comparing end results of swaps-on and swaps-off duels is not valid in this setup: two swaps-off runs with the same seed ended differently.
