#ifndef RUNNER_H
#define RUNNER_H

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "engine/cache_engine.h"
#include "workload/workload.h"

struct RunResult {
    std::string workload;                  
    std::string policy;                    
    std::size_t requests = 0;              
    std::size_t hits = 0;
    std::size_t misses = 0;
    std::size_t evictions = 0;
    std::optional<std::size_t> switches;   

    std::optional<double> HitRate() const; 
};

#endif // RUNNER_H
