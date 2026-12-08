#include "gpio_guard.h"
#include "core/configPins.h"
#include "nav_bus.h"
#include <Arduino.h>
#include <globals.h>

namespace puci {

static int hit(const char *what, int pin) {
    if (pin < 0 || !isOurPin(pin)) return 0;
    Serial.printf("[PUCI][GPIO] CONFLICT: %s is configured on GPIO %d, which is used by the OLED/buttons\n", what, pin);
    char b[64];
    snprintf(b, sizeof b, "GPIO %d: %s", pin, what);
    nav::showToast(b, 2);
    return 1;
}

int checkRuntimeConflicts() {
    int n = 0;
    n += hit("IR TX", bruceConfigPins.irTx);
    n += hit("IR RX", bruceConfigPins.irRx);
    n += hit("RF TX", bruceConfigPins.rfTx);
    n += hit("RF RX", bruceConfigPins.rfRx);
    n += hit("iButton", bruceConfigPins.iButton);
    n += hit("I2C SDA", (int)bruceConfigPins.i2c_bus.sda);
    n += hit("I2C SCL", (int)bruceConfigPins.i2c_bus.scl);
    n += hit("sys I2C SDA", (int)bruceConfigPins.sys_i2c.sda);
    n += hit("sys I2C SCL", (int)bruceConfigPins.sys_i2c.scl);
    n += hit("UART RX", (int)bruceConfigPins.uart_bus.rx);
    n += hit("UART TX", (int)bruceConfigPins.uart_bus.tx);
    n += hit("GPS RX", (int)bruceConfigPins.gps_bus.rx);
    n += hit("GPS TX", (int)bruceConfigPins.gps_bus.tx);
    n += hit("SPI SCK", (int)bruceConfigPins.SDCARD_bus.sck);
    n += hit("SPI CS(SD)", (int)bruceConfigPins.SDCARD_bus.cs);
    n += hit("CC1101 CS", (int)bruceConfigPins.CC1101_bus.cs);
    n += hit("CC1101 GDO0", (int)bruceConfigPins.CC1101_bus.io0);
    if (n == 0) Serial.println("[PUCI][GPIO] runtime check OK: no configured pin collides with GPIO 4,5,6,7,17,18");
    return n;
}

} // namespace puci
