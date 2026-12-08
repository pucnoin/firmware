/**
 * PUCI'S BRUCE - OLED + WEBUI EDITION
 * Header-only helper used by loopOptions() to publish the visible menu to nav_bus.
 * Template so it works with Bruce's `Option` struct without including globals.h here.
 */
#pragma once
#include "nav_bus.h"
#include <vector>

namespace nav {

template <typename OptionVec>
inline void publishOptions(const OptionVec &options, uint8_t menuType, const char *title, int index, bool isMainMenu) {
    uint32_t h = 0;
    for (const auto &o : options) {
        h = hashLabel(h, o.label.c_str());
        h ^= (o.selected ? 0x9E3779B1u : 0u) ^ (o.enabled ? 0u : 0x85EBCA6Bu);
    }
    uint8_t kind = isMainMenu ? MK_MAIN : (menuType == 1 ? MK_SUB : MK_LIST);
    if (beginPublish(kind, title ? title : "", h, options.size(), index)) {
        for (const auto &o : options) addItem(o.label.c_str(), o.selected, o.enabled);
        endPublish();
    }
}

} // namespace nav
