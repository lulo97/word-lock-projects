#pragma once
#include <cstddef>
namespace pomodorolockcpp {
struct JapaneseDrawUnitSeedRow {
    int id;
    const char* script;
    const char* glyph;
    const char* romaji;
    const char* example;
    const char* reading;
    const char* meaning;
    int strokeCount;
    const char* strokes;  // strokes = JSON array of SVG path strings
};
extern const JapaneseDrawUnitSeedRow kJapaneseDrawUnitSeed[];
extern const std::size_t kJapaneseDrawUnitSeedCount;
}  // namespace pomodorolockcpp
