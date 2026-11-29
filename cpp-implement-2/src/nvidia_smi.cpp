#include "app.h"

#include <string>

namespace wordlock {
namespace {

double ParseMb(const std::string& text) {
    try { return std::stod(text); } catch (...) { return -1; }
}

}  // namespace

NvidiaSmiResult QueryNvidiaSmi() {
    NvidiaSmiResult result;
    const std::string output = RunHiddenSmiCommand(
        L"nvidia-smi --query-gpu=name,memory.total --format=csv,noheader,nounits");
    if (output.empty()) return result;

    std::string firstLine = output.substr(0, output.find('\n'));
    const auto comma = firstLine.find(',');
    if (comma == std::string::npos) return result;
    result.name = Trim(Utf8ToWide(firstLine.substr(0, comma)));
    result.totalMb = ParseMb(firstLine.substr(comma + 1));
    if (result.totalMb <= 0) return NvidiaSmiResult{};

    result.available = true;
    result.usedMb = QueryNvidiaSmiUsedMb();
    return result;
}

}  // namespace wordlock
