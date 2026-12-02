#include <catch2/catch_test_macros.hpp>

#include "support/tts_cache_test_helpers.h"

using namespace pomodorolockcpp;
using namespace tts_cache_test;

TEST_CASE("TTS cache round-trips audio and isolates lang, voice and text",
          "[unit][tts][cache]") {
    DatabaseGuard guard;
    OpenCacheDatabase();

    const auto hello = Blob(5, 1);
    const auto overwritten = Blob(3, 9);
    const auto unicode = Blob(4, 40);
    const std::string sakura = WideToUtf8(L"桜");
    const std::string vietnamese = WideToUtf8(L"tiếng Việt");

    std::vector<unsigned char> audio;
    REQUIRE_FALSE(TtsCacheGet("en", "female", "hello", audio));
    REQUIRE(TtsCachePut("en", "female", "hello", hello));
    REQUIRE(TtsCacheGet("en", "female", "hello", audio));
    REQUIRE(audio == hello);
    REQUIRE_FALSE(TtsCacheGet("ja", "female", "hello", audio));
    REQUIRE_FALSE(TtsCacheGet("en", "male", "hello", audio));
    REQUIRE_FALSE(TtsCacheGet("en", "female", "hello ", audio));
    REQUIRE(TtsCachePut("en", "female", "hello", overwritten));
    REQUIRE(TtsCacheGet("en", "female", "hello", audio));
    REQUIRE(audio == overwritten);
    REQUIRE_FALSE(TtsCachePut("en", "female", "empty", {}));
    REQUIRE(CountRows("text='empty'") == 0);
    REQUIRE(TtsCachePut("ja", "female", sakura, unicode));
    REQUIRE(TtsCacheGet("ja", "female", sakura, audio));
    REQUIRE(audio == unicode);
    REQUIRE(TtsCachePut("vi", "female", vietnamese, unicode));
    REQUIRE(TtsCacheGet("vi", "female", vietnamese, audio));
    REQUIRE(audio == unicode);
}
