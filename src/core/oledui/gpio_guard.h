/**
 * PUCI'S BRUCE - OLED + WEBUI EDITION
 * GPIO conflict guard.
 *  1) compile time: our 6 pins vs ESP32-S3 N16R8 reserved pins and vs every pin the board
 *     environment assigns to another function (CC1101, SPI, grove, IR LED, FM reset...).
 *  2) run time (gpio_guard.cpp): our pins vs the pins stored in bruce config (brucePins.conf).
 */
#pragma once
#include "puci_config.h"
#include <stdint.h>

namespace puci {

// ESP32-S3 N16R8 (16 MB flash, 8 MB OCTAL PSRAM):
//   26..32 = SPI flash, 33..37 = octal PSRAM (unusable), 19/20 = USB D-/D+ (native USB console/HID)
// strapping (usable but risky for buttons): 0, 3, 45, 46     UART0: 43, 44
constexpr bool reservedN16R8(int p) { return (p >= 26 && p <= 37) || p == 19 || p == 20; }
constexpr bool strappingPin(int p) { return p == 0 || p == 3 || p == 45 || p == 46; }

constexpr bool isOurPin(int p) {
    return p == PUCI_BTN_UP || p == PUCI_BTN_DOWN || p == PUCI_BTN_SELECT || p == PUCI_BTN_BACK ||
           p == PUCI_OLED_SDA || p == PUCI_OLED_SCL;
}
constexpr bool allDistinct() {
    const int p[6] = {PUCI_BTN_UP, PUCI_BTN_DOWN, PUCI_BTN_SELECT, PUCI_BTN_BACK, PUCI_OLED_SDA, PUCI_OLED_SCL};
    for (int i = 0; i < 6; i++)
        for (int j = i + 1; j < 6; j++)
            if (p[i] == p[j]) return false;
    return true;
}

static_assert(allDistinct(), "PUCI: two of the button/OLED pins are the same GPIO");
static_assert(!reservedN16R8(PUCI_BTN_UP) && !reservedN16R8(PUCI_BTN_DOWN) && !reservedN16R8(PUCI_BTN_SELECT) &&
                  !reservedN16R8(PUCI_BTN_BACK) && !reservedN16R8(PUCI_OLED_SDA) && !reservedN16R8(PUCI_OLED_SCL),
              "PUCI: a pin collides with flash/PSRAM/USB GPIOs of the ESP32-S3 N16R8");
static_assert(!strappingPin(PUCI_BTN_UP) && !strappingPin(PUCI_BTN_DOWN) && !strappingPin(PUCI_BTN_SELECT) &&
                  !strappingPin(PUCI_BTN_BACK) && !strappingPin(PUCI_OLED_SDA) && !strappingPin(PUCI_OLED_SCL),
              "PUCI: a pin is a strapping pin (0/3/45/46)");
static_assert(PUCI_OLED_SDA < 32 && PUCI_OLED_SCL < 32, "PUCI: OLED pins must be GPIO0..31 for the fast bit-bang path");

// Pins that the board environment assigns to other functions. Each macro is checked only if defined.
#define PUCI_NOCONFLICT(MACRO) static_assert(!isOurPin(MACRO), "PUCI: GPIO conflict with board pin " #MACRO)
#ifdef CC1101_GDO0_PIN
PUCI_NOCONFLICT(CC1101_GDO0_PIN);
#endif
#ifdef CC1101_SS_PIN
PUCI_NOCONFLICT(CC1101_SS_PIN);
#endif
#ifdef CC1101_MOSI_PIN
PUCI_NOCONFLICT(CC1101_MOSI_PIN);
#endif
#ifdef CC1101_SCK_PIN
PUCI_NOCONFLICT(CC1101_SCK_PIN);
#endif
#ifdef CC1101_MISO_PIN
PUCI_NOCONFLICT(CC1101_MISO_PIN);
#endif
#ifdef SPI_SCK_PIN
PUCI_NOCONFLICT(SPI_SCK_PIN);
#endif
#ifdef SPI_MOSI_PIN
PUCI_NOCONFLICT(SPI_MOSI_PIN);
#endif
#ifdef SPI_MISO_PIN
PUCI_NOCONFLICT(SPI_MISO_PIN);
#endif
#ifdef SPI_SS_PIN
PUCI_NOCONFLICT(SPI_SS_PIN);
#endif
#ifdef GROVE_SDA
PUCI_NOCONFLICT(GROVE_SDA);
#endif
#ifdef GROVE_SCL
PUCI_NOCONFLICT(GROVE_SCL);
#endif
#ifdef TXLED
PUCI_NOCONFLICT(TXLED);
#endif
#ifdef FM_RSTPIN
PUCI_NOCONFLICT(FM_RSTPIN);
#endif

// Runtime: compares our pins with pins configured in bruce (brucePins.conf / menus).
// Returns the number of conflicts; each one is logged to Serial and shown as a toast.
int checkRuntimeConflicts();

} // namespace puci
