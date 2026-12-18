/* Runtime button-icon overlay: see button_icons.h.
 * Coordinates below are in the 4x (Enhanced package) design space of each sheet, so the same boxes scale down to the original
 * PSP textures and up to the remastered ones. Shapes are rasterized with 4x4 sub-samples per pixel (anti-aliased) directly
 * into the decoded RGBA pixels before mipmaps / GPU upload. */
#include "button_icons.h"
#include "input_bindings.h"
#include "util.h"
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace {

const uint32_t HASH_SHEET = 0xb505bc0fu;   /* 128x64 main button sheet: triangle / circle / cross / square, Start, Select, L, R */
const uint32_t HASH_SMALL_TRI = 0x6d527b56u;   /* 16x16 small triangle (field hints) */
const uint32_t HASH_START_HELP = 0x09317d14u;  /* 128x64 'START ?' duel corner prompt */
const uint32_t HASH_HELP_SHEET = 0x347976f6u;  /* 64x64 Help screen sheet */
const uint32_t HASH_FIELD_HUD = 0x92db36a5u;   /* 256x128 field HUD sheet (date_and_time) */

int load_theme() {
    if (const char *e = getenv("TF_BUTTON_ICONS")) {
        if (*e) {
            std::string s(e);
            for (char &c : s) c = (char)tolower((unsigned char)c);
            if (s == "keyboard" || s == "teclado") return BUTTON_ICONS_KEYBOARD;
            if (s == "xbox") return BUTTON_ICONS_XBOX;
            if (s == "nintendo") return BUTTON_ICONS_NINTENDO;
            if (s == "playstation" || s == "ps") return BUTTON_ICONS_PLAYSTATION;
            const int v = atoi(e);
            return v >= 0 && v <= 3 ? v : 0;
        }
    }
    const int v = (int)GetPrivateProfileIntW(L"graficos", L"icones_controle", 0, app_ini_path().c_str());
    return v >= 0 && v <= 3 ? v : 0;
}

struct Col { uint8_t r, g, b, a; };
const Col kWhite{246, 248, 252, 255};
const Col kInk{22, 25, 33, 255};
const Col kYellow{242, 198, 58, 255};
const Col kPillBorder{214, 221, 235, 235};
const Col kPillFill{24, 30, 44, 245};
const Col kRim{12, 15, 22, 245};
const Col kKeyRim{9, 11, 17, 250};
const Col kKeyEdge{176, 192, 220, 245};
const Col kKeyFace{38, 45, 62, 255};
const Col kKeyFaceHi{52, 62, 84, 255};

const uint8_t kGlyphs[26][7] = {
    /* A */ {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}, /* B */ {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E},
    /* C */ {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E}, /* D */ {0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E},
    /* E */ {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F}, /* F */ {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10},
    /* G */ {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F}, /* H */ {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11},
    /* I */ {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E}, /* J */ {0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C},
    /* K */ {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11}, /* L */ {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F},
    /* M */ {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11}, /* N */ {0x11, 0x11, 0x19, 0x15, 0x13, 0x11, 0x11},
    /* O */ {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}, /* P */ {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10},
    /* Q */ {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D}, /* R */ {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11},
    /* S */ {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E}, /* T */ {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04},
    /* U */ {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}, /* V */ {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04},
    /* W */ {0x11, 0x11, 0x11, 0x15, 0x15, 0x15, 0x0A}, /* X */ {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11},
    /* Y */ {0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04}, /* Z */ {0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F},
};
const uint8_t kDigits[10][7] = {
    {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}, {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E},
    {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}, {0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E},
    {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}, {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E},
    {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}, {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08},
    {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}, {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C},
};
const uint8_t kGlyphQ[7] = {0x0E, 0x11, 0x01, 0x02, 0x04, 0x00, 0x04};
const uint8_t kGlyphBlank[7] = {};
const uint8_t kGlyphDash[7] = {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00};
const uint8_t kGlyphEq[7] = {0x00, 0x1F, 0x00, 0x1F, 0x00, 0x00, 0x00};
const uint8_t kGlyphPlus[7] = {0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00};
const uint8_t kGlyphSlash[7] = {0x01, 0x01, 0x02, 0x04, 0x08, 0x10, 0x10};
const uint8_t kGlyphBslash[7] = {0x10, 0x10, 0x08, 0x04, 0x02, 0x01, 0x01};
const uint8_t kGlyphDot[7] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C};
const uint8_t kGlyphComma[7] = {0x00, 0x00, 0x00, 0x00, 0x0C, 0x04, 0x08};
const uint8_t kGlyphSemi[7] = {0x00, 0x04, 0x00, 0x00, 0x04, 0x04, 0x08};
const uint8_t kGlyphQuote[7] = {0x04, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00};
const uint8_t kGlyphTick[7] = {0x08, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00};
const uint8_t kGlyphLBracket[7] = {0x0E, 0x08, 0x08, 0x08, 0x08, 0x08, 0x0E};
const uint8_t kGlyphRBracket[7] = {0x0E, 0x02, 0x02, 0x02, 0x02, 0x02, 0x0E};
const uint8_t kGlyphLT[7] = {0x02, 0x04, 0x08, 0x10, 0x08, 0x04, 0x02};
const uint8_t kGlyphGT[7] = {0x08, 0x04, 0x02, 0x01, 0x02, 0x04, 0x08};
const uint8_t kGlyphCaret[7] = {0x04, 0x0E, 0x15, 0x04, 0x04, 0x04, 0x04};
const uint8_t kGlyphStar[7] = {0x04, 0x04, 0x15, 0x0E, 0x15, 0x04, 0x04};

