#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>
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

static const std::string CAP8 = "OK  (capacity 8)\n";
static const std::string GEN200 = "OK  (generated 200 random requests, keys A..P, seed 1)\n";

TEST_CASE("Repl SEED: needs a cache (the key count depends on the capacity)") {
    REQUIRE(runScript("SEED 100\n") == "ERROR: no cache. Use CREATE <capacity> first\n");
}

TEST_CASE("Repl SEED: a length that is too big is an error and nothing is stored") {
    std::string out = runScript("CREATE 8\nSEED 1000001\nREPLAY\n");
    REQUIRE(has(out, "ERROR: sequence length must be at most 1000000\n"));
    REQUIRE(has(out, "ERROR: no sequence. Use SEED <length> first\n"));
}

TEST_CASE("Repl REPLAY: without a name it runs the SEED sequence on the current cache") {
    std::string out = runScript("CREATE 8\nSEED 200\nREPLAY\n");

    CacheEngine e(8);
    Workload w = MakeRandomSequence(GenParams{8, 200, 1});
    REQUIRE(out == CAP8 + GEN200 + FormatResults({RunWorkload(e, w, "sequence")}));
}

TEST_CASE("Repl COMPARE: without a name it compares the SEED sequence on fresh caches") {
    std::string out = runScript("CREATE 8\nSEED 200\nCOMPARE\n");

    Workload w = MakeRandomSequence(GenParams{8, 200, 1});
    REQUIRE(out == CAP8 + GEN200 + FormatResults(Compare(w, 8, AdaptiveParams{}, "sequence")));
}

TEST_CASE("Repl SEED: same seed gives the same table, another seed another one") {
    std::string a = runScript("CREATE 8\nSEED 300 1\nCOMPARE\n");
    std::string b = runScript("CREATE 8\nSEED 300 1\nCOMPARE\n");
    std::string c = runScript("CREATE 8\nSEED 300 2\nCOMPARE\n");

    REQUIRE(a == b);
    REQUIRE(a != c);
}

TEST_CASE("Repl SEED: a new SEED replaces the previous sequence") {
    std::string out = runScript("CREATE 8\nSEED 50\nSEED 20\nCOMPARE\n");

    Workload w = MakeRandomSequence(GenParams{8, 20, 1});
    REQUIRE(has(out, FormatResults(Compare(w, 8, AdaptiveParams{}, "sequence"))));
}

TEST_CASE("Repl: the sequence survives a new CREATE and runs on the new cache") {
    std::string out = runScript("CREATE 8\nSEED 100\nCREATE 4\nREPLAY\n");

    CacheEngine e(4);
    Workload w = MakeRandomSequence(GenParams{8, 100, 1});   // made for capacity 8
    REQUIRE(has(out, FormatResults({RunWorkload(e, w, "sequence")})));
}

TEST_CASE("Repl: REPLAY and COMPARE without a sequence are errors") {
    std::string out = runScript("CREATE 8\nREPLAY\nCOMPARE\nPUT A 1\nGET A\n");

    REQUIRE(has(out, "ERROR: no sequence. Use SEED <length> first\n"));
    REQUIRE(has(out, "HIT: 1\n"));                              // the loop goes on
}

TEST_CASE("Repl SAVE: writes the sequence with a header and REPLAY can run the file") {
    std::filesystem::path path = std::filesystem::temp_directory_path() / "cachesim_saved_sequence.txt";
    std::string p = path.string();

    std::string out = runScript("CREATE 8\nSEED 200\nSAVE " + p + "\n");
    REQUIRE(has(out, "OK  (saved 200 requests to " + p + ")\n"));

    std::ifstream file(p);
    std::string firstLine;
    std::getline(file, firstLine);
    REQUIRE(firstLine == "# type=random capacity=8 length=200 seed=1");

    // run the saved file in a brand new session: same numbers as the original sequence
    std::string replayed = runScript("CREATE 8\nREPLAY " + p + "\n");
    std::filesystem::remove(path);

    CacheEngine e(8);
    Workload w = MakeRandomSequence(GenParams{8, 200, 1});
    REQUIRE(has(replayed, FormatResults({RunWorkload(e, w, p)})));
}

TEST_CASE("Repl SAVE: errors") {
    REQUIRE(runScript("SAVE out.txt\n") == "ERROR: no sequence. Use SEED <length> first\n");

    std::string out = runScript("CREATE 8\nSEED 10\nSAVE /no/such/dir/out.txt\n");
    REQUIRE(has(out, "ERROR: cannot write workload file '/no/such/dir/out.txt'\n"));
}
