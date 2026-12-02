#include <catch2/catch_test_macros.hpp>

#include "support/word_progress_test_helpers.h"

TEST_CASE("Japanese task logging and selection work without the progress API",
          "[selection][database][japanese][runtime]") {
    word_progress_test::RunSelectionScenario(
        L"japanese", L"--test-open-japanese", word_progress_test::kJapaneseScript,
        {"jp:selection-memory", "jp:selection-cycle",
         "jp:selection-phase2", "jp:selection-persisted"});
}
