#include "app.h"

namespace pomodorolockcpp {

bool ConvertWavToOgg(const std::vector<unsigned char>& wav,
                     std::vector<unsigned char>& ogg) {
    ogg.clear();
    if (wav.empty()) {
        return false;
    }

    const TtsTempFiles files = MakeTtsTempFiles(L".wav", L".ogg");
    if (!WriteTtsTempFile(files.input, wav)) {
        return false;
    }

    const std::wstring arguments = kFfmpegQuietOverwritePrefix + QuoteTtsPath(files.input) +
                                   kFfmpegOggOptions + QuoteTtsPath(files.output);
    if (!RunTtsFfmpeg(arguments) || !ReadTtsTempFile(files.output, ogg)) {
        ogg.clear();
        return false;
    }
    if (ogg.size() < 4 || std::memcmp(ogg.data(), kOggSignature, 4) != 0) {
        ogg.clear();
        return false;
    }
    return true;
}

bool ConvertOggToWav(const std::vector<unsigned char>& ogg,
                     std::vector<unsigned char>& wav) {
    wav.clear();
    if (ogg.size() < 4 || std::memcmp(ogg.data(), kOggSignature, 4) != 0) {
        return false;
    }

    const TtsTempFiles files = MakeTtsTempFiles(L".ogg", L".wav");
    if (!WriteTtsTempFile(files.input, ogg)) {
        return false;
    }

    const std::wstring arguments = kFfmpegQuietOverwritePrefix + QuoteTtsPath(files.input) +
                                   kFfmpegWavOptions + QuoteTtsPath(files.output);
    if (!RunTtsFfmpeg(arguments) || !ReadTtsTempFile(files.output, wav)) {
        wav.clear();
        return false;
    }
    if (wav.size() < kWavHeaderBytes || std::memcmp(wav.data(), kWavRiffSignature, 4) != 0 ||
        std::memcmp(wav.data() + 8, kWaveSignature, 4) != 0) {
        wav.clear();
        return false;
    }
    return true;
}

}  // namespace pomodorolockcpp
