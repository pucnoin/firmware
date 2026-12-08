#include "oled_canvas.h"
#include "oled_font.h"
#include <cmath>
#include <cstdlib>

namespace oled {

void Canvas::line(int x0, int y0, int x1, int y1, uint8_t c) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        pixel(x0, y0, c);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

void Canvas::circle(int cx, int cy, int r, uint8_t c) {
    int x = r, y = 0, err = 1 - r;
    while (x >= y) {
        pixel(cx + x, cy + y, c); pixel(cx + y, cy + x, c);
        pixel(cx - y, cy + x, c); pixel(cx - x, cy + y, c);
        pixel(cx - x, cy - y, c); pixel(cx - y, cy - x, c);
        pixel(cx + y, cy - x, c); pixel(cx + x, cy - y, c);
        y++;
        if (err < 0) err += 2 * y + 1;
        else { x--; err += 2 * (y - x) + 1; }
    }
}

void Canvas::fillCircle(int cx, int cy, int r, uint8_t c) {
    for (int dy = -r; dy <= r; dy++) {
        int dx = (int)floorf(sqrtf((float)(r * r - dy * dy)) + 0.5f);
        hline(cx - dx, cy + dy, 2 * dx + 1, c);
    }
}

void Canvas::arc(float cx, float cy, float r, float a0, float a1, uint8_t c) {
    float step = 90.0f / (r * 1.6f + 1.0f);
    if (step < 0.8f) step = 0.8f;
    for (float a = a0; a <= a1 + 0.01f; a += step) {
        float rad = a * 0.0174532925f;
        pixel((int)lroundf(cx + r * cosf(rad)), (int)lroundf(cy - r * sinf(rad)), c);
    }
}

void Canvas::fillRoundRect(int x, int y, int w, int h, int r, uint8_t c) {
    if (r * 2 > w) r = w / 2;
    if (r * 2 > h) r = h / 2;
    for (int j = 0; j < h; j++) {
        int inset = 0;
        if (j < r) inset = r - (int)floorf(sqrtf((float)(r * r - (r - j - 0.5f) * (r - j - 0.5f))) + 0.5f);
        else if (j >= h - r) {
            int jj = h - 1 - j;
            inset = r - (int)floorf(sqrtf((float)(r * r - (r - jj - 0.5f) * (r - jj - 0.5f))) + 0.5f);
        }
        hline(x + inset, y + j, w - 2 * inset, c);
    }
}

void Canvas::roundRect(int x, int y, int w, int h, int r, uint8_t c) {
    // outline = filled shape minus a smaller filled shape (cheap and exact enough at this size)
    fillRoundRect(x, y, w, h, r, c);
    if (w > 2 && h > 2) fillRoundRect(x + 1, y + 1, w - 2, h - 2, r > 0 ? r - 1 : 0, c == XOR ? (uint8_t)XOR : (uint8_t)(c ? BLACK : WHITE));
}

void Canvas::checker(int x, int y, int w, int h, uint8_t c) {
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++)
            if (((x + i) + (y + j)) & 1) pixel(x + i, y + j, c);
}

static int glyphIndex(uint32_t cp) {
    int lo = 0, hi = FONT_COUNT - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (FONT_CP[mid] == cp) return mid;
        if (FONT_CP[mid] < cp) lo = mid + 1;
        else hi = mid - 1;
    }
    return -1;
}

static uint32_t nextCp(const char *&s) {
    uint8_t b = (uint8_t)*s++;
    if (b < 0x80) return b;
    int n = (b >= 0xF0) ? 3 : (b >= 0xE0) ? 2 : (b >= 0xC0) ? 1 : 0;
    uint32_t cp = b & (0x3F >> n);
    while (n-- > 0 && ((uint8_t)*s & 0xC0) == 0x80) cp = (cp << 6) | ((uint8_t)*s++ & 0x3F);
    return cp;
}

int Canvas::text(int x, int y, const char *s, uint8_t c, bool dim) {
    int x0 = x;
    while (s && *s) {
        uint32_t cp = nextCp(s);
        int gi = glyphIndex(cp);
        if (gi < 0) gi = glyphIndex('?');
        if (x + FONT_W > cx0 && x < cx1) {
            for (int r = 0; r < FONT_H; r++) {
                uint8_t row = FONT_DATA[gi][r];
                if (!row) continue;
                for (int col = 0; col < FONT_W; col++)
                    if (row & (1 << (FONT_W - 1 - col))) {
                        int px = x + col, py = y - FONT_CAP_TOP + r;
                        if (dim && ((px + py) & 1)) continue;
                        pixel(px, py, c);
                    }
            }
        }
        x += FONT_W;
    }
    return x - x0;
}

int Canvas::textChars(const char *s) {
    int n = 0;
    while (s && *s) { nextCp(s); n++; }
    return n;
}

int Canvas::textWidth(const char *s) { return textChars(s) * FONT_W; }

std::string Canvas::fit(const char *s, int maxWidth) const {
    if (textWidth(s) <= maxWidth) return s;
    int maxChars = maxWidth / FONT_W - 1;
    if (maxChars < 1) return "";
    std::string out;
    const char *p = s;
    for (int i = 0; i < maxChars && *p; i++) {
        const char *st = p;
        nextCp(p);
        out.append(st, p - st);
    }
    return out + "~";
}

} // namespace oled
