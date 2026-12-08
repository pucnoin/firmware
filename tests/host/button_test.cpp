#include "../../src/core/oledui/button_logic.h"
#include <cassert>
#include <cstdio>
using namespace nav;
// simulate a signal sampled every 1 ms
int main() {
    ButtonCfg cfg;
    { // bounce: 5 ms chatter then solid press 100..180 -> exactly one DOWN
        Button b(K_DOWN, BR_REPEAT);
        auto sig = [](uint32_t t) { if (t < 100) return false; if (t < 110) return (t % 2) == 0; return t < 180; };
        int n = 0; for (uint32_t t = 0; t < 400; t++) if (b.update(sig(t), t, cfg) == K_DOWN) n++;
        assert(n == 1); }
    { // hold 1500 ms -> 1 + repeats ((1500-25-450)/120 ~ 8)
        Button b(K_UP, BR_REPEAT);
        int n = 0; for (uint32_t t = 0; t < 2000; t++) if (b.update(t >= 100 && t < 1600, t, cfg) == K_UP) n++;
        printf("repeat events: %d\n", n); assert(n >= 8 && n <= 11); }
    { // SELECT: one event per press
        Button b(K_SELECT, BR_PRESS);
        int n = 0; for (uint32_t t = 0; t < 3000; t++) if (b.update((t >= 100 && t < 2500), t, cfg) == K_SELECT) n++;
        assert(n == 1); }
    { // BACK short click -> BACK at release
        Button b(K_BACK, BR_CLICK_OR_HOLD, K_HOME);
        int back = 0, home = 0; for (uint32_t t = 0; t < 1000; t++) { Key k = b.update(t >= 100 && t < 300, t, cfg); back += k == K_BACK; home += k == K_HOME; }
        assert(back == 1 && home == 0); }
    { // BACK long hold -> HOME once, no BACK
        Button b(K_BACK, BR_CLICK_OR_HOLD, K_HOME);
        int back = 0, home = 0; for (uint32_t t = 0; t < 3000; t++) { Key k = b.update(t >= 100 && t < 2000, t, cfg); back += k == K_BACK; home += k == K_HOME; }
        assert(back == 0 && home == 1); }
    { // glitch shorter than debounce is ignored
        Button b(K_SELECT, BR_PRESS);
        int n = 0; for (uint32_t t = 0; t < 300; t++) if (b.update(t >= 100 && t < 110, t, cfg) == K_SELECT) n++;
        assert(n == 0); }
    puts("BUTTON TESTS OK");
}