const uint8_t *glyph(char c) {
    if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
    if (c >= 'A' && c <= 'Z') return kGlyphs[c - 'A'];
    if (c >= '0' && c <= '9') return kDigits[c - '0'];
    switch (c) {
    case '?': return kGlyphQ;
    case ' ': return kGlyphBlank;
    case '-': return kGlyphDash;
    case '=': return kGlyphEq;
    case '+': return kGlyphPlus;
    case '/': return kGlyphSlash;
    case '\\': return kGlyphBslash;
    case '.': return kGlyphDot;
    case ',': return kGlyphComma;
    case ';': return kGlyphSemi;
    case '\'': return kGlyphQuote;
    case '`': return kGlyphTick;
    case '[': return kGlyphLBracket;
    case ']': return kGlyphRBracket;
    case '<': return kGlyphLT;
    case '>': return kGlyphGT;
    case '^': return kGlyphCaret;
    case '*': return kGlyphStar;
    default: return nullptr;
    }
}

struct Painter {
    int w, h;
    uint32_t *px;
    float sx, sy;   /* design units -> pixels */
    Painter(int w_, int h_, uint32_t *p, float ref_w, float ref_h) : w(w_), h(h_), px(p), sx(w_ / ref_w), sy(h_ / ref_h) {}

    int ix(float x) const { return std::max(0, std::min(w - 1, (int)std::floor(x))); }
    int iy(float y) const { return std::max(0, std::min(h - 1, (int)std::floor(y))); }

    void blend(int x, int y, Col c, float cov) {
        if (cov <= 0.f) return;
        if (cov > 1.f) cov = 1.f;
        uint32_t &d = px[(size_t)y * w + x];
        const float sa = (c.a / 255.f) * cov;
        if (sa <= 0.f) return;
        const float da = ((d >> 24) & 255) / 255.f;
        const float oa = sa + da * (1.f - sa);
        if (oa <= 1e-6f) { d = 0; return; }
        const float dr = (float)(d & 255), dg = (float)((d >> 8) & 255), db = (float)((d >> 16) & 255);
        const float kd = da * (1.f - sa);
        float r = (c.r * sa + dr * kd) / oa, g = (c.g * sa + dg * kd) / oa, b = (c.b * sa + db * kd) / oa;
        r = std::min(255.f, std::max(0.f, r)); g = std::min(255.f, std::max(0.f, g)); b = std::min(255.f, std::max(0.f, b));
        d = ((uint32_t)(oa * 255.f + 0.5f) << 24) | ((uint32_t)(b + 0.5f) << 16) | ((uint32_t)(g + 0.5f) << 8) | (uint32_t)(r + 0.5f);
    }

    template <class F> void shape(float bx0, float by0, float bx1, float by1, Col c, F inside) {
        const int px0 = std::max(0, (int)std::floor(bx0 * sx) - 1), px1 = std::min(w - 1, (int)std::ceil(bx1 * sx) + 1);
        const int py0 = std::max(0, (int)std::floor(by0 * sy) - 1), py1 = std::min(h - 1, (int)std::ceil(by1 * sy) + 1);
        const int SS = 4; const float inv = 1.f / (SS * SS);
        for (int y = py0; y <= py1; y++) for (int x = px0; x <= px1; x++) {
            int hits = 0;
            for (int j = 0; j < SS; j++) {
                const float dy = (y + (j + 0.5f) / SS) / sy;
                for (int i = 0; i < SS; i++) {
                    const float dx = (x + (i + 0.5f) / SS) / sx;
                    if (inside(dx, dy)) hits++;
                }
            }
            if (hits) blend(x, y, c, hits * inv);
        }
    }

    void clear_rect(float x0, float y0, float x1, float y1) {
        const int ax = std::max(0, (int)std::floor(x0 * sx + 0.001f)), bx = std::min(w, (int)std::ceil(x1 * sx - 0.001f));
        const int ay = std::max(0, (int)std::floor(y0 * sy + 0.001f)), by = std::min(h, (int)std::ceil(y1 * sy - 0.001f));
        for (int y = ay; y < by; y++) for (int x = ax; x < bx; x++) px[(size_t)y * w + x] = 0;
    }

    void rect(float x0, float y0, float x1, float y1, Col c) {
        shape(x0, y0, x1, y1, c, [=](float x, float y) { return x >= x0 && x < x1 && y >= y0 && y < y1; });
    }

