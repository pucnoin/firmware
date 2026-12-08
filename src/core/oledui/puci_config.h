/**
 * PUCI'S BRUCE - OLED + WEBUI EDITION
 * Hardware / behaviour configuration. Every value can be overridden with -D flags in the
 * PlatformIO environment (see boards/ESP-General/ESP-General.ini, env puci-oled-webui).
 */
#pragma once

// ---- SH1106 OLED (I2C, bit-banged on its own pins) ----
#ifndef PUCI_OLED_SDA
#define PUCI_OLED_SDA 17
#endif
#ifndef PUCI_OLED_SCL
#define PUCI_OLED_SCL 18
#endif
#ifndef PUCI_OLED_ADDR
#define PUCI_OLED_ADDR 0x3C
#endif
#ifndef PUCI_OLED_FLIP
#define PUCI_OLED_FLIP 0 // 1 = rotate image 180 degrees
#endif
#ifndef PUCI_OLED_FPS
#define PUCI_OLED_FPS 30
#endif

// ---- Buttons: wired to GND, INPUT_PULLUP (pressed = LOW) ----
#ifndef PUCI_BTN_UP
#define PUCI_BTN_UP 4
#endif
#ifndef PUCI_BTN_DOWN
#define PUCI_BTN_DOWN 5
#endif
#ifndef PUCI_BTN_SELECT
#define PUCI_BTN_SELECT 6
#endif
#ifndef PUCI_BTN_BACK
#define PUCI_BTN_BACK 7
#endif

#ifndef PUCI_DEBOUNCE_MS
#define PUCI_DEBOUNCE_MS 25
#endif
#ifndef PUCI_REPEAT_DELAY_MS
#define PUCI_REPEAT_DELAY_MS 450 // UP/DOWN auto-repeat starts after this hold time
#endif
#ifndef PUCI_REPEAT_MS
#define PUCI_REPEAT_MS 120
#endif
#ifndef PUCI_LONG_PRESS_MS
#define PUCI_LONG_PRESS_MS 900 // BACK held this long => jump to main menu
#endif
#ifndef PUCI_BACK_HOLD_HOME
#define PUCI_BACK_HOLD_HOME 1 // 0 disables the hold action
#endif
