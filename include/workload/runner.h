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

RunResult RunWorkload(CacheEngine& engine, const Workload& w, const std::string& name = "");
std::vector<RunResult> Compare(const Workload& w, std::size_t capacity,AdaptiveParams params, const std::string& name = "");
std::string FormatResults(const std::vector<RunResult>& rows);

#endif // RUNNER_H