    void rrect(float x0, float y0, float x1, float y1, float rad, Col c) {
        const float cx = (x0 + x1) * 0.5f, cy = (y0 + y1) * 0.5f, hx = (x1 - x0) * 0.5f, hy = (y1 - y0) * 0.5f;
        rad = std::max(0.f, std::min(rad, std::min(hx, hy)));
        shape(x0, y0, x1, y1, c, [=](float x, float y) {
            const float qx = std::fabs(x - cx) - hx + rad, qy = std::fabs(y - cy) - hy + rad;
            if (qx <= 0.f && qy <= 0.f) return true;
            const float ax = std::max(qx, 0.f), ay = std::max(qy, 0.f);
            return ax * ax + ay * ay <= rad * rad;
        });
    }

    void circle(float cx, float cy, float r, Col c) {
        shape(cx - r, cy - r, cx + r, cy + r, c, [=](float x, float y) { const float dx = x - cx, dy = y - cy; return dx * dx + dy * dy <= r * r; });
    }

    /* Smooth TrueType lettering (GDI, grayscale anti-aliasing) for the HD sheets. The old 5x7 bitmap font stays as the fallback for
     * tiny caps and non-Windows builds; at 4x it looked like blocky pixels. Returns false when GDI could not draw. */
    bool ttf_text(float cxPx, float cyPx, const char *s, float capPx, Col c) {
        wchar_t ws[64]; int len = 0;
        for (const char *q = s; *q && len < 63; q++) ws[len++] = (unsigned char)*q < 128 ? (wchar_t)*q : L'?';
        if (!len) return true;
        HDC dc = CreateCompatibleDC(nullptr);
        if (!dc) return false;
        HFONT font = CreateFontW(-(int)(capPx / 0.70f + 0.5f), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                 OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        HGDIOBJ oldFont = font ? SelectObject(dc, font) : nullptr;
        SIZE sz = {0, 0};
        if (font) GetTextExtentPoint32W(dc, ws, len, &sz);
        const int W = sz.cx + 4, H = sz.cy + 4;
        bool ok = false;
        if (font && W > 4 && H > 4 && W < 512 && H < 256) {
            BITMAPINFO bmi = {};
            bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER); bmi.bmiHeader.biWidth = W; bmi.bmiHeader.biHeight = -H;
            bmi.bmiHeader.biPlanes = 1; bmi.bmiHeader.biBitCount = 32; bmi.bmiHeader.biCompression = BI_RGB;
            void *bits = nullptr;
            HBITMAP bmp = CreateDIBSection(dc, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
            if (bmp && bits) {
                HGDIOBJ oldBmp = SelectObject(dc, bmp);
                memset(bits, 0, (size_t)W * H * 4);
                SetBkMode(dc, TRANSPARENT); SetTextColor(dc, RGB(255, 255, 255));
                RECT r = {0, 0, W, H};
                DrawTextW(dc, ws, len, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
                const uint8_t *b = (const uint8_t *)bits;
                const int x0 = (int)std::floor(cxPx - W * 0.5f + 0.5f), y0 = (int)std::floor(cyPx - H * 0.5f + 0.5f);
                for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
                    const uint8_t *p = b + ((size_t)y * W + x) * 4;
                    const int m = std::max(p[0], std::max(p[1], p[2]));
                    if (m > 0) blend(std::max(0, std::min(w - 1, x0 + x)), std::max(0, std::min(h - 1, y0 + y)), c, m / 255.f);
                }
                SelectObject(dc, oldBmp); DeleteObject(bmp);
                ok = true;
            } else if (bmp) DeleteObject(bmp);
        }
        if (oldFont) SelectObject(dc, oldFont);
        if (font) DeleteObject(font);
        DeleteDC(dc);
        return ok;
    }

    void text(float cx, float cy, const char *s, float cap, Col c) {
        const int n = (int)strlen(s);
        if (n <= 0 || cap <= 0.f) return;
        if (cap * sy >= 9.f && ttf_text(cx * sx, cy * sy, s, cap * sy, c)) return;
        const float u = cap / 7.f, total = (n * 6 - 1) * u, x0 = cx - total * 0.5f, y0 = cy - cap * 0.5f;
        const std::string str(s);
        shape(x0, y0, x0 + total, y0 + cap, c, [=](float x, float y) {
            const float lx = x - x0, ly = y - y0;
            if (lx < 0.f || ly < 0.f || lx >= total || ly >= cap) return false;
            const int col = (int)std::floor(lx / (6.f * u)); if (col < 0 || col >= n) return false;
            const float localx = lx - col * 6.f * u;
            if (localx >= 5.f * u) return false;
            const int bc = std::min(4, (int)std::floor(localx / u));
            const int br = std::min(6, std::max(0, (int)std::floor(ly / u)));
            const uint8_t *g = glyph(str[col]);
            return g && (g[br] & (1 << (4 - bc))) != 0;
        });
    }

    void text_fit(float bx0, float by0, float bx1, float by1, const char *s, float max_cap, Col c) {
        const int n = (int)strlen(s); if (n <= 0) return;
        const float w = bx1 - bx0, h = by1 - by0;
        const float cap_w = w * 7.f / (n * 6.f - 1.f);
        const float cap = std::min(max_cap, std::min(h, cap_w));
        if (cap <= 0.3f) return;
        text((bx0 + bx1) * 0.5f, (by0 + by1) * 0.5f, s, cap, c);
    }
};

Col badge_color(char c) {
    switch (c) {
    case 'A': return Col{58, 160, 84, 255};
    case 'B': return Col{224, 66, 70, 255};
    case 'X': return Col{47, 128, 237, 255};
    default:  return Col{242, 194, 48, 255};   /* Y */
    }
}

/* Round console face button with its letter (Y gets a dark letter for contrast on yellow). */
void badge(Painter &p, float cx, float cy, float r, char letter) {
    p.circle(cx, cy, r * 1.06f, kRim);
    p.circle(cx, cy, r, badge_color(letter));
    p.text(cx, cy + r * 0.02f, std::string(1, letter).c_str(), r * 1.0f, letter == 'Y' ? Col{26, 28, 34, 255} : kWhite);
}

void badge_in_box(Painter &p, float x0, float y0, float x1, float y1, char letter, bool clear_first) {
    if (clear_first) p.clear_rect(x0, y0, x1, y1);
    const float bw = x1 - x0, bh = y1 - y0;
    const float r = std::min(bw, bh) * 0.43f;
    badge(p, (x0 + x1) * 0.5f, (y0 + y1) * 0.5f, r, letter);
}

/* ---- PlayStation face symbols (used when the Enhanced package's Xbox sheets are replaced by the PlayStation layout) ---- */
enum PsShape { PS_TRI, PS_CI, PS_X, PS_SQ };

Col ps_color(PsShape s) {
    switch (s) {
    case PS_TRI: return Col{62, 170, 116, 255};
    case PS_CI:  return Col{228, 74, 80, 255};
    case PS_X:   return Col{60, 132, 238, 255};
    default:     return Col{228, 98, 178, 255};   /* square */
    }
}

void ps_symbol(Painter &p, float cx, float cy, float r, PsShape sh) {
    const Col white{246, 248, 252, 255};
    switch (sh) {
    case PS_TRI: {
        auto inside = [=](float x, float y, float k) {
            const float vx[3] = {cx, cx + 0.95f * r * k, cx - 0.95f * r * k};
            const float vy[3] = {cy - r * k, cy + 0.80f * r * k, cy + 0.80f * r * k};
            auto side = [](float ax, float ay, float bx, float by, float px, float py) { return (bx - ax) * (py - ay) - (by - ay) * (px - ax); };
            const float d1 = side(vx[0], vy[0], vx[1], vy[1], x, y), d2 = side(vx[1], vy[1], vx[2], vy[2], x, y), d3 = side(vx[2], vy[2], vx[0], vy[0], x, y);
            const bool neg = d1 < 0 || d2 < 0 || d3 < 0, pos = d1 > 0 || d2 > 0 || d3 > 0;
            return !(neg && pos);
        };
        p.shape(cx - r, cy - r, cx + r, cy + r, white, [=](float x, float y) { return inside(x, y, 1.f) && !inside(x, y, 0.48f); });
        break;
    }
    case PS_CI:
        p.shape(cx - r, cy - r, cx + r, cy + r, white, [=](float x, float y) {
            const float dx = x - cx, dy = y - cy, d = dx * dx + dy * dy, ri = r * 0.55f;
            return d <= r * r && d >= ri * ri;
        });
        break;
    case PS_X: {
        const float rt = r * 0.30f;
        p.shape(cx - r, cy - r, cx + r, cy + r, white, [=](float x, float y) {
            const float dx = x - cx, dy = y - cy, u = (dx + dy) * 0.70710678f, v = (dx - dy) * 0.70710678f;
            return (std::fabs(u) <= r && std::fabs(v) <= rt) || (std::fabs(v) <= r && std::fabs(u) <= rt);
        });
        break;
    }
    case PS_SQ: {
        const float ri = r * 0.52f;
        p.shape(cx - r, cy - r, cx + r, cy + r, white, [=](float x, float y) {
            const float ax = std::fabs(x - cx), ay = std::fabs(y - cy);
            return ax <= r && ay <= r && !(ax <= ri && ay <= ri);
        });
        break;
    }
    }
}

void ps_badge(Painter &p, float cx, float cy, float r, PsShape sh) {
    p.circle(cx, cy, r * 1.06f, kRim);
    p.circle(cx, cy, r, ps_color(sh));
    ps_symbol(p, cx, cy, r * 0.58f, sh);
}

void ps_badge_in_box(Painter &p, float x0, float y0, float x1, float y1, PsShape sh, bool clear_first) {
    if (clear_first) p.clear_rect(x0, y0, x1, y1);
    const float bw = x1 - x0, bh = y1 - y0;
    const float r = std::min(bw, bh) * 0.43f;
    ps_badge(p, (x0 + x1) * 0.5f, (y0 + y1) * 0.5f, r, sh);
}

/* PlayStation draws its symbols; Xbox and Nintendo draw letter badges (Nintendo swaps X/Y: triangle -> X, square -> Y). */
void face_badge_in_box(Painter &p, int theme, float x0, float y0, float x1, float y1, PsShape ps, char xbox_letter, char nin_letter, bool clear_first) {
    if (theme == BUTTON_ICONS_PLAYSTATION) ps_badge_in_box(p, x0, y0, x1, y1, ps, clear_first);
    else badge_in_box(p, x0, y0, x1, y1, theme == BUTTON_ICONS_NINTENDO ? nin_letter : xbox_letter, clear_first);
}

const char *select_label(int theme) { return theme == BUTTON_ICONS_XBOX ? "VIEW" : "SELECT"; }
const char *lb_label(int theme) { return theme == BUTTON_ICONS_XBOX ? "LB" : "L"; }
const char *rb_label(int theme) { return theme == BUTTON_ICONS_XBOX ? "RB" : "R"; }

/* ---- keyboard labels from the Controls bindings ---- */

std::string key_label(int vk) {
    if (vk <= 0) return "?";
    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) return std::string(1, (char)vk);
    switch (vk) {
    case VK_SPACE: return "SPACE";
    case VK_RETURN: return "ENTER";
    case VK_BACK: return "BACK";
    case VK_TAB: return "TAB";
    case VK_CONTROL: case VK_LCONTROL: case VK_RCONTROL: return "CTRL";
    case VK_SHIFT: case VK_LSHIFT: case VK_RSHIFT: return "SHIFT";
    case VK_MENU: case VK_LMENU: case VK_RMENU: return "ALT";
    case VK_ESCAPE: return "ESC";
    case VK_CAPITAL: return "CAPS";
    case VK_INSERT: return "INS";
    case VK_DELETE: return "DEL";
    case VK_HOME: return "HOME";
    case VK_END: return "END";
    case VK_PRIOR: return "PGUP";
    case VK_NEXT: return "PGDN";
    case VK_LEFT: return "<";
    case VK_RIGHT: return ">";
    case VK_UP: return "^";
    case VK_DOWN: return "V";
    case VK_NUMLOCK: return "NUM";
    case VK_SCROLL: return "SCR";
    case VK_PAUSE: return "PAUSE";
    case VK_SNAPSHOT: return "PRTSC";
    case VK_LWIN: case VK_RWIN: return "WIN";
    case VK_APPS: return "MENU";
    case VK_MULTIPLY: return "*";
    case VK_ADD: return "+";
    case VK_SUBTRACT: return "-";
    case VK_DECIMAL: return ".";
    case VK_DIVIDE: return "/";
    case VK_OEM_1: return ";";
    case VK_OEM_PLUS: return "=";
    case VK_OEM_COMMA: return ",";
    case VK_OEM_MINUS: return "-";
    case VK_OEM_PERIOD: return ".";
    case VK_OEM_2: return "/";
    case VK_OEM_3: return "`";
    case VK_OEM_4: return "[";
    case VK_OEM_5: return "\\";
    case VK_OEM_6: return "]";
    case VK_OEM_7: return "'";
    case VK_OEM_102: return "\\";
    default: break;
    }
    if (vk >= VK_F1 && vk <= VK_F24) return "F" + std::to_string(vk - VK_F1 + 1);
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) return "NUM" + std::to_string(vk - VK_NUMPAD0);
    /* Other layout-dependent keys: use the name Windows gives for the keyboard layout, keep the drawable ASCII characters. */
    wchar_t s[64] = {};
    const UINT scan = MapVirtualKeyW((UINT)vk, MAPVK_VK_TO_VSC);
    if (GetKeyNameTextW((LONG)(scan << 16), s, 64)) {
        std::string o;
        for (wchar_t ch : s) {
            if (!ch) break;
            if (ch >= 'a' && ch <= 'z') ch = (wchar_t)(ch - 'a' + 'A');
            if (ch == L' ' || glyph((char)ch)) o += (char)ch;
        }
        while (!o.empty() && o.front() == ' ') o.erase(o.begin());
        while (!o.empty() && o.back() == ' ') o.pop_back();
        if (!o.empty() && o.size() <= 8) return o;
    }
    return "K" + std::to_string(vk);
}

