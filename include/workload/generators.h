#ifndef GENERATORS_H
#define GENERATORS_H

#include <cstddef>
#include <cstdint>
#include <random>
#include <string>

#include "workload/workload.h"

class Rng
{
    private:
        std::mt19937_64 engine;

    public:
        explicit Rng(std::uint64_t seed);
        std::uint64_t Next(std::uint64_t n);
};

struct GenParams {
    std::size_t capacity = 8;     // cache capacity the workload is tuned for
    std::size_t length = 2000;    // number of requests
    std::uint64_t seed = 1;
};

Workload MakeHotSet(const GenParams& p);
Workload MakeScan(const GenParams& p);
Workload MakeScanWithHotSet(const GenParams& p);
Workload MakeChangingHotSet(const GenParams& p);
Workload MakeWorkload(const std::string& name, const GenParams& p);
bool IsWorkloadName(const std::string& name);

// Longest sequence MakeRandomSequence accepts.
constexpr std::size_t MAX_RANDOM_LENGTH = 1000000;

// Spreadsheet-style key names: 0 -> "A", 25 -> "Z", 26 -> "AA", 27 -> "AB", ...
std::string LetterKey(std::size_t index);

// Number of different keys used by MakeRandomSequence: 2 * capacity.
std::size_t RandomKeyCount(std::size_t capacity);

// Random request sequence for the SEED command. Exactly `length` requests over
// the keys A, B, C, ... (RandomKeyCount(capacity) of them), uniformly chosen:
// 70% GET, 25% PUT (value = request number), 5% REMOVE. The same params give
// the same sequence. Throws std::invalid_argument if capacity == 0 or
// length > MAX_RANDOM_LENGTH.
Workload MakeRandomSequence(const GenParams& p);
std::size_t HotSetSize(std::size_t capacity);

#endif // GENERATORS_H