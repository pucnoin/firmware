// Host-side visual + logic test of the OLED UI. Build: see tests/host/run.sh
#include "../../src/core/oledui/nav_bus.h"
#include "../../src/core/oledui/oled_ui.h"
#include <cstdio>
#include <cassert>
#include <string>
#include <vector>
using namespace nav;

static void dump(oled::Canvas &c, const char *name) {
    FILE *f = fopen(name, "wb");
    fprintf(f, "P5\n128 64\n255\n");
    for (int y = 0; y < 64; y++) for (int x = 0; x < 128; x++) fputc(c.get(x, y) ? 255 : 0, f);
    fclose(f);
}
static void publish(uint8_t kind, const char *title, std::vector<std::pair<std::string, bool>> items, int idx) {
    uint32_t h = 0;
    for (auto &i : items) { h = hashLabel(h, i.first.c_str()); h ^= i.second; }
    if (beginPublish(kind, title, h, items.size(), idx)) {
        for (auto &i : items) addItem(i.first.c_str(), i.second, true);
        endPublish();
    }
}
static void run(oled::Ui &ui, uint32_t &t, int ms) { for (int i = 0; i < ms / 33; i++) { t += 33; ui.frame(t); } }

int main() {
    oled::Ui ui; oled::StatusInfo st; st.wifi = true; st.rssi = -58; st.wsClients = 1; st.freeHeapKB = 212; ui.setStatus(st);
    uint32_t t = 1000; ui.frame(t);
    run(ui, t, 600); dump(ui.canvas(), "01_boot.pgm");
    std::vector<std::pair<std::string, bool>> mainItems;
    for (auto n : {"WiFi","BLE","RF","NRF24","LoRa","FM","IR","Ethernet","GPS","RFID","Files","JS Interpreter","Clock","Others","Config","Connect"}) mainItems.push_back({n,false});
    publish(MK_MAIN, "Main Menu", mainItems, 0);
    run(ui, t, 1500);
    const char *pics[] = {"02_main_wifi.pgm"}; dump(ui.canvas(), pics[0]);
    // navigate: DOWN => index 1; capture mid-animation and settled
    publish(MK_MAIN, "Main Menu", mainItems, 1); run(ui, t, 60); dump(ui.canvas(), "03_main_anim.pgm");
    run(ui, t, 800); dump(ui.canvas(), "04_main_ble.pgm");
    // show every icon in a sheet
    for (int i = 2; i < 16; i++) { publish(MK_MAIN, "Main Menu", mainItems, i); run(ui, t, 700); char b[40]; sprintf(b, "icon_%02d.pgm", i); dump(ui.canvas(), b); }
    // wrap-around: from 15 to 0
    publish(MK_MAIN, "Main Menu", mainItems, 0); run(ui, t, 90); dump(ui.canvas(), "05_main_wrap.pgm");
    // submenu
    std::vector<std::pair<std::string, bool>> sub = {{"Skanuj sieci",false},{"Połącz z siecią Wi-Fi bardzo długa nazwa",false},{"Tryb AP",true},{"Atak Deauth",false},{"Źródło: ąćęłńóśźż",false},{"Sniffer",false},{"Evil Portal",true},{"Wardriving",false},{"Wstecz",false}};
    publish(MK_SUB, "WiFi", sub, 0); run(ui, t, 900); dump(ui.canvas(), "06_sub_top.pgm");
    publish(MK_SUB, "WiFi", sub, 1); run(ui, t, 2200); dump(ui.canvas(), "07_sub_marquee.pgm");
    publish(MK_SUB, "WiFi", sub, 6); run(ui, t, 900); dump(ui.canvas(), "08_sub_scrolled.pgm");
    publish(MK_SUB, "WiFi", sub, 8); run(ui, t, 900); dump(ui.canvas(), "09_sub_end.pgm");
    setBusy("Skanuj sieci"); run(ui, t, 300); dump(ui.canvas(), "10_busy.pgm");
    publish(MK_SUB, "WiFi", sub, 8); run(ui, t, 300);
    showToast("Zapisano ustawienia pomyslnie", 1); run(ui, t, 400); dump(ui.canvas(), "11_toast.pgm");
    // logic tests
    assert(pushKey(K_DOWN, SRC_WEB)); assert(pushKey(K_UP, SRC_BUTTON));
    Source s; assert(popKey(&s) == K_DOWN && s == SRC_WEB); assert(popKey(&s) == K_UP && s == SRC_BUTTON); assert(popKey(&s) == K_NONE);
    for (int i = 0; i < 40; i++) pushKey(K_UP, SRC_WEB);   // overflow must not hang/crash
    int cnt = 0; while (popKey() != K_NONE) cnt++; assert(cnt == 15);
    uint32_t e0 = epoch(); publish(MK_SUB, "WiFi", sub, 3); assert(epoch() == e0 && index() == 3); // same content => only index
    publish(MK_SUB, "WiFi", {{"x",false}}, 0); assert(epoch() != e0);
    assert(truncateUtf8("ąąąąąąąąąąąąąąąąąąąąąąąąąąąąąąąąąąąąąąąąąąąąąąąąąą", 48).size() <= 48);
    puts(menuJson().c_str()); puts(selJson().c_str());
    puts("LOGIC TESTS OK");
}