/* The launcher saves one primary key per action (slots 1/2 cleared). On a fresh config the defaults still carry the
 * convenience letters E (Confirm) and X (Cancel) next to Space/Backspace; show those letters instead of the long key names. */
int action_vk(int row) {
    const int k0 = bindings::load(row, 0), k1 = bindings::load(row, 1), k2 = bindings::load(row, 2);
    if ((k0 == VK_SPACE || k0 == VK_BACK) && k1) return k1;
    if (k0) return k0;
    if (k1) return k1;
    if (k2) return k2;
    return 0;
}
std::string action_label(int row) { return key_label(action_vk(row)); }

/* Rectangular keycap with an anti-aliased outline and an auto-fitted label. */
void keycap(Painter &p, float x0, float y0, float x1, float y1, const char *label) {
    const float bw = x1 - x0, bh = y1 - y0;
    const float m = std::min(bw, bh) * 0.07f;
    const float ax0 = x0 + m, ay0 = y0 + m, ax1 = x1 - m, ay1 = y1 - m;
    const float w = ax1 - ax0, h = ay1 - ay0;
    const float mn = std::min(w, h);
    const float rad = mn * 0.17f;
    const float line = std::max(0.8f, mn * 0.055f);
    p.rrect(ax0, ay0, ax1, ay1, rad, kKeyRim);
    p.rrect(ax0 + line * 0.5f, ay0 + line * 0.5f, ax1 - line * 0.5f, ay1 - line * 0.5f, std::max(0.5f, rad - line * 0.5f), kKeyEdge);
    p.rrect(ax0 + line * 1.15f, ay0 + line * 1.15f, ax1 - line * 1.15f, ay1 - line * 1.15f, std::max(0.5f, rad - line * 1.15f), kKeyFace);
    p.rrect(ax0 + line * 2.f, ay0 + line * 2.f, ax1 - line * 2.f, ay0 + h * 0.42f, std::max(0.5f, rad - line * 2.f), kKeyFaceHi);
    const float pad = line * 2.6f;
    const float tx0 = ax0 + pad, ty0 = ay0 + pad, tx1 = ax1 - pad, ty1 = ay1 - pad;
    p.text_fit(tx0, ty0, tx1, ty1, label, (ty1 - ty0) * 0.72f, kWhite);
}

