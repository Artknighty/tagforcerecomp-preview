/* libpassword swaps: the drawing. PasswordDraw clears the screen and draws, in order, the background, the monitor's shadow, the
 * message window (texts, the card name, the card picture and the text cursor), the keypad and the eight digit tubes, then the fade.
 * Each part takes the display list cursor and returns the advanced one. */
#include "password.h"

using namespace libpassword;

/* FUN_08efd394(cursor): the background picture: a 448x256 band of 64-pixel strips plus 32 pixels, and the lower part mirrored from
 * two 16-pixel columns of the same picture */
static void swap_DrawBackground(SwapCtx &x) {
    uint32_t cur = x.arg(0);
    const uint32_t picture = x.callLocal(fn::GetResource, kResBackground);
    if (!picture) { x.ret(cur); return; }
    cur = ehsys::BindTexture(x, cur, picture);
    cur = ehsys::SetColor(x, cur, kWhite);
    cur = ehsys::SetTextureFilter(x, cur, 0, 0);
    cur = ehsys::SetSpriteSize(x, cur, 64, 256, 64, 256);
    int32_t i = 0;
    for (; i < 7; i++) cur = ehsys::DrawSprite(x, cur, i * 64, 0, 0, i * 64, 0, 0, 0);
    cur = ehsys::SetSpriteSize(x, cur, 32, 256, 32, 256);
    cur = ehsys::DrawSprite(x, cur, i * 64, 0, 0, i * 64, 0, 0, 0);
    cur = ehsys::SetSpriteSize(x, cur, 16, 64, 64, 16);
    for (int32_t j = 0; j < 4; j++) {
        const int32_t left = (j + 1) * 64;
        cur = ehsys::DrawSprite(x, cur, 256 - left, 256, 0, 480, j * 64, 0, 3);
        cur = ehsys::DrawSprite(x, cur, 512 - left, 256, 0, 496, j * 64, 0, 3);
    }
    x.ret(cur);
}
static SwapReg reg_DrawBackground({"libpassword.DrawBackground", MODULE, fn::DrawBackground, swap_DrawBackground});

/* FUN_08efdce8(cursor): the monitor's shadow, a 128x256 picture stretched to 280 pixels wide at x 25 */
static void swap_DrawMonitor(SwapCtx &x) {
    uint32_t cur = x.arg(0);
    const uint32_t picture = x.callLocal(fn::GetResource, kResMonitor);
    if (!picture) { x.ret(cur); return; }
    cur = ehsys::BindTexture(x, cur, picture);
    cur = ehsys::SetColor(x, cur, kWhite);
    cur = ehsys::SetTextureFilter(x, cur, 0, 0);
    cur = ehsys::SetSpriteSize(x, cur, 128, 256, 280, 256);
    x.ret(ehsys::DrawSprite(x, cur, 25, 0, 0, 0, 0, 0, 0));
}
static SwapReg reg_DrawMonitor({"libpassword.DrawMonitor", MODULE, fn::DrawMonitor, swap_DrawMonitor});

/* Draws one animated sprite resource with a 96-byte frame record: the frame number, a scale and a horizontal offset. */
static uint32_t drawAnimation(SwapCtx &x, uint32_t cur, uint32_t sprite, bool withPlacement, float offsetX) {
    GuestStack frame(x, 96);
    x.callNid(nid::MemSet, frame.addr(), 0, 96);
    const uint32_t counter = ehsys::FrameCounter(x);
    x.at<uint32_t>(frame.addr()) = x.at<uint32_t>(counter);
    if (withPlacement) {
        x.at<uint32_t>(frame.addr() + 12) = 0x10000;   /* scale 1.0 (16.16) */
        x.at<float>(frame.addr() + 20) = offsetX;
    }
    cur = ehsys::BeginSpriteDraw(x, cur);
    cur = ehsys::DrawSpriteResource(x, cur, sprite, frame.addr());
    return ehsys::EndSpriteDraw(x, cur);
}

