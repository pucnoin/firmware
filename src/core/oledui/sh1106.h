/**
 * PUCI'S BRUCE - OLED + WEBUI EDITION
 * SH1106 128x64 I2C driver (also works with SSD1306 in page mode).
 *
 * Transport: bit-banged I2C on dedicated GPIOs (default SDA 17 / SCL 18). Bruce uses both
 * hardware I2C controllers of the ESP32-S3 for its own modules (Wire/Wire1 via bus_HAL),
 * so the display deliberately does NOT take one of them: no bus conflicts, any pins.
 *
 * Flicker-free: a single frame buffer is kept; only pages (8-row strips) whose content
 * changed since the last flush are sent.
 */
#pragma once
#include "oled_canvas.h"
#include <cstdint>

namespace oled {

class SH1106 {
public:
    // addr: 7-bit address (0x3C / 0x3D). Returns true if the panel ACKed.
    bool begin(int sda, int scl, uint8_t addr = 0x3C);
    bool present() const { return ok; }
    uint8_t address() const { return addr7; }
    void setContrast(uint8_t c);
    void setFlip(bool flip);          // 180 degree rotation
    void setPower(bool on);
    // Sends only changed pages. Returns number of pages written.
    int flush(const Canvas &c);
    void forceFullRefresh() { for (int i = 0; i < 8; i++) valid[i] = false; }
    uint32_t errors() const { return errCount; }

private:
    int sda = -1, scl = -1;
    uint8_t addr7 = 0x3C;
    bool ok = false;
    uint8_t shadow[8][128];
    bool valid[8] = {false};
    uint8_t curContrast = 0xCF;
    uint32_t errCount = 0;

    // low level soft I2C
    void sdaHigh(); void sdaLow(); void sclHigh(); void sclLow(); bool sdaRead();
    void delayHalf();
    void start(); void stop();
    bool writeByte(uint8_t b);
    bool cmd(uint8_t c);
    bool cmd2(uint8_t c, uint8_t a);
    bool writePage(int page, const uint8_t *data);
    bool probe(uint8_t a);
};

} // namespace oled
