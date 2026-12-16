#include <catch2/catch_test_macros.hpp>

#include <stdexcept>
#include <string>

#include "adaptive/ring_buffer.h"

TEST_CASE("RingBuffer: capacity 0 is rejected") {
    REQUIRE_THROWS_AS(RingBuffer(0), std::invalid_argument);
}

TEST_CASE("RingBuffer: new buffer is empty") {
    RingBuffer buf(3);

    REQUIRE(buf.size() == 0);
    REQUIRE(buf.capacity() == 3);
}

TEST_CASE("RingBuffer: push below capacity keeps insertion order") {
    RingBuffer buf(3);
    buf.push("A");
    buf.push("B");

    REQUIRE(buf.size() == 2);
    REQUIRE(buf.at(0) == "A");
    REQUIRE(buf.at(1) == "B");
}

TEST_CASE("RingBuffer: exactly full") {
    RingBuffer buf(3);
    buf.push("A");
    buf.push("B");
    buf.push("C");

    REQUIRE(buf.size() == 3);
    REQUIRE(buf.at(0) == "A");
    REQUIRE(buf.at(1) == "B");
    REQUIRE(buf.at(2) == "C");
}

TEST_CASE("RingBuffer: push when full overwrites the oldest") {
    RingBuffer buf(3);
    buf.push("A");
    buf.push("B");
    buf.push("C");
    buf.push("D");

    REQUIRE(buf.size() == 3);
    REQUIRE(buf.at(0) == "B");   // oldest now
    REQUIRE(buf.at(1) == "C");
    REQUIRE(buf.at(2) == "D");   // newest
}

TEST_CASE("RingBuffer: many wrap-arounds keep only the last items") {
    RingBuffer buf(3);
    for (int i = 1; i <= 10; ++i) {
        buf.push(std::to_string(i));
    }

    REQUIRE(buf.size() == 3);
    REQUIRE(buf.at(0) == "8");
    REQUIRE(buf.at(1) == "9");
    REQUIRE(buf.at(2) == "10");
}

TEST_CASE("RingBuffer: capacity 1 always holds the last item") {
    RingBuffer buf(1);
    buf.push("A");
    buf.push("B");
    buf.push("C");

    REQUIRE(buf.size() == 1);
    REQUIRE(buf.at(0) == "C");
}

TEST_CASE("RingBuffer: at() out of range throws") {
    RingBuffer buf(3);
    buf.push("A");

    REQUIRE_NOTHROW(buf.at(0));
    REQUIRE_THROWS_AS(buf.at(1), std::out_of_range);
    REQUIRE_THROWS_AS(buf.at(100), std::out_of_range);
}

TEST_CASE("RingBuffer: at() on an empty buffer throws") {
    RingBuffer buf(3);
    REQUIRE_THROWS_AS(buf.at(0), std::out_of_range);
}

TEST_CASE("RingBuffer: clear empties the buffer and it can be reused") {
    RingBuffer buf(3);
    buf.push("A");
    buf.push("B");
    buf.push("C");
    buf.push("D");   // wrapped, so the oldest is no longer at index 0

    buf.clear();

    REQUIRE(buf.size() == 0);
    REQUIRE(buf.capacity() == 3);

    buf.push("X");
    buf.push("Y");

    REQUIRE(buf.size() == 2);
    REQUIRE(buf.at(0) == "X");
    REQUIRE(buf.at(1) == "Y");
}

TEST_CASE("RingBuffer: window of the last W keys, as used by Adaptive") {
    RingBuffer window(4);
    const char* keys[] = {"a", "b", "c", "d", "e", "f"};
    for (const char* k : keys) {
        window.push(k);
    }

    REQUIRE(window.size() == 4);
    REQUIRE(window.at(0) == "c");
    REQUIRE(window.at(1) == "d");
    REQUIRE(window.at(2) == "e");
    REQUIRE(window.at(3) == "f");
}