/* FUN_08efdd84(cursor): the keypad animation */
static void swap_DrawKeypad(SwapCtx &x) {
    const uint32_t cur = x.arg(0);
    const uint32_t sprite = x.callLocal(fn::GetResource, kResKeypad);
    x.ret(sprite ? drawAnimation(x, cur, sprite, false, 0) : cur);
}
static SwapReg reg_DrawKeypad({"libpassword.DrawKeypad", MODULE, fn::DrawKeypad, swap_DrawKeypad});

/* FUN_08efde08(cursor): the eight digit tubes, 35 pixels apart */
static void swap_DrawDigits(SwapCtx &x) {
    uint32_t cur = x.arg(0);
    for (int32_t i = 0; i < kDigitCount; i++) {
        const uint32_t sprite = x.callLocal(fn::GetResource, (uint32_t)(kResFirstDigit + i) & 0xFFFF);
        if (sprite) cur = drawAnimation(x, cur, sprite, true, (float)(i * 35));
    }
    x.ret(cur);
}
static SwapReg reg_DrawDigits({"libpassword.DrawDigits", MODULE, fn::DrawDigits, swap_DrawDigits});

/* FUN_08efded0(y): the two help lines under the answer: two labels at x 30 and their texts after the wider label */
static void swap_DrawCardHelp(SwapCtx &x) {
    const int32_t y = (int32_t)x.arg(0);
    const uint32_t label1 = text(x, kTextHelpLabel1);
    uint32_t width = (uint32_t)ehsys::TextWidth(x, label1);
    ehsys::DrawText(x, 1920, y << 6, 28800, label1);
    const uint32_t label2 = text(x, kTextHelpLabel2);
    const uint32_t width2 = (uint32_t)ehsys::TextWidth(x, label2);
    ehsys::DrawText(x, 1920, (y + 16) << 6, 28800, label2);
    if (width < width2) width = width2;
    const int32_t column = 30 + (int32_t)(width >> 6) + 2;
    ehsys::DrawText(x, column << 6, y << 6, (480 - column) << 6, text(x, kTextHelp1));
    x.callNid(nid::DrawText, (uint32_t)(column << 6), (uint32_t)((y + 16) << 6), (uint32_t)((480 - column) << 6), text(x, kTextHelp2));
}
static SwapReg reg_DrawCardHelp({"libpassword.DrawCardHelp", MODULE, fn::DrawCardHelp, swap_DrawCardHelp});

/* FUN_08efe014(cursor, x, y, unused, progress, alpha): the card's picture. It is first drawn into a 128x256 area of video memory,
 * then shown from there as a 108x154 sprite. While `progress` is below 120 it rises in as 154 one-pixel rows, each pushed sideways
 * by a sine wave that calms down and fading in; from 120 on it is a plain sprite (`alpha` > 0 = see-through). */
