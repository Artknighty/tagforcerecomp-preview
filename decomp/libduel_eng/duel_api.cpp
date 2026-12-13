/* libduel_eng: the engine's exported getters and setters over duel-wide state and the two player records.
 * Other modules (duel manager, drawing, AI) call these through the module's export table. Written from the EU generated code;
 * the names follow what each function reads, cross-checked against the US decomp's export list (reference only). */
#include "../common/swap.h"
#include "duel_data.h"

#define MODULE "libduel_eng"

namespace {
using namespace duel_eng;

uint32_t slotAddress(uint32_t player, uint32_t zone) {
    return kFieldCardSlots + (player & 1u) * kPlayerRecordStride + zone * kFieldCardSlotStride;
}
void regions_Word(uint32_t address, Regions &out) { out.push_back({address, 4}); }

/* ---- duel-wide state ---- */

/* FUN_09f622d0(): address of the duel request buffer. */
void swap_GetDuelRequestBuffer(SwapCtx &x) { x.ret(kDuelRequestBuffer); }
SwapReg reg_GetDuelRequestBuffer({"libduel_eng.GetDuelRequestBuffer", MODULE, offsetOf(0x09F622D0), swap_GetDuelRequestBuffer, true});

/* FUN_09f622c4(): address of the two player records used by the duel. */
void swap_GetDuelPlayerRecords(SwapCtx &x) { x.ret(kDuelPlayerRecords); }
SwapReg reg_GetDuelPlayerRecords({"libduel_eng.GetDuelPlayerRecords", MODULE, offsetOf(0x09F622C4), swap_GetDuelPlayerRecords, true});

/* FUN_09f622dc(player): address of that player's 0x108-byte duel deck buffer. The original does not mask the index. */
void swap_GetPlayerDuelDeckBuffer(SwapCtx &x) {
    x.ret(kPlayerDuelDeckBuffers + x.arg(0) * kPlayerDuelDeckBufferStride);
}
SwapReg reg_GetPlayerDuelDeckBuffer({"libduel_eng.GetPlayerDuelDeckBuffer", MODULE, offsetOf(0x09F622DC), swap_GetPlayerDuelDeckBuffer, true});

/* FUN_09f623f4(index): read one 16-bit entry from the engine's unknown 0x3830 array. */
void swap_GetDuelUnknown3830Value(SwapCtx &x) {
    const uint32_t index = x.arg(0);
    x.ret(duelUnknown3830Entry(x, index).value);
}
SwapReg reg_GetDuelUnknown3830Value({"libduel_eng.GetDuelUnknown3830Value", MODULE, offsetOf(0x09F623F4), swap_GetDuelUnknown3830Value, true});

/* FUN_09f6240c(): read the duel setup word at offset 0x228; its meaning is not mapped. */
void swap_GetDuelSetupValue228(SwapCtx &x) { x.ret(x.at<uint32_t>(kDuelSetupValue228)); }
SwapReg reg_GetDuelSetupValue228({"libduel_eng.GetDuelSetupValue228", MODULE, offsetOf(0x09F6240C), swap_GetDuelSetupValue228, true});

/* FUN_09f62600(): whose turn it is (0 or 1). */
void swap_GetTurnPlayer(SwapCtx &x) { x.ret(x.at<uint32_t>(kDuelTurnPlayer)); }
SwapReg reg_GetTurnPlayer({"libduel_eng.GetTurnPlayer", MODULE, offsetOf(0x09F62600), swap_GetTurnPlayer, true});

/* FUN_09f6260c(): the current phase number. */
void swap_GetPhase(SwapCtx &x) { x.ret(x.at<uint32_t>(kDuelPhase)); }
SwapReg reg_GetPhase({"libduel_eng.GetPhase", MODULE, offsetOf(0x09F6260C), swap_GetPhase, true});

/* FUN_09f62618(): true in either Main Phase. */
void swap_IsMainPhase(SwapCtx &x) {
    const int32_t phase = x.at<int32_t>(kDuelPhase);
    x.ret(phase == kPhaseMain1 || phase == kPhaseMain2 ? 1u : 0u);
}
SwapReg reg_IsMainPhase({"libduel_eng.IsMainPhase", MODULE, offsetOf(0x09F62618), swap_IsMainPhase, true});

/* FUN_09f62644(): the turn number, counting from 0. */
void swap_GetTurnNumber(SwapCtx &x) { x.ret(x.at<uint32_t>(kDuelTurnNumber)); }
SwapReg reg_GetTurnNumber({"libduel_eng.GetTurnNumber", MODULE, offsetOf(0x09F62644), swap_GetTurnNumber, true});

/* FUN_09f62650(): true when global 7D478 is 3. */
void swap_IsGlobal7D478State3(SwapCtx &x) { x.ret(x.at<uint32_t>(kDuelGlobal7D478) == 3 ? 1u : 0u); }
SwapReg reg_IsGlobal7D478State3({"libduel_eng.IsGlobal7D478State3", MODULE, offsetOf(0x09F62650), swap_IsGlobal7D478State3, true});

/* FUN_09f62664(): global 7D47C. */
void swap_GetGlobal7D47C(SwapCtx &x) { x.ret(x.at<uint32_t>(kDuelGlobal7D47C)); }
SwapReg reg_GetGlobal7D47C({"libduel_eng.GetGlobal7D47C", MODULE, offsetOf(0x09F62664), swap_GetGlobal7D47C, true});

/* FUN_09f62670(value) / FUN_09f6267c(): store and read global 77880. */
void swap_SetGlobal77880(SwapCtx &x) { x.at<uint32_t>(kDuelGlobal77880) = x.arg(0); }
SwapReg reg_SetGlobal77880({"libduel_eng.SetGlobal77880", MODULE, offsetOf(0x09F62670), swap_SetGlobal77880, false,
    [](SwapCtx &, Regions &out) { regions_Word(kDuelGlobal77880, out); }});
void swap_GetGlobal77880(SwapCtx &x) { x.ret(x.at<uint32_t>(kDuelGlobal77880)); }
SwapReg reg_GetGlobal77880({"libduel_eng.GetGlobal77880", MODULE, offsetOf(0x09F6267C), swap_GetGlobal77880, true});

/* ---- which player is local, and who controls each side ---- */

/* FUN_09f62688(player) / FUN_09f62694(): store and read the local (bottom-screen) player. */
void swap_SetLocalPlayer(SwapCtx &x) { x.at<uint32_t>(kLocalPlayer) = x.arg(0); }
SwapReg reg_SetLocalPlayer({"libduel_eng.SetLocalPlayer", MODULE, offsetOf(0x09F62688), swap_SetLocalPlayer, false,
    [](SwapCtx &, Regions &out) { regions_Word(kLocalPlayer, out); }});
void swap_GetLocalPlayer(SwapCtx &x) { x.ret(x.at<uint32_t>(kLocalPlayer)); }
SwapReg reg_GetLocalPlayer({"libduel_eng.GetLocalPlayer", MODULE, offsetOf(0x09F62694), swap_GetLocalPlayer, true});

/* FUN_09f626a0(): the local player's opponent (the stored value with bit 0 flipped). */
void swap_GetLocalOpponent(SwapCtx &x) { x.ret(x.at<uint32_t>(kLocalPlayer) ^ 1u); }
SwapReg reg_GetLocalOpponent({"libduel_eng.GetLocalOpponent", MODULE, offsetOf(0x09F626A0), swap_GetLocalOpponent, true});

/* FUN_09f626b0(player) / FUN_09f626c4(player): is this the local player / the local player's opponent. */
void swap_IsLocalPlayer(SwapCtx &x) { x.ret(x.arg(0) == x.at<uint32_t>(kLocalPlayer) ? 1u : 0u); }
SwapReg reg_IsLocalPlayer({"libduel_eng.IsLocalPlayer", MODULE, offsetOf(0x09F626B0), swap_IsLocalPlayer, true});
void swap_IsLocalOpponent(SwapCtx &x) { x.ret(x.arg(0) == (x.at<uint32_t>(kLocalPlayer) ^ 1u) ? 1u : 0u); }
SwapReg reg_IsLocalOpponent({"libduel_eng.IsLocalOpponent", MODULE, offsetOf(0x09F626C4), swap_IsLocalOpponent, true});

/* FUN_09f626dc(player, type): store a player's control type. The original does not mask the player index. */
void swap_SetPlayerControlType(SwapCtx &x) { x.at<uint32_t>(kPlayerControlTypes + x.arg(0) * 4u) = x.arg(1); }
SwapReg reg_SetPlayerControlType({"libduel_eng.SetPlayerControlType", MODULE, offsetOf(0x09F626DC), swap_SetPlayerControlType, false,
    [](SwapCtx &x, Regions &out) { regions_Word(kPlayerControlTypes + x.arg(0) * 4u, out); }});

/* FUN_09f626f4 / 09f62714 / 09f62734(player): does this player have control type 0 / 1 (CPU) / 2. */
uint32_t controlTypeIs(SwapCtx &x, uint32_t type) { return x.at<uint32_t>(kPlayerControlTypes + x.arg(0) * 4u) == type ? 1u : 0u; }
void swap_IsHumanControlled(SwapCtx &x) { x.ret(controlTypeIs(x, 0)); }
SwapReg reg_IsHumanControlled({"libduel_eng.IsHumanControlled", MODULE, offsetOf(0x09F626F4), swap_IsHumanControlled, true});
void swap_IsCpuControlled(SwapCtx &x) { x.ret(controlTypeIs(x, 1)); }
SwapReg reg_IsCpuControlled({"libduel_eng.IsCpuControlled", MODULE, offsetOf(0x09F62714), swap_IsCpuControlled, true});
void swap_IsControlType2(SwapCtx &x) { x.ret(controlTypeIs(x, 2)); }
SwapReg reg_IsControlType2({"libduel_eng.IsControlType2", MODULE, offsetOf(0x09F62734), swap_IsControlType2, true});

/* FUN_09f62754(): does player 0 have control type 3. */
void swap_IsPlayer0ControlType3(SwapCtx &x) { x.ret(x.at<uint32_t>(kPlayerControlTypes) == 3 ? 1u : 0u); }
SwapReg reg_IsPlayer0ControlType3({"libduel_eng.IsPlayer0ControlType3", MODULE, offsetOf(0x09F62754), swap_IsPlayer0ControlType3, true});

/* ---- player records ---- */

/* FUN_09f627b0(player) / FUN_09f627d4(player, lp): read and write a player's Life Points. */
void swap_GetLifePoints(SwapCtx &x) { x.ret(x.at<uint32_t>(playerRecord(x.arg(0)) + kRecordLifePoints)); }
SwapReg reg_GetLifePoints({"libduel_eng.GetLifePoints", MODULE, offsetOf(0x09F627B0), swap_GetLifePoints, true});
void swap_SetLifePoints(SwapCtx &x) { x.at<uint32_t>(playerRecord(x.arg(0)) + kRecordLifePoints) = x.arg(1); }
SwapReg reg_SetLifePoints({"libduel_eng.SetLifePoints", MODULE, offsetOf(0x09F627D4), swap_SetLifePoints, false,
    [](SwapCtx &x, Regions &out) { regions_Word(playerRecord(x.arg(0)) + kRecordLifePoints, out); }});

/* FUN_09f627f8(index): card id of an entry in the 4-byte list at 7BC58. */
void swap_GetListedCardId(SwapCtx &x) { x.ret(x.at<uint16_t>(kCardIdList + x.arg(0) * 4u) & 0x1FFFu); }
SwapReg reg_GetListedCardId({"libduel_eng.GetListedCardId", MODULE, offsetOf(0x09F627F8), swap_GetListedCardId, true});

/* FUN_09f6297c / 09f629a0 / 09f629e8 / 09f629c4 / 09f62a0c(player): a player's card counts. */
#define COUNT_GETTER(Name, address, offset)                                                                         \
    void swap_##Name(SwapCtx &x) { x.ret(x.at<uint32_t>(playerRecord(x.arg(0)) + offset)); }                       \
    SwapReg reg_##Name({"libduel_eng." #Name, MODULE, offsetOf(address), swap_##Name, true});
COUNT_GETTER(GetHandCount, 0x09F6297C, kRecordHandCount)
COUNT_GETTER(GetDeckCount, 0x09F629A0, kRecordDeckCount)
COUNT_GETTER(GetGraveyardCount, 0x09F629E8, kRecordGraveyardCount)
COUNT_GETTER(GetExtraDeckCount, 0x09F629C4, kRecordExtraDeckCount)
COUNT_GETTER(GetCount1C, 0x09F62A0C, kRecordCount1C)
#undef COUNT_GETTER

/* ---- one field zone (player, zone) ---- */

/* FUN_09f62a30(player, zone): the card id in a zone. */
void swap_GetZoneCardId(SwapCtx &x) { x.ret(x.at<uint16_t>(slotAddress(x.arg(0), x.arg(1))) & 0x1FFFu); }
SwapReg reg_GetZoneCardId({"libduel_eng.GetZoneCardId", MODULE, offsetOf(0x09F62A30), swap_GetZoneCardId, true});

/* FUN_09f62ab8(player, zone): the zone's face-up halfword (1 when face up). */
void swap_GetZoneFaceUp(SwapCtx &x) { x.ret(x.at<uint16_t>(slotAddress(x.arg(0), x.arg(1)) + kSlotFaceUp)); }
SwapReg reg_GetZoneFaceUp({"libduel_eng.GetZoneFaceUp", MODULE, offsetOf(0x09F62AB8), swap_GetZoneFaceUp, true});

/* FUN_09f62aec(player, zone): the zone's position halfword (1 in defence). */
void swap_GetZoneDefense(SwapCtx &x) { x.ret(x.at<uint16_t>(slotAddress(x.arg(0), x.arg(1)) + kSlotDefense)); }
SwapReg reg_GetZoneDefense({"libduel_eng.GetZoneDefense", MODULE, offsetOf(0x09F62AEC), swap_GetZoneDefense, true});

/* FUN_09f62b20(player, zone): bit 5 of the zone's state flags. */
void swap_GetZoneStateBit5(SwapCtx &x) { x.ret((x.at<uint32_t>(slotAddress(x.arg(0), x.arg(1)) + kSlotStateFlags) >> 5) & 1u); }
SwapReg reg_GetZoneStateBit5({"libduel_eng.GetZoneStateBit5", MODULE, offsetOf(0x09F62B20), swap_GetZoneStateBit5, true});

/* FUN_09f62b58(player, zone): the zone's word at +0x0C. */
void swap_GetZoneLink(SwapCtx &x) { x.ret(x.at<uint32_t>(slotAddress(x.arg(0), x.arg(1)) + kSlotLink)); }
SwapReg reg_GetZoneLink({"libduel_eng.GetZoneLink", MODULE, offsetOf(0x09F62B58), swap_GetZoneLink, true});

/* FUN_09f62c38(): the address of the chain records. */
void swap_GetChainRecords(SwapCtx &x) { x.ret(kChainRecords); }
SwapReg reg_GetChainRecords({"libduel_eng.GetChainRecords", MODULE, offsetOf(0x09F62C38), swap_GetChainRecords, true});

}  // namespace
