#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <sstream>
#include <string>

#include "cli/repl.h"
#include "workload/generators.h"
#include "workload/runner.h"
#include "workload/workload_io.h"

static std::string runScript(const std::string& script) {
    std::istringstream in(script);
    std::ostringstream out;
    Repl repl;
    repl.Run(in, out, false);
    return out.str();
}

static bool has(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

static const std::string HEADER =
    "Workload | Policy | Requests | Hits | Misses | Hit rate | Evictions | Switches\n";

TEST_CASE("Repl REPLAY: runs a generator on the current cache and prints one row") {
    std::string out = runScript("CREATE 8\nREPLAY hotset 100\n");

    CacheEngine e(8);
    Workload w = MakeHotSet(GenParams{8, 100, 1});
    std::string expected = "OK  (capacity 8)\n" + FormatResults({RunWorkload(e, w, "hotset")});
    REQUIRE(out == expected);
}

TEST_CASE("Repl REPLAY: uses the current mode") {
    std::string out = runScript("CREATE 8\nMODE LRU\nREPLAY hotset 100\n");

    CacheEngine e(8);
    e.SetMode(Mode::LRU);
    Workload w = MakeHotSet(GenParams{8, 100, 1});
    REQUIRE(has(out, FormatResults({RunWorkload(e, w, "hotset")})));
    REQUIRE(has(out, "| LRU "));
}

TEST_CASE("Repl REPLAY: the cache keeps the result (stats and content)") {
    std::string out = runScript("CREATE 8\nREPLAY hotset 100\nSTATS\n");
    // 100 GETs were executed on the current cache
    CacheEngine e(8);
    RunResult r = RunWorkload(e, MakeHotSet(GenParams{8, 100, 1}));
    REQUIRE(has(out, "Hits: " + std::to_string(r.hits) + "  Misses: " + std::to_string(r.misses)));
}

TEST_CASE("Repl REPLAY: default length is 2000") {
    std::string out = runScript("CREATE 8\nREPLAY scan\n");
    REQUIRE(has(out, "| 2000     | 0    | 2000   |"));
}

TEST_CASE("Repl COMPARE: three rows and the current cache is not touched") {
    std::string out = runScript("CREATE 4\nPUT A 1\nCOMPARE hotset 50\nGET A\nSTATS\n");

    REQUIRE(has(out, "| FIFO     |"));
    REQUIRE(has(out, "| LRU      |"));
    REQUIRE(has(out, "| ADAPTIVE |"));
    REQUIRE(has(out, "HIT: 1\n"));                                   // A is still there
    REQUIRE(has(out, "Hits: 1  Misses: 0  Hit rate: 100.00%\n"));    // COMPARE did not change the stats
}

TEST_CASE("Repl COMPARE: same table as Compare() with the cache capacity and W/E") {
    std::string out = runScript("CREATE 8\nMODE ADAPTIVE 50 10\nCOMPARE changing 400\n");

    Workload w = MakeChangingHotSet(GenParams{8, 400, 1});
    std::string table = FormatResults(Compare(w, 8, AdaptiveParams{50, 10}, "changing"));
    REQUIRE(has(out, table));
}

TEST_CASE("Repl SEED: the seed also drives the named generators") {
    std::string a = runScript("CREATE 8\nSEED 10 5\nCOMPARE hotset 300\n");
    std::string b = runScript("CREATE 8\nSEED 10 5\nCOMPARE hotset 300\n");
    std::string c = runScript("CREATE 8\nSEED 10 6\nCOMPARE hotset 300\n");

    REQUIRE(a == b);
    REQUIRE(a != c);
}

TEST_CASE("Repl REPLAY and COMPARE: a workload file, with and without a length") {
    std::filesystem::path path = std::filesystem::temp_directory_path() / "cachesim_repl_workload.txt";
    Workload w = MakeHotSet(GenParams{8, 100, 1});
    SaveWorkload(path.string(), w, "type=hotset capacity=8 length=100 seed=1");

    std::string p = path.string();
    std::string full = runScript("CREATE 8\nREPLAY " + p + "\n");
    std::string cut = runScript("CREATE 8\nREPLAY " + p + " 10\n");
    std::string cmp = runScript("CREATE 8\nCOMPARE " + p + "\n");
    std::filesystem::remove(path);

    CacheEngine e(8);
    REQUIRE(has(full, FormatResults({RunWorkload(e, w, p)})));

    CacheEngine e2(8);
    Workload first10(w.begin(), w.begin() + 10);
    REQUIRE(has(cut, FormatResults({RunWorkload(e2, first10, p)})));

    REQUIRE(has(cmp, "| FIFO     |"));
}

TEST_CASE("Repl REPLAY/COMPARE: errors are printed and the loop goes on") {
    std::string out = runScript(
        "REPLAY hotset\n"                         // no cache yet
        "CREATE 4\n"
        "REPLAY zipf\n"                           // not a generator, not a file
        "COMPARE /no/such/file.txt\n"
        "REPLAY scanhot 5\n"                      // too short for scanhot
        "PUT A 1\nGET A\n");

    REQUIRE(has(out, "ERROR: no cache. Use CREATE <capacity> first\n"));
    REQUIRE(has(out, "ERROR: cannot open workload file 'zipf'\n"));
    REQUIRE(has(out, "ERROR: cannot open workload file '/no/such/file.txt'\n"));
    REQUIRE(has(out, "ERROR: MakeScanWithHotSet: length must be > 3 * hot set size\n"));
    REQUIRE(has(out, "HIT: 1\n"));
}

TEST_CASE("Repl REPLAY: a generator name is case-insensitive") {
    std::string upper = runScript("CREATE 8\nREPLAY HOTSET 50\n");
    REQUIRE(has(upper, "| FIFO"));
    REQUIRE_FALSE(has(upper, "ERROR"));
}