static void swap_DrawCardPicture(SwapCtx &x) {
    uint32_t cur = x.arg(0);
    const int32_t px = (int32_t)x.arg(1), py = (int32_t)x.arg(2);
    const uint32_t progressArg = x.arg(4), alphaArg = x.arg(5);
    cur = ehsys::DisableState(x, cur, 2);
    x.callNid(nid::SetTextFlags, 0);
    cur = x.callNid(nid::FlushTexture, cur);
    cur = x.callNid(nid::SetRenderTarget, cur, 0x160000, 0xFFFFFFFFu, 128, 256, 3);
    cur = x.callNid(nid::DrawCardPicture, cur, 0, 0, state(x).cardId);
    cur = x.callNid(nid::ResetRenderTarget, cur);
    cur = x.callNid(nid::FlushTexture, cur);
    cur = ehsys::SetTextureFunction(x, cur, 0, 0);
    cur = ehsys::SetTextureMode(x, cur, 3, 0, 0, 0);
    const uint32_t vram = x.callImport("sceGeEdramGetAddr");
    cur = x.callNid(nid::SetTextureImage, cur, 0, 128, 256, 128, vram + 0x160000);
    const int32_t progress = (int32_t)(progressArg & 0xFFFF);
    if (progress >= 120) {
        const int32_t alpha = (int32_t)(alphaArg & 0xFF);
        cur = ehsys::SetColor(x, cur, alpha > 0 ? ((uint32_t)alpha << 24) | 0x00FFFFFFu : kWhite);
        cur = ehsys::SetSpriteSize(x, cur, 108, 154, 108, 154);
        cur = ehsys::DrawSprite(x, cur, px, py, 0, 0, 0, 0, 0);
    } else {
        GuestStack slot(x, 16);   /* the list cursor, advanced past the vertices reserved inside the list */
        x.at<uint32_t>(slot.addr()) = cur;
        constexpr uint32_t kRows = 154, kVertexBytes = 24, kBytes = 12288;
        const uint32_t vertices = ehsys::ReserveListData(x, slot.addr(), kBytes);
        const float phase = 0.1f * (float)progressArg;
        const uint32_t colour = ((uint32_t)((progress * 255 / 120) & 0xFF) << 24) | 0x00FFFFFFu;
        const float amplitude = (float)((120 - progress) * 24 / 120);
        x.callNid(nid::MemSet, vertices, 0, kBytes);
        for (uint32_t i = 0; i < kRows; i++) {   /* each row: two vertices (left and right end of a 108-pixel line) */
            x.c->f[12].f = phase + 0.05f * (float)(int32_t)i;
            x.callNid(nid::Sine);
            const float shift = amplitude * x.c->f[0].f;
            const float v = 0.5f + (float)(int32_t)i;
            const float left = (float)px + shift;
            const float rowY = (float)(int32_t)(py + (int32_t)i);
            const uint32_t a = vertices + 2 * kVertexBytes * i, b = a + kVertexBytes;
            x.at<float>(a + 0) = 0.0f;        x.at<float>(b + 0) = 108.0f;          /* u */
            x.at<float>(a + 4) = v;           x.at<float>(b + 4) = v;               /* v */
            x.at<uint32_t>(a + 8) = colour;   x.at<uint32_t>(b + 8) = colour;
            x.at<float>(a + 12) = left;       x.at<float>(b + 12) = 108.0f + left;  /* x */
            x.at<float>(a + 16) = rowY;       x.at<float>(b + 16) = rowY;           /* y (z stays 0) */
        }
        cur = ehsys::DrawArray(x, x.at<uint32_t>(slot.addr()), 1, 0x80019F, 2 * kRows, 0, vertices);   /* lines, float position + colour + uv */
    }
    cur = ehsys::SetTextureFunction(x, cur, 0, 1);
    x.callNid(nid::SetTextFlags, 0x80);
    x.ret(cur);
}
static SwapReg reg_DrawCardPicture({"libpassword.DrawCardPicture", MODULE, fn::DrawCardPicture, swap_DrawCardPicture});

/* (timer * 151) / 30: how far the texts have scrolled up while a message window empties (step 0 of a scene) */
static int32_t scrolled(SwapCtx &x) { return (int32_t)state(x).timer * kMessageHeight / 30; }
/* A message window text at a height, cut at the window's bottom. */
static void drawMessage(SwapCtx &x, int32_t y, uint32_t text, uint32_t shown) {
    x.callNid(nid::DrawTextBox, kMessageX, (uint32_t)(y << 6), kMessageWidth, (uint32_t)((kMessageHeight - (y - kMessageTop)) << 6), text, shown);
}
static int32_t textBottom(SwapCtx &x) { return (int32_t)x.callNid(nid::GetTextCursorY) >> 6; }
static uint32_t fadeColour(int32_t alpha) { return ((uint32_t)(alpha & 0xFF) << 24) | 0x00FFFFFFu; }

/* FUN_08efd51c(cursor): the message window: the texts of the scene, typed out so far, inside a scissor box, and a text cursor that
 * blinks (or stays lit while a message is typed). In the card scene this is also where the picture rises in and the name is shown. */
