/**
 * PUCI'S BRUCE - OLED + WEBUI EDITION
 * Procedural 1-bit icons designed in a 32x32 space, scalable (32px main menu, 16px neighbours,
 * 8-10px status bar glyphs). Pure C++.
 */
#pragma once
#include "oled_canvas.h"
#include <string>

namespace oled {

// Draws the icon for a Bruce main-menu entry (matched by name) centred at (cx, cy).
void drawMenuIcon(Canvas &c, const std::string &name, int cx, int cy, int size, uint8_t col = WHITE);

// Status bar glyphs (each ~9x8). bars 0..4, 0 = not connected.
void drawWifiGlyph(Canvas &c, int x, int y, int bars, bool connected);
void drawWebGlyph(Canvas &c, int x, int y);
void drawSpinner(Canvas &c, int cx, int cy, int r, float phase);

} // namespace oled
