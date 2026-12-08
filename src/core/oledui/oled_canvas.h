/**
 * PUCI'S BRUCE - OLED + WEBUI EDITION
 * oled_canvas: 128x64 1-bit frame buffer in SSD1306/SH1106 page layout, with the drawing
 * primitives the OLED UI needs. Pure C++ (no Arduino) -> unit/visual-testable on a PC.
 */
#pragma once
#include <cstdint>
#include <cstring>
#include <string>

namespace oled {

enum Color : uint8_t { BLACK = 0, WHITE = 1, XOR = 2 };

class Canvas {
public:
    static const int W = 128, H = 64, PAGES = 8;

    Canvas() { clear(); }
    void clear() { memset(buf, 0, sizeof buf); }
    const uint8_t *page(int p) const { return buf[p]; }

    void setClip(int x, int y, int w, int h) {
        cx0 = x < 0 ? 0 : x;
        cy0 = y < 0 ? 0 : y;
        cx1 = x + w > W ? W : x + w;
        cy1 = y + h > H ? H : y + h;
    }
    void resetClip() { cx0 = 0; cy0 = 0; cx1 = W; cy1 = H; }

    void pixel(int x, int y, uint8_t c = WHITE) {
        if (x < cx0 || x >= cx1 || y < cy0 || y >= cy1) return;
        uint8_t m = 1 << (y & 7);
        uint8_t &b = buf[y >> 3][x];
        if (c == WHITE) b |= m;
        else if (c == BLACK) b &= ~m;
        else b ^= m;
    }
    bool get(int x, int y) const {
        if (x < 0 || x >= W || y < 0 || y >= H) return false;
        return buf[y >> 3][x] & (1 << (y & 7));
    }
    void hline(int x, int y, int w, uint8_t c = WHITE) { for (int i = 0; i < w; i++) pixel(x + i, y, c); }
    void vline(int x, int y, int h, uint8_t c = WHITE) { for (int i = 0; i < h; i++) pixel(x, y + i, c); }
    void fillRect(int x, int y, int w, int h, uint8_t c = WHITE) { for (int j = 0; j < h; j++) hline(x, y + j, w, c); }
    void rect(int x, int y, int w, int h, uint8_t c = WHITE) {
        if (w < 1 || h < 1) return;
        hline(x, y, w, c);
        hline(x, y + h - 1, w, c);
        if (h > 2) { vline(x, y + 1, h - 2, c); vline(x + w - 1, y + 1, h - 2, c); }
    }
    void line(int x0, int y0, int x1, int y1, uint8_t c = WHITE);
    void circle(int cx, int cy, int r, uint8_t c = WHITE);
    void fillCircle(int cx, int cy, int r, uint8_t c = WHITE);
    // degrees, 0 = right, counter-clockwise (y up). Draws 1px arc.
    void arc(float cx, float cy, float r, float a0, float a1, uint8_t c = WHITE);
    void fillRoundRect(int x, int y, int w, int h, int r, uint8_t c = WHITE);
    void roundRect(int x, int y, int w, int h, int r, uint8_t c = WHITE);
    // dithered 50% fill (checkerboard), used for "disabled"/dim looks
    void checker(int x, int y, int w, int h, uint8_t c = BLACK);

    // Text: x,y = top-left of the CAP height (accents go 3px above, descenders 2px below).
    // Returns the advance in pixels. dim = draw every other pixel (disabled look).
    int text(int x, int y, const char *utf8, uint8_t c = WHITE, bool dim = false);
    static int textWidth(const char *utf8);
    static int textChars(const char *utf8);
    std::string fit(const char *utf8, int maxWidth) const; // truncates with "~"

    uint8_t buf[PAGES][W];

private:
    int cx0 = 0, cy0 = 0, cx1 = W, cy1 = H;
};

} // namespace oled
