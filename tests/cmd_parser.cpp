#include <catch2/catch_test_macros.hpp>

#include <string>

#include "cli/command_parser.h"

// Parses a line that must be valid and returns the command.
static Command ok(const std::string& line) {
    ParseResult r = CommandParser::Parse(line);
    INFO("line: [" << line << "]  error: " << r.error);
    REQUIRE(r.ok);
    return r.command;
}

// Parses a line that must be rejected and checks the result is a clean failure.
static void bad(const std::string& line) {
    ParseResult r = CommandParser::Parse(line);
    INFO("line: [" << line << "]");
    REQUIRE_FALSE(r.ok);
    REQUIRE_FALSE(r.error.empty());
    REQUIRE(r.command.type == CommandType::NONE);
}

// ---------- blank lines, case, whitespace ----------

TEST_CASE("CommandParser: blank lines are valid and do nothing") {
    REQUIRE(ok("").type == CommandType::NONE);
    REQUIRE(ok("   ").type == CommandType::NONE);
    REQUIRE(ok("\t \r\n").type == CommandType::NONE);
}

TEST_CASE("CommandParser: command words are case-insensitive, keys are not") {
    Command c = ok("put Key Value");
    REQUIRE(c.type == CommandType::PUT);
    REQUIRE(c.key == "Key");
    REQUIRE(c.value == "Value");

    REQUIRE(ok("GeT a").type == CommandType::GET);
    REQUIRE(ok("get a").key == "a");
    REQUIRE(ok("get A").key == "A");
}

TEST_CASE("CommandParser: extra spaces, tabs and Windows line endings are tolerated") {
    Command c = ok("   GET \t A  \r");
    REQUIRE(c.type == CommandType::GET);
    REQUIRE(c.key == "A");

    REQUIRE(ok("DISPLAY\r").type == CommandType::DISPLAY);
}

// ---------- CREATE ----------

TEST_CASE("CommandParser: CREATE with a positive capacity") {
    Command c = ok("CREATE 5");
    REQUIRE(c.type == CommandType::CREATE);
    REQUIRE(c.capacity == 5);

    REQUIRE(ok("CREATE 007").capacity == 7);
    REQUIRE(ok("create 1").capacity == 1);
}

TEST_CASE("CommandParser: CREATE rejects invalid capacities") {
    bad("CREATE 0");
    bad("CREATE -3");
    bad("CREATE +3");
    bad("CREATE abc");
    bad("CREATE 3.5");
    bad("CREATE 12abc");
    bad("CREATE 99999999999999999999999999");   // does not fit in 64 bits
    bad("CREATE");
    bad("CREATE 3 4");
}

// ---------- PUT ----------

TEST_CASE("CommandParser: PUT takes a key and a value") {
    Command c = ok("PUT A 1");
    REQUIRE(c.type == CommandType::PUT);
    REQUIRE(c.key == "A");
    REQUIRE(c.value == "1");
}

TEST_CASE("CommandParser: PUT value is the rest of the line and keeps inner spaces") {
    Command c = ok("PUT name  hello   big world  ");
    REQUIRE(c.key == "name");
    REQUIRE(c.value == "hello   big world");

    REQUIRE(ok("PUT A 1\r").value == "1");
}

TEST_CASE("CommandParser: PUT without key or value is rejected") {
    bad("PUT");
    bad("PUT A");
    bad("PUT A   ");
}

// ---------- GET / REMOVE ----------

TEST_CASE("CommandParser: GET and REMOVE take exactly one key") {
    Command g = ok("GET A");
    REQUIRE(g.type == CommandType::GET);
    REQUIRE(g.key == "A");

    Command r = ok("REMOVE B");
    REQUIRE(r.type == CommandType::REMOVE);
    REQUIRE(r.key == "B");

    bad("GET");
    bad("GET A B");
    bad("REMOVE");
    bad("REMOVE A B");
}

// ---------- commands without arguments ----------

TEST_CASE("CommandParser: DISPLAY, STATS, CLEAR and EXIT take no arguments") {
    REQUIRE(ok("DISPLAY").type == CommandType::DISPLAY);
    REQUIRE(ok("STATS").type == CommandType::STATS);
    REQUIRE(ok("CLEAR").type == CommandType::CLEAR);
    REQUIRE(ok("exit").type == CommandType::EXIT);

    bad("DISPLAY now");
    bad("STATS 1");
    bad("CLEAR all");
    bad("EXIT please");
}

// ---------- MODE ----------

TEST_CASE("CommandParser: MODE FIFO and MODE LRU") {
    Command f = ok("MODE FIFO");
    REQUIRE(f.type == CommandType::MODE);
    REQUIRE(f.mode == Mode::FIFO);
    REQUIRE_FALSE(f.adaptive.has_value());

    REQUIRE(ok("MODE LRU").mode == Mode::LRU);
    REQUIRE(ok("mode lru").mode == Mode::LRU);
}

