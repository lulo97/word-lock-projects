#include "config.h"

namespace pomodorolockcpp {

// nvidia-smi / PDH integration strings used by the GPU status UI.
const wchar_t kNvidiaSmiQueryCommand[] =
    L"nvidia-smi --query-gpu=name,memory.total --format=csv,noheader,nounits";
const wchar_t kNvidiaSmiUsedCommand[] =
    L"nvidia-smi --query-compute-apps=process_name,used_gpu_memory "
    L"--format=csv,noheader,nounits";
const wchar_t kNvidiaSmiGpuUsedCommand[] =
    L"nvidia-smi --query-gpu=memory.used --format=csv,noheader,nounits";
const wchar_t kNvidiaSmiProcessTableCommand[] = L"nvidia-smi";
const wchar_t kGpuNameQueryCommand[] =
    L"nvidia-smi --query-gpu=name --format=csv,noheader";
const wchar_t kVramCounterPath[] = L"\\GPU Process Memory(*)\\Dedicated Usage";
const wchar_t kVramPidPattern[] = L"pid_%lu";
const char kNvidiaSmiWebViewToken[] = "webview2";
const char kNvidiaSmiAppToken[] = "pomodorolockcpp";
const char kNvidiaSmiMiBToken[] = "MiB";

}  // namespace pomodorolockcpp
