#include "nav_bus.h"
#include <cstdio>
#include <cstring>

#ifdef ARDUINO
#include <Arduino.h>
#else
#include <chrono>
#endif

namespace nav {

static std::mutex g_mx;
static Menu g_menu;
static uint32_t g_hash = 0;
static std::atomic<uint32_t> g_epoch{0};
static std::atomic<uint32_t> g_selSeq{0};
static std::atomic<int> g_index{0};
static std::atomic<bool> g_busy{false};
static std::string g_busyLabel;

static std::string g_toast;
static uint8_t g_toastLevel = 0;
static uint32_t g_toastSeq = 0;
static uint32_t g_toastAt = 0;

static std::atomic<uint32_t> g_keySeq{0};
static std::atomic<uint8_t> g_lastKey{K_NONE};
static std::atomic<uint8_t> g_lastSrc{SRC_BUTTON};

// small ring buffer for input events
struct Ev {
    Key k;
    Source s;
};
static const int QN = 16;
static Ev g_q[QN];
static int g_qh = 0, g_qt = 0;
static std::mutex g_qmx;

uint32_t nowMs() {
#ifdef ARDUINO
    return millis();
#else
    using namespace std::chrono;
    return (uint32_t)duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
#endif
}

uint32_t hashLabel(uint32_t h, const char *s) {
    if (!h) h = 2166136261u;
    for (; s && *s; ++s) {
        h ^= (uint8_t)*s;
        h *= 16777619u;
    }
    h ^= 0xFF; // separator so "ab","c" != "a","bc"
    h *= 16777619u;
    return h;
}

std::string truncateUtf8(const char *s, size_t maxBytes) {
    std::string r(s ? s : "");
    if (r.size() <= maxBytes) return r;
    size_t n = maxBytes;
    while (n > 0 && ((uint8_t)r[n] & 0xC0) == 0x80) n--; // do not cut inside a multibyte char
    r.resize(n);
    return r;
}

// Returns true if the content differs from what is already published (caller must then
// call addItem() count times and endPublish()). Otherwise only the index is updated.
bool beginPublish(uint8_t kind, const char *title, uint32_t contentHash, size_t count, int index) {
    bool wasBusy = g_busy.exchange(false);
    uint32_t h = hashLabel(contentHash, title ? title : "");
    h ^= (uint32_t)kind * 2654435761u;
    h ^= (uint32_t)count * 40503u;
    bool changed;
    {
        std::lock_guard<std::mutex> l(g_mx);
        changed = (h != g_hash) || g_menu.items.size() != (count > MAX_ITEMS ? MAX_ITEMS : count);
        if (changed) {
            g_hash = h;
            g_menu.kind = kind;
            g_menu.title = truncateUtf8(title, MAX_LABEL_BYTES);
            g_menu.items.clear();
            g_menu.items.reserve(count > MAX_ITEMS ? MAX_ITEMS : count);
        }
    }
    if (!changed) {
        setIndex(index);
        if (wasBusy) g_selSeq++; // views must leave the "busy" state
    } else g_index = index;
    return changed;
}

void addItem(const char *label, bool checked, bool enabled) {
    std::lock_guard<std::mutex> l(g_mx);
    if (g_menu.items.size() >= MAX_ITEMS) return;
    Item it;
    it.label = truncateUtf8(label, MAX_LABEL_BYTES);
    it.checked = checked;
    it.enabled = enabled;
    g_menu.items.push_back(std::move(it));
}

void endPublish() {
    {
        std::lock_guard<std::mutex> l(g_mx);
        g_menu.epoch = g_epoch.load() + 1;
    }
    g_selSeq++;
    g_epoch++;
}

void setIndex(int index) {
    if (g_index.exchange(index) != index) g_selSeq++;
}

void setBusy(const char *label) {
    {
        std::lock_guard<std::mutex> l(g_mx);
        g_busyLabel = truncateUtf8(label, MAX_LABEL_BYTES);
    }
    g_busy = true;
    g_selSeq++;
}

void showToast(const char *text, uint8_t level) {
    std::lock_guard<std::mutex> l(g_mx);
    g_toast = truncateUtf8(text, 120);
    g_toastLevel = level;
    g_toastAt = nowMs();
    g_toastSeq++;
}

bool getToast(uint32_t &seenSeq, std::string &text, uint8_t &level, uint32_t &ageMs) {
    std::lock_guard<std::mutex> l(g_mx);
    if (g_toastSeq == 0 || g_toastSeq == seenSeq) return false;
    seenSeq = g_toastSeq;
    text = g_toast;
    level = g_toastLevel;
    ageMs = nowMs() - g_toastAt;
    return true;
}

bool pushKey(Key k, Source s) {
    std::lock_guard<std::mutex> l(g_qmx);
    int nt = (g_qt + 1) % QN;
    if (nt == g_qh) return false; // full: drop (never block an input task)
    g_q[g_qt] = {k, s};
    g_qt = nt;
    return true;
}

Key popKey(Source *s) {
    std::lock_guard<std::mutex> l(g_qmx);
    if (g_qh == g_qt) return K_NONE;
    Ev e = g_q[g_qh];
    g_qh = (g_qh + 1) % QN;
    if (s) *s = e.s;
    g_lastKey = e.k;
    g_lastSrc = e.s;
    g_keySeq++;
    return e.k;
}

uint32_t epoch() { return g_epoch; }
uint32_t selSeq() { return g_selSeq; }
int index() { return g_index; }
bool busy() { return g_busy; }
uint32_t keySeq() { return g_keySeq; }
Key lastKey() { return (Key)g_lastKey.load(); }
Source lastKeySource() { return (Source)g_lastSrc.load(); }

void copyMenu(Menu &out) {
    std::lock_guard<std::mutex> l(g_mx);
    out = g_menu;
}

std::string busyLabel() {
    std::lock_guard<std::mutex> l(g_mx);
    return g_busyLabel;
}

const char *keyName(Key k) {
    switch (k) {
        case K_UP: return "up";
        case K_DOWN: return "down";
        case K_SELECT: return "select";
        case K_BACK: return "back";
        case K_HOME: return "home";
        case K_LEFT: return "left";
        case K_RIGHT: return "right";
        default: return "none";
    }
}

const char *sourceName(Source s) {
    switch (s) {
        case SRC_BUTTON: return "button";
        case SRC_WEB: return "web";
        default: return "serial";
    }
}

Key keyFromName(const char *n) {
    if (!n) return K_NONE;
    if (!strcmp(n, "up")) return K_UP;
    if (!strcmp(n, "down")) return K_DOWN;
    if (!strcmp(n, "select") || !strcmp(n, "sel") || !strcmp(n, "ok")) return K_SELECT;
    if (!strcmp(n, "back") || !strcmp(n, "esc")) return K_BACK;
    if (!strcmp(n, "home")) return K_HOME;
    if (!strcmp(n, "left") || !strcmp(n, "prev")) return K_LEFT;
    if (!strcmp(n, "right") || !strcmp(n, "next")) return K_RIGHT;
    return K_NONE;
}

std::string jsonEscape(const std::string &s) {
    std::string o;
    o.reserve(s.size() + 8);
    for (unsigned char c : s) {
        switch (c) {
            case '"': o += "\\\""; break;
            case '\\': o += "\\\\"; break;
            case '\n': o += "\\n"; break;
            case '\r': o += "\\r"; break;
            case '\t': o += "\\t"; break;
            default:
                if (c < 0x20) {
                    char b[8];
                    snprintf(b, sizeof b, "\\u%04x", c);
                    o += b;
                } else o += (char)c;
        }
    }
    return o;
}

std::string menuJson() {
    Menu m;
    copyMenu(m);
    const char *kind = m.kind == MK_MAIN ? "main_menu" : (m.kind == MK_SUB ? "sub_menu" : "regular_menu");
    std::string j = "{\"t\":\"menu\",\"epoch\":" + std::to_string(m.epoch) + ",\"kind\":\"" + kind +
                    "\",\"busy\":" + (busy() ? "true" : "false") + ",\"busy_label\":\"" +
                    jsonEscape(busyLabel()) + "\",\"title\":\"" + jsonEscape(m.title) +
                    "\",\"idx\":" + std::to_string(index()) + ",\"seq\":" + std::to_string(selSeq()) +
                    ",\"items\":[";
    for (size_t i = 0; i < m.items.size(); i++) {
        if (i) j += ',';
        j += "{\"l\":\"" + jsonEscape(m.items[i].label) + "\",\"c\":" + (m.items[i].checked ? "1" : "0") +
             ",\"e\":" + (m.items[i].enabled ? "1" : "0") + "}";
    }
    j += "]}";
    return j;
}

std::string selJson() {
    return "{\"t\":\"sel\",\"epoch\":" + std::to_string(epoch()) + ",\"idx\":" + std::to_string(index()) +
           ",\"seq\":" + std::to_string(selSeq()) + ",\"busy\":" + (busy() ? "true" : "false") +
           ",\"busy_label\":\"" + jsonEscape(busyLabel()) + "\",\"key\":\"" + keyName(lastKey()) +
           "\",\"src\":\"" + sourceName(lastKeySource()) + "\",\"kseq\":" + std::to_string(keySeq()) + "}";
}

} // namespace nav
