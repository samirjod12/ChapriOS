#pragma once

#include <cstdint>

namespace chapri {

enum class WmWindowType {
    Desktop,
    Dock,
    Normal
};

void setX11WindowType(std::uintptr_t winId, WmWindowType type);
void setX11DockStrut(std::uintptr_t winId, int topPx, int bottomPx);

} // namespace chapri
