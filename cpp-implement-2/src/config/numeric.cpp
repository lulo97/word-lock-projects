#include "config.h"

#include <iterator>

namespace pomodorolockcpp {

// Countdown and freeze timers.
const int kCountDownStartSeconds = 60;
const int kCountdownMinSeconds = 1;
const int kCountdownMaxSeconds = 3600;
const int kCountdownTickMs = 1000;
const int kChromeFreezeIntervalMs = 2000;
const int kTaskIndexWrap = 1000000;
const int kGpuRefreshIntervalMs = 2000;
const int kExitFallbackMs = 250;
const int kLoadingSafetyMs = 1500;
const int kRelaunchWaitMs = 15000;
const int kRelaunchChildrenSettleMs = 500;
const int kWorkoutTargetReps = 10;
const int kTaskLogDays = 7;
const int kDefaultSelectionRangeDays = 7;

// Cosmetic workout feedback; not tracked or persisted anywhere.
const double kCaloriePerRep = 0.2;

// Numeric conversion and volume limits.
const double kBytesPerMb = 1024.0 * 1024.0;
const double kPi = 3.14159265358979323846;
const double kVolumeStep = 2.0;
const double kVolumeMin = 0.0;
const double kVolumeMax = 4.0;

// HTTP status codes and reasons.
const int kHttpOkStatus = 200;
const wchar_t kHttpOkReason[] = L"OK";
const int kHttpForbiddenStatus = 403;
const wchar_t kHttpForbiddenReason[] = L"Forbidden";
const int kHttpSuccessMin = 200;
const int kHttpSuccessEnd = 300;

// Alpha and registry buffer sizes.
const BYTE kOpaqueAlpha = 255;
const std::size_t kRegistryBinaryBufferBytes = 32;
const std::size_t kRegistryStringBufferChars = 2048;
const BYTE kStartupApprovedEnabledFlag = 0x03;

// WAV/PCM format.
const int kPcmFormatTag = 1;
const int kPcmBitsPerSample = 16;
const std::size_t kWavHeaderBytes = 12;
const std::size_t kWavFmtChunkBytes = 16;
const std::size_t kWavDataStep = 2;
const int kInt16Min = -32768;
const int kInt16Max = 32767;
const char kOggSignature[] = "OggS";
const char kWavRiffSignature[] = "RIFF";
const char kWaveSignature[] = "WAVE";

}  // namespace pomodorolockcpp
