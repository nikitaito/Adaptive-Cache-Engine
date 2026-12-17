#include <catch2/catch_test_macros.hpp>

#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "engine/cache_engine.h"

using Entries = std::vector<std::pair<std::string, std::string>>;

// ---------- construction ----------

TEST_CASE("CacheEngine: capacity 0 is rejected") {
    REQUIRE_THROWS_AS(CacheEngine(0), std::invalid_argument);
}

TEST_CASE("CacheEngine: a new engine is empty, FIFO and has zero stats") {
    CacheEngine e(3);

    REQUIRE(e.Capacity() == 3);
    REQUIRE(e.Size() == 0);
    REQUIRE(e.GetMode() == Mode::FIFO);
    REQUIRE(e.GetPolicy() == Policy::FIFO);
    REQUIRE(e.GetCacheData().empty());

    Stats s = e.GetState();
    REQUIRE(s.hits == 0);
    REQUIRE(s.misses == 0);
    REQUIRE(s.evictions == 0);
    REQUIRE(s.switches == 0);
}

// ---------- put / get / remove ----------

TEST_CASE("CacheEngine: put then get returns the value") {
    CacheEngine e(3);

    PutResult p = e.Put("A", "1");
    REQUIRE(p.inserted);
    REQUIRE_FALSE(p.evictedKey.has_value());

    GetResult g = e.Get("A");
    REQUIRE(g.get_status == Get::HIT);
    REQUIRE(g.value == "1");
}

TEST_CASE("CacheEngine: get of a missing key is a miss") {
    CacheEngine e(3);

    GetResult g = e.Get("nope");
    REQUIRE(g.get_status == Get::Miss);
    REQUIRE_FALSE(g.value.has_value());
}

TEST_CASE("CacheEngine: put on an existing key updates the value only") {
    CacheEngine e(3);
    e.Put("A", "1");

    PutResult p = e.Put("A", "2");
    REQUIRE_FALSE(p.inserted);
    REQUIRE_FALSE(p.evictedKey.has_value());
    REQUIRE(e.Size() == 1);
    REQUIRE(e.Get("A").value == "2");
}

TEST_CASE("CacheEngine: remove") {
    CacheEngine e(3);
    e.Put("A", "1");
    e.Put("B", "2");

    REQUIRE(e.Remove("A"));
    REQUIRE(e.Size() == 1);
    REQUIRE(e.Get("A").get_status == Get::Miss);

    REQUIRE_FALSE(e.Remove("A"));     // already gone
    REQUIRE_FALSE(e.Remove("Z"));     // never existed
    REQUIRE(e.Size() == 1);
}

TEST_CASE("CacheEngine: GetCacheData is ordered oldest -> newest") {
    CacheEngine e(3);
    e.Put("A", "1");
    e.Put("B", "2");
    e.Put("C", "3");

    Entries expected{{"A", "1"}, {"B", "2"}, {"C", "3"}};
    REQUIRE(e.GetCacheData() == expected);
}

// ---------- stats ----------

TEST_CASE("CacheEngine: hits and misses are counted by get only") {
    CacheEngine e(3);
    e.Put("A", "1");                 // put is not a hit or a miss
    e.Get("A");                      // hit
    e.Get("A");                      // hit
    e.Get("X");                      // miss

    Stats s = e.GetState();
    REQUIRE(s.hits == 2);
    REQUIRE(s.misses == 1);
}

TEST_CASE("CacheEngine: evictions are counted and the evicted key is reported") {
    CacheEngine e(2);                // FIFO
    e.Put("A", "1");
    e.Put("B", "2");
    REQUIRE(e.GetState().evictions == 0);

    PutResult p = e.Put("C", "3");
    REQUIRE(p.inserted);
    REQUIRE(p.evictedKey == "A");
    REQUIRE(e.GetState().evictions == 1);

    e.Put("C", "33");                // update, no eviction
    REQUIRE(e.GetState().evictions == 1);
}

TEST_CASE("CacheEngine: remove does not touch the stats") {
    CacheEngine e(2);
    e.Put("A", "1");
    e.Get("A");
    e.Remove("A");

    Stats s = e.GetState();
    REQUIRE(s.hits == 1);
    REQUIRE(s.misses == 0);
    REQUIRE(s.evictions == 0);
}

TEST_CASE("CacheEngine: clear empties the cache but keeps the stats") {
    CacheEngine e(2);
    e.Put("A", "1");
    e.Get("A");
    e.Get("X");

    e.Clear();
    REQUIRE(e.Size() == 0);
    REQUIRE(e.GetCacheData().empty());
    REQUIRE(e.GetState().hits == 1);
    REQUIRE(e.GetState().misses == 1);

    e.Put("B", "2");                 // still usable
    REQUIRE(e.Get("B").get_status == Get::HIT);
}

// ---------- FIFO / LRU behaviour through the engine ----------

