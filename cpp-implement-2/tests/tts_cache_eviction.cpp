#include <catch2/catch_test_macros.hpp>

#include "support/tts_cache_test_helpers.h"

using namespace pomodorolockcpp;
using namespace tts_cache_test;

TEST_CASE("TTS cache touches LRU metadata and evicts least recently used rows",
          "[unit][tts][cache]") {
    DatabaseGuard guard;
    OpenCacheDatabase();

    const auto megabyte = Blob(1024 * 1024, 0);
    REQUIRE(TtsCachePut("en", "female", "first", megabyte));
    REQUIRE(TtsCachePut("en", "female", "second", megabyte));
    REQUIRE(TtsCachePut("en", "female", "third", megabyte));
    REQUIRE(TtsCacheTotalBytes() == 3LL * 1024 * 1024);
    REQUIRE(ExecuteSql("UPDATE tts_cache SET last_used_at=100 WHERE text='first'"));
    REQUIRE(ExecuteSql("UPDATE tts_cache SET last_used_at=200 WHERE text='second'"));
    REQUIRE(ExecuteSql("UPDATE tts_cache SET last_used_at=300 WHERE text='third'"));

    std::vector<unsigned char> audio;
    REQUIRE(TtsCacheGet("en", "female", "first", audio));
    REQUIRE(TtsCacheGet("en", "female", "first", audio));
    REQUIRE(IntField("SELECT hit_count FROM tts_cache WHERE text='first'") == 2);
    REQUIRE(IntField("SELECT last_used_at FROM tts_cache WHERE text='first'") > 100);

    TtsCacheEvict(2LL * 1024 * 1024);
    REQUIRE(CountRows("text='first'") == 1);
    REQUIRE(CountRows("text='second'") == 0);
    REQUIRE(CountRows("text='third'") == 1);
    REQUIRE(TtsCacheTotalBytes() <= 2LL * 1024 * 1024);
    REQUIRE(TtsCacheRemove("en", "female", "third"));
    REQUIRE_FALSE(TtsCacheGet("en", "female", "third", audio));
}
