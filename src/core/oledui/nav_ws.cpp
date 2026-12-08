/**
 * PUCI'S BRUCE - OLED + WEBUI EDITION
 * WebSocket /ws for the WebUI: pushes the shared menu state + device status, receives keys.
 * Authenticated with the same BRUCESESSION cookie as the rest of the WebUI.
 */
#include "puci.h"
#include <ArduinoJson.h>
#include <ESPAsyncWebServer.h>
#include <WiFi.h>
#include <esp_heap_caps.h>
#include <globals.h>

namespace puci {

static AsyncWebSocket ws("/ws");
static TaskHandle_t pushTaskHandle = nullptr;
static bool handlersSet = false;

static String statusJson() {
    JsonDocument d;
    d["t"] = "status";
    d["up"] = (uint32_t)(millis() / 1000);
    d["ver"] = BRUCE_VERSION;
    d["fw"] = "PUCI'S BRUCE - OLED + WEBUI EDITION";
    d["chip"] = ESP.getChipModel();
    d["cpu"] = ESP.getCpuFreqMHz();
    JsonObject h = d["heap"].to<JsonObject>();
    h["free"] = ESP.getFreeHeap();
    h["total"] = ESP.getHeapSize();
    h["min"] = ESP.getMinFreeHeap();
    h["largest"] = (uint32_t)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL);
    JsonObject p = d["psram"].to<JsonObject>();
    p["found"] = psramFound();
    p["free"] = ESP.getFreePsram();
    p["total"] = ESP.getPsramSize();
    JsonObject f = d["flash"].to<JsonObject>();
    f["size"] = ESP.getFlashChipSize();
    f["sketch"] = ESP.getSketchSize();
    JsonObject w = d["wifi"].to<JsonObject>();
    bool conn = WiFi.status() == WL_CONNECTED;
    wifi_mode_t mode = WiFi.getMode();
    w["connected"] = conn;
    w["mode"] = mode == WIFI_MODE_AP ? "AP" : (mode == WIFI_MODE_STA ? "STA" : (mode == WIFI_MODE_APSTA ? "AP+STA" : "off"));
    w["ssid"] = conn ? WiFi.SSID() : String("");
    w["ip"] = (mode == WIFI_MODE_AP) ? WiFi.softAPIP().toString() : WiFi.localIP().toString();
    w["rssi"] = conn ? WiFi.RSSI() : 0;
    d["ws"] = (int)ws.count();
    JsonObject o = d["oled"].to<JsonObject>();
    o["ok"] = oledPresent();
    String out;
    serializeJson(d, out);
    return out;
}

static void onWsEvent(AsyncWebSocket *, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len) {
    if (type == WS_EVT_CONNECT) {
        client->text(String(nav::menuJson().c_str()));
        client->text(statusJson());
    } else if (type == WS_EVT_DATA) {
        AwsFrameInfo *info = (AwsFrameInfo *)arg;
        if (!info->final || info->index != 0 || info->len != len || info->opcode != WS_TEXT || len > 128) return;
        JsonDocument d;
        if (deserializeJson(d, (const char *)data, len)) return;
        const char *c = d["c"] | "";
        if (!strcmp(c, "state")) {
            client->text(String(nav::menuJson().c_str()));
            client->text(statusJson());
            return;
        }
        if (!strcmp(c, "ping")) { client->text("{\"t\":\"pong\"}"); return; }
        nav::Key k = nav::keyFromName(c);
        if (k != nav::K_NONE) nav::pushKey(k, nav::SRC_WEB); // same queue as the physical buttons
    }
}

static void pushTask(void *) {
    uint32_t seenEpoch = 0xFFFFFFFF, seenSel = 0xFFFFFFFF, seenToast = 0, lastStatus = 0;
    for (;;) {
        if (ws.count() > 0) {
            uint32_t ep = nav::epoch();
            uint32_t ss = nav::selSeq();
            if (ep != seenEpoch) {
                seenEpoch = ep;
                seenSel = ss;
                ws.textAll(String(nav::menuJson().c_str()));
            } else if (ss != seenSel) {
                seenSel = ss;
                ws.textAll(String(nav::selJson().c_str()));
            }
            std::string txt;
            uint8_t lvl;
            uint32_t age;
            if (nav::getToast(seenToast, txt, lvl, age)) {
                String j = "{\"t\":\"toast\",\"level\":" + String(lvl) + ",\"text\":\"" + String(nav::jsonEscape(txt).c_str()) + "\"}";
                ws.textAll(j);
            }
            uint32_t now = millis();
            if (now - lastStatus > 1000) {
                lastStatus = now;
                ws.textAll(statusJson());
                ws.cleanupClients();
            }
        } else {
            // nobody listening: keep counters in sync so a new client gets a full state on connect
            seenEpoch = 0xFFFFFFFF;
            std::string t;
            uint8_t l;
            uint32_t a;
            nav::getToast(seenToast, t, l, a);
        }
        vTaskDelay(pdMS_TO_TICKS(40));
    }
}

void wsAttach(AsyncWebServer *srv) {
    if (!handlersSet) {
        ws.handleHandshake([](AsyncWebServerRequest *r) { return webSessionValid(r); });
        ws.onEvent(onWsEvent);
        handlersSet = true;
    }
    ws.enable(true);
    srv->addHandler(&ws); // borrowed reference: the static object is never freed with the server
    if (!pushTaskHandle) xTaskCreate(pushTask, "PuciWS", 6144, nullptr, 1, &pushTaskHandle);
}

void wsDetach() {
    ws.closeAll();
    ws.enable(false);
}

int wsClients() { return (int)ws.count(); }

} // namespace puci