TEST_CASE("CacheEngine: FIFO evicts the oldest even after a get") {
    CacheEngine e(3);
    e.Put("A", "1");
    e.Put("B", "2");
    e.Put("C", "3");
    e.Get("A");

    REQUIRE(e.Put("D", "4").evictedKey == "A");
}

TEST_CASE("CacheEngine: LRU evicts the least recently used") {
    CacheEngine e(3);
    e.SetMode(Mode::LRU);
    e.Put("A", "1");
    e.Put("B", "2");
    e.Put("C", "3");
    e.Get("A");

    REQUIRE(e.Put("D", "4").evictedKey == "B");
}

// ---------- manual mode switching ----------

TEST_CASE("CacheEngine: SetMode reports the mode and the real policy") {
    CacheEngine e(3);

    e.SetMode(Mode::LRU);
    REQUIRE(e.GetMode() == Mode::LRU);
    REQUIRE(e.GetPolicy() == Policy::LRU);

    e.SetMode(Mode::FIFO);
    REQUIRE(e.GetMode() == Mode::FIFO);
    REQUIRE(e.GetPolicy() == Policy::FIFO);

    e.SetMode(Mode::ADAPTIVE);
    REQUIRE(e.GetMode() == Mode::ADAPTIVE);
    REQUIRE(e.GetPolicy() == Policy::FIFO);   // starts from the current policy
}

TEST_CASE("CacheEngine: FIFO -> LRU keeps the entries and their order") {
    CacheEngine e(3);
    e.Put("A", "1");
    e.Put("B", "2");
    e.Put("C", "3");
    e.Get("A");                      // FIFO: order does not change

    e.SetMode(Mode::LRU);
    Entries expected{{"A", "1"}, {"B", "2"}, {"C", "3"}};
    REQUIRE(e.GetCacheData() == expected);

    REQUIRE(e.Put("D", "4").evictedKey == "A");   // A is the oldest, so LRU drops it
}

TEST_CASE("CacheEngine: LRU -> FIFO keeps the entries and their order") {
    CacheEngine e(3);
    e.SetMode(Mode::LRU);
    e.Put("A", "1");
    e.Put("B", "2");
    e.Put("C", "3");
    e.Get("A");                      // LRU order is now B, C, A

    e.SetMode(Mode::FIFO);
    Entries expected{{"B", "2"}, {"C", "3"}, {"A", "1"}};
    REQUIRE(e.GetCacheData() == expected);

    REQUIRE(e.Put("D", "4").evictedKey == "B");
}

TEST_CASE("CacheEngine: a manual switch keeps the stats and is not counted as a switch") {
    CacheEngine e(2);
    e.Put("A", "1");
    e.Get("A");
    e.Get("X");

    e.SetMode(Mode::LRU);
    e.SetMode(Mode::FIFO);

    Stats s = e.GetState();
    REQUIRE(s.hits == 1);
    REQUIRE(s.misses == 1);
    REQUIRE(s.switches == 0);
}

TEST_CASE("CacheEngine: setting the same mode again changes nothing") {
    CacheEngine e(3);
    e.Put("A", "1");
    e.Put("B", "2");

    e.SetMode(Mode::FIFO);
    Entries expected{{"A", "1"}, {"B", "2"}};
    REQUIRE(e.GetCacheData() == expected);
    REQUIRE(e.GetPolicy() == Policy::FIFO);
}

// ---------- adaptive: parameters ----------

TEST_CASE("CacheEngine: default adaptive parameters are W=100, E=25") {
    CacheEngine e(3);
    REQUIRE(e.adaptive_params().window == 100);
    REQUIRE(e.adaptive_params().interval == 25);
}

TEST_CASE("CacheEngine: custom adaptive parameters are stored and remembered") {
    CacheEngine e(3);
    e.SetMode(Mode::ADAPTIVE, AdaptiveParams{5, 2});
    REQUIRE(e.adaptive_params().window == 5);
    REQUIRE(e.adaptive_params().interval == 2);

    e.SetMode(Mode::FIFO);
    e.SetMode(Mode::ADAPTIVE);       // no parameters given: reuse the last ones
    REQUIRE(e.adaptive_params().window == 5);
    REQUIRE(e.adaptive_params().interval == 2);
}

TEST_CASE("CacheEngine: invalid adaptive parameters are rejected and nothing changes") {
    CacheEngine e(3);

    REQUIRE_THROWS_AS(e.SetMode(Mode::ADAPTIVE, AdaptiveParams{0, 5}), std::invalid_argument);
    REQUIRE_THROWS_AS(e.SetMode(Mode::ADAPTIVE, AdaptiveParams{5, 0}), std::invalid_argument);

    REQUIRE(e.GetMode() == Mode::FIFO);
    REQUIRE(e.adaptive_params().window == 100);
    REQUIRE(e.adaptive_params().interval == 25);
}

// ---------- adaptive: behaviour ----------

