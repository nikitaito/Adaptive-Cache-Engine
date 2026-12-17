#ifndef STATE_H
#define STATE_H
#include <cstddef>

struct Stats {
    std::size_t hits = 0;
    std::size_t misses = 0;
    std::size_t evictions = 0;
    std::size_t switches = 0;
};

#endif // STATE_H