static void swap_DrawMessages(SwapCtx &x) {
    uint32_t cur = x.arg(0);
    PasswordState &s = state(x);
    int32_t y = kMessageTop;
    bool textCursor = true;
    cur = ehsys::SetScissor(x, cur, 25, 78, 280, 161);
    cur = ehsys::EnableState(x, cur, 2);
    ehsys::SetFontSize(x, 14, 14);
    ehsys::SetTextColor(x, kWhite);
    ehsys::BeginText(x, cur);
    const uint16_t step = s.step;
    switch (s.scene) {
    case kSceneIntro:
        x.callNid(nid::DrawTextBox, kMessageX, kMessageTop << 6, kMessageWidth, kMessageBoxHeight, here(x, kTextAddr), s.textShown);
        break;
    case kSceneInput:
        x.callNid(nid::DrawTextBox, kMessageX, kMessageTop << 6, kMessageWidth, kMessageBoxHeight, here(x, kTextAddr), 0xFFFFFFFFu);
        break;
    case kSceneCheck:
        if (step == 0) { textCursor = false; y -= scrolled(x); }
        x.callNid(nid::DrawTextBox, kMessageX, (uint32_t)(y << 6), kMessageWidth, kMessageBoxHeight, here(x, kTextAddr), s.textShown);
        break;
    case kSceneFound: {
        const int32_t timer = s.timer;
        if (step == 4 || (step == 5 && timer < 60)) {   /* the picture rises in, then (step 5) fades out of view */
            int32_t progress = timer, alpha = 0;
            if (step == 5) {
                progress = 120;
                alpha = (60 - timer) * 255 / 60 & 0xFF;
                if (alpha <= 0) { textCursor = false; break; }
            }
            cur = ehsys::EndText(x);
            cur = x.callLocal(fn::DrawCardPicture, cur, 111, kMessageTop, s.cardId, (uint32_t)progress, (uint32_t)alpha);
            ehsys::BeginText(x, cur);
            textCursor = false;
            break;
        }
        if (step == 5) ehsys::SetTextColor(x, fadeColour((timer - 60) * 255 / 60));       /* the texts fade back in */
        else if (step == 3 && timer >= 30) ehsys::SetTextColor(x, fadeColour((60 - timer) * 255 / 30));   /* and out */
        if (step == 8 || step == 0) { textCursor = false; y -= scrolled(x); }
        if (step < 4) {
            drawMessage(x, y, here(x, kTextAddr), s.textShown);
            y = textBottom(x) + 16;
        }
        if (step == 2) {   /* the name while it is typed, shrunk to fit the line */
            const uint32_t size = x.callNid(nid::FitFontSize, 16768, here(x, kNameFullAddr)) & 0xFF;
            GuestStack saved(x, 16);
            x.callNid(nid::GetFontSize, saved.addr() + 15, saved.addr() + 14);
            ehsys::SetFontSize(x, size, x.at<uint8_t>(saved.addr() + 14));
            ehsys::DrawText(x, 2176, y << 6, 16768, here(x, kNameShownAddr));
            ehsys::SetFontSize(x, x.at<uint8_t>(saved.addr() + 15), x.at<uint8_t>(saved.addr() + 14));
        } else if (step >= 3) {
            ehsys::DrawTextAligned(x, 2176, y << 6, 16768, here(x, kNameShownAddr));
        }
        if (step >= 6) drawMessage(x, textBottom(x) + 16, here(x, kText2Addr), s.text2Shown);
        if (step >= 7) x.callLocal(fn::DrawCardHelp, (uint32_t)(textBottom(x) + 4));
        break;
    }
    case kSceneNotFound:
        if (step == 4 || step == 0) { textCursor = false; y -= scrolled(x); }
        x.callNid(nid::DrawTextBox, kMessageX, (uint32_t)(y << 6), kMessageWidth, kMessageBoxHeight, here(x, kTextAddr), s.textShown);
        if (step >= 2) drawMessage(x, textBottom(x) + 12, here(x, kText2Addr), s.text2Shown);
        if (step >= 3) x.callLocal(fn::DrawCardHelp, (uint32_t)(textBottom(x) + 4));
        break;
    case kSceneQuit:
        if (step == 3 || step == 0) { textCursor = false; y -= scrolled(x); }
        x.callNid(nid::DrawTextBox, kMessageX, (uint32_t)(y << 6), kMessageWidth, kMessageBoxHeight, here(x, kTextAddr), s.textShown);
        if (step >= 2) x.callLocal(fn::DrawCardHelp, (uint32_t)(textBottom(x) + 4));
        break;
    default:
        break;
    }
    cur = ehsys::EndText(x);
    if (textCursor) {
        ehsys::SetFontSize(x, 14, 14);
        const bool lit = (s.flags & kTyping) || ((x.at<uint32_t>(ehsys::FrameCounter(x)) >> 3) & 1);
        if (lit) {   /* a block the size of a character after the last one drawn */
            const uint32_t textX = x.callNid(nid::GetTextCursorX);
            uint32_t lineHeight = (uint32_t)ehsys::GetLineHeight(x);
            lineHeight += x.callNid(nid::GetTextLineGap);
            const uint32_t textY = x.callNid(nid::GetTextCursorY);
            uint32_t blockY = (textY - lineHeight) >> 6;
            uint32_t blockX = textX >> 6;
            const uint32_t glyph = x.callNid(nid::SampleGlyphSize);
            const uint32_t width = (((glyph >> 16) & 0xFFFF) >> 6) & 0xFFFF;
            if (blockX + width >= 301) {   /* past the window's right edge: start of the next line */
                blockX = 30;
                blockY += (uint32_t)(ehsys::GetLineHeight(x) >> 6);
            }
            const uint32_t height = ((glyph & 0xFFFF) >> 6) & 0xFFFF;
            cur = ehsys::DisableState(x, cur, 9);
            cur = ehsys::SetTextureFunction(x, cur, 4, 0);
            cur = ehsys::SetColor(x, cur, x.callNid(nid::GetTextColor));
            cur = ehsys::SetSpriteSize(x, cur, 0, 0, (int32_t)(width - 2), (int32_t)height);
            cur = ehsys::DrawSprite(x, cur, (int32_t)(blockX + 1), (int32_t)blockY, 0, 0, 0, 0, 0);
            cur = ehsys::EnableState(x, cur, 9);
            cur = ehsys::SetTextureFunction(x, cur, 0, 1);
            cur = ehsys::SetColor(x, cur, kWhite);
        }
    }
    x.ret(ehsys::DisableState(x, cur, 2));
}
static SwapReg reg_DrawMessages({"libpassword.DrawMessages", MODULE, fn::DrawMessages, swap_DrawMessages});

