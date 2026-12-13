/* libpassword swaps: what happens in each scene of the screen: the welcome message, typing on the keypad, the check of the
 * password, and the answers (a card, no card, or the quit question). Each runs one frame per call and counts frames in `timer`. */
#include "password.h"

using namespace libpassword;

static uint32_t pressedButtons(SwapCtx &x) { return x.at<ehsys::PadState>(ehsys::GetInput(x)).pressed; }
static bool pressed(SwapCtx &x, uint32_t role) {   /* the confirm or cancel button went down this frame */
    const uint32_t pad = ehsys::GetInput(x);
    const uint32_t mask = ehsys::GetButtonMask(x, role) & 0xFFFF;
    return (x.at<ehsys::PadState>(pad).pressed & mask) != 0;
}
/* Counts one frame; true once `frames` have passed. */
static bool waited(SwapCtx &x, uint16_t frames) { return ++state(x).timer >= frames; }

/* Puts a text in a message buffer to be typed out from its first character. Returns its visible length. */
static uint32_t setMessage(SwapCtx &x, uint32_t buffer, uint32_t source) {
    x.callNid(nid::CopyText, buffer, source);
    return x.callNid(nid::CountVisibleChars, buffer);
}
/* Starts typing a message in the main window (step 1 of the scene). */
static void startMessage(SwapCtx &x, uint32_t source) {
    PasswordState &s = state(x);
    s.textLength = (uint16_t)setMessage(x, here(x, kTextAddr), source);
    s.textShown = 0;
    s.timer = 0;
    s.step = 1;
    setTyping(x, true);
}
/* One more character of a message every second frame; true when the whole text is shown. */
static bool typeOn(SwapCtx &x, uint16_t &shown) {
    PasswordState &s = state(x);
    if (!waited(x, 2)) return false;
    s.timer = 0;
    return ++shown >= s.textLength;
}
/* Back to the welcome message after an answer (the keypad is reset or only redrawn). */
static void restart(SwapCtx &x, bool resetKeypad) {
    PasswordState &s = state(x);
    s.textShown = 0;
    s.timer = 0;
    s.step = 0;
    s.scene = kSceneIntro;
    x.callLocal(resetKeypad ? fn::ResetKeypad : fn::RefreshDigits);
    x.callNid(nid::MemSet, here(x, kTextAddr), 0, kTextBytes);
}

/* ---------------------------------------------------------------- welcome */

/* The welcome message is done: the keypad comes alive. */
static void finishIntro(SwapCtx &x) {
    PasswordState &s = state(x);
    x.callLocal(fn::RefreshDigits);
    setCursorAnimation(x, 0);
    x.callLocal(fn::SetKeyAnimation, keyUnderCursor(x), 0);
    s.scene = kSceneInput;
    x.callNid(nid::StopSoundScene, kSoundHum);
    s.flags |= kTypingSkipped;
    setTyping(x, false);
}

/* FUN_08efe468: types the welcome message (cross or circle shows it at once) while random keys flash, then hands over to the
 * keypad. The random generator is reseeded first so the flashes are the same each time. */
static void swap_Intro(SwapCtx &x) {
    PasswordState &s = state(x);
    if (s.step == 0) {
        startMessage(x, text(x, kTextWelcome));
        const uint32_t slot = x.at<uint32_t>(kRandomSlot);
        x.at<uint32_t>(kRandomSeeds + kRandomRowBytes * slot) = 3;
        return;
    }
    if (s.step != 1) return;
    if (pressedButtons(x) & kButtonsCrossCircle) {
        s.textShown = s.textLength;
        finishIntro(x);
        s.timer = 0;
        return;
    }
    if (!(s.flags & kTypingSkipped)) {
        uint32_t &seed = x.at<uint32_t>(kRandomSeeds + kRandomRowBytes * x.at<uint32_t>(kRandomSlot));
        seed = seed * 0x41C64E6Du + 12345;
        x.callLocal(fn::SetKeyAnimation, ((seed >> 16) & 0x7FFF) % 12, 2);
    }
    if (!waited(x, 2)) return;
    if (++s.textShown >= s.textLength) finishIntro(x);
    s.timer = 0;
}
static SwapReg reg_Intro({"libpassword.Intro", MODULE, fn::Intro, swap_Intro});

/* ---------------------------------------------------------------- the keypad */

