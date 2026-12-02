#include "app.h"

namespace pomodorolockcpp {

const std::vector<std::wstring>& ThemeIds() {
    static const std::vector<std::wstring> themes = [] {
        std::vector<std::wstring> ids;
        for (std::size_t i = 0; i < kThemeCount; ++i) ids.push_back(kThemes[i].id);
        return ids;
    }();
    return themes;
}

int NormalizeCountdownSeconds(double value) {
    if (!std::isfinite(value)) {
        return kCountDownStartSeconds;
    }
    return std::clamp(static_cast<int>(std::lround(value)),
                      kCountdownMinSeconds, kCountdownMaxSeconds);
}

double NormalizeVolume(double value) {
    if (!std::isfinite(value)) {
        return kDefaultMasterVolume;
    }
    return std::clamp(std::round(value * kVolumeStep) / kVolumeStep, kVolumeMin, kVolumeMax);
}

std::wstring NormalizeTheme(const std::wstring& value) {
    const auto& themes = ThemeIds();
    return std::find(themes.begin(), themes.end(), value) != themes.end() ? value
                                                                         : kDefaultThemeId;
}

std::wstring NormalizeYoloDevice(const std::wstring& value) {
    std::wstring normalized = value;
    for (wchar_t& ch : normalized) {
        ch = static_cast<wchar_t>(std::towlower(ch));
    }
    if (normalized == L"cpu") return L"cpu";
    if (normalized == L"cpu-lerp-ema") return L"cpu-lerp-ema";
    if (normalized == L"igpu") return L"igpu";
    return kDefaultYoloDevice;
}

std::wstring NormalizeYoloDeviceForCapabilities(
    const std::wstring& value, const WorkoutDeviceCapabilities& capabilities) {
    const std::wstring device = NormalizeYoloDevice(value);
    if (device == L"igpu" && !capabilities.igpu) {
        return capabilities.gpu ? L"gpu" : L"cpu";
    }
    if (device == L"gpu" && !capabilities.gpu) {
        return capabilities.igpu ? L"igpu" : L"cpu";
    }
    return device;
}

std::wstring NextThemeId(const std::wstring& current) {
    const auto& themes = ThemeIds();
    const auto it = std::find(themes.begin(), themes.end(), current);
    const size_t index = it == themes.end() ? 0 : static_cast<size_t>(it - themes.begin());
    return themes[(index + 1) % themes.size()];
}

std::wstring Trim(const std::wstring& value) {
    size_t begin = 0;
    while (begin < value.size() && std::iswspace(value[begin])) {
        ++begin;
    }
    size_t end = value.size();
    while (end > begin && std::iswspace(value[end - 1])) {
        --end;
    }
    return value.substr(begin, end - begin);
}

}  // namespace pomodorolockcpp