void keycap_in_box(Painter &p, float x0, float y0, float x1, float y1, const std::string &label, bool clear_first) {
    if (clear_first) p.clear_rect(x0, y0, x1, y1);
    const float bw = x1 - x0, bh = y1 - y0;
    const float side = std::min(bw, bh) * 0.92f;
    const float cx = (x0 + x1) * 0.5f, cy = (y0 + y1) * 0.5f;
    keycap(p, cx - side * 0.5f, cy - side * 0.5f, cx + side * 0.5f, cy + side * 0.5f, label.c_str());
}

void pill(Painter &p, float x0, float y0, float x1, float y1, const char *label) {
    const float bw = x1 - x0, bh = y1 - y0;
    const float margin = std::min(bw, bh) * 0.065f;
    const float ax0 = x0 + margin, ay0 = y0 + margin, ax1 = x1 - margin, ay1 = y1 - margin;
    const float w = ax1 - ax0, h = ay1 - ay0;
    const float rad = std::min(h * 0.38f, w * 0.25f);
    const float bwid = std::min(h * 0.085f, 2.8f);
    p.rrect(ax0, ay0, ax1, ay1, rad, kPillBorder);
    p.rrect(ax0 + bwid, ay0 + bwid, ax1 - bwid, ay1 - bwid, std::max(0.5f, rad - bwid), kPillFill);
    const int n = (int)strlen(label);
    if (!n) return;
    const float pad = h * 0.14f;
    const float maxw = w - 2.f * bwid - 2.f * pad;
    const float per_cap = (n * 6 - 1) / 7.f;
    const float cap = std::min(h * 0.52f, maxw / per_cap);
    p.text((ax0 + ax1) * 0.5f, (ay0 + ay1) * 0.5f, label, cap, kWhite);
}

