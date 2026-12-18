#include <catch2/catch_test_macros.hpp>

#include <set>
#include <stdexcept>
#include <string>

#include "workload/generators.h"

static bool startsWith(const std::string& s, const std::string& prefix) {
    return s.rfind(prefix, 0) == 0;
}

static bool onlyGets(const Workload& w) {
    for (const Op& op : w) {
        if (op.type != OpType::GET) return false;
    }
    return true;
}

static bool sameKeys(const Workload& a, const Workload& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a[i].type != b[i].type || a[i].key != b[i].key || a[i].value != b[i].value) return false;
    }
    return true;
}

// ---------------------------------------------------------------- Rng

TEST_CASE("Rng: same seed gives the same sequence, another seed does not") {
    Rng a(42), b(42), c(43);
    bool differs = false;
    for (int i = 0; i < 20; ++i) {
        std::uint64_t x = a.Next(1000);
        REQUIRE(x == b.Next(1000));
        if (x != c.Next(1000)) differs = true;
    }
    REQUIRE(differs);
}

TEST_CASE("Rng: Next(n) is always below n") {
    Rng r(7);
    for (int i = 0; i < 1000; ++i) {
        REQUIRE(r.Next(5) < 5);
    }
    REQUIRE(r.Next(1) == 0);
}

TEST_CASE("Rng: n == 0 is rejected") {
    Rng r(1);
    REQUIRE_THROWS_AS(r.Next(0), std::invalid_argument);
}

TEST_CASE("Rng: the first mt19937_64 value for seed 5489 is the standard one") {
    // first output of std::mt19937_64 with the default seed 5489 is
    // 14514284786278117030, so Next(1000) must be 30 on every compiler
    Rng r(5489);
    REQUIRE(r.Next(1000) == 30);
}

TEST_CASE("HotSetSize is ceil(0.75 * capacity)") {
    REQUIRE(HotSetSize(1) == 1);
    REQUIRE(HotSetSize(2) == 2);
    REQUIRE(HotSetSize(4) == 3);
    REQUIRE(HotSetSize(8) == 6);
    REQUIRE(HotSetSize(10) == 8);
}

// ------------------------------------------------------------- Hot Set

TEST_CASE("HotSet: length, only GETs and empty values") {
    Workload w = MakeHotSet(GenParams{8, 2000, 1});
    REQUIRE(w.size() == 2000);
    REQUIRE(onlyGets(w));
    for (const Op& op : w) REQUIRE(op.value.empty());
}

TEST_CASE("HotSet: same seed gives the same workload, another seed another one") {
    Workload a = MakeHotSet(GenParams{8, 500, 1});
    Workload b = MakeHotSet(GenParams{8, 500, 1});
    Workload c = MakeHotSet(GenParams{8, 500, 2});
    REQUIRE(sameKeys(a, b));
    REQUIRE_FALSE(sameKeys(a, c));
}

TEST_CASE("HotSet: keys come from the hot set or the cold pool only") {
    GenParams p{8, 2000, 1};
    Workload w = MakeHotSet(p);

    std::set<std::string> hotKeys, coldKeys;
    for (const Op& op : w) {
        if (startsWith(op.key, "H")) hotKeys.insert(op.key);
        else if (startsWith(op.key, "C")) coldKeys.insert(op.key);
        else FAIL("unexpected key " << op.key);
    }
    REQUIRE(hotKeys.size() <= HotSetSize(8));
    REQUIRE(hotKeys.size() == HotSetSize(8));          // 1600 draws cover all 6 keys
    REQUIRE(coldKeys.size() <= 10 * 8);
    REQUIRE(coldKeys.size() > HotSetSize(8));          // the cold pool is wider than the hot set
    for (const std::string& k : hotKeys) {
        int n = std::stoi(k.substr(1));
        REQUIRE(n >= 1);
        REQUIRE(n <= static_cast<int>(HotSetSize(8)));
    }
}

TEST_CASE("HotSet: about 80% of the requests go to the hot set") {
    Workload w = MakeHotSet(GenParams{8, 2000, 1});
    std::size_t hot = 0;
    for (const Op& op : w) {
        if (startsWith(op.key, "H")) ++hot;
    }
    REQUIRE(hot > 1500);     // > 75%
    REQUIRE(hot < 1700);     // < 85%
}

TEST_CASE("HotSet: capacity 1 and length 0") {
    Workload w = MakeHotSet(GenParams{1, 100, 3});
    REQUIRE(w.size() == 100);
    REQUIRE(MakeHotSet(GenParams{8, 0, 1}).empty());
}

TEST_CASE("HotSet: capacity 0 is rejected") {
    REQUIRE_THROWS_AS(MakeHotSet(GenParams{0, 10, 1}), std::invalid_argument);
}

// ---------------------------------------------------------------- Scan

