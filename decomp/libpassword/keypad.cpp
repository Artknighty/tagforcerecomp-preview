/* libpassword swaps: the keypad and the eight digit tubes: which key sits where, the cursor, the key and tube animations, and the
 * list of cards the machine never gives out. */
#include "password.h"

using namespace libpassword;

/* FUN_08f00118(column, row): the key at a keypad position. Row 0 is the enter key, row 1 holds clear / 0 / back, rows 2..4 the
 * digits 1-9 (three per row). Another column of row 1 gives 255. */
static void swap_KeyAt(SwapCtx &x) {
    const uint32_t column = x.arg(0) & 0xFFFF, row = x.arg(1) & 0xFFFF;
    if (row == 0) { x.ret(kKeyEnter); return; }
    if (row == 1) {
        if (column == 2) x.ret(kKeyBack);
        else if (column == 1) x.ret(0);
        else if (column == 0) x.ret(kKeyClear);
        else x.ret(kNoKey);
        return;
    }
    x.ret((column + (row - 2) * 3 + 1) & 0xFF);
}
static SwapReg reg_KeyAt({"libpassword.KeyAt", MODULE, fn::KeyAt, swap_KeyAt, true});

/* FUN_08effe60(card): true for the six cards in the module's list that a password never unlocks */
static void swap_IsLockedCard(SwapCtx &x) {
    const int32_t card = (int32_t)(x.arg(0) & 0xFFFF);
    int32_t low = 0, high = kLockedCardCount - 1;
    while (low <= high) {
        const int32_t middle = (low + high) / 2;
        const int32_t value = x.at<uint16_t>(here(x, kLockedCards) + 2 * middle);
        if (value == card) { x.ret(1); return; }
        if (value < card) low = middle + 1; else high = middle - 1;
    }
    x.ret(0);
}
static SwapReg reg_IsLockedCard({"libpassword.IsLockedCard", MODULE, fn::IsLockedCard, swap_IsLockedCard, true});

/* FUN_08effec8(key, mode): plays a key's part of the keypad animation. Each key has 30 frames: mode 0 = highlighted loop (frames 1-15),
 * 1 = pressed (16-29), 2 = the single frame 1, 3 = the single frame 0 (unlit). With all eight digits typed, clear and back use the
 * frames 90 further on. Another mode uses whatever the caller left in two saved registers, like the original. */
static void swap_SetKeyAnimation(SwapCtx &x) {
    const uint32_t callerFirst = x.c->r[17], callerLast = x.c->r[16];
    const uint32_t key = x.arg(0) & 0xFFFF, mode = x.arg(1) & 0xFFFF;
    const uint32_t sprite = x.callLocal(fn::GetResource, kResKeypad);
    if (!sprite) return;   /* result 0 */
    uint32_t base = (key * 30) & 0xFFFF;
    if (digitCount(x) >= (uint32_t)kDigitCount && key - kKeyClear < 2) base = (base + 90) & 0xFFFF;
    uint32_t first, last;
    switch (mode) {
    case 0: first = base + 1; last = base + 15; break;
    case 1: first = base + 16; last = base + 29; break;
    case 2: first = last = base + 1; break;
    case 3: first = last = base; break;
    default: first = callerFirst; last = callerLast; break;
    }
    x.callNid(nid::SetSpriteFrame, sprite, first & 0xFFFF, (last & 0xFFFF) + 1);
}
static void regions_None(SwapCtx &, Regions &) {}
static SwapReg reg_SetKeyAnimation({"libpassword.SetKeyAnimation", MODULE, fn::SetKeyAnimation, swap_SetKeyAnimation, false, regions_None});

/* FUN_08efffe0: true once the keypad animation reached its last frame (also when the keypad is not loaded) */
static void swap_IsKeyAnimationDone(SwapCtx &x) {
    const uint32_t sprite = x.callLocal(fn::GetResource, kResKeypad);
    if (!sprite) { x.ret(1); return; }
    const int32_t frame = (int32_t)ehsys::GetSpriteFrameCount(x, sprite);
    GuestStack out(x, 16);
    ehsys::GetSpritePlayback(x, sprite, out.addr() + 4, out.addr());
    const int32_t end = (int32_t)x.at<uint32_t>(out.addr());
    x.ret(frame < end - 1 ? 0 : 1);
}
static SwapReg reg_IsKeyAnimationDone({"libpassword.IsKeyAnimationDone", MODULE, fn::IsKeyAnimationDone, swap_IsKeyAnimationDone, false, regions_None});

