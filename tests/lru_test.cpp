#include <catch2/catch_test_macros.hpp>

#include <string>

#include "core/LRU.h"

TEST_CASE("LRU: get on empty cache is a miss") {
    LRU cache(3);

    GetResult r = cache.get("A");

    REQUIRE(r.get_status == Get::Miss);
    REQUIRE_FALSE(r.value.has_value());
}

TEST_CASE("LRU: put then get returns the value") {
    LRU cache(3);
    cache.put("A", "1");

    GetResult r = cache.get("A");

    REQUIRE(r.get_status == Get::HIT);
    REQUIRE(r.value.value() == "1");
}

TEST_CASE("LRU: put on a new key reports inserted and no eviction") {
    LRU cache(3);

    PutResult r = cache.put("A", "1");

    REQUIRE(r.inserted);
    REQUIRE_FALSE(r.evictedKey.has_value());
    REQUIRE(cache.size() == 1);
}

TEST_CASE("LRU: put on an existing key updates the value") {
    LRU cache(3);
    cache.put("A", "1");

    PutResult r = cache.put("A", "new");

    REQUIRE_FALSE(r.inserted);
    REQUIRE_FALSE(r.evictedKey.has_value());
    REQUIRE(cache.size() == 1);
    REQUIRE(cache.get("A").value.value() == "new");
}

TEST_CASE("LRU: project scenario - A,B,C then GET A then PUT D evicts B") {
    LRU cache(3);
    cache.put("A", "1");
    cache.put("B", "2");
    cache.put("C", "3");
    cache.get("A");

    PutResult r = cache.put("D", "4");

    REQUIRE(r.inserted);
    REQUIRE(r.evictedKey.has_value());
    REQUIRE(r.evictedKey.value() == "B");
    REQUIRE(cache.size() == 3);

    // oldest -> newest: C, A, D
    auto snap = cache.snapshot();
    REQUIRE(snap.size() == 3);
    REQUIRE(snap[0].first == "C");
    REQUIRE(snap[1].first == "A");
    REQUIRE(snap[2].first == "D");
}

TEST_CASE("LRU: without any GET the oldest key is evicted first") {
    LRU cache(3);
    cache.put("A", "1");
    cache.put("B", "2");
    cache.put("C", "3");

    PutResult r = cache.put("D", "4");

    REQUIRE(r.evictedKey.value() == "A");

    auto snap = cache.snapshot();
    REQUIRE(snap.size() == 3);
    REQUIRE(snap[0].first == "B");
    REQUIRE(snap[1].first == "C");
    REQUIRE(snap[2].first == "D");
}

TEST_CASE("LRU: put on an existing key also refreshes it") {
    LRU cache(3);
    cache.put("A", "1");
    cache.put("B", "2");
    cache.put("C", "3");
    cache.put("A", "updated");

    PutResult r = cache.put("D", "4");

    REQUIRE(r.evictedKey.value() == "B");

    auto snap = cache.snapshot();
    REQUIRE(snap.size() == 3);
    REQUIRE(snap[0].first == "C");
    REQUIRE(snap[1].first == "A");
    REQUIRE(snap[2].first == "D");
}

TEST_CASE("LRU: a missed get does not change the order") {
    LRU cache(3);
    cache.put("A", "1");
    cache.put("B", "2");

    cache.get("Z");

    auto snap = cache.snapshot();
    REQUIRE(snap.size() == 2);
    REQUIRE(snap[0].first == "A");
    REQUIRE(snap[1].first == "B");
}

TEST_CASE("LRU: capacity 1") {
    LRU cache(1);
    cache.put("A", "1");

    PutResult r = cache.put("B", "2");

    REQUIRE(r.evictedKey.value() == "A");
    REQUIRE(cache.size() == 1);
    REQUIRE(cache.get("A").get_status == Get::Miss);
    REQUIRE(cache.get("B").get_status == Get::HIT);
}

TEST_CASE("LRU: size never exceeds capacity") {
    LRU cache(3);
    for (int i = 0; i < 20; ++i) {
        cache.put("k" + std::to_string(i), "v");
        REQUIRE(cache.size() <= cache.capacity());
    }
    REQUIRE(cache.size() == 3);
}

