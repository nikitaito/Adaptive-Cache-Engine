#ifndef REPL_H
#define REPL_H

#include <cstdint>
#include <iostream>
#include <optional>
#include <string>

#include "cli/command_parser.h"
#include "engine/cache_engine.h"
#include "workload/workload.h"

class Repl
{
    private:
        std::optional<CacheEngine> engine;   
        std::uint64_t seed = 1;            
        Workload sequence;                   // made by SEED, used by REPLAY / COMPARE without a name, saved by SAVE
        std::string sequenceHeader;          // first comment line of the saved file
        bool Execute(const Command& command, std::ostream& out);

        void PrintDisplay(std::ostream& out) const;
        void PrintStats(std::ostream& out) const;
    public:
        void Run(std::istream& in, std::ostream& out, bool prompt = false);

        std::uint64_t GetSeed() const;
};

#endif // REPL_H