void start_symbol(Painter &p, float x0, float y0, float x1, float y1) {
    const float bw = x1 - x0, bh = y1 - y0, s = std::min(bw, bh);
    const float m = s * 0.04f;
    const float ax0 = x0 + m, ay0 = y0 + m, ax1 = x1 - m, ay1 = y1 - m;
    const float rad = s * 0.26f, bwid = std::max(1.2f, s * 0.06f);
    p.rrect(ax0, ay0, ax1, ay1, rad, kPillBorder);
    p.rrect(ax0 + bwid, ay0 + bwid, ax1 - bwid, ay1 - bwid, std::max(0.5f, rad - bwid), kPillFill);
    const float cx = (ax0 + ax1) * 0.5f, cy = (ay0 + ay1) * 0.5f;
    const float lw = s * 0.40f, lh = s * 0.085f, gap = s * 0.14f;
    for (int i = -1; i <= 1; i++) p.rrect(cx - lw * 0.5f, cy + i * (lh + gap) - lh * 0.5f, cx + lw * 0.5f, cy + i * (lh + gap) + lh * 0.5f, lh * 0.45f, kWhite);
}

void stick_symbol(Painter &p, float x0, float y0, float x1, float y1) {
    p.clear_rect(x0, y0, x1, y1);
    const float s = std::min(x1 - x0, y1 - y0), cx = (x0 + x1) * 0.5f, cy = (y0 + y1) * 0.5f;
    const float r = s * 0.43f;
    p.circle(cx, cy, r, kPillBorder);
    p.circle(cx, cy, r * 0.88f, kPillFill);
    p.circle(cx, cy, r * 0.38f, Col{226, 231, 241, 255});
    p.text(cx, cy + r * 0.02f, "L", r * 0.50f, kInk);
}

