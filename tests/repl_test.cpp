#include <catch2/catch_test_macros.hpp>

#include <sstream>
#include <string>

#include "cli/repl.h"

// Runs a whole script (one command per line) and returns everything the REPL printed.
static std::string run(const std::string& script, bool prompt = false) {
    std::istringstream in(script);
    std::ostringstream out;
    Repl repl;
    repl.Run(in, out, prompt);
    return out.str();
}

static bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

// The example session from the project description.
TEST_CASE("Repl: sample LRU session from the project description") {
    std::string out = run(
        "CREATE 3\n"
        "MODE LRU\n"
        "PUT A 1\n"
        "PUT B 2\n"
        "PUT C 3\n"
        "GET A\n"
        "PUT D 4\n"
        "DISPLAY\n"
        "GET Z\n"
        "REMOVE Z\n"
        "STATS\n"
        "EXIT\n");

    std::string expected =
        "OK  (capacity 3)\n"
        "OK  (mode LRU)\n"
        "OK\n"
        "OK\n"
        "OK\n"
        "HIT: 1\n"
        "OK  (evicted B)\n"
        "[LRU] least recently used -> most recently used\n"
        "  C=3, A=1, D=4\n"
        "  size 3/3\n"
        "MISS: key not found\n"
        "NOT PRESENT (no change)\n"
        "Mode: LRU\n"
        "Capacity: 3  Size: 3\n"
        "Hits: 1  Misses: 1  Hit rate: 50.00%\n"
        "Evictions: 1\n"
        "Switches: N/A\n";
    REQUIRE(out == expected);
}

TEST_CASE("Repl: FIFO shows oldest -> newest and does not reorder on GET") {
    std::string out = run(
        "CREATE 3\n"
        "PUT A 1\nPUT B 2\nPUT C 3\n"
        "GET A\n"
        "PUT D 4\n"
        "DISPLAY\n");

    REQUIRE(contains(out, "OK  (evicted A)\n"));
    REQUIRE(contains(out, "[FIFO] oldest -> newest\n  B=2, C=3, D=4\n  size 3/3\n"));
}

TEST_CASE("Repl: DISPLAY of an empty cache") {
    std::string out = run("CREATE 4\nDISPLAY\n");
    REQUIRE(contains(out, "  (empty)\n  size 0/4\n"));
}

TEST_CASE("Repl: REMOVE of an existing key") {
    std::string out = run("CREATE 2\nPUT A 1\nREMOVE A\nGET A\n");
    REQUIRE(contains(out, "REMOVED: A\n"));
    REQUIRE(contains(out, "MISS: key not found\n"));
}

TEST_CASE("Repl: Hit rate is N/A before any GET") {
    std::string out = run("CREATE 2\nPUT A 1\nSTATS\n");
    REQUIRE(contains(out, "Hits: 0  Misses: 0  Hit rate: N/A\n"));
}

TEST_CASE("Repl: values may contain spaces") {
    std::string out = run("CREATE 2\nPUT name hello big world\nGET name\n");
    REQUIRE(contains(out, "HIT: hello big world\n"));
}

TEST_CASE("Repl: cache commands before CREATE are errors") {
    std::string out = run("PUT A 1\nGET A\nDISPLAY\nSTATS\nMODE LRU\nCLEAR\nREMOVE A\n");

    size_t count = 0;
    for (size_t pos = out.find("ERROR: no cache"); pos != std::string::npos;
         pos = out.find("ERROR: no cache", pos + 1)) {
        ++count;
    }
    REQUIRE(count == 7);
}

TEST_CASE("Repl: invalid input prints an error and the loop goes on") {
    std::string out = run("CREATE 0\nFLY away\nCREATE 2\nPUT A\nPUT A 1\nGET A\n");

    REQUIRE(contains(out, "ERROR: capacity must be a positive integer"));
    REQUIRE(contains(out, "ERROR: unknown command 'FLY'"));
    REQUIRE(contains(out, "ERROR: usage: PUT <key> <value>"));
    REQUIRE(contains(out, "HIT: 1\n"));
}