/* The confirm button on a key. Returns false when the key had nothing to do (clear or back with no digits). */
static bool pressKey(SwapCtx &x, uint32_t key) {
    PasswordState &s = state(x);
    switch (key) {
    case kKeyClear:
        if (digitCount(x) == 0) return false;
        setDigitCount(x, 0);
        x.callLocal(fn::SetDigitGlyph, 0, kGlyphCursor);
        for (uint32_t i = 1; i < (uint32_t)kDigitCount; i++) x.callLocal(fn::SetDigitGlyph, i, kGlyphBlank);
        ehsys::PlaySound(x, kSoundClear);
        return true;
    case kKeyBack: {
        const uint32_t typed = digitCount(x);
        if (typed == 0) return false;
        x.callLocal(fn::SetDigitGlyph, typed, kGlyphBlank);
        setDigitCount(x, typed - 1);
        x.callLocal(fn::SetDigitGlyph, digitCount(x), kGlyphCursor);
        ehsys::PlaySound(x, kSoundBack);
        return true;
    }
    case kKeyEnter:
        for (uint32_t i = 0; i < (uint32_t)kDigitCount; i++) x.callLocal(fn::SetDigitGlyph, i, kGlyphCursor);
        s.step = 0;
        s.timer = 0;
        s.scene = kSceneCheck;
        ehsys::PlaySound(x, kSoundEnter);
        return true;
    default: {   /* a digit */
        const uint32_t typed = digitCount(x);
        x.callLocal(fn::SetDigitGlyph, typed, key);
        setDigitCount(x, typed + 1);
        s.digits[typed] = (uint8_t)key;
        x.callLocal(fn::SetDigitGlyph, digitCount(x), kGlyphCursor);
        ehsys::PlaySound(x, kSoundDigit);
        if (digitCount(x) >= (uint32_t)kDigitCount) {   /* full: only enter, clear and back remain; the cursor jumps to enter */
            setCursorRow(x, 0);
            setCursorColumn(x, cursorColumn(x) & 0x0E);
        }
        return true;
    }
    }
}

/* Moves the cursor with the direction pad. While digits can still be typed, rows 1..4 wrap around; with all eight typed only the
 * enter row and the clear/back keys can be reached. */
static void moveCursor(SwapCtx &x, uint32_t directions) {
    const bool full = digitCount(x) >= (uint32_t)kDigitCount;
    const uint32_t row = cursorRow(x), column = cursorColumn(x);
    if (directions & kButtonUp) {
        if (full) setCursorRow(x, (row + 1) & 1);
        else setCursorRow(x, row == 4 ? 1 : row + 1);
    } else if (directions & kButtonDown) {
        if (full) setCursorRow(x, (row + 1) & 1);
        else setCursorRow(x, row == 1 ? 4 : row - 1);
    } else if (directions & kButtonLeft) {
        if (!full) setCursorColumn(x, (column + 2) % 3);
        else if (row == 1) setCursorColumn(x, (column + 2) & 3);
    } else if (directions & kButtonRight) {
        if (!full) setCursorColumn(x, (column + 1) % 3);
        else if (row == 1) setCursorColumn(x, (column + 2) & 3);
    }
}

/* FUN_08efe78c: one frame of typing: confirm presses the key under the cursor, cancel asks to quit, square deletes the last digit,
 * the direction pad moves the cursor. A moved cursor replays the highlight on its new key. */
static void swap_Input(SwapCtx &x) {
    PasswordState &s = state(x);
    const uint32_t pad = ehsys::GetInput(x);
    const uint32_t key = keyUnderCursor(x);
    GuestStack before(x, 16);
    x.callNid(nid::MemCopy, before.addr(), here(x, kCursorAddr), 2);
    if (cursorAnimation(x) == 1 && x.callLocal(fn::IsKeyAnimationDone)) {
        setCursorAnimation(x, 0);
        x.callLocal(fn::SetKeyAnimation, key, 0);
    }
    const uint32_t buttons = x.at<ehsys::PadState>(pad).pressed;
    if (buttons & (ehsys::GetButtonMask(x, kConfirmButton) & 0xFFFF)) {
        if (pressKey(x, key)) {
            setCursorAnimation(x, 1);
            x.callLocal(fn::SetKeyAnimation, key, 1);
            return;
        }
    } else if (buttons & (ehsys::GetButtonMask(x, kCancelButton) & 0xFFFF)) {
        s.step = 0;
        s.timer = 0;
        s.scene = kSceneQuit;
        x.callLocal(fn::SetKeyAnimation, key, 3);
    } else if (buttons & kButtonSquare) {
        if ((int32_t)digitCount(x) > 0) {
            setCursorAnimation(x, 1);
            x.callLocal(fn::SetKeyAnimation, kKeyBack, 1);
            if (digitCount(x) >= (uint32_t)kDigitCount && key == kKeyEnter) x.callLocal(fn::SelectKey, 0);
            x.callLocal(fn::SetDigitGlyph, digitCount(x), kGlyphBlank);
            setDigitCount(x, digitCount(x) - 1);
            x.callLocal(fn::SetDigitGlyph, digitCount(x), kGlyphCursor);
            return;
        }
    } else {
        moveCursor(x, x.at<ehsys::PadState>(pad).pressedOrRepeating);
    }
    const uint8_t *old = &x.at<uint8_t>(before.addr());
    if ((old[0] >> kCursorColumnShift) == cursorColumn(x) && (old[1] & kCursorRowMask) == cursorRow(x)) return;
    const uint32_t moved = x.callLocal(fn::KeyAt, cursorColumn(x), cursorRow(x)) & 0xFF;
    setCursorAnimation(x, 0);
    x.callLocal(fn::SetKeyAnimation, moved, cursorAnimation(x));
}
static SwapReg reg_Input({"libpassword.Input", MODULE, fn::Input, swap_Input});