TEST_CASE("Scan: keys are 1..length, each exactly once, in order") {
    Workload w = MakeScan(GenParams{8, 50, 1});
    REQUIRE(w.size() == 50);
    REQUIRE(onlyGets(w));
    std::set<std::string> distinct;
    for (std::size_t i = 0; i < w.size(); ++i) {
        REQUIRE(w[i].key == std::to_string(i + 1));
        distinct.insert(w[i].key);
    }
    REQUIRE(distinct.size() == 50);
}

TEST_CASE("Scan: does not depend on the seed") {
    REQUIRE(sameKeys(MakeScan(GenParams{8, 30, 1}), MakeScan(GenParams{8, 30, 99})));
}

TEST_CASE("Scan: capacity 0 is rejected, length 0 is empty") {
    REQUIRE_THROWS_AS(MakeScan(GenParams{0, 10, 1}), std::invalid_argument);
    REQUIRE(MakeScan(GenParams{8, 0, 1}).empty());
}

// ------------------------------------------------- Scan with a hot set

TEST_CASE("ScanWithHotSet: warm-up, scan and a final round over the same hot set") {
    GenParams p{8, 100, 1};                // hot set = 6, scan = 100 - 18 = 82
    Workload w = MakeScanWithHotSet(p);
    REQUIRE(w.size() == 100);
    REQUIRE(onlyGets(w));

    std::size_t hot = HotSetSize(8);
    // two warm-up rounds
    for (std::size_t round = 0; round < 2; ++round) {
        for (std::size_t i = 0; i < hot; ++i) {
            REQUIRE(w[round * hot + i].key == "H" + std::to_string(i + 1));
        }
    }
    // scan in the middle: distinct numeric keys
    std::set<std::string> scanKeys;
    for (std::size_t i = 2 * hot; i < w.size() - hot; ++i) {
        REQUIRE_FALSE(startsWith(w[i].key, "H"));
        scanKeys.insert(w[i].key);
    }
    REQUIRE(scanKeys.size() == 100 - 3 * hot);
    // final round: same hot keys again
    for (std::size_t i = 0; i < hot; ++i) {
        REQUIRE(w[w.size() - hot + i].key == "H" + std::to_string(i + 1));
    }
}

TEST_CASE("ScanWithHotSet: too short a workload is rejected") {
    REQUIRE_THROWS_AS(MakeScanWithHotSet(GenParams{8, 18, 1}), std::invalid_argument);   // 3 * 6
    REQUIRE_NOTHROW(MakeScanWithHotSet(GenParams{8, 19, 1}));
    REQUIRE_THROWS_AS(MakeScanWithHotSet(GenParams{0, 100, 1}), std::invalid_argument);
}

// ----------------------------------------------------- Changing Hot Set

TEST_CASE("ChangingHotSet: length, only GETs and reproducible") {
    Workload a = MakeChangingHotSet(GenParams{8, 2000, 1});
    Workload b = MakeChangingHotSet(GenParams{8, 2000, 1});
    Workload c = MakeChangingHotSet(GenParams{8, 2000, 5});
    REQUIRE(a.size() == 2000);
    REQUIRE(onlyGets(a));
    REQUIRE(sameKeys(a, b));
    REQUIRE_FALSE(sameKeys(a, c));
}

TEST_CASE("ChangingHotSet: set A in the first half, set B in the second half") {
    Workload w = MakeChangingHotSet(GenParams{8, 2000, 1});

    std::size_t aInFirst = 0, bInFirst = 0, aInSecond = 0, bInSecond = 0;
    for (std::size_t i = 0; i < w.size(); ++i) {
        bool first = i < 1000;
        if (startsWith(w[i].key, "A")) (first ? aInFirst : aInSecond)++;
        if (startsWith(w[i].key, "B")) (first ? bInFirst : bInSecond)++;
    }
    REQUIRE(bInFirst == 0);       // set B does not exist before the change
    REQUIRE(aInSecond == 0);      // set A is gone after the change
    REQUIRE(aInFirst > 850);      // about 90% of 1000
    REQUIRE(bInSecond > 850);
}

TEST_CASE("ChangingHotSet: the two sets are different and have the same size") {
    Workload w = MakeChangingHotSet(GenParams{8, 2000, 1});
    std::set<std::string> a, b;
    for (const Op& op : w) {
        if (startsWith(op.key, "A")) a.insert(op.key);
        if (startsWith(op.key, "B")) b.insert(op.key);
    }
    REQUIRE(a.size() == HotSetSize(8));
    REQUIRE(b.size() == HotSetSize(8));
    for (const std::string& k : a) REQUIRE(b.count(k) == 0);
}

TEST_CASE("ChangingHotSet: ends with one ordered round over set B") {
    Workload w = MakeChangingHotSet(GenParams{8, 2000, 1});
    std::size_t hot = HotSetSize(8);
    for (std::size_t i = 0; i < hot; ++i) {
        REQUIRE(w[w.size() - hot + i].key == "B" + std::to_string(i + 1));
    }
}

