#include "app.h"

namespace pomodorolockcpp {

ThemePalette GetThemePalette(const std::wstring& theme) {
    for (std::size_t i = 0; i < kThemeCount; ++i) {
        if (theme == kThemes[i].id) {
            return kThemes[i].palette;
        }
    }
    return kThemes[0].palette;
}

void PaintThemedWindowBackground(HWND hwnd, HDC hdc) {
    RECT rect{};
    GetClientRect(hwnd, &rect);
    HBRUSH brush = CreateSolidBrush(GetThemePalette(g_settings.theme).background);
    if (brush != nullptr) {
        FillRect(hdc, &rect, brush);
        DeleteObject(brush);
    }
}

}  // namespace pomodorolockcpp
