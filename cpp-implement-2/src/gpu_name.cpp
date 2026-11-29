#include "app.h"

#include <cctype>

namespace wordlock {
namespace {

std::wstring& Cache() {
    static std::wstring* value = new std::wstring();
    return *value;
}

}  // namespace

// "NVIDIA GeForce RTX <model> Laptop GPU" -> "<model>".
std::wstring ExtractGpuNumber(const std::string& text) {
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (!std::isdigit(static_cast<unsigned char>(text[i]))) continue;
        std::size_t end = i;
        while (end < text.size() &&
               std::isdigit(static_cast<unsigned char>(text[end]))) {
            ++end;
        }
        return Utf8ToWide(text.substr(i, end - i));
    }
    return L"";
}

void SetGpuName(const std::wstring& name) { Cache() = name; }

std::wstring GetGpuName() {
    if (!Cache().empty()) return Cache();
    if (IsTestModeEnabled()) {
        Cache() = LowerWide(GetEnvironmentValue(kTestGpuNameEnv));
        return Cache();
    }
    const std::string output =
        RunHiddenSmiCommand(L"nvidia-smi --query-gpu=name --format=csv,noheader");
    if (output.empty()) return L"";
    Cache() = ExtractGpuNumber(output.substr(0, output.find('\n')));
    return Cache();
}

}  // namespace wordlock
