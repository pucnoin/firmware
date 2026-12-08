#include "sh1106.h"
#include <Arduino.h>
#include <soc/gpio_reg.h>
#include <soc/soc.h>

namespace oled {

// ESP32-S3: GPIO 0..31 are in the first register bank, 32..48 in the second (_1_). SDA/SCL must
// be < 32 for the fast register path below (GPIO 17/18 are). Otherwise we fall back to
// pinMode()/digitalWrite() (slower, still correct).
static inline bool fastPin(int p) { return p >= 0 && p < 32; }

void SH1106::sdaHigh() {
    // open-drain emulation: release the line (input, external/internal pull-up pulls it high)
    if (fastPin(sda)) REG_WRITE(GPIO_ENABLE_W1TC_REG, 1u << sda);
    else pinMode(sda, INPUT_PULLUP);
}
void SH1106::sdaLow() {
    if (fastPin(sda)) { REG_WRITE(GPIO_OUT_W1TC_REG, 1u << sda); REG_WRITE(GPIO_ENABLE_W1TS_REG, 1u << sda); }
    else { digitalWrite(sda, LOW); pinMode(sda, OUTPUT); }
}
void SH1106::sclHigh() {
    if (fastPin(scl)) REG_WRITE(GPIO_ENABLE_W1TC_REG, 1u << scl);
    else pinMode(scl, INPUT_PULLUP);
}
void SH1106::sclLow() {
    if (fastPin(scl)) { REG_WRITE(GPIO_OUT_W1TC_REG, 1u << scl); REG_WRITE(GPIO_ENABLE_W1TS_REG, 1u << scl); }
    else { digitalWrite(scl, LOW); pinMode(scl, OUTPUT); }
}
bool SH1106::sdaRead() { return digitalRead(sda); }

void SH1106::delayHalf() {
    // ~1 us per half period -> ~400 kHz class bus at 240 MHz CPU
    for (volatile int i = 0; i < 60; i++) { __asm__ __volatile__("nop"); }
}

void SH1106::start() {
    sdaHigh(); sclHigh(); delayHalf();
    sdaLow(); delayHalf();
    sclLow();
}
void SH1106::stop() {
    sdaLow(); delayHalf();
    sclHigh(); delayHalf();
    sdaHigh(); delayHalf();
}

bool SH1106::writeByte(uint8_t b) {
    for (int i = 7; i >= 0; i--) {
        if (b & (1 << i)) sdaHigh(); else sdaLow();
        delayHalf();
        sclHigh(); delayHalf();
        sclLow();
    }
    // ACK bit
    sdaHigh(); delayHalf();
    sclHigh(); delayHalf();
    bool ack = !sdaRead();
    sclLow();
    return ack;
}

bool SH1106::cmd(uint8_t c) {
    start();
    bool ok1 = writeByte(addr7 << 1) && writeByte(0x00) && writeByte(c);
    stop();
    if (!ok1) errCount++;
    return ok1;
}
bool SH1106::cmd2(uint8_t c, uint8_t a) {
    start();
    bool ok1 = writeByte(addr7 << 1) && writeByte(0x00) && writeByte(c) && writeByte(a);
    stop();
    if (!ok1) errCount++;
    return ok1;
}

bool SH1106::probe(uint8_t a) {
    start();
    bool ack = writeByte(a << 1);
    stop();
    return ack;
}

bool SH1106::begin(int sda_, int scl_, uint8_t addr) {
    sda = sda_; scl = scl_;
    if (!fastPin(sda)) { pinMode(sda, INPUT_PULLUP); }
    if (!fastPin(scl)) { pinMode(scl, INPUT_PULLUP); }
    // pre-set output latch to 0 once (we only toggle the output-enable afterwards)
    if (fastPin(sda)) { REG_WRITE(GPIO_OUT_W1TC_REG, 1u << sda); REG_WRITE(GPIO_ENABLE_W1TC_REG, 1u << sda); }
    if (fastPin(scl)) { REG_WRITE(GPIO_OUT_W1TC_REG, 1u << scl); REG_WRITE(GPIO_ENABLE_W1TC_REG, 1u << scl); }
    // make sure the pads are plain GPIO with pull-ups (module boards usually have their own)
    pinMode(sda, INPUT_PULLUP);
    pinMode(scl, INPUT_PULLUP);
    if (fastPin(sda)) { REG_WRITE(GPIO_OUT_W1TC_REG, 1u << sda); REG_WRITE(GPIO_ENABLE_W1TC_REG, 1u << sda); }
    if (fastPin(scl)) { REG_WRITE(GPIO_OUT_W1TC_REG, 1u << scl); REG_WRITE(GPIO_ENABLE_W1TC_REG, 1u << scl); }
    delay(5);

    addr7 = addr;
    ok = probe(addr7);
    if (!ok) {
        uint8_t alt = (addr == 0x3C) ? 0x3D : 0x3C;
        if (probe(alt)) { addr7 = alt; ok = true; }
    }
    if (!ok) return false;

    static const uint8_t init[] = {
        0xAE,        // display off
        0xD5, 0x80,  // clock divide / osc
        0xA8, 0x3F,  // multiplex 1/64
        0xD3, 0x00,  // display offset
        0x40,        // start line 0
        0xAD, 0x8B,  // SH1106: internal DC-DC on (ignored by SSD1306)
        0xA1,        // segment remap
        0xC8,        // COM scan direction remapped
        0xDA, 0x12,  // COM pins
        0x81, 0xCF,  // contrast
        0xD9, 0xF1,  // pre-charge
        0xDB, 0x40,  // VCOMH
        0x32,        // SH1106 pump voltage 8.0V (harmless on SSD1306)
        0xA4,        // resume from RAM
        0xA6,        // normal (not inverted)
    };
    for (size_t i = 0; i < sizeof init;) {
        uint8_t c = init[i];
        bool two = (c == 0xD5 || c == 0xA8 || c == 0xD3 || c == 0xAD || c == 0xDA || c == 0x81 || c == 0xD9 || c == 0xDB);
        if (two) { cmd2(c, init[i + 1]); i += 2; }
        else { cmd(c); i += 1; }
    }
    forceFullRefresh();
    for (int p = 0; p < 8; p++) { static const uint8_t z[128] = {0}; writePage(p, z); memset(shadow[p], 0, 128); valid[p] = true; }
    cmd(0xAF); // display on
    return true;
}

void SH1106::setContrast(uint8_t c) {
    if (!ok || c == curContrast) return;
    curContrast = c;
    cmd2(0x81, c);
}

void SH1106::setFlip(bool flip) {
    if (!ok) return;
    cmd(flip ? 0xA0 : 0xA1);
    cmd(flip ? 0xC0 : 0xC8);
    forceFullRefresh();
}

void SH1106::setPower(bool on) {
    if (ok) cmd(on ? 0xAF : 0xAE);
}

bool SH1106::writePage(int page, const uint8_t *data) {
    // SH1106 has a 132-column RAM; the visible 128 start at column 2.
    bool ack = cmd(0xB0 | page) && cmd(0x02) && cmd(0x10);
    if (!ack) return false;
    start();
    bool ok1 = writeByte(addr7 << 1) && writeByte(0x40);
    for (int i = 0; ok1 && i < 128; i++) ok1 = writeByte(data[i]);
    stop();
    if (!ok1) errCount++;
    return ok1;
}

int SH1106::flush(const Canvas &c) {
    if (!ok) return 0;
    int n = 0;
    for (int p = 0; p < 8; p++) {
        const uint8_t *src = c.page(p);
        if (valid[p] && memcmp(shadow[p], src, 128) == 0) continue;
        if (writePage(p, src)) { memcpy(shadow[p], src, 128); valid[p] = true; n++; }
        else valid[p] = false;
    }
    return n;
}

} // namespace oled
