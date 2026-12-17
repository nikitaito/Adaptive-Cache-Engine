#include <catch2/catch_test_macros.hpp>

#include <stdexcept>
#include <string>
#include <vector>

#include "adaptive/adaptive_controller.h"

static void feed(AdaptiveController& c, const std::vector<std::string>& keys) {
    for (const auto& k : keys) c.ReceiveGet(k);
}

TEST_CASE("AdaptiveController: invalid parameters are rejected") {
    REQUIRE_THROWS_AS(AdaptiveController(2, AdaptiveParams{0, 2}), std::invalid_argument);
    REQUIRE_THROWS_AS(AdaptiveController(2, AdaptiveParams{4, 0}), std::invalid_argument);
}

TEST_CASE("AdaptiveController: default params are W=100, E=25") {
    AdaptiveParams p;
    REQUIRE(p.window == 100);
    REQUIRE(p.interval == 25);

    AdaptiveController c(2, AdaptiveParams{4, 2});
    REQUIRE(c.GetParams().window == 4);
    REQUIRE(c.GetParams().interval == 2);
}

TEST_CASE("AdaptiveController: first evaluation after W GETs, then every E") {
    AdaptiveController c(2, AdaptiveParams{4, 2});   // W=4, E=2

    for (int i = 1; i <= 3; ++i) {
        c.ReceiveGet("A");
        REQUIRE_FALSE(c.Is_EvaluationTime());
    }
    c.ReceiveGet("A");   // GET 4
    REQUIRE(c.Is_EvaluationTime());
    c.ReceiveGet("A");   // GET 5
    REQUIRE_FALSE(c.Is_EvaluationTime());
    c.ReceiveGet("A");   // GET 6
    REQUIRE(c.Is_EvaluationTime());
    c.ReceiveGet("A");   // GET 7
    REQUIRE_FALSE(c.Is_EvaluationTime());
    c.ReceiveGet("A");   // GET 8
    REQUIRE(c.Is_EvaluationTime());
}

TEST_CASE("AdaptiveController: E=1 evaluates on every GET once the window is full") {
    AdaptiveController c(2, AdaptiveParams{3, 1});
    feed(c, {"A", "B"});
    REQUIRE_FALSE(c.Is_EvaluationTime());
    c.ReceiveGet("C");
    REQUIRE(c.Is_EvaluationTime());
    c.ReceiveGet("D");
    REQUIRE(c.Is_EvaluationTime());
}

TEST_CASE("AdaptiveController: window keeps only the last W keys") {
    AdaptiveController c(2, AdaptiveParams{3, 1});
    feed(c, {"A", "B", "C", "D", "E"});
    REQUIRE(c.WindowSize() == 3);
    REQUIRE(c.GetReceived() == 5);
}

TEST_CASE("AdaptiveController: tie (0 vs 0 hits) keeps the starting policy") {
    // A B C D with capacity 2: everything misses in both policies
    AdaptiveController fifoStart(2, AdaptiveParams{4, 2}, Policy::FIFO);
    feed(fifoStart, {"A", "B", "C", "D"});
    REQUIRE(fifoStart.Evaluate() == Policy::FIFO);

    AdaptiveController lruStart(2, AdaptiveParams{4, 2}, Policy::LRU);
    feed(lruStart, {"A", "B", "C", "D"});
    REQUIRE(lruStart.Evaluate() == Policy::LRU);
}

TEST_CASE("AdaptiveController: tie with equal non-zero hits keeps current policy") {
    // A B A C, capacity 2: FIFO 1 hit, LRU 1 hit
    AdaptiveController c1(2, AdaptiveParams{4, 2}, Policy::LRU);
    feed(c1, {"A", "B", "A", "C"});
    REQUIRE(c1.Evaluate() == Policy::LRU);

    AdaptiveController c2(2, AdaptiveParams{4, 2}, Policy::FIFO);
    feed(c2, {"A", "B", "A", "C"});
    REQUIRE(c2.Evaluate() == Policy::FIFO);
}

TEST_CASE("AdaptiveController: LRU wins -> returns LRU") {
    // A B A C A, capacity 2
    // FIFO: A m, B m, A h, C m (evict A), A m (evict B) -> 1 hit
    // LRU : A m, B m, A h, C m (evict B), A h           -> 2 hits
    AdaptiveController c(2, AdaptiveParams{5, 1}, Policy::FIFO);
    feed(c, {"A", "B", "A", "C", "A"});
    REQUIRE(c.Evaluate() == Policy::LRU);
}

TEST_CASE("AdaptiveController: FIFO wins -> returns FIFO") {
    // A B A C B, capacity 2
    // FIFO: A m, B m, A h, C m (evict A), B h           -> 2 hits
    // LRU : A m, B m, A h, C m (evict B), B m (evict A) -> 1 hit
    AdaptiveController c(2, AdaptiveParams{5, 1}, Policy::LRU);
    feed(c, {"A", "B", "A", "C", "B"});
    REQUIRE(c.Evaluate() == Policy::FIFO);
}

TEST_CASE("AdaptiveController: only the last W keys are evaluated") {
    // Without the window limit the leading Z's would give both policies extra hits.
    AdaptiveController c(2, AdaptiveParams{5, 1}, Policy::LRU);
    feed(c, {"Z", "Z", "Z", "A", "B", "A", "C", "B"});   // window = A B A C B
    REQUIRE(c.WindowSize() == 5);
    REQUIRE(c.Evaluate() == Policy::FIFO);
}

TEST_CASE("AdaptiveController: current policy is updated and kept on a later tie") {
    AdaptiveController c(2, AdaptiveParams{5, 1}, Policy::FIFO);

    feed(c, {"A", "B", "A", "C", "A"});         // LRU wins
    REQUIRE(c.Evaluate() == Policy::LRU);

    feed(c, {"D", "E", "F", "G", "H"});         // window all misses -> tie
    REQUIRE(c.Evaluate() == Policy::LRU);       // stays LRU, not back to FIFO
}

TEST_CASE("AdaptiveController: Evaluate is repeatable (shadows are cleared each time)") {
    AdaptiveController c(2, AdaptiveParams{5, 1}, Policy::LRU);
    feed(c, {"A", "B", "A", "C", "B"});

    Policy first = c.Evaluate();
    Policy second = c.Evaluate();
    REQUIRE(first == Policy::FIFO);
    REQUIRE(second == first);
}

TEST_CASE("AdaptiveController: capacity 1") {
    // A A A, capacity 1: both policies -> miss, hit, hit -> tie
    AdaptiveController c(1, AdaptiveParams{3, 1}, Policy::LRU);
    feed(c, {"A", "A", "A"});
    REQUIRE(c.Evaluate() == Policy::LRU);
}

TEST_CASE("AdaptiveController: reset restores the initial state") {
    AdaptiveController c(2, AdaptiveParams{5, 1}, Policy::FIFO);
    feed(c, {"A", "B", "A", "C", "A"});
    REQUIRE(c.Is_EvaluationTime());
    REQUIRE(c.Evaluate() == Policy::LRU);

    c.reset();

    REQUIRE(c.GetReceived() == 0);
    REQUIRE(c.WindowSize() == 0);
    REQUIRE_FALSE(c.Is_EvaluationTime());

    // current policy is back to the initial FIFO: a tie must return FIFO
    feed(c, {"A", "B", "C", "D"});
    REQUIRE_FALSE(c.Is_EvaluationTime());
    c.ReceiveGet("E");
    REQUIRE(c.Is_EvaluationTime());
    REQUIRE(c.Evaluate() == Policy::FIFO);
}