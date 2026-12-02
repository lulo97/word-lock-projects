#include <catch2/catch_test_macros.hpp>

#include "support/word_progress_test_helpers.h"

TEST_CASE("English task logging and selection work without the progress API",
          "[selection][database][english][runtime]") {
    word_progress_test::RunSelectionScenario(
        L"english", L"--test-open-english", word_progress_test::kEnglishScript,
        {"en:selection-memory", "en:selection-cycle",
         "en:selection-phase2", "en:selection-persisted"});
}