TEST_CASE("Repl: a failed CREATE keeps the existing cache") {
    std::string out = run("CREATE 2\nPUT A 1\nCREATE -5\nGET A\n");
    REQUIRE(contains(out, "HIT: 1\n"));
}

TEST_CASE("Repl: CREATE again gives an empty cache and zeroed stats") {
    std::string out = run("CREATE 2\nPUT A 1\nGET A\nCREATE 5\nGET A\nSTATS\n");

    REQUIRE(contains(out, "MISS: key not found\n"));            // A is gone
    REQUIRE(contains(out, "Capacity: 5  Size: 0\n"));
    REQUIRE(contains(out, "Hits: 0  Misses: 1  Hit rate: 0.00%\n"));
}

TEST_CASE("Repl: CLEAR empties the cache but keeps the stats") {
    std::string out = run("CREATE 2\nPUT A 1\nGET A\nCLEAR\nSTATS\n");
    REQUIRE(contains(out, "Capacity: 2  Size: 0\n"));
    REQUIRE(contains(out, "Hits: 1  Misses: 0  Hit rate: 100.00%\n"));
}

TEST_CASE("Repl: switching mode keeps the content") {
    std::string out = run("CREATE 3\nPUT A 1\nPUT B 2\nMODE LRU\nDISPLAY\n");
    REQUIRE(contains(out, "OK  (mode LRU)\n"));
    REQUIRE(contains(out, "[LRU] least recently used -> most recently used\n  A=1, B=2\n"));
}

TEST_CASE("Repl: ADAPTIVE switches policy and STATS reports it") {
    // capacity 2, window A B A C A: LRU gets 2 hits, FIFO only 1
    std::string out = run(
        "CREATE 2\n"
        "MODE ADAPTIVE 5 100\n"
        "GET A\nGET B\nGET A\nGET C\nGET A\n"
        "STATS\n");

    REQUIRE(contains(out, "OK  (mode ADAPTIVE)\n"));
    REQUIRE(contains(out, "Mode: ADAPTIVE (active: LRU)\n"));
    REQUIRE(contains(out, "Switches: 1\n"));
    REQUIRE(contains(out, "Window W=5  Interval E=100\n"));
}

TEST_CASE("Repl: SEED generates a random sequence and remembers the seed") {
    std::istringstream in("CREATE 8\nSEED 100 42\n");
    std::ostringstream out;
    Repl repl;
    REQUIRE(repl.GetSeed() == 1);          // default
    repl.Run(in, out);

    REQUIRE(out.str() ==
            "OK  (capacity 8)\n"
            "OK  (generated 100 random requests, keys A..P, seed 42)\n");
    REQUIRE(repl.GetSeed() == 42);
}

TEST_CASE("Repl: SEED without a seed keeps the current one") {
    std::istringstream in("CREATE 4\nSEED 10\nSEED 10 7\nSEED 10\n");
    std::ostringstream out;
    Repl repl;
    repl.Run(in, out);

    REQUIRE(contains(out.str(), "OK  (generated 10 random requests, keys A..H, seed 1)\n"));
    REQUIRE(contains(out.str(), "OK  (generated 10 random requests, keys A..H, seed 7)\n"));
    REQUIRE(repl.GetSeed() == 7);
}

TEST_CASE("Repl: blank lines are ignored and EXIT stops the loop") {
    std::string out = run("\n   \nCREATE 2\nEXIT\nPUT A 1\n");
    REQUIRE(out == "OK  (capacity 2)\n");     // nothing after EXIT is executed
}

TEST_CASE("Repl: end of input ends the loop without EXIT") {
    std::string out = run("CREATE 2\nPUT A 1");     // last line has no newline
    REQUIRE(out == "OK  (capacity 2)\nOK\n");
}

TEST_CASE("Repl: the prompt is printed only when asked for") {
    REQUIRE_FALSE(contains(run("CREATE 2\n", false), "cache> "));
    REQUIRE(contains(run("CREATE 2\n", true), "cache> "));
}