TEST_CASE("CommandParser: MODE ADAPTIVE with and without W and E") {
    Command a = ok("MODE ADAPTIVE");
    REQUIRE(a.mode == Mode::ADAPTIVE);
    REQUIRE_FALSE(a.adaptive.has_value());

    Command b = ok("MODE adaptive 50 10");
    REQUIRE(b.mode == Mode::ADAPTIVE);
    REQUIRE(b.adaptive.has_value());
    REQUIRE(b.adaptive->window == 50);
    REQUIRE(b.adaptive->interval == 10);
}

TEST_CASE("CommandParser: MODE rejects invalid input") {
    bad("MODE");
    bad("MODE RANDOM");
    bad("MODE LFU");               // not supported until the LFU bonus is added
    bad("MODE FIFO 1 2");
    bad("MODE LRU 5");
    bad("MODE ADAPTIVE 50");       // W without E
    bad("MODE ADAPTIVE 50 10 3");
    bad("MODE ADAPTIVE 0 10");
    bad("MODE ADAPTIVE 10 0");
    bad("MODE ADAPTIVE abc 5");
    bad("MODE ADAPTIVE 5 -1");
}

// ---------- SEED ----------

TEST_CASE("CommandParser: SEED takes a length and an optional seed") {
    Command a = ok("SEED 100");
    REQUIRE(a.type == CommandType::SEED);
    REQUIRE(a.length == 100);
    REQUIRE_FALSE(a.seed.has_value());

    Command b = ok("SEED 100 42");
    REQUIRE(b.length == 100);
    REQUIRE(b.seed == 42);

    REQUIRE(ok("SEED 5 0").seed == 0);
    REQUIRE(ok("seed 5 18446744073709551615").seed == 18446744073709551615ULL);
}

TEST_CASE("CommandParser: SEED rejects invalid input") {
    bad("SEED");
    bad("SEED 0");
    bad("SEED -1");
    bad("SEED abc");
    bad("SEED 1 2 3");
    bad("SEED 10 -1");
    bad("SEED 10 abc");
    bad("SEED 10 18446744073709551616");   // one more than the maximum
}

// ---------- SAVE ----------

TEST_CASE("CommandParser: SAVE takes one path") {
    Command c = ok("SAVE out/my_sequence.txt");
    REQUIRE(c.type == CommandType::SAVE);
    REQUIRE(c.path == "out/my_sequence.txt");

    bad("SAVE");
    bad("SAVE a.txt b.txt");
}

// ---------- REPLAY / COMPARE ----------

TEST_CASE("CommandParser: REPLAY and COMPARE without arguments use the SEED sequence") {
    Command r = ok("REPLAY");
    REQUIRE(r.type == CommandType::REPLAY);
    REQUIRE(r.workload.empty());
    REQUIRE_FALSE(r.length.has_value());

    Command c = ok("compare");
    REQUIRE(c.type == CommandType::COMPARE);
    REQUIRE(c.workload.empty());
}

TEST_CASE("CommandParser: REPLAY and COMPARE take a workload and an optional length") {
    for (const char* word : {"REPLAY", "COMPARE"}) {
        CommandType type = (std::string(word) == "REPLAY") ? CommandType::REPLAY : CommandType::COMPARE;

        Command a = ok(std::string(word) + " hotset");
        REQUIRE(a.type == type);
        REQUIRE(a.workload == "hotset");
        REQUIRE_FALSE(a.length.has_value());

        Command b = ok(std::string(word) + " scan 500");
        REQUIRE(b.workload == "scan");
        REQUIRE(b.length == 500);

        Command c = ok(std::string(word) + " data/workloads/w1.txt");
        REQUIRE(c.workload == "data/workloads/w1.txt");
    }
}

TEST_CASE("CommandParser: REPLAY and COMPARE reject invalid input") {
    for (const char* word : {"REPLAY", "COMPARE"}) {
        bad(std::string(word) + " hotset 0");
        bad(std::string(word) + " hotset abc");
        bad(std::string(word) + " hotset -5");
        bad(std::string(word) + " hotset 10 20");
    }
}

// ---------- unknown commands ----------

TEST_CASE("CommandParser: unknown commands are rejected and named in the message") {
    ParseResult r = CommandParser::Parse("FLY away");
    REQUIRE_FALSE(r.ok);
    REQUIRE(r.error.find("FLY") != std::string::npos);

    bad("hello");
    bad("123");
    bad("PUTT A 1");
}

TEST_CASE("CommandParser: a failed parse leaves a clean command") {
    ParseResult r = CommandParser::Parse("CREATE 0");
    REQUIRE_FALSE(r.ok);
    REQUIRE(r.command.type == CommandType::NONE);
    REQUIRE(r.command.capacity == 0);
}