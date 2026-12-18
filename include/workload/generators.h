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

        // Returns a number in [0, n). Throws std::invalid_argument if n == 0.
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
std::size_t HotSetSize(std::size_t capacity);

#endif // GENERATORS_H