TEST_CASE("ChangingHotSet: very short workloads keep the exact length") {
    REQUIRE(MakeChangingHotSet(GenParams{8, 0, 1}).empty());
    REQUIRE(MakeChangingHotSet(GenParams{8, 1, 1}).size() == 1);
    REQUIRE(MakeChangingHotSet(GenParams{8, 5, 1}).size() == 5);
    REQUIRE(MakeChangingHotSet(GenParams{8, 11, 1}).size() == 11);
    REQUIRE_THROWS_AS(MakeChangingHotSet(GenParams{0, 10, 1}), std::invalid_argument);
}

// -------------------------------------------------------- by name

TEST_CASE("MakeWorkload: picks the generator by name") {
    GenParams p{8, 100, 1};
    REQUIRE(sameKeys(MakeWorkload("hotset", p), MakeHotSet(p)));
    REQUIRE(sameKeys(MakeWorkload("scan", p), MakeScan(p)));
    REQUIRE(sameKeys(MakeWorkload("scanhot", p), MakeScanWithHotSet(p)));
    REQUIRE(sameKeys(MakeWorkload("changing", p), MakeChangingHotSet(p)));
}

TEST_CASE("MakeWorkload: unknown name is rejected") {
    REQUIRE_THROWS_AS(MakeWorkload("zipf", GenParams{}), std::invalid_argument);
    REQUIRE_THROWS_AS(MakeWorkload("", GenParams{}), std::invalid_argument);
}
// ----------------------------------------------------- random sequence

TEST_CASE("LetterKey: A..Z, then AA, AB, ...") {
    REQUIRE(LetterKey(0) == "A");
    REQUIRE(LetterKey(1) == "B");
    REQUIRE(LetterKey(25) == "Z");
    REQUIRE(LetterKey(26) == "AA");
    REQUIRE(LetterKey(27) == "AB");
    REQUIRE(LetterKey(51) == "AZ");
    REQUIRE(LetterKey(52) == "BA");
    REQUIRE(LetterKey(701) == "ZZ");
    REQUIRE(LetterKey(702) == "AAA");
}

TEST_CASE("RandomKeyCount is twice the capacity") {
    REQUIRE(RandomKeyCount(1) == 2);
    REQUIRE(RandomKeyCount(8) == 16);
}

TEST_CASE("RandomSequence: exact length and reproducible") {
    Workload a = MakeRandomSequence(GenParams{8, 500, 1});
    Workload b = MakeRandomSequence(GenParams{8, 500, 1});
    Workload c = MakeRandomSequence(GenParams{8, 500, 2});

    REQUIRE(a.size() == 500);
    REQUIRE(sameKeys(a, b));
    REQUIRE_FALSE(sameKeys(a, c));
    REQUIRE(MakeRandomSequence(GenParams{8, 0, 1}).empty());
}

TEST_CASE("RandomSequence: keys are A.. up to twice the capacity and all of them appear") {
    Workload w = MakeRandomSequence(GenParams{8, 2000, 1});     // keys A..P

    std::set<std::string> keys;
    for (const Op& op : w) keys.insert(op.key);

    REQUIRE(keys.size() == 16);
    REQUIRE(keys.count("A") == 1);
    REQUIRE(keys.count("P") == 1);
    REQUIRE(keys.count("Q") == 0);
}

TEST_CASE("RandomSequence: a mix of GET, PUT and REMOVE (about 70/25/5)") {
    Workload w = MakeRandomSequence(GenParams{8, 2000, 1});

    std::size_t gets = 0, puts = 0, removes = 0;
    for (const Op& op : w) {
        if (op.type == OpType::GET) ++gets;
        else if (op.type == OpType::PUT) ++puts;
        else ++removes;
    }
    REQUIRE(gets > 1300);      REQUIRE(gets < 1500);       // 70% of 2000 = 1400
    REQUIRE(puts > 400);       REQUIRE(puts < 600);        // 25% = 500
    REQUIRE(removes > 40);     REQUIRE(removes < 160);     // 5%  = 100
}

TEST_CASE("RandomSequence: PUT values are the request number, without spaces") {
    Workload w = MakeRandomSequence(GenParams{8, 300, 1});
    for (std::size_t i = 0; i < w.size(); ++i) {
        if (w[i].type == OpType::PUT) {
            REQUIRE(w[i].value == std::to_string(i + 1));
        } else {
            REQUIRE(w[i].value.empty());
        }
    }
}

TEST_CASE("RandomSequence: capacity 1 uses keys A and B only") {
    Workload w = MakeRandomSequence(GenParams{1, 200, 3});
    for (const Op& op : w) {
        REQUIRE((op.key == "A" || op.key == "B"));
    }
}

TEST_CASE("RandomSequence: invalid parameters are rejected") {
    REQUIRE_THROWS_AS(MakeRandomSequence(GenParams{0, 10, 1}), std::invalid_argument);
    REQUIRE_NOTHROW(MakeRandomSequence(GenParams{8, MAX_RANDOM_LENGTH, 1}));
    REQUIRE_THROWS_AS(MakeRandomSequence(GenParams{8, MAX_RANDOM_LENGTH + 1, 1}), std::invalid_argument);
}
