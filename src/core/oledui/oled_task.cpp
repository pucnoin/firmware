#include "gpio_guard.h"
#include "oled_ui.h"
#include "puci.h"
#include "puci_config.h"
#include "sh1106.h"
#include <Arduino.h>
#include <WiFi.h>
#include <esp_heap_caps.h>

namespace puci {

static oled::SH1106 *panel = nullptr;
static oled::Ui *ui = nullptr;

bool oledPresent() { return panel && panel->present(); }

static void oledTask(void *) {
    const uint32_t framePeriod = 1000 / PUCI_OLED_FPS;
    uint32_t lastStatus = 0;
    for (;;) {
        uint32_t t0 = millis();
        if (t0 - lastStatus > 500) {
            lastStatus = t0;
            oled::StatusInfo st;
            st.wifi = (WiFi.status() == WL_CONNECTED);
            st.rssi = st.wifi ? WiFi.RSSI() : -100;
            st.wsClients = wsClients();
            st.freeHeapKB = ESP.getFreeHeap() / 1024;
            st.freePsramKB = ESP.getFreePsram() / 1024;
            ui->setStatus(st);
        }
        oled::Canvas &c = ui->frame(t0);
        panel->setContrast(ui->wantedContrast());
        panel->flush(c);
        // a wiring problem shows up as accumulating I2C errors: try to recover the panel
        if (panel->errors() > 50) {
            panel->begin(PUCI_OLED_SDA, PUCI_OLED_SCL, PUCI_OLED_ADDR);
            panel->forceFullRefresh();
        }
        uint32_t dt = millis() - t0;
        vTaskDelay(pdMS_TO_TICKS(dt >= framePeriod ? 1 : framePeriod - dt));
    }
}

void begin() {
    static bool done = false;
    if (done) return;
    done = true;

    Serial.printf(
        "[PUCI] OLED SH1106 SDA=%d SCL=%d addr=0x%02X | buttons UP=%d DOWN=%d SELECT=%d BACK=%d\n",
        PUCI_OLED_SDA, PUCI_OLED_SCL, PUCI_OLED_ADDR, PUCI_BTN_UP, PUCI_BTN_DOWN, PUCI_BTN_SELECT, PUCI_BTN_BACK
    );
    checkRuntimeConflicts();
    nav::inputBegin();

    panel = new oled::SH1106();
    if (!panel->begin(PUCI_OLED_SDA, PUCI_OLED_SCL, PUCI_OLED_ADDR)) {
        Serial.println("[PUCI] OLED not found (no ACK on 0x3C/0x3D) - check wiring/pull-ups. Buttons + WebUI still work.");
        return;
    }
    Serial.printf("[PUCI] OLED found at 0x%02X\n", panel->address());
    if (PUCI_OLED_FLIP) panel->setFlip(true);
    ui = new oled::Ui();
    xTaskCreate(oledTask, "PuciOLED", 6144, nullptr, 1, nullptr);
}

} // namespace puci
