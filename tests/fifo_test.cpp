#include <catch2/catch_test_macros.hpp>
#include <string>
#include "core/FIFO.h"

TEST_CASE("FIFO: get on empty cache is a miss") {
    FIFO cache(3);

    GetResult r = cache.get("A");

    REQUIRE(r.get_status == Get::Miss);
    REQUIRE_FALSE(r.value.has_value());
}

TEST_CASE("FIFO: put then get returns the value") {
    FIFO cache(3);
    cache.put("A", "1");

    GetResult r = cache.get("A");

    REQUIRE(r.get_status == Get::HIT);
    REQUIRE(r.value.value() == "1");
}

TEST_CASE("FIFO: put on a new key reports inserted and no eviction") {
    FIFO cache(3);

    PutResult r = cache.put("A", "1");

    REQUIRE(r.inserted);
    REQUIRE_FALSE(r.evictedKey.has_value());
    REQUIRE(cache.size() == 1);
}

TEST_CASE("FIFO: put on an existing key updates the value") {
    FIFO cache(3);
    cache.put("A", "1");

    PutResult r = cache.put("A", "new");

    REQUIRE_FALSE(r.inserted);
    REQUIRE_FALSE(r.evictedKey.has_value());
    REQUIRE(cache.size() == 1);
    REQUIRE(cache.get("A").value.value() == "new");
}

TEST_CASE("FIFO: project scenario - A,B,C then GET A then PUT D evicts A") {
    FIFO cache(3);
    cache.put("A", "1");
    cache.put("B", "2");
    cache.put("C", "3");
    cache.get("A");   // in LRU this would save A, in FIFO it must not

    PutResult r = cache.put("D", "4");

    REQUIRE(r.inserted);
    REQUIRE(r.evictedKey.has_value());
    REQUIRE(r.evictedKey.value() == "A");
    REQUIRE(cache.size() == 3);

    // oldest -> newest: B, C, D
    auto snap = cache.snapshot();
    REQUIRE(snap.size() == 3);
    REQUIRE(snap[0].first == "B");
    REQUIRE(snap[1].first == "C");
    REQUIRE(snap[2].first == "D");
}

TEST_CASE("FIFO: get does not change the order") {
    FIFO cache(3);
    cache.put("A", "1");
    cache.put("B", "2");
    cache.put("C", "3");

    cache.get("A");
    cache.get("A");

    auto snap = cache.snapshot();
    REQUIRE(snap.size() == 3);
    REQUIRE(snap[0].first == "A");   // still the oldest
    REQUIRE(snap[1].first == "B");
    REQUIRE(snap[2].first == "C");
}

TEST_CASE("FIFO: put on an existing key does not change the order") {
    FIFO cache(3);
    cache.put("A", "1");
    cache.put("B", "2");
    cache.put("C", "3");
    cache.put("A", "updated");

    PutResult r = cache.put("D", "4");

    // A keeps its original place, so A is still the first to leave
    REQUIRE(r.evictedKey.value() == "A");

    auto snap = cache.snapshot();
    REQUIRE(snap.size() == 3);
    REQUIRE(snap[0].first == "B");
    REQUIRE(snap[1].first == "C");
    REQUIRE(snap[2].first == "D");
}

TEST_CASE("FIFO: updated value is kept until the key is evicted") {
    FIFO cache(2);
    cache.put("A", "1");
    cache.put("B", "2");
    cache.put("A", "updated");

    auto snap = cache.snapshot();

    REQUIRE(snap[0].first == "A");
    REQUIRE(snap[0].second == "updated");
}

TEST_CASE("FIFO: keys are evicted in insertion order") {
    FIFO cache(2);
    cache.put("A", "1");
    cache.put("B", "2");

    REQUIRE(cache.put("C", "3").evictedKey.value() == "A");
    REQUIRE(cache.put("D", "4").evictedKey.value() == "B");
    REQUIRE(cache.put("E", "5").evictedKey.value() == "C");
}

