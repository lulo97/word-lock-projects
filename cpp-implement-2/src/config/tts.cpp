#include "config.h"

namespace pomodorolockcpp {

// TTS endpoint.
const wchar_t kTtsHost[] = L"127.0.0.1";
const unsigned short kTtsPort = 8080;
const wchar_t kTtsPath[] = L"/tts";
const wchar_t kTtsUnavailableMessage[] = L"TTS server is not available at 127.0.0.1:8080.";

// Mock mode and cache.
const wchar_t kTtsMockEnv[] = L"POMODOROLOCKCPP_TTS_MOCK";
const wchar_t kTtsMockFailValue[] = L"fail";
const char kTtsVoice[] = "female";
const std::int64_t kTtsCacheMaxBytes = 200LL * 1024 * 1024;

// HTTP request settings.
const wchar_t kTtsUserAgent[] = L"PomodoroLockCpp TTS/1.0";
const wchar_t kTtsHttpPostMethod[] = L"POST";
const wchar_t kTtsContentTypeHeader[] = L"Content-Type: application/json\r\n";
const DWORD kTtsHttpResolveTimeoutMs = 5000;
const DWORD kTtsHttpDataTimeoutMs = 300000;
const std::size_t kTtsReadChunkBytes = 16384;

// ffmpeg integration.
const wchar_t kFfmpegExecutable[] = L"ffmpeg.exe";
const wchar_t kTtsTempStemPrefix[] = L"pomodorolockcpp_tts_";
const wchar_t kFfmpegQuietOverwritePrefix[] = L"-v quiet -y -i ";
const wchar_t kFfmpegOggOptions[] = L" -vn -c:a libvorbis -q:a 4 -f ogg ";
const wchar_t kFfmpegWavOptions[] = L" -vn -c:a pcm_s16le -f wav ";

// Mock tone generation.
const int kMockTtsSampleRate = 24000;
const int kMockTtsSampleCount = kMockTtsSampleRate / 2;
const double kMockTtsToneHz = 220.0;
const double kMockTtsAmplitude = 12000.0;

}  // namespace pomodorolockcpp
