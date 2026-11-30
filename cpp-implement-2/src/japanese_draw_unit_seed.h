#pragma once
#include <cstddef>
namespace pomodorolockcpp {
struct KanaSeedRow {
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
extern const KanaSeedRow kKanaSeed[];
extern const std::size_t kKanaSeedCount;
}  // namespace pomodorolockcpp