TEST_CASE("FIFO: a missed get does not change the order") {
    FIFO cache(3);
    cache.put("A", "1");
    cache.put("B", "2");

    cache.get("Z");

    auto snap = cache.snapshot();
    REQUIRE(snap.size() == 2);
    REQUIRE(snap[0].first == "A");
    REQUIRE(snap[1].first == "B");
}

TEST_CASE("FIFO: capacity 1") {
    FIFO cache(1);
    cache.put("A", "1");

    PutResult r = cache.put("B", "2");

    REQUIRE(r.evictedKey.value() == "A");
    REQUIRE(cache.size() == 1);
    REQUIRE(cache.get("A").get_status == Get::Miss);
    REQUIRE(cache.get("B").get_status == Get::HIT);
}

TEST_CASE("FIFO: size never exceeds capacity") {
    FIFO cache(3);
    for (int i = 0; i < 20; ++i) {
        cache.put("k" + std::to_string(i), "v");
        REQUIRE(cache.size() <= cache.capacity());
    }
    REQUIRE(cache.size() == 3);
}

TEST_CASE("FIFO: remove an existing key") {
    FIFO cache(3);
    cache.put("A", "1");
    cache.put("B", "2");

    REQUIRE(cache.remove("A"));

    REQUIRE(cache.size() == 1);
    REQUIRE(cache.get("A").get_status == Get::Miss);
    REQUIRE(cache.get("B").get_status == Get::HIT);
}

TEST_CASE("FIFO: remove a missing key returns false and changes nothing") {
    FIFO cache(3);
    cache.put("A", "1");

    REQUIRE_FALSE(cache.remove("Z"));

    REQUIRE(cache.size() == 1);
    auto snap = cache.snapshot();
    REQUIRE(snap.size() == 1);
    REQUIRE(snap[0].first == "A");
}

TEST_CASE("FIFO: remove the oldest key") {
    FIFO cache(3);
    cache.put("A", "1");
    cache.put("B", "2");
    cache.put("C", "3");

    REQUIRE(cache.remove("A"));

    auto snap = cache.snapshot();
    REQUIRE(snap.size() == 2);
    REQUIRE(snap[0].first == "B");
    REQUIRE(snap[1].first == "C");
}

TEST_CASE("FIFO: remove the newest key") {
    FIFO cache(3);
    cache.put("A", "1");
    cache.put("B", "2");
    cache.put("C", "3");

    REQUIRE(cache.remove("C"));

    auto snap = cache.snapshot();
    REQUIRE(snap.size() == 2);
    REQUIRE(snap[0].first == "A");
    REQUIRE(snap[1].first == "B");
}

TEST_CASE("FIFO: remove a middle key") {
    FIFO cache(3);
    cache.put("A", "1");
    cache.put("B", "2");
    cache.put("C", "3");

    REQUIRE(cache.remove("B"));

    auto snap = cache.snapshot();
    REQUIRE(snap.size() == 2);
    REQUIRE(snap[0].first == "A");
    REQUIRE(snap[1].first == "C");
}

TEST_CASE("FIFO: a removed slot can be reused without eviction") {
    FIFO cache(2);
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

TEST_CASE("FIFO: clear empties the cache and it can be reused") {
    FIFO cache(2);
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

TEST_CASE("FIFO: snapshot is ordered from oldest to newest") {
    FIFO cache(3);
    cache.put("A", "1");
    cache.put("B", "2");
    cache.put("C", "3");

    auto snap = cache.snapshot();

    REQUIRE(snap.size() == 3);
    REQUIRE(snap[0].first == "A");
    REQUIRE(snap[0].second == "1");
    REQUIRE(snap[1].first == "B");
    REQUIRE(snap[1].second == "2");
    REQUIRE(snap[2].first == "C");
    REQUIRE(snap[2].second == "3");
}

TEST_CASE("FIFO: snapshot of an empty cache is empty") {
    FIFO cache(3);
    REQUIRE(cache.snapshot().empty());
}

TEST_CASE("FIFO: policy and capacity") {
    FIFO cache(5);
    REQUIRE(cache.policy() == Policy::FIFO);
    REQUIRE(cache.capacity() == 5);
}