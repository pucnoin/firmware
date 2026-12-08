#include "core/oledui/puci.h" // PUCI'S BRUCE - OLED + WEBUI EDITION
#include "core/powerSave.h"
#include <interface.h>

/***************************************************************************************
** Function name: _setup_gpio()
** Location: main.cpp
** Description:   initial setup for the device
***************************************************************************************/
void _setup_gpio() { bruceConfig.startupApp = "WebUI"; }

/***************************************************************************************
** Function name: _post_setup_gpio()
** Location: main.cpp
** Description:   PUCI: starts the OLED (SH1106) task and the 4 physical buttons
***************************************************************************************/
void _post_setup_gpio() { puci::begin(); }

/***************************************************************************************
** Function name: getBattery()
** location: display.cpp
** Description:   Delivers the battery value from 1-100
***************************************************************************************/
int getBattery() { return 0; }

/***************************************************************************************
** Function name: isCharging()
** Description:   Default implementation that returns false
***************************************************************************************/
bool isCharging() { return false; }

/*********************************************************************
** Function: setBrightness
** location: settings.cpp
** set brightness value
**********************************************************************/
void _setBrightness(uint8_t brightval) {}

/*********************************************************************
** Function: InputHandler
** Handles the variables PrevPress, NextPress, SelPress, AnyKeyPress and EscPress
**********************************************************************/
void InputHandler(void) {
    // PUCI: physical buttons (GPIO 4/5/6/7, polled by their own task), the WebUI WebSocket and the
    // serial console all push into ONE queue; here one event becomes Bruce's Up/Down/Sel/Esc flags.
    nav::applyPendingKey();
}

/*********************************************************************
** Function: powerOff
** location: mykeyboard.cpp
** Turns off the device (or try to)
**********************************************************************/
void powerOff() {}

/*********************************************************************
** Function: checkReboot
** location: mykeyboard.cpp
** Btn logic to turnoff the device (name is odd btw)
**********************************************************************/
void checkReboot() {}