/* FUN_08f00054(slot, glyph): shows a picture in one of the eight digit tubes: 0-9, 10 = blank, 12 = the blinking input cursor,
 * 13 = the tube lighting up. Other glyphs change nothing. */
static void swap_SetDigitGlyph(SwapCtx &x) {
    const uint32_t slot = x.arg(0) & 0xFFFF, glyph = x.arg(1) & 0xFFFF;
    if ((int32_t)slot >= kDigitCount) return;   /* the result register keeps what it had */
    const uint32_t sprite = x.callLocal(fn::GetResource, (slot + kResFirstDigit) & 0xFFFF);
    if (!sprite) return;   /* result 0 */
    uint32_t first, last;
    if (glyph == kGlyphLit) { first = 16; last = 50; }
    else if (glyph == kGlyphCursor) { first = 12; last = 15; }
    else if (glyph == kGlyphBlank || glyph < 10) { first = last = glyph; }
    else { x.ret(sprite); return; }
    x.callNid(nid::SetSpriteFrame, sprite, first, last + 1);
}
static SwapReg reg_SetDigitGlyph({"libpassword.SetDigitGlyph", MODULE, fn::SetDigitGlyph, swap_SetDigitGlyph, false, regions_None});

/* FUN_08f0017c(key): puts the keypad cursor on a key and replays the cursor's animation there */
static void swap_SelectKey(SwapCtx &x) {
    const uint32_t key = x.arg(0) & 0xFFFF;
    switch (key) {
    case kKeyClear: setCursorColumn(x, 0); setCursorRow(x, 1); break;
    case 0: setCursorColumn(x, 1); setCursorRow(x, 1); break;
    case kKeyBack: setCursorColumn(x, 2); setCursorRow(x, 1); break;
    case kKeyEnter: setCursorRow(x, 0); break;
    default: {
        const int32_t index = (int32_t)key - 1;   /* digits 1-9: three to a row from row 2 */
        setCursorColumn(x, (uint32_t)(index % 3));
        setCursorRow(x, (uint32_t)(index / 3 + 2));
        break;
    }
    }
    x.callLocal(fn::SetKeyAnimation, x.arg(0), cursorAnimation(x));
}
static void regions_Cursor(SwapCtx &x, Regions &r) { touch(r, here(x, kCursorAddr), 2); }
static SwapReg reg_SelectKey({"libpassword.SelectKey", MODULE, fn::SelectKey, swap_SelectKey, false, regions_Cursor});

/* FUN_08efe3dc: redraws the tubes from the typed digits: the digits, the input cursor in the next tube, blanks after it */
static void swap_RefreshDigits(SwapCtx &x) {
    for (int32_t i = 0; i < kDigitCount; i++) {
        const int32_t typed = (int32_t)digitCount(x);
        if (i < typed) x.callLocal(fn::SetDigitGlyph, (uint32_t)i, state(x).digits[i]);
        else if (i == typed) x.callLocal(fn::SetDigitGlyph, (uint32_t)i, kGlyphCursor);
        else x.callLocal(fn::SetDigitGlyph, (uint32_t)i, kGlyphBlank);
    }
}
static SwapReg reg_RefreshDigits({"libpassword.RefreshDigits", MODULE, fn::RefreshDigits, swap_RefreshDigits, false, regions_None});

/* FUN_08efe37c: empties the typed number and puts the cursor back on key 0 */
static void swap_ResetKeypad(SwapCtx &x) {
    setDigitCount(x, 0);
    setCursorAnimation(x, 3);
    x.callLocal(fn::SelectKey, 0);
    x.callLocal(fn::RefreshDigits);
}
static void regions_ResetKeypad(SwapCtx &x, Regions &r) { touch(r, here(x, kCursorAddr), 3); }
static SwapReg reg_ResetKeypad({"libpassword.ResetKeypad", MODULE, fn::ResetKeypad, swap_ResetKeypad, false, regions_ResetKeypad});