// Capacity 2, window A B A C A: LRU gets 2 hits, FIFO only 1  -> LRU wins.
TEST_CASE("CacheEngine: adaptive switches FIFO -> LRU when LRU is better") {
    CacheEngine e(2);
    e.SetMode(Mode::ADAPTIVE, AdaptiveParams{5, 100});

    for (const char* k : {"A", "B", "A", "C"}) {
        e.Get(k);
        REQUIRE(e.GetPolicy() == Policy::FIFO);   // window not full yet
    }
    REQUIRE(e.GetState().switches == 0);

    e.Get("A");                                   // 5th get: first evaluation
    REQUIRE(e.GetPolicy() == Policy::LRU);
    REQUIRE(e.GetMode() == Mode::ADAPTIVE);
    REQUIRE(e.GetState().switches == 1);
}

// Capacity 2, window A B A C B: FIFO gets 2 hits, LRU only 1  -> FIFO wins.
TEST_CASE("CacheEngine: adaptive switches LRU -> FIFO when FIFO is better") {
    CacheEngine e(2);
    e.SetMode(Mode::LRU);
    e.SetMode(Mode::ADAPTIVE, AdaptiveParams{5, 100});
    REQUIRE(e.GetPolicy() == Policy::LRU);        // starts from the current policy

    for (const char* k : {"A", "B", "A", "C", "B"}) e.Get(k);

    REQUIRE(e.GetPolicy() == Policy::FIFO);
    REQUIRE(e.GetState().switches == 1);
}

TEST_CASE("CacheEngine: a tie keeps the current policy") {
    CacheEngine e(2);
    e.SetMode(Mode::ADAPTIVE, AdaptiveParams{3, 100});

    for (const char* k : {"A", "A", "A"}) e.Get(k);   // FIFO 2 hits, LRU 2 hits

    REQUIRE(e.GetPolicy() == Policy::FIFO);
    REQUIRE(e.GetState().switches == 0);
}

TEST_CASE("CacheEngine: shadow caches never touch the real stats or content") {
    CacheEngine e(2);
    e.SetMode(Mode::ADAPTIVE, AdaptiveParams{5, 100});

    for (const char* k : {"A", "B", "A", "C", "A"}) e.Get(k);   // nothing was ever put

    Stats s = e.GetState();
    REQUIRE(s.hits == 0);             // shadow hits are not real hits
    REQUIRE(s.misses == 5);
    REQUIRE(s.evictions == 0);        // shadow evictions are not real evictions
    REQUIRE(e.Size() == 0);           // shadow inserts do not leak into the real cache
}

TEST_CASE("CacheEngine: the switch keeps the content and its order") {
    CacheEngine e(2);
    e.Put("A", "1");
    e.Put("B", "2");
    e.SetMode(Mode::ADAPTIVE, AdaptiveParams{5, 100});

    for (const char* k : {"A", "B", "A", "C", "A"}) e.Get(k);

    REQUIRE(e.GetPolicy() == Policy::LRU);
    Entries expected{{"A", "1"}, {"B", "2"}};
    REQUIRE(e.GetCacheData() == expected);

    Stats s = e.GetState();           // real cache: A hit, B hit, A hit, C miss, A hit
    REQUIRE(s.hits == 4);
    REQUIRE(s.misses == 1);
    REQUIRE(s.switches == 1);
}

TEST_CASE("CacheEngine: only gets feed the adaptive window") {
    CacheEngine e(2);
    e.SetMode(Mode::ADAPTIVE, AdaptiveParams{5, 100});

    e.Put("A", "1");
    e.Put("B", "2");
    e.Remove("A");
    e.Put("C", "3");
    e.Put("D", "4");
    e.Put("E", "5");                  // many puts, still zero gets
    REQUIRE(e.GetState().switches == 0);

    for (const char* k : {"A", "B", "A", "C"}) e.Get(k);
    REQUIRE(e.GetPolicy() == Policy::FIFO);       // only 4 gets so far
    e.Get("A");                                   // the 5th get triggers the evaluation
    REQUIRE(e.GetPolicy() == Policy::LRU);
    REQUIRE(e.GetState().switches == 1);
}

TEST_CASE("CacheEngine: leaving adaptive stops the evaluations") {
    CacheEngine e(2);
    e.SetMode(Mode::ADAPTIVE, AdaptiveParams{5, 100});
    e.SetMode(Mode::FIFO);

    for (const char* k : {"A", "B", "A", "C", "A"}) e.Get(k);

    REQUIRE(e.GetPolicy() == Policy::FIFO);
    REQUIRE(e.GetState().switches == 0);
}

TEST_CASE("CacheEngine: entering adaptive again starts a fresh window") {
    CacheEngine e(2);
    e.SetMode(Mode::ADAPTIVE, AdaptiveParams{5, 100});
    for (const char* k : {"X", "X", "X"}) e.Get(k);

    e.SetMode(Mode::ADAPTIVE, AdaptiveParams{5, 100});   // window reset
    for (const char* k : {"A", "B", "A", "C", "A"}) e.Get(k);

    REQUIRE(e.GetPolicy() == Policy::LRU);               // evaluated exactly at the 5th new get
    REQUIRE(e.GetState().switches == 1);
}