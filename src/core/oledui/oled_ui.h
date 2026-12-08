/**
 * PUCI'S BRUCE - OLED + WEBUI EDITION
 * oled_ui: renders the shared navigation state (nav_bus) on a 128x64 canvas.
 * It never owns menu logic: it only *shows* what Bruce's loopOptions() published.
 * Pure C++ (no Arduino) so it can be rendered to PNG on a PC for testing.
 */
#pragma once
#include "nav_bus.h"
#include "oled_canvas.h"
#include <string>

namespace oled {

struct StatusInfo {
    bool wifi = false;
    int rssi = -100;       // dBm
    int wsClients = 0;     // WebUI WebSocket clients connected
    bool webui = false;    // web server running
    uint32_t freeHeapKB = 0;
    uint32_t freePsramKB = 0;
    std::string ip;
};

class Ui {
public:
    Ui();
    void setStatus(const StatusInfo &s) { st = s; }
    // Renders one frame. `now` in ms. Returns the canvas to push to the panel.
    Canvas &frame(uint32_t now);
    Canvas &canvas() { return cv; }
    // Panel contrast the UI wants right now (dims after idle to protect the OLED).
    uint8_t wantedContrast() const { return contrast; }
    void setBootHold(uint32_t ms) { bootHoldMs = ms; }

private:
    Canvas cv;
    StatusInfo st;
    nav::Menu menu;
    uint32_t seenEpoch = 0xFFFFFFFF, seenKeySeq = 0, seenToast = 0, seenSel = 0xFFFFFFFF;
    uint32_t lastFrame = 0, startMs = 0, lastActivity = 0, selChangedAt = 0, bootHoldMs = 1400;
    uint8_t contrast = 0xCF;

    // animation state
    float carousel = 0;    // main menu position in item units (unwrapped)
    float selY = 0;        // highlight position (row units, relative to menu top)
    float scroll = 0;      // list scroll (row units)
    float busyPhase = 0;
    bool animInit = false;

    // toast
    std::string toastText;
    uint8_t toastLevel = 0;
    uint32_t toastStart = 0;

    uint32_t webFlashUntil = 0;

    void drawBoot(uint32_t now);
    void drawStatusBar(uint32_t now);
    void drawMain(float dt);
    void drawList(uint32_t now, float dt);
    void drawBusy(uint32_t now);
    void drawToast(uint32_t now);
    static float approach(float cur, float target, float dtMs, float tauMs);
};

} // namespace oled