/* ---------------------------------------------------------------- the check */

/* FUN_08efee54: "checking" message, then the tubes show the digits one by one (20 frames apart), then the number is looked up. A
 * card counts when its id is 4007..6957, it is in the game and it is not one of the locked cards; then its picture starts loading. */
static void swap_Check(SwapCtx &x) {
    PasswordState &s = state(x);
    if (cursorAnimation(x) == 1 && x.callLocal(fn::IsKeyAnimationDone)) {
        setCursorAnimation(x, 0);
        x.callLocal(fn::SetKeyAnimation, 0, 3);
    }
    const uint16_t step = s.step;
    if (step == 0) {
        if (!waited(x, 30)) return;
        startMessage(x, text(x, kTextChecking));
        ehsys::PlaySound(x, kSoundChecking);
    } else if (step == 1) {
        if (pressedButtons(x) & kButtonsCrossCircle) {
            s.textShown = s.textLength;
            s.timer = 0;
            s.step++;
            setTyping(x, false);
            return;
        }
        if (typeOn(x, s.textShown)) {
            s.step++;
            setTyping(x, false);
        }
    } else if (step >= 2 && step <= 9) {
        if (!waited(x, 20)) return;
        x.callLocal(fn::SetDigitGlyph, step - 2u, s.digits[step - 2]);
        s.timer = 0;
        s.step++;
    } else if (step == 10) {
        x.callNid(nid::StopSoundScene, kSoundChecking);
        uint32_t password = 0;
        for (int32_t i = 0; i < kDigitCount; i++) password = password * 10 + s.digits[i];
        const int32_t card = (int32_t)x.callNid(nid::CardFromPassword, password);
        if (card >= kFirstCard && card < kCardEnd && x.callNid(nid::CardIsInGame, (uint32_t)card) != 0 &&
            x.callLocal(fn::IsLockedCard, (uint32_t)card & 0xFFFF) == 0) {
            s.cardId = (uint16_t)card;
            const uint32_t variant = x.callNid(nid::CardPictureVariant, (uint32_t)card & 0xFFFF);
            x.callNid(nid::ReadCardPicture, s.cardPictures, (uint32_t)card, variant);
            s.scene = kSceneFound;
        } else {
            s.scene = kSceneNotFound;
        }
        s.password = password;
        s.step = 0;
        s.timer = 0;
    }
}
static SwapReg reg_Check({"libpassword.Check", MODULE, fn::Check, swap_Check});

/* ---------------------------------------------------------------- the answers */

/* FUN_08eff274: a card was found. "Password nnnnnnnn..." is typed, then the card's name letter by letter (a $ tag is copied whole),
 * a pause, the picture rises (drawn by DrawMessages), the card is marked as unlocked after two seconds or a button (at the latest after
 * ten seconds), then "added to your trunk" and the help text. Cancel leaves the screen (returns 1), confirm starts again. */
