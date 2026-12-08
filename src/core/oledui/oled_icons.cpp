#include "oled_icons.h"
#include <cmath>

namespace oled {

namespace {

struct Pen {
    Canvas &c;
    int ox, oy; // top-left of the 32x32 design box in screen coordinates
    float k;    // scale (size / 32)
    uint8_t col;
    int px(float v) const { return ox + (int)lroundf(v * k); }
    int py(float v) const { return oy + (int)lroundf(v * k); }
    int pr(float v) const { int r = (int)lroundf(v * k); return r < 1 ? 1 : r; }

    void line(float x0, float y0, float x1, float y1, bool thick = false) {
        c.line(px(x0), py(y0), px(x1), py(y1), col);
        if (thick && k > 0.7f) {
            c.line(px(x0) + 1, py(y0), px(x1) + 1, py(y1), col);
            c.line(px(x0), py(y0) + 1, px(x1), py(y1) + 1, col);
        }
    }
    void poly(const float *p, int n, bool thick = false) {
        for (int i = 0; i + 1 < n; i++) line(p[2 * i], p[2 * i + 1], p[2 * i + 2], p[2 * i + 3], thick);
    }
    void rect(float x, float y, float w, float h) { c.rect(px(x), py(y), pr(w) + 1, pr(h) + 1, col); }
    void fillRect(float x, float y, float w, float h) { c.fillRect(px(x), py(y), pr(w), pr(h), col); }
    void rrect(float x, float y, float w, float h, float r) {
        c.roundRect(px(x), py(y), pr(w), pr(h), (int)lroundf(r * k), col);
    }
    void circle(float x, float y, float r) { c.circle(px(x), py(y), pr(r), col); }
    void disc(float x, float y, float r) { c.fillCircle(px(x), py(y), pr(r), col); }
    void arc(float x, float y, float r, float a0, float a1, bool thick = false) {
        float fx = ox + x * k, fy = oy + y * k, fr = r * k;
        c.arc(fx, fy, fr, a0, a1, col);
        if (thick && k > 0.7f) c.arc(fx, fy, fr + 1, a0, a1, col);
    }
};

bool starts(const std::string &s, const char *p) { return s.rfind(p, 0) == 0; }

void iconWifi(Pen &p) {
    p.arc(16, 27, 22, 45, 135, true);
    p.arc(16, 27, 15, 45, 135, true);
    p.arc(16, 27, 8, 45, 135, true);
    p.disc(16, 27, 2.5f);
}
void iconBle(Pen &p) {
    const float pts[] = {8, 22, 23, 9, 16, 3, 16, 29, 23, 23, 8, 10};
    p.poly(pts, 6, true);
}
void iconRf(Pen &p) {
    p.disc(16, 9, 2.5f);
    p.line(16, 12, 11, 29, true);
    p.line(16, 12, 21, 29, true);
    p.line(13, 22, 19, 22);
    p.arc(16, 9, 7, 140, 220, true);
    p.arc(16, 9, 7, -40, 40, true);
    p.arc(16, 9, 12, 140, 220, true);
    p.arc(16, 9, 12, -40, 40, true);
}
void iconNrf(Pen &p) {
    p.rect(9, 11, 14, 14);
    p.rect(12, 14, 8, 8);
    for (int i = 0; i < 3; i++) {
        float o = 12.5f + i * 4.5f;
        p.line(o, 7, o, 11);
        p.line(o, 25, o, 29);
        p.line(5, o + 1, 9, o + 1);
        p.line(23, o + 1, 27, o + 1);
    }
    p.arc(16, 6, 4, 50, 130);
}
void iconLora(Pen &p) {
    p.disc(7, 16, 2.5f);
    p.arc(7, 16, 8, -50, 50, true);
    p.arc(7, 16, 14, -50, 50, true);
    p.arc(7, 16, 20, -45, 45, true);
}
void iconFm(Pen &p) {
    p.rrect(3, 11, 26, 18, 3);
    p.line(22, 11, 28, 3, true);
    p.circle(11, 20, 5);
    p.disc(11, 20, 1.5f);
    p.line(19, 16, 26, 16);
    p.line(19, 20, 26, 20);
    p.line(19, 24, 26, 24);
}
void iconIr(Pen &p) {
    p.rrect(11, 10, 10, 20, 3);
    p.disc(16, 15, 2);
    p.disc(16, 21, 1.5f);
    p.disc(16, 26, 1.5f);
    p.arc(16, 10, 5, 50, 130);
    p.arc(16, 10, 9, 45, 135);
    p.arc(16, 10, 13, 45, 135);
}
void iconEth(Pen &p) {
    p.rect(6, 7, 20, 16);
    p.fillRect(11, 22, 10, 3);
    for (int i = 0; i < 4; i++) p.line(10 + i * 4, 7, 10 + i * 4, 12, true);
    p.line(16, 25, 16, 30, true);
}
void iconGps(Pen &p) {
    p.circle(16, 12, 9);
    p.circle(16, 12, 8);
    p.line(8.5f, 17, 16, 30, true);
    p.line(23.5f, 17, 16, 30, true);
    p.disc(16, 12, 3);
}
void iconFiles(Pen &p) {
    p.rect(3, 9, 26, 19);
    p.rect(3, 5, 11, 5);
    p.line(3, 13, 29, 13);
}
void iconScripts(Pen &p) {
    const float l[] = {12, 9, 5, 16, 12, 23};
    const float r[] = {20, 9, 27, 16, 20, 23};
    p.poly(l, 3, true);
    p.poly(r, 3, true);
    p.line(18, 6, 14, 26, true);
}
void iconClock(Pen &p) {
    p.circle(16, 16, 14);
    p.circle(16, 16, 13);
    p.line(16, 16, 16, 6, true);
    p.line(16, 16, 23, 19, true);
    p.disc(16, 16, 1.5f);
}
void iconOthers(Pen &p) {
    p.rect(4, 4, 10, 10);
    p.rect(18, 4, 10, 10);
    p.rect(4, 18, 10, 10);
    p.fillRect(18, 18, 10, 10);
}
void iconConfig(Pen &p) {
    for (int i = 0; i < 8; i++) {
        float a = i * 0.7853982f;
        float cx = cosf(a), sy = sinf(a);
        p.line(16 + cx * 10, 16 + sy * 10, 16 + cx * 14.5f, 16 + sy * 14.5f, true);
    }
    p.circle(16, 16, 10);
    p.circle(16, 16, 9);
    p.circle(16, 16, 4);
}
void iconRfid(Pen &p) {
    p.rrect(3, 9, 20, 14, 3);
    p.rect(7, 13, 6, 5);
    p.arc(21, 16, 5, -50, 50, true);
    p.arc(21, 16, 9, -50, 50, true);
    p.arc(21, 16, 13, -45, 45, true);
}
void iconConnect(Pen &p) {
    p.circle(11, 16, 8);
    p.circle(21, 16, 8);
    p.disc(11, 16, 2);
    p.disc(21, 16, 2);
}
void iconGeneric(Pen &p) {
    p.rrect(4, 4, 24, 24, 4);
    p.rect(14, 8, 4, 4);
    p.fillRect(14, 14, 4, 10);
}

} // namespace

void drawMenuIcon(Canvas &c, const std::string &name, int cx, int cy, int size, uint8_t col) {
    Pen p{c, cx - size / 2, cy - size / 2, size / 32.0f, col};
    if (starts(name, "WiFi") || starts(name, "Wi-Fi")) iconWifi(p);
    else if (starts(name, "BLE") || starts(name, "Bluetooth")) iconBle(p);
    else if (name == "RF") iconRf(p);
    else if (starts(name, "NRF")) iconNrf(p);
    else if (starts(name, "LoRa")) iconLora(p);
    else if (starts(name, "FM")) iconFm(p);
    else if (name == "IR") iconIr(p);
    else if (starts(name, "Ethernet")) iconEth(p);
    else if (starts(name, "GPS")) iconGps(p);
    else if (starts(name, "Files") || starts(name, "File")) iconFiles(p);
    else if (starts(name, "JS") || starts(name, "Script")) iconScripts(p);
    else if (starts(name, "Clock")) iconClock(p);
    else if (starts(name, "Others") || starts(name, "Other")) iconOthers(p);
    else if (starts(name, "Config")) iconConfig(p);
    else if (starts(name, "RFID")) iconRfid(p);
    else if (starts(name, "Connect")) iconConnect(p);
    else iconGeneric(p);
}

void drawWifiGlyph(Canvas &c, int x, int y, int bars, bool connected) {
    // 4 ascending bars, 2px wide, 1px gap; y = top of the 8px high glyph
    for (int i = 0; i < 4; i++) {
        int h = 2 + i * 2;
        int bx = x + i * 3, by = y + 8 - h;
        if (connected && i < bars) c.fillRect(bx, by, 2, h, WHITE);
        else c.hline(bx, y + 7, 2, WHITE);
    }
    if (!connected) { c.line(x, y, x + 10, y + 7, WHITE); }
}

void drawWebGlyph(Canvas &c, int x, int y) {
    c.rect(x, y, 10, 7, WHITE);
    c.hline(x + 3, y + 7, 4, WHITE);
    c.fillRect(x + 2, y + 2, 2, 3, WHITE);
    c.fillRect(x + 5, y + 2, 3, 3, WHITE);
}

void drawSpinner(Canvas &c, int cx, int cy, int r, float phase) {
    for (int i = 0; i < 8; i++) {
        float a = (i / 8.0f) * 6.2831853f;
        int x = cx + (int)lroundf(cosf(a) * r), y = cy + (int)lroundf(sinf(a) * r);
        // trail: dot i is bigger the closer it is behind the head
        float d = phase * 8.0f - i;
        while (d < 0) d += 8;
        while (d >= 8) d -= 8;
        if (d < 1.5f) c.fillCircle(x, y, 2, WHITE);
        else if (d < 4.0f) c.fillRect(x - 1, y - 1, 3, 3, WHITE);
        else c.pixel(x, y, WHITE);
    }
}

} // namespace oled