/* ---- sheets ---- */

void draw_main_sheet(Painter &p, int theme) {
    /* 512x256 design space (4x the 128x64 PSP sheet). Same boxes as tools/mods/mod_xbox_buttons.py. */
    const bool kbd = theme == BUTTON_ICONS_KEYBOARD;
    if (kbd) {
        keycap_in_box(p, 65, 0, 127, 54, action_label(7), true);       /* triangle -> Triangle binding */
        keycap_in_box(p, 0, 45, 63, 100, action_label(6), true);       /* square   -> Square binding */
        keycap_in_box(p, 125, 48, 186, 102, action_label(5), true);    /* circle   -> Cancel binding */
        keycap_in_box(p, 65, 93, 127, 148, action_label(4), true);     /* cross    -> Confirm binding */
        p.clear_rect(376, 0, 480, 44); keycap(p, 376, 0, 480, 44, action_label(10).c_str());
        p.clear_rect(376, 44, 480, 88); keycap(p, 376, 44, 480, 88, action_label(11).c_str());
        p.clear_rect(376, 88, 480, 132); keycap(p, 376, 88, 480, 132, action_label(8).c_str());
        p.clear_rect(376, 132, 480, 176); keycap(p, 376, 132, 480, 176, action_label(9).c_str());
        return;
    }
    /* triangle (top) -> PS triangle / Xbox Y / Nintendo X; square (left) -> PS square / Xbox X / Nintendo Y */
    face_badge_in_box(p, theme, 65, 0, 127, 54, PS_TRI, 'Y', 'X', true);
    face_badge_in_box(p, theme, 0, 45, 63, 100, PS_SQ, 'X', 'Y', true);
    face_badge_in_box(p, theme, 125, 48, 186, 102, PS_CI, 'B', 'B', true);
    face_badge_in_box(p, theme, 65, 93, 127, 148, PS_X, 'A', 'A', true);
    p.clear_rect(376, 0, 480, 44); pill(p, 376, 0, 480, 44, "START");
    p.clear_rect(376, 44, 480, 88); pill(p, 376, 44, 480, 88, select_label(theme));
    p.clear_rect(376, 88, 480, 132); pill(p, 376, 88, 480, 132, lb_label(theme));
    p.clear_rect(376, 132, 480, 176); pill(p, 376, 132, 480, 176, rb_label(theme));
}

void draw_small_tri(Painter &p, int theme) {
    /* 64x64 design space (4x the 16x16 PSP icon): whole sheet is the small triangle prompt. */
    p.clear_rect(0, 0, 64, 64);
    if (theme == BUTTON_ICONS_KEYBOARD) keycap(p, 0, 0, 64, 64, action_label(7).c_str());
    else if (theme == BUTTON_ICONS_PLAYSTATION) ps_badge(p, 32, 32, 27.5f, PS_TRI);
    else badge(p, 32, 32, 27.5f, theme == BUTTON_ICONS_NINTENDO ? 'X' : 'Y');
}

void draw_start_help(Painter &p, int theme) {
    /* 512x256 design space. Bottom-left 'START ?' prompt of the duel corner. */
    p.clear_rect(0, 200, 172, 256);
    if (theme == BUTTON_ICONS_KEYBOARD) keycap(p, 8, 206, 112, 254, action_label(10).c_str());
    else start_symbol(p, 78, 206, 126, 254);
    p.text(148, 229, "?", 31, kYellow);
}

void draw_help_sheet(Painter &p, int theme) {
    /* 256x256 design space (4x the 64x64 Help sheet). Boxes are native coordinates * 4, cleared with the same 1 native px margin. */
    const bool kbd = theme == BUTTON_ICONS_KEYBOARD;
    p.clear_rect(48, 68, 112, 132);
    if (kbd) keycap_in_box(p, 52, 72, 108, 128, action_label(7), false);
    else face_badge_in_box(p, theme, 52, 72, 108, 128, PS_TRI, 'Y', 'X', false);
    p.clear_rect(108, 68, 172, 132);
    if (kbd) keycap_in_box(p, 112, 72, 168, 128, action_label(5), false);
    else face_badge_in_box(p, theme, 112, 72, 168, 128, PS_CI, 'B', 'B', false);
    p.clear_rect(168, 68, 232, 132);
    if (kbd) keycap_in_box(p, 172, 72, 228, 128, action_label(4), false);
    else face_badge_in_box(p, theme, 172, 72, 228, 128, PS_X, 'A', 'A', false);
    p.clear_rect(180, 136, 256, 212);
    if (kbd) keycap_in_box(p, 184, 140, 252, 208, "MOVE", false);
    else stick_symbol(p, 184, 140, 252, 208);
    p.clear_rect(0, 136, 116, 188);
    if (kbd) keycap(p, 0, 140, 112, 184, action_label(10).c_str());
    else pill(p, 0, 140, 112, 184, "START");
    p.clear_rect(0, 180, 96, 232);
    if (kbd) keycap(p, 0, 184, 92, 228, action_label(8).c_str());
    else pill(p, 0, 184, 92, 228, lb_label(theme));
    p.clear_rect(88, 180, 188, 232);
    if (kbd) keycap(p, 92, 184, 184, 228, action_label(9).c_str());
    else pill(p, 92, 184, 184, 228, rb_label(theme));
}