static void swap_Found(SwapCtx &x) {
    PasswordState &s = state(x);
    switch (s.step) {
    case 0: {
        if (!waited(x, 30)) break;
        GuestStack line(x, 2048);
        ehsys::Format(x, line.addr(), text(x, kTextFoundFormat), s.password);
        startMessage(x, line.addr());
        break;
    }
    case 1: {
        if (!typeOn(x, s.textShown)) break;
        s.step = 2;
        GuestStack name(x, 2048);
        x.callNid(nid::StripTextTags, name.addr(), ehsys::CardName(x, s.cardId));
        ehsys::Format(x, here(x, kNameFullAddr), text(x, kTextCardNameFormat), name.addr());
        x.callNid(nid::MemSet, here(x, kNameShownAddr), 0, kNameShownBytes);
        s.namePosition = 0;
        ehsys::PlaySound(x, kSoundCardName);
        s.timer = 0;
        break;
    }
    case 2: {
        if (!waited(x, 2)) break;
        const uint16_t i = s.namePosition;
        const uint16_t c = s.nameFull[i];
        if (c == 0) {
            s.step = 3;
            setTyping(x, false);
        } else {
            s.nameShown[i] = c;
            s.namePosition = i + 1;
            if (c == '$') {   /* a text tag: its three code units come along at once */
                x.callNid(nid::MemCopy, here(x, kNameShownAddr) + 2 * (i + 1), here(x, kNameFullAddr) + 2 * (i + 1), 6);
                s.namePosition += 3;
            }
        }
        s.timer = 0;
        break;
    }
    case 3:
        if (!waited(x, 60)) break;
        s.step = 4;
        s.timer = 0;
        ehsys::PlaySound(x, kSoundCardShown);
        break;
    case 4:
        if (!waited(x, 121)) break;
        if (!(pressedButtons(x) & kButtonsCrossCircle) && s.timer < 601) break;
        x.callNid(nid::SetCardUnlocked, s.cardId);
        s.step = 5;
        s.timer = 0;
        break;
    case 5:
        if (!waited(x, 120)) break;
        s.textLength = (uint16_t)setMessage(x, here(x, kText2Addr), text(x, kTextAddedToTrunk));
        s.text2Shown = 0;
        s.step = 6;
        s.timer = 0;
        setTyping(x, true);
        break;
    case 6:
        if (pressedButtons(x) & kButtonsCrossCircle) {
            s.text2Shown = s.textLength;
            s.step = 7;
            setTyping(x, false);
            s.timer = 0;
            break;
        }
        if (typeOn(x, s.text2Shown)) {
            s.step = 7;
            setTyping(x, false);
        }
        break;
    case 7:
        if (pressed(x, kCancelButton)) { x.ret(1); return; }
        if (!pressed(x, kConfirmButton)) break;
        s.timer = 0;
        s.step = 8;
        break;
    case 8:
        if (!waited(x, 30)) break;
        restart(x, true);
        break;
    }
    x.ret(0);
}
static SwapReg reg_Found({"libpassword.Found", MODULE, fn::Found, swap_Found});

/* FUN_08eff840: no card for the password: "Password nnnnnnnn ..." then a second message under it. Cancel leaves (returns 1),
 * confirm starts again. */
static void swap_NotFound(SwapCtx &x) {
    PasswordState &s = state(x);
    switch (s.step) {
    case 0: {
        if (!waited(x, 30)) break;
        GuestStack line(x, 2048);
        ehsys::Format(x, line.addr(), text(x, kTextNotFoundFormat), s.password);
        startMessage(x, line.addr());
        break;
    }
    case 1:
        if (!typeOn(x, s.textShown)) break;
        s.step = 2;
        s.textLength = (uint16_t)setMessage(x, here(x, kText2Addr), text(x, kTextNotFoundHelp));
        s.text2Shown = 0;
        ehsys::PlaySound(x, kSoundNotFound);
        s.timer = 0;
        break;
    case 2:
        if (pressedButtons(x) & kButtonsCrossCircle) {   /* shows it all; unlike the other scenes this frame still counts */
            s.text2Shown = s.textLength;
            s.step = 3;
            s.timer = 0;
            setTyping(x, false);
        }
        if (typeOn(x, s.text2Shown)) {
            s.step = 3;
            setTyping(x, false);
        }
        break;
    case 3:
        if (pressed(x, kCancelButton)) { x.ret(1); return; }
        if (!pressed(x, kConfirmButton)) break;
        s.timer = 0;
        s.step = 4;
        break;
    case 4:
        if (!waited(x, 30)) break;
        restart(x, true);
        break;
    }
    x.ret(0);
}
static SwapReg reg_NotFound({"libpassword.NotFound", MODULE, fn::NotFound, swap_NotFound});

/* FUN_08effbb4: the quit question. Confirm leaves the screen (returns 1), cancel goes back to the welcome message with the typed
 * digits kept. */
static void swap_Quit(SwapCtx &x) {
    PasswordState &s = state(x);
    switch (s.step) {
    case 0:
        if (!waited(x, 30)) break;
        startMessage(x, text(x, kTextQuitQuestion));
        break;
    case 1:
        if (pressedButtons(x) & kButtonsCrossCircle) {
            s.textShown = s.textLength;
            s.step = 2;
            s.timer = 0;
            setTyping(x, false);
            break;
        }
        if (typeOn(x, s.textShown)) {
            s.step = 2;
            setTyping(x, false);
        }
        break;
    case 2:
        if (pressed(x, kConfirmButton)) { x.ret(1); return; }
        if (!pressed(x, kCancelButton)) break;
        s.timer = 0;
        s.step = 3;
        break;
    case 3:
        if (!waited(x, 30)) break;
        restart(x, false);
        break;
    }
    x.ret(0);
}
static SwapReg reg_Quit({"libpassword.Quit", MODULE, fn::Quit, swap_Quit});
