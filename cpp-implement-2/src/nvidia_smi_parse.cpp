#include "app.h"

#include <cctype>
#include <sstream>
#include <string>

namespace wordlock {
namespace {

bool IsAppLine(const std::string& line) {
    return line.find("webview2") != std::string::npos ||
           line.find("wordlock") != std::string::npos;
}

double SumCsvMb(const std::string& output) {
    std::istringstream stream(output);
    std::string line;
    double total = 0;
    while (std::getline(stream, line)) {
        if (!IsAppLine(line)) continue;
        const auto comma = line.find(',');
        if (comma == std::string::npos) continue;
        try { total += std::stod(line.substr(comma + 1)); } catch (...) {}
    }
    return total;
}

double SumProcessTableMb(const std::string& output) {
    std::istringstream stream(output);
    std::string line;
    double total = 0;
    while (std::getline(stream, line)) {
        if (!IsAppLine(line)) continue;
        const auto mib = line.rfind("MiB");
        if (mib == std::string::npos) continue;
        size_t start = mib;
        while (start > 0 && std::isdigit(static_cast<unsigned char>(line[start - 1]))) {
            --start;
        }
        if (start == mib) continue;
        try { total += std::stod(line.substr(start, mib - start)); } catch (...) {}
    }
    return total;
}

}  // namespace

// compute-apps covers CUDA; the full table also catches WebGPU/D3D11 processes.
double QueryNvidiaSmiUsedMb() {
    const std::string compute = RunHiddenSmiCommand(
        L"nvidia-smi --query-compute-apps=process_name,used_gpu_memory "
        L"--format=csv,noheader,nounits");
    const double used = SumCsvMb(compute);
    if (used > 0) return used;
    return SumProcessTableMb(RunHiddenSmiCommand(L"nvidia-smi"));
}

}  // namespace wordlock