void draw_field_hud(Painter &p, int theme) {
    /* 1024x512 design space (4x the 256x128 field HUD sheet 'date_and_time'). */
    const bool kbd = theme == BUTTON_ICONS_KEYBOARD;
    if (kbd) {
        keycap_in_box(p, 233, 127, 297, 182, action_label(7), true);   /* triangle -> Triangle binding */
        keycap_in_box(p, 167, 171, 233, 233, action_label(6), true);   /* square   -> Square binding */
        keycap_in_box(p, 289, 171, 356, 233, action_label(5), true);   /* circle   -> Cancel binding */
        keycap_in_box(p, 229, 217, 298, 278, action_label(4), true);   /* cross    -> Confirm binding */
        p.clear_rect(354, 126, 449, 172); keycap(p, 354, 126, 449, 172, action_label(9).c_str());   /* R tab -> R shoulder key */
        keycap(p, 946, 417, 1014, 486, action_label(6).c_str());   /* square PDA button in the phone corner: cover the disc */
        return;
    }
    face_badge_in_box(p, theme, 233, 127, 297, 182, PS_TRI, 'Y', 'X', true);   /* triangle */
    face_badge_in_box(p, theme, 167, 171, 233, 233, PS_SQ, 'X', 'Y', true);   /* square */
    face_badge_in_box(p, theme, 289, 171, 356, 233, PS_CI, 'B', 'B', true);    /* circle */
    face_badge_in_box(p, theme, 229, 217, 298, 278, PS_X, 'A', 'A', true);    /* cross */
    p.clear_rect(354, 126, 449, 172); pill(p, 354, 126, 449, 172, rb_label(theme));   /* R tab -> RB / R */
    /* square PDA button in the phone corner: overlay the badge without clearing the phone behind it */
    if (theme == BUTTON_ICONS_PLAYSTATION) ps_badge(p, 980, 451.5f, 28, PS_SQ);
    else badge(p, 980, 451.5f, 28, theme == BUTTON_ICONS_NINTENDO ? 'Y' : 'X');
}

}  // namespace

static int g_theme = -1;
int button_icons_theme(void) {
    if (g_theme < 0) g_theme = load_theme();
    return g_theme;
}

void button_icons_set_theme(int theme) {
    if (theme < 0 || theme > 3) return;
    if (theme == button_icons_theme()) return;
    g_theme = theme;
    const std::wstring ini = app_ini_path();
    WritePrivateProfileStringW(L"graficos", L"icones_controle", std::to_wstring(theme).c_str(), ini.c_str());
    fprintf(stderr, "[icones] layout dos botoes: %d (PlayStation 0, Xbox 1, Nintendo 2, Keyboard 3)\n", theme);
}

bool button_icons_sheet(uint32_t hash) {
    return hash == HASH_SHEET || hash == HASH_SMALL_TRI || hash == HASH_START_HELP || hash == HASH_HELP_SHEET || hash == HASH_FIELD_HUD;
}
bool button_icons_target(uint32_t hash) {
    if (button_icons_theme() == BUTTON_ICONS_PLAYSTATION) return false;
    return button_icons_sheet(hash);
}

void button_icons_apply(int w, int h, uint32_t *rgba, uint32_t hash) {
    if (!rgba || w <= 0 || h <= 0 || !button_icons_sheet(hash)) return;
    const int theme = button_icons_theme();
    switch (hash) {
    case HASH_SHEET: { Painter p(w, h, rgba, 512.f, 256.f); draw_main_sheet(p, theme); break; }
    case HASH_SMALL_TRI: { Painter p(w, h, rgba, 64.f, 64.f); draw_small_tri(p, theme); break; }
    case HASH_START_HELP: { Painter p(w, h, rgba, 512.f, 256.f); draw_start_help(p, theme); break; }
    case HASH_HELP_SHEET: { Painter p(w, h, rgba, 256.f, 256.f); draw_help_sheet(p, theme); break; }
    case HASH_FIELD_HUD: { Painter p(w, h, rgba, 1024.f, 512.f); draw_field_hud(p, theme); break; }
    default: break;
    }
}
