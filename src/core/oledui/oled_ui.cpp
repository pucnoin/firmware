#include "oled_ui.h"
#include "oled_icons.h"
#include <cmath>
#include <cstdio>
#include <vector>

namespace oled {

// word-wrap into at most `maxLines` lines of `cols` chars (last line gets '~' if cut)
static std::vector<std::string> wrapLines(const std::string &s, int cols, int maxLines) {
    std::vector<std::string> out;
    std::string cur;
    size_t i = 0;
    while (i < s.size()) {
        size_t j = s.find(' ', i);
        std::string w = s.substr(i, j == std::string::npos ? std::string::npos : j - i);
        i = (j == std::string::npos) ? s.size() : j + 1;
        std::string trial = cur.empty() ? w : cur + " " + w;
        if (Canvas::textChars(trial.c_str()) <= cols) { cur = trial; continue; }
        if (!cur.empty()) { out.push_back(cur); cur.clear(); }
        cur = w;
    }
    if (!cur.empty()) out.push_back(cur);
    if ((int)out.size() > maxLines) {
        out.resize(maxLines);
        out.back() += "~";
    }
    return out;
}

static const int BAR_H = 11;   // status bar height (line at y = 10)
static const int ROW_H = 10;   // list row pitch
static const int ROWS = 5;     // visible rows
static const int LIST_Y = 12;  // first row top
static const uint32_t TOAST_MS = 2600;
static const uint32_t DIM_AFTER_MS = 60000;

Ui::Ui() {}

float Ui::approach(float cur, float target, float dtMs, float tauMs) {
    float a = 1.0f - expf(-dtMs / tauMs);
    float v = cur + (target - cur) * a;
    if (fabsf(target - v) < 0.01f) v = target;
    return v;
}

Canvas &Ui::frame(uint32_t now) {
    if (!startMs) { startMs = now; lastFrame = now; lastActivity = now; }
    float dt = (float)(now - lastFrame);
    if (dt < 1) dt = 1;
    if (dt > 200) dt = 200;
    lastFrame = now;

    // --- react to shared state ---
    uint32_t ep = nav::epoch();
    if (ep != seenEpoch) {
        seenEpoch = ep;
        nav::copyMenu(menu);
        lastActivity = now;
    }
    uint32_t ks = nav::keySeq();
    if (ks != seenKeySeq) {
        seenKeySeq = ks;
        lastActivity = now;
        if (nav::lastKeySource() == nav::SRC_WEB) webFlashUntil = now + 700;
    }
    uint32_t ss = nav::selSeq();
    if (ss != seenSel) { seenSel = ss; selChangedAt = now; lastActivity = now; }

    std::string t;
    uint8_t lvl;
    uint32_t age;
    if (nav::getToast(seenToast, t, lvl, age)) {
        toastText = t;
        toastLevel = lvl;
        toastStart = now - (age > 200 ? 200 : age);
        lastActivity = now;
    }

    contrast = (now - lastActivity > DIM_AFTER_MS) ? 0x10 : 0xCF;

    cv.resetClip();
    cv.clear();

    bool haveMenu = menu.items.size() > 0 && seenEpoch != 0 && ep != 0;
    if (!haveMenu || (now - startMs) < bootHoldMs) {
        drawBoot(now);
        return cv;
    }

    bool showBusy = nav::busy() && (now - selChangedAt > 150); // short transitions never flash the spinner
    if (showBusy) {
        drawStatusBar(now);
        drawBusy(now);
    } else if (menu.kind == nav::MK_MAIN) {
        drawStatusBar(now);
        drawMain(dt);
    } else {
        drawStatusBar(now);
        drawList(now, dt);
    }
    drawToast(now);
    return cv;
}

void Ui::drawBoot(uint32_t now) {
    const char *l0 = "PUCI'S";
    cv.text((Canvas::W - Canvas::textWidth(l0)) / 2, 4, l0, WHITE);
    // "BRUCE" at 2x (pixel replication of a temporary 1x render)
    const char *l1 = "BRUCE";
    Canvas tmp;
    tmp.text(0, 3, l1, WHITE);
    int tw = Canvas::textWidth(l1);
    int ox = (Canvas::W - tw * 2) / 2;
    for (int y = 0; y < 12; y++)
        for (int x = 0; x < tw; x++)
            if (tmp.get(x, y)) cv.fillRect(ox + x * 2, 12 + (y - 3) * 2 + 4, 2, 2, WHITE);
    const char *l2 = "OLED + WEBUI EDITION";
    cv.text((Canvas::W - Canvas::textWidth(l2)) / 2, 40, l2, WHITE);
    float p = (float)(now - startMs) / (float)bootHoldMs;
    if (p > 1) p = 1;
    cv.rect(24, 54, 80, 6, WHITE);
    cv.fillRect(26, 56, (int)(76 * p), 2, WHITE);
}

void Ui::drawStatusBar(uint32_t now) {
    // left: title
    std::string title = menu.title.empty() ? (menu.kind == nav::MK_MAIN ? "BRUCE" : "Menu") : menu.title;
    if (menu.kind == nav::MK_MAIN) title = "BRUCE";
    if (nav::busy() && (now - selChangedAt > 150)) title = nav::busyLabel();

    int right = Canvas::W - 1;
    // wifi glyph
    int bars = !st.wifi ? 0 : (st.rssi > -55 ? 4 : st.rssi > -65 ? 3 : st.rssi > -75 ? 2 : 1);
    right -= 11;
    drawWifiGlyph(cv, right, 1, bars, st.wifi);
    // ws client glyph (blinks while a web key was just received)
    if (st.wsClients > 0) {
        right -= 13;
        bool flash = now < webFlashUntil && ((now / 90) & 1);
        if (flash) cv.fillRect(right - 1, 0, 13, 9, WHITE);
        drawWebGlyph(cv, right, 1);
        if (flash) cv.fillRect(right, 1, 11, 8, XOR);
    }
    // heap
    char buf[12];
    snprintf(buf, sizeof buf, "%uK", (unsigned)st.freeHeapKB);
    int hw = Canvas::textWidth(buf);
    right -= hw + 3;
    cv.text(right, 2, buf, WHITE);

    int avail = right - 6;
    cv.text(1, 2, cv.fit(title.c_str(), avail).c_str(), WHITE);
    cv.hline(0, 10, Canvas::W, WHITE);
}

void Ui::drawMain(float dt) {
    int n = (int)menu.items.size();
    int idx = nav::index();
    if (idx < 0 || idx >= n) idx = 0;

    if (!animInit) { carousel = (float)idx; animInit = true; }
    // shortest path on the ring
    float cur = fmodf(carousel, (float)n);
    if (cur < 0) cur += n;
    float diff = (float)idx - cur;
    if (diff > n / 2.0f) diff -= n;
    if (diff < -n / 2.0f) diff += n;
    float target = carousel + diff;
    carousel = approach(carousel, target, dt, 70.0f);

    cv.setClip(0, BAR_H, Canvas::W, 40);
    int base = (int)floorf(carousel);
    for (int k = base - 2; k <= base + 3; k++) {
        float off = (float)k - carousel; // -1..1 around the centre
        float ad = fabsf(off);
        if (ad > 2.2f) continue;
        int i = ((k % n) + n) % n;
        int size = ad < 0.5f ? 32 : (ad < 1.5f ? 20 : 12);
        // interpolate size smoothly between 32 -> 20 -> 12 by distance
        float s = 32.0f - fminf(ad, 1.0f) * 12.0f - fmaxf(0.0f, fminf(ad - 1.0f, 1.0f)) * 8.0f;
        size = (int)lroundf(s) & ~1;
        int x = 64 + (int)lroundf(off * 46.0f);
        int y = BAR_H + 20;
        drawMenuIcon(cv, menu.items[i].label, x, y, size, WHITE);
    }
    cv.resetClip();

    // name + counter
    const std::string &name = menu.items[idx].label;
    int w = Canvas::textWidth(name.c_str());
    int tx = (Canvas::W - w) / 2;
    cv.text(tx, 50, name.c_str(), WHITE);
    // arrows hint
    cv.fillRect(tx - 9, 48, 0, 0, WHITE);
    for (int i = 0; i < 3; i++) {
        cv.vline(tx - 8 + i, 49 + i, 5 - 2 * i, WHITE);
        cv.vline(tx + w + 8 - i, 49 + i, 5 - 2 * i, WHITE);
    }
    // page dots
    int gap = n > 14 ? 3 : 5;
    int total = (n - 1) * gap;
    int x0 = (Canvas::W - total) / 2;
    for (int i = 0; i < n; i++) {
        int dx = x0 + i * gap;
        if (i == idx) cv.fillRect(dx - 1, 61, 3, 3, WHITE);
        else cv.pixel(dx, 62, WHITE);
    }
}

void Ui::drawList(uint32_t now, float dt) {
    int n = (int)menu.items.size();
    int idx = nav::index();
    if (idx < 0) idx = 0;
    if (idx >= n) idx = n - 1;

    // scroll window: keep selection inside rows [1 .. ROWS-2] when possible
    float wantScroll = scroll;
    if ((float)idx < scroll + 1.0f) wantScroll = (float)idx - 1.0f;
    if ((float)idx > scroll + ROWS - 2.0f) wantScroll = (float)idx - (ROWS - 2.0f);
    float maxScroll = (float)(n > ROWS ? n - ROWS : 0);
    if (wantScroll < 0) wantScroll = 0;
    if (wantScroll > maxScroll) wantScroll = maxScroll;
    if (!animInit) { scroll = wantScroll; selY = (float)idx; animInit = true; }
    scroll = approach(scroll, wantScroll, dt, 90.0f);
    selY = approach(selY, (float)idx, dt, 60.0f);

    bool anyChecked = false;
    for (auto &it : menu.items) if (it.checked) { anyChecked = true; break; }

    int textRight = Canvas::W - (n > ROWS ? 6 : 1) - (anyChecked ? 11 : 0);
    int textLeft = 4;

    cv.setClip(0, LIST_Y - 1, Canvas::W, ROWS * ROW_H + 1);
    // highlight (eased) - drawn first, text is XOR'ed on top so overlap inverts smoothly
    int hy = LIST_Y + (int)lroundf((selY - scroll) * ROW_H);
    cv.fillRoundRect(1, hy, textRight + (anyChecked ? 11 : 0) - 1, ROW_H, 2, WHITE);

    int first = (int)floorf(scroll);
    for (int i = first; i <= first + ROWS && i < n; i++) {
        if (i < 0) continue;
        int ry = LIST_Y + (int)lroundf(((float)i - scroll) * ROW_H);
        const nav::Item &it = menu.items[i];
        bool sel = (i == idx);
        const char *lbl = it.label.c_str();
        int tw = Canvas::textWidth(lbl);
        int avail = textRight - textLeft;
        int tx = textLeft;
        if (sel && tw > avail) {
            // marquee: dwell 700 ms, then scroll left, pause at the end, loop
            int over = tw - avail;
            uint32_t t = now - selChangedAt;
            float pos = 0;
            if (t > 700) {
                float travel = (float)over;
                float run = (t - 700) * 0.028f; // px per ms
                float cycle = travel + 28.0f;
                float m = fmodf(run, cycle + 28.0f);
                pos = m < travel ? m : travel;
            }
            tx = textLeft - (int)pos;
            cv.setClip(textLeft - 1, LIST_Y - 1, avail + 2, ROWS * ROW_H + 1);
            cv.text(tx, ry + 2, lbl, XOR, !it.enabled);
            cv.setClip(0, LIST_Y - 1, Canvas::W, ROWS * ROW_H + 1);
        } else {
            std::string f = tw > avail ? cv.fit(lbl, avail) : std::string(lbl);
            cv.text(tx, ry + 2, f.c_str(), XOR, !it.enabled);
        }
        if (anyChecked) {
            int bx = Canvas::W - (n > ROWS ? 6 : 1) - 9, by = ry + 1;
            cv.rect(bx, by, 7, 7, XOR);
            if (it.checked) cv.fillRect(bx + 2, by + 2, 3, 3, XOR);
        }
    }
    cv.resetClip();

    // scrollbar
    if (n > ROWS) {
        int trackY = LIST_Y - 1, trackH = ROWS * ROW_H;
        cv.vline(Canvas::W - 3, trackY, trackH, WHITE);
        int th = trackH * ROWS / n;
        if (th < 5) th = 5;
        int ty = trackY + (int)((trackH - th) * (scroll / maxScroll));
        cv.fillRect(Canvas::W - 4, ty, 3, th, WHITE);
    }
}

void Ui::drawBusy(uint32_t now) {
    busyPhase = fmodf((now - startMs) / 900.0f, 1.0f);
    drawSpinner(cv, 20, 36, 8, busyPhase);
    std::string lbl = nav::busyLabel();
    // two-line wrap on the label
    int maxc = 15;
    std::string a = lbl, b;
    if ((int)Canvas::textChars(lbl.c_str()) > maxc) {
        size_t sp = lbl.rfind(' ', maxc);
        if (sp == std::string::npos || sp < 4) sp = maxc;
        a = lbl.substr(0, sp);
        b = lbl.substr(sp + (lbl[sp] == ' ' ? 1 : 0));
    }
    cv.text(38, b.empty() ? 30 : 24, cv.fit(a.c_str(), 88).c_str(), WHITE);
    if (!b.empty()) cv.text(38, 37, cv.fit(b.c_str(), 88).c_str(), WHITE);
    cv.text(38, 48, "BACK = wróć", WHITE);
}

void Ui::drawToast(uint32_t now) {
    if (toastText.empty()) return;
    uint32_t t = now - toastStart;
    if (t > TOAST_MS) { toastText.clear(); return; }
    float k = 1.0f; // slide in/out (ease) over 180 ms
    if (t < 180) k = t / 180.0f;
    else if (t > TOAST_MS - 180) k = (TOAST_MS - t) / 180.0f;
    k = 1.0f - (1.0f - k) * (1.0f - k);
    const int h = 24;
    int y = 62 - (int)lroundf((h - 2) * k) + (h - 24);
    y = 64 - (int)lroundf((h + 2) * k);
    cv.fillRoundRect(3, y, 122, h, 4, BLACK);
    cv.roundRect(3, y, 122, h, 4, WHITE);
    auto lines = wrapLines(toastText, 16, 2);
    const char *prefix = toastLevel == 3 ? "!" : toastLevel == 2 ? "?" : toastLevel == 1 ? "+" : "i";
    int ty = lines.size() > 1 ? y + 4 : y + 8;
    cv.text(8, lines.size() > 1 ? y + 9 : ty, prefix, WHITE);
    for (size_t i = 0; i < lines.size(); i++)
        cv.text(18, ty + (int)i * 10, cv.fit(lines[i].c_str(), 104).c_str(), WHITE);
}

} // namespace oled