TEST_CASE("LRU: remove an existing key") {
    LRU cache(3);
    cache.put("A", "1");
    cache.put("B", "2");

    REQUIRE(cache.remove("A"));

    REQUIRE(cache.size() == 1);
    REQUIRE(cache.get("A").get_status == Get::Miss);
    REQUIRE(cache.get("B").get_status == Get::HIT);
}

TEST_CASE("LRU: remove a missing key returns false and changes nothing") {
    LRU cache(3);
    cache.put("A", "1");

    REQUIRE_FALSE(cache.remove("Z"));

    REQUIRE(cache.size() == 1);
    auto snap = cache.snapshot();
    REQUIRE(snap.size() == 1);
    REQUIRE(snap[0].first == "A");
}

TEST_CASE("LRU: remove the oldest key") {
    LRU cache(3);
    cache.put("A", "1");
    cache.put("B", "2");
    cache.put("C", "3");

    REQUIRE(cache.remove("A"));

    auto snap = cache.snapshot();
    REQUIRE(snap.size() == 2);
    REQUIRE(snap[0].first == "B");
    REQUIRE(snap[1].first == "C");
}

TEST_CASE("LRU: remove the newest key") {
    LRU cache(3);
    cache.put("A", "1");
    cache.put("B", "2");
    cache.put("C", "3");

    REQUIRE(cache.remove("C"));

    auto snap = cache.snapshot();
    REQUIRE(snap.size() == 2);
    REQUIRE(snap[0].first == "A");
    REQUIRE(snap[1].first == "B");
}

TEST_CASE("LRU: remove a middle key") {
    LRU cache(3);
    cache.put("A", "1");
    cache.put("B", "2");
    cache.put("C", "3");

    REQUIRE(cache.remove("B"));

    auto snap = cache.snapshot();
    REQUIRE(snap.size() == 2);
    REQUIRE(snap[0].first == "A");
    REQUIRE(snap[1].first == "C");
}

TEST_CASE("LRU: a removed slot can be reused without eviction") {
    LRU cache(2);
    cache.put("A", "1");
    cache.put("B", "2");
    cache.remove("A");

    PutResult r = cache.put("C", "3");

    REQUIRE_FALSE(r.evictedKey.has_value());
    auto snap = cache.snapshot();
    REQUIRE(snap.size() == 2);
    REQUIRE(snap[0].first == "B");
    REQUIRE(snap[1].first == "C");
}

TEST_CASE("LRU: clear empties the cache and it can be reused") {
    LRU cache(2);
    cache.put("A", "1");
    cache.put("B", "2");

    cache.clear();

    REQUIRE(cache.size() == 0);
    REQUIRE(cache.snapshot().empty());
    REQUIRE(cache.get("A").get_status == Get::Miss);

    PutResult r = cache.put("C", "3");
    REQUIRE_FALSE(r.evictedKey.has_value());
    REQUIRE(cache.size() == 1);
    REQUIRE(cache.capacity() == 2);
}

TEST_CASE("LRU: snapshot is ordered from oldest to newest") {
    LRU cache(3);
    cache.put("A", "1");
    cache.put("B", "2");
    cache.put("C", "3");
    cache.get("A");

    auto snap = cache.snapshot();

    REQUIRE(snap.size() == 3);
    REQUIRE(snap[0].first == "B");
    REQUIRE(snap[0].second == "2");
    REQUIRE(snap[1].first == "C");
    REQUIRE(snap[1].second == "3");
    REQUIRE(snap[2].first == "A");
    REQUIRE(snap[2].second == "1");
}

TEST_CASE("LRU: snapshot of an empty cache is empty") {
    LRU cache(3);
    REQUIRE(cache.snapshot().empty());
}

TEST_CASE("LRU: policy and capacity") {
    LRU cache(5);
    REQUIRE(cache.policy() == Policy::LRU);
    REQUIRE(cache.capacity() == 5);
}