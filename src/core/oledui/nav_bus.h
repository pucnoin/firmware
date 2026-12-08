/**
 * PUCI'S BRUCE - OLED + WEBUI EDITION
 * nav_bus: the single shared navigation state.
 *
 * There is exactly ONE menu in the firmware: Bruce's own loopOptions().
 * Every input source (physical buttons, WebUI WebSocket, serial/legacy /cm) ends up
 * setting the same Up/Down/Sel/Esc flags that loopOptions() already consumes, and
 * loopOptions() publishes what it shows here. The OLED and the WebUI are *views* of
 * this state, so they can never disagree.
 *
 * Pure C++ (std only) so the logic can be unit-tested on a PC.
 */
#pragma once
#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

namespace nav {

enum Key : uint8_t { K_NONE = 0, K_UP, K_DOWN, K_SELECT, K_BACK, K_HOME, K_LEFT, K_RIGHT };
enum Source : uint8_t { SRC_BUTTON = 0, SRC_WEB = 1, SRC_SERIAL = 2 };
enum MenuKind : uint8_t { MK_MAIN = 0, MK_SUB = 1, MK_LIST = 2 };

struct Item {
    std::string label;
    bool checked = false; // Option::selected (checkbox-like items)
    bool enabled = true;
};

struct Menu {
    uint32_t epoch = 0; // changes whenever the list content / title changes
    uint8_t kind = MK_MAIN;
    std::string title;
    std::vector<Item> items;
};

static const size_t MAX_ITEMS = 200;      // hard cap of published items (RAM protection)
static const size_t MAX_LABEL_BYTES = 48; // labels are truncated (on a UTF-8 boundary)

// ---- time ---------------------------------------------------------------------------
uint32_t nowMs();

// ---- publishing (called from loopOptions on the Bruce main task) ---------------------
uint32_t hashLabel(uint32_t h, const char *s);
bool beginPublish(uint8_t kind, const char *title, uint32_t contentHash, size_t count, int index);
// Called only when beginPublish() returned true (content changed): fill the new list.
void addItem(const char *label, bool checked, bool enabled);
void endPublish();
void setIndex(int index);
void setBusy(const char *label); // an item was chosen and is now running (its UI is not a menu)
void showToast(const char *text, uint8_t level = 0);

// ---- input events (any task) ----------------------------------------------------------
bool pushKey(Key k, Source s);
Key popKey(Source *s = nullptr);
// Converts one pending event into Bruce's global press flags. Returns the key applied.
// Implemented in nav_input.cpp (needs Bruce globals).
Key applyPendingKey();

// ---- reading (OLED task / WebSocket task) ---------------------------------------------
uint32_t epoch();
uint32_t selSeq(); // increments on every index change
int index();
bool busy();
uint32_t keySeq();
Key lastKey();
Source lastKeySource();
void copyMenu(Menu &out);
std::string busyLabel();
// toast: returns true and fills text if a toast newer than `seenSeq` exists
bool getToast(uint32_t &seenSeq, std::string &text, uint8_t &level, uint32_t &ageMs);

const char *keyName(Key k);
const char *sourceName(Source s);
Key keyFromName(const char *n);

// ---- helpers --------------------------------------------------------------------------
std::string truncateUtf8(const char *s, size_t maxBytes);
std::string jsonEscape(const std::string &s);
// {"t":"menu",...} (full list) and {"t":"sel",...} (index only) messages for the WebSocket.
std::string menuJson();
std::string selJson();

} // namespace nav
