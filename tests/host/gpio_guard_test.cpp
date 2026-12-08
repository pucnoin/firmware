// Verifies the compile-time GPIO guard against the real board-env pin values (ESP-General.ini)
#define CC1101_GDO0_PIN 9
#define CC1101_SS_PIN 10
#define CC1101_MOSI_PIN 11
#define CC1101_SCK_PIN 12
#define CC1101_MISO_PIN 13
#define SPI_SCK_PIN 12
#define SPI_MOSI_PIN 11
#define SPI_MISO_PIN 13
#define SPI_SS_PIN 10
#define GROVE_SDA 8
#define GROVE_SCL 46
#define TXLED 40
#define FM_RSTPIN 12
#include "../../src/core/oledui/gpio_guard.h"
int main() { return 0; }
