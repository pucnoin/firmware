#include "button_logic.h"
#include "gpio_guard.h"
#include "puci.h"
#include "puci_config.h"
#include <Arduino.h>
#include <globals.h>

namespace nav {

static Button bUp(K_UP, BR_REPEAT);
static Button bDown(K_DOWN, BR_REPEAT);
static Button bSel(K_SELECT, BR_PRESS);
static Button bBack(K_BACK, BR_CLICK_OR_HOLD, K_HOME);
static ButtonCfg cfg;
static volatile bool started = false;

static void buttonTask(void *) {
    for (;;) {
        uint32_t now = millis();
        Key k;
        // buttons are wired to GND with INPUT_PULLUP => pressed = LOW
        if ((k = bUp.update(digitalRead(PUCI_BTN_UP) == LOW, now, cfg)) != K_NONE) pushKey(k, SRC_BUTTON);
        if ((k = bDown.update(digitalRead(PUCI_BTN_DOWN) == LOW, now, cfg)) != K_NONE) pushKey(k, SRC_BUTTON);
        if ((k = bSel.update(digitalRead(PUCI_BTN_SELECT) == LOW, now, cfg)) != K_NONE) pushKey(k, SRC_BUTTON);
        if ((k = bBack.update(digitalRead(PUCI_BTN_BACK) == LOW, now, cfg)) != K_NONE) pushKey(k, SRC_BUTTON);
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

void inputBegin() {
    if (started) return;
    pinMode(PUCI_BTN_UP, INPUT_PULLUP);
    pinMode(PUCI_BTN_DOWN, INPUT_PULLUP);
    pinMode(PUCI_BTN_SELECT, INPUT_PULLUP);
    pinMode(PUCI_BTN_BACK, INPUT_PULLUP);
    cfg.debounceMs = PUCI_DEBOUNCE_MS;
    cfg.repeatDelayMs = PUCI_REPEAT_DELAY_MS;
    cfg.repeatMs = PUCI_REPEAT_MS;
    cfg.longMs = PUCI_LONG_PRESS_MS;
    cfg.holdAction = PUCI_BACK_HOLD_HOME;
    started = true;
    xTaskCreate(buttonTask, "PuciButtons", 2048, nullptr, 3, nullptr);
}

// Called from InputHandler() (board interface). Turns ONE queued event (from the physical
// buttons, the WebUI WebSocket or the serial console) into Bruce's global press flags, which
// loopOptions() and every other Bruce screen already consume. One navigation system for all.
Key applyPendingKey() {
    Source src;
    Key k = popKey(&src);
    switch (k) {
        case K_UP: UpPress = true; break;
        case K_DOWN: DownPress = true; break;
        case K_LEFT: PrevPress = true; break;
        case K_RIGHT: NextPress = true; break;
        case K_SELECT: SelPress = true; break;
        case K_BACK: EscPress = true; break;
        case K_HOME:
            returnToMenu = true; // Bruce's own "unwind to the main menu" flag
            EscPress = true;
            break;
        default: return K_NONE;
    }
    AnyKeyPress = true;
    if (src != SRC_BUTTON) SerialCmdPress = true; // remote-control semantics (same as /cm nav)
    return k;
}

} // namespace nav
