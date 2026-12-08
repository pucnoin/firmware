/**
 * PUCI'S BRUCE - OLED + WEBUI EDITION
 * Debounce + click / hold detection. Hardware independent (pure C++) so it is unit-tested on a PC.
 *
 *  UP / DOWN : event on press, auto-repeat while held (after repeatDelay, every repeatMs)
 *  SELECT    : event on press
 *  BACK      : short click -> BACK on release;  held >= longMs -> HOME (once), no BACK on release
 */
#pragma once
#include "nav_bus.h"
#include <cstdint>

namespace nav {

enum ButtonRole : uint8_t { BR_REPEAT, BR_PRESS, BR_CLICK_OR_HOLD };

struct ButtonCfg {
    uint16_t debounceMs = 25;
    uint16_t repeatDelayMs = 450;
    uint16_t repeatMs = 120;
    uint16_t longMs = 900;
    bool holdAction = true;
};

class Button {
public:
    Button(Key key, ButtonRole role, Key holdKey = K_NONE) : key_(key), hold_(holdKey), role_(role) {}

    // rawPressed: electrical level already interpreted (true = pressed). Returns an event or K_NONE.
    Key update(bool rawPressed, uint32_t now, const ButtonCfg &cfg) {
        if (rawPressed != raw_) { raw_ = rawPressed; rawSince_ = now; }
        if (raw_ != stable_ && (uint32_t)(now - rawSince_) >= cfg.debounceMs) {
            stable_ = raw_;
            if (stable_) { // pressed
                downAt_ = now; lastRepeat_ = now; holdFired_ = false;
                if (role_ == BR_REPEAT || role_ == BR_PRESS) return key_;
            } else { // released
                if (role_ == BR_CLICK_OR_HOLD && !holdFired_) return key_;
            }
            return K_NONE;
        }
        if (stable_) {
            uint32_t held = now - downAt_;
            if (role_ == BR_REPEAT && held >= cfg.repeatDelayMs && (uint32_t)(now - lastRepeat_) >= cfg.repeatMs) {
                lastRepeat_ = now;
                return key_;
            }
            if (role_ == BR_CLICK_OR_HOLD && cfg.holdAction && !holdFired_ && held >= cfg.longMs) {
                holdFired_ = true;
                return hold_;
            }
        }
        return K_NONE;
    }
    bool pressed() const { return stable_; }

private:
    Key key_, hold_;
    ButtonRole role_;
    bool raw_ = false, stable_ = false, holdFired_ = false;
    uint32_t rawSince_ = 0, downAt_ = 0, lastRepeat_ = 0;
};

} // namespace nav