/* FUN_08efd244 (export PasswordDraw): the scene's draw callback. Clears list 0 to black; once the screen has started loading, draws
 * every part on list 4 with the screen's drawing states, then the fade. */
static void swap_Draw(SwapCtx &x) {
    uint32_t cur = ehsys::BeginList(x, 0, 0);
    cur = ehsys::SetClearColor(x, cur, kBlack);
    cur = ehsys::SetClearDepth(x, cur, 0);
    cur = ehsys::SetClearStencil(x, cur, 0);
    cur = ehsys::Clear(x, cur, 0x17);
    x.callNid(nid::EndList, cur);
    if (state(x).scene == kSceneLoading) return;
    cur = ehsys::BeginList(x, 4, 0);
    cur = ehsys::EnableState(x, cur, 9);
    cur = ehsys::EnableState(x, cur, 4);
    cur = ehsys::SetTextureFunction(x, cur, 0, 1);
    cur = ehsys::SetTextureFilter(x, cur, 0, 0);
    cur = ehsys::SetBlend(x, cur, 0, 2, 3, 0, 0);
    cur = ehsys::DisableState(x, cur, 1);
    cur = x.callLocal(fn::DrawBackground, cur);
    cur = x.callLocal(fn::DrawMonitor, cur);
    cur = x.callLocal(fn::DrawMessages, cur);
    cur = x.callLocal(fn::DrawKeypad, cur);
    cur = x.callLocal(fn::DrawDigits, cur);
    GuestStack slot(x, 16);
    x.at<uint32_t>(slot.addr()) = cur;
    ehsys::DrawFade(x, slot.addr());
    x.callNid(nid::EndList, x.at<uint32_t>(slot.addr()));
}
static SwapReg reg_Draw({"libpassword.Draw", MODULE, fn::Draw, swap_Draw});
