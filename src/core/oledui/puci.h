/**
 * PUCI'S BRUCE - OLED + WEBUI EDITION - public entry points used by the Bruce core.
 */
#pragma once
#include "nav_bus.h"
#include "nav_publish.h"

class AsyncWebServer;
class AsyncWebServerRequest;

namespace puci {
// One-time init: GPIO conflict check, button task, OLED task. Safe to call without an OLED attached.
void begin();
bool oledPresent();
// WebUI WebSocket (/ws) lifecycle, called from webInterface.cpp
void wsAttach(AsyncWebServer *server);
void wsDetach();
int wsClients();
} // namespace puci

namespace nav {
void inputBegin();   // configures the 4 button GPIOs and starts the 5 ms poll task
Key applyPendingKey();
} // namespace nav

// provided by webInterface.cpp: true when the request carries a valid BRUCESESSION cookie
bool webSessionValid(AsyncWebServerRequest